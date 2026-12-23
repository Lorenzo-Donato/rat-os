/* Headless unit tests for the parts of RatOS that need no window. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/buffer.h"
#include "core/i18n.h"
#include "core/difficulty.h"
#include "core/prefs.h"
#include "core/mission.h"
#include "vm/vm.h"
#include "term/font.h"
#include "term/grid.h"
#include "term/palette.h"
#include "term/utf8.h"

#include "test.h"

int failures = 0;
int checks = 0;

static void test_utf8(void)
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

static void test_grid(void)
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

static void test_font(void)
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

static void test_strings_in_font(void)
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

static void test_palette(void)
{
    test_contrast();
    Rgb bg = palette_rgb(PAL_BG, false);
    CHECK(bg.r == 0x08 && bg.g == 0x0C && bg.b == 0x09);
    Rgb amber = palette_rgb(PAL_AMBER, false);
    CHECK(amber.r == 0xE9 && amber.g == 0xB4 && amber.b == 0x5F);
    Rgb hc = palette_rgb(PAL_SIGNAL, true);
    CHECK(hc.r == 0xFF && hc.g == 0xFF && hc.b == 0xFF);
}

static void test_prefs(void)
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

static void test_hints(void)
{
    /* D goes around: objective, the mission's hint, the API words */
    FieldHint hint = HINT_OFF;
    for (int i = 1; i <= HINT_CODE; ++i) {
        hint = hint_next(hint, LEVEL_BEGINNER, false);
        CHECK((int)hint == i);
        CHECK(hint_next(hint, LEVEL_BEGINNER, true) == HINT_OFF);
    }
    CHECK(hint_next(hint, LEVEL_INTERMEDIATE, false) == HINT_OFF);
    CHECK(hint_next(HINT_CONCEPT, LEVEL_ADVANCED, false) == HINT_API);
    CHECK(hint_next(HINT_OFF, LEVEL_PURIST, false) == HINT_API);
    CHECK(hint_next(HINT_API, LEVEL_PURIST, false) == HINT_OFF);
    CHECK(level_rules(LEVEL_BEGINNER)->hints && !level_rules(LEVEL_PURIST)->hints);
}

static void test_buffer(void)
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

static bool vm_prints(const char *src, const char *expected)
{
    static VmResult r;
    vm_run(src, &r);
    return r.ok && strcmp(r.output, expected) == 0;
}

static bool vm_fails(const char *src, const char *msg_part, int line)
{
    static VmResult r;
    vm_run(src, &r);
    if (r.ok || r.diag.line != line) {
        return false;
    }
    return strstr(r.diag.msg, msg_part) != NULL;
}

/* Bounded, valid C. Compare the interpreter to the host on the same
 * values and retain the seed and program on a mismatch. */
static void test_generated_programs(void)
{
    uint32_t state = 1234567u;
    for (int i = 0; i < 512; i++) {
        state = state * 1664525u + 1013904223u;
        int x = (int)(state % 201u) - 100;
        int y = (int)((state >> 8) % 37u) + 1;
        int n = (int)((state >> 16) % 8u) + 1;
        char code[512], want[32];
        int expected = 0;
        for (int k = 0; k < n; k++) {
            int v = x + k * y;
            expected += v < 0 ? v % y : v / y;
        }
        snprintf(code, sizeof code,
            "int main(void) { int a[%d]; int s = 0; int *p = a;"
            "for (int i = 0; i < %d; i++) { a[i] = %d + i * %d;"
            "int v = %s; s += v < 0 ? v %% %d : v / %d; }"
            "printf(\"%%d\", s); return 0; }", n, n, x, y, i % 2 ? "*(p+i)" : "p[i]", y, y);
        snprintf(want, sizeof want, "%d", expected);
        bool ok = vm_prints(code, want);
        if (!ok) fprintf(stderr, "case %d, expected %s: %s\n", i, want, code);
        CHECK(ok);
        if (!ok) break;
    }
}

static void test_vm(void)
{
    CHECK(vm_prints("int main(void) { signed int x = -4; signed *p = &x; printf(\"%d\", *p); return 0; }", "-4"));
    /* arithmetic, precedence, variables, printf */
    CHECK(vm_prints("int main(void) {\n  int ratos = 2 + 2;\n  printf(\"%d\\n\", ratos * 3 - 4 / 2);\n  return 0;\n}\n", "10\n"));
    CHECK(vm_prints("int main(void) { printf(\"%d %d %%\\n\", 7 % 4, -7 / 2); return 0; }", "3 -3 %\n"));

    /* control flow */
    CHECK(vm_prints("int main(void) {\n int i;\n for (i = 0; i < 3; i = i + 1) { printf(\"%d\", i); }\n printf(\"\\n\");\n return 0;\n}", "012\n"));
    CHECK(vm_prints("int main(void) { int n = 5; int s = 0; while (n > 0) { s = s + n; n = n - 1; } printf(\"%d\\n\", s); return 0; }", "15\n"));
    CHECK(vm_prints("int main(void) { if (1 == 2) printf(\"a\"); else printf(\"b\"); return 0; }", "b"));
    CHECK(vm_prints("int main(void) { return 7; }", ""));

    /* short-circuit: the right side is not evaluated when the left decides */
    CHECK(vm_prints("int main(void) { int x = 0; if (x != 0 && 10 / x > 1) printf(\"sim\"); else printf(\"nao\"); return 0; }", "nao"));

    /* warnings: gcc-style, found while compiling, and the program still runs */
    static VmResult tr;
    vm_run("int main(void) {\n  int a;\n  int b = 2;\n  printf(\"%d\", a + b);\n  int c = 1;\n  return 0;\n}", &tr);
    CHECK(tr.ok && tr.warning_count == 2);
    CHECK(strstr(tr.output, "2") != NULL);
    CHECK(tr.warnings[0].line == 4 && strcmp(tr.warnings[0].msg, "'a' pode não ter sido inicializada") == 0);
    CHECK(tr.warnings[1].line == 5 && strcmp(tr.warnings[1].msg, "'c' foi declarada e nunca lida") == 0);
    vm_run("int main(void) { int x; x = 3; printf(\"%d\", x); return 0; }", &tr);
    CHECK(tr.ok && tr.warning_count == 0);
    char wtext[256];
    vm_format_warning(&tr.warnings[0], "missao.c", wtext, sizeof wtext);
    CHECK(tr.warning_count == 0 && wtext[0] != 0);
    vm_run("int main(void) { int a; int b = 2; printf(\"%d\", a + b); return 0; }", &tr);
    vm_format_warning(&tr.warnings[0], "missao.c", wtext, sizeof wtext);
    CHECK(strcmp(wtext, "missao.c:1:49: aviso: 'a' pode não ter sido inicializada") == 0);

    /* memory trace: each step records the variables visible before it */
    vm_run("int main(void) {\n  int a = 1;\n  int b = a + 2;\n  return b;\n}", &tr);
    CHECK(tr.ok && tr.trace_count == tr.steps && !tr.trace_truncated);
    CHECK(tr.trace[0].line == 1 && tr.trace[0].var_count == 0);   /* the block of main */
    CHECK(tr.trace[1].line == 2 && tr.trace[1].var_count == 0);   /* before 'int a' */
    CHECK(tr.trace[2].line == 3 && tr.trace[2].var_count == 1);   /* a is alive */
    CHECK(strcmp(tr.trace[2].names[0], "a") == 0 && tr.trace[2].values[0] == 1);
    CHECK(tr.trace[3].line == 4 && tr.trace[3].var_count == 2);   /* a and b */
    CHECK(strcmp(tr.trace[3].names[1], "b") == 0 && tr.trace[3].values[1] == 3);
    /* a block's variables stop being alive when the block ends */
    vm_run("int main(void) { { int a = 1; } int b = 2; return b; }", &tr);
    CHECK(tr.ok && tr.trace_count > 0);
    CHECK(tr.trace[tr.trace_count - 1].line == 1 && tr.trace[tr.trace_count - 1].var_count == 1);
    CHECK(strcmp(tr.trace[tr.trace_count - 1].names[0], "b") == 0);
    vm_run("int main(void) { int i; for (i = 0; i < 200; i = i + 1) { } return 0; }", &tr);
    CHECK(tr.ok && tr.trace_count > VM_TRACE_HEAD && tr.trace_truncated);
    vm_run("int main(void) { int i; for (i=0; i<1000; i++) { } return 0; }", &tr);
    CHECK(tr.ok && tr.trace_count == VM_TRACE_STEPS && tr.trace_truncated);
    CHECK(tr.trace[VM_TRACE_HEAD-1].step == VM_TRACE_HEAD);
    CHECK(tr.steps - tr.trace[VM_TRACE_STEPS-1].step < 16);
    for (int i = 1; i < tr.trace_count; i++) CHECK(tr.trace[i-1].step < tr.trace[i].step);

    /* scope: a block's variable does not leak out */
    CHECK(vm_prints("int main(void) { unsigned x = ~0u; x >>= 31; x <<= 4; printf(\"%u\", x); return 0; }", "16"));
    CHECK(vm_prints("int main(void) { printf(\"%u %u %d %d\", 0xffffffff+1u, 010U, -1 < 1U, -8 >> 1u); return 0; }", "0 8 0 -4"));
    CHECK(vm_prints("int main(void) { unsigned a[0x80000000 >> 30] = {1,2}; printf(\"%u\", a[1]); return 0; }", "2"));
    CHECK(vm_prints("union N { int n; char c; }; int main(void) { union N u = {4}; u.c = 'k'; printf(\"%c\", u.c); return 0; }", "k"));
    CHECK(vm_prints("_Static_assert(1 || (1 / 0), \"skip\"); int main(void) { _Static_assert(!(1u > -1) ? 3 : 0, \"ok\"); return 0; }", ""));
    CHECK(vm_fails("union U { int a, b; }; int main(void) { union U u = {1,2}; }", "apenas um campo", 1));
    CHECK(vm_fails("struct X {int a;}; union X {int b;};", "struct e uma union", 1));
    CHECK(vm_fails("_Static_assert(2 > 3, \"tamanho errado\");", "tamanho errado", 1));
    CHECK(vm_fails("int main(void) { int x = 1; _Static_assert(x, \"variavel\"); }", "constante", 1));
    CHECK(vm_prints("int main(void) { printf(\"%u %u %u\", _Alignof(char), _Alignof(unsigned), _Alignof(int *)); return 0; }", "1 4 4"));
    CHECK(vm_fails("int main(void) { return _Alignof(void); }", "não tem tamanho", 1));
    CHECK(vm_fails("int main(void) { return _Alignof(union Later); }", "ainda não tem campos", 1));
    CHECK(vm_fails("_Static_assert(1, 2);", "entre aspas", 1));
    CHECK(vm_fails("int main(void){ double x = 1.0 / 0.0; return (int)x; }", "divisão por zero", 1));
    CHECK(vm_fails("int main(void){ return (int)1e30; }", "fora do intervalo", 1));
    CHECK(vm_fails("int main(void){ float x = 1e99; return 0; }", "fora do intervalo", 1));
    CHECK(vm_fails("#define A 2 + \\\n3\nint main(void){return x;}", "não foi declarado", 3));
    CHECK(vm_prints("#define A(x, ...) printf(x, \\\r\n __VA_ARGS__)\nint main(void){A(\"%d\",42);return 0;}", "42"));
    CHECK(vm_fails("int main(void) { return 08; }", "octal", 1));
    CHECK(vm_fails("int main(void) { return 4294967296U; }", "32 bits", 1));
    CHECK(vm_fails("int main(void) { unsigned x = 5; x /= 0u; }", "divisão por zero", 1));
    CHECK(vm_fails("int main(void) { { int a = 1; } printf(\"%d\", a); return 0; }", "não foi declarado", 1));

    /* includes are accepted and ignored */
    CHECK(vm_prints("#include <stdio.h>\nint main(void) { printf(\"ok\\n\"); return 0; }", "ok\n"));

    /* conditional inclusion: #if, #elif, #else, #endif, defined and the operators */
    CHECK(vm_prints("#if 1\nint main(void) { printf(\"a\"); return 0; }\n#else\nint main(void) { printf(\"b\"); return 0; }\n#endif\n", "a"));
    CHECK(vm_prints("#if 0\nint main(void) { printf(\"a\"); return 0; }\n#else\nint main(void) { printf(\"b\"); return 0; }\n#endif\n", "b"));
    CHECK(vm_prints("#define N 0\n#if N\nint main(void) { printf(\"1\"); return 0; }\n#elif N == 0\nint main(void) { printf(\"0\"); return 0; }\n#else\nint main(void) { printf(\"2\"); return 0; }\n#endif\n", "0"));
    CHECK(vm_prints("#if defined(A)\nint main(void) { printf(\"a\"); return 0; }\n#else\nint main(void) { printf(\"b\"); return 0; }\n#endif\n", "b"));
    CHECK(vm_prints("#define A 1\n#if defined A && !defined(B)\nint main(void) { printf(\"ok\"); return 0; }\n#endif\n", "ok"));
    CHECK(vm_prints("#define A B\n#define B 1\n#if A\nint main(void) { printf(\"ok\"); return 0; }\n#endif\n", "ok"));
    CHECK(vm_prints("#if (2 + 3) * 4 == 20 && (1 ? 2 : 0) == 2\nint main(void) { printf(\"ok\"); return 0; }\n#endif\n", "ok"));
    CHECK(vm_prints("#if -1 < 0 && ~0 == -1 && 0x10 == 16 && 010 == 8\nint main(void) { printf(\"ok\"); return 0; }\n#endif\n", "ok"));
    CHECK(vm_prints("#if 1\n#if 0\nthis is not C\n#endif\nint main(void) { printf(\"ok\"); return 0; }\n#endif\n", "ok"));
    CHECK(vm_prints("#if 0\n#define X 1\n#endif\n#ifdef X\nint main(void) { printf(\"x\"); return 0; }\n#else\nint main(void) { printf(\"no\"); return 0; }\n#endif\n", "no"));
    CHECK(vm_fails("#if 1/0\n#endif\nint main(void) { return 0; }", "divisão por zero", 1));
    CHECK(vm_fails("#if 1\nint main(void) { return 0; }", "#if sem o #endif", 1));
    CHECK(vm_fails("#endif\nint main(void) { return 0; }", "#endif sem #if", 1));
    CHECK(vm_fails("#else\nint main(void) { return 0; }", "#else sem #if", 1));
    CHECK(vm_fails("#if 1\n#else\n#else\n#endif\nint main(void) { return 0; }", "#else repetido", 3));

    /* gcc-style diagnostics with the position of the problem */
    CHECK(vm_fails("int main(void) {\n  int x = 1\n  return 0;\n}", "esperado ';' antes de 'return'", 3));
    CHECK(vm_fails("int main(void) {\n  printf(\"%d\", 1, 2);\n}", "printf tem 1 especificador(es) e 2 argumento(s)", 2));
    CHECK(vm_fails("int main(void) {\n  printf(\"%f\", 1);\n}", "precisa de float ou double", 2));
    CHECK(vm_fails("int main(void) {\n  int a = 1 / 0;\n}", "divisão por zero", 2));
    CHECK(vm_fails("int main(void) {\n  void inner(void) {}\n}", "dentro de outra", 2));
    CHECK(vm_fails("int main(void) {\n  int x;\n  int x;\n}", "primeira na linha 2", 3));
    CHECK(vm_fails("int main(void) {\n  int x;\n  int x;\n}", "redeclaração de 'x'", 3));
    CHECK(vm_fails("int main(void) {\n  x = 3;\n}", "'x' não foi declarado", 2));
    CHECK(vm_fails("int main(void) {\n  while (1) { }\n}", "passou de", 2));
    CHECK(vm_fails("int main(void) {\n  \"abc\n}", "string sem fechamento", 2));
    CHECK(vm_fails("int main(void) {\n  int a = 3000000000;\n}", "grande demais", 2));
    CHECK(vm_fails("int main(void) {\n  a + 1;\n}", "não foi declarado", 2));
    CHECK(vm_fails("int main(void) {\n  int a = 1;\n  a + 1;\n}", "expressão sem efeito", 3));
    CHECK(vm_fails("void main(void) { }", "precisa começar com 'int main(void)'", 1));
    CHECK(vm_fails("int main(void) { } desconhecido x;", "esperava uma função", 1));

    /* wrap-around is defined, as the machine model says */
    CHECK(vm_prints("int main(void) { int a = 2147483647; printf(\"%d\", a + 1); return 0; }", "-2147483648"));

    /* signed overflow is undefined in C: the VM wraps, and says so once */
    vm_run("int main(void) { int a = 2147483647; printf(\"%d\", a + 1); return 0; }", &tr);
    CHECK(tr.ok && strcmp(tr.output, "-2147483648") == 0);
    CHECK(tr.warning_count == 1 && tr.warnings[0].line == 1);
    vm_run("int main(void) { unsigned a = 4294967295u; printf(\"%u\", a + 1u); return 0; }", &tr);
    CHECK(tr.ok && tr.warning_count == 0); /* unsigned wraps by definition */
    vm_run("int main(void) { int a = -2147483647 - 1; printf(\"%d\", -a); return 0; }", &tr);
    CHECK(tr.ok && tr.warning_count == 1);

    /* the result records how many steps ran, for the farm's efficiency */
    static VmResult r;
    vm_run("int main(void) { int i; for (i = 0; i < 10; i = i + 1) { } return 0; }", &r);
    CHECK(r.ok && r.steps > 10 && r.steps < 60);
}

/* Valid programs cut and changed on purpose: a bad program must end with a
 * diagnostic, never with a crash, a hang or memory gone wild. The
 * sanitizers of the CI see the last one. */
static void test_malformed(void)
{
    static const char *const good[] = {
        "#include <stdio.h>\nint main(void) { int v[3] = {1, 2, 3}; int s = 0; for (int i = 0; i < 3; i++) { s += v[i]; } printf(\"%d\\n\", s); return 0; }\n",
        "struct P { int x; int y; }; int f(struct P p) { return p.x + p.y; } int main(void) { struct P p = {2, 3}; return f(p); }\n",
        "double g(double x) { return x * 2.5; } int main(void) { double d = g(1.5); printf(\"%.2f\\n\", d); return 0; }\n",
        "int twice(int x) { return 2 * x; } int apply(int (*op)(int), int v) { return op(v); } int main(void) { int (*p)(int) = twice; return apply(p, 4); }\n",
        "#define SOMA(a, b) ((a) + (b))\nint main(void) { printf(\"%d\\n\", SOMA(2, 3)); return 0; }\n",
        "int main(void) { int *p = malloc(8); if (p == NULL) { return 1; } p[0] = 4; free(p); return 0; }\n",
    };
    static const char changes[] = "(){}[];,<>=+-*/%&|!\"'#.\\ \n0123456789abcxyz_";
    static VmResult r; /* large */
    uint32_t state = 424242u;
    int cases = 0;
    for (size_t g = 0; g < sizeof good / sizeof good[0]; g++) {
        const size_t len = strlen(good[g]);
        for (int k = 0; k < 60; k++) {
            char bad[512];
            size_t n = len < sizeof bad - 1 ? len : sizeof bad - 1;
            memcpy(bad, good[g], n);
            bad[n] = 0;
            state = state * 1664525u + 1013904223u;
            const size_t a = (state >> 8) % n;
            switch (state % 4u) {
            case 0: bad[a] = 0; break; /* cut it short */
            case 1: bad[a] = changes[(state >> 16) % (sizeof changes - 1)]; break;
            case 2: memmove(bad + a, bad + a + 1, n - a); break;
            default: { /* double a piece */
                const size_t b = (state >> 12) % n;
                const size_t m = n - b < 8 ? n - b : 8;
                if (n + m < sizeof bad) {
                    memmove(bad + a + m, bad + a, n - a);
                    memmove(bad + a, bad + b, m);
                    n += m;
                    bad[n] = 0;
                } else {
                    bad[a] = changes[(state >> 16) % (sizeof changes - 1)];
                }
                break;
            }
            }
            vm_run(bad, &r);
            cases++;
        }
    }
    CHECK(cases == 360);
}

#define mission_acordar (*mission_at(0))

static void test_first_mission(void)
{
    static MissionReport rep; /* large */

    /* the starter code runs, but does not pass */
    mission_check(&mission_acordar, mission_acordar.starter, &rep);
    CHECK(rep.status == MISSION_WRONG_OUTPUT);

    /* a correct program with variables passes */
    const char *good =
        "#include <stdio.h>\n"
        "int main(void) {\n"
        "  int duplas = 2;\n"
        "  int ratos = duplas * 2;\n"
        "  printf(\"Terminal restaurado: %d ratos.\\n\", ratos);\n"
        "  return 0;\n"
        "}\n";
    mission_check(&mission_acordar, good, &rep);
    CHECK(rep.status == MISSION_PASSED);

    /* typing the answer is refused, even though the output is right */
    const char *cheat =
        "int main(void) {\n"
        "  printf(\"Terminal restaurado: 4 ratos.\\n\");\n"
        "  return 0;\n"
        "}\n";
    mission_check(&mission_acordar, cheat, &rep);
    CHECK(rep.status == MISSION_MISSING_CONCEPT);

    /* a compile-style error is reported with its position */
    mission_check(&mission_acordar, "int main(void) {\n  int ratos = 4\n  return 0;\n}", &rep);
    CHECK(rep.status == MISSION_VM_ERROR);
    CHECK(strstr(rep.feedback, "missao.c:3:") != NULL);
}

int main(void)
{
    test_utf8();
    test_grid();
    test_font();
    test_strings_in_font();
    test_palette();
    test_prefs();
    test_hints();
    test_buffer();
    test_editor();
    test_player();
    test_catalog_judge();
    test_trail();
    test_battle();
    test_run();
    test_waste();
    test_ledger();
    test_notices();
    test_bench();
    test_rounds();
    test_trades();
    test_materials();
    test_frontier();
    test_gear();
    test_traps();
    test_replay();
    test_versions();
    test_dnb();
    test_story_mode();
    test_generated_programs();
    test_vm();
    test_malformed();
    test_first_mission();
    test_campaign();
    test_farm();
    test_brain();
    test_teaching();
    test_freedom();
    test_messages();
    test_diff();
    test_brain_repetition();
    test_vm_project();
    test_vm_memory();
    test_vm_types();
    test_worktree();
    test_arena();
    test_match();
    test_shell();
    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
