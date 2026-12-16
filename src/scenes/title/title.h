#ifndef RATOS_TITLE_H
#define RATOS_TITLE_H

#include "app/app.h"

/* The title screen's pages. scene.c owns the menu and which page is
 * open; each page handles its own keys and drawing. */

typedef enum { PAGE_MENU, PAGE_NEW, PAGE_LOAD, PAGE_OPTIONS } TitlePage;

void title_go(TitlePage page);
void title_say(const char *text);   /* the line above the help bar */

/* A choice in a list: moves with the arrows, wrapping around. */
int title_move(App *app, int chosen, int count);

/* A page's window and a highlighted or plain row in it. */
enum { PAGE_X = 10, PAGE_Y = 3, PAGE_W = 80, PAGE_H = 22 };
Style title_row_style(bool chosen);

/* --- saves_view.c: the slots and the new game --- */
void saves_view_open(void);         /* rereads what each save shows */
void saves_view_input(App *app);
void saves_view_draw(App *app);
void new_game_open(int slot);       /* -1: the first free one */
void new_game_input(App *app);
void new_game_draw(App *app);

/* --- options.c --- */
void options_input(App *app);
void options_draw(App *app);

#endif
