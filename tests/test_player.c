#include "arena/bot.h"
#include "term/font.h"
#include "term/utf8.h"
#include "test.h"
#include "player_tests.h"

/* What surrounds the missions: saves, the tutorial and the handbook. */

bool drawable(const char *s)
{
    uint32_t cp;
    for (size_t used; (used = utf8_decode(s, &cp)) > 0; s += used) {
        if (cp != '\n' && !font_has_glyph(cp)) {
            fprintf(stderr, "  U+%04X is not in the font\n", (unsigned)cp);
            return false;
        }
    }
    return true;
}

void test_player(void)
{
    test_field_reset();
    test_records();
    test_saves();
    test_save_integrity();
    test_new_modes_persistence();
    test_facts_stress();
    test_reading();
    test_tutorial();
    test_guide_and_tracks();
    test_diagrams();
    test_handbook();
    test_knowledge();
    test_route();
    test_docs();
    test_page_view();
    test_api_words();
    test_catalog();
    test_cp_catalog();
    test_en_starters_and_guide();
    test_word_card();
    test_key_names();
    CHECK(bot_words_complete());
}
