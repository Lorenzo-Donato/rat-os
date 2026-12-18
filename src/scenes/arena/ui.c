#include "scenes/arena/ui.h"

#include <stdio.h>

#include "arena/word_help.h"
#include "core/i18n.h"

const Style *arena_styles(void)
{
    static Style st[8];
    st[0] = style_of(PAL_PHOSPHOR, PAL_BG, ATTR_NONE); /* frame */
    st[1] = style_of(PAL_SIGNAL, PAL_BG, ATTR_NONE);   /* text */
    st[2] = style_of(PAL_DIM, PAL_BG, ATTR_NONE);      /* dim */
    st[3] = style_of(PAL_AMBER, PAL_BG, ATTR_NONE);    /* warm */
    st[4] = style_of(PAL_FAULT, PAL_BG, ATTR_NONE);    /* fault */
    st[5] = style_of(PAL_SIGNAL, PAL_CIRCUIT, ATTR_NONE); /* bar */
    st[6] = style_of(PAL_PHOSPHOR, PAL_CIRCUIT, ATTR_NONE); /* bar dim */
    st[7] = style_of(PAL_BG, PAL_SIGNAL, ATTR_NONE);   /* selected */
    return st;
}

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
    default: return "-";
    }
}

PaletteIndex arena_op_color(ActionKind kind)
{
    switch (kind) {
    case ACT_MOVE:
    case ACT_DIG: return PAL_SIGNAL;
    case ACT_GATHER:
    case ACT_DROP:
    case ACT_BUILD:
    case ACT_SALVAGE:
    case ACT_EQUIP:
    case ACT_HAND:
    case ACT_DISARM:
    case ACT_SET_TRAP:
    case ACT_REINFORCE:
    case ACT_REPAIR: return PAL_AMBER;
    case ACT_ATTACK: return PAL_FAULT;
    default: return PAL_PHOSPHOR;
    }
}

Style arena_ink(PaletteIndex color)
{
    return style_of(color, PAL_BG, ATTR_NONE);
}

Style arena_stamp(PaletteIndex color)
{
    return style_of(PAL_BG, color, ATTR_NONE);
}

void arena_intent_text(const Intent *in, char *out, size_t size)
{
    if (in->kind == ACT_NONE) {
        snprintf(out, size, "-");
    } else if (in->kind == ACT_BUILD || in->kind == ACT_TRAIN || in->kind == ACT_EQUIP || in->kind == ACT_SET_TRAP) {
        snprintf(out, size, "%s(%s, %s)", action_name(in->kind), dir_name(in->dir),
                 in->kind == ACT_EQUIP      ? item_word((Item)in->what)
                 : in->kind == ACT_SET_TRAP ? trap_word((TrapKind)in->what)
                                            : kind_word((Kind)in->what));
    } else {
        snprintf(out, size, "%s(%s)", action_name(in->kind), dir_name(in->dir));
    }
}

void arena_draw_build(const ArenaSession *s, Grid *g, int x, int y, int w, int h)
{
    const Style *st = arena_styles();
    grid_window(g, x, y, w, h, tr(S_AR_WIN_BUILD), BOX_SINGLE, st[ST_DIM]);
    int row = y + 1;
    char line[VM_MSG_BYTES + 96];
    if (s->build_number == 0) {
        grid_print_n(g, x + 2, row, tr(S_AR_BUILD_NONE), w - 4, st[ST_DIM]);
        return;
    }
    if (!s->bot.ok) {
        vm_format_diag(&s->bot.result.diag, "arena", line, sizeof line);
        row += grid_print_wrapped(g, x + 2, row, w - 4, 2, line, st[ST_FAULT]);
    } else {
        snprintf(line, sizeof line, tr(S_AR_BUILD_OK), s->build_number, s->bot.file_count, s->bot.result.warning_count);
        row += grid_print_wrapped(g, x + 2, row, w - 4, 2, line, st[ST_TEXT]);
    }
    for (int i = 0; i < s->bot.result.warning_count && row < y + h - 1; i++) {
        vm_format_warning(&s->bot.result.warnings[i], "arena", line, sizeof line);
        grid_print_n(g, x + 2, row++, line, w - 4, st[ST_WARM]);
    }
}

Style arena_event_style(EventKind kind)
{
    const Style *st = arena_styles();
    switch (kind) {
    case EV_INVALID:
    case EV_SCRIPT_ERROR:
    case EV_DIED:
    case EV_RUINED:
    case EV_OVERHEATED:
    case EV_BITE:
    case EV_SLIP:
    case EV_TILE:
    case EV_SPRUNG:
        return st[ST_FAULT];
    case EV_DELIVERED:
    case EV_OUTCOME:
    case EV_ROUND:
    case EV_CAST:
    case EV_BUILT:
    case EV_TRAINED:
    case EV_CRAFTED:
    case EV_ADOPTED:
    case EV_FIND:
    case EV_TOOK:
    case EV_TRAP_SEEN:
    case EV_DISARMED:
    case EV_MONUMENT:
    case EV_MARK:
    case EV_SOLVED:
        return st[ST_WARM];
    case EV_MOVED:
        return st[ST_DIM];
    default:
        return st[ST_TEXT];
    }
}
