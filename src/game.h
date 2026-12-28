/* The rules of Nine Men's Morris. Nothing here prints or reads input.
 *
 * Points are numbered 0 to 23, left to right and top to bottom:
 *
 *   0 ----------- 1 ----------- 2
 *   |   3 ------- 4 ------- 5   |
 *   |   |   6 --- 7 --- 8   |   |
 *   9 - 10 - 11       12 - 13 - 14
 *   |   |  15 -- 16 -- 17   |   |
 *   |  18 ------ 19 ------ 20   |
 *  21 ---------- 22 ---------- 23
 */
#ifndef GAME_H
#define GAME_H

#define POINTS      24
#define PIECES      9     /* pieces per player */
#define QUIET_LIMIT 50    /* moves without a capture before a draw */
#define MAX_MOVES   512   /* more than any position can have */

enum { EMPTY, P1, P2, DRAW };

typedef struct {
    char cell[POINTS];    /* EMPTY, P1 or P2 */
    int  in_hand[3];      /* pieces left to place: in_hand[P1], in_hand[P2] */
    int  turn;            /* P1 or P2 */
    int  quiet;           /* moves since the last capture or placement */
} Game;

/* One full turn. from is -1 when placing, capture is -1 when nothing is taken. */
typedef struct {
    int from, to, capture;
} Move;

extern const int NEIGHBORS[POINTS][4];   /* unused slots are -1 */
extern const int MILLS[16][3];
extern const int POSITIONS[POINTS][2];   /* row and column of each point, 1 to 7 */

void game_init(Game *g);

/* Fills out[] with every legal move of the player to move, returns how many. */
int  game_moves(const Game *g, Move out[MAX_MOVES]);

/* Returns the position after m. m must come from game_moves(). */
Game game_play(Game g, Move m);

/* 0 while the game goes on, otherwise P1 or P2 (the winner) or DRAW. */
int  game_result(const Game *g);

int  in_mill(const Game *g, int point);
int  on_board(const Game *g, int player);

#endif
