#include <stdlib.h>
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

/* Alpha-beta skips more when good moves come first. This is the quick way:
 * captures before the rest. */
static void captures_first(Move moves[], int n)
{
    int next = 0;
    for (int i = 0; i < n; i++)
        if (moves[i].capture >= 0) {
            Move m = moves[i];
            moves[i] = moves[next];
            moves[next++] = m;
        }
}

/* The careful way: sorts the moves by the score of the position they lead to.
 * It costs more, so it is only worth it when there is more to skip below. */
static void best_first(const Game *g, Move moves[], int n)
{
    int score[MAX_MOVES];

    for (int i = 0; i < n; i++) {
        Game next = game_play(*g, moves[i]);
        int s = -ai_evaluate(&next);
        Move m = moves[i];
        int j = i;
        for (; j > 0 && score[j - 1] < s; j--) {
            score[j] = score[j - 1];
            moves[j] = moves[j - 1];
        }
        score[j] = s;
        moves[j] = m;
    }
}

/* One function serves both players: a score that is good for one is just as bad
 * for the other, so the reply's score is negated. alpha is the best score this
 * player already has, beta is the most the opponent will allow. */
int ai_search(const Game *g, int depth, int alpha, int beta)
{
    int result = game_result(g);
    if (result == DRAW)
        return 0;
    if (result != 0)
        return -AI_WIN - depth;    /* the player to move has lost; sooner is worse */
    if (depth == 0)
        return ai_evaluate(g);

    Move moves[MAX_MOVES];
    int n = game_moves(g, moves);
    if (depth > 1)
        best_first(g, moves, n);
    else
        captures_first(moves, n);

    for (int i = 0; i < n; i++) {
        Game next = game_play(*g, moves[i]);
        int score = -ai_search(&next, depth - 1, -beta, -alpha);
        if (score > alpha)
            alpha = score;
        if (alpha >= beta)
            break;                 /* the opponent will not let us get here */
    }
    return alpha;
}

static void shuffle(Move moves[], int n)
{
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Move m = moves[i];
        moves[i] = moves[j];
        moves[j] = m;
    }
}

Move ai_best_move(const Game *g, int depth)
{
    Move moves[MAX_MOVES];
    int n = game_moves(g, moves);
    shuffle(moves, n);             /* so that two games are not the same */
    best_first(g, moves, n);

    Move best = moves[0];
    int best_score = -AI_INFINITY;
    for (int i = 0; i < n; i++) {
        Game next = game_play(*g, moves[i]);
        int score = -ai_search(&next, depth - 1, -AI_INFINITY, -best_score);
        if (score > best_score) {
            best_score = score;
            best = moves[i];
        }
    }
    return best;
}

/* A harder level simply looks further ahead. */
Move ai_choose(const Game *g, int level)
{
    if (level == EASY) {
        if (rand() % 3 == 0) {     /* one move in three is a careless one */
            Move moves[MAX_MOVES];
            int n = game_moves(g, moves);
            return moves[rand() % n];
        }
        return ai_best_move(g, 1);
    }
    return ai_best_move(g, level == MEDIUM ? 3 : 5);
}
