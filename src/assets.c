#include "assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <SDL2/SDL_image.h>

static const char *textureFiles[NUM_TEX] = 
{
        "images/eagle.png",
        "images/redbrick.png",
        "images/purplestone.png",
        "images/greystone.png",
        "images/bluestone.png",
        "images/mossy.png",
        "images/wood.png",
        "images/colorstone.png"
};

/**
* Load an image file, convert it to ARGB8888, and scale it into a fixed texture buffer.
*
* \param dst Destination texture buffer of size TEX_WIDTH * TEX_HEIGHT.
* \param path Source image file path.
* \returns true if the texture was loaded and converted successfully, false otherwise.
*/
static bool load_texture(Uint32 *dst, const char *path)
{
    SDL_Surface *src = IMG_Load(path);
    if(!src)
    {
        fprintf(stderr, "IMG_Load failed for %s: %s\n", path, IMG_GetError());
        return false;
    }

    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(src, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(src);
    if(!rgba)
    {
        fprintf(stderr, "ConvertSurfaceFormat failed for %s: %s\n", path, SDL_GetError());
        return false;
    }

    Uint32 *pixels = (Uint32 *)rgba->pixels;
    int srcW = rgba->w;
    int srcH = rgba->h;
    int pitchPixels = rgba->pitch / (int)sizeof(Uint32);

    for(int y = 0; y < TEX_HEIGHT; y++)
    {
        int sy = y * srcH / TEX_HEIGHT;
        for(int x = 0; x < TEX_WIDTH; x++)
        {
            int sx = x * srcW / TEX_WIDTH;
            dst[y * TEX_WIDTH + x] = pixels[sy * pitchPixels + sx];
        }
    }

    SDL_FreeSurface(rgba);
    return true;
}

/**
 * Render UTF-8 text and blit it to a destination surface.
 *
 * \param canvas Destination surface.
 * \param font Font used for text rasterization.
 * \param x Destination X pixel coordinate.
 * \param y Destination Y pixel coordinate.
 * \param text UTF-8 text string to render.
 * \param color Text color.
 * \returns true if text rendering and blit succeeded, false otherwise.
 */
bool assets_draw_text(SDL_Surface *canvas, TTF_Font *font, int x, int y, const char *text, SDL_Color color)
{
    SDL_Surface *txt = TTF_RenderUTF8_Blended(font, text, color);
    if (!txt) return false;

    SDL_Rect dst = { x, y, txt->w, txt->h };
    SDL_BlitSurface(txt, NULL, canvas, &dst);
    SDL_FreeSurface(txt);
    return true;
}

/**
 * Initialize SDL_image PNG support and load all configured wall textures.
 *
 * \param textures Output texture buffer array to allocate and populate.
 * \returns true if all textures were initialized successfully, false otherwise.
 */
bool assets_init_textures(Uint32 *textures[NUM_TEX])
{
    if((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0)
    {
        fprintf(stderr, "IMG_Init failed: %s\n", IMG_GetError());
        return false;
    }

    for(int i = 0; i < NUM_TEX; i++)
    {
        textures[i] = malloc(TEX_WIDTH * TEX_HEIGHT * sizeof(Uint32));
        if(!textures[i])
        {
            fprintf(stderr, "Texture allocation failed at index %d\n", i);
            return false;
        }

        if(!load_texture(textures[i], textureFiles[i]))
        {
            return false;
        }
    }

    return true;
}

/**
 * Free all allocated texture buffers and shut down SDL_image.
 *
 * \param textures Texture buffer array to free.
 */
void assets_free_textures(Uint32 *textures[NUM_TEX])
{
    for(int i = 0; i < NUM_TEX; i++)
    {
        free(textures[i]);
        textures[i] = NULL;
    }

    IMG_Quit();
}

/**
 * Initialize SDL_ttf and open a font file.
 *
 * \param font Output pointer for the opened font handle.
 * \param fontPath Path to font file.
 * \param ptSize Requested point size.
 * \returns true if initialization and font open succeeded, false otherwise.
 */
bool assets_init_font(TTF_Font **font, const char *fontPath, int ptSize)
{
    if (TTF_Init() == -1) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return false;
    }

    *font = TTF_OpenFont(fontPath, ptSize);
    if (!*font) {
        fprintf(stderr, "TTF_OpenFont failed: %s\n", TTF_GetError());
        return false;
    }

    return true;
}

/**
 * Close a font handle and shut down SDL_ttf.
 *
 * \param font Font handle to close.
 */
void assets_free_font(TTF_Font *font)
{
    if (font) {
        TTF_CloseFont(font);
    }
    TTF_Quit();
}
