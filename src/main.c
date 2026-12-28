#include "game.h"
#include "ui.h"

int main(void)
{
    Game g;
    Move m;

    game_init(&g);
    ui_draw(&g);
    if (ui_get_move(&g, &m)) {
        g = game_play(g, m);
        ui_draw(&g);
    }
    return 0;
}
