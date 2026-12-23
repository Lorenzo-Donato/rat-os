#include <stdio.h>
#include <string.h>

#include "app/keys.h"
#include "core/guide.h"
#include "core/i18n.h"
#include "core/story.h"
#include "scenes/scenes.h"
#include "scenes/split.h"
#include "term/utf8.h"

/* Story Mode Hub & CRT Cutscene Engine ("Crônicas do Setor 7"):
 * Linear, dramatic, pedagogically balanced battle campaign progressing from
 * basic movement up to full BFS pathfinding and full colony warfare. */

typedef enum {
    ST_HUB = 0,
    ST_CUTSCENE_INTRO,
    ST_CUTSCENE_EPILOGUE,
} StoryView;

static StoryView view = ST_HUB;
static int cut_chapter = 0;
static int cut_beat = 0;
static double cut_clock = 0.0;
static char story_notice[160];
static SplitDrag story_split;

static Style ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

static int story_left_w(const Grid *g)
{
    int def_w = g->cols >= 100 ? 48 : g->cols / 2;
    int max_w = g->cols - 34;
    if (max_w < 30) max_w = 30;
    return split_resolve(&story_split, def_w, 30, max_w);
}

static PaletteIndex mood_color(StoryMood m)
{
    switch (m) {
    case STORY_MOOD_ALERT: return PAL_FAULT;
    case STORY_MOOD_TENSE: return PAL_AMBER;
    case STORY_MOOD_TRIUMPH: return PAL_SIGNAL;
    default: return PAL_PHOSPHOR;
    }
}

static void start_cutscene(StoryView kind, int chapter)
{
    view = kind;
    cut_chapter = chapter;
    cut_beat = 0;
    cut_clock = 0.0;
}

void story_enter(App *app)
{
    (void)app;
    story_set_active(-1);
    story_notice[0] = 0;
    StoryProgress *p = story_progress();
    if (p->selected < 0 || p->selected >= story_count()) {
        p->selected = p->unlocked;
    }
    if (p->pending_epilogue >= 0 && p->pending_epilogue < story_count()) {
        int done_cap = p->pending_epilogue;
        p->pending_epilogue = -1;
        start_cutscene(ST_CUTSCENE_EPILOGUE, done_cap);
    } else {
        view = ST_HUB;
    }
}

static void cutscene_update(App *app, double dt)
{
    cut_clock += dt;
    const StoryDrama *dr = story_drama_at(cut_chapter);
    const StoryBeat *beat = (view == ST_CUTSCENE_EPILOGUE) ? &dr->epilogue : &dr->intro[cut_beat];
    Lang lang = i18n_lang();
    int total_chars = (int)utf8_length(beat->text[lang]);
    bool full = app->settings.reduce_motion || cut_clock * 46.0 >= (double)total_chars;

    if (IsKeyPressed(KEY_ESCAPE)) {
        beeper_play(&app->beeper, BEEP_KEY);
        if (view == ST_CUTSCENE_INTRO) {
            view = ST_HUB;
            arena_open_story(app, cut_chapter);
        } else {
            view = ST_HUB;
        }
        key_discard_text();
        return;
    }

    if (key_enter() || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_RIGHT) || app->pointer.pressed) {
        if (!full) {
            cut_clock = 999.0; /* reveal full beat immediately */
            beeper_play(&app->beeper, BEEP_KEY);
        } else if (view == ST_CUTSCENE_INTRO) {
            if (cut_beat + 1 < STORY_INTRO_BEATS) {
                cut_beat++;
                cut_clock = 0.0;
                beeper_play(&app->beeper, BEEP_TICK);
            } else {
                view = ST_HUB;
                beeper_play(&app->beeper, BEEP_TICK);
                arena_open_story(app, cut_chapter);
            }
        } else {
            view = ST_HUB;
            beeper_play(&app->beeper, BEEP_TICK);
        }
    }
    key_discard_text();
}

void story_update(App *app, double dt)
{
    if (view != ST_HUB) {
        cutscene_update(app, dt);
        return;
    }
    StoryProgress *p = story_progress();
    int count = story_count();
    {
        const Grid *g = &app->grid;
        int lw = story_left_w(g);
        int max_w = g->cols - 34;
        if (split_v_update(&story_split, &app->pointer, g->cols, lw,
                           1, g->rows - 3, 30, max_w < 30 ? 30 : max_w, false)) {
            return;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        app->next_scene = SCENE_DESK;
        return;
    }
    if (key_hit(KEY_UP) && p->selected > 0) {
        p->selected--;
        story_notice[0] = 0;
        beeper_play(&app->beeper, BEEP_KEY);
        tutorial_event(&app->tutorial, TE_STORY_SELECT);
    } else if (key_hit(KEY_DOWN) && p->selected + 1 < count) {
        p->selected++;
        story_notice[0] = 0;
        beeper_play(&app->beeper, BEEP_KEY);
        tutorial_event(&app->tutorial, TE_STORY_SELECT);
    } else if (IsKeyPressed(KEY_G) && !key_ctrl()) {
        beeper_play(&app->beeper, BEEP_TICK);
        guide_open(app, GUIDE_MOD_STORY, false);
    } else if (IsKeyPressed(KEY_C) && !key_ctrl()) {
        if (story_is_unlocked(p, p->selected)) {
            beeper_play(&app->beeper, BEEP_TICK);
            start_cutscene(ST_CUTSCENE_INTRO, p->selected);
        } else {
            snprintf(story_notice, sizeof story_notice, "%s", tr(S_ST_LOCKED));
            beeper_play(&app->beeper, BEEP_FAULT);
        }
    } else if (IsKeyPressed(KEY_U) && !key_ctrl()) {
        p->unlocked = count - 1;
        story_save();
        snprintf(story_notice, sizeof story_notice, "%s", tr(S_ST_UNLOCKED_ALL));
        beeper_play(&app->beeper, BEEP_TICK);
    } else if (key_enter() || IsKeyPressed(KEY_SPACE)) {
        if (!story_is_unlocked(p, p->selected)) {
            snprintf(story_notice, sizeof story_notice, "%s", tr(S_ST_LOCKED));
            beeper_play(&app->beeper, BEEP_FAULT);
        } else {
            story_save();
            beeper_play(&app->beeper, BEEP_TICK);
            /* First time or normal play runs dramatic intro cutscene; Shift+Enter skips straight in */
            if (!key_shift() && !app->tutorial.on && app->start.script == NULL) {
                start_cutscene(ST_CUTSCENE_INTRO, p->selected);
            } else {
                arena_open_story(app, p->selected);
            }
        }
    }
    key_discard_text();
}

static int draw_multiline(Grid *g, int x, int y, int max_w, const char *text, Style st)
{
    int rows = 0;
    const char *p = text;
    while (*p != 0) {
        const char *nl = strchr(p, '\n');
        int len = nl ? (int)(nl - p) : (int)strlen(p);
        char line[160];
        if (len >= (int)sizeof line) len = (int)sizeof line - 1;
        memcpy(line, p, (size_t)len);
        line[len] = 0;
        grid_print_n(g, x, y + rows, line, max_w, st);
        rows++;
        if (!nl) break;
        p = nl + 1;
    }
    return rows;
}

/* The bar over a transmission: whose it is, and how far it went. */
static void draw_cutscene_bar(Grid *g, const StoryChapter *ch, PaletteIndex accent, Lang lang)
{
    Style bar = style_of(PAL_BG, accent, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    char hdr[140];
    snprintf(hdr, sizeof hdr, " %s  \xc2\xb7  %s",
             view == ST_CUTSCENE_EPILOGUE
                 ? (lang == LANG_EN ? "TRANSMISSION // EPILOGUE" : "TRANSMISSÃO // EPÍLOGO")
                 : (lang == LANG_EN ? "TRANSMISSION // CHAPTER BRIEFING" : "TRANSMISSÃO // CENA DO CAPÍTULO"),
             ch->title[lang]);
    grid_print_n(g, 1, 0, hdr, g->cols - 16, bar);

    /* Beat progress dots */
    if (view == ST_CUTSCENE_INTRO) {
        int dx = g->cols - 10;
        for (int i = 0; i < STORY_INTRO_BEATS; i++) {
            grid_print(g, dx + i * 2, 0, i <= cut_beat ? "\xe2\x97\x8f" : "\xe2\x97\x8b", bar);
        }
    }
}

static void draw_signal(Grid *g, int x, int y, int box_w, bool still)
{
    int phase = still ? 0 : (int)(cut_clock * 12.0);
    char wave[64];
    int wlen = box_w - 8;
    if (wlen > 56) wlen = 56;
    for (int i = 0; i < wlen; i++) {
        int k = (i + phase) % 12;
        wave[i] = (k == 0 || k == 6) ? '^' : (k == 3 || k == 9) ? '~' : '-';
    }
    wave[wlen] = 0;
    grid_print(g, x, y, wave, ink(PAL_DIM));
}

/* The first characters of a text, for the typewriter. */
static void copy_shown(const char *text, int shown, char *out, size_t size)
{
    size_t bytes = 0;
    uint32_t cp;
    for (int i = 0; i < shown && *text != 0; i++) {
        size_t step = utf8_decode(text, &cp);
        if (bytes + step >= size) break;
        memcpy(out + bytes, text, step);
        bytes += step;
        text += step;
    }
    out[bytes] = 0;
}

static void cutscene_draw(App *app)
{
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    const StoryChapter *ch = story_at(cut_chapter);
    const StoryDrama *dr = story_drama_at(cut_chapter);
    const StoryBeat *beat = (view == ST_CUTSCENE_EPILOGUE) ? &dr->epilogue : &dr->intro[cut_beat];
    PaletteIndex accent = mood_color(beat->mood);

    grid_clear(g, ink(PAL_PHOSPHOR));

    draw_cutscene_bar(g, ch, accent, lang);

    int box_w = g->cols - 8;
    if (box_w > 86) box_w = 86;
    int bx = (g->cols - box_w) / 2;
    int by = 3;
    int bh = g->rows - 6;
    grid_window(g, bx, by, box_w, bh, beat->callsign[lang], BOX_DOUBLE, ink(accent));

    const int sig_y = by + 2;
    draw_signal(g, bx + 4, sig_y, box_w, app->settings.reduce_motion);

    /* Scene ASCII art */
    int art_y = sig_y + 2;
    int art_h = draw_multiline(g, bx + 4, art_y, box_w - 8, story_art_at(beat->art_id), ink(accent));

    /* Speaker & dramatic typewriter dialogue */
    int dlg_y = art_y + art_h + 2;
    grid_hline(g, bx + 3, dlg_y - 1, box_w - 6, 0x2500, ink(PAL_DIM));
    char spk[64];
    snprintf(spk, sizeof spk, "[ %s ]", beat->speaker);
    grid_print(g, bx + 4, dlg_y, spk, ink(PAL_AMBER));

    const char *full_text = beat->text[lang];
    int total_chars = (int)utf8_length(full_text);
    int shown = app->settings.reduce_motion ? total_chars : (int)(cut_clock * 46.0);
    if (shown > total_chars) shown = total_chars;

    char partial[512];
    copy_shown(full_text, shown, partial, sizeof partial);
    grid_print_wrapped(g, bx + 4, dlg_y + 2, box_w - 8, 5, partial, ink(PAL_SIGNAL));

    /* Action CTA at bottom of frame */
    int cta_y = by + bh - 2;
    bool blink = app->settings.reduce_motion || ((int)(cut_clock * 3.0) % 2 == 0);
    if (shown >= total_chars && blink) {
        const char *cta = (view == ST_CUTSCENE_INTRO && cut_beat + 1 == STORY_INTRO_BEATS)
            ? (lang == LANG_EN ? "\xe2\x96\xb8 [Enter / Space] Launch Mission!" : "\xe2\x96\xb8 [Enter / Espaço] Iniciar Missão!")
            : (lang == LANG_EN ? "\xe2\x96\xb8 [Enter / Space] Continue" : "\xe2\x96\xb8 [Enter / Espaço] Continuar");
        grid_print_n(g, bx + 4, cta_y, cta, box_w - 8, ink(PAL_AMBER));
    }

    const Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar_dim);
    grid_print_n(g, 1, g->rows - 1,
                 lang == LANG_EN ? "Enter/Space advance  Esc skip cutscene"
                                 : "Enter/Espaço avançar  Esc pular cutscene",
                 g->cols - 2, bar_dim);
}

static void draw_chapter_row(Grid *g, const StoryProgress *p, int i, int y, int left_w, Lang lang)
{
    const StoryChapter *c = story_at(i);
    bool done = story_is_cleared(p, i);
    bool open = story_is_unlocked(p, i);
    bool sel = (i == p->selected);
    const char *mark = done ? "\xe2\x99\xa6" /* ♦ */
                     : open ? "\xe2\x96\xb8" /* ▸ */
                            : "\xc2\xb7";    /* · */
    Style st = sel ? style_of(PAL_BG, open ? PAL_SIGNAL : PAL_AMBER, ATTR_NONE)
             : done ? ink(PAL_SIGNAL)
             : open ? ink(PAL_PHOSPHOR)
                    : ink(PAL_DIM);
    grid_hline(g, 2, y, left_w - 4, ' ', st);
    char line[128];
    snprintf(line, sizeof line, " %s %s", mark, c->title[lang]);
    grid_print_n(g, 2, y, line, left_w - 20, st);
    grid_print_n(g, left_w - 17, y, c->concept[lang], 15, sel ? st : ink(open ? PAL_AMBER : PAL_DIM));
}

static void draw_chapters(Grid *g, const StoryProgress *p, int count, int left_w, int win_h, Lang lang)
{
    grid_window(g, 0, 1, left_w, win_h, tr(S_ST_TITLE), BOX_SINGLE, ink(PAL_PHOSPHOR));
    int act = 0;
    int y = 3;
    for (int i = 0; i < count && y < win_h; i++) {
        const StoryChapter *c = story_at(i);
        if (c->act != act) {
            act = c->act;
            char act_hdr[48];
            snprintf(act_hdr, sizeof act_hdr, lang == LANG_EN ? "-- ACT %d --" : "-- ATO %d --", act);
            grid_print(g, 2, y++, act_hdr, ink(PAL_DIM));
        }
        draw_chapter_row(g, p, i, y, left_w, lang);
        y++;
    }
}

/* The chosen chapter: its briefing, what it asks and the record. */
static void draw_briefing(Grid *g, const StoryProgress *p, int right_x, int right_w, int win_h, Lang lang)
{
    const StoryChapter *sel = story_at(p->selected);
    grid_window(g, right_x, 1, right_w, win_h, sel->title[lang], BOX_SINGLE, ink(PAL_PHOSPHOR));
    int rx = right_x + 2;
    int rw = right_w - 4;
    int ry = 3;

    grid_print(g, rx, ry++, tr(S_ST_BRIEFING), ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 5, sel->briefing[lang], ink(PAL_SIGNAL)) + 1;

    grid_print(g, rx, ry++, tr(S_ST_OBJECTIVE), ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 3, sel->objective[lang], ink(PAL_PHOSPHOR)) + 1;

    grid_print(g, rx, ry++, tr(S_ST_COMMANDS), ink(PAL_AMBER));
    ry += grid_print_wrapped(g, rx, ry, rw, 3, sel->commands[lang], ink(PAL_NOTE)) + 1;

    if (story_is_cleared(p, p->selected)) {
        const StoryRecord *rec = &p->rec[p->selected];
        char rbuf[128];
        if (sel->is_battle) {
            snprintf(rbuf, sizeof rbuf, tr(S_ST_RECORD_BATTLE), rec->wins, rec->best_lead);
        } else {
            snprintf(rbuf, sizeof rbuf, tr(S_ST_RECORD), rec->wins, rec->best_turns);
        }
        ry += grid_print_wrapped(g, rx, ry, rw, 2, rbuf, ink(PAL_SIGNAL)) + 1;
    }

    if (ry + 3 < win_h) {
        grid_print(g, rx, ry++, tr(S_ST_HINT), ink(PAL_DIM));
        grid_print_wrapped(g, rx, ry, rw, 4, sel->hint[lang], ink(PAL_DIM));
    }
}

void story_draw(App *app)
{
    if (view != ST_HUB) {
        cutscene_draw(app);
        return;
    }
    Grid *g = &app->grid;
    Lang lang = i18n_lang();
    const StoryProgress *p = story_progress();
    int count = story_count();
    grid_clear(g, ink(PAL_PHOSPHOR));

    /* Top bar */
    Style bar = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE);
    Style bar_dim = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE);
    grid_hline(g, 0, 0, g->cols, ' ', bar);
    grid_print(g, 1, 0, tr(S_ST_TITLE), bar);
    char prog[64];
    snprintf(prog, sizeof prog, tr(S_ST_PROGRESS), p->cleared, count);
    grid_print(g, g->cols - (int)strlen(prog) - 2, 0, prog, bar_dim);

    int left_w = story_left_w(g);
    int right_x = left_w + 1;
    int right_w = g->cols - right_x;
    int win_h = g->rows - 3;

    draw_chapters(g, p, count, left_w, win_h, lang);
    draw_briefing(g, p, right_x, right_w, win_h, lang);

    split_v_draw(&story_split, g, left_w, 1, g->rows - 3);

    /* Status & help bar */
    if (story_notice[0] != 0) {
        grid_print_n(g, 1, g->rows - 2, story_notice, g->cols - 2, ink(PAL_AMBER));
    }
    grid_hline(g, 0, g->rows - 1, g->cols, ' ', bar_dim);
    grid_print_n(g, 1, g->rows - 1, tr(S_ST_HELP), g->cols - 2, bar_dim);
}
