/* The handbook, the Arena's documentation and the words the editor knows. */
#include <string.h>

#include "arena/api_words.h"
#include "arena/bot.h"
#include "arena/word_card.h"
#include "arena/word_help.h"
#include "guide/handbook.h"
#include "scenes/arena/doc_pages.h"
#include "scenes/page_view.h"
#include "term/grid.h"
#include "term/utf8.h"
#include "test.h"
#include "player_tests.h"
#include "vm/vm.h"

/* --- handbook ------------------------------------------------------------------- */

static int32_t sample_input(void *ctx, const int32_t *args, int argc)
{
    (void)args;
    (void)argc;
    int *input = ctx;
    int value = *input;
    *input = -1;
    return value;
}

/* The indented lines of a page, as a program. */
static bool code_runs(const char *body, int input)
{
    static char code[8192];
    static VmResult result;
    static const VmHostFunc funcs[] = {{"ler", 0, false, sample_input}};
    const VmHost host = {funcs, 1, NULL, 0, &input, 0};
    bool whole = strstr(body, "int main(void)") != NULL;
    size_t n = (size_t)snprintf(code, sizeof code, "%s", whole ? "" : "#include <stdio.h>\n#include <stdlib.h>\nint main(void) {\n");
    while (*body != 0) {
        size_t len = strcspn(body, "\n");
        if (strncmp(body, "  ", 2) == 0) {
            n += (size_t)snprintf(code + n, sizeof code - n, "%.*s\n", (int)len, body);
        }
        body += len + (body[len] == '\n');
    }
    snprintf(code + n, sizeof code - n, "%s", whole ? "" : "return 0;\n}\n");
    VmFile file = {"pagina.c", code};
    int program = vm_compile(&file, 1, &host, &result);
    if (program) vm_call(program, "main", NULL, 0, 100000, &result);
    if (!program || !result.ok) {
        char line[VM_MSG_BYTES + 96];
        vm_format_diag(&result.diag, "", line, sizeof line);
        fprintf(stderr, "  %s\n", line);
        return false;
    }
    return true;
}

static bool code_lines_fit(const char *body)
{
    for (; *body != 0; body += strcspn(body, "\n"), body += *body == '\n') {
        char line[512];
        snprintf(line, sizeof line, "%.*s", (int)strcspn(body, "\n"), body);
        if (strncmp(line, "  ", 2) == 0 && utf8_length(line) > 62) {
            fprintf(stderr, "  too wide: %s\n", line);
            return false;
        }
    }
    return true;
}

/* shared() only reads a place; writing is share(i, value). A page that
 * assigns to shared() teaches a call that does not compile. */
static void no_shared_assignment(const char *body)
{
    for (const char *p = strstr(body, "shared("); p != NULL; p = strstr(p + 7, "shared(")) {
        const char *close = strchr(p, ')');
        if (close == NULL) {
            continue;
        }
        const char *q = close + 1;
        while (*q == ' ') {
            q++;
        }
        if (*q == '=' && q[1] != '=') {
            fprintf(stderr, "  shared() assigned; use share(): %s\n", p);
            CHECK(false);
        }
    }
}

void test_handbook(void)
{
    int found[HANDBOOK_MOST_PAGES];
    const char *links[] = {"programacao", "ratos", "guia-arena", "guia-historia", "terminal", "travou", "arena", "teclas"};
    for (size_t k = 0; k < sizeof links / sizeof links[0]; k++) {
        CHECK(strcmp(handbook_page(handbook_index(links[k]))->id, links[k]) == 0);
    }
    CHECK(handbook_count() <= HANDBOOK_MOST_PAGES);
    for (int i = 0; i < handbook_count(); i++) {
        const HandbookPage *p = handbook_page(i);
        CHECK(handbook_index(p->id) == i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(p->title[lang] && *p->title[lang] && p->body[lang] && *p->body[lang]);
            CHECK(drawable(p->title[lang]) && drawable(p->body[lang]) && code_lines_fit(p->body[lang]));
            CHECK(utf8_length(p->title[lang]) <= 30);
            no_shared_assignment(p->body[lang]);
            if (p->code && (!code_runs(p->body[lang], -1) || !code_runs(p->body[lang], 3))) {
                fprintf(stderr, "  handbook page %s, language %d\n", p->id, lang);
                CHECK(false);
            }
        }
    }
    CHECK(handbook_find("", LANG_PT, found) == handbook_count());
    CHECK(handbook_find("FUNCOES", LANG_PT, found) > 0 && found[0] == handbook_index("funcoes"));
    CHECK(handbook_find("malloc", LANG_EN, found) > 0 && found[0] == handbook_index("heap"));
    CHECK(handbook_find("gcc", LANG_PT, found) > 0);
    CHECK(handbook_find("gcc", LANG_EN, found) > 0);
    CHECK(handbook_find("xyzzy", LANG_PT, found) == 0);
}

/* The Arena's own pages, on F4, as wide as the handbook's. */
void test_docs(void)
{
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < arena_doc_count(); i++) {
            CHECK(drawable(arena_doc_title(i)) && utf8_length(arena_doc_title(i)) <= 30);
            CHECK(drawable(arena_doc_body(i)) && code_lines_fit(arena_doc_body(i)));
            no_shared_assignment(arena_doc_body(i));
        }
    }
    i18n_set_lang(LANG_PT);
}

static void row_text(const Grid *g, int y, int w, char *out, size_t size)
{
    size_t n = 0;
    out[0] = 0;
    for (int x = 0; x < w && n + 6 < size; x++) {
        char ch[8];
        utf8_encode(grid_at_const(g, x, y)->cp, ch);
        n += (size_t)snprintf(out + n, size - n, "%s", ch);
    }
}

/* A page longer than the window scrolls to its last line; the old fixed
 * grid stopped at 200 rows and cut the API catalog short. */
void test_page_view(void)
{
    static char body[8192];
    size_t n = (size_t)snprintf(body, sizeof body, "# Titulo\n");
    for (int i = 0; i < 320; i++) {
        n += (size_t)snprintf(body + n, sizeof body - n, "linha %d do texto\n", i);
    }
    snprintf(body + n, sizeof body - n, "  int fim = 1;\n");
    Grid g;
    CHECK(grid_init(&g, 40, 10));
    grid_clear(&g, style_of(PAL_BG, PAL_BG, ATTR_NONE));
    int scroll = 0;
    page_view_draw(&g, 0, 0, 38, 8, body, &scroll);
    char row[128];
    row_text(&g, 0, 38, row, sizeof row);
    CHECK(strstr(row, "Titulo") != NULL);
    CHECK(scroll == 0);
    CHECK(grid_at_const(&g, 38, 7)->cp == 0x2193);
    scroll = 9999;
    page_view_draw(&g, 0, 0, 38, 8, body, &scroll);
    CHECK(scroll == 322 - 8);
    row_text(&g, 7, 38, row, sizeof row);
    CHECK(strstr(row, "int fim = 1;") != NULL);
    CHECK(grid_at_const(&g, 38, 0)->cp == 0x2191);
    grid_free(&g);
}

/* One table for the API, and every word gets a short help without a match. */
void test_api_words(void)
{
    CHECK(api_words_complete());
    int count = 0;
    const ApiWord *words = api_words(&count);
    CHECK(count > 50);
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        for (int i = 0; i < count; i++) {
            char help[512];
            if (!word_help_basic(words[i].name, help, sizeof help) || help[0] == 0 || strcmp(help, words[i].name) == 0) {
                fprintf(stderr, "  no basic help for %s\n", words[i].name);
                CHECK(false);
            }
        }
    }
    i18n_set_lang(LANG_PT);
    char help[512];
    CHECK(word_help_basic("FARM", help, sizeof help) && strstr(help, "fazenda") != NULL);
    CHECK(word_help_basic("SPIKE", help, sizeof help) && strstr(help, "espinho") != NULL);
    CHECK(word_help_basic("FLOW", help, sizeof help) && strstr(help, "Corrente") != NULL);
    CHECK(word_help_basic("CARTOGRAPHY", help, sizeof help) && strstr(help, "route()") != NULL);
    CHECK(word_help_basic("share", help, sizeof help) && strstr(help, "mural") != NULL);
    CHECK(!word_help_basic("nao_existe", help, sizeof help));
}

/* Copies the words separated by single spaces, whatever the line breaks. */
static void normalize(const char *in, char *out, size_t size)
{
    size_t n = 0;
    bool space = false;
    for (; *in != 0 && n + 2 < size; in++) {
        if (*in == ' ' || *in == '\n' || *in == '\r' || *in == '\t') {
            space = n > 0;
        } else {
            if (space) {
                out[n++] = ' ';
                space = false;
            }
            out[n++] = *in;
        }
    }
    out[n] = 0;
}

/* The catalog is made from the API: no word, and no help, may be missing from it. */
void test_catalog(void)
{
    static char flat[64 * 1024];
    static char wanted[1024];
    int count = 0;
    const KnownWord *words = bot_words(&count);
    CHECK(count > 50);
    for (int lang = 0; lang < LANG_COUNT; lang++) {
        i18n_set_lang((Lang)lang);
        const char *body = arena_doc_body(arena_doc_catalog());
        normalize(body, flat, sizeof flat);
        char help[512];
        for (int i = 0; i < count; i++) {
            if (strstr(body, words[i].name) == NULL) {
                fprintf(stderr, "  %s is missing from the catalog\n", words[i].name);
                CHECK(strstr(body, words[i].name) != NULL);
            }
            CHECK(word_help_basic(words[i].name, help, sizeof help));
            normalize(help, wanted, sizeof wanted);
            if (strstr(flat, wanted) == NULL) {
                fprintf(stderr, "  the catalog has no help for %s\n", words[i].name);
                CHECK(strstr(flat, wanted) != NULL);
            }
        }
    }
    i18n_set_lang(LANG_PT);
}

void test_key_names(void)
{
    char out[200];
    i18n_key_names("F5 roda", out, sizeof out);
    CHECK(strcmp(out, "F5 roda") == 0);
    i18n_show_ctrl_keys(true);
    i18n_key_names("F5 roda (F6), F11 e Ctrl+F1..F4, 0xF5 e F7/F8", out, sizeof out);
    CHECK(strcmp(out, "^5 roda (^6), F11 e Ctrl+F1..F4, 0xF5 e ^7/^8") == 0);
    CHECK(strncmp(tr(S_STUDIO_HELP), "^5", 2) == 0);
    i18n_show_ctrl_keys(false);
    CHECK(strncmp(tr(S_STUDIO_HELP), "F5", 2) == 0);
}

/* Every API word gets a card; the ones with extra lines show them. */
void test_word_card(void)
{
    char card[4096];
    CHECK(word_card("share", card, sizeof card) > 0);
    CHECK(strstr(card, "shared(0)") != NULL); /* the example */
    CHECK(strstr(card, "grab") != NULL);      /* what to read next */
    CHECK(word_card("shared", card, sizeof card) > 0 && strstr(card, "share(") != NULL);
    CHECK(word_card("move", card, sizeof card) > 0 && strstr(card, "move(") != NULL);
    /* where it is used, and the module it comes from */
    char want[96];
    snprintf(want, sizeof want, tr(S_CARD_MODULE), module_name(MOD_SPELLS));
    CHECK(word_card("cast", card, sizeof card) > 0 && strstr(card, want) != NULL);
    CHECK(word_card("on_spells", card, sizeof card) > 0 && strstr(card, tr(S_CARD_WHERE_RUN)) != NULL);
    CHECK(word_card("look", card, sizeof card) > 0 && strstr(card, tr(S_CARD_WHERE_RUN)) == NULL &&
          strstr(card, tr(S_CARD_WHERE_COLONY)) == NULL);
    CHECK(word_card("nao_existe", card, sizeof card) == 0 && card[0] == 0);
    int count = 0;
    const KnownWord *words = bot_words(&count);
    for (int i = 0; i < count; i++) {
        if (word_card(words[i].name, card, sizeof card) == 0) {
            fprintf(stderr, "  no card for %s\n", words[i].name);
            CHECK(word_card(words[i].name, card, sizeof card) > 0);
        }
    }
}
