/* The computer player: minimax with alpha-beta pruning. */
#ifndef AI_H
#define AI_H

#include "game.h"

/* How good a position is for the player to move: above 0 is good, below 0 is
 * bad. Looks at the board as it is, without trying any move. */
int ai_evaluate(const Game *g);

#endif
