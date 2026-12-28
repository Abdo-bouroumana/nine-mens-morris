/* The window interface: shows the game with pictures and plays with the mouse. */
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

static int quitting = 0;            /* the window was closed */
static int at_board = 0;            /* the camera is over the board, not the menu */
static int mouse_x, mouse_y;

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

static void draw_full(SDL_Texture *picture)
{
    SDL_RenderCopy(renderer, picture, NULL, NULL);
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
                travel(1);
                return 1;
            }
            break;
        case 2:
            return 0;
        }
    }
    return 0;
}

/* ---- the game ---- */

void ui_draw(const Game *g)
{
    (void)g;
    draw_full(board_picture);
    show_screen();
}

int ui_get_move(const Game *g, Move *move)
{
    (void)move;
    while (!quitting && read_input() != ESCAPE)
        ui_draw(g);
    return 0;
}

void ui_show_move(Move move)
{
    (void)move;
}

void ui_game_over(const Game *g)
{
    (void)g;
}
