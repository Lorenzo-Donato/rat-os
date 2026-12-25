/* RatStudio's missions: opening one, keeping its text, and judging it. */
#include <stdio.h>
#include <time.h>

#include "arena/breaks.h"
#include "core/catalog.h"
#include "core/files.h"
#include "core/saves.h"
#include "core/starters.h"
#include "guide/knowledge.h"
#include "guide/trail.h"
#include "progress/progress.h"
#include "scenes/game.h"
#include "scenes/scenes.h"
#include "scenes/studio/state.h"
#include "scenes/studio/views.h"

#define PATH_BYTES 700

static const KnownWord studio_base[] = {
    {"ler", "ler()", HL_API},
    {"malloc", "malloc(bytes)", HL_API},
    {"calloc", "calloc(n, bytes)", HL_API},
    {"realloc", "realloc(p, bytes)", HL_API},
    {"free", "free(p)", HL_API},
    {"NULL", NULL, HL_API},
    {"thrd_t", NULL, HL_API},
    {"thrd_create", "thrd_create(&t, funcao, &arg)", HL_API},
    {"thrd_join", "thrd_join(t, NULL)", HL_API},
    {"mtx_t", NULL, HL_API},
    {"mtx_plain", NULL, HL_API},
    {"mtx_init", "mtx_init(&m, mtx_plain)", HL_API},
    {"mtx_lock", "mtx_lock(&m)", HL_API},
    {"mtx_unlock", "mtx_unlock(&m)", HL_API},
    {"mtx_destroy", "mtx_destroy(&m)", HL_API},
};
_Static_assert(sizeof studio_base / sizeof studio_base[0] + 1 == STUDIO_WORDS, "the mission's function needs a place");

/* The words the editor knows: the studio's own, plus the function the
 * mission asks for, so its name stands out in the code. */
int studio_set_words(const Mission *m)
{
    return complete_words_goal(studio_base, (int)(sizeof studio_base / sizeof studio_base[0]),
                               m != NULL ? m->function : NULL, studio_words);
}

/* --- files -------------------------------------------------------------------- */

const Mission *studio_active_mission(void)
{
    return studio_state.catalog_idx >= 0 ? &catalog_at(studio_state.catalog_idx)->mission : mission_at(studio_state.mission);
}

void studio_active_file_name(char *out, size_t size)
{
    if (studio_state.catalog_idx >= 0) {
        catalog_file_name(studio_state.catalog_idx, out, size);
    } else {
        mission_file_name(studio_state.mission, out, size);
    }
}

const char *studio_starter_for(Lang lang)
{
    if (studio_state.catalog_idx >= 0) {
        return catalog_at(studio_state.catalog_idx)->starter_lang[lang];
    }
    return mission_starter(mission_at(studio_state.mission), lang);
}

static const char *studio_starter(void)
{
    return studio_starter_for(i18n_lang());
}

static void studio_load_source(void)
{
    char name[64];
    char path[PATH_BYTES];
    studio_active_file_name(name, sizeof name);
    bool saved = save_file_path(name, path, sizeof path) && file_read_or_backup(path, studio_source, sizeof studio_source) &&
                 !starter_outdated(studio_source);
    buffer_set_text(&studio_state.ed.buf, saved ? studio_source : studio_starter());
    studio_state.ed.scrolled = studio_state.ed.clicked = studio_state.ed.dragging = false;
    studio_state.ed.top = studio_state.ed.mark = studio_state.ed.error = 0;
    studio_state.ed.suggesting = false;
    studio_state.unchecked = true;
    studio_state.looked = studio_state.broken = false;
}

/* The text of the editor goes to source. False if it does not fit: half a
 * program must be neither saved nor run. */
bool studio_take_source(void)
{
    if (buffer_get_text(&studio_state.ed.buf, studio_source, sizeof studio_source) < sizeof studio_source) {
        return true;
    }
    studio_state.unsaved = true;
    snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_TOO_BIG));
    return false;
}

bool studio_save_source(bool quiet)
{
    char name[64];
    char path[PATH_BYTES];
    studio_active_file_name(name, sizeof name);
    if (!save_file_path(name, path, sizeof path)) {
        return true; /* playing without saves */
    }
    if (!studio_take_source()) {
        return false;
    }
    studio_state.unsaved = !file_write(path, studio_source);
    if (studio_state.unsaved) {
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_SAVE_FAIL));
    } else if (!quiet) {
        snprintf(studio_state.status, sizeof studio_state.status, tr(S_STUDIO_SAVED), name);
    }
    return !studio_state.unsaved;
}

void studio_save_progress(void)
{
    char path[PATH_BYTES];
    if (save_file_path("fazenda.dat", path, sizeof path)) {
        farm_save(path, &studio_state.farm);
    }
    progress()->last = studio_state.mission;
    progress_save();
}

void studio_load_farm(void)
{
    char path[PATH_BYTES];
    int from = 0;
    if (save_file_path("fazenda.dat", path, sizeof path) && farm_load_from(path, &studio_state.farm, &from) && from > 0) {
        saves_note_recovery();
    }
}

/* --- missions ----------------------------------------------------------------- */

void studio_open(int mission)
{
    studio_state.mission = mission;
    studio_state.catalog_idx = -1;
    studio_state.ed.word_count = studio_set_words(mission_at(mission));
    studio_state.points.count = studio_state.ed.break_count = 0;
    studio_state.ed.breaks = studio_state.lines;
    studio_state.has_report = false;
    studio_state.edited = false;
    studio_state.unsaved = false;
    studio_state.step = 0;
    studio_load_source();
    snprintf(studio_state.status, sizeof studio_state.status, tr(S_STUDIO_OPENED), mission + 1, mission_at(mission)->title[i18n_lang()]);
    knowledge_present(ACTIVITY_MISSION, mission);
}

void studio_open_problem(int idx)
{
    if (idx < 0 || idx >= catalog_count()) idx = 0;
    studio_state.catalog_idx = idx;
    catalog_set_active(idx);
    const Mission *m = &catalog_at(idx)->mission;
    studio_state.ed.word_count = studio_set_words(m);
    studio_state.points.count = studio_state.ed.break_count = 0;
    studio_state.ed.breaks = studio_state.lines;
    studio_state.has_report = false;
    studio_state.edited = false;
    studio_state.unsaved = false;
    studio_state.step = 0;
    studio_state.view = VIEW_MISSION;
    studio_load_source();
    snprintf(studio_state.status, sizeof studio_state.status, "%s · %s", tr(S_CAT_ACH_WIN), m->title[i18n_lang()]);
    knowledge_present(ACTIVITY_PROBLEM, idx);
}

/* Switching throws the editor's text away, so a mission that cannot be
 * saved needs to be left twice. */
void studio_switch_mission(int mission)
{
    static int insisted = -1;
    if (mission != studio_state.mission) {
        if (!studio_save_source(true) && insisted != mission) {
            insisted = mission;
            studio_state.view = VIEW_MISSION;
            snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_LEAVE_UNSAVED));
            return;
        }
        insisted = -1;
        studio_open(mission);
        studio_save_progress();
    }
    studio_state.view = VIEW_MISSION;
}

/* Opens a stage of the trail: a mission here, or a field in the Arena. */
void studio_open_stage(App *app, int stage)
{
    Stage s = trail_at(stage);
    if (s.kind == STAGE_MISSION) {
        studio_switch_mission(s.index);
    } else {
        arena_open_field(app, s.index);
    }
}

void studio_next_stage(App *app)
{
    if (studio_state.catalog_idx >= 0) {
        studio_save_source(true);
        studio_open_problem((studio_state.catalog_idx + 1) % catalog_count());
        return;
    }
    const TutorialStep *asked = tutorial_step(&app->tutorial);
    if (asked != NULL && asked->done == TE_ENTER_ARENA) {
        app->next_scene = SCENE_ARENA;
        return;
    }
    if (tour_holds(app)) {
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_TU_HOLDS));
        return;
    }
    int next = trail_of(STAGE_MISSION, studio_state.mission) + 1;
    if (next < trail_count()) {
        studio_open_stage(app, next);
    } else {
        studio_state.view = VIEW_CAMPAIGN;
    }
}

void studio_start_over(void)
{
    buffer_select_all(&studio_state.ed.buf);
    if (buffer_insert_text(&studio_state.ed.buf, studio_starter())) {
        buffer_move_to(&studio_state.ed.buf, (TextPos){0, 0}, false);
        studio_state.edited = studio_state.unchecked = true;
        studio_state.has_report = false;
        studio_state.points.count = studio_state.ed.break_count = 0;
        studio_state.step = studio_state.ed.error = 0;
        studio_state.view = VIEW_MISSION;
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_RESET));
    }
}

static void reward(App *app)
{
    if (studio_state.catalog_idx >= 0) {
        CatalogProgress *cp = catalog_progress();
        unsigned newly = catalog_record_pass(cp, studio_state.catalog_idx, studio_state.report.steps);
        studio_state.gained = 0;
        beeper_play(&app->beeper, BEEP_SEAL);
        if (newly != 0) {
            for (int i = 0; i < catalog_achievement_count(); i++) {
                if (newly & (1u << i)) {
                    snprintf(studio_state.status, sizeof studio_state.status, tr(S_CAT_ACH_NEW),
                             catalog_achievement_at(i)->title[i18n_lang()]);
                    return;
                }
            }
        }
        snprintf(studio_state.status, sizeof studio_state.status, tr(S_CAT_AC_BANNER),
                 studio_state.report.cases, studio_state.report.planned, studio_state.report.steps,
                 studio_active_mission()->par,
                 catalog_achievement_unlocked_count(cp), catalog_achievement_count());
        return;
    }
    const Mission *m = mission_at(studio_state.mission);
    int yield = farm_yield(studio_state.report.steps, m->par);
    int gained = farm_record(&studio_state.farm, studio_state.mission, yield, (long long)time(NULL));
    studio_state.gained = gained;
    beeper_play(&app->beeper, BEEP_SEAL);
    snprintf(studio_state.status, sizeof studio_state.status, "%s", 
             tr(app->tutorial.on ? S_TU_PASS : gained > 0 ? S_STUDIO_PASS : S_STUDIO_DAILY));
}

/* A moment after the typing stops: saves, and marks a mistake before
 * the player has to run to find it. */
void studio_check_source(void)
{
    const Mission *m = studio_active_mission();
    studio_state.unchecked = false;
    studio_save_source(true);
    if (!studio_take_source()) {
        return;
    }
    studio_state.broken = !mission_look(m, studio_source, &studio_state.mistake, &studio_state.facts);
    studio_state.looked = true;
    studio_state.ed.error = studio_state.broken ? studio_state.mistake.line : 0;
    studio_state.ed.related_line = studio_state.mistake.related_line;
}

void studio_live(LiveCode *out, char *text, size_t size)
{
    const Studio *s = &studio_state;
    const Mission *m = studio_active_mission();
    const bool ran = s->has_report && !s->edited;
    buffer_get_text(&s->ed.buf, text, size);
    *out = (LiveCode){
        .text = text,
        .starter = {studio_starter_for(LANG_PT), studio_starter_for(LANG_EN)},
        .function = m->function != NULL ? m->function : "main",
        .checked = s->looked,
        .mistake = s->broken ? &s->mistake : NULL,
        .facts = s->looked && !s->broken ? &s->facts : NULL,
        .proof = !ran ? PROOF_NONE : s->report.status == MISSION_PASSED ? PROOF_PASSED : PROOF_FAILED,
    };
}

static TutorialEvent failure_event(Mistake kind)
{
    return kind == MISTAKE_SYNTAX   ? TE_FAIL_SYNTAX
           : kind == MISTAKE_LOGIC  ? TE_FAIL_OUTPUT
           : kind == MISTAKE_FORMAT ? TE_FAIL_FORMAT
                                    : TE_FAIL_OTHER;
}

void studio_toggle_point(void)
{
    int line = studio_state.ed.buf.row + 1;
    int before = studio_state.points.count;
    if (!breaks_toggle(&studio_state.points, "", line)) {
        snprintf(studio_state.status, sizeof studio_state.status, tr(S_AR_BREAKS_FULL), BREAKS_MAX);
        return;
    }
    studio_state.ed.break_count = breaks_in(&studio_state.points, "", studio_state.lines);
    snprintf(studio_state.status, sizeof studio_state.status, tr(studio_state.points.count > before ? S_STUDIO_MARK : S_STUDIO_UNMARK), line);
}

void studio_jump_point(int from, bool backward)
{
    if (!studio_state.has_report || studio_state.edited) {
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_RUN_AGAIN));
        return;
    }
    const VmResult *vm = &studio_state.report.vm;
    int at = breaks_trace(vm, studio_state.lines, studio_state.ed.break_count, from, backward);
    if (at < 0) {
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(!backward && vm->trace_truncated ? S_STUDIO_SHORT : S_STUDIO_NO_HIT));
        return;
    }
    studio_state.step = at;
    studio_state.focus = false;
    studio_state.view = VIEW_MEMORY;
    int line = vm->trace[at].line;
    buffer_move_to(&studio_state.ed.buf, (TextPos){line - 1, 0}, false);
    studio_state.ed.suggesting = false;
    snprintf(studio_state.status, sizeof studio_state.status, tr(S_STUDIO_HIT), line, at + 1, vm->trace_count);
}

void studio_run_mission(App *app)
{
    tutorial_event(&app->tutorial, TE_RUN);
    if (!studio_take_source()) {
        beeper_play(&app->beeper, BEEP_FAULT);
        return;
    }
    mission_check(studio_active_mission(), studio_source, &studio_state.report);
    studio_state.has_report = true;
    studio_state.edited = false;
    if (studio_state.catalog_idx < 0) {
        brain_record(progress(), studio_state.mission, &studio_state.report);
    }
    bool passed = studio_state.report.status == MISSION_PASSED;
    tutorial_event(&app->tutorial, passed ? TE_PASS : failure_event(mission_mistake(&studio_state.report)));
    studio_check_source();
    if (passed) {
        studio_state.step = 0;
        if (studio_state.catalog_idx < 0) {
            studio_state.view = studio_state.view == VIEW_MISSION ? VIEW_LESSON : studio_state.view; /* why it worked */
        }
        reward(app);
    } else {
        studio_state.view = studio_state.view == VIEW_LESSON ? VIEW_MISSION : studio_state.view;
        /* a failure is worth seeing where it happened */
        bool stopped = studio_state.report.status == MISSION_VM_ERROR || studio_state.report.status == MISSION_LEAKED;
        int last = memory_steps(&studio_state.report) - 1;
        studio_state.step = stopped && last > 0 ? last : 0;
        beeper_play(&app->beeper, BEEP_FAULT);
        snprintf(studio_state.status, sizeof studio_state.status, "%s", tr(S_STUDIO_FAIL));
    }
    if (studio_state.points.count && !app->tutorial.on && studio_state.report.vm.trace_count) {
        studio_jump_point(-1, false);
    }
    if (studio_state.catalog_idx < 0) {
        studio_save_progress();
    }
}
