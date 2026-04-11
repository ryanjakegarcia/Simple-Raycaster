#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "config.h"

/**
 * Initialize and load all wall textures used by the renderer.
 *
 * \param textures Output array that receives allocated texture buffers.
 * \returns true if all textures were loaded successfully, false otherwise.
 */
bool assets_init_textures(Uint32 *textures[NUM_TEX]);

/**
 * Free all texture buffers previously allocated by assets_init_textures.
 *
 * \param textures Texture buffer array to release and null out.
 */
void assets_free_textures(Uint32 *textures[NUM_TEX]);

/**
 * Initialize SDL_ttf and open a font.
 *
 * \param font Output pointer that receives the opened font handle.
 * \param fontPath Path to the font file.
 * \param ptSize Font point size to load.
 * \returns true if the font was initialized and opened, false otherwise.
 */
bool assets_init_font(TTF_Font **font, const char *fontPath, int ptSize);

/**
 * Close a previously opened font and shut down SDL_ttf.
 *
 * \param font Font handle to close.
 */
void assets_free_font(TTF_Font *font);

/**
 * Draw a UTF-8 text string onto an SDL surface.
 *
 * \param canvas Destination surface for the rendered text.
 * \param font Font used for rasterization.
 * \param x Destination X position in pixels.
 * \param y Destination Y position in pixels.
 * \param text UTF-8 string to render.
 * \param color Text color.
 * \returns true if the text was rendered and blitted, false otherwise.
 */
bool assets_draw_text(SDL_Surface *canvas, TTF_Font *font, int x, int y, const char *text, SDL_Color color);

#endif
