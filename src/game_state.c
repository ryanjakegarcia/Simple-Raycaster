#include "game_state.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "assets.h"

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

	return state;
}

void game_state_destroy(GameState *state)
{
	if (!state) return;

	free(state->buffer);
	assets_free_textures(state->textures);
	SDL_DestroyWindow(state->window);
	assets_free_font(state->font);
	free(state);
}
