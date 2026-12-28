/* The first SDL window. It only checks that SDL is set up correctly. */
#include <stdio.h>
#include <SDL.h>

int main(int argc, char *argv[])   /* SDL needs main written exactly like this */
{
    (void)argc;
    (void)argv;

    /* 1. Start SDL, open a window, and get something to draw with. */
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL did not start: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *window = SDL_CreateWindow("Nine Men's Morris",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 640, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!window || !renderer) {
        printf("No window: %s\n", SDL_GetError());
        return 1;
    }

    int running = 1;
    while (running) {
        /* 2. Look at what the user did since last time. */
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                running = 0;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                running = 0;
        }

        /* 3. Draw everything again, then show it. */
        SDL_SetRenderDrawColor(renderer, 222, 184, 135, 255);   /* wood */
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 80, 50, 20, 255);      /* dark brown */
        for (int i = 0; i < 3; i++) {
            SDL_Rect square = { 80 + 80 * i, 80 + 80 * i, 481 - 160 * i, 481 - 160 * i };
            SDL_RenderDrawRect(renderer, &square);
        }
        SDL_RenderPresent(renderer);
    }

    /* 4. Clean up. */
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}