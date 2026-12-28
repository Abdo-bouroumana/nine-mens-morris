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

int main(void)
{
    test_evaluate();
    return report("AI");
}
