#include "ai.h"

/* What each thing is worth. A piece matters most, the rest breaks ties. */
#define PIECE_POINTS 100   /* each piece, on the board or in hand */
#define MILL_POINTS   20   /* each closed mill */
#define PAIR_POINTS   12   /* two in a line, third point empty */
#define FREE_POINTS    2   /* each empty point next to a piece */

static int side_score(const Game *g, int player)
{
    int score = PIECE_POINTS * (on_board(g, player) + g->in_hand[player]);

    for (int i = 0; i < 16; i++) {
        int mine = 0, empty = 0;
        for (int k = 0; k < 3; k++) {
            mine  += g->cell[MILLS[i][k]] == player;
            empty += g->cell[MILLS[i][k]] == EMPTY;
        }
        if (mine == 3)
            score += MILL_POINTS;
        else if (mine == 2 && empty == 1)
            score += PAIR_POINTS;
    }

    for (int p = 0; p < POINTS; p++) {
        if (g->cell[p] != player)
            continue;
        for (int i = 0; i < 4 && NEIGHBORS[p][i] >= 0; i++)
            if (g->cell[NEIGHBORS[p][i]] == EMPTY)
                score += FREE_POINTS;
    }
    return score;
}

int ai_evaluate(const Game *g)
{
    int me = g->turn, enemy = me == P1 ? P2 : P1;
    return side_score(g, me) - side_score(g, enemy);
}
