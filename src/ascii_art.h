/* The ASCII art of the console version. */
#ifndef ASCII_ART_H
#define ASCII_ART_H

static const char COLUMNS_ART[] =
    "     1          2             3                  4                   5             6          7\n";

static const char TITLE_ART[] =
    "      _   _   _____   _   _   ______     __  __   ______   _   _   _    _____\n"
    "     | \\ | | |_   _| | \\ | | |  ____|   |  \\/  | |  ____| | \\ | | ( )  / ____|\n"
    "     |  \\| |   | |   |  \\| | | |__      | \\  / | | |__    |  \\| | |/  | (___\n"
    "     | . ` |   | |   | . ` | |  __|     | |\\/| | |  __|   | . ` |      \\___ \\\n"
    "     | |\\  |  _| |_  | |\\  | | |____    | |  | | | |____  | |\\  |      ____) |\n"
    "     |_| \\_| |_____| |_| \\_| |______|   |_|  |_| |______| |_| \\_|     |_____/\n"
    "\n"
    "                __  __    ____    _____    _____    _____    _____\n"
    "               |  \\/  |  / __ \\  |  __ \\  |  __ \\  |_   _|  / ____|\n"
    "               | \\  / | | |  | | | |__) | | |__) |   | |   | (___\n"
    "               | |\\/| | | |  | | |  _  /  |  _  /    | |    \\___ \\\n"
    "               | |  | | | |__| | | | \\ \\  | | \\ \\   _| |_   ____) |\n"
    "               |_|  |_|  \\____/  |_|  \\_\\ |_|  \\_\\ |_____| |_____/\n";

static const char RULES_ART[] =
    "      _______________________________________________________________________________\n"
    "     /                                                                               \\\n"
    "     |  Objective                                                                    |\n"
    "     |    Each player has nine pieces. Place them, then move them, to form mills:    |\n"
    "     |    three pieces in a row along a line. Each mill you close lets you take one  |\n"
    "     |    enemy piece.                                                               |\n"
    "     |                                                                               |\n"
    "     |  Playing                                                                      |\n"
    "     |    1. Placing. Take turns putting a piece on any empty point.                 |\n"
    "     |    2. Moving. Once all pieces are placed, slide one to an empty point next    |\n"
    "     |       to it.                                                                  |\n"
    "     |    3. Flying. With only three pieces left, you can move to any empty point.   |\n"
    "     |                                                                               |\n"
    "     |  Captures                                                                     |\n"
    "     |    A piece in a mill cannot be taken, unless all enemy pieces are in mills.   |\n"
    "     |    Closing two mills with one move still takes only one piece.                |\n"
    "     |                                                                               |\n"
    "     |  End of the game                                                              |\n"
    "     |    You win when your opponent has two pieces left or cannot move.             |\n"
    "     |    It is a draw after 50 moves in a row without a capture.                    |\n"
    "     |                                                                               |\n"
    "     |  Typing a move                                                                |\n"
    "     |    Give the row, then the column, as numbered around the board: 1 4 is the    |\n"
    "     |    middle of the top line. Type q to leave the game.                          |\n"
    "     \\_______________________________________________________________________________/\n";

/* Each * is a point. Read from left to right and top to bottom, they are the
 * points 0 to 23, so the board can be printed by replacing them in order. */
static const char BOARD_ART[] =
    "1-   * ----------------------------------------- * ------------------------------------------ *\n"
    "     |                                           |                                            |\n"
    "     |                                           |                                            |\n"
    "2-   |          * ------------------------------ * ------------------------------- *          |\n"
    "     |          |                                |                                 |          |\n"
    "     |          |                                |                                 |          |\n"
    "3-   |          |             * ---------------- * ----------------- *             |          |\n"
    "     |          |             |                                      |             |          |\n"
    "     |          |             |                                      |             |          |\n"
    "4-   * -------- * ----------- *                                      * ----------- * -------- *\n"
    "     |          |             |                                      |             |          |\n"
    "     |          |             |                                      |             |          |\n"
    "5-   |          |             * ---------------- * ----------------- *             |          |\n"
    "     |          |                                |                                 |          |\n"
    "     |          |                                |                                 |          |\n"
    "6-   |          * ------------------------------ * ------------------------------- *          |\n"
    "     |                                           |                                            |\n"
    "     |                                           |                                            |\n"
    "7-   * ----------------------------------------- * ------------------------------------------ *\n";

static const char THUMB_ART[] =
    "                                           ___________    _____\n"
    "                                   _______/   \\__/    \\__/_____\\\n"
    "                                  /    \\_/  :           //_____\\\\\n"
    "                                 /|      :  :  ..      /         \\\n"
    "                                | |     ||     ::      \\         /\n"
    "                                | |     ||     ||       \\_______/\n"
    "                                | |     ||     ||      |    /  |\n"
    "                                 \\|     ||     ||      |   /  | \\\n"
    "                                  |     ||     ||      |  /  /_\\ \\\n"
    "                                  | ___ || ___ ||      | /   /    \\\n"
    "                                   \\_-_/  \\_-_/ | ____ |/___/      \\\n"
    "                                                _\\_--_/     \\      /\n"
    "                                               /____              /\n"
    "                                              /     \\            /\n"
    "                                              \\_____/___________/\n";

static const char PLAYER1_WINS_ART[] =
    "   _____  _                      __    _____       _______ _           __          ___\n"
    "  |  __ \\| |                    /_ |  |_   _|     |__   __| |          \\ \\        / (_)\n"
    "  | |__) | | __ _ _   _  ___ _ __| |    | |  ___     | |  | |__   ___   \\ \\  /\\  / / _ _ __  _ __   ___ _ __\n"
    "  |  ___/| |/ _` | | | |/ _ \\ '__| |    | | / __|    | |  | '_ \\ / _ \\   \\ \\/  \\/ / | | '_ \\| '_ \\ / _ \\ '__|\n"
    "  | |    | | (_| | |_| |  __/ |  | |   _| |_\\__ \\    | |  | | | |  __/    \\  /\\  /  | | | | | | | |  __/ |\n"
    "  |_|    |_|\\__,_|\\__, |\\___|_|  |_|  |_____|___/    |_|  |_| |_|\\___|     \\/  \\/   |_|_| |_|_| |_|\\___|_|\n"
    "                   __/ |\n"
    "                  |___/\n";

static const char PLAYER2_WINS_ART[] =
    "   _____  _                     ___     _____       _______ _           __          ___\n"
    "  |  __ \\| |                   |__ \\   |_   _|     |__   __| |          \\ \\        / (_)\n"
    "  | |__) | | __ _ _   _  ___ _ __ ) |    | |  ___     | |  | |__   ___   \\ \\  /\\  / / _ _ __  _ __   ___ _ __\n"
    "  |  ___/| |/ _` | | | |/ _ \\ '__/ /     | | / __|    | |  | '_ \\ / _ \\   \\ \\/  \\/ / | | '_ \\| '_ \\ / _ \\ '__|\n"
    "  | |    | | (_| | |_| |  __/ | / /_    _| |_\\__ \\    | |  | | | |  __/    \\  /\\  /  | | | | | | | |  __/ |\n"
    "  |_|    |_|\\__,_|\\__, |\\___|_||____|  |_____|___/    |_|  |_| |_|\\___|     \\/  \\/   |_|_| |_|_| |_|\\___|_|\n"
    "                   __/ |\n"
    "                  |___/\n";

#endif
