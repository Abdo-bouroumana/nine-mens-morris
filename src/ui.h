/* What an interface must provide. ui_console.c does it with text; an SDL
 * version can do it with a window, without changing main.c. */
#ifndef UI_H
#define UI_H

#include "game.h"

/* Shows the menu. Returns 1 to play a game, 0 to leave the program.
 * level is set to 0 for two players, or to the computer's level: EASY, MEDIUM
 * or HARD. The computer is always player 2. */
int  ui_menu(int *level);

/* Shows the board and whose turn it is. */
void ui_draw(const Game *g);

/* Asks the player for a legal move. Returns 0 if they want to quit. */
int  ui_get_move(const Game *g, Move *move);

/* Tells the player which move the computer has just chosen. */
void ui_show_move(Move move);

/* Shows the final position and who won. */
void ui_game_over(const Game *g);

#endif
