/* Where everything is on the screen, and how fast it moves. Sizes are in
 * pixels of a 960 x 640 picture; the window can be any size. */
#ifndef THEME_H
#define THEME_H

#include "game.h"

#define SCREEN_W 960
#define SCREEN_H 640

/* Times are in milliseconds. */
#define TRAVEL_FRAMES    34    /* pictures of the journey to the board */
#define TRAVEL_FRAME_MS  50    /* how long each one is shown */
#define MOVE_MS         420    /* a piece going from one place to another */
#define THINK_MS        350    /* pause before the computer moves */
#define SIGN_MS         400    /* the winner sign appearing */

typedef struct { int x, y, w, h; } Area;

/* The wooden plaques of the menu pages. */
static const Area THREE_PLAQUES[3] = {
    { 559, 287, 274, 70 }, { 569, 359, 292, 79 }, { 567, 441, 312, 88 }
};
static const Area FOUR_PLAQUES[4] = {
    { 559, 281, 270, 56 }, { 568, 338, 284, 62 }, { 565, 401, 299, 68 }, { 571, 470, 316, 76 }
};

/* The board screen. */
static const Area MENU_BUTTON  = {   3, 506, 204, 70 };
static const Area RULES_BUTTON = { 752, 506, 204, 70 };

/* Small pictures that light up one part of the board screen. */
static const Area PLATE_AREA[2]   = { { 50, 58, 200, 90 }, { 705, 58, 205, 90 } };
static const Area MENU_LIT_AREA   = { 0, 500, 214, 86 };
static const Area RULES_LIT_AREA  = { 744, 500, 216, 86 };

static const Area SIGN_AREA       = { 230, 226, 500, 178 };   /* who won */

#define PIECE_REACH 28    /* how close to a point a click must be */
#define RING_ZOOM 1.55f   /* size of the glowing marks compared to a piece */
#define DOT_ZOOM  0.75f

/* The middle of a piece, and the size to draw it: things at the bottom of the
 * screen are closer, so they look bigger. */
typedef struct { float x, y, size; } Spot;

/* The points of the board, numbered as in game.h. */
static const Spot BOARD_SPOTS[POINTS] = {
    { 302.3f, 139.7f, 60.8f }, { 480.0f, 139.7f, 60.8f }, { 657.7f, 139.7f, 60.8f },
    { 359.5f, 194.6f, 61.8f }, { 480.0f, 194.6f, 61.8f }, { 600.5f, 194.6f, 61.8f },
    { 418.7f, 251.4f, 62.9f }, { 480.0f, 251.4f, 62.9f }, { 541.3f, 251.4f, 62.9f },
    { 292.8f, 310.2f, 64.0f }, { 355.2f, 310.2f, 64.0f }, { 417.6f, 310.2f, 64.0f },
    { 542.4f, 310.2f, 64.0f }, { 604.8f, 310.2f, 64.0f }, { 667.2f, 310.2f, 64.0f },
    { 416.5f, 371.2f, 65.2f }, { 480.0f, 371.2f, 65.2f }, { 543.5f, 371.2f, 65.2f },
    { 350.6f, 434.4f, 66.4f }, { 480.0f, 434.4f, 66.4f }, { 609.4f, 434.4f, 66.4f },
    { 282.3f, 499.9f, 67.6f }, { 480.0f, 499.9f, 67.6f }, { 677.7f, 499.9f, 67.6f }
};

/* Pieces still to place: [0] is player 1 on the left, [1] is player 2. */
static const Spot HAND_SPOTS[2][PIECES] = {
    {
        {  98.6f, 173.2f, 58.9f }, { 147.8f, 173.2f, 58.9f }, { 197.0f, 173.2f, 58.9f },
        {  93.2f, 219.2f, 59.7f }, { 143.1f, 219.2f, 59.7f }, { 193.0f, 219.2f, 59.7f },
        {  87.6f, 266.4f, 60.6f }, { 138.3f, 266.4f, 60.6f }, { 188.9f, 266.4f, 60.6f }
    },
    {
        { 763.0f, 173.2f, 58.9f }, { 812.2f, 173.2f, 58.9f }, { 861.4f, 173.2f, 58.9f },
        { 767.0f, 219.2f, 59.7f }, { 816.9f, 219.2f, 59.7f }, { 866.8f, 219.2f, 59.7f },
        { 771.1f, 266.4f, 60.6f }, { 821.7f, 266.4f, 60.6f }, { 872.4f, 266.4f, 60.6f }
    }
};

/* Captured enemy pieces: [0] is under player 1, [1] is under player 2. */
static const Spot TAKEN_SPOTS[2][PIECES] = {
    {
        {  77.6f, 351.7f, 62.1f }, { 129.5f, 351.7f, 62.1f }, { 181.4f, 351.7f, 62.1f },
        {  71.5f, 402.9f, 63.1f }, { 124.2f, 402.9f, 63.1f }, { 176.9f, 402.9f, 63.1f },
        {  65.3f, 455.6f, 64.0f }, { 118.8f, 455.6f, 64.0f }, { 172.3f, 455.6f, 64.0f }
    },
    {
        { 778.6f, 351.7f, 62.1f }, { 830.5f, 351.7f, 62.1f }, { 882.4f, 351.7f, 62.1f },
        { 783.1f, 402.9f, 63.1f }, { 835.8f, 402.9f, 63.1f }, { 888.5f, 402.9f, 63.1f },
        { 787.7f, 455.6f, 64.0f }, { 841.2f, 455.6f, 64.0f }, { 894.7f, 455.6f, 64.0f }
    }
};

#endif
