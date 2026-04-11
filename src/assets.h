#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "config.h"

bool assets_init_textures(Uint32 *textures[NUM_TEX]);
void assets_shutdown_textures(Uint32 *textures[NUM_TEX]);
bool assets_init_font(TTF_Font **font, const char *fontPath, int ptSize);
void assets_shutdown_font(TTF_Font *font);
bool assets_draw_text(SDL_Surface *canvas, TTF_Font *font, int x, int y, const char *text, SDL_Color color);

#endif
