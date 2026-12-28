#include <string.h>
#include "game.h"

const int NEIGHBORS[POINTS][4] = {
    {  1,  9, -1, -1 }, {  0,  2,  4, -1 }, {  1, 14, -1, -1 },
    {  4, 10, -1, -1 }, {  1,  3,  5,  7 }, {  4, 13, -1, -1 },
    {  7, 11, -1, -1 }, {  4,  6,  8, -1 }, {  7, 12, -1, -1 },
    {  0, 10, 21, -1 }, {  3,  9, 11, 18 }, {  6, 10, 15, -1 },
    {  8, 13, 17, -1 }, {  5, 12, 14, 20 }, {  2, 13, 23, -1 },
    { 11, 16, -1, -1 }, { 15, 17, 19, -1 }, { 12, 16, -1, -1 },
    { 10, 19, -1, -1 }, { 16, 18, 20, 22 }, { 13, 19, -1, -1 },
    {  9, 22, -1, -1 }, { 19, 21, 23, -1 }, { 14, 22, -1, -1 }
};

const int MILLS[16][3] = {
    /* horizontal */
    {  0,  1,  2 }, {  3,  4,  5 }, {  6,  7,  8 }, {  9, 10, 11 },
    { 12, 13, 14 }, { 15, 16, 17 }, { 18, 19, 20 }, { 21, 22, 23 },
    /* vertical */
    {  0,  9, 21 }, {  3, 10, 18 }, {  6, 11, 15 }, {  1,  4,  7 },
    { 16, 19, 22 }, {  8, 12, 17 }, {  5, 13, 20 }, {  2, 14, 23 }
};

const int POSITIONS[POINTS][2] = {
    { 1, 1 }, { 1, 4 }, { 1, 7 },
    { 2, 2 }, { 2, 4 }, { 2, 6 },
    { 3, 3 }, { 3, 4 }, { 3, 5 },
    { 4, 1 }, { 4, 2 }, { 4, 3 }, { 4, 5 }, { 4, 6 }, { 4, 7 },
    { 5, 3 }, { 5, 4 }, { 5, 5 },
    { 6, 2 }, { 6, 4 }, { 6, 6 },
    { 7, 1 }, { 7, 4 }, { 7, 7 }
};

static int opponent(int player)
{
    return player == P1 ? P2 : P1;
}

void game_init(Game *g)
{
    memset(g, 0, sizeof *g);
    g->in_hand[P1] = PIECES;
    g->in_hand[P2] = PIECES;
    g->turn = P1;
}

int on_board(const Game *g, int player)
{
    int count = 0;
    for (int p = 0; p < POINTS; p++)
        if (g->cell[p] == player)
            count++;
    return count;
}

/* Mills are always read from the board, never stored, so they cannot go stale. */
int in_mill(const Game *g, int point)
{
    int owner = g->cell[point];
    if (owner == EMPTY)
        return 0;

    for (int i = 0; i < 16; i++) {
        const int *m = MILLS[i];
        if (m[0] != point && m[1] != point && m[2] != point)
            continue;
        if (g->cell[m[0]] == owner && g->cell[m[1]] == owner && g->cell[m[2]] == owner)
            return 1;
    }
    return 0;
}

/* Adds the move from -> to. If it closes a mill, adds one move per piece that
 * can be captured instead. Returns the new number of moves. */
static int add_move(const Game *g, int from, int to, Move out[], int n)
{
    int enemy = opponent(g->turn);

    Game after = *g;
    if (from >= 0)
        after.cell[from] = EMPTY;
    after.cell[to] = g->turn;

    if (!in_mill(&after, to)) {
        out[n++] = (Move){ from, to, -1 };
        return n;
    }

    /* A piece in a mill is protected, unless all enemy pieces are in mills. */
    int all_in_mills = 1;
    for (int p = 0; p < POINTS; p++)
        if (after.cell[p] == enemy && !in_mill(&after, p))
            all_in_mills = 0;

    for (int p = 0; p < POINTS; p++)
        if (after.cell[p] == enemy && (all_in_mills || !in_mill(&after, p)))
            out[n++] = (Move){ from, to, p };
    return n;
}

int game_moves(const Game *g, Move out[MAX_MOVES])
{
    int n = 0;

    /* Phase 1: place a piece on any empty point. */
    if (g->in_hand[g->turn] > 0) {
        for (int to = 0; to < POINTS; to++)
            if (g->cell[to] == EMPTY)
                n = add_move(g, -1, to, out, n);
        return n;
    }

    /* Phase 3 (three pieces left): fly to any empty point.
     * Phase 2: slide to an empty neighbour. */
    int flying = on_board(g, g->turn) == 3;

    for (int from = 0; from < POINTS; from++) {
        if (g->cell[from] != g->turn)
            continue;
        if (flying) {
            for (int to = 0; to < POINTS; to++)
                if (g->cell[to] == EMPTY)
                    n = add_move(g, from, to, out, n);
        } else {
            for (int i = 0; i < 4 && NEIGHBORS[from][i] >= 0; i++)
                if (g->cell[NEIGHBORS[from][i]] == EMPTY)
                    n = add_move(g, from, NEIGHBORS[from][i], out, n);
        }
    }
    return n;
}

/* g is a copy, so the caller's position is left untouched. */
Game game_play(Game g, Move m)
{
    if (m.from >= 0)
        g.cell[m.from] = EMPTY;
    else
        g.in_hand[g.turn]--;

    g.cell[m.to] = g.turn;

    if (m.capture >= 0)
        g.cell[m.capture] = EMPTY;

    if (m.from < 0 || m.capture >= 0)
        g.quiet = 0;
    else
        g.quiet++;

    g.turn = opponent(g.turn);
    return g;
}

/* Same question as "is game_moves() empty?", but much faster for the AI. */
static int can_move(const Game *g)
{
    if (g->in_hand[g->turn] > 0 || on_board(g, g->turn) == 3)
        return 1;

    for (int p = 0; p < POINTS; p++) {
        if (g->cell[p] != g->turn)
            continue;
        for (int i = 0; i < 4 && NEIGHBORS[p][i] >= 0; i++)
            if (g->cell[NEIGHBORS[p][i]] == EMPTY)
                return 1;
    }
    return 0;
}

int game_result(const Game *g)
{
    int pieces = on_board(g, g->turn) + g->in_hand[g->turn];

    if (pieces < 3 || !can_move(g))
        return opponent(g->turn);
    if (g->quiet >= QUIET_LIMIT)
        return DRAW;
    return 0;
}
