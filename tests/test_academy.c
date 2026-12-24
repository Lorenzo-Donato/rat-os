/* The tutorial, the Academy's guides and the drawings. */
#include <string.h>

#include "core/diagram.h"
#include "core/files.h"
#include "core/guide.h"
#include "core/mission.h"
#include "core/prefs.h"
#include "core/story.h"
#include "core/tutorial.h"
#include "term/font.h"
#include "term/grid.h"
#include "test.h"
#include "player_tests.h"
#include "vm/vm.h"

static bool speech_fits(Grid *g, const char *text, int cols, int rows)
{
    int used = grid_print_wrapped(g, 0, 0, cols, 40, text, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    if (used > rows || !drawable(text)) {
        fprintf(stderr, "  %d rows of %d: %s\n", used, rows, text);
        return false;
    }
    return true;
}

/* The same first line survives a redraw or a shorter viewport. */
void test_reading(void)
{
    Grid g;
    CHECK(grid_init(&g, 20, 8));
    Style ink = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);
    const char *text = "A\nB\nC\nD\nE\nF\nG\nH\nI\nJ";
    CHECK(grid_print_wrapped(NULL, 0, 0, 12, 20, text, ink) == 10);
    for (int height = 5; height >= 1; height--) {
        grid_clear(&g, ink);
        grid_print_slice(&g, 1, 1, 12, 5, height, text, ink);
        CHECK(grid_at_const(&g, 1, 1)->cp == 'F');
        CHECK(grid_at_const(&g, 1, height)->cp == (uint32_t)('E' + height));
        CHECK(grid_at_const(&g, 1, height + 1)->cp == ' ');
    }
    grid_free(&g);
}

void test_tutorial(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));
    Tutorial t;
    tutorial_start(&t, 0);
    while (tutorial_step(&t) != NULL) {
        const TutorialStep *s = tutorial_step(&t);
        /* a step that may happen anywhere must fit the smallest box */
        TutorialBox b = tutorial_box(&t, s->place == AT_ANY ? AT_STUDIO : s->place, 100, 30);
        int step = t.step;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(s->text[lang] && *s->text[lang] && strlen(s->text[lang]) < 600);
            CHECK(speech_fits(&g, s->text[lang], b.w - 11, tutorial_waits(&t) ? 40 : b.h - 3));
            CHECK(speech_fits(&g, s->ask[lang], b.w - 13, 1));
            CHECK(speech_fits(&g, s->ask[lang], b.w - 4 - 12, 1)); /* folded */
            for (int i = 0; i < s->reaction_count; i++) {
                CHECK(speech_fits(&g, s->reactions[i].text[lang], b.w - 11, b.h - 3));
            }
        }
        CHECK(!tutorial_event(&t, TE_NEVER) && t.step == step);
        for (int i = 0; i < s->reaction_count; i++) {
            CHECK(tutorial_event(&t, s->reactions[i].when) && t.step == step);
            CHECK(tutorial_text(&t, LANG_PT) == s->reactions[i].text[LANG_PT]);
            CHECK(!tutorial_event(&t, s->reactions[i].when)); /* said once */
        }
        t.scroll = 3;
        CHECK(tutorial_event(&t, s->done) && t.step == step + 1 && t.reaction == 0 && t.scroll == 0);
    }
    CHECK(t.step == tutorial_count() && !t.on);
    CHECK(!tutorial_event(&t, TE_CONTINUE) && !tutorial_waits(&t));
    tutorial_start(&t, -7);
    CHECK(tutorial_step(&t) == NULL && tutorial_floor(&t, AT_STUDIO, 27) == 27);

    /* folded, the box gives the scene its rows back */
    tutorial_start(&t, 1);
    const TutorialBox wide = tutorial_box(&t, AT_STUDIO, 144, 48);
    CHECK(wide.w == 104 && wide.y == tutorial_floor(&t, AT_STUDIO, 45));
    const TutorialBox arena = tutorial_box(&t, AT_ARENA, 136, 42);
    CHECK(arena.x + arena.w == 136 && arena.y == tutorial_floor(&t, AT_ARENA, 40));
    int open = tutorial_floor(&t, AT_STUDIO, 27);
    t.folded = true;
    CHECK(tutorial_floor(&t, AT_STUDIO, 27) == 26 && open < 20);
    CHECK(tutorial_floor(&t, AT_ARENA, 28) == 27);
    grid_free(&g);
}

void test_guide_and_tracks(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));

    /* All multi-track live tutorials fit cleanly in 100x30 and advance to completion */
    for (int trk = 0; trk < TRACK_COUNT; trk++) {
        Tutorial t;
        tutorial_start_track(&t, (TutorialTrack)trk, 0, trk != TRACK_CLASSIC);
        CHECK(tutorial_track_count((TutorialTrack)trk) > 0);
        int seen = 0;
        while (tutorial_step(&t) != NULL) {
            const TutorialStep *s = tutorial_step(&t);
            TutorialBox b = tutorial_box(&t, s->place == AT_ANY ? AT_STUDIO : s->place, 100, 30);
            for (int lang = 0; lang < LANG_COUNT; lang++) {
                CHECK(s->text[lang] && *s->text[lang] && strlen(s->text[lang]) < 600);
                CHECK(speech_fits(&g, s->text[lang], b.w - 11, tutorial_waits(&t) ? 40 : b.h - 3));
                CHECK(speech_fits(&g, s->ask[lang], b.w - 13, 1));
                CHECK(speech_fits(&g, s->ask[lang], b.w - 4 - 12, 1));
            }
            CHECK(tutorial_event(&t, s->done));
            seen++;
        }
        CHECK(seen == tutorial_track_count((TutorialTrack)trk) && !t.on);
    }

    /* Academy modules, diagrams, cards and interactive mini-challenges */
    CHECK(guide_module_count() == GUIDE_MODULES && GUIDE_MODULES == 10);
    int quiz_count = 0;
    int tour_count = 0;
    int sandbox_count = 0;
    int whiteboard_count = 0;
    for (int i = 0; i < guide_module_count(); i++) {
        const GuideModule *m = guide_module(i);
        CHECK(m != NULL && m->id != NULL && m->card_count > 0 && m->card_count <= GUIDE_MAX_CARDS);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(m->title[lang] && drawable(m->title[lang]));
            CHECK(m->subtitle[lang] && drawable(m->subtitle[lang]));
            CHECK(m->summary[lang] && drawable(m->summary[lang]));
        }
        for (int c = 0; c < m->card_count; c++) {
            const GuideCard *card = &m->cards[c];
            for (int lang = 0; lang < LANG_COUNT; lang++) {
                CHECK(card->heading[lang] && drawable(card->heading[lang]));
                CHECK(card->body[lang] && drawable(card->body[lang]));
                if (card->diagram[lang] != NULL) {
                    CHECK(drawable(card->diagram[lang]));
                }
            }
            if (card->has_whiteboard) {
                whiteboard_count++;
                CHECK(card->whiteboard > DIAG_NONE && card->whiteboard < DIAG_COUNT);
            }
            if (card->quiz.has_quiz) {
                quiz_count++;
                CHECK(card->quiz.correct >= 0 && card->quiz.correct < GUIDE_QUIZ_CHOICES);
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(drawable(card->quiz.question[lang]));
                    CHECK(drawable(card->quiz.ok_reply[lang]));
                    CHECK(drawable(card->quiz.wrong_reply[lang]));
                    for (int k = 0; k < GUIDE_QUIZ_CHOICES; k++) {
                        CHECK(drawable(card->quiz.choices[k][lang]));
                    }
                }
            }
            if (card->launches_tour) {
                tour_count++;
                CHECK(card->tour >= 0 && card->tour < TRACK_COUNT);
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(card->tour_cta[lang] && drawable(card->tour_cta[lang]));
                }
            }
            if (card->launches_sandbox) {
                sandbox_count++;
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(card->tour_cta[lang] && drawable(card->tour_cta[lang]));
                }
            }
        }
    }
    CHECK(quiz_count >= 7 && tour_count == TRACK_COUNT && sandbox_count >= 1 && whiteboard_count >= 8);

    /* Familiarity check-in questions (Terminal, Editor, Coding) & all 3x3x3 recommendations */
    for (int q = 0; q < GUIDE_CHECKIN_QUESTIONS; q++) {
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(guide_checkin_question(q, (Lang)lang)));
            for (int lv = 0; lv < FAMILIARITY_LEVELS; lv++) {
                CHECK(drawable(guide_checkin_choice(q, lv, (Lang)lang)));
                CHECK(drawable(guide_level_short(q, lv, (Lang)lang)));
            }
        }
    }
    for (int tl = 0; tl < FAMILIARITY_LEVELS; tl++) {
        for (int el = 0; el < FAMILIARITY_LEVELS; el++) {
            for (int cl = 0; cl < FAMILIARITY_LEVELS; cl++) {
                GuideRecommendation rec = guide_recommend(tl, el, cl);
                CHECK(rec.start_module >= 0 && rec.start_module < GUIDE_MODULES);
                CHECK(rec.recommended != 0);
                for (int lang = 0; lang < LANG_COUNT; lang++) {
                    CHECK(rec.badge[lang] && drawable(rec.badge[lang]));
                    CHECK(rec.welcome[lang] && drawable(rec.welcome[lang]));
                }
            }
        }
    }
    CHECK(guide_recommend(0, 0, 0).start_module == GUIDE_MOD_PROGRAMMING);
    CHECK(guide_recommend(0, 0, 0).suggested_level == LEVEL_BEGINNER);
    CHECK((guide_recommend(0, 0, 0).recommended & (1u << GUIDE_MOD_EDITOR)) != 0);
    CHECK((guide_recommend(0, 0, 0).recommended & (1u << GUIDE_MOD_VISION)) != 0);
    CHECK(guide_recommend(2, 0, 1).start_module == GUIDE_MOD_EDITOR);
    CHECK(guide_recommend(2, 2, 2).start_module == GUIDE_MOD_ARENA);
    CHECK(guide_recommend(2, 2, 2).suggested_level == LEVEL_ADVANCED);

    /* Familiarity preferences round-trip through settings.ini */
    const char *path = "test-prefs-guide.ini";
    file_remove_all(path);
    Preferences out = {0};
    out.lang = LANG_PT;
    out.settings.onboarded = true;
    out.settings.term_level = 1;
    out.settings.editor_level = 2;
    out.settings.code_level = 2;
    CHECK(prefs_save(path, &out));
    Preferences in = {0};
    CHECK(prefs_load(path, &in));
    CHECK(in.settings.onboarded && in.settings.term_level == 1 && in.settings.editor_level == 2 &&
          in.settings.code_level == 2);
    /* the full Handbook: what was chosen, or what the experience suggests in an older file */
    CHECK(!in.settings.handbook_full);
    CHECK(file_write(path, "code_level=2\n") && prefs_load(path, &in) && in.settings.handbook_full);
    CHECK(file_write(path, "code_level=1\n") && prefs_load(path, &in) && !in.settings.handbook_full);
    file_remove_all(path);

    grid_free(&g);
}

void test_en_starters_and_guide(void)
{
    /* All 32 RatStudio missions have bilingual starters that compile cleanly in EN */
    for (int i = 0; i < mission_count(); i++) {
        const Mission *m = mission_at(i);
        const char *pt = mission_starter(m, LANG_PT);
        const char *en = mission_starter(m, LANG_EN);
        CHECK(pt != NULL && en != NULL && pt[0] != 0 && en[0] != 0);
        CHECK(strcmp(pt, en) != 0);
        VmDiag d_pt, d_en;
        bool ok_pt = mission_compiles(m, pt, &d_pt);
        bool ok_en = mission_compiles(m, en, &d_en);
        if (ok_pt != ok_en) {
            fprintf(stderr, "  starter compile mismatch for %s (pt=%d en=%d line=%d)\n", m->id, ok_pt, ok_en, d_en.line);
            CHECK(false);
        }
    }

    /* Story drama cutscenes, ASCII art, and bilingual starter projects */
    for (int i = 0; i < story_count(); i++) {
        const StoryDrama *d = story_drama_at(i);
        CHECK(d != NULL);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(d->win_next[lang]) && d->win_next[lang][0] != 0);
            CHECK(drawable(d->fail_next[lang]) && d->fail_next[lang][0] != 0);
            for (int b = 0; b < STORY_INTRO_BEATS; b++) {
                CHECK(drawable(d->intro[b].speaker) && drawable(d->intro[b].callsign[lang]) &&
                      drawable(d->intro[b].text[lang]));
            }
            CHECK(drawable(d->epilogue.speaker) && drawable(d->epilogue.callsign[lang]) &&
                  drawable(d->epilogue.text[lang]));
        }
        CHECK(drawable(story_art_at(i)));
        Worktree wt_pt, wt_en;
        wt_init(&wt_pt);
        wt_init(&wt_en);
        i18n_set_lang(LANG_PT);
        story_starter_project(i, &wt_pt);
        i18n_set_lang(LANG_EN);
        story_starter_project(i, &wt_en);
        const char *b_pt = wt_read(&wt_pt, "bot.c");
        const char *b_en = wt_read(&wt_en, "bot.c");
        CHECK(b_pt != NULL && b_en != NULL && strcmp(b_pt, b_en) != 0);
        wt_free(&wt_pt);
        wt_free(&wt_en);
    }
    i18n_set_lang(LANG_PT);

    /* Intelligent onboarding starting-point recommender */
    for (int term = 0; term < 3; term++) {
        for (int ed = 0; ed < 3; ed++) {
            for (int code = 0; code < 3; code++) {
                for (int diff = 0; diff < 4; diff++) {
                    GuideStartPlan plan = guide_start_plan(term, ed, code, diff, 0, 0, 0);
                    CHECK(plan.route >= GUIDE_ROUTE_TUTORIAL && plan.route <= GUIDE_ROUTE_CATALOG);
                    for (int lang = 0; lang < LANG_COUNT; lang++) {
                        CHECK(drawable(plan.where[lang]) && plan.where[lang][0] != 0);
                        CHECK(drawable(plan.rationale[lang]) && plan.rationale[lang][0] != 0);
                        CHECK(drawable(plan.next_tip[lang]) && plan.next_tip[lang][0] != 0);
                    }
                }
            }
        }
    }
    /* Editor-shy coder starts with the Fearless Editor Sandbox module */
    GuideStartPlan ed_new = guide_start_plan(1, 0, 1, 1, 0, 0, 0);
    CHECK(ed_new.route == GUIDE_ROUTE_TUTORIAL && ed_new.tutorial_module == GUIDE_MOD_EDITOR);
    /* Purist expert with Studio cleared should be nudged to Arena/Story/Catalog, not basic guide */
    GuideStartPlan expert = guide_start_plan(2, 2, 2, 3, 15, 0, 0);
    CHECK(expert.route == GUIDE_ROUTE_ARENA || expert.route == GUIDE_ROUTE_STORY || expert.route == GUIDE_ROUTE_CATALOG);
}

void test_diagrams(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 32));
    for (int d = DIAG_TYPES; d < DIAG_COUNT; d++) {
        DiagramId id = (DiagramId)d;
        int frames = diagram_frame_count(id);
        CHECK(frames >= 2 && frames <= 6);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            Lang l = (Lang)lang;
            const char *title = diagram_title(id, l);
            CHECK(title && *title && drawable(title));
            for (int f = 0; f < frames; f++) {
                const char *cap = diagram_caption(id, f, l);
                CHECK(cap && *cap && drawable(cap));
                /* Full whiteboard render (Academy): verify every glyph drawn is in the font */
                grid_clear(&g, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
                diagram_draw_full(&g, 2, 2, 86, 10, id, f, l);
                int non_space = 0;
                for (int y = 2; y < 12; y++) {
                    for (int x = 2; x < 88; x++) {
                        uint32_t cp = grid_at_const(&g, x, y)->cp;
                        if (cp != ' ' && cp != 0) {
                            non_space++;
                            if (!font_has_glyph(cp)) {
                                fprintf(stderr, "  diagram %d frame %d full: missing glyph U+%04X\n", d, f, (unsigned)cp);
                                CHECK(false);
                            }
                        }
                    }
                }
                CHECK(non_space > 25);

                /* Compact render (RatStudio Ctrl+E panel): also verify font glyphs */
                grid_clear(&g, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
                diagram_draw_compact(&g, 1, 1, 36, 6, id, f, l);
                int compact_non_space = 0;
                for (int y = 1; y < 7; y++) {
                    for (int x = 1; x < 37; x++) {
                        uint32_t cp = grid_at_const(&g, x, y)->cp;
                        if (cp != ' ' && cp != 0) {
                            compact_non_space++;
                            if (!font_has_glyph(cp)) {
                                fprintf(stderr, "  diagram %d frame %d compact: missing glyph U+%04X\n", d, f, (unsigned)cp);
                                CHECK(false);
                            }
                        }
                    }
                }
                CHECK(compact_non_space > 12);
            }
        }
    }
    /* Key mission -> whiteboard mappings */
    CHECK(diagram_for_mission("tipos") == DIAG_TYPES);
    CHECK(diagram_for_mission("soma_v") == DIAG_ARRAYS);
    CHECK(diagram_for_mission("grade") == DIAG_MATRIX);
    CHECK(diagram_for_mission("endereco") == DIAG_POINTERS);
    CHECK(diagram_for_mission("duplica") == DIAG_DYNAMIC);
    CHECK(diagram_for_mission("mapa_din") == DIAG_MATRIX);
    CHECK(diagram_for_mission("pilha") == DIAG_MEMORY_MAP);
    CHECK(diagram_for_mission("labirinto") == DIAG_BFS);
    CHECK(diagram_for_mission("mdc") == DIAG_TRADEOFFS);
    CHECK(diagram_for_mission("saida") == DIAG_FUNCTIONS);
    CHECK(diagram_for_mission("piramide") == DIAG_PATTERNS);
    CHECK(diagram_for_mission("cofre") == DIAG_THREADS);
    CHECK(diagram_for_mission("portas") == DIAG_BITS);
    CHECK(diagram_for_mission("maquina") == DIAG_CALLBACKS);
    CHECK(diagram_for_mission("colunas") == DIAG_DATA);
    CHECK(diagram_for_mission("inexistente") == DIAG_NONE);
    grid_free(&g);
}
