#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/i18n.h"
#include "core/mission.h"
#include "term/font.h"
#include "term/utf8.h"
#include "vm/messages.h"
#include "vm/vm.h"

/* The next conversion of a printf format, without "%%": "%d", "%lld"... */
static const char *next_conversion(const char *f, char out[8])
{
    out[0] = 0;
    for (; *f != 0; f++) {
        if (f[0] == '%' && f[1] == '%') {
            f++;
        } else if (f[0] == '%') {
            size_t n = 1 + strspn(f + 1, "l0123456789") + 1;
            CHECK(n < 8);
            memcpy(out, f, n);
            out[n] = 0;
            return f + n;
        }
    }
    return f;
}

static bool same_conversions(const char *a, const char *b)
{
    char x[8];
    char y[8];
    do {
        a = next_conversion(a, x);
        b = next_conversion(b, y);
        if (strcmp(x, y) != 0) {
            return false;
        }
    } while (x[0] != 0);
    return true;
}

static bool in_font(const char *s)
{
    uint32_t cp;
    size_t used;
    for (; (used = utf8_decode(s, &cp)) > 0; s += used) {
        if (!font_has_glyph(cp)) {
            return false;
        }
    }
    return true;
}

static void test_table(void)
{
    int count;
    const VmMessage *t = vm_messages(&count);
    for (int i = 0; i < count; i++) {
        bool ok = same_conversions(t[i][0], t[i][1]) && in_font(t[i][0]) && in_font(t[i][1]);
        for (int k = 0; k < i; k++) {
            ok = ok && strcmp(t[i][0], t[k][0]) != 0;
        }
        if (!ok) {
            fprintf(stderr, "  message \"%s\" / \"%s\"\n", t[i][0], t[i][1]);
            CHECK(false);
        }
    }
}

static bool has_translation(const char *pt)
{
    int count;
    const VmMessage *t = vm_messages(&count);
    for (int i = 0; i < count; i++) {
        if (strcmp(t[i][0], pt) == 0) {
            return true;
        }
    }
    return false;
}

/* Copies the first string literal before the end of the statement. */
static bool first_literal(const char *p, char *out, size_t size)
{
    while (*p != '"') {
        if (*p == ';' || *p == '{' || *p == 0) {
            return false; /* a definition, or a message kept in a variable */
        }
        p++;
    }
    size_t n = 0;
    for (p++; *p != '"' && n + 1 < size; p++) {
        p += *p == '\\';
        out[n++] = *p;
    }
    out[n] = 0;
    return true;
}

/* Every message the sources write has its English. Returns how many. */
static int check_source(const char *name)
{
    static const char *const writers[] = {"vm_fail_at(", "vm_fail_in(", "fail_node(", "fault(FAULT_", "parse_warn(", "warn_node(",
                                          "vm_host_fail(", "refuse(p", "vm_text("};
    char path[512];
    snprintf(path, sizeof path, "%s/src/%s", RATOS_SOURCE_DIR, name);
    FILE *f = fopen(path, "rb");
    CHECK(f != NULL);
    if (f == NULL) {
        return 0;
    }
    static char text[200000];
    size_t n = fread(text, 1, sizeof text - 1, f);
    text[n] = 0;
    fclose(f);
    int found = 0;
    for (size_t w = 0; w < sizeof writers / sizeof writers[0]; w++) {
        for (const char *p = text; (p = strstr(p, writers[w])) != NULL; p++) {
            char message[300];
            if (!first_literal(p, message, sizeof message)) {
                continue;
            }
            found++;
            if (!has_translation(message)) {
                fprintf(stderr, "  %s: no English for \"%s\"\n", name, message);
                CHECK(false);
            }
        }
    }
    return found;
}

static void test_english(void)
{
    static VmResult r;
    static MissionReport rep;
    char line[300];
    i18n_set_lang(LANG_EN);
    vm_run("int main(void) {\n  int v[3];\n  v[3] = 1;\n}", &r);
    vm_format_diag(&r.diag, "a.c", line, sizeof line);
    CHECK(strstr(line, "a.c:3:") != NULL && strstr(line, "error: out of bounds: 'v' has 3 element(s)") != NULL);
    vm_run("int f(int *p) { return *p; }\nint main(void) {\n  return f(3);\n}", &r);
    CHECK(strcmp(r.diag.msg, "incompatible types: parameter 'p' is 'int *' and got 'int'") == 0);
    vm_run("int main(void) {\n  int a = 1", &r);
    CHECK(strcmp(r.diag.msg, "expected ';' before 'end of file'") == 0);
    mission_check(mission_at(mission_find("racao")), "int main(void) { while (1) { ler(); } }", &rep);
    CHECK(strstr(rep.feedback, "there are no more readings") != NULL);
    i18n_set_lang(LANG_PT);
    vm_run("int main(void) {\n  int a = 1", &r);
    CHECK(strcmp(r.diag.msg, "esperado ';' antes de 'fim do arquivo'") == 0);
}

void test_messages(void)
{
    static const char *const sources[] = {"vm/expr.c", "vm/expr_calls.c", "vm/expr_constants.c", "vm/expr_places.c", "vm/lexer.c", "vm/lexer_directives.c",
                                          "vm/lexer_macros.c", "vm/lexer_text.c", "vm/machine.c", "vm/machine_calls.c", "vm/machine_trace.c",
                                          "vm/machine_values.c", "vm/memory.c", "vm/memory_faults.c", "vm/memory_heap.c", "vm/parser.c",
                                          "vm/parser_jumps.c", "vm/parser_statements.c", "vm/pp_expr.c", "vm/types.c", "vm/decl.c", "vm/print.c", "vm/lib.c",
                                          "vm/source.c", "vm/symbols.c", "vm/threads.c", "vm/varargs.c", "vm/vm.c", "arena/bot.c", "arena/bot_api.c", "arena/bot_tests.c", "core/mission.c"};
    test_table();
    int found = 0;
    for (size_t i = 0; i < sizeof sources / sizeof sources[0]; i++) {
        found += check_source(sources[i]);
    }
    CHECK(found > 110); /* the search itself still works */
    test_english();
}
