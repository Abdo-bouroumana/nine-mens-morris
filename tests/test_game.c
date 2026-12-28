/* Tests for the rules. Run them with: mingw32-make test */
#include <stdio.h>
#include <stdlib.h>
#include "../src/game.h"

static int checks = 0, failures = 0;

#define CHECK(condition) do {                                      \
        checks++;                                                  \
        if (!(condition)) {                                        \
            failures++;                                            \
            printf("FAILED line %d: %s\n", __LINE__, #condition);  \
        }                                                          \
    } while (0)

/* Builds a position with no pieces left in hand. The text lists points 0 to 23
 * as X (P1), O (P2) or . (empty), in groups of 3; spaces are ignored. */
static Game board(int turn, const char *text)
{
    Game g;
    int p = 0;
    game_init(&g);
    g.in_hand[P1] = g.in_hand[P2] = 0;
    g.turn = turn;
    for (; *text; text++) {
        if (*text == ' ')
            continue;
        if (p < POINTS)
            g.cell[p] = *text == 'X' ? P1 : *text == 'O' ? P2 : EMPTY;
        p++;
    }
    if (p != POINTS) {
        printf("bad test board: %d points instead of %d\n", p, POINTS);
        exit(1);
    }
    return g;
}

/* How many legal moves match. ANY accepts everything. */
#define ANY (-2)
static int count(const Game *g, int from, int to, int capture)
{
    Move m[MAX_MOVES];
    int n = game_moves(g, m), found = 0;
    for (int i = 0; i < n; i++)
        if ((from == ANY || m[i].from == from) && (to == ANY || m[i].to == to) &&
            (capture == ANY || m[i].capture == capture))
            found++;
    return found;
}

static void test_tables(void)
{
    /* If a is next to b, then b is next to a. */
    for (int a = 0; a < POINTS; a++)
        for (int i = 0; i < 4 && NEIGHBORS[a][i] >= 0; i++) {
            int b = NEIGHBORS[a][i], back = 0;
            for (int j = 0; j < 4; j++)
                back += NEIGHBORS[b][j] == a;
            CHECK(back == 1);
        }

    /* Every point is in exactly two mills. */
    for (int p = 0; p < POINTS; p++) {
        int mills = 0;
        for (int i = 0; i < 16; i++)
            for (int k = 0; k < 3; k++)
                mills += MILLS[i][k] == p;
        CHECK(mills == 2);
    }

    /* Neighbours and mills are on straight lines: same row or same column. */
    for (int a = 0; a < POINTS; a++)
        for (int i = 0; i < 4 && NEIGHBORS[a][i] >= 0; i++) {
            const int *p = POSITIONS[a], *q = POSITIONS[NEIGHBORS[a][i]];
            CHECK((p[0] == q[0]) != (p[1] == q[1]));
        }
    for (int i = 0; i < 16; i++) {
        const int *a = POSITIONS[MILLS[i][0]];
        const int *b = POSITIONS[MILLS[i][1]];
        const int *c = POSITIONS[MILLS[i][2]];
        CHECK((a[0] == b[0] && b[0] == c[0]) || (a[1] == b[1] && b[1] == c[1]));
    }
}

static void test_placing(void)
{
    Game g;
    game_init(&g);
    CHECK(count(&g, ANY, ANY, ANY) == 24);
    CHECK(count(&g, -1, ANY, -1) == 24);

    Game next = game_play(g, (Move){ -1, 4, -1 });
    CHECK(next.cell[4] == P1 && next.in_hand[P1] == 8 && next.turn == P2);
    CHECK(count(&next, ANY, 4, ANY) == 0);             /* occupied */
    CHECK(g.cell[4] == EMPTY && g.in_hand[P1] == 9);   /* original unchanged */

    /* Three pieces on the board, but some still in hand: place, do not fly. */
    g = board(P1, "XX. X.. ... ... ... ... OO. O..");
    g.in_hand[P1] = g.in_hand[P2] = 6;
    CHECK(count(&g, -1, ANY, ANY) == count(&g, ANY, ANY, ANY));
}

static void test_capture(void)
{
    /* Moving 14 to 2 closes 0-1-2. Any O can be taken, X's own pieces cannot. */
    Game g = board(P1, "XX. ... ..X ... ..X O.. .O. O..");
    CHECK(count(&g, 14, 2, ANY) == 3);
    CHECK(count(&g, 14, 2, 15) == 1);
    CHECK(count(&g, 14, 2, -1) == 0);                  /* capturing is mandatory */

    Game next = game_play(g, (Move){ 14, 2, 15 });
    CHECK(next.cell[14] == EMPTY && next.cell[2] == P1 && next.cell[15] == EMPTY);
    CHECK(on_board(&next, P2) == 2 && on_board(&next, P1) == 4);

    /* A mill that was already there gives nothing when another piece moves. */
    g = board(P1, "XXX ... ..X ... ... O.. .O. O..");
    CHECK(count(&g, 8, 7, -1) == 1);
    CHECK(count(&g, 8, 7, ANY) == 1);
}

static void test_protected_mills(void)
{
    /* O has the mill 21-22-23 and a loose piece on 15: only 15 can be taken. */
    Game g = board(P1, "XX. ... ..X ... ..X O.. ... OOO");
    CHECK(count(&g, 14, 2, ANY) == 1);
    CHECK(count(&g, 14, 2, 15) == 1);

    /* Every O is in a mill: any of them can be taken. */
    g = board(P1, "XX. ... ..X ... ..X ... ... OOO");
    CHECK(count(&g, 14, 2, ANY) == 3);

    /* Old bug: the pieces left over from a broken mill stayed protected. */
    g = game_play(g, (Move){ 14, 2, 22 });
    CHECK(!in_mill(&g, 21) && !in_mill(&g, 23));
}

static void test_double_mill(void)
{
    /* X places on 0 and closes 0-1-2 and 0-9-21 together. */
    Game g = board(P1, ".XX ... ..X X.. ... O.. O.O X..");
    g.in_hand[P1] = g.in_hand[P2] = 4;
    CHECK(count(&g, -1, 0, ANY) == 3);                 /* one capture, not two */

    /* Old bug: 9 and 21 were not seen as a mill and could be taken. */
    g = game_play(g, (Move){ -1, 0, 15 });
    CHECK(in_mill(&g, 0) && in_mill(&g, 1) && in_mill(&g, 2));
    CHECK(in_mill(&g, 9) && in_mill(&g, 21));
    CHECK(!in_mill(&g, 8) && !in_mill(&g, 3));
}

static void test_moving(void)
{
    /* Four pieces: only to an empty neighbour. 4 touches 1, 3, 5 and 7. */
    Game g = board(P1, ".O. .X. ... ... ... X.X X.. OOO");
    CHECK(count(&g, 4, ANY, ANY) == 3);
    CHECK(count(&g, 4, 1, ANY) == 0);
    CHECK(count(&g, 4, 10, ANY) == 0);

    /* Three pieces: anywhere empty. X has 3 pieces and 17 empty points. */
    g = board(P1, ".O. .X. ... ... ... X.. X.. OOO");
    CHECK(count(&g, ANY, ANY, ANY) == 3 * 17);
}

static void test_end_of_game(void)
{
    /* Two pieces left and none in hand: lost. */
    Game g = board(P1, "XX. ... ... ... ... ... ... OOO");
    CHECK(game_result(&g) == P2);
    g.in_hand[P1] = 1;                                 /* one still to place */
    CHECK(game_result(&g) == 0);

    /* Old bug: a blocked player never lost. */
    g = board(P1, "XXX .O. ... O.. ..O ... ... XO.");
    CHECK(count(&g, ANY, ANY, ANY) == 0);
    CHECK(game_result(&g) == P2);
    g.turn = P2;                                       /* O can still move */
    CHECK(game_result(&g) == 0);

    /* Three surrounded pieces are not blocked, because they can fly. */
    g = board(P1, "XOX ... ... O.. ..O ... ... XO.");
    CHECK(count(&g, ANY, ANY, ANY) > 0);
    CHECK(game_result(&g) == 0);
}

static void test_draw(void)
{
    /* Both sides walk back and forth without closing a mill. */
    Move cycle[4] = { { 0, 1, -1 }, { 21, 22, -1 }, { 1, 0, -1 }, { 22, 21, -1 } };
    Game g = board(P1, "X.. X.. ..X ... .X. O.. .O. O.O");
    for (int i = 0; i < QUIET_LIMIT; i++) {
        CHECK(game_result(&g) == 0);
        CHECK(count(&g, cycle[i % 4].from, cycle[i % 4].to, -1) == 1);
        g = game_play(g, cycle[i % 4]);
    }
    CHECK(game_result(&g) == DRAW);

    /* A capture starts the count again. */
    g = board(P1, "XX. ... ..X ... ..X O.. .O. O.O");
    g.quiet = QUIET_LIMIT - 1;
    g = game_play(g, (Move){ 14, 2, 15 });
    CHECK(g.quiet == 0 && game_result(&g) == 0);
}

/* Counts every sequence of moves of a given length. */
static long sequences(const Game *g, int length)
{
    Move m[MAX_MOVES];
    int n = game_moves(g, m);
    long total = 0;
    if (length == 1)
        return n;
    for (int i = 0; i < n; i++) {
        Game next = game_play(*g, m[i]);
        total += sequences(&next, length - 1);
    }
    return total;
}

static void test_sequences(void)
{
    Game g;
    game_init(&g);
    CHECK(sequences(&g, 1) == 24);
    CHECK(sequences(&g, 2) == 24 * 23);
    CHECK(sequences(&g, 3) == 24 * 23 * 22);
    CHECK(sequences(&g, 4) == 24 * 23 * 22 * 21);

    /* On move 5, P1 can close a mill: 16 mills, 3! orders, 21 * 20 replies.
     * Each of those offers 2 captures, so it counts one extra time. */
    CHECK(sequences(&g, 5) == 24L * 23 * 22 * 21 * 20 + 16 * 6 * 21 * 20);
}

/* Plays random games and checks what must always be true. */
static void test_random_games(void)
{
    int ended = 0;
    srand(1);
    for (int i = 0; i < 2000; i++) {
        Game g;
        game_init(&g);
        while (!game_result(&g)) {
            Move m[MAX_MOVES];
            int n = game_moves(&g, m);
            if (n == 0)
                break;                                 /* must never happen */
            Move chosen = m[rand() % n];
            int enemy = g.turn == P1 ? P2 : P1;
            int before = on_board(&g, enemy);
            g = game_play(g, chosen);
            if (on_board(&g, enemy) != before - (chosen.capture >= 0))
                break;
        }
        ended += game_result(&g) != 0;
    }
    CHECK(ended == 2000);
}

int main(void)
{
    test_tables();
    test_placing();
    test_capture();
    test_protected_mills();
    test_double_mill();
    test_moving();
    test_end_of_game();
    test_draw();
    test_sequences();
    test_random_games();

    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
