#include <math.h>
#include <stdlib.h>
#include "pictures.h"

/* stb_image reads JPG and PNG, which SDL2 cannot do alone. It is somebody
 * else's code, so its warnings are switched off. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_WINDOWS_UTF8         /* folders can have accents in their name */
#define STBI_NO_THREAD_LOCALS     /* otherwise the game needs one more DLL */
#include "stb_image.h"
#pragma GCC diagnostic pop

static void stop_with(const char *name, const char *reason)
{
    char message[512];
    SDL_snprintf(message, sizeof message, "Cannot load assets/%s: %s", name, reason);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Nine Men's Morris", message, NULL);
    exit(1);
}

/* Four bytes per pixel: red, green, blue, and how solid it is. */
static SDL_Texture *make_texture(SDL_Renderer *renderer, const Uint8 *pixels, int w, int h)
{
    SDL_Texture *t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                       SDL_TEXTUREACCESS_STATIC, w, h);
    if (!t)
        return NULL;
    SDL_UpdateTexture(t, NULL, pixels, w * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}

SDL_Texture *load_picture(SDL_Renderer *renderer, const char *name)
{
    char path[1024];
    char *folder = SDL_GetBasePath();      /* where the .exe is */
    SDL_snprintf(path, sizeof path, "%sassets/%s", folder ? folder : "", name);
    SDL_free(folder);

    int w, h, channels;
    Uint8 *pixels = stbi_load(path, &w, &h, &channels, 4);
    if (!pixels)
        stop_with(name, stbi_failure_reason());

    SDL_Texture *t = make_texture(renderer, pixels, w, h);
    stbi_image_free(pixels);
    if (!t)
        stop_with(name, SDL_GetError());
    return t;
}

#define GLOW_SIZE 128

SDL_Texture *make_glow(SDL_Renderer *renderer, float radius, Uint8 r, Uint8 g, Uint8 b)
{
    static Uint8 pixels[GLOW_SIZE * GLOW_SIZE * 4];

    for (int y = 0; y < GLOW_SIZE; y++) {
        for (int x = 0; x < GLOW_SIZE; x++) {
            float dx = (x + 0.5f) / (GLOW_SIZE / 2) - 1;
            float dy = (y + 0.5f) / (GLOW_SIZE / 2) - 1;
            float distance = sqrtf(dx * dx + dy * dy);
            float away = fabsf(distance - radius);

            /* a bright line, with a soft light around it */
            float light = expf(-away * away * 420) + 0.45f * expf(-away * away * 40);
            if (radius == 0)
                light = expf(-distance * distance * 20) * 1.8f;
            light *= SDL_clamp((1 - distance) * 8, 0, 1);

            Uint8 *p = pixels + (y * GLOW_SIZE + x) * 4;
            p[0] = r;
            p[1] = g;
            p[2] = b;
            p[3] = (Uint8)(SDL_clamp(light, 0, 1) * 255);
        }
    }

    /* A ring adds light to the wood around a piece. A dot covers what is under
     * it, because added light would hardly show on the black holes. */
    SDL_Texture *t = make_texture(renderer, pixels, GLOW_SIZE, GLOW_SIZE);
    if (t && radius > 0)
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    return t;
}
