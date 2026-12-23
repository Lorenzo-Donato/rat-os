#include "arena/word_help.h"

#include <stdio.h>
#include <string.h>

#include "arena/api_words.h"
#include "arena/run.h"
#include "core/complete.h"
#include "core/i18n.h"

static const char *const kinds[KIND_END] = {
    "?", "STORE", "FARM", "TOWER", "BARRACKS", "LAB", "RADAR", "FENCE", "INN", "PIPE", "CLINIC", "KITCHEN", "WORKSHOP", "ARCHIVE",
    "MONUMENT", "WORKER", "SCOUT", "SOLDIER", "ENGINEER", "CARRIER", "MEDIC", "SLINGER", "MINER",
};
static const char *const items[ITEM_COUNT] = {"?", "BAG", "BLADE", "ARMOR", "BOOTS", "LAMP", "FAN", "FLASK", "NOTES"};
static const char *const traps[TRAP_COUNT] = {"?", "SPIKE", "GLUE", "THIEF", "STEAM", "NOISE", "ROT"};

const char *kind_word(Kind k)
{
    return kinds[k > KIND_NONE && k < KIND_END ? k : KIND_NONE];
}

const char *item_word(Item item)
{
    return items[item > ITEM_NONE && item < ITEM_COUNT ? item : ITEM_NONE];
}

const char *trap_word(TrapKind kind)
{
    return traps[kind > TRAP_NONE && kind < TRAP_COUNT ? kind : TRAP_NONE];
}

/* --- the text of each kind of word ------------------------------------------------ */

/* "8 bytes, 4 madeira" */
static void price_text(const Price *p, char *out, size_t size)
{
    size_t n = 0;
    out[0] = 0;
    for (int m = 0; m < MAT_COUNT && n < size; m++) {
        if (p->of[m] > 0) {
            int wrote = snprintf(out + n, size - n, "%s%d %s", n > 0 ? ", " : "", p->of[m], material_name((Matter)m));
            n += wrote > 0 ? (size_t)wrote : 0;
        }
    }
}

static const char *work_text(Kind k)
{
    static const StrId texts[BUILD_END] = {
        [BUILD_STORE] = S_WK_STORE, [BUILD_FARM] = S_WK_FARM, [BUILD_TOWER] = S_WK_TOWER, [BUILD_BARRACKS] = S_WK_BARRACKS,
        [BUILD_LAB] = S_WK_LAB, [BUILD_RADAR] = S_WK_RADAR, [BUILD_FENCE] = S_WK_FENCE, [BUILD_INN] = S_WK_INN,
        [BUILD_PIPE] = S_WK_PIPE, [BUILD_CLINIC] = S_WK_CLINIC, [BUILD_KITCHEN] = S_WK_KITCHEN, [BUILD_WORKSHOP] = S_WK_WORKSHOP,
        [BUILD_ARCHIVE] = S_WK_ARCHIVE, [BUILD_MONUMENT] = S_WK_MONUMENT,
    };
    return tr(texts[k]);
}

static const char *item_text(Item i)
{
    static const StrId texts[ITEM_COUNT] = {S_ITEM_NONE, S_WK_BAG, S_WK_BLADE, S_WK_ARMOR, S_WK_BOOTS, S_WK_LAMP, S_WK_FAN, S_WK_FLASK, S_WK_NOTES};
    return tr(texts[i]);
}

static const char *trap_text(TrapKind t)
{
    static const StrId texts[TRAP_COUNT] = {S_TRAP_NONE, S_WT_SPIKE, S_WT_GLUE, S_WT_THIEF, S_WT_STEAM, S_WT_NOISE, S_WT_ROT};
    return tr(texts[t]);
}

static const char *tech_text(Tech t)
{
    static const StrId learned[TECH_COUNT] = {S_WK_MAP, S_WK_CHEEKS, S_WK_TEETH, S_WK_CLOCK};
    return tr(learned[t]);
}

/* --- the numbers of the moment: what word_help() says ----------------------------- */

static bool kind_help(const Arena *a, Kind k, char *out, size_t size)
{
    if (k <= KIND_NONE || k >= KIND_END) {
        return false;
    }
    char price[96];
    const Price cost = arena_cost(a, SIDE_COLONY, k);
    const KindFacts *f = kind_facts(k);
    price_text(&cost, price, sizeof price);
    if (kind_is_building(k)) {
        snprintf(out, size, "%s: %s. %s", kind_name(k), price, work_text(k));
    } else {
        snprintf(out, size, tr(S_WH_CLASS), kind_name(k), price, f->hp, f->cargo, f->attack, f->breath, f->vision, class_trait(k));
    }
    return true;
}

static bool item_help(const Arena *a, Item i, char *out, size_t size)
{
    if (i <= ITEM_NONE || i >= ITEM_COUNT) {
        return false;
    }
    if (!item_made(i)) {
        snprintf(out, size, tr(a->field.enabled && i == ITEM_NOTES ? S_WH_HYBRID : S_WH_FOUND), item_name(i), item_text(i));
        return true;
    }
    char price[96];
    const Price cost = arena_item_cost(a, SIDE_COLONY, i);
    price_text(&cost, price, sizeof price);
    snprintf(out, size, "%s: %s. %s", item_name(i), price, item_text(i));
    return true;
}

static bool trap_help(TrapKind t, char *out, size_t size)
{
    if (t <= TRAP_NONE || t >= TRAP_COUNT) {
        return false;
    }
    snprintf(out, size, tr(S_WH_TRAP), trap_name(t), trap_cost(t), trap_text(t));
    return true;
}

static bool vocation_help(Vocation v, char *out, size_t size)
{
    if (v <= VOCATION_NONE || v >= VOCATION_COUNT) {
        return false;
    }
    snprintf(out, size, "%s: %s.", vocation_name(v), vocation_trait(v));
    return true;
}

static bool round_help(RoundKind r, char *out, size_t size)
{
    if (r < ROUND_CALM || r >= ROUND_KINDS) {
        return false;
    }
    snprintf(out, size, "%s: %s", round_name(r), round_advice(r));
    return true;
}

static bool spell_help(const Arena *a, Spell s, char *out, size_t size)
{
    if (s <= SPELL_NONE || s >= SPELL_COUNT) {
        return false;
    }
    snprintf(out, size, tr(S_WH_SPELL), spell_name(s), spell_price(a, SIDE_COLONY, s));
    return true;
}

static bool tech_help(const Arena *a, Tech t, char *out, size_t size)
{
    if (t < 0 || t >= TECH_COUNT) {
        return false;
    }
    snprintf(out, size, tr(S_WH_TECH), tech_name(t), arena_research_cost(a, SIDE_COLONY, t), tech_text(t));
    return true;
}

/* --- the same without a match: what the catalog and the hints show ---------------- */

static bool basic_help(const ApiWord *w, char *out, size_t size)
{
    switch (w->help_kind) {
    case HELP_STATIC:
        snprintf(out, size, "%s", w->help[i18n_lang()]);
        return true;
    case HELP_KIND: {
        const Kind k = (Kind)w->value;
        if (k <= KIND_NONE || k >= KIND_END) {
            return false;
        }
        if (kind_is_building(k)) {
            snprintf(out, size, "%s: %s", kind_name(k), work_text(k));
        } else {
            const KindFacts *f = kind_facts(k);
            snprintf(out, size, tr(S_WH_CLASS_BASIC), kind_name(k), class_trait(k), f->hp, f->cargo, f->attack, f->breath, f->vision);
        }
        return true;
    }
    case HELP_ITEM: {
        const Item i = (Item)w->value;
        if (i <= ITEM_NONE || i >= ITEM_COUNT) {
            return false;
        }
        snprintf(out, size, "%s: %s", item_name(i), item_text(i));
        return true;
    }
    case HELP_TRAP: {
        const TrapKind t = (TrapKind)w->value;
        if (t <= TRAP_NONE || t >= TRAP_COUNT) {
            return false;
        }
        snprintf(out, size, "%s: %s", trap_name(t), trap_text(t));
        return true;
    }
    case HELP_VOCATION:
        return vocation_help((Vocation)w->value, out, size);
    case HELP_ROUND:
        return round_help((RoundKind)w->value, out, size);
    case HELP_SPELL: {
        const Spell s = (Spell)w->value;
        if (s <= SPELL_NONE || s >= SPELL_COUNT) {
            return false;
        }
        snprintf(out, size, tr(S_WH_SPELL_BASIC), spell_name(s));
        return true;
    }
    case HELP_TECH: {
        const Tech t = (Tech)w->value;
        if (t < 0 || t >= TECH_COUNT) {
            return false;
        }
        snprintf(out, size, "%s: %s.", tech_name(t), tech_text(t));
        return true;
    }
    }
    return false;
}

static bool rich_help(const Arena *a, const ApiWord *w, char *out, size_t size)
{
    switch (w->help_kind) {
    case HELP_STATIC: return basic_help(w, out, size);
    case HELP_KIND: return kind_help(a, (Kind)w->value, out, size);
    case HELP_ITEM: return item_help(a, (Item)w->value, out, size);
    case HELP_TRAP: return trap_help((TrapKind)w->value, out, size);
    case HELP_VOCATION: return vocation_help((Vocation)w->value, out, size);
    case HELP_ROUND: return round_help((RoundKind)w->value, out, size);
    case HELP_SPELL: return spell_help(a, (Spell)w->value, out, size);
    case HELP_TECH: return tech_help(a, (Tech)w->value, out, size);
    }
    return false;
}

bool word_help_basic(const char *word, char *out, size_t size)
{
    const ApiWord *w = api_word(word);
    return w != NULL && basic_help(w, out, size);
}

bool word_help(const Arena *a, const char *word, char *out, size_t size)
{
    const ApiWord *w = api_word(word);
    if (w == NULL) {
        return false;
    }
    const bool known = rich_help(a, w, out, size);
    const Module m = module_of_word(word);
    const size_t n = known ? strlen(out) : 0;
    if (known && !module_owned(a, SIDE_COLONY, m) && n < size) {
        snprintf(out + n, size - n, tr(S_RN_LOCKED_WORD), module_name(m));
    }
    return known;
}

/* --- where a word can be written --------------------------------------------------- */

static bool name_char(uint32_t c)
{
    return c == '_' || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

const ApiWord *word_at_cursor(const Buffer *buf, const KnownWord *words, int word_count)
{
    const TextPos at = buffer_cursor(buf);
    if (highlight_at(buf, at) != HL_TEXT) {
        return NULL;
    }
    int from = at.col;
    while (from > 0 && name_char(buffer_char(buf, (TextPos){at.row, from - 1}))) {
        from--;
    }
    int to = at.col;
    while (name_char(buffer_char(buf, (TextPos){at.row, to}))) {
        to++;
    }
    if (to > from) {
        char word[40];
        size_t n = 0;
        for (int c = from; c < to && n + 1 < sizeof word; c++) {
            word[n++] = (char)buffer_char(buf, (TextPos){at.row, c});
        }
        word[n] = 0;
        const ApiWord *w = api_word(word);
        if (w != NULL) {
            return w;
        }
    }
    const KnownWord *call = complete_call_at(buf, words, word_count);
    return call != NULL ? api_word(call->name) : NULL;
}

WordFit word_fit(const char *word, WordPlace place, unsigned locked, Module *module)
{
    if (module != NULL) {
        *module = MOD_NONE;
    }
    if (place == WORD_PLACE_STUDIO) {
        return api_word(word) != NULL ? WORD_OTHER_PLACE : WORD_FITS;
    }
    const Module m = module_of_word(word);
    if (m != MOD_NONE && (locked & MODULE_BIT(m)) != 0) {
        if (module != NULL) {
            *module = m;
        }
        return WORD_MODULE_MISSING;
    }
    return WORD_FITS;
}

bool word_notice(const Buffer *buf, const KnownWord *words, int word_count, WordPlace place, unsigned locked,
                 char *out, size_t size)
{
    const ApiWord *w = word_at_cursor(buf, words, word_count);
    /* A function's name is often a variable of the program too (count,
     * turn); a constant in capitals is not. */
    if (w == NULL || (w->usage != NULL && complete_declared(buf, w->name))) {
        return false;
    }
    Module m = MOD_NONE;
    switch (word_fit(w->name, place, locked, &m)) {
    case WORD_OTHER_PLACE:
        snprintf(out, size, tr(S_WORD_OTHER_STUDIO), w->name);
        return true;
    case WORD_MODULE_MISSING:
        snprintf(out, size, tr(S_WORD_LOCKED), w->name, module_name(m));
        return true;
    case WORD_FITS:
        break;
    }
    return false;
}

/* --- what a rat asked for ------------------------------------------------------ */

static const char *dir_name(int dir)
{
    static const char *const names[] = {"NORTH", "EAST", "SOUTH", "WEST"};
    return dir >= 0 && dir < DIR_COUNT ? names[dir] : "?";
}

static const char *action_name(ActionKind k)
{
    switch (k) {
    case ACT_MOVE: return "move";
    case ACT_GATHER: return "gather";
    case ACT_DROP: return "drop";
    case ACT_ATTACK: return "attack";
    case ACT_BUILD: return "build";
    case ACT_REINFORCE: return "reinforce";
    case ACT_REPAIR: return "repair";
    case ACT_DIG: return "dig";
    case ACT_TRAIN: return "train";
    case ACT_SALVAGE: return "salvage";
    case ACT_EQUIP: return "equip";
    case ACT_HAND: return "hand";
    case ACT_DISARM: return "disarm";
    case ACT_SET_TRAP: return "set_trap";
    case ACT_PRESS: return "press";
    case ACT_STAY: return "stay";
    default: return "-";
    }
}

void arena_intent_text(const Intent *in, char *out, size_t size)
{
    if (in->kind == ACT_NONE) {
        snprintf(out, size, "-");
    } else if (in->kind == ACT_STAY || in->kind == ACT_PRESS) {
        snprintf(out, size, "%s()", action_name(in->kind)); /* no direction: not NORTH */
    } else if (in->dir < 0 || in->dir >= DIR_COUNT) {
        snprintf(out, size, "%s(%d)", action_name(in->kind), in->dir);
    } else if (in->kind == ACT_BUILD || in->kind == ACT_TRAIN || in->kind == ACT_EQUIP || in->kind == ACT_SET_TRAP) {
        snprintf(out, size, "%s(%s, %s)", action_name(in->kind), dir_name(in->dir),
                 in->kind == ACT_EQUIP      ? item_word((Item)in->what)
                 : in->kind == ACT_SET_TRAP ? trap_word((TrapKind)in->what)
                                            : kind_word((Kind)in->what));
    } else {
        snprintf(out, size, "%s(%s)", action_name(in->kind), dir_name(in->dir));
    }
}
