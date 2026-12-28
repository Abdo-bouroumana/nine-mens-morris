/* What the test programs share: CHECK, a way to write positions, a report. */
#ifndef CHECK_H
#define CHECK_H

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

/* Prints the total. Returns what main() should return: 0 if all passed. */
static int report(const char *name)
{
    printf("%s: %d checks, %d failed\n", name, checks, failures);
    return failures != 0;
}

#endif
