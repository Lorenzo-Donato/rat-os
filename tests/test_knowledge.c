/* What the player met, shared by the modules, and the pages it reveals. */
#include <string.h>

#include "core/catalog.h"
#include "core/files.h"
#include "core/saves.h"
#include "guide/activity.h"
#include "guide/handbook.h"
#include "guide/knowledge.h"
#include "guide/topics.h"
#include "memories/progress.h"
#include "player_tests.h"
#include "progress/progress.h"
#include "progress/save_files.h"
#include "story/story.h"
#include "test.h"

static void forget(void)
{
    progress_forget();
    story_forget();
    catalog_forget();
    memories_forget();
    knowledge_forget();
}

static bool taught(ActivityKind kind, int index)
{
    for (int t = 0; t < topic_count(); t++) {
        if (topic_teaches(t, (Activity){kind, index})) {
            return true;
        }
    }
    return false;
}

static void test_topics(void)
{
    Activity all[TOPIC_ACTIVITIES_MOST];
    for (int t = 0; t < topic_count(); t++) {
        CHECK(topic_find(topic_page(t)) == t);
        CHECK(strcmp(handbook_page(handbook_index(topic_page(t)))->id, topic_page(t)) == 0);
        const int n = topic_activities(t, all);
        CHECK(n > 0 && n < TOPIC_ACTIVITIES_MOST);
    }
    /* whoever finishes a module met all it teaches: nothing stays hidden for good */
    static const ActivityKind whole[] = {ACTIVITY_MISSION, ACTIVITY_PROBLEM, ACTIVITY_EXERCISE};
    for (size_t k = 0; k < sizeof whole / sizeof whole[0]; k++) {
        for (int i = 0; i < activity_count(whole[k]); i++) {
            if (!taught(whole[k], i)) {
                fprintf(stderr, "  no topic for %s\n", activity_id((Activity){whole[k], i}));
                CHECK(false);
            }
        }
    }
    /* no lesson of C is left out of the table, and no page of the Arena is in it */
    for (int i = 0; i < handbook_count(); i++) {
        const HandbookPage *p = handbook_page(i);
        const bool lesson = strncmp(p->title[LANG_EN], "C: ", 3) == 0 || strncmp(p->title[LANG_EN], "Memory ", 7) == 0 ||
                            strncmp(p->title[LANG_EN], "Patterns: ", 10) == 0;
        CHECK((topic_find(p->id) >= 0) == lesson);
    }
}

static KnowledgeState state(const char *page)
{
    return knowledge_of(page).state;
}

static void pass(int mission)
{
    MissionReport rep;
    memset(&rep, 0, sizeof rep);
    rep.status = MISSION_PASSED;
    rep.shape = 7;
    brain_record(progress(), mission, &rep);
}

static void test_states(void)
{
    forget();
    CHECK(!knowledge_of("arena").topic && !knowledge_of("teclas").topic);
    CHECK(knowledge_of("bits").topic && state("bits") == KNOWLEDGE_NEW && knowledge_news() == NULL);

    knowledge_present(ACTIVITY_MISSION, mission_find("terminal"));
    CHECK(state("bits") == KNOWLEDGE_DISCOVERED && knowledge_of("bits").current && state("heap") == KNOWLEDGE_NEW);
    const char *news = knowledge_news();
    CHECK(news != NULL && strcmp(news, "bits") == 0 && knowledge_news() == NULL);
    knowledge_present(ACTIVITY_MISSION, mission_find("portas"));
    CHECK(knowledge_news() == NULL); /* already revealed */

    /* practiced in one module, revealed for all */
    pass(mission_find("terminal"));
    CHECK(state("bits") == KNOWLEDGE_PRACTICED && knowledge_of("bits").done == 1);
    catalog_progress()->entry[catalog_find("cp_single")].solved = true;
    pass(mission_find("portas"));
    CHECK(state("bits") == KNOWLEDGE_MASTERED && knowledge_of("bits").done == 3);
    knowledge_present(ACTIVITY_EXERCISE, memories_first(3));
    CHECK(state("heap") == KNOWLEDGE_DISCOVERED && state("memorias-4") == KNOWLEDGE_DISCOVERED);
    CHECK(!knowledge_of("bits").current && knowledge_page_now(ACTIVITY_MISSION) == NULL);
    CHECK(strcmp(knowledge_page_now(ACTIVITY_EXERCISE), "heap") == 0);
    knowledge_present(ACTIVITY_CHAPTER, 4);
    CHECK(state("pilha") == KNOWLEDGE_DISCOVERED);
    CHECK(state("ponteiros") == KNOWLEDGE_NEW);
    knowledge_present(ACTIVITY_CHAPTER, 5); /* the story teaches pointers too */
    CHECK(state("ponteiros") == KNOWLEDGE_DISCOVERED);

    /* a topic with one activity is consolidated by it, unless it took many failures */
    const int list = mission_find("lista");
    progress()->missions[list].failures = progress()->missions[list].failures_before = 5;
    CHECK(state("lista") == KNOWLEDGE_DISCOVERED);
    pass(list);
    CHECK(state("lista") == KNOWLEDGE_PRACTICED);
    progress()->missions[list].failures_before = 0;
    CHECK(state("lista") == KNOWLEDGE_MASTERED);

    /* a battle is about no lesson */
    knowledge_present(ACTIVITY_FIELD, activity_count(ACTIVITY_FIELD) + 1);
    CHECK(knowledge_page_now(ACTIVITY_FIELD) == NULL);
    forget();
    CHECK(state("bits") == KNOWLEDGE_NEW);
}

static void test_record(void)
{
    char path[SAVE_PATH_BYTES], text[4096];
    CHECK(file_make_dir(player_dir) && saves_init(player_dir, "Antigo", save_file_name));
    saves_delete(0);
    CHECK(saves_create(0, "Manual", 1000));
    forget();

    /* a save from before manual.dat already knows what was done in it */
    pass(mission_find("endereco"));
    progress_save();
    forget();
    CHECK(save_file_path("manual.dat", path, sizeof path) && !file_exists(path));
    CHECK(state("ponteiros") == KNOWLEDGE_PRACTICED && state("heap") == KNOWLEDGE_NEW);

    knowledge_present(ACTIVITY_MISSION, mission_find("duplica"));
    CHECK(file_exists(path));
    knowledge_present(ACTIVITY_MISSION, mission_find("turno"));
    forget();
    CHECK(state("heap") == KNOWLEDGE_DISCOVERED && state("threads") == KNOWLEDGE_DISCOVERED);

    /* a damaged record gives way to the one before it */
    CHECK(file_write(path, "#sealed\n# RatOS handbook\nversion 1\nseen bits\nend 00000000\n"));
    forget();
    CHECK(state("bits") == KNOWLEDGE_NEW && state("heap") == KNOWLEDGE_DISCOVERED);

    /* a page that is gone is ignored; a record from a newer game is not written over */
    CHECK(file_write_record(path, "# RatOS handbook\nversion 1\nseen pagina-antiga\nseen bits\n"));
    forget();
    CHECK(state("bits") == KNOWLEDGE_DISCOVERED && !knowledge_incompatible());
    CHECK(file_write_record(path, "# RatOS handbook\nversion 99\nnew thing\n"));
    forget();
    knowledge_present(ACTIVITY_MISSION, mission_find("lista"));
    CHECK(knowledge_incompatible() && state("lista") == KNOWLEDGE_DISCOVERED);
    CHECK(file_read(path, text, sizeof text) && strstr(text, "version 99\n") != NULL);

    saves_delete(0);
    CHECK(!file_exists(path));
    saves_close();
    forget();
}

void test_knowledge(void)
{
    test_topics();
    test_states();
    test_record();
}
