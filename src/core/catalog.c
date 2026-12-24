#include "core/catalog.h"

#include <stdio.h>
#include <string.h>

#include "core/catalog_parts.h"
#include "core/files.h"
#include "core/saves.h"

static const CatalogAchievement achievements[CATALOG_ACHIEVEMENTS] = {
    {"first_ac", {"Primeiro AC", "First AC"}, {"Resolveu o primeiro problema do Catálogo.", "Solved your first Catalog problem."}},
    {"warmup", {"Aquecimento Completo", "Warm-Up Complete"}, {"Completou 8 problemas Fáceis.", "Cleared 8 Easy problems."}},
    {"competitor", {"Competidor", "Competitor"}, {"Completou 4 problemas Médios.", "Cleared 4 Medium problems."}},
    {"specialist", {"Especialista", "Specialist"}, {"Completou 8 problemas Médios.", "Cleared 8 Medium problems."}},
    {"master", {"Mestre Algorítmico", "Algorithm Master"}, {"Resolveu seu primeiro problema Difícil.", "Solved your first Hard problem."}},
    {"grandmaster", {"Grão-Mestre do Setor 7", "Sector 7 Grandmaster"}, {"Completou 4 problemas Difíceis.", "Cleared 4 Hard problems."}},
    {"par_star", {"Eficiência Cirúrgica", "Surgical Efficiency"}, {"Passou 5 problemas dentro do par de passos.", "Beat the step par on 5 problems."}},
    {"twenty", {"Vinte Clássicos", "Twenty Classics"}, {"Resolveu 20 problemas do Catálogo.", "Solved 20 Catalog problems."}},
    {"polymath", {"Rato Polímata", "Polymath Rat"}, {"Resolveu ao menos um problema de cada tag.", "Solved at least one problem of every tag."}},
    {"full_cat", {"Catálogo 100%", "Full Catalog"}, {"Resolveu todos os problemas do Catálogo!", "Solved every problem in the Catalog!"}},
};

static const char *const tag_names[CATALOG_TAG_COUNT][LANG_COUNT] = {
    {"Vetores", "Arrays"},
    {"Dois Ponteiros", "Two Pointers"},
    {"Hash/Freq", "Hash/Freq"},
    {"Pilha", "Stack"},
    {"Busca Binária", "Binary Search"},
    {"Prefixos", "Prefix Sum"},
    {"Guloso", "Greedy"},
    {"PD", "DP"},
    {"Matemática", "Math"},
    {"Bits", "Bitwise"},
    {"Texto", "Text"},
    {"Ordenação", "Sorting"},
    {"Grade", "Grid"},
    {"Grafos", "Graphs"},
    {"Backtracking", "Backtracking"},
};

static CatalogProgress prog;
static bool prog_loaded;

static const struct {
    const CatalogProblem *list;
    int count;
} shelves[] = {
    {catalog_easy, CATALOG_EASY},     {catalog_easy_more, CATALOG_EASY_MORE},
    {catalog_medium, CATALOG_MEDIUM}, {catalog_medium_more, CATALOG_MEDIUM_MORE},
    {catalog_hard, CATALOG_HARD},     {catalog_hard_more, CATALOG_HARD_MORE},
};

int catalog_count(void) { return CATALOG_PROBLEMS; }

const CatalogProblem *catalog_at(int i)
{
    if (i < 0 || i >= CATALOG_PROBLEMS) i = 0;
    int s = 0;
    while (i >= shelves[s].count) i -= shelves[s++].count;
    return &shelves[s].list[i];
}

int catalog_total(int diff_filter)
{
    int n = 0;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (diff_filter < 0 || (int)catalog_at(i)->diff == diff_filter) n++;
    }
    return n;
}

int catalog_find(const char *id)
{
    if (id == NULL) return -1;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (strcmp(catalog_at(i)->mission.id, id) == 0) return i;
    }
    return -1;
}

const char *catalog_diff_name(CatalogDiff d, Lang lang)
{
    static const char *const names[CAT_DIFF_COUNT][LANG_COUNT] = {
        {"Fácil", "Easy"},
        {"Médio", "Medium"},
        {"Difícil", "Hard"},
    };
    return (d >= 0 && d < CAT_DIFF_COUNT) ? names[d][lang] : "?";
}

const char *catalog_tag_name(int tag_index, Lang lang)
{
    return (tag_index >= 0 && tag_index < CATALOG_TAG_COUNT) ? tag_names[tag_index][lang] : "?";
}

void catalog_format_tags(unsigned tags, Lang lang, char *out, size_t size)
{
    if (out == NULL || size == 0) return;
    out[0] = 0;
    size_t used = 0;
    for (int i = 0; i < CATALOG_TAG_COUNT; i++) {
        if ((tags & (1u << i)) == 0) continue;
        int n = snprintf(out + used, size - used, "%s[%s]", used ? " " : "", tag_names[i][lang]);
        if (n < 0 || (size_t)n >= size - used) break;
        used += (size_t)n;
    }
}

int catalog_achievement_count(void) { return CATALOG_ACHIEVEMENTS; }

const CatalogAchievement *catalog_achievement_at(int i)
{
    return (i >= 0 && i < CATALOG_ACHIEVEMENTS) ? &achievements[i] : &achievements[0];
}

/* Worked out again from what is solved each time a save is read: a number
 * here never goes up, or players would lose what they have. */
static unsigned compute_achievements(const CatalogProgress *p)
{
    unsigned tags = 0;
    int total = 0, easy = 0, med = 0, hard = 0, par_ok = 0;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (!p->entry[i].solved) continue;
        total++;
        tags |= catalog_at(i)->tags;
        if (catalog_at(i)->diff == CAT_EASY) easy++;
        else if (catalog_at(i)->diff == CAT_MEDIUM) med++;
        else if (catalog_at(i)->diff == CAT_HARD) hard++;
        if (p->entry[i].under_par) par_ok++;
    }
    unsigned mask = 0;
    if (total >= 1) mask |= 1u << 0;
    if (easy >= 8) mask |= 1u << 1;
    if (med >= 4) mask |= 1u << 2;
    if (med >= 8) mask |= 1u << 3;
    if (hard >= 1) mask |= 1u << 4;
    if (hard >= 4) mask |= 1u << 5;
    if (par_ok >= 5) mask |= 1u << 6;
    if (total >= 20) mask |= 1u << 7;
    if (tags == (1u << CATALOG_TAG_COUNT) - 1) mask |= 1u << 8;
    if (total >= CATALOG_PROBLEMS) mask |= 1u << 9;
    return mask;
}

typedef struct {
    CatalogProgress parsed;
    bool future_version;
} CatalogParseCtx;

static bool catalog_parse_record(void *ctx_ptr, char *buf)
{
    CatalogParseCtx *ctx = ctx_ptr;
    memset(&ctx->parsed, 0, sizeof ctx->parsed);
    ctx->parsed.filter_diff = -1;
    ctx->parsed.filter_tag = -1;
    ctx->parsed.active = -1;
    bool recognized = false;

    for (char *line = buf; *line; ) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = 0;

        int ver = 0;
        char id[64];
        int best = 0, par_ok = 0;
        if (line[0] == 0) {
            /* skip blank */
        } else if (strcmp(line, "# RatOS catalog") == 0) {
            recognized = true;
        } else if (line[0] == '#' || strncmp(line, "end ", 4) == 0) {
            /* ignore comments and sealed trailer */
        } else if (sscanf(line, "version %d", &ver) == 1) {
            if (ver < 1 || ver > CATALOG_FORMAT) {
                if (ver > CATALOG_FORMAT) ctx->future_version = true;
                return false;
            }
            recognized = true;
        } else if (sscanf(line, "done %63s %d %d", id, &best, &par_ok) == 3) {
            if (best < 0 || best > 1000000 || (par_ok != 0 && par_ok != 1)) {
                return false;
            }
            int idx = catalog_find(id);
            if (idx >= 0) {
                ctx->parsed.entry[idx].solved = true;
                ctx->parsed.entry[idx].best_steps = best;
                ctx->parsed.entry[idx].under_par = par_ok != 0;
            }
            recognized = true;
        } else {
            return false;
        }
        if (!nl) break;
        line = nl + 1;
    }
    if (!recognized) return false;
    ctx->parsed.unlocked_mask = compute_achievements(&ctx->parsed);
    return true;
}

static void catalog_load(void)
{
    memset(&prog, 0, sizeof prog);
    prog.filter_diff = -1;
    prog.filter_tag = -1;
    prog.active = -1;
    prog_loaded = true;
    char path[SAVE_PATH_BYTES];
    char buf[4096];
    int source = 0;
    CatalogParseCtx ctx;
    memset(&ctx, 0, sizeof ctx);
    if (!save_file_path("catalogo.dat", path, sizeof path)) {
        return;
    }
    if (file_load_record_from(path, buf, sizeof buf, catalog_parse_record, &ctx, &source)) {
        if (source > 0) saves_note_recovery();
        prog = ctx.parsed;
    }
    /* A newer game wrote the file: an older .bak may show the progress,
     * but nothing may be written over the newer record. */
    prog.incompatible = ctx.future_version;
}

CatalogProgress *catalog_progress(void)
{
    if (!prog_loaded) catalog_load();
    return &prog;
}

bool catalog_save(void)
{
    if (!prog_loaded || prog.incompatible) return false;
    char path[SAVE_PATH_BYTES];
    if (!save_file_path("catalogo.dat", path, sizeof path)) return false;
    char buf[4096];
    int n = snprintf(buf, sizeof buf, "# RatOS catalog\nversion %d\n", CATALOG_FORMAT);
    if (n < 0 || (size_t)n >= sizeof buf) {
        prog.write_failed = true;
        return false;
    }
    size_t used = (size_t)n;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (!prog.entry[i].solved) continue;
        n = snprintf(buf + used, sizeof buf - used, "done %s %d %d\n",
                     catalog_at(i)->mission.id, prog.entry[i].best_steps, prog.entry[i].under_par ? 1 : 0);
        if (n < 0 || (size_t)n >= sizeof buf - used) {
            prog.write_failed = true;
            return false;
        }
        used += (size_t)n;
    }
    bool ok = file_write_record(path, buf);
    prog.write_failed = !ok;
    return ok;
}

void catalog_forget(void)
{
    memset(&prog, 0, sizeof prog);
    prog.filter_diff = -1;
    prog.filter_tag = -1;
    prog.active = -1;
    prog_loaded = false;
}

int catalog_active(void)
{
    return catalog_progress()->active;
}

void catalog_set_active(int index)
{
    CatalogProgress *p = catalog_progress();
    p->active = (index >= 0 && index < CATALOG_PROBLEMS) ? index : -1;
}

unsigned catalog_record_pass(CatalogProgress *p, int index, int steps)
{
    if (p == NULL || index < 0 || index >= CATALOG_PROBLEMS) return 0;
    unsigned before = p->unlocked_mask;
    CatalogEntry *e = &p->entry[index];
    e->solved = true;
    if (e->best_steps == 0 || steps < e->best_steps) {
        e->best_steps = steps;
    }
    if (steps <= catalog_at(index)->mission.par) {
        e->under_par = true;
    }
    p->unlocked_mask = compute_achievements(p);
    catalog_save();
    return p->unlocked_mask & ~before;
}

int catalog_solved_count(const CatalogProgress *p, int diff_filter)
{
    int n = 0;
    for (int i = 0; i < CATALOG_PROBLEMS; i++) {
        if (!p->entry[i].solved) continue;
        if (diff_filter >= 0 && (int)catalog_at(i)->diff != diff_filter) continue;
        n++;
    }
    return n;
}

int catalog_achievement_unlocked_count(const CatalogProgress *p)
{
    int n = 0;
    for (int i = 0; i < CATALOG_ACHIEVEMENTS; i++) {
        if (p->unlocked_mask & (1u << i)) n++;
    }
    return n;
}

void catalog_file_name(int index, char *out, size_t size)
{
    snprintf(out, size, "cat-%s.c", catalog_at(index)->mission.id);
}
