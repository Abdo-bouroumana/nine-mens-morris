#include <stdlib.h>
#include <time.h>
#include "ai.h"
#include "game.h"
#include "ui.h"

/* Plays one game, until it ends or a player quits. level is 0 for two players,
 * otherwise player 2 is the computer. */
static void play(int level)
{
    Game g;
    Move m;

    game_init(&g);
    if (level && rand() % 2)       /* against the computer, chance decides who starts */
        g.turn = P2;

    while (!game_result(&g)) {
        ui_draw(&g);
        if (level && g.turn == P2) {
            m = ai_choose(&g, level);
            ui_show_move(m);
        } else if (!ui_get_move(&g, &m)) {
            return;
        }
        g = game_play(g, m);
    }
    ui_game_over(&g);
}

int main(void)
{
    int level;

    srand((unsigned)time(NULL));
    while (ui_menu(&level))
        play(level);
    return 0;
}
