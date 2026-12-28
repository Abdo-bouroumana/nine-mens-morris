#include "game.h"
#include "ui.h"

/* Plays one game, until it ends or a player quits. */
static void play(void)
{
    Game g;
    Move m;

    game_init(&g);
    while (!game_result(&g)) {
        ui_draw(&g);
        if (!ui_get_move(&g, &m))
            return;
        g = game_play(g, m);
    }
    ui_game_over(&g);
}

int main(void)
{
    while (ui_menu())
        play();
    return 0;
}
