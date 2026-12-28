/* The console interface: shows the game as text. */
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "ui.h"
#include "ascii_art.h"

#define RESET   "\033[0m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define X_COLOR "\033[1;93m"
#define O_COLOR "\033[1;92m"

static const char *const PLAYER_NAME[3] = {
    "", X_COLOR "Player 1 (X)" RESET, O_COLOR "Player 2 (O)" RESET
};

/* Older Windows consoles only understand colour codes once asked to. */
static void setup_console(void)
{
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(console, &mode))
        SetConsoleMode(console, mode | 0x0004);  /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
#endif
}

static void clear_screen(void)
{
    setup_console();
    printf("\033[2J\033[H");
}

static void print_board(const Game *g)
{
    int point = 0;

    printf("\n" YELLOW "%s" RESET "\n", COLUMNS_ART);
    for (const char *c = BOARD_ART; *c; c++) {
        if (*c >= '1' && *c <= '7') {      /* row number */
            printf(BLUE "%c" RESET, *c);
            continue;
        }
        if (*c != '*') {
            putchar(*c);
            continue;
        }
        switch (g->cell[point++]) {
        case P1: printf(X_COLOR "X" RESET); break;
        case P2: printf(O_COLOR "O" RESET); break;
        default: putchar('.');
        }
    }
}

void ui_draw(const Game *g)
{
    clear_screen();

    if (g->in_hand[g->turn] > 0)
        printf(CYAN "          --------------------- P L A C E M E N T     P H A S E ---------------------" RESET "\n");
    else
        printf(MAGENTA "           --------------------- S H I F T I N G     P H A S E ---------------------" RESET "\n");

    print_board(g);

    printf("\n     %s to play", PLAYER_NAME[g->turn]);
    if (g->in_hand[g->turn] > 0)
        printf(", %d left to place", g->in_hand[g->turn]);
    else if (on_board(g, g->turn) == 3)
        printf(", three pieces left: they can fly to any empty point");
    printf("\n");
}
