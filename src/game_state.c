#include "game_state.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "assets.h"
#include "world.h"

GameState* game_state_create(GameConfig *cfg)
{
	if (!cfg) return NULL;

	GameState *state = malloc(sizeof(GameState));
	if (!state) return NULL;

	memset(state, 0, sizeof(GameState));

	state->window = SDL_CreateWindow(
		cfg->window.title,
		SDL_WINDOWPOS_CENTERED_DISPLAY(0),
		SDL_WINDOWPOS_CENTERED_DISPLAY(0),
		cfg->window.width,
		cfg->window.height,
		SDL_WINDOW_RESIZABLE
	);

	if (!state->window) {
		free(state);
		return NULL;
	}

	if (!assets_init_font(&state->font, cfg->assets.font_path, cfg->assets.font_size)) {
		SDL_DestroyWindow(state->window);
		free(state);
		return NULL;
	}

	SDL_ShowWindow(state->window);
	SDL_MaximizeWindow(state->window);
	state->canvas = SDL_GetWindowSurface(state->window);

	SDL_GetWindowSize(state->window, &state->windowWidth, &state->windowHeight);

	state->buffer = malloc((size_t)state->windowHeight * (size_t)state->windowWidth * sizeof(*state->buffer));
	if (!state->buffer) {
		assets_free_font(state->font);
		SDL_DestroyWindow(state->window);
		free(state);
		return NULL;
	}

	state->player.xPos = cfg->player.start_x;
	state->player.yPos = cfg->player.start_y;
	state->player.xDir = cfg->player.start_dir_x;
	state->player.yDir = cfg->player.start_dir_y;
	state->player.xPlane = cfg->player.plane_x;
	state->player.yPlane = cfg->player.plane_y;

	state->input.relMouse = true;
	state->input.mouseSensitivity = cfg->input.mouse_sensitivity;

	state->timing.moveSpeedMultiplier = cfg->gameplay.move_speed_multiplier;

	if (!assets_init_textures(state->textures)) {
		free(state->buffer);
		assets_free_font(state->font);
		SDL_DestroyWindow(state->window);
		free(state);
		return NULL;
	}

    state->zbuffer = malloc((size_t)state->windowWidth * sizeof(*state->zbuffer));
    if(!state->zbuffer) 
    {
        assets_free_textures(state->textures);
        free(state->buffer);
        assets_free_font(state->font);
        SDL_DestroyWindow(state->window);
        free(state);
        return NULL;
    }

	WorldTile emptyTiles[MAX_SPRITES];
	int emptyCount = world_get_empty_tiles(emptyTiles, MAX_SPRITES);
	state->sprite_count = (emptyCount >= 2) ? 2 : emptyCount;
	for (int i = 0; i < state->sprite_count; i++) {
		int tileIndex = (16 + i * 11) % emptyCount;
		state->sprites[i].x = (double)emptyTiles[tileIndex].x + 0.5;
		state->sprites[i].y = (double)emptyTiles[tileIndex].y + 0.5;
		state->sprites[i].texture_id = i % NUM_TEX;
		state->sprites[i].size = 1.0;
		state->sprites[i].flags = SPRITE_VISIBLE;
	}

	if (state->sprite_count > 0) {
		double spawnX = state->sprites[0].x - 1.0;
		double spawnY = state->sprites[0].y;
		if (world_is_blocking((int)spawnX, (int)spawnY)) {
			spawnX = state->sprites[0].x + 1.0;
		}
		state->player.xPos = spawnX;
		state->player.yPos = spawnY;
		state->player.xDir = 1.0;
		state->player.yDir = 0.0;
		state->player.xPlane = 0.0;
		state->player.yPlane = 0.66;
	}

	return state;
}

void game_state_destroy(GameState *state)
{
	if (!state) return;

	free(state->buffer);
    free(state->zbuffer);
	assets_free_textures(state->textures);
	SDL_DestroyWindow(state->window);
	assets_free_font(state->font);
	free(state);
}
