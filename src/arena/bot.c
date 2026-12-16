#include "arena/bot.h"

#include <stdio.h>
#include <string.h>

#include "vm/messages.h"

/* What a host function needs to answer for one rat. */
typedef struct {
    Arena *arena;
    int index;
    Side side;
    Intent *intent;
    ColonyOrder *order;
    BotReport *report;
    bool may_act;
} BotCtx;

static const char *const callback_names[CB_COUNT] = {
    "on_enemy_detected", "on_resource_depleted", "on_unit_damaged", "on_route_blocked",
    "on_inventory_full", "on_turn_started", "on_turn_ended", "on_colony_turn",
};

const char *bot_callback_name(Callback cb)
{
    return cb >= 0 && cb < CB_COUNT ? callback_names[cb] : "";
}

/* The rat being asked; for the whole colony, someone who stands on the
 * nest and carries nothing. */
static const Unit *me(const BotCtx *c)
{
    static Unit nobody;
    if (c->index >= 0) {
        return &c->arena->units[c->index];
    }
    nobody = (Unit){.side = c->side, .x = c->arena->colony[c->side].nest_x, .y = c->arena->colony[c->side].nest_y};
    return &nobody;
}

static const Colony *ours(const BotCtx *c)
{
    return &c->arena->colony[c->side];
}

/* --- reading the world ------------------------------------------------------- */

static int32_t api_my_id(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->id;
}

static int32_t api_my_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->x;
}

static int32_t api_my_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->y;
}

static int32_t api_my_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->hp;
}

static int32_t api_my_cargo(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->cargo;
}

static int32_t api_cargo_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return me(ctx)->cargo_max;
}

static int32_t api_turn(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->turn + 1;  /* the turn being decided */
}

static int32_t api_map_width(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->w;
}

static int32_t api_map_height(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->h;
}

static int32_t api_nest_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->nest_x;
}

static int32_t api_nest_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->nest_y;
}

static int32_t api_stored(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->stored;
}

static int32_t api_goal(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ((BotCtx *)ctx)->arena->goal;
}

/* The tile as the colony remembers it. Off the map reads as a wall. */
static int32_t api_look(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1])) {
        return TILE_WALL;
    }
    return ours(ctx)->seen[args[1]][args[0]];
}

/* Bytes left in a deposit the colony can see now; -1 if it cannot. */
static int32_t api_crumbs(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !ours(ctx)->visible[args[1]][args[0]]) {
        return -1;
    }
    return a->tile[args[1]][args[0]] == TILE_CRUMBS ? a->amount[args[1]][args[0]] : 0;
}

enum { WHO_UNKNOWN = -1, WHO_NOBODY = 0, WHO_ALLY = 1, WHO_ENEMY = 2 };

static int32_t api_unit_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const Arena *a = ((BotCtx *)ctx)->arena;
    if (!arena_in_bounds(a, args[0], args[1]) || !ours(ctx)->visible[args[1]][args[0]]) {
        return WHO_UNKNOWN;
    }
    int u = arena_unit_at(a, args[0], args[1]);
    if (u < 0) {
        return WHO_NOBODY;
    }
    return a->units[u].side == ((BotCtx *)ctx)->side ? WHO_ALLY : WHO_ENEMY;
}

/* --- the colony ---------------------------------------------------------------- */

static int32_t api_my_kind(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return (int32_t)me(ctx)->kind;
}

static int distance(const Unit *u, int x, int y)
{
    int dx = x > u->x ? x - u->x : u->x - x;
    int dy = y > u->y ? y - u->y : u->y - y;
    return dx + dy;
}

/* The nearest cell the colony remembers with this on it. */
static bool nearest_cell(const BotCtx *c, int what, int *fx, int *fy)
{
    const Arena *a = c->arena;
    const Unit *u = me(c);
    int best = ARENA_MAX_W + ARENA_MAX_H;
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            int dist = distance(u, x, y);
            if (ours(c)->seen[y][x] == what && dist < best && dist > 0) {
                best = dist;
                *fx = x;
                *fy = y;
            }
        }
    }
    return best < ARENA_MAX_W + ARENA_MAX_H;
}

static int32_t api_nearest_x(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    int x = -1;
    int y = -1;
    return nearest_cell(ctx, args[0], &x, &y) ? x : -1;
}

static int32_t api_nearest_y(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    int x = -1;
    int y = -1;
    return nearest_cell(ctx, args[0], &x, &y) ? y : -1;
}

/* The nearest enemy in sight, or NULL. */
static const Unit *nearest_enemy(const BotCtx *c)
{
    const Unit *best = NULL;
    for (int i = 0; i < c->arena->unit_count; i++) {
        const Unit *u = &c->arena->units[i];
        if (u->alive && u->side != c->side && ours(c)->visible[u->y][u->x] &&
            (best == NULL || distance(me(c), u->x, u->y) < distance(me(c), best->x, best->y))) {
            best = u;
        }
    }
    return best;
}

static int32_t api_enemy_x(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Unit *u = nearest_enemy(ctx);
    return u != NULL ? u->x : -1;
}

static int32_t api_enemy_y(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const Unit *u = nearest_enemy(ctx);
    return u != NULL ? u->y : -1;
}

/* The kind of the building at a cell in sight; negative if a rival's. */
static int32_t api_building_at(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    if (!arena_in_bounds(c->arena, args[0], args[1]) || !ours(c)->visible[args[1]][args[0]]) {
        return 0;
    }
    int b = arena_building_at(c->arena, args[0], args[1]);
    if (b < 0) {
        return 0;
    }
    int kind = (int)c->arena->buildings[b].kind;
    return c->arena->buildings[b].side == c->side ? kind : -kind;
}

/* Work left on the colony's own building at a cell; 0 when ready. */
static int32_t api_work_left(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    int b = arena_building_at(c->arena, args[0], args[1]);
    return b >= 0 && c->arena->buildings[b].side == c->side ? c->arena->buildings[b].work : 0;
}

static int32_t api_count(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    return arena_count(c->arena, c->side, (Kind)args[0]);
}

static int32_t api_price(void *ctx, const int32_t *args, int argc)
{
    (void)ctx; (void)argc;
    return kind_facts((Kind)args[0])->cost;
}

static int32_t api_population(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return arena_population(c->arena, c->side);
}

static int32_t api_population_max(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    const BotCtx *c = ctx;
    return arena_population_max(c->arena, c->side);
}

static int32_t api_nest_hp(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->nest_hp;
}

static int32_t api_debt(void *ctx, const int32_t *args, int argc)
{
    (void)args; (void)argc;
    return ours(ctx)->debt;
}

static int32_t api_knows(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return args[0] >= 0 && args[0] < TECH_COUNT && ours(ctx)->tech[args[0]];
}

/* Only with cartography researched. */
static int32_t api_route(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    const BotCtx *c = ctx;
    const Unit *u = me(c);
    return ours(c)->tech[TECH_MAP] ? arena_route(c->arena, c->side, u->x, u->y, args[0], args[1]) : -1;
}

static void check_shared(int32_t slot, const char *fn)
{
    if (slot < 0 || slot >= ARENA_SHARED) {
        vm_host_fail("%s(%d): o mural da colônia tem %d posições, de 0 a %d", fn, slot, ARENA_SHARED, ARENA_SHARED - 1);
    }
}

static int32_t api_shared(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_shared(args[0], "shared");
    return ours(ctx)->shared[args[0]];
}

static int32_t api_share(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_shared(args[0], "share");
    BotCtx *c = ctx;
    c->arena->colony[c->side].shared[args[0]] = args[1];
    return 0;
}

/* The first order of each sort in a turn is the one that counts. */
static int32_t api_recruit(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->recruit == 0) {
        o->recruit = args[0];
        o->line = vm_host_line();
    }
    return 0;
}

static int32_t api_research(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    ColonyOrder *o = ((BotCtx *)ctx)->order;
    if (o->research == 0) {
        o->research = args[0] + 1;
        o->line = vm_host_line();
    }
    return 0;
}

/* --- acting ------------------------------------------------------------------ */

static bool named_after(const VmSnapshot *m, int i)
{
    for (int k = i + 1; k < m->object_count; k++) {
        if (strcmp(m->objects[k].name, m->objects[i].name) == 0) {
            return true;
        }
    }
    return false;
}

/* Writes the plain variables alive now, innermost first. One hidden by
 * another of the same name is left out, and so is one without a value. */
static void note_variables(const VmSnapshot *m, char *out, size_t size)
{
    out[0] = 0;
    for (int i = m->object_count - 1; i >= 0; i--) {
        const VmObject *o = &m->objects[i];
        bool plain = !o->heap && !o->pointers && !o->record && o->cells == 1 && o->shown == 1;
        if (!plain || !m->written[o->first] || named_after(m, i)) {
            continue;
        }
        char item[VM_LABEL_BYTES + 16];
        int n = snprintf(item, sizeof item, "%s%s=%d", out[0] != 0 ? "  " : "", o->name, (int)m->cells[o->first]);
        size_t used = strlen(out);
        if (used + (size_t)n + 1 > size) {
            return;
        }
        memcpy(out + used, item, (size_t)n + 1);
    }
}

/* Adds the steps of a call to the rat's turn, while they fit. */
static void note_trail(BotReport *rep, const VmResult *run)
{
    for (int i = 0; i < run->trace_count && rep->trail_count < BOT_TRAIL; i++) {
        BotStep *s = &rep->trail[rep->trail_count++];
        s->file = (int16_t)run->trace[i].file;
        s->line = (int16_t)run->trace[i].line;
        note_variables(&run->trace[i], s->vars, sizeof s->vars);
    }
}

static int32_t act_on(void *ctx, ActionKind kind, int dir, int what)
{
    BotCtx *c = ctx;
    if (!c->may_act || c->intent->kind != ACT_NONE) {
        if (c->report->ignored == 0) {
            c->report->ignored_line = vm_host_line();
        }
        c->report->ignored++;
        return 0;
    }
    c->intent->kind = kind;
    c->intent->dir = dir;
    c->intent->what = what;
    c->intent->line = vm_host_line();
    VmSnapshot now;
    vm_host_memory(&now);
    note_variables(&now, c->report->seen, sizeof c->report->seen);
    return 0;
}

static int32_t act(void *ctx, ActionKind kind, int dir)
{
    return act_on(ctx, kind, dir, 0);
}

static int32_t api_build(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act_on(ctx, ACT_BUILD, args[0], args[1]);
}

static int32_t api_repair(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_REPAIR, args[0]);
}

static int32_t api_move(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_MOVE, args[0]);
}

static int32_t api_gather(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_GATHER, args[0]);
}

static int32_t api_drop(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_DROP, args[0]);
}

static int32_t api_attack(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    return act(ctx, ACT_ATTACK, args[0]);
}

/* --- memory between turns -------------------------------------------------------- */

static void check_slot(int32_t slot, const char *fn)
{
    if (slot < 0 || slot >= ARENA_MEMORY) {
        vm_host_fail("%s(%d): a memória do rato tem %d posições, de 0 a %d", fn, slot, ARENA_MEMORY, ARENA_MEMORY - 1);
    }
}

static int32_t api_recall(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(args[0], "recall");
    return me(ctx)->memory[args[0]];
}

static int32_t api_remember(void *ctx, const int32_t *args, int argc)
{
    (void)argc;
    check_slot(args[0], "remember");
    BotCtx *c = ctx;
    if (c->index < 0) {
        return 0; /* the colony as a whole writes on the board: share */
    }
    c->arena->units[c->index].memory[args[0]] = args[1];
    return 0;
}

static const VmHostFunc api[] = {
    {"my_id", 0, false, api_my_id},
    {"my_x", 0, false, api_my_x},
    {"my_y", 0, false, api_my_y},
    {"my_hp", 0, false, api_my_hp},
    {"my_cargo", 0, false, api_my_cargo},
    {"cargo_max", 0, false, api_cargo_max},
    {"turn", 0, false, api_turn},
    {"map_width", 0, false, api_map_width},
    {"map_height", 0, false, api_map_height},
    {"nest_x", 0, false, api_nest_x},
    {"nest_y", 0, false, api_nest_y},
    {"stored", 0, false, api_stored},
    {"goal", 0, false, api_goal},
    {"look", 2, false, api_look},
    {"crumbs", 2, false, api_crumbs},
    {"unit_at", 2, false, api_unit_at},
    {"move", 1, true, api_move},
    {"gather", 1, true, api_gather},
    {"drop", 1, true, api_drop},
    {"attack", 1, true, api_attack},
    {"recall", 1, false, api_recall},
    {"remember", 2, true, api_remember},
    {"my_kind", 0, false, api_my_kind},
    {"nearest_x", 1, false, api_nearest_x},
    {"nearest_y", 1, false, api_nearest_y},
    {"enemy_x", 0, false, api_enemy_x},
    {"enemy_y", 0, false, api_enemy_y},
    {"building_at", 2, false, api_building_at},
    {"work_left", 2, false, api_work_left},
    {"count", 1, false, api_count},
    {"price", 1, false, api_price},
    {"population", 0, false, api_population},
    {"population_max", 0, false, api_population_max},
    {"nest_hp", 0, false, api_nest_hp},
    {"debt", 0, false, api_debt},
    {"knows", 1, false, api_knows},
    {"route", 2, false, api_route},
    {"shared", 1, false, api_shared},
    {"share", 2, true, api_share},
    {"build", 2, true, api_build},
    {"repair", 1, true, api_repair},
    {"recruit", 1, true, api_recruit},
    {"research", 1, true, api_research},
};

static const VmConst consts[] = {
    {"NORTH", DIR_NORTH}, {"EAST", DIR_EAST}, {"SOUTH", DIR_SOUTH}, {"WEST", DIR_WEST},
    {"UNKNOWN", TILE_UNKNOWN}, {"FLOOR", TILE_FLOOR}, {"WALL", TILE_WALL},
    {"CRUMBS", TILE_CRUMBS}, {"NEST", TILE_NEST},
    {"NOBODY", WHO_NOBODY}, {"ALLY", WHO_ALLY}, {"ENEMY", WHO_ENEMY},
    {"MEMORY_SLOTS", ARENA_MEMORY},
    {"BUILDING", TILE_BUILDING}, {"CORRUPT", TILE_CORRUPT}, {"RIVAL_NEST", TILE_RIVAL_NEST},
    {"STORE", BUILD_STORE}, {"FARM", BUILD_FARM}, {"TOWER", BUILD_TOWER}, {"BARRACKS", BUILD_BARRACKS},
    {"LAB", BUILD_LAB}, {"RADAR", BUILD_RADAR}, {"FENCE", BUILD_FENCE},
    {"WORKER", UNIT_WORKER}, {"SCOUT", UNIT_SCOUT}, {"SOLDIER", UNIT_SOLDIER}, {"ENGINEER", UNIT_ENGINEER},
    {"CARRIER", UNIT_CARRIER}, {"MEDIC", UNIT_MEDIC},
    {"CARTOGRAPHY", TECH_MAP}, {"BIG_CHEEKS", TECH_CHEEKS}, {"SHARP_TEETH", TECH_TEETH}, {"FAST_CLOCK", TECH_CLOCK},
};

#define API_COUNT ((int)(sizeof api / sizeof api[0]))
#define CONST_COUNT ((int)(sizeof consts / sizeof consts[0]))

const KnownWord *bot_words(int *count)
{
    static const KnownWord words[] = {
        {"my_id", "my_id()", HL_API}, {"my_x", "my_x()", HL_API}, {"my_y", "my_y()", HL_API},
        {"my_hp", "my_hp()", HL_API}, {"my_cargo", "my_cargo()", HL_API},
        {"cargo_max", "cargo_max()", HL_API}, {"turn", "turn()", HL_API},
        {"map_width", "map_width()", HL_API}, {"map_height", "map_height()", HL_API},
        {"nest_x", "nest_x()", HL_API}, {"nest_y", "nest_y()", HL_API}, {"stored", "stored()", HL_API},
        {"goal", "goal()", HL_API}, {"look", "look(x, y)", HL_API}, {"crumbs", "crumbs(x, y)", HL_API},
        {"unit_at", "unit_at(x, y)", HL_API}, {"move", "move(dir)", HL_MOVE},
        {"gather", "gather(dir)", HL_CARGO}, {"drop", "drop(dir)", HL_CARGO},
        {"attack", "attack(dir)", HL_FIGHT}, {"recall", "recall(i)", HL_API},
        {"remember", "remember(i, value)", HL_API}, {"my_kind", "my_kind()", HL_API},
        {"nearest_x", "nearest_x(what)", HL_API}, {"nearest_y", "nearest_y(what)", HL_API},
        {"enemy_x", "enemy_x()", HL_API}, {"enemy_y", "enemy_y()", HL_API},
        {"building_at", "building_at(x, y)", HL_API}, {"work_left", "work_left(x, y)", HL_API},
        {"count", "count(kind)", HL_API}, {"price", "price(kind)", HL_API},
        {"population", "population()", HL_API}, {"population_max", "population_max()", HL_API},
        {"nest_hp", "nest_hp()", HL_API}, {"debt", "debt()", HL_API}, {"knows", "knows(tech)", HL_API}, {"route", "route(x, y)", HL_API},
        {"shared", "shared(i)", HL_API}, {"share", "share(i, value)", HL_API},
        {"build", "build(dir, kind)", HL_CARGO}, {"repair", "repair(dir)", HL_CARGO},
        {"recruit", "recruit(kind)", HL_CARGO}, {"research", "research(tech)", HL_CARGO}, {"NORTH", NULL, HL_API}, {"EAST", NULL, HL_API},
        {"SOUTH", NULL, HL_API}, {"WEST", NULL, HL_API}, {"UNKNOWN", NULL, HL_API}, {"FLOOR", NULL, HL_API},
        {"WALL", NULL, HL_API}, {"CRUMBS", NULL, HL_API}, {"NEST", NULL, HL_API}, {"NOBODY", NULL, HL_API},
        {"ALLY", NULL, HL_API}, {"ENEMY", NULL, HL_API}, {"MEMORY_SLOTS", NULL, HL_API},
        {"BUILDING", NULL, HL_API}, {"CORRUPT", NULL, HL_API}, {"RIVAL_NEST", NULL, HL_API},
        {"STORE", NULL, HL_API}, {"FARM", NULL, HL_API}, {"TOWER", NULL, HL_API}, {"BARRACKS", NULL, HL_API},
        {"LAB", NULL, HL_API}, {"RADAR", NULL, HL_API}, {"FENCE", NULL, HL_API}, {"WORKER", NULL, HL_API},
        {"SCOUT", NULL, HL_API}, {"SOLDIER", NULL, HL_API}, {"ENGINEER", NULL, HL_API},
        {"CARRIER", NULL, HL_API}, {"MEDIC", NULL, HL_API}, {"CARTOGRAPHY", NULL, HL_API},
        {"BIG_CHEEKS", NULL, HL_API}, {"SHARP_TEETH", NULL, HL_API}, {"FAST_CLOCK", NULL, HL_API},
        {"on_enemy_detected", NULL, HL_API}, {"on_resource_depleted", NULL, HL_API},
        {"on_unit_damaged", NULL, HL_API}, {"on_route_blocked", NULL, HL_API},
        {"on_inventory_full", NULL, HL_API}, {"on_turn_started", NULL, HL_API},
        {"on_turn_ended", NULL, HL_API}, {"on_colony_turn", NULL, HL_API},
    };
    *count = (int)(sizeof words / sizeof words[0]);
    return words;
}

/* True if the list above names everything the game offers, in order. */
bool bot_words_complete(void)
{
    int count;
    const KnownWord *w = bot_words(&count);
    if (count != API_COUNT + CONST_COUNT + CB_COUNT) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        const char *name = i < API_COUNT               ? api[i].name
                         : i < API_COUNT + CONST_COUNT ? consts[i - API_COUNT].name
                                                       : bot_callback_name((Callback)(i - API_COUNT - CONST_COUNT));
        if (strcmp(w[i].name, name) != 0) {
            return false;
        }
    }
    return true;
}

/* The host lives as long as the program: ctx points to the rat being run. */
static BotCtx current;
static const VmHost host = {api, API_COUNT, consts, CONST_COUNT, &current};

/* --- building ------------------------------------------------------------------ */

void bot_init(BotProgram *p)
{
    memset(p, 0, sizeof *p);
    wt_init(&p->build);
}

void bot_free(BotProgram *p)
{
    wt_free(&p->build);
    memset(p, 0, sizeof *p);
}

static bool copy_tree(Worktree *dst, const Worktree *src_tree)
{
    size_t need = wt_serialize(src_tree, NULL, 0);
    static char data[WT_TOTAL_MAX + WT_MAX_NODES * (WT_PATH_BYTES + 32) + 64];
    if (need >= sizeof data) {
        return false;
    }
    wt_serialize(src_tree, data, sizeof data);
    return wt_deserialize(dst, data, need);
}

bool bot_is_source(const char *path)
{
    size_t len = strlen(path);
    return len > 2 && path[len - 2] == '.' && (path[len - 1] == 'c' || path[len - 1] == 'h') &&
           strncmp(path, "tests/", 6) != 0;
}

static bool is_source(const WtNode *n)
{
    return !n->is_dir && bot_is_source(n->path);
}

static uint64_t hash_text(uint64_t h, const char *s)
{
    do {
        h = (h ^ (unsigned char)*s) * 1099511628211ull;
    } while (*s++ != 0); /* with the NUL, so a name and a text do not run together */
    return h;
}

uint64_t bot_revision_add(uint64_t revision, const char *path, const char *text)
{
    return hash_text(hash_text(revision ^ 14695981039346656037ull, path), text);
}

const char *bot_source(const BotProgram *p, const char *path, int *index)
{
    int count = 0;
    for (int i = 0; i < p->build.count; i++) {
        const WtNode *n = &p->build.nodes[i];
        if (is_source(n)) {
            if (strcmp(n->path, path) == 0) {
                *index = count;
                return n->text;
            }
            count++;
        }
    }
    return NULL;
}

const char *bot_source_at(const BotProgram *p, int index, const char **path)
{
    for (int i = 0; i < p->build.count; i++) {
        const WtNode *n = &p->build.nodes[i];
        if (is_source(n) && index-- == 0) {
            *path = n->path;
            return n->text;
        }
    }
    return NULL;
}

/* A build that fails before the compiler has a line to point at. */
static bool refuse(BotProgram *p, const char *why)
{
    p->ok = false;
    p->program = 0;
    memset(&p->result, 0, sizeof p->result);
    snprintf(p->result.diag.msg, sizeof p->result.diag.msg, "%s", vm_text(why));
    return false;
}

static bool compile_build(BotProgram *p)
{
    VmFile files[VM_MAX_FILES];
    int count = 0;
    p->revision = 0;
    for (int i = 0; i < p->build.count; i++) {
        const WtNode *n = &p->build.nodes[i];
        if (!is_source(n)) {
            continue;
        }
        if (count == VM_MAX_FILES) {
            return refuse(p, "arquivos de código demais no projeto: a RatVM compila até 32");
        }
        p->revision = bot_revision_add(p->revision, n->path, n->text);
        files[count].name = n->path;
        files[count].text = n->text;
        count++;
    }
    p->file_count = count;
    p->program = vm_compile(files, count, &host, &p->result);
    p->ok = p->program != 0;
    if (p->ok && !vm_has_function(p->program, "on_turn_started")) {
        p->ok = false;
        p->program = 0;
        p->result.ok = false;
        memset(&p->result.diag, 0, sizeof p->result.diag);
        snprintf(p->result.diag.msg, sizeof p->result.diag.msg, "%s",
                 vm_text("falta 'void on_turn_started(void)': é a função que o jogo chama para cada rato a cada turno"));
    }
    for (int cb = 0; cb < CB_COUNT; cb++) {
        p->has[cb] = p->ok && vm_has_function(p->program, callback_names[cb]);
    }
    return p->ok;
}

bool bot_build(BotProgram *p, const Worktree *wt)
{
    if (!copy_tree(&p->build, wt)) {
        return refuse(p, "o projeto é grande demais para compilar");
    }
    return compile_build(p);
}

/* Only one RatVM program lives at a time; if something else ran in
 * between (a RatStudio mission), build the same sources again. */
static bool ensure_program(BotProgram *p)
{
    if (!p->ok) {
        return false;
    }
    if (vm_has_function(p->program, "on_turn_started")) {
        return true;
    }
    return compile_build(p);
}

/* --- running ------------------------------------------------------------------- */

static VmResult run;

int bot_budget(const Arena *a, Side side)
{
    int steps = a->w > 24 ? 2 * BOT_STEP_BUDGET : BOT_STEP_BUDGET;
    const Colony *c = &a->colony[side];
    steps += c->tech[TECH_CLOCK] ? steps / 2 : 0;
    return steps - steps * c->debt / 100;
}

static void append(char *dst, size_t size, const char *text)
{
    size_t used = strlen(dst);
    size_t n = strlen(text);
    if (used + n >= size) {
        n = size - used - 1;  /* keep what fits; the log is for reading */
    }
    memcpy(dst + used, text, n);
    dst[used + n] = 0;
}

static bool call(BotProgram *p, BotReport *rep, Callback cb, const int32_t *args, int argc)
{
    if (!p->has[cb] || rep->failed || rep->calls >= BOT_MAX_CALLS + 2) {
        return false;
    }
    int budget = bot_budget(current.arena, current.side) - rep->steps;
    if (budget <= 0) {
        return false;
    }
    vm_record_lines(&rep->lines);
    vm_call(p->program, callback_names[cb], args, argc, budget, &run);
    vm_record_lines(NULL);
    rep->ran = true;
    rep->calls++;
    rep->steps += run.steps;
    rep->leaked += run.ok ? run.leaked_blocks : 0;
    note_trail(rep, &run);
    if (rep->called[0] != 0) {
        append(rep->called, sizeof rep->called, " ");
    }
    append(rep->called, sizeof rep->called, callback_names[cb]);
    append(rep->output, sizeof rep->output, run.output);
    if (!run.ok) {
        rep->failed = true;
        rep->error = run.diag;
    }
    return run.ok;
}

/* The events of the last turn that concern this rat, in order. */
static void deliver_events(BotProgram *p, const Arena *a, int index, const ArenaLog *last, BotReport *rep)
{
    const Unit *u = &a->units[index];
    int delivered = 0;
    const Colony *home = &a->colony[u->side];
    for (int e = 0; e < last->count && delivered < BOT_MAX_CALLS && !rep->failed; e++) {
        const ArenaEvent *ev = &last->events[e];
        int32_t args[2] = {ev->x, ev->y};
        switch (ev->kind) {
        case EV_ENEMY_SEEN:
            delivered += ev->side == u->side && call(p, rep, CB_ENEMY_DETECTED, args, 2);
            break;
        case EV_DEPLETED:
            delivered += home->visible[ev->y][ev->x] && call(p, rep, CB_RESOURCE_DEPLETED, args, 2);
            break;
        case EV_BITE:
        case EV_SHOT:
            if (ev->other == u->id) {
                args[0] = ev->value;
                delivered += call(p, rep, CB_UNIT_DAMAGED, args, 1);
            }
            break;
        case EV_BLOCKED:
        case EV_COLLISION:
        case EV_SWAP:
            if (ev->unit == u->id) {
                args[0] = p->last[index].dir;
                delivered += call(p, rep, CB_ROUTE_BLOCKED, args, 1);
            }
            break;
        case EV_INVALID:
            if (ev->unit == u->id && (ev->value == REFUSE_WALL || ev->value == REFUSE_INTO_THING)) {
                args[0] = p->last[index].dir;
                delivered += call(p, rep, CB_ROUTE_BLOCKED, args, 1);
            }
            break;
        case EV_INVENTORY_FULL:
            if (ev->unit == u->id) {
                delivered += call(p, rep, CB_INVENTORY_FULL, NULL, 0);
            }
            break;
        default:
            break;
        }
    }
}

/* The fiction of a fault: which harm a real mistake in C does here. */
static FaultEffect effect_of(const VmDiag *d)
{
    if (d->kind != VM_ERR_MEMORY) {
        return FAULT_STUN; /* an endless loop, a division by zero */
    }
    switch (d->fault) {
    case FAULT_OUT_OF_BOUNDS:
    case FAULT_WILD: return FAULT_CORRUPT;
    case FAULT_FREED:
    case FAULT_DOUBLE_FREE:
    case FAULT_BAD_FREE:
    case FAULT_DEAD_FRAME: return FAULT_DAMAGE;
    default: return FAULT_STUN;
    }
}

static void note_faults(const BotReport *rep, uint8_t *fault, uint8_t *leaks)
{
    *fault = rep->failed ? (uint8_t)(effect_of(&rep->error) + 1) : 0;
    *leaks = (uint8_t)(rep->leaked < 10 ? rep->leaked : 10);
}

/* Once per turn for the whole colony: orders, no actions. */
static void plan_colony(BotProgram *p, Arena *a, TurnInput *in, BotReport *mind)
{
    Intent none;
    memset(&none, 0, sizeof none);
    memset(mind, 0, sizeof *mind);
    current.index = -1;
    current.intent = &none;
    current.report = mind;
    current.may_act = false;
    if (a->goal_kind == GOAL_RIVAL) {
        call(p, mind, CB_COLONY_TURN, NULL, 0);
    }
    if (mind->failed) {
        in->orders[current.side].recruit = in->orders[current.side].research = 0;
    }
}

static void plan_rat(BotProgram *p, const Arena *a, int i, const ArenaLog *last, TurnInput *in, BotReport *rep)
{
    Intent *intent = &in->intents[i];
    current.index = i;
    current.intent = intent;
    current.report = rep;
    current.may_act = true;
    if (last != NULL) {
        deliver_events(p, a, i, last, rep);
    }
    call(p, rep, CB_TURN_STARTED, NULL, 0);
    if (rep->failed) {
        memset(intent, 0, sizeof *intent); /* a crashed program does nothing */
        intent->line = rep->error.line;
    }
    note_faults(rep, &in->faults[i], &in->leaks[i]);
    rep->intent = *intent;
    p->last[i] = *intent;
}

void bot_plan(BotProgram *p, Arena *a, Side side, const ArenaLog *last, TurnInput *in,
              BotReport reports[ARENA_MAX_UNITS], BotReport *mind)
{
    bool ready = ensure_program(p);
    current.arena = a;
    current.side = side;
    current.order = &in->orders[side];
    if (ready) {
        plan_colony(p, a, in, mind);
    }
    for (int i = 0; i < a->unit_count; i++) {
        const Unit *u = &a->units[i];
        if (u->side != side) {
            continue;
        }
        memset(&reports[i], 0, sizeof reports[i]);
        memset(&in->intents[i], 0, sizeof in->intents[i]);
        reports[i].unit_id = u->id;
        if (u->alive && ready) {
            plan_rat(p, a, i, last, in, &reports[i]);
        }
        a->colony[side].stats.steps += reports[i].steps;
    }
    current.arena = NULL;
}

void bot_turn_ended(BotProgram *p, Arena *a, Side side, BotReport reports[ARENA_MAX_UNITS])
{
    if (!p->has[CB_TURN_ENDED] || !ensure_program(p)) {
        return;
    }
    ColonyOrder none = {0, 0, 0};
    for (int i = 0; i < a->unit_count; i++) {
        Unit *u = &a->units[i];
        if (u->side != side || !u->alive) {
            continue;
        }
        Intent ignored;
        memset(&ignored, 0, sizeof ignored);
        current = (BotCtx){a, i, side, &ignored, &none, &reports[i], false};
        call(p, &reports[i], CB_TURN_ENDED, NULL, 0);
    }
    current.arena = NULL;
}

void bot_report_errors(const Arena *a, const BotReport reports[ARENA_MAX_UNITS], ArenaLog *log)
{
    for (int i = 0; i < a->unit_count; i++) {
        if (a->units[i].side != SIDE_BUGS && reports[i].failed && log->count < ARENA_MAX_EVENTS) {
            log->events[log->count++] = (ArenaEvent){.kind = EV_SCRIPT_ERROR, .unit = reports[i].unit_id, .other = -1,
                                                     .line = reports[i].error.line, .side = a->units[i].side};
        }
    }
}

void bot_play_turn(BotProgram *p, Arena *a, ArenaLog *log, BotReport reports[ARENA_MAX_UNITS])
{
    static BotReport mind;
    TurnInput in;
    memset(&in, 0, sizeof in);
    bot_plan(p, a, SIDE_COLONY, log, &in, reports, &mind);
    arena_bug_intents(a, in.intents);
    arena_resolve_turn(a, &in, log);
    bot_report_errors(a, reports, log);
    bot_turn_ended(p, a, SIDE_COLONY, reports);
}
