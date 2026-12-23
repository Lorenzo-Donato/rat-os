#ifndef RATOS_BOT_PARTS_H
#define RATOS_BOT_PARTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arena/arena.h"
#include "arena/bot.h"
#include "arena/bot_api.h"
#include "arena/rules.h"
#include "vm/vm.h"

/* What the files of the bot share: its program, and one call to it. */

extern const char *const bot_callback_names[CB_COUNT];
bool bot_ensure_program(BotProgram *p);
void bot_note_trail(BotReport *rep, const VmResult *run);
void bot_append(char *dst, size_t size, const char *text);
extern VmResult bot_run;
bool bot_call(BotProgram *p, BotReport *rep, Callback cb, const int32_t *args, int argc);
bool bot_runs(const Unit *u, Side side, int pilot);

#endif
