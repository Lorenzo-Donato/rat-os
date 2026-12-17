#ifndef RATOS_ARENA_STOCK_VIEW_H
#define RATOS_ARENA_STOCK_VIEW_H

#include "scenes/arena/session.h"

/* What a battle's colony owns and is making, in words that fit a panel. */

/* The mark of a material, the same on the map and in the tables. */
uint32_t stock_mark(Matter m);

/* Bytes, wood, stone and scrap in the nest, what it is all worth and the
 * nest's health. */
void stock_line(const Arena *a, char *out, size_t size);

/* Vocation, the piece on the bench, and monuments counting down. True if
 * the rival's is one of them. */
bool stock_plans(const Arena *a, char *out, size_t size);

/* What a rat wears, or what its class is for when it wears nothing. */
void stock_wears(const Unit *u, char *out, size_t size);

#endif
