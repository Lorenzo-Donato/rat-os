#include "test.h"

#include <stdio.h>
#include <string.h>

#include "core/teaching.h"
#include "term/font.h"
#include "term/grid.h"
#include "term/utf8.h"

/* What R-07 says about each mission: that it is true, that it fits, and
 * that the usual mistakes are recognized however they are written. */

#define MAIN(body) "#include <stdio.h>\n#include <stdlib.h>\nint main(void) {\n" body "\nreturn 0;\n}\n"
#define READ "int n = ler(); int v[20]; for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
#define SHOW "for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); } printf(\"\\n\");"

enum { PANEL_TEXT_W = 36 };

static MissionReport rep;

static bool fits(Grid *g, const char *text, int rows)
{
    int used = grid_print_wrapped(g, 0, 0, PANEL_TEXT_W, 40, text, style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE));
    uint32_t cp;
    size_t n;
    for (const char *p = text; (n = utf8_decode(p, &cp)) > 0; p += n) {
        if (!font_has_glyph(cp)) {
            fprintf(stderr, "  no glyph U+%04X: %s\n", (unsigned)cp, text);
            return false;
        }
    }
    if (used > rows) {
        fprintf(stderr, "  %d rows of %d: %s\n", used, rows, text);
    }
    return text[0] != 0 && used <= rows;
}

static void test_texts(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));
    const StrId compact[] = {S_STUDIO_ALLOC, S_STUDIO_READ, S_STUDIO_PRINT, S_STUDIO_COMPACT, S_FOCUS_COMPACT};
    Lang before = i18n_lang();
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (size_t i = 0; i < sizeof compact / sizeof compact[0]; i++) {
            CHECK(utf8_length(tr(compact[i])) <= 78);
        }
    }
    i18n_set_lang(before);
    for (int m = 0; m < mission_count(); m++) {
        const Teaching *t = teaching_of(m);
        CHECK(t != NULL && t->slip_count > 0);
        for (int lang = 0; t != NULL && lang < LANG_COUNT; lang++) {
            CHECK(fits(&g, t->lesson[lang], 9));
            CHECK(fits(&g, t->why[lang], 8));
            CHECK(fits(&g, t->other[lang], 7));
            char hint[500];
            snprintf(hint, sizeof hint, "%s%s", lang == LANG_PT ? "Dica: " : "Hint: ", mission_at(m)->hint[lang]);
            CHECK(fits(&g, hint, 7));
            for (int i = 0; i < t->slip_count; i++) {
                CHECK(fits(&g, t->slips[i].ask[lang], 4));
                CHECK(fits(&g, t->slips[i].tell[lang], 6));
            }
        }
    }
    grid_free(&g);
}

/* Each slip must be wrong on some input, and each input must have an
 * explanation in both languages. */
static void test_inputs(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));
    for (int m = 0; m < mission_count(); m++) {
        const Mission *mission = mission_at(m);
        const Teaching *t = teaching_of(m);
        bool wrong[16] = {false};
        uint32_t rng = 7;
        for (int i = 0; i < 40; i++) {
            static MissionInput in;
            char want[1024];
            char got[1024];
            in.count = 0;
            if (mission->make != NULL) {
                mission->make(i, &rng, &in);
            }
            mission->expect(&in, want, sizeof want);
            for (int s = 0; s < t->slip_count; s++) {
                OutputDiff d;
                t->slips[s].output(&in, got, sizeof got);
                mission_diff(mission, want, got, &d);
                wrong[s] = wrong[s] || d.kind == DIFF_VALUES;
            }
            for (int lang = 0; lang < LANG_COUNT; lang++) {
                i18n_set_lang((Lang)lang);
                t->explain(&in, got, sizeof got);
                CHECK(fits(&g, got, 7));
            }
            i18n_set_lang(LANG_PT);
        }
        for (int s = 0; s < t->slip_count; s++) {
            if (!wrong[s]) {
                fprintf(stderr, "  %s: slip %d is never wrong\n", mission->id, s);
            }
            CHECK(wrong[s]);
        }
    }
    grid_free(&g);
}

static void check(const char *id, const char *source)
{
    mission_check(mission_at(mission_find(id)), source, &rep);
}

/* The slip found says the words, whatever the code looks like. */
static bool says(const char *id, const char *source, const char *words)
{
    check(id, source);
    bool found = rep.slip != NULL && strstr(rep.slip->tell[LANG_PT], words) != NULL;
    if (!found) {
        fprintf(stderr, "  %s: %s\n", id, rep.slip != NULL ? rep.slip->tell[LANG_PT] : rep.feedback);
    }
    return found;
}

static void test_slips(void)
{
    CHECK(says("ronda", MAIN("int n = ler(); int s = n; for (int i = 0; i < n; i++) s += ler(); printf(\"Soma: %d\\n\", s);"), "entrou na soma"));
    CHECK(says("ronda", MAIN("int s = ler(); int k = s; while (k > 0) { s = s + ler(); k--; } printf(\"Soma: %d\\n\", s);"), "entrou na soma"));
    CHECK(says("ronda", MAIN("int n = ler(); int s = 1; while (n--) s += ler(); printf(\"Soma: %d\\n\", s);"), "em 1"));
    CHECK(says("ronda", MAIN("int n = ler(); int s = 0; for (int i = 1; i < n; i++) s += ler(); printf(\"Soma: %d\\n\", s);"), "Falta uma volta"));
    CHECK(says("ronda", MAIN("int n = ler(); int s = 0; for (int i = 0; i < n; i++) { s = 0; s += ler(); } printf(\"Soma: %d\\n\", s);"), "antes do laço"));
    CHECK(says("maior", MAIN("int n = ler(); int m = 0; while (n--) { int x = ler(); m = x > m ? x : m; } printf(\"Maior: %d\\n\", m);"), "em 0"));
    CHECK(says("maior", MAIN("int n = ler(); int m = n; while (n--) { int x = ler(); if (x > m) m = x; } printf(\"Maior: %d\\n\", m);"), "quantidade"));
    CHECK(says("alarme", MAIN("int c = 0; int x = ler(); while (x != -1) { c++; x = ler(); } printf(\"Alarmes: %d\\n\", c);"), "todas"));
    CHECK(says("alarme", MAIN("int c = 0; int x = ler(); while (x != -1) { x = ler(); if (x > 100) c++; } printf(\"Alarmes: %d\\n\", c);"), "primeira leitura"));
    CHECK(says("racao", MAIN("int a = ler(); int b = ler(); int c = ler(); printf(\"Total: %d\\nMedia: %d\\n\", a + b + c, a / 3 + b / 3 + c / 3);"), "antes de somar"));
    CHECK(says("porta", MAIN("int t = ler(); if (t > 70) printf(\"ventilar\\n\"); if (t < 10) printf(\"aquecer\\n\"); else printf(\"ok\\n\");"), "else if"));
    CHECK(says("inverter", MAIN(READ "for (int i = n - 1; i > 0; i--) printf(\"%d \", v[i]); printf(\"\\n\");"), "i >= 0"));
    CHECK(says("ordenar", MAIN(READ "for (int i = 0; i < n - 1; i++) if (v[i] > v[i + 1]) { int t = v[i]; v[i] = v[i + 1]; v[i + 1] = t; }" SHOW), "Uma passada"));
    CHECK(says("troca", "void troca(int *a, int *b) { *a = *b; *b = *a; }", "apagado"));
    CHECK(says("filtro", MAIN("int n = ler(); int *p = malloc(n * sizeof(int)); int q = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x % 2 == 0) p[q++] = x; } for (int i = 0; i < q; i++) printf(\"%d \", p[i]); printf(\"\\n\"); free(p);"), "ordem de entrada"));

    /* a mistake nobody foresaw gets no made-up diagnosis */
    check("ronda", MAIN("int n = ler(); int s = 0; while (n--) s += 2 * ler(); printf(\"Soma: %d\\n\", s);"));
    CHECK(rep.status == MISSION_WRONG_OUTPUT && rep.slip == NULL);
    check("ronda", MAIN("int n = ler(); int s = 0; while (n--) s += ler(); printf(\"Soma: %d\\n\", s);"));
    CHECK(rep.status == MISSION_PASSED && rep.slip == NULL);
    CHECK(rep.facts.loops == 1);
}

/* The first code of every mission that gives a wrong answer is a mistake
 * R-07 knows. */
static void test_starters(void)
{
    for (int m = 0; m < mission_count(); m++) {
        mission_check(mission_at(m), mission_at(m)->starter, &rep);
        CHECK(rep.status != MISSION_PASSED);
        if (rep.status == MISSION_WRONG_OUTPUT && rep.slip == NULL) {
            fprintf(stderr, "  %s: the starter has no diagnosis\n", mission_at(m)->id);
        }
        CHECK(rep.status != MISSION_WRONG_OUTPUT || rep.slip != NULL);
    }
}

static void test_story(void)
{
    char story[160];
    check("ronda", MAIN("int n = ler(); int soma = 0; for (int i = 0; i < n; i++) { soma += ler(); } printf(\"Soma: %d\\n\", soma);"));
    CHECK(mission_story(&rep, story, sizeof story));
    CHECK(strcmp(story, "soma: 0 → 5 → 6 → 10") == 0 || (fprintf(stderr, "  %s\n", story), false));
    check("acordar", MAIN("printf(\"nada\\n\");"));
    CHECK(!mission_story(&rep, story, sizeof story) && story[0] == 0);
}

/* Code-aware feedback: recognizes user approach (e.g. recursion vs loop vs
 * brute force on mdc) and never suggests the exact method already written. */
static void test_code_aware_feedback(void)
{
    Grid g;
    CHECK(grid_init(&g, 100, 40));

    const Mission *m_mdc = mission_at(mission_find("mdc"));
    const Teaching *t_mdc = teaching_for(m_mdc);

    /* 1. MDC solved with iterative Euclid -> mentions recursion as another way */
    check("mdc", "int mdc(int a, int b) { while (b != 0) { int r = a % b; a = b; b = r; } return a; }");
    CHECK(rep.status == MISSION_PASSED && !rep.facts.recursive && rep.facts.loops == 1 && rep.facts.modulos == 1);
    const char *o_iter = teaching_other(t_mdc, m_mdc, &rep, LANG_PT);
    CHECK(strstr(o_iter, "recursão") != NULL && strstr(o_iter, "mdc(b, a % b)") != NULL);
    CHECK(fits(&g, teaching_why(t_mdc, m_mdc, &rep, LANG_PT), 8));
    CHECK(fits(&g, o_iter, 7));

    /* 2. MDC solved with recursive Euclid -> recognizes recursion & suggests iterative */
    check("mdc", "int mdc(int a, int b) { if (b == 0) return a; return mdc(b, a % b); }");
    CHECK(rep.status == MISSION_PASSED && rep.facts.recursive && rep.facts.loops == 0 && rep.facts.modulos == 1);
    const char *w_rec = teaching_why(t_mdc, m_mdc, &rep, LANG_PT);
    const char *o_rec = teaching_other(t_mdc, m_mdc, &rep, LANG_PT);
    CHECK(strstr(w_rec, "recursivo") != NULL);
    CHECK(strstr(o_rec, "iterativo") != NULL && strstr(o_rec, "while") != NULL);
    CHECK(fits(&g, w_rec, 8) && fits(&g, o_rec, 7));
    CHECK(fits(&g, teaching_why(t_mdc, m_mdc, &rep, LANG_EN), 8));
    CHECK(fits(&g, teaching_other(t_mdc, m_mdc, &rep, LANG_EN), 7));

    /* 3. MDC solved with brute force -> recognizes direct search & suggests Euclid (not brute force!) */
    check("mdc", "int mdc(int a, int b) { if (b == 0) return a; int m = a < b ? a : b; for (int d = m; d >= 1; d--) { if (a % d == 0 && b % d == 0) return d; } return 1; }");
    CHECK(rep.status == MISSION_PASSED);
    const char *w_bf = teaching_why(t_mdc, m_mdc, &rep, LANG_PT);
    const char *o_bf = teaching_other(t_mdc, m_mdc, &rep, LANG_PT);
    CHECK(strstr(w_bf, "Busca direta") != NULL);
    CHECK(strstr(o_bf, "Euclides") != NULL && strstr(o_bf, "Testar todos") == NULL);
    CHECK(fits(&g, w_bf, 8) && fits(&g, o_bf, 7));

    /* 4. limita solved with ternary -> recognizes ternary & suggests if/return (not ternary!) */
    const Mission *m_lim = mission_at(mission_find("limita"));
    const Teaching *t_lim = teaching_for(m_lim);
    check("limita", "int limita(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }");
    CHECK(rep.status == MISSION_PASSED && rep.facts.ternaries == 2);
    CHECK(strstr(teaching_other(t_lim, m_lim, &rep, LANG_PT), "if e return") != NULL);
    CHECK(fits(&g, teaching_why(t_lim, m_lim, &rep, LANG_PT), 8));
    CHECK(fits(&g, teaching_other(t_lim, m_lim, &rep, LANG_PT), 7));

    /* 5. ronda solved with while -> suggests for (not while!) */
    const Mission *m_ron = mission_at(mission_find("ronda"));
    const Teaching *t_ron = teaching_for(m_ron);
    check("ronda", MAIN("int n = ler(); int s = 0; while (n-- > 0) s += ler(); printf(\"Soma: %d\\n\", s);"));
    CHECK(rep.status == MISSION_PASSED && rep.facts.whiles == 1 && rep.facts.fors == 0);
    CHECK(strstr(teaching_other(t_ron, m_ron, &rep, LANG_PT), "Com for") != NULL);
    CHECK(fits(&g, teaching_other(t_ron, m_ron, &rep, LANG_PT), 7));

    /* 6. alarme solved with a single ler() -> suggests two ler() calls */
    const Mission *m_al = mission_at(mission_find("alarme"));
    const Teaching *t_al = teaching_for(m_al);
    check("alarme", MAIN("int c = 0; int x; while ((x = ler()) != -1) { if (x > 100) c++; } printf(\"Alarmes: %d\\n\", c);"));
    CHECK(rep.status == MISSION_PASSED && rep.facts.ler_calls == 1);
    CHECK(strstr(teaching_other(t_al, m_al, &rep, LANG_PT), "Dois ler()") != NULL);
    CHECK(fits(&g, teaching_other(t_al, m_al, &rep, LANG_PT), 7));

    grid_free(&g);
}

void test_teaching(void)
{
    i18n_set_lang(LANG_PT);
    test_texts();
    test_inputs();
    test_slips();
    test_starters();
    test_story();
    test_code_aware_feedback();
}
