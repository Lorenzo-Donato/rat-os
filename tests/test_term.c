/* The grid, the font, the palette, the preferences and the text buffer. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "core/buffer.h"
#include "battle/difficulty.h"
#include "core/i18n.h"
#include "core/prefs.h"
#include "term/font.h"
#include "term/grid.h"
#include "term/palette.h"
#include "term/utf8.h"
#include "test.h"
#include "main_tests.h"

void test_utf8(void)
{
    uint32_t cp;
    CHECK(utf8_decode("A", &cp) == 1 && cp == 'A');
    CHECK(utf8_decode("\xc3\xa3", &cp) == 2 && cp == 0xE3);         /* ã */
    CHECK(utf8_decode("\xe2\x94\x80", &cp) == 3 && cp == 0x2500);   /* ─ */
    CHECK(utf8_decode("\xf0\x9f\x90\x80", &cp) == 4 && cp == 0x1F400); /* 🐀 */
    CHECK(utf8_decode("", &cp) == 0);
    CHECK(utf8_decode("\xff", &cp) == 1 && cp == UTF8_REPLACEMENT);
    CHECK(utf8_decode("\xc3", &cp) == 1 && cp == UTF8_REPLACEMENT); /* truncated */
    CHECK(utf8_decode("\xc0\xaf", &cp) == 1 && cp == UTF8_REPLACEMENT); /* overlong */
    CHECK(utf8_length("memória") == 7);

    char buf[8];
    const uint32_t samples[] = {'x', 0xE7, 0x2591, 0x1F400};
    for (size_t i = 0; i < sizeof samples / sizeof samples[0]; i++) {
        size_t n = utf8_encode(samples[i], buf);
        CHECK(utf8_decode(buf, &cp) == n && cp == samples[i]);
    }
}

void test_grid(void)
{
    Grid g;
    CHECK(grid_init(&g, 10, 3));
    Style s = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);

    CHECK(grid_print(&g, 1, 0, "pão", s) == 3);
    CHECK(grid_at(&g, 1, 0)->cp == 'p');
    CHECK(grid_at(&g, 2, 0)->cp == 0xE3);
    CHECK(grid_at(&g, 3, 0)->cp == 'o');
    CHECK(grid_at(&g, 3, 0)->style.fg == PAL_AMBER);

    /* clipping: writing past the edge is safe and reports the full width */
    CHECK(grid_print(&g, 8, 1, "ratos", s) == 5);
    CHECK(grid_at(&g, 9, 1)->cp == 'a');
    CHECK(grid_at(&g, 10, 1) == NULL);
    CHECK(grid_at(&g, -1, 0) == NULL);
    grid_put(&g, 99, 99, 'x', s); /* must not crash */

    CHECK(grid_print_n(&g, 0, 2, "abcdef", 2, s) == 2);
    CHECK(grid_at(&g, 2, 2)->cp == ' ');

    grid_box(&g, 0, 0, 10, 3, BOX_SINGLE, s);
    CHECK(grid_at(&g, 0, 0)->cp == 0x250C);
    CHECK(grid_at(&g, 9, 2)->cp == 0x2518);
    CHECK(grid_at(&g, 5, 0)->cp == 0x2500);
    CHECK(grid_at(&g, 0, 1)->cp == 0x2502);

    grid_window(&g, 0, 0, 10, 3, "MEM", BOX_DOUBLE, s);
    CHECK(grid_at(&g, 3, 0)->cp == 'M');
    CHECK(grid_at(&g, 2, 0)->cp == ' ');
    CHECK(grid_at(&g, 4, 1)->cp == ' '); /* interior cleared */

    grid_clear(&g, s);
    const char *const pixels[] = {"#.#", "##."};
    grid_pixels(&g, 0, 0, pixels, 2, s);
    CHECK(grid_at(&g, 0, 0)->cp == 0x2588); /* both */
    CHECK(grid_at(&g, 1, 0)->cp == 0x2584); /* bottom only */
    CHECK(grid_at(&g, 2, 0)->cp == 0x2580); /* top only */

    grid_free(&g);
    CHECK(g.cells == NULL);
    CHECK(!grid_init(&g, 0, 5));
}

void test_font(void)
{
    /* everything the interface draws must exist in the embedded font */
    const uint32_t needed[] = {
        'A', 'z', '0', '~', 0xE3, 0xE7, 0xE9, 0xF5, 0xC7, 0xB0, 0xB7,
        0x2500, 0x2502, 0x250C, 0x2510, 0x2514, 0x2518, 0x2550, 0x2551, 0x2554,
        0x2580, 0x2584, 0x2588, 0x2591, 0x2592, 0x2593,
    };
    for (size_t i = 0; i < sizeof needed / sizeof needed[0]; i++) {
        CHECK(font_has_glyph(needed[i]));
    }
    CHECK(!font_has_glyph(0x1F400));
    CHECK(font_glyph_index(0x1F400) == font_glyph_index('?'));
    CHECK(font_glyph_index('A') != font_glyph_index('B'));
    /* the full block is fully lit */
    const uint8_t *block = font_glyph_rows(font_glyph_index(0x2588));
    CHECK(block[0] == 0xFF && block[FONT_CELL_H - 1] == 0xFF);
}

void test_strings_in_font(void)
{
    /* every translated string must render with real glyphs, no '?' fallbacks */
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int id = 0; id < S_COUNT; id++) {
            const char *s = tr((StrId)id);
            CHECK(s != NULL && s[0] != 0);
            uint32_t cp;
            size_t used;
            while ((used = utf8_decode(s, &cp)) > 0) {
                s += used;
                if (!font_has_glyph(cp)) {
                    fprintf(stderr, "  string %d (%s) uses U+%04X, missing from the font\n",
                            id, i18n_lang_code((Lang)lang), (unsigned)cp);
                    CHECK(font_has_glyph(cp));
                }
            }
        }
    }
    i18n_set_lang(LANG_PT);
}

static double luminance(Rgb c)
{
    const double part[3] = {c.r / 255.0, c.g / 255.0, c.b / 255.0};
    const double weight[3] = {0.2126, 0.7152, 0.0722};
    double sum = 0.0;
    for (int i = 0; i < 3; i++) {
        sum += weight[i] * (part[i] <= 0.04045 ? part[i] / 12.92 : pow((part[i] + 0.055) / 1.055, 2.4));
    }
    return sum;
}

/* Every color used for text reads well on the background (WCAG AA). */
static void test_contrast(void)
{
    for (int high = 0; high < 2; high++) {
        double bg = luminance(palette_rgb(PAL_BG, high != 0));
        for (int c = PAL_DIM; c < PAL_COUNT; c++) {
            double ratio = (luminance(palette_rgb((PaletteIndex)c, high != 0)) + 0.05) / (bg + 0.05);
            CHECK(ratio >= (high ? 7.0 : 4.5));
        }
    }
}

void test_palette(void)
{
    test_contrast();
    Rgb bg = palette_rgb(PAL_BG, false);
    CHECK(bg.r == 0x08 && bg.g == 0x0C && bg.b == 0x09);
    Rgb amber = palette_rgb(PAL_AMBER, false);
    CHECK(amber.r == 0xE9 && amber.g == 0xB4 && amber.b == 0x5F);
    Rgb hc = palette_rgb(PAL_SIGNAL, true);
    CHECK(hc.r == 0xFF && hc.g == 0xFF && hc.b == 0xFF);
}

void test_prefs(void)
{
    const char *path = "ratos_test_prefs.ini";
    Preferences saved = {{.crt = false, .crt_rest = false, .reduce_motion = true, .high_contrast = true,
                          .audio = false, .music = false, .ctrl_keys = true, .crt_level = 3, .window_scale = 1,
                          .volume = 3, .music_volume = 2, .sfx_volume = 9, .music_mode = 2, .music_intensity = 0}, LANG_EN};
    CHECK(prefs_save(path, &saved));

    Preferences loaded = {{.crt = true, .crt_rest = true, .reduce_motion = false, .high_contrast = false,
                           .audio = true, .music = true, .ctrl_keys = false, .crt_level = 2, .window_scale = 0,
                           .volume = 8, .music_volume = 8, .sfx_volume = 10, .music_mode = 0, .music_intensity = 1}, LANG_PT};
    CHECK(prefs_load(path, &loaded));
    CHECK(loaded.settings.crt == false);
    CHECK(loaded.settings.crt_rest == false);
    CHECK(loaded.settings.reduce_motion == true);
    CHECK(loaded.settings.high_contrast == true);
    CHECK(loaded.settings.audio == false && loaded.settings.ctrl_keys);
    CHECK(loaded.settings.music == false && loaded.settings.volume == 3);
    CHECK(loaded.settings.music_volume == 2 && loaded.settings.sfx_volume == 9);
    CHECK(loaded.settings.music_mode == 2 && loaded.settings.music_intensity == 0);
    CHECK(loaded.settings.crt_level == 3 && loaded.settings.window_scale == 1);
    CHECK(loaded.lang == LANG_EN);

    /* damaged lines are skipped; unknown keys are ignored */
    FILE *f = fopen(path, "w");
    CHECK(f != NULL);
    if (f != NULL) {
        fprintf(f, "crt=maybe\naudio=0\nmusic=0\nvolume=99\nmusic_volume=99\nsfx_volume=4\nfuture_key=1\nlang=klingon\ncrt_level=9\nwindow_scale=2x\n# comment\n");
        fclose(f);
    }
    Preferences bad = {{.crt = true, .crt_rest = true, .reduce_motion = false, .high_contrast = false,
                        .audio = true, .music = true, .ctrl_keys = false, .crt_level = 2, .window_scale = 0,
                        .volume = 8, .music_volume = 8, .sfx_volume = 10}, LANG_PT};
    CHECK(prefs_load(path, &bad));
    CHECK(bad.settings.crt == true);      /* bad value keeps default */
    CHECK(bad.settings.crt_level == 2 && bad.settings.window_scale == 0);
    CHECK(bad.settings.audio == false);   /* good value applied */
    CHECK(bad.settings.music == false);   /* good value applied */
    CHECK(bad.settings.volume == 8);      /* out of range keeps default */
    CHECK(bad.settings.music_volume == 8); /* out of range keeps default */
    CHECK(bad.settings.sfx_volume == 4);  /* good value applied */
    CHECK(bad.settings.crt_rest);         /* a file from before it existed keeps the default */
    CHECK(bad.lang == LANG_PT);           /* unknown language keeps default */

    CHECK(!prefs_load("ratos_no_such_file.ini", &bad));
    remove(path);
}

void test_hints(void)
{
    /* from the idea to part of the code, one at a time, and around */
    HintLevel hint = HINT_OFF;
    for (int i = 1; i <= HINT_PARTIAL; ++i) {
        hint = hint_next(hint, LEVEL_BEGINNER);
        CHECK((int)hint == i);
        CHECK((int)hint_before(hint, LEVEL_BEGINNER) == i - 1);
    }
    CHECK(hint_next(hint, LEVEL_INTERMEDIATE) == HINT_OFF);
    CHECK(hint_next(HINT_CONCEPT, LEVEL_ADVANCED) == HINT_STRUCTURE);
    CHECK(hint_before(HINT_STRUCTURE, LEVEL_ADVANCED) == HINT_CONCEPT);
    CHECK(hint_next(HINT_OFF, LEVEL_PURIST) == HINT_STRUCTURE);
    CHECK(hint_next(HINT_STRUCTURE, LEVEL_PURIST) == HINT_OFF);
    CHECK(level_rules(LEVEL_BEGINNER)->hints && !level_rules(LEVEL_PURIST)->hints);
}

void test_buffer(void)
{
    static Buffer b; /* large */
    CHECK(buffer_init(&b));
    CHECK(buffer_line_count(&b) == 1);

    /* typing, including accented letters */
    CHECK(buffer_insert_codepoint(&b, 'i'));
    CHECK(buffer_insert_codepoint(&b, 0xE3));
    CHECK(buffer_line_length(&b, 0) == 2);
    CHECK(strcmp(buffer_line(&b, 0), "i\xc3\xa3") == 0);
    buffer_move_home(&b, false);
    CHECK(buffer_insert_codepoint(&b, 'x'));
    CHECK(strcmp(buffer_line(&b, 0), "xi\xc3\xa3") == 0);

    /* newline keeps indentation */
    buffer_set_text(&b, "  int a;");
    buffer_move_end(&b, false);
    CHECK(buffer_newline(&b));
    CHECK(buffer_line_count(&b) == 2);
    CHECK(strcmp(buffer_line(&b, 1), "  ") == 0);
    CHECK(b.row == 1 && b.col == 2);

    /* backspace at column 0 joins with the line above */
    buffer_set_text(&b, "int a;");
    buffer_move_end(&b, false);
    CHECK(buffer_newline(&b));
    CHECK(buffer_line_count(&b) == 2);
    CHECK(buffer_backspace(&b));
    CHECK(buffer_line_count(&b) == 1);
    CHECK(strcmp(buffer_line(&b, 0), "int a;") == 0);

    /* delete at the end of a line joins the next one */
    buffer_set_text(&b, "ab\ncd");
    buffer_move_end(&b, false);
    CHECK(buffer_delete(&b));
    CHECK(buffer_line_count(&b) == 1);
    CHECK(strcmp(buffer_line(&b, 0), "abcd") == 0);

    /* delete inside a line removes one codepoint, not one byte */
    buffer_set_text(&b, "a\xc3\xa3z");
    buffer_move_right(&b, false);
    CHECK(buffer_delete(&b));
    CHECK(strcmp(buffer_line(&b, 0), "az") == 0);

    /* undo walks back through the edits; a word typed in one go is one */
    buffer_set_text(&b, "abc");
    buffer_move_end(&b, false);
    CHECK(buffer_insert_codepoint(&b, 'd'));
    CHECK(buffer_insert_codepoint(&b, 'e'));
    CHECK(strcmp(buffer_line(&b, 0), "abcde") == 0);
    CHECK(buffer_insert_codepoint(&b, ';'));
    CHECK(buffer_undo(&b));
    CHECK(strcmp(buffer_line(&b, 0), "abcde") == 0);
    CHECK(buffer_undo(&b));
    CHECK(strcmp(buffer_line(&b, 0), "abc") == 0);
    CHECK(b.col == 3);

    /* round trip through text */
    buffer_set_text(&b, "int main(void)\r\n{\n    return 0;\n}\n");
    CHECK(buffer_line_count(&b) == 5);
    char out[256];
    size_t n = buffer_get_text(&b, out, sizeof out);
    CHECK(n == strlen(out));
    CHECK(strcmp(out, "int main(void)\n{\n    return 0;\n}\n") == 0);

    /* cursor stays inside the text */
    buffer_move_up(&b, false);
    buffer_move_up(&b, false);
    buffer_move_up(&b, false);
    CHECK(b.row == 0);
    buffer_move_left(&b, false);
    CHECK(b.col == 0);

    buffer_free(&b);
}
