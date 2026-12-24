#ifndef RATOS_HANDBOOK_VIEW_H
#define RATOS_HANDBOOK_VIEW_H

#include "app/app.h"

/* The Operator's Handbook over any screen (F9). While it is open the
 * scene below waits and nothing is lost. The guided view shows the pages
 * the player already met; the full one shows them all, and Tab changes
 * between them. From the Arena it always opens full. */

/* page is a handbook id. note, if not NULL, is shown on top: it must
 * outlive the visit. */
void handbook_open(const App *app, const char *page, const char *note);
bool handbook_is_open(void);
void handbook_input(App *app);
void handbook_draw(App *app);

#endif
