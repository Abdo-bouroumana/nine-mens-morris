/* Loads the game's pictures, and makes the glowing marks. */
#ifndef PICTURES_H
#define PICTURES_H

#include <SDL.h>

/* Loads a picture from the assets folder. If it is missing, says which one and
 * stops the program: the game cannot be shown without it. */
SDL_Texture *load_picture(SDL_Renderer *renderer, const char *name);

/* Makes a round glow in the given colour: a ring when radius is above 0, a dot
 * when it is 0. radius goes up to 1, the edge of the picture. */
SDL_Texture *make_glow(SDL_Renderer *renderer, float radius, Uint8 r, Uint8 g, Uint8 b);

#endif
