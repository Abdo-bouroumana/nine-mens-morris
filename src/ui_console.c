/* The console interface: shows the game as text. */
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "ai.h"
#include "ui.h"
#include "ascii_art.h"

#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define REVERSE "\033[7m"
#define X_COLOR "\033[1;93m"
#define O_COLOR "\033[1;92m"

/* What was chosen in the menu: 0 for two players, or the computer's level. */
static int computer_level = 0;

/* The computer's last move. to is -1 when there is none. */
static Move last_move = { -1, -1, -1 };

static const char *player_name(int player)
{
    if (player == P1)
        return X_COLOR "Player 1 (X)" RESET;
    return computer_level ? O_COLOR "Computer (O)" RESET
                          : O_COLOR "Player 2 (O)" RESET;
}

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

/* The point the computer has just played is highlighted. */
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
        if (point == last_move.to && g->cell[point] == P2)
            printf(REVERSE);
        switch (g->cell[point++]) {
        case P1: printf(X_COLOR "X" RESET); break;
        case P2: printf(O_COLOR "O" RESET); break;
        default: putchar('.');
        }
    }
}

static void print_point(int point)
{
    printf("%d %d", POSITIONS[point][0], POSITIONS[point][1]);
}

/* For example: Computer (O) moved 1 4 to 2 4 and took 3 3. */
static void print_last_move(const Game *g)
{
    if (last_move.to < 0 || g->turn == P2)
        return;

    printf("\n     %s ", player_name(P2));
    if (last_move.from < 0) {
        printf("placed a piece on ");
    } else {
        printf("moved ");
        print_point(last_move.from);
        printf(" to ");
    }
    print_point(last_move.to);
    if (last_move.capture >= 0) {
        printf(RED " and took ");
        print_point(last_move.capture);
        printf(RESET);
    }
    printf(".");
}

void ui_show_move(Move move)
{
    last_move = move;
}

void ui_draw(const Game *g)
{
    clear_screen();

    if (g->in_hand[g->turn] > 0)
        printf(CYAN "          --------------------- P L A C E M E N T     P H A S E ---------------------" RESET "\n");
    else
        printf(MAGENTA "           --------------------- S H I F T I N G     P H A S E ---------------------" RESET "\n");

    print_board(g);
    print_last_move(g);

    printf("\n     %s to play", player_name(g->turn));
    if (g->in_hand[g->turn] > 0)
        printf(", %d left to place", g->in_hand[g->turn]);
    else if (on_board(g, g->turn) == 3)
        printf(", three pieces left: they can fly to any empty point");
    printf("\n");
    fflush(stdout);
}

/* Reads one line. Returns 0 when there is nothing left to read. */
static int read_line(char *line, int size)
{
    fflush(stdout);
    if (!fgets(line, size, stdin))
        return 0;

    if (!strchr(line, '\n')) {          /* too long: drop the rest */
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
        line[0] = '\0';
    }
    return 1;
}

static void wait_for_enter(const char *text)
{
    char line[8];
    printf("\n     %s > ", text);
    read_line(line, sizeof line);
}

/* Shows the title and numbered choices. Returns the number chosen, or 0 if the
 * player typed q or there is nothing left to read. */
static int ask_choice(const char *const choices[], int n)
{
    char line[16], answer;

    for (;;) {
        clear_screen();
        printf("\n" CYAN "%s" RESET "\n\n", TITLE_ART);
        for (int i = 0; i < n; i++)
            printf("                         %d >  %s\n\n", i + 1, choices[i]);
        printf("     Choose > ");

        if (!read_line(line, sizeof line))
            return 0;
        if (sscanf(line, " %c", &answer) != 1)
            continue;
        if (answer == 'q' || answer == 'Q')
            return 0;
        if (answer >= '1' && answer < '1' + n)
            return answer - '0';
    }
}

/* Two players or the computer? Returns 0 to go back. */
static int ask_opponent(int *level)
{
    static const char *const OPPONENTS[] = {
        "P L A Y E R   vs   P L A Y E R", "P L A Y E R   vs   C O M P U T E R", "B A C K"
    };
    static const char *const LEVELS[] = { "E A S Y", "M E D I U M", "H A R D", "B A C K" };

    for (;;) {
        switch (ask_choice(OPPONENTS, 3)) {
        case 1:
            *level = 0;
            return 1;
        case 2:
            *level = ask_choice(LEVELS, 4);     /* same order as EASY, MEDIUM, HARD */
            if (*level >= EASY && *level <= HARD)
                return 1;
            break;
        default:
            return 0;
        }
    }
}

int ui_menu(int *level)
{
    static const char *const CHOICES[] = { "P L A Y", "R U L E S", "Q U I T" };

    for (;;) {
        switch (ask_choice(CHOICES, 3)) {
        case 1:
            if (ask_opponent(level)) {
                computer_level = *level;
                last_move.to = -1;
                return 1;
            }
            break;
        case 2:
            clear_screen();
            printf("%s", RULES_ART);
            wait_for_enter("Press Enter to go back");
            break;
        default:
            return 0;
        }
    }
}

/* Turns "1 4" or "14" into a point number, or -1 if it is not a point. */
static int parse_point(const char *line)
{
    int row, column;
    char extra;

    if (sscanf(line, "%1d %1d %c", &row, &column, &extra) != 2)
        return -1;
    for (int p = 0; p < POINTS; p++)
        if (POSITIONS[p][0] == row && POSITIONS[p][1] == column)
            return p;
    return -1;
}

/* Asks until the answer is a point of the board. Returns -1 to quit. */
static int ask_point(const char *question)
{
    char line[32], command;

    for (;;) {
        printf("     %s (row column, or q to quit) > ", question);
        if (!read_line(line, sizeof line))
            return -1;
        if (sscanf(line, " %c", &command) == 1 && (command == 'q' || command == 'Q'))
            return -1;

        int point = parse_point(line);
        if (point >= 0)
            return point;
        printf(RED "     That is not a point. Type a row and a column, for example 1 4." RESET "\n");
    }
}

/* Shows the board again with the reason why the last answer was refused. */
static void refuse(const Game *g, const char *reason)
{
    ui_draw(g);
    printf(RED "     %s" RESET "\n", reason);
}

/* Finds a legal move starting with from, and also to when to is not -1. */
static const Move *find_move(const Move *moves, int n, int from, int to)
{
    for (int i = 0; i < n; i++)
        if (moves[i].from == from && (to < 0 || moves[i].to == to))
            return &moves[i];
    return NULL;
}

/* The mill is closed: asks which piece to take. Returns -1 to quit. */
static int ask_capture(const Game *g, const Move *moves, int n, int from, int to)
{
    /* Show the piece at its new place while the player chooses. */
    Game shown = *g;
    if (from >= 0)
        shown.cell[from] = EMPTY;
    shown.cell[to] = g->turn;
    ui_draw(&shown);

    for (;;) {
        printf(GREEN "     You closed a mill!" RESET "\n");
        int point = ask_point("Piece to capture");
        if (point < 0)
            return -1;

        for (int i = 0; i < n; i++)
            if (moves[i].from == from && moves[i].to == to && moves[i].capture == point)
                return point;

        if (shown.cell[point] == EMPTY || shown.cell[point] == g->turn)
            refuse(&shown, "There is no enemy piece there.");
        else
            refuse(&shown, "That piece is in a mill. Take one that is not.");
    }
}

/* The rules live in game_moves(). This only offers the moves it returns. */
int ui_get_move(const Game *g, Move *move)
{
    Move moves[MAX_MOVES];
    int n = game_moves(g, moves);
    int placing = g->in_hand[g->turn] > 0;

    for (;;) {
        int from = -1;

        if (!placing) {
            from = ask_point("Piece to move");
            if (from < 0)
                return 0;
            if (g->cell[from] != g->turn) {
                refuse(g, "That is not one of your pieces.");
                continue;
            }
            if (!find_move(moves, n, from, -1)) {
                refuse(g, "That piece is blocked. Choose another one.");
                continue;
            }
        }

        int to = ask_point(placing ? "Place a piece" : "Move it to");
        if (to < 0)
            return 0;

        const Move *found = find_move(moves, n, from, to);
        if (!found) {
            if (g->cell[to] != EMPTY)
                refuse(g, "That point is occupied.");
            else
                refuse(g, "A piece can only slide to a point next to it.");
            continue;
        }

        *move = *found;
        if (move->capture >= 0) {
            move->capture = ask_capture(g, moves, n, from, to);
            if (move->capture < 0)
                return 0;
        }
        return 1;
    }
}

void ui_game_over(const Game *g)
{
    int result = game_result(g);

    clear_screen();
    printf("\n");
    print_board(g);
    print_last_move(g);

    if (result == DRAW) {
        printf("\n     Draw: %d moves in a row without a capture.\n", QUIET_LIMIT);
        wait_for_enter("Press Enter for the menu");
        return;
    }

    if (on_board(g, g->turn) < 3)
        printf("\n     %s wins: only two enemy pieces are left.\n", player_name(result));
    else
        printf("\n     %s wins: the enemy pieces are blocked.\n", player_name(result));
    wait_for_enter("Press Enter");

    clear_screen();
    if (result == P2 && computer_level) {
        printf("\n%s\n", ROBOT_ART);
        printf(O_COLOR "%s" RESET, COMPUTER_WINS_ART);
    } else {
        printf("\n%s\n", THUMB_ART);
        printf("%s%s" RESET, result == P1 ? X_COLOR : O_COLOR,
               result == P1 ? PLAYER1_WINS_ART : PLAYER2_WINS_ART);
    }
    wait_for_enter("Press Enter for the menu");
}
