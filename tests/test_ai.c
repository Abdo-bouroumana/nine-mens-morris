/* Tests for the computer player. Run them with: mingw32-make test */
#include "check.h"
#include "../src/ai.h"

static void test_evaluate(void)
{
    Game g;
    game_init(&g);
    CHECK(ai_evaluate(&g) == 0);                       /* nobody is ahead */

    /* The same position is worth the opposite to the other player. */
    g = board(P1, "XX. X.. ... ... ... ..O .O. O..");
    int for_x = ai_evaluate(&g);
    g.turn = P2;
    CHECK(ai_evaluate(&g) == -for_x);

    /* One piece more is worth more than any arrangement of equal pieces. */
    g = board(P1, "X.X ... ..X ... .X. O.O OOO ...");
    CHECK(ai_evaluate(&g) < 0);

    /* Same number of pieces: a mill beats a pair, a pair beats neither. */
    Game mill = board(P1, "XXX ... X.. ... ... ..O .O. O.O");
    Game pair = board(P1, "XX. ..X X.. ... ... ..O .O. O.O");
    Game none = board(P1, "X.. .X. ..X ... .X. ..O .O. O.O");
    CHECK(ai_evaluate(&mill) > ai_evaluate(&pair));
    CHECK(ai_evaluate(&pair) > ai_evaluate(&none));
}

static void test_closes_a_mill(void)
{
    /* 14 to 2 closes 0-1-2, at any depth. */
    Game g = board(P1, "XX. ... ..X ... ..X O.. .O. O.O");
    for (int depth = 1; depth <= 4; depth++) {
        Move m = ai_best_move(&g, depth);
        CHECK(m.from == 14 && m.to == 2 && m.capture >= 0);
    }
}

static void test_blocks_a_mill(void)
{
    /* O is about to place on 2 and close 0-1-2. Seeing it takes depth 2. */
    Game g = board(P1, "OO. ... ... ... .X. ... .X. ...");
    g.in_hand[P1] = g.in_hand[P2] = 7;
    for (int depth = 2; depth <= 4; depth++)
        CHECK(ai_best_move(&g, depth).to == 2);
}

static void test_wins(void)
{
    /* O has three pieces: closing a mill wins on the spot. */
    Game g = board(P1, "XX. ... ..X ... ..X O.. .O. O..");
    for (int depth = 1; depth <= 4; depth++) {
        Game after = game_play(g, ai_best_move(&g, depth));
        CHECK(game_result(&after) == P1);
    }

    /* A win now scores more than a win later. */
    CHECK(ai_search(&g, 3, -AI_INFINITY, AI_INFINITY) == AI_WIN + 2);
}

static void test_draw_is_zero(void)
{
    /* One more quiet move ends the game, and X cannot close a mill. */
    Game g = board(P1, "X.. X.. ..X ... .X. O.. .O. O.O");
    g.quiet = QUIET_LIMIT - 1;
    CHECK(ai_search(&g, 1, -AI_INFINITY, AI_INFINITY) == 0);
    CHECK(ai_search(&g, 3, -AI_INFINITY, AI_INFINITY) == 0);
}

/* Minimax written the long way, without skipping anything. The score is always
 * for the player me: they take the highest, the opponent takes the lowest. */
static int plain_minimax(const Game *g, int depth, int me)
{
    int result = game_result(g);
    if (result == DRAW)
        return 0;
    if (result != 0)
        return result == me ? AI_WIN + depth : -AI_WIN - depth;
    if (depth == 0)
        return g->turn == me ? ai_evaluate(g) : -ai_evaluate(g);

    Move moves[MAX_MOVES];
    int n = game_moves(g, moves);
    int best = g->turn == me ? -AI_INFINITY : AI_INFINITY;
    for (int i = 0; i < n; i++) {
        Game next = game_play(*g, moves[i]);
        int score = plain_minimax(&next, depth - 1, me);
        if (g->turn == me ? score > best : score < best)
            best = score;
    }
    return best;
}

/* Alpha-beta is only a shortcut: it must find exactly the same score. */
static void test_same_as_plain_minimax(void)
{
    int positions = 0, same = 0;
    srand(1);
    for (int i = 0; i < 40; i++) {
        Game g;
        game_init(&g);
        for (int ply = 0; !game_result(&g) && ply < 80; ply++) {
            if (ply % 7 == i % 7) {
                int depth = 1 + rand() % 3;
                positions++;
                same += ai_search(&g, depth, -AI_INFINITY, AI_INFINITY)
                        == plain_minimax(&g, depth, g.turn);
            }
            Move m[MAX_MOVES];
            int n = game_moves(&g, m);
            g = game_play(g, m[rand() % n]);
        }
    }
    CHECK(positions > 300);
    CHECK(same == positions);
}

/* Looking 3 moves ahead should always beat somebody who plays at random. */
static void test_beats_random(void)
{
    int wins = 0;
    srand(1);
    for (int i = 0; i < 100; i++) {
        Game g;
        int ai = i % 2 ? P1 : P2;
        game_init(&g);
        while (!game_result(&g)) {
            Move m[MAX_MOVES];
            int n = game_moves(&g, m);
            g = game_play(g, g.turn == ai ? ai_best_move(&g, 3) : m[rand() % n]);
        }
        wins += game_result(&g) == ai;
    }
    CHECK(wins == 100);
}

/* Every level only plays moves from the list of legal moves. */
static void test_levels_are_legal(void)
{
    srand(1);
    for (int level = EASY; level <= HARD; level++) {
        int illegal = 0;
        Game g;
        game_init(&g);
        for (int ply = 0; !game_result(&g) && ply < 60; ply++) {
            Move m[MAX_MOVES], chosen = ai_choose(&g, level);
            int n = game_moves(&g, m), found = 0;
            for (int i = 0; i < n; i++)
                found += m[i].from == chosen.from && m[i].to == chosen.to &&
                         m[i].capture == chosen.capture;
            illegal += found != 1;
            g = game_play(g, chosen);
        }
        CHECK(illegal == 0);
    }
}

int main(void)
{
    test_evaluate();
    test_closes_a_mill();
    test_blocks_a_mill();
    test_wins();
    test_draw_is_zero();
    test_same_as_plain_minimax();
    test_beats_random();
    test_levels_are_legal();
    return report("AI");
}
