#include "progress/save_files.h"

#include <stdio.h>

#include "arena/drills.h"
#include "arena/fields.h"
#include "core/catalog.h"
#include "core/mission.h"
#include "memories/memories.h"
#include "story/story.h"

bool save_file_name(int i, char *out, size_t size)
{
    static const char *const fixed[] = {
        "save.ini", "campanha.dat", "fazenda.dat", "batalhas.dat", "arena-campeao.wt",
        "arena-visita.wt", "conquista.dat", "run.dat", "partidas.dat", "replay.txt",
        "historia.dat", "catalogo.dat", "memorias.dat", "treino-api.dat", "run-ultima.dat", "run-anterior.dat",
        "manual.dat",
    };
    const int count = (int)(sizeof fixed / sizeof fixed[0]);
    const int missions = mission_count();
    const int fields = field_total();
    const int chapters = story_count();
    const int catalog = catalog_count();
    if (i < count) {
        snprintf(out, size, "%s", fixed[i]);
    } else if (i < count + missions) {
        mission_file_name(i - count, out, size);
    } else if (i < count + missions + fields) {
        field_file_name(i - count - missions, out, size);
    } else if (i < count + missions + 2 * fields) {
        field_history_name(i - count - missions - fields, out, size);
    } else if (i < count + missions + 2 * fields + chapters) {
        story_file_name(i - count - missions - 2 * fields, out, size);
    } else if (i < count + missions + 2 * fields + chapters + catalog) {
        catalog_file_name(i - count - missions - 2 * fields - chapters, out, size);
    } else if (i < count + missions + 2 * fields + chapters + catalog + MEMORIES_EXERCISES) {
        memories_file_name(i - count - missions - 2 * fields - chapters - catalog, out, size);
    } else if (i < count + missions + 2 * fields + chapters + catalog + MEMORIES_EXERCISES + drill_count()) {
        drill_file_name(i - count - missions - 2 * fields - chapters - catalog - MEMORIES_EXERCISES, out, size);
    } else {
        return false;
    }
    return true;
}
