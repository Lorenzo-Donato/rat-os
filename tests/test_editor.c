#include "test.h"

#include <string.h>

#include "arena/word_help.h"
#include "core/complete.h"
#include "core/i18n.h"
#include "core/wrap.h"
#include "scenes/code_line.h"
#include "term/utf8.h"
#include "term/grid.h"

static Buffer b; /* large */

static bool text_is(const char *want)
{
    static char got[BUFFER_MAX_LINES * 64];
    buffer_get_text(&b, got, sizeof got);
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "  got:  \"%s\"\n  want: \"%s\"\n", got, want);
        return false;
    }
    return true;
}

static void set(const char *text, int row, int col)
{
    CHECK(buffer_set_text(&b, text));
    buffer_move_to(&b, (TextPos){row, col}, false);
}

static void type(const char *s)
{
    for (; *s != 0; s++) {
        CHECK(*s == '\n' ? buffer_newline(&b) : buffer_type(&b, (uint32_t)(unsigned char)*s));
    }
}

static void select(int r0, int c0, int r1, int c1)
{
    buffer_move_to(&b, (TextPos){r0, c0}, false);
    buffer_move_to(&b, (TextPos){r1, c1}, true);
}

static void test_typing(void)
{
    /* a whole function, typed as people do: the editor must not get in the way */
    set("", 0, 0);
    type("int f(int x) {\nint y = x;\nprintf(\"a\\n\");\n}");
    CHECK(text_is("int f(int x) {\n    int y = x;\n    printf(\"a\\n\");\n}"));
    type("\nint g(void) {\nif (f(1)) {\nf(2);\n}\n}");
    CHECK(text_is("int f(int x) {\n    int y = x;\n    printf(\"a\\n\");\n}\n"
                  "int g(void) {\n    if (f(1)) {\n        f(2);\n    }\n}"));
    /* pairs close, and closing by hand steps over */
    set("", 0, 0);
    type("f(");
    CHECK(text_is("f()") && b.col == 2);
    type(")");
    CHECK(text_is("f()") && b.col == 3);
    set("", 0, 0);
    type("(");
    CHECK(buffer_erase(&b) && text_is(""));
    set("abc", 0, 0);
    type("("); /* glued to a word: no pair */
    CHECK(text_is("(abc"));
    set("// ", 0, 3);
    type("(");
    CHECK(text_is("// ("));
    /* Enter between braces opens the block */
    set("if (x) {}", 0, 8);
    CHECK(buffer_newline(&b) && text_is("if (x) {\n    \n}") && b.row == 1 && b.col == 4);
    /* } alone goes back one level, Backspace eats a level of indentation */
    set("{\n        ", 1, 8);
    type("}");
    CHECK(text_is("{\n    }"));
    set("        x", 0, 8);
    CHECK(buffer_erase(&b) && text_is("    x"));
}

static void test_selection(void)
{
    char out[64];
    TextPos from;
    TextPos to;
    set("um dois\ntres", 0, 3);
    buffer_move_word(&b, 1, true);
    CHECK(buffer_copy(&b, out, sizeof out) == 4 && strcmp(out, "dois") == 0);
    type("2");
    CHECK(text_is("um 2\ntres"));
    select(1, 2, 0, 1); /* backwards */
    CHECK(buffer_selection(&b, &from, &to) && from.row == 0 && to.row == 1);
    buffer_copy(&b, out, sizeof out);
    CHECK(strcmp(out, "m 2\ntr") == 0);
    CHECK(buffer_backspace(&b) && text_is("ues"));
    CHECK(buffer_undo(&b) && text_is("um 2\ntres"));
    CHECK(buffer_redo(&b) && text_is("ues"));
    CHECK(!buffer_redo(&b));
    /* without a selection, copy takes the line */
    set("a\nb", 1, 0);
    CHECK(buffer_copy(&b, out, sizeof out) == 2 && strcmp(out, "b\n") == 0);
    /* an arrow leaves the selection by its side */
    set("abcd", 0, 0);
    select(0, 1, 0, 3);
    buffer_move_left(&b, false);
    CHECK(b.col == 1 && !buffer_selection(&b, &from, &to));
    buffer_select_all(&b);
    CHECK(buffer_backspace(&b) && text_is("") && buffer_line_count(&b) == 1);
    /* words, with accents */
    set("int ra\xc3\xa7\xc3\xa3o = 1;", 0, 4);
    buffer_move_word(&b, 1, false);
    CHECK(b.col == 9);
    CHECK(buffer_erase_word(&b) && text_is("int  = 1;"));
}

static void test_lines(void)
{
    set("a\nb\nc", 0, 1);
    CHECK(buffer_move_lines(&b, 1) && text_is("b\na\nc") && b.row == 1 && b.col == 1);
    CHECK(buffer_move_lines(&b, 1) && text_is("b\nc\na") && !buffer_move_lines(&b, 1));
    CHECK(buffer_move_lines(&b, -1) && text_is("b\na\nc") && b.row == 1);
    select(0, 0, 1, 1); /* a block moves together and stays selected */
    CHECK(buffer_move_lines(&b, 1) && text_is("c\nb\na") && b.row == 2 && b.selecting);
    CHECK(buffer_undo(&b) && text_is("b\na\nc"));
    set("a\nb", 0, 0);
    CHECK(buffer_duplicate_lines(&b) && text_is("a\na\nb") && b.row == 1);
    CHECK(buffer_delete_lines(&b) && text_is("a\nb"));
    buffer_move_to(&b, (TextPos){1, 0}, false);
    CHECK(buffer_delete_lines(&b) && text_is("a"));
    CHECK(buffer_delete_lines(&b) && text_is(""));
    /* comment and uncomment */
    set("    a;\n\n        b;", 0, 0);
    buffer_select_all(&b);
    CHECK(buffer_toggle_comment(&b) && text_is("    // a;\n\n    //     b;"));
    CHECK(buffer_toggle_comment(&b) && text_is("    a;\n\n        b;"));
    /* Tab on a selection moves the lines */
    set("a\nb", 0, 0);
    buffer_select_all(&b);
    CHECK(buffer_indent(&b, 1) && text_is("    a\n    b"));
    CHECK(buffer_indent(&b, -1) && text_is("a\nb"));
    set("ab", 0, 2);
    CHECK(buffer_indent(&b, 1) && text_is("ab  "));
    /* format */
    set("int main(void) {\n  if (x) { /* { */\na(\"}\");\n      } else {\nb;\n}\n}", 2, 0);
    CHECK(buffer_format(&b));
    CHECK(text_is("int main(void) {\n    if (x) { /* { */\n        a(\"}\");\n    } else {\n        b;\n    }\n}"));
    CHECK(!buffer_format(&b)); /* already tidy */
}

/* Comments become // lines that fit; the program stays the same. */
static void test_tidy_comments(void)
{
    set("/* um\n * dois */\nint f(void) {\n/* Sem o cabecalho, o compilador nao conhece quantas_salas(). */\nreturn 1; }", 4, 3);
    CHECK(buffer_format(&b));
    CHECK(text_is("// um\n// dois\nint f(void) {\n    // Sem o cabecalho, o compilador nao conhece\n"
                  "    // quantas_salas().\n    return 1; }"));
    CHECK(b.row == 5 && !buffer_format(&b));
    CHECK(buffer_undo(&b) && b.count == 5);
    set("int distancia_ate_o_ninho = 1000; // ainda nao sabemos", 0, 0);
    CHECK(buffer_format(&b) && text_is("// ainda nao sabemos\nint distancia_ate_o_ninho = 1000;"));

    /* a switch, and braces inside characters */
    buffer_set_text(&b, "switch (n) {\ncase 1:\nif (c == '{') {\nn++;\n}\nbreak;\ndefault:\nn--;\n}\nn = 2;");
    CHECK(buffer_format(&b));
    CHECK(text_is("switch (n) {\n    case 1:\n        if (c == '{') {\n            n++;\n        }\n        break;\n    default:\n        n--;\n}\nn = 2;"));
    CHECK(!buffer_format(&b));
    /* code around a block, a glued line and commented code stay safe */
    static const char *const same[] = {
        "a(); /* um\n  dois */\nb();", "/* um\n  dois */ b();", "/* fim \\ */\nb();", "//\n//     x = 1;",
        "/* aberto\nb();",
    };
    for (size_t i = 0; i < sizeof same / sizeof same[0]; i++) {
        set(same[i], 0, 0);
        CHECK(!buffer_format(&b) && text_is(same[i]));
    }
    set("a(\"/* nao e comentario, e um texto que passa da largura toda */\");", 0, 0);
    CHECK(!buffer_format(&b));
}

/* Every character shows exactly once, inside the window. */
static void test_wrap(void)
{
    static const char *const lines[] = {
        "", "curta", "    printf(\"Salas quentes: %d de %d, e a conta continua\\n\", quentes, n);",
        "        // um comentário comprido, com acentuação, que não cabe numa linha só do editor",
        "umapalavrasemnenhumespacoquenaocabedejeitonenhumnumalinhadesteeditor",
        "                                                            fundo",
    };
    for (size_t i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        for (int cols = 20; cols <= 93; cols++) {
            WrapPiece p[WRAP_PIECES];
            int n = wrap_line(lines[i], cols, p);
            int at = 0;
            bool fits = true;
            for (int k = 0; k < n; k++) {
                fits = fits && p[k].start == at && p[k].indent + p[k].length < cols && wrap_piece_of(p, n, at) == k;
                at += p[k].length;
            }
            CHECK(fits && at == (int)utf8_length(lines[i]));
        }
    }
}

static void test_pointer(void)
{
    int x, y;
    Grid g = {.cols = 100, .rows = 30};
    CHECK(grid_point(&g, 0.5f, 0.5f, 0.2f, &x, &y) && x == 50 && y == 15);
    CHECK(grid_point(&g, 0.894f, 0.5f, 0.2f, &x, &y) && x == 90 && y == 15);
    CHECK(grid_point(&g, 0.894f, 0.5f, 0, &x, &y) && x == 89);
    CHECK(!grid_point(&g, 0, 0, 0.2f, &x, &y));
    CHECK(!grid_point(&g, 1, 0.5f, 0, &x, &y));
    CHECK(!grid_point(&g, -0.1f, 0.5f, 0, &x, &y));
    g = (Grid){.cols = 144, .rows = 48};
    CHECK(grid_point(&g, 0.999f, 0.999f, 0, &x, &y) && x == 143 && y == 47);
    CHECK(buffer_set_text(&b, "ação_2 + x"));
    buffer_move_to(&b, (TextPos){0, 3}, false);
    buffer_select_word(&b);
    TextPos from, to;
    CHECK(buffer_selection(&b, &from, &to) && from.col == 0 && to.col == 6);
    CHECK(buffer_insert_text(&b, "soma") && text_is("soma + x"));
    buffer_move_end(&b, false);
    buffer_select_word(&b);
    CHECK(!buffer_selection(&b, &from, &to));
}

static void test_limits(void)
{
    static char big[BUFFER_LINE_BYTES + 8];
    memset(big, 'x', BUFFER_LINE_BYTES - 1);
    CHECK(buffer_set_text(&b, big));
    buffer_move_end(&b, false);
    CHECK(!buffer_type(&b, 'y') && !buffer_insert_text(&b, "zz") && b.undo.count == 0);
    big[BUFFER_LINE_BYTES - 1] = 'x';
    CHECK(!buffer_set_text(&b, big));
    buffer_set_text(&b, "");
    for (int i = 1; i < BUFFER_MAX_LINES; i++) {
        CHECK(buffer_newline(&b));
    }
    CHECK(!buffer_newline(&b) && !buffer_duplicate_lines(&b) && buffer_line_count(&b) == BUFFER_MAX_LINES);
    CHECK(b.undo.count == BUFFER_UNDO_DEPTH);
}

static void test_brackets(void)
{
    TextPos here;
    TextPos there;
    set("f(\"(\", g(1)); /* ) */", 0, 1);
    CHECK(buffer_matching_bracket(&b, &here, &there) && there.col == 11);
    buffer_move_to(&b, (TextPos){0, 12}, false);
    CHECK(buffer_matching_bracket(&b, &here, &there) && here.col == 11 && there.col == 1);
    set("{\n}", 1, 1);
    CHECK(buffer_matching_bracket(&b, &here, &there) && there.row == 0);
    set("(", 0, 0);
    CHECK(!buffer_matching_bracket(&b, &here, &there));
}

static int find_suggestion(const Suggestions *s, const char *name)
{
    for (int i = 0; i < s->count; i++) {
        if (strcmp(s->at[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void test_complete(void)
{
    static const KnownWord words[] = {{"look", "look(x, y)", HL_API}, {"my_x", "my_x()", HL_API}, {"NORTH", NULL, HL_API}};
    static Suggestions s;
    set("int total = 0;\nto", 1, 2);
    complete_find(&b, words, 3, 2, &s);
    CHECK(s.count == 1 && complete_accept(&b, &s, 0) && text_is("int total = 0;\ntotal"));
    CHECK(buffer_undo(&b) && text_is("int total = 0;\nto"));
    /* a function gets its parentheses, with the cursor where it helps */
    set("lo", 0, 2);
    complete_find(&b, words, 3, 2, &s);
    CHECK(complete_accept(&b, &s, find_suggestion(&s, "look")) && text_is("look()") && b.col == 5);
    set("my", 0, 2);
    complete_find(&b, words, 3, 2, &s);
    CHECK(complete_accept(&b, &s, find_suggestion(&s, "my_x")) && text_is("my_x()") && b.col == 6);
    set("lo(1, 2)", 0, 2);
    complete_find(&b, words, 3, 2, &s);
    CHECK(complete_accept(&b, &s, 0) && text_is("look(1, 2)"));
    set("no", 0, 2); /* the case does not matter */
    complete_find(&b, words, 3, 2, &s);
    CHECK(find_suggestion(&s, "NORTH") >= 0);
    /* a block keeps the indentation */
    set("    for", 0, 7);
    complete_find(&b, words, 3, 2, &s);
    CHECK(complete_accept(&b, &s, find_suggestion(&s, "for")));
    CHECK(text_is("    for (int i = 0; i < ; i++) {\n        \n    }") && b.row == 0 && b.col == 24);
    /* a function the game calls comes whole, and void is not written twice */
    static const KnownWord called[] = {{"on_craft", "void on_craft(int *piece, int n) {\n    $\n}", HL_API}};
    static const char *const begun[] = {"on_c", "void on_c"};
    for (int i = 0; i < 2; i++) {
        set(begun[i], 0, (int)strlen(begun[i]));
        complete_find(&b, called, 1, 2, &s);
        CHECK(complete_accept(&b, &s, find_suggestion(&s, "on_craft")));
        CHECK(text_is("void on_craft(int *piece, int n) {\n    \n}") && b.row == 1 && b.col == 4);
    }
    /* silence in comments, strings, numbers, short words, and by the word itself */
    static const struct {
        const char *text;
        int col;
    } quiet[] = {{"// lo", 5}, {"\"lo", 3}, {"12", 2}, {"l", 1}, {"look", 2}, {"look", 4}};
    for (size_t i = 0; i < sizeof quiet / sizeof quiet[0]; i++) {
        set(quiet[i].text, 0, quiet[i].col);
        complete_find(&b, words, 3, 2, &s);
        CHECK(s.count == 0);
    }
}

/* The signature of the call under the cursor, while the arguments are written. */
static void test_signature(void)
{
    static const KnownWord words[] = {
        {"look", "look(x, y)", HL_API},
        {"my_x", "my_x()", HL_API},
        {"on_craft", "void on_craft(int *piece, int n) {\n    $\n}", HL_API},
        {"NORTH", NULL, HL_API},
    };
    char out[96];
    set("look()", 0, 5);
    const KnownWord *call = complete_call_at(&b, words, 4);
    CHECK(call == &words[0]);
    CHECK(complete_signature(call, out, sizeof out) && strcmp(out, "look(x, y)") == 0);
    CHECK(complete_signature(&words[2], out, sizeof out) && strcmp(out, "void on_craft(int *piece, int n)") == 0);
    CHECK(!complete_signature(&words[3], out, sizeof out) && out[0] == 0);
    CHECK(!complete_signature(NULL, out, sizeof out));
    set("look(1, )", 0, 8);
    CHECK(complete_call_at(&b, words, 4) == &words[0]);
    set("look(1, ", 0, 8);
    CHECK(complete_call_at(&b, words, 4) == &words[0]);
    /* the innermost call that has a name the editor knows */
    set("look(my_x(), 2)", 0, 10);
    CHECK(complete_call_at(&b, words, 4) == &words[1]);
    set("look(my_x(), 2)", 0, 11);
    CHECK(complete_call_at(&b, words, 4) == &words[0]);
    set("if (look(a, b) == WALL) {", 0, 10);
    CHECK(complete_call_at(&b, words, 4) == &words[0]);
    set("look(1); my_x()", 0, 14);
    CHECK(complete_call_at(&b, words, 4) == &words[1]);
    /* outside a call, or inside a comment or a string, there is none */
    set("look(1); ", 0, 9);
    CHECK(complete_call_at(&b, words, 4) == NULL);
    set("int x = 1;", 0, 10);
    CHECK(complete_call_at(&b, words, 4) == NULL);
    set("look", 0, 4);
    CHECK(complete_call_at(&b, words, 4) == NULL);
    set("NORTH", 0, 5);
    CHECK(complete_call_at(&b, words, 4) == NULL);
    set("// look(", 0, 8);
    CHECK(complete_call_at(&b, words, 4) == NULL);
    set("\"look(\"", 0, 6);
    CHECK(complete_call_at(&b, words, 4) == NULL);
}

/* The function the exercise asks for is marked in the editor, and suggested. */
static void test_goal(void)
{
    static const KnownWord base[] = {{"ler", "ler()", HL_API}, {"NULL", NULL, HL_API}};
    static Suggestions s;
    KnownWord out[3];
    int n = complete_words_goal(base, 2, "limita", out);
    CHECK(n == 3 && strcmp(out[2].name, "limita") == 0 && out[2].usage == NULL && out[2].tone == HL_GOAL);
    CHECK(complete_words_goal(base, 2, NULL, out) == 2 && out[0].tone == HL_API && out[1].tone == HL_API);
    static const KnownWord named[] = {{"limita", "limita(x)", HL_API}, {"NULL", NULL, HL_API}};
    n = complete_words_goal(named, 2, "limita", out);
    CHECK(n == 2 && out[0].tone == HL_GOAL && strcmp(out[0].usage, "limita(x)") == 0 && out[1].tone == HL_API);
    set("li", 0, 2);
    complete_find(&b, out, n, 2, &s);
    CHECK(find_suggestion(&s, "limita") >= 0);
    const char *line = "int limita(int x) { // limita";
    unsigned char kinds[128];
    bool in_comment = false;
    highlight_line(line, kinds, &in_comment, out, n);
    const char *first = strstr(line, "limita");
    const char *second = strstr(first + 1, "limita");
    CHECK(kinds[first - line] == HL_GOAL && kinds[second - line] == HL_COMMENT);
    CHECK(kinds[second - line - 1] == HL_COMMENT);
    Style goal = code_style(HL_GOAL, PAL_BG);
    CHECK(goal.fg == PAL_BG && goal.bg == PAL_AMBER);
}

/* Where a word of the API can be written, and the line that says it. */
static void test_notice(void)
{
    static const KnownWord words[] = {
        {"look", "look(x, y)", HL_API},
        {"move", "move(dir)", HL_MOVE},
        {"route", "route(x, y)", HL_API},
        {"on_turn_started", "void on_turn_started(void) {\n    $\n}", HL_API},
    };
    char out[300];
    /* the studio has its own host: the Arena's words are not there */
    set("void f(void) {\n    move(EAST);\n}", 1, 5);
    CHECK(word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out) && strstr(out, "move") != NULL);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_ARENA, 0, out, sizeof out));
    /* a constant counts too, without a call */
    set("int x = FARM;", 0, 9);
    CHECK(word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out) && strstr(out, "FARM") != NULL);
    /* ler is the studio's own, and is in no API table */
    set("int x = ler();", 0, 9);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out));
    /* a name the program declares is its own, not the game's */
    set("int count = 0;\ncount = count + 1;", 1, 2);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out));
    set("int look(int x) { return x; }\nint y = look(2);", 1, 10);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out));
    /* comments and strings are not code */
    set("// move(EAST);", 0, 5);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out));
    set("printf(\"move\");", 0, 9);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out));
    /* inside the arguments, the call says which word it is */
    set("look(1, )", 0, 7);
    CHECK(word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out) && strstr(out, "look") != NULL);
    /* a module the run did not take: only in the Arena, and only while locked */
    set("void f(void) {\n    route(1, 2);\n}", 1, 7);
    CHECK(!word_notice(&b, words, 4, WORD_PLACE_ARENA, 0, out, sizeof out));
    CHECK(word_notice(&b, words, 4, WORD_PLACE_ARENA, MODULE_BIT(MOD_ATLAS), out, sizeof out) &&
          strstr(out, "Atlas") != NULL);
    /* a constant comes with its module too */
    set("int x = TOWER;", 0, 9);
    CHECK(word_notice(&b, words, 4, WORD_PLACE_ARENA, MODULE_BIT(MOD_WALLS), out, sizeof out) &&
          strstr(out, "Torres") != NULL);
    /* a module word written in the studio is just an Arena word */
    set("void f(void) {\n    route(1, 2);\n}", 1, 7);
    CHECK(word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out));
    /* the notice is translated */
    i18n_set_lang(LANG_EN);
    set("move(EAST);", 0, 2);
    CHECK(word_notice(&b, words, 4, WORD_PLACE_STUDIO, 0, out, sizeof out) && strstr(out, "Arena") != NULL);
    i18n_set_lang(LANG_PT);
}

void test_editor(void)
{
    CHECK(buffer_init(&b));
    test_typing();
    test_selection();
    test_lines();
    test_tidy_comments();
    test_wrap();
    test_pointer();
    test_limits();
    test_brackets();
    test_complete();
    test_signature();
    test_goal();
    test_notice();
    buffer_free(&b);
}
