#include "game.h"
#include "ui.h"

int main(void)
{
    Game g;
    game_init(&g);
    ui_draw(&g);
    return 0;
}
