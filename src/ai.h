/* The computer player: minimax with alpha-beta pruning. */
#ifndef AI_H
#define AI_H

#include "game.h"

/* How good a position is for the player to move: above 0 is good, below 0 is
 * bad. Looks at the board as it is, without trying any move. */
int ai_evaluate(const Game *g);

/* The score the player to move can reach, looking depth moves ahead. Only
 * scores between alpha and beta matter: use -AI_INFINITY and AI_INFINITY to
 * get the exact score. */
#define AI_WIN      10000
#define AI_INFINITY 100000
int ai_search(const Game *g, int depth, int alpha, int beta);

/* The best move found when looking depth moves ahead. depth is at least 1, and
 * the game must not be over. Equal moves are chosen between at random. */
Move ai_best_move(const Game *g, int depth);

/* The difficulty levels. The computer picks its move with ai_choose(). */
enum { EASY = 1, MEDIUM, HARD };
Move ai_choose(const Game *g, int level);

#endif
