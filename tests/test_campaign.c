#include "test.h"

#include <string.h>

#include "core/brain.h"
#include "core/farm.h"
#include "core/mission.h"
#include "term/font.h"
#include "term/utf8.h"

#define MAIN(body) "#include <stdio.h>\n#include <stdlib.h>\nint main(void) {\n" body "\nreturn 0;\n}\n"
#define READ "int n = ler(); int v[20]; for (int i = 0; i < n; i++) { v[i] = ler(); }\n"
#define SHOW "for (int i = 0; i < n; i++) { printf(\"%d \", v[i]); } printf(\"\\n\");"

/* For each mission: two programs that think differently and both pass,
 * and one that is almost right, with what the feedback must mention. */
typedef struct {
    const char *id;
    const char *good[2];
    const char *wrong;
    const char *mentions;
} Trial;

static const Trial trials[] = {
    {"racao",
     {MAIN("int a = ler(); int b = ler(); int c = ler(); int t = a + b + c; printf(\"Total: %d\\nMedia: %d\\n\", t, t / 3);"),
      MAIN("int t = 0; for (int i = 0; i < 3; i++) { t += ler(); } printf(\"Total: %d\\n\", t); printf(\"Media: %d\\n\", t / 3);")},
     /* dividing each one first loses the remainders */
     MAIN("int a = ler(); int b = ler(); int c = ler(); printf(\"Total: %d\\nMedia: %d\\n\", a + b + c, a / 3 + b / 3 + c / 3);"),
     "1, 1, 2"},
    {"porta",
     {MAIN("int t = ler(); if (t > 70) { printf(\"ventilar\\n\"); } else if (t < 10) { printf(\"aquecer\\n\"); } else { printf(\"ok\\n\"); }"),
      MAIN("int t = ler(); if (t >= 10 && t <= 70) { printf(\"ok\\n\"); return 0; } if (t < 10) printf(\"aquecer\\n\"); else printf(\"ventilar\\n\");")},
     MAIN("int t = ler(); if (t >= 70) { printf(\"ventilar\\n\"); } else if (t < 10) { printf(\"aquecer\\n\"); } else { printf(\"ok\\n\"); }"),
     "70"},
    {"ronda",
     {MAIN("int n = ler(); int s = 0; for (int i = 0; i < n; i++) { s += ler(); } printf(\"Soma: %d\\n\", s);"),
      MAIN("int n = ler(); int s = 0; while (n > 0) { s = s + ler(); n--; } printf(\"Soma: %d\\n\", s);")},
     MAIN("int n = ler(); int s = ler(); for (int i = 1; i < n; i++) { s += ler(); } printf(\"Soma: %d\\n\", s);"),
     "não há mais leituras"},
    {"alarme",
     {MAIN("int c = 0; int x = ler(); while (x != -1) { if (x > 100) { c++; } x = ler(); } printf(\"Alarmes: %d\\n\", c);"),
      MAIN("int c = 0; for (int x = ler(); x >= 0; x = ler()) { c += x > 100; } printf(\"Alarmes: %d\\n\", c);")},
     MAIN("int c = 0; int x = ler(); while (x != -1) { if (x >= 100) { c++; } x = ler(); } printf(\"Alarmes: %d\\n\", c);"),
     "120, 40, 101, 100, -1"},
    {"maior",
     {MAIN("int n = ler(); int m = ler(); for (int i = 1; i < n; i++) { int x = ler(); if (x > m) { m = x; } } printf(\"Maior: %d\\n\", m);"),
      MAIN(READ "int k = 0; for (int i = 1; i < n; i++) { if (v[i] > v[k]) { k = i; } } printf(\"Maior: %d\\n\", v[k]);")},
     MAIN("int n = ler(); int m = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x > m) { m = x; } } printf(\"Maior: %d\\n\", m);"),
     "2, -7, -3"},
    {"limita",
     {"int limita(int v, int a, int b) { if (v < a) { return a; } if (v > b) { return b; } return v; }",
      "int menor(int a, int b) { if (a < b) { return a; } return b; }\nint limita(int v, int a, int b) { int x = menor(v, b); if (x < a) { x = a; } return x; }"},
     "int limita(int v, int a, int b) { if (v > b) { return b; } return v; }",
     "limita(-3, 0, 10)"},
    {"salas",
     {"#include \"sensores.h\"\n" MAIN("int n = quantas_salas(); int q = 0; for (int i = 0; i < n; i++) { if (temperatura() > 30) { q++; } } printf(\"Salas quentes: %d de %d\\n\", q, n);"),
      "#include \"sensores.h\"\nint conta(int n) { if (n == 0) { return 0; } int q = temperatura() > 30; return q + conta(n - 1); }\n" MAIN("int n = quantas_salas(); int q = conta(n); printf(\"Salas quentes: %d de %d\\n\", q, n);")},
     "#include \"sensores.h\"\n" MAIN("int n = quantas_salas(); int q = 0; for (int i = 0; i < n; i++) { if (temperatura() >= 30) { q++; } } printf(\"Salas quentes: %d de %d\\n\", q, n);"),
     "3, 20, 31, 30"},
    {"mdc",
     {"int mdc(int a, int b) { if (b == 0) { return a; } return mdc(b, a % b); }",
      "int mdc(int a, int b) { while (b != 0) { int r = a % b; a = b; b = r; } return a; }"},
     "int mdc(int a, int b) { int d = a; while (a % d != 0 || b % d != 0) { d--; } if (b == 0) { return 1; } return d; }",
     "mdc(9, 0)"},
    {"inverter",
     {MAIN(READ "for (int i = n - 1; i >= 0; i--) { printf(\"%d \", v[i]); } printf(\"\\n\");"),
      MAIN(READ "for (int i = 0; i < n / 2; i++) { int t = v[i]; v[i] = v[n - 1 - i]; v[n - 1 - i] = t; }" SHOW)},
     MAIN("int n = ler(); int v[10]; for (int i = 0; i < n; i++) { v[i] = ler(); } for (int i = n - 1; i >= 0; i--) { printf(\"%d \", v[i]); } printf(\"\\n\");"),
     "'v' tem 10 elemento(s)"},
    {"ordenar",
     {MAIN(READ "for (int k = 0; k < n; k++) { for (int i = 0; i < n - 1; i++) { if (v[i] > v[i + 1]) { int t = v[i]; v[i] = v[i + 1]; v[i + 1] = t; } } }" SHOW),
      MAIN(READ "for (int i = 1; i < n; i++) { int x = v[i]; int k = i; while (k > 0 && v[k - 1] > x) { v[k] = v[k - 1]; k--; } v[k] = x; }" SHOW)},
     MAIN(READ "for (int i = 0; i < n - 1; i++) { if (v[i] > v[i + 1]) { int t = v[i]; v[i] = v[i + 1]; v[i + 1] = t; } }" SHOW),
     "1 3 2 4"},
    {"troca",
     {"void troca(int *a, int *b) { int t = *a; *a = *b; *b = t; }",
      "void troca(int *a, int *b) { *a = *a + *b; *b = *a - *b; *a = *a - *b; }"},
     "void troca(int *a, int *b) { *a = *b; *b = *a; }",
     "troca(1, 2)"},
    {"extremos",
     {"void extremos(int *v, int n, int *a, int *b) { *a = v[0]; *b = v[0]; for (int i = 1; i < n; i++) { if (v[i] < *a) { *a = v[i]; } if (v[i] > *b) { *b = v[i]; } } }",
      "void extremos(int *v, int n, int *a, int *b) { int *p = v; int *fim = v + n; *a = *p; *b = *p; while (p != fim) { if (*p < *a) *a = *p; if (*p > *b) *b = *p; p++; } }"},
     "void extremos(int *v, int n, int *a, int *b) { *a = 0; *b = 0; for (int i = 0; i < n; i++) { if (v[i] < *a) { *a = v[i]; } if (v[i] > *b) { *b = v[i]; } } }",
     "menor=2 maior=9"},
    {"duplica",
     {"#include <stdlib.h>\nint *duplica(int *v, int n) { int *c = malloc(n * sizeof(int)); for (int i = 0; i < n; i++) { c[i] = v[i]; } return c; }",
      "#include <stdlib.h>\nint *duplica(int *v, int n) { int *c = calloc(n, sizeof *v); int *p = c; while (n > 0) { *p = *v; p++; v++; n--; } return c; }"},
     "int *duplica(int *v, int n) { return v; }",
     "duplica(3, 1, 2, 3)"},
    {"filtro",
     {MAIN("int n = ler(); int *p = malloc(n * sizeof(int)); int q = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x % 2 == 0) { p[q] = x; q++; } } for (int i = q - 1; i >= 0; i--) { printf(\"%d \", p[i]); } printf(\"\\n\"); free(p);"),
      MAIN("int n = ler(); int *p = malloc(sizeof(int) * n); for (int i = 0; i < n; i++) { p[i] = ler(); } for (int i = n - 1; i >= 0; i--) { if (p[i] % 2 == 0) { printf(\"%d \", p[i]); } } printf(\"\\n\"); free(p);")},
     MAIN("int n = ler(); int *p = malloc(n * sizeof(int)); int q = 0; for (int i = 0; i < n; i++) { int x = ler(); if (x % 2 == 0) { p[q] = x; q++; } } for (int i = q - 1; i >= 0; i--) { printf(\"%d \", p[i]); } printf(\"\\n\");"),
     "vazamento"},
};

static MissionReport rep; /* large */

static bool passes(int mission, const char *source)
{
    mission_check(mission_at(mission), source, &rep);
    if (rep.status != MISSION_PASSED) {
        fprintf(stderr, "  %s: %s\n", mission_at(mission)->id, rep.feedback);
        return false;
    }
    return true;
}

static bool drawable(const char *s)
{
    uint32_t cp;
    size_t used;
    for (; (used = utf8_decode(s, &cp)) > 0; s += used) {
        if (cp != '\n' && !font_has_glyph(cp)) {
            fprintf(stderr, "  U+%04X is not in the font\n", (unsigned)cp);
            return false;
        }
    }
    return true;
}

void test_campaign(void)
{
    const int count = (int)(sizeof trials / sizeof trials[0]);
    CHECK(mission_count() == count + 1); /* the first one has its own test */
    CHECK(mission_count() <= BRAIN_MISSIONS && mission_count() <= FARM_PLOTS);
    int act = 1;
    for (int i = 0; i < mission_count(); i++) {
        const Mission *m = mission_at(i);
        CHECK(mission_find(m->id) == i);
        CHECK(m->act >= act); /* acts never go back */
        act = m->act;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            const char *texts[] = {m->title[lang], m->brief[lang], m->hint[lang], m->starter};
            for (int t = 0; t < 4; t++) {
                CHECK(drawable(texts[t]));
            }
        }
        mission_check(m, m->starter, &rep);
        CHECK(rep.status != MISSION_PASSED);
    }
    for (int i = 0; i < count; i++) {
        const Trial *t = &trials[i];
        int m = mission_find(t->id);
        CHECK(m >= 0);
        for (int k = 0; k < 2; k++) {
            CHECK(passes(m, t->good[k]));
            CHECK(rep.cases == MISSION_CASES);
        }
        /* the best of the two earns the full yield */
        int steps = rep.steps;
        passes(m, t->good[0]);
        int best = rep.steps < steps ? rep.steps : steps;
        if (farm_yield(best, mission_at(m)->par) != 3) {
            fprintf(stderr, "  %s: par %d, best %d\n", t->id, mission_at(m)->par, best);
            CHECK(farm_yield(best, mission_at(m)->par) == 3);
        }
        mission_check(mission_at(m), t->wrong, &rep);
        CHECK(rep.status != MISSION_PASSED);
        if (strstr(rep.feedback, t->mentions) == NULL) {
            fprintf(stderr, "  %s: \"%s\" not in: %s\n", t->id, t->mentions, rep.feedback);
            CHECK(strstr(rep.feedback, t->mentions) != NULL);
        }
    }
    /* the starters of the memory missions fail in the way they teach */
    mission_check(mission_at(mission_find("duplica")), mission_at(mission_find("duplica"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_DEAD_FRAME);
    mission_check(mission_at(mission_find("filtro")), mission_at(mission_find("filtro"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_OUT_OF_BOUNDS);
    mission_check(mission_at(mission_find("inverter")), mission_at(mission_find("inverter"))->starter, &rep);
    CHECK(rep.vm.diag.fault == FAULT_UNWRITTEN);
    /* a program without main, and one that skips the concept */
    mission_check(mission_at(1), "int f(void) { return 1; }", &rep);
    CHECK(rep.status == MISSION_VM_ERROR && strstr(rep.feedback, "int main(void)") != NULL);
    mission_check(mission_at(mission_find("salas")),
                  "int quantas_salas(void);\nint temperatura(void);\nint main(void) { return quantas_salas() + temperatura(); }", &rep);
    CHECK(rep.status == MISSION_MISSING_CONCEPT);
}

void test_farm(void)
{
    const char *path = "ratos_test_farm.dat";
    const long long day = 24LL * 60 * 60;
    const long long now = 20000 * day + 100;

    CHECK(farm_yield(20, 20) == 3 && farm_yield(21, 20) == 2 && farm_yield(60, 20) == 2 && farm_yield(61, 20) == 1);

    /* the same plot pays three times a day; another still pays */
    Farm f = {0};
    for (int i = 0; i < FARM_DAILY_RUNS; i++) {
        CHECK(farm_record(&f, 0, 2, now) == 2);
    }
    CHECK(farm_record(&f, 0, 3, now) == 0);
    CHECK(f.units == 6 && f.level[0] == 3 && f.runs == 4); /* a better program still counts */
    CHECK(farm_record(&f, 1, 1, now) == 1);
    CHECK(farm_record(&f, 0, 3, now - 2 * day) == 0); /* a clock set back pays nothing */
    CHECK(farm_record(&f, 0, 3, now + day) == 3);
    CHECK(farm_auto_rate(&f) == 4);

    /* saving and loading round-trip */
    f.last_seen = 500;
    CHECK(farm_save(path, &f));
    Farm back = {0};
    CHECK(farm_load(path, &back));
    CHECK(memcmp(&back, &f, sizeof f) == 0);

    /* a farm saved before the campaign keeps producing */
    FILE *old = fopen(path, "w");
    CHECK(old != NULL);
    fprintf(old, "# RatOS farm\nunits=5\nruns=2\nbest_steps=12\nlast_seen=500\n");
    fclose(old);
    Farm legacy = {0};
    CHECK(farm_load(path, &legacy));
    CHECK(legacy.units == 5 && legacy.runs == 2 && farm_auto_rate(&legacy) == 3);
    remove(path);

    /* automation: no program, no production */
    Farm idle = {.last_seen = 1000};
    CHECK(farm_auto_rate(&idle) == 0 && farm_collect(&idle, 1000 + 3600) == 0);
    Farm automatic = {.level = {3}, .last_seen = 10000};
    CHECK(farm_collect(&automatic, 10000 + 125) == 6);    /* 2 full minutes */
    CHECK(farm_collect(&automatic, 10125) == 0);
    CHECK(farm_collect(&automatic, 500) == 0 && automatic.last_seen == 500);
    Farm first = {.level = {3}};
    CHECK(farm_collect(&first, now) == 0 && first.last_seen == now);

    /* away time is capped at a week, units at the farm's cap */
    Farm away = {.level = {1}, .last_seen = 1};
    CHECK(farm_collect(&away, 1 + 30 * day) == 7 * 24 * 60);
    Farm full = {.units = FARM_UNIT_CAP - 1, .level = {3}, .last_seen = 1};
    CHECK(farm_collect(&full, 1 + 3600) == 1 && full.units == FARM_UNIT_CAP);
}

static void record(Brain *b, int mission, MissionStatus status, VmErrorKind kind, int times)
{
    memset(&rep, 0, sizeof rep);
    rep.status = status;
    rep.vm.diag.kind = kind;
    rep.steps = 10;
    for (int i = 0; i < times; i++) {
        brain_record(b, mission, &rep);
    }
}

void test_brain(void)
{
    const char *path = "ratos_test_brain.dat";
    static Brain b;
    memset(&b, 0, sizeof b);
    CHECK(brain_advice(&b).kind == ADVICE_NEXT && brain_advice(&b).mission == 0);
    CHECK(brain_habit(&b) == HABIT_COUNT && !brain_wants_hint(&b, 0));
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 0);

    /* an easy pass is worth more than a fought one; redoing repairs it */
    record(&b, 0, MISSION_PASSED, VM_ERR_COMPILE, 1);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 50); /* one of two missions */
    record(&b, 1, MISSION_WRONG_OUTPUT, VM_ERR_COMPILE, 2);
    CHECK(brain_wants_hint(&b, 1));
    record(&b, 1, MISSION_WRONG_OUTPUT, VM_ERR_COMPILE, 2);
    record(&b, 1, MISSION_PASSED, VM_ERR_COMPILE, 1);
    CHECK(!brain_wants_hint(&b, 1));
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 80);
    CHECK(brain_advice(&b).mission == 2);
    CHECK(brain_habit(&b) == HABIT_OUTPUT);

    /* stuck: go back to the shaky mission of another concept, then on */
    record(&b, 2, MISSION_VM_ERROR, VM_ERR_STEPS, 5);
    Advice a = brain_advice(&b);
    CHECK(a.kind == ADVICE_REVIEW && a.mission == 2 && a.review == 1);
    CHECK(brain_habit(&b) == HABIT_LOOP);
    record(&b, 1, MISSION_PASSED, VM_ERR_COMPILE, 2);
    CHECK(brain_mastery(&b, CONCEPT_VARIABLES) == 100);
    CHECK(brain_advice(&b).kind == ADVICE_NEXT);

    b.last = 2;
    CHECK(brain_save(path, &b));
    static Brain back;
    memset(&back, 0, sizeof back);
    CHECK(brain_load(path, &back));
    CHECK(memcmp(&back, &b, sizeof b) == 0);
    /* a damaged file keeps what still makes sense */
    FILE *f = fopen(path, "w");
    CHECK(f != NULL);
    fprintf(f, "last nada\nmission porta -4 1 1 1 1\nmission racao 1 2 2 0 9\nhabit memory xx\nlixo\n");
    fclose(f);
    memset(&back, 0, sizeof back);
    CHECK(brain_load(path, &back));
    CHECK(back.last == 0 && back.missions[2].passes == 0 && back.missions[1].best_steps == 9);
    remove(path);

    for (int i = 0; i < mission_count(); i++) {
        record(&b, i, MISSION_PASSED, VM_ERR_COMPILE, 1);
    }
    CHECK(brain_advice(&b).kind == ADVICE_DONE);
}
