/* The window interface: shows the game with pictures and plays with the mouse. */
#include <math.h>
#include <stdlib.h>
#include <SDL.h>
#include "ai.h"
#include "pictures.h"
#include "theme.h"
#include "ui.h"

static SDL_Window *window;
static SDL_Renderer *renderer;

/* The pictures, loaded once by open_window(). */
static SDL_Texture *menu_pictures[3], *mode_pictures[3], *level_pictures[4];
static SDL_Texture *travel_pictures[TRAVEL_FRAMES];
static SDL_Texture *board_picture;
static SDL_Texture *piece_pictures[3];          /* [P1] light, [P2] dark */
static SDL_Texture *plate_pictures[3][2];       /* [player][is it their turn] */
static SDL_Texture *computer_plate[2];
static SDL_Texture *menu_lit, *rules_lit;
static SDL_Texture *gold_ring, *gold_dot, *red_ring;
static SDL_Texture *rules_picture;
static SDL_Texture *sign_pictures[4];           /* [P1], [P2] or [DRAW] */
static SDL_Texture *computer_sign;

static int quitting = 0;            /* the window was closed */
static int at_board = 0;            /* the camera is over the board, not the menu */
static int mouse_x, mouse_y;
static int computer_level = 0;      /* 0 for two players */

static void stop_with_sdl_error(void)
{
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Nine Men's Morris", SDL_GetError(), NULL);
    exit(1);
}

/* Loads name_1.jpg, name_2.jpg, and so on. */
static void load_series(SDL_Texture *pictures[], int n, const char *format)
{
    char name[64];
    for (int i = 0; i < n; i++) {
        SDL_snprintf(name, sizeof name, format, i + 1);
        pictures[i] = load_picture(renderer, name);
    }
}

static void open_window(void)
{
    SDL_SetMainReady();             /* main.c has an ordinary main() */
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");    /* the first click counts */
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        stop_with_sdl_error();
    atexit(SDL_Quit);

    /* As large as the screen comfortably allows. */
    SDL_Rect screen = { 0, 0, SCREEN_W, SCREEN_H };
    SDL_GetDisplayUsableBounds(0, &screen);
    float scale = SDL_min(screen.w * 0.85f / SCREEN_W, screen.h * 0.85f / SCREEN_H);

    window = SDL_CreateWindow("Nine Men's Morris", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              (int)(SCREEN_W * scale), (int)(SCREEN_H * scale), SDL_WINDOW_RESIZABLE);
    if (window)
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!renderer)
        stop_with_sdl_error();

    /* From here on everything is in 960 x 640 pixels, whatever the real size. */
    SDL_RenderSetLogicalSize(renderer, SCREEN_W, SCREEN_H);

    load_series(menu_pictures, 3, "menu_%d.jpg");
    load_series(mode_pictures, 3, "mode_%d.jpg");
    load_series(level_pictures, 4, "level_%d.jpg");
    load_series(travel_pictures, TRAVEL_FRAMES, "travel_%02d.jpg");
    board_picture = load_picture(renderer, "board.jpg");

    piece_pictures[P1] = load_picture(renderer, "piece_light.png");
    piece_pictures[P2] = load_picture(renderer, "piece_dark.png");
    plate_pictures[P1][0] = load_picture(renderer, "player1_off.png");
    plate_pictures[P1][1] = load_picture(renderer, "player1_on.png");
    plate_pictures[P2][0] = load_picture(renderer, "player2_off.png");
    plate_pictures[P2][1] = load_picture(renderer, "player2_on.png");
    computer_plate[0] = load_picture(renderer, "computer_off.png");
    computer_plate[1] = load_picture(renderer, "computer_on.png");
    menu_lit = load_picture(renderer, "menu_on.png");
    rules_lit = load_picture(renderer, "rules_on.png");

    rules_picture = load_picture(renderer, "rules.jpg");
    sign_pictures[P1] = load_picture(renderer, "sign_player1.png");
    sign_pictures[P2] = load_picture(renderer, "sign_player2.png");
    sign_pictures[DRAW] = load_picture(renderer, "sign_draw.png");
    computer_sign = load_picture(renderer, "sign_computer.png");

    gold_ring = make_glow(renderer, 0.62f, 255, 190, 80);
    gold_dot = make_glow(renderer, 0, 255, 214, 110);
    red_ring = make_glow(renderer, 0.62f, 255, 60, 30);
}

/* ---- mouse and keyboard ---- */

enum { NOTHING, CLICK, ESCAPE, UP, DOWN, ENTER };

/* What the player did since the last time. Returns at the first click or key,
 * so that the mouse is still where the click happened. */
static int read_input(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            quitting = 1;
            return NOTHING;
        case SDL_MOUSEMOTION:
            mouse_x = e.motion.x;
            mouse_y = e.motion.y;
            break;
        case SDL_MOUSEBUTTONDOWN:
            if (e.button.button != SDL_BUTTON_LEFT)
                break;
            mouse_x = e.button.x;
            mouse_y = e.button.y;
            return CLICK;
        case SDL_KEYDOWN:
            switch (e.key.keysym.sym) {
            case SDLK_ESCAPE: return ESCAPE;
            case SDLK_UP:     return UP;
            case SDLK_DOWN:   return DOWN;
            case SDLK_RETURN: return ENTER;
            }
        }
    }
    return NOTHING;
}

static int mouse_in(Area a)
{
    return mouse_x >= a.x && mouse_x < a.x + a.w && mouse_y >= a.y && mouse_y < a.y + a.h;
}

/* ---- drawing ---- */

/* Every screen starts with a full picture. If the window has another shape,
 * what is left around it is black. */
static void draw_full(SDL_Texture *picture)
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, picture, NULL, NULL);
}

static void draw_in(SDL_Texture *picture, Area a)
{
    SDL_Rect where = { a.x, a.y, a.w, a.h };
    SDL_RenderCopy(renderer, picture, NULL, &where);
}

/* Draws a piece or a mark. strength goes from 0, invisible, to 255. */
static void draw_at(SDL_Texture *picture, Spot s, float zoom, int strength)
{
    float size = s.size * zoom;
    SDL_FRect where = { s.x - size / 2, s.y - size / 2, size, size };
    SDL_SetTextureAlphaMod(picture, (Uint8)strength);
    SDL_RenderCopyF(renderer, picture, NULL, &where);
}

/* Shows what was drawn, and waits a little so the processor can rest. */
static void show_screen(void)
{
    SDL_RenderPresent(renderer);
    SDL_Delay(5);
}

/* Waits without freezing the window. Returns 1 early if the player clicks or
 * presses a key. */
static int pause_for(Uint32 ms)
{
    Uint32 end = SDL_GetTicks() + ms;
    while (!quitting && !SDL_TICKS_PASSED(SDL_GetTicks(), end)) {
        if (read_input() != NOTHING)
            return 1;
        SDL_Delay(1);
    }
    return 0;
}

/* Shows the rules until the player clicks or presses a key. */
static void show_rules(void)
{
    while (!quitting && read_input() == NOTHING) {
        draw_full(rules_picture);
        show_screen();
    }
}

/* The camera goes from the menu to the board, or back. It was drawn in advance,
 * so this shows one picture after the other. A click skips it. */
static void travel(int to_board)
{
    for (int i = 0; i < TRAVEL_FRAMES && !quitting; i++) {
        draw_full(travel_pictures[to_board ? i : TRAVEL_FRAMES - 1 - i]);
        SDL_RenderPresent(renderer);
        if (pause_for(TRAVEL_FRAME_MS))
            break;
    }
    at_board = to_board;
}

/* ---- the menu ---- */

/* Shows a page of plaques, one picture per glowing plaque. Returns the number
 * chosen, from 0, or -1 for Escape or a closed window. */
static int choose_plaque(SDL_Texture *pictures[], const Area plaques[], int n)
{
    int glowing = 0;

    while (!quitting) {
        int input = read_input(), under_mouse = -1;

        for (int i = 0; i < n; i++)
            if (mouse_in(plaques[i]))
                under_mouse = i;
        if (input == NOTHING && under_mouse >= 0)
            glowing = under_mouse;

        if (input == CLICK && under_mouse >= 0)
            return under_mouse;
        if (input == ENTER)
            return glowing;
        if (input == ESCAPE)
            return -1;
        if (input == UP || input == DOWN) {
            glowing = (glowing + (input == DOWN ? 1 : n - 1)) % n;
            mouse_x = mouse_y = -1;         /* the keys win until the mouse moves */
        }

        draw_full(pictures[glowing]);
        show_screen();
    }
    return -1;
}

/* Two players or the computer? Returns 0 to go back. */
static int choose_opponent(int *level)
{
    for (;;) {
        switch (choose_plaque(mode_pictures, THREE_PLAQUES, 3)) {
        case 0:
            *level = 0;
            return 1;
        case 1:
            /* the plaques are in the order EASY, MEDIUM, HARD, then Back */
            *level = choose_plaque(level_pictures, FOUR_PLAQUES, 4) + 1;
            if (*level >= EASY && *level <= HARD)
                return 1;
            break;
        default:
            return 0;
        }
        if (quitting)
            return 0;
    }
}

int ui_menu(int *level)
{
    if (!window)
        open_window();
    if (at_board)
        travel(0);

    while (!quitting) {
        switch (choose_plaque(menu_pictures, THREE_PLAQUES, 3)) {
        case 0:
            if (choose_opponent(level)) {
                computer_level = *level;
                travel(1);
                return 1;
            }
            break;
        case 1:
            show_rules();
            break;
        case 2:
            return 0;
        }
    }
    return 0;
}

/* ---- the board ---- */

static int opponent(int player)
{
    return player == P1 ? P2 : P1;
}

/* Pieces of each player that are moving on the screen right now. */
static int in_flight[3];

/* How many pieces of a player were captured: those that are nowhere else. */
static int captured(const Game *g, int player)
{
    return PIECES - g->in_hand[player] - on_board(g, player) - in_flight[player];
}

/* What the glowing marks mean. */
enum { NO_MARK, CAN_MOVE, CHOSEN, TARGET, CAN_TAKE };

static void draw_mark(int mark, Spot s)
{
    int pulse = 220 + (int)(35 * sinf(SDL_GetTicks() / 170.0f));

    switch (mark) {
    case CAN_MOVE: draw_at(gold_ring, s, RING_ZOOM, 110);  break;
    case CHOSEN:   draw_at(gold_ring, s, RING_ZOOM, 255);  break;
    case TARGET:   draw_at(gold_dot, s, DOT_ZOOM, pulse);  break;
    case CAN_TAKE: draw_at(red_ring, s, RING_ZOOM, pulse); break;
    }
}

/* Draws the whole board screen. marks may be NULL. */
static void draw_board(const Game *g, const int marks[POINTS])
{
    draw_full(board_picture);

    draw_in(plate_pictures[P1][g->turn == P1], PLATE_AREA[0]);
    draw_in(computer_level ? computer_plate[g->turn == P2] : plate_pictures[P2][g->turn == P2],
            PLATE_AREA[1]);
    if (mouse_in(MENU_BUTTON))
        draw_in(menu_lit, MENU_LIT_AREA);
    if (mouse_in(RULES_BUTTON))
        draw_in(rules_lit, RULES_LIT_AREA);

    for (int player = P1; player <= P2; player++) {
        for (int i = 0; i < g->in_hand[player]; i++)
            draw_at(piece_pictures[player], HAND_SPOTS[player - 1][i], 1, 255);
        for (int i = 0; i < captured(g, player); i++)
            draw_at(piece_pictures[player], TAKEN_SPOTS[opponent(player) - 1][i], 1, 255);
    }

    if (marks)
        for (int p = 0; p < POINTS; p++)
            draw_mark(marks[p], BOARD_SPOTS[p]);
    for (int p = 0; p < POINTS; p++)
        if (g->cell[p] != EMPTY)
            draw_at(piece_pictures[(int)g->cell[p]], BOARD_SPOTS[p], 1, 255);
}

/* The point of the board under the mouse, or -1. */
static int point_under_mouse(void)
{
    for (int p = 0; p < POINTS; p++) {
        float dx = mouse_x - BOARD_SPOTS[p].x, dy = mouse_y - BOARD_SPOTS[p].y;
        if (dx * dx + dy * dy < PIECE_REACH * PIECE_REACH)
            return p;
    }
    return -1;
}

/* ---- moving pieces ---- */

/* Moves a piece smoothly over the board. g is the position without it. */
static void glide(const Game *g, int player, Spot from, Spot to)
{
    Uint32 start = SDL_GetTicks();
    float t = 0;

    in_flight[player] = 1;
    while (t < 1 && !quitting) {
        t = SDL_min((SDL_GetTicks() - start) / (float)MOVE_MS, 1);
        float along = t * t * (3 - 2 * t);          /* starts and stops gently */
        float height = sinf(t * 3.14159f);          /* lifted halfway */

        Spot s = {
            from.x + (to.x - from.x) * along,
            from.y + (to.y - from.y) * along - 14 * height,
            from.size + (to.size - from.size) * along
        };
        read_input();
        draw_board(g, NULL);
        draw_at(piece_pictures[player], s, 1 + 0.2f * height, 255);
        show_screen();
    }
    in_flight[player] = 0;
}

/* The player to move puts a piece on a point. Shows it and changes g, except
 * for whose turn it is. from is -1 when placing. */
static void carry_piece(Game *g, int from, int to)
{
    int player = g->turn;
    Spot start;

    if (from >= 0) {
        start = BOARD_SPOTS[from];
        g->cell[from] = EMPTY;
    } else {
        g->in_hand[player]--;
        start = HAND_SPOTS[player - 1][g->in_hand[player]];
    }
    glide(g, player, start, BOARD_SPOTS[to]);
    g->cell[to] = player;
}

/* The player to move takes the enemy piece on a point. */
static void take_piece(Game *g, int point)
{
    int enemy = opponent(g->turn);
    Spot tray = TAKEN_SPOTS[g->turn - 1][captured(g, enemy)];

    g->cell[point] = EMPTY;
    glide(g, enemy, BOARD_SPOTS[point], tray);
}

/* ---- playing ---- */

/* The position on the screen, kept for ui_show_move(). */
static Game shown;

/* Finds a legal move from a point, and also to another one if to is not -1. */
static const Move *find_move(const Move moves[], int n, int from, int to)
{
    for (int i = 0; i < n; i++)
        if (moves[i].from == from && (to < 0 || moves[i].to == to))
            return &moves[i];
    return NULL;
}

void ui_draw(const Game *g)
{
    shown = *g;
    draw_board(g, NULL);
    show_screen();
}

/* The mill is closed: waits for a click on a piece that can be taken. Returns
 * its point, or -1 to leave the game. g already shows the move. */
static int choose_capture(const Game *g, const Move moves[], int n, int from, int to)
{
    int marks[POINTS] = { NO_MARK };

    for (int i = 0; i < n; i++)
        if (moves[i].from == from && moves[i].to == to)
            marks[moves[i].capture] = CAN_TAKE;

    while (!quitting) {
        if (read_input() == CLICK) {
            int point = point_under_mouse();
            if (point >= 0 && marks[point] == CAN_TAKE)
                return point;
            if (mouse_in(MENU_BUTTON))
                return -1;
            if (mouse_in(RULES_BUTTON))
                show_rules();
        }
        draw_board(g, marks);
        show_screen();
    }
    return -1;
}

/* The rules live in game_moves(). This only offers the moves it returns. */
int ui_get_move(const Game *g, Move *move)
{
    Move moves[MAX_MOVES];
    int n = game_moves(g, moves);
    int placing = g->in_hand[g->turn] > 0;
    int from = -1;                      /* the chosen piece, -1 for none */

    while (!quitting) {
        int input = read_input();
        int point = point_under_mouse();
        const Move *found = NULL;

        if (point >= 0 && (placing || from >= 0))
            found = find_move(moves, n, from, point);

        if (input == ESCAPE)
            from = -1;
        if (input == CLICK) {
            if (mouse_in(MENU_BUTTON))
                return 0;
            if (mouse_in(RULES_BUTTON)) {
                show_rules();
                continue;               /* keeps the chosen piece */
            }
            if (found) {
                Game after = *g;
                *move = *found;
                carry_piece(&after, from, move->to);
                if (move->capture >= 0) {
                    move->capture = choose_capture(&after, moves, n, from, move->to);
                    if (move->capture < 0)
                        return 0;
                    take_piece(&after, move->capture);
                }
                return 1;
            }
            /* a click on one of your pieces chooses it, elsewhere forgets it */
            from = !placing && point >= 0 && find_move(moves, n, point, -1) ? point : -1;
        }

        int marks[POINTS] = { NO_MARK };
        if (from >= 0) {
            for (int i = 0; i < n; i++)
                if (moves[i].from == from)
                    marks[moves[i].to] = TARGET;
            marks[from] = CHOSEN;
        }
        if (point >= 0 && !placing && marks[point] == NO_MARK && find_move(moves, n, point, -1))
            marks[point] = CAN_MOVE;

        draw_board(g, marks);
        if (found && input != CLICK)    /* a see-through piece where it would go */
            draw_at(piece_pictures[g->turn], BOARD_SPOTS[point], 1, 130);
        show_screen();
    }
    return 0;
}

/* The computer's move, on the position last given to ui_draw(). */
void ui_show_move(Move move)
{
    pause_for(THINK_MS);
    carry_piece(&shown, move.from, move.to);
    if (move.capture >= 0)
        take_piece(&shown, move.capture);
}

/* Shows who won on a sign over the board, until the player clicks. */
void ui_game_over(const Game *g)
{
    int result = game_result(g);
    SDL_Texture *sign = result == P2 && computer_level ? computer_sign : sign_pictures[result];
    Uint32 start = SDL_GetTicks();
    Game end = *g;

    end.turn = result == DRAW ? 0 : result;     /* the winner's name glows */
    while (!quitting) {
        Uint32 passed = SDL_GetTicks() - start;
        if (read_input() != NOTHING && passed > SIGN_MS)
            return;

        draw_board(&end, NULL);
        SDL_SetTextureAlphaMod(sign, (Uint8)(SDL_min(passed, SIGN_MS) * 255 / SIGN_MS));
        draw_in(sign, SIGN_AREA);
        show_screen();
    }
}
