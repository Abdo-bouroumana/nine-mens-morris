/* What an interface must provide. ui_console.c does it with text; an SDL
 * version can do it with a window, without changing main.c. */
#ifndef UI_H
#define UI_H

#include "game.h"

/* Shows the board and whose turn it is. */
void ui_draw(const Game *g);

#endif
