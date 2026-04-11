#include "game_state.h"

#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "assets.h"
#include "world.h"

static int nearest_empty_tile(
	const WorldTile *tiles,
	int count,
	double x,
	double y,
	int skipA,
	int skipB
)
{
	int best = -1;
	double bestDist = 0.0;

	for (int i = 0; i < count; i++) {
		if (i == skipA || i == skipB) {
			continue;
		}
		double dx = (double)tiles[i].x + 0.5 - x;
		double dy = (double)tiles[i].y + 0.5 - y;
		double d2 = dx * dx + dy * dy;
		if (best < 0 || d2 < bestDist) {
			best = i;
			bestDist = d2;
		}
	}

	return best;
}

void game_state_prepare_test_scene(GameState *state, bool resetPlayer)
{
	if (!state) {
		return;
	}

	WorldTile emptyTiles[MAP_WIDTH * MAP_HEIGHT];
	int emptyCount = world_get_empty_tiles(emptyTiles, MAP_WIDTH * MAP_HEIGHT);
	if (emptyCount <= 0) {
		state->sprite_count = 0;
		return;
	}

	int spawnIndex = nearest_empty_tile(
		emptyTiles,
		emptyCount,
		state->player.xPos,
		state->player.yPos,
		-1,
		-1
	);
	if (spawnIndex < 0) {
		state->sprite_count = 0;
		return;
	}

	if (resetPlayer) {
		state->player.xPos = (double)emptyTiles[spawnIndex].x + 0.5;
		state->player.yPos = (double)emptyTiles[spawnIndex].y + 0.5;
	}

	int s0 = nearest_empty_tile(
		emptyTiles,
		emptyCount,
		state->player.xPos,
		state->player.yPos,
		spawnIndex,
		-1
	);
	int s1 = nearest_empty_tile(
		emptyTiles,
		emptyCount,
		state->player.xPos,
		state->player.yPos,
		spawnIndex,
		s0
	);

	state->sprite_count = 0;
	if (s0 >= 0) {
		state->sprites[state->sprite_count].x = (double)emptyTiles[s0].x + 0.5;
		state->sprites[state->sprite_count].y = (double)emptyTiles[s0].y + 0.5;
		state->sprites[state->sprite_count].texture_id = 0;
		state->sprites[state->sprite_count].size = 1.0;
		state->sprites[state->sprite_count].flags = SPRITE_VISIBLE;
		state->sprite_count += 1;
	}
	if (s1 >= 0) {
		state->sprites[state->sprite_count].x = (double)emptyTiles[s1].x + 0.5;
		state->sprites[state->sprite_count].y = (double)emptyTiles[s1].y + 0.5;
		state->sprites[state->sprite_count].texture_id = 1 % NUM_TEX;
		state->sprites[state->sprite_count].size = 1.0;
		state->sprites[state->sprite_count].flags = SPRITE_VISIBLE;
		state->sprite_count += 1;
	}
}

static void discover_maps(GameState *state)
{
	DIR *dir = opendir("maps");
	if (!dir) {
		return;
	}

	struct dirent *ent;
	while ((ent = readdir(dir)) != NULL) {
		if (ent->d_name[0] == '.') {
			continue;
		}

		size_t len = strlen(ent->d_name);
		if (len < 4 || strcmp(ent->d_name + len - 4, ".txt") != 0) {
			continue;
		}

		if (state->map_count >= MAX_MAPS) {
			break;
		}

		if (len + 5 > MAX_MAP_PATH_LEN) {
			continue;
		}

		char *dst = state->map_paths[state->map_count];
		memcpy(dst, "maps/", 5);
		memcpy(dst + 5, ent->d_name, len + 1);
		state->map_count += 1;
	}

	for (int i = 0; i < state->map_count - 1; i++) {
		for (int j = i + 1; j < state->map_count; j++) {
			if (strcmp(state->map_paths[i], state->map_paths[j]) > 0) {
				char tmp[MAX_MAP_PATH_LEN];
				memcpy(tmp, state->map_paths[i], MAX_MAP_PATH_LEN);
				memcpy(state->map_paths[i], state->map_paths[j], MAX_MAP_PATH_LEN);
				memcpy(state->map_paths[j], tmp, MAX_MAP_PATH_LEN);
			}
		}
	}

	closedir(dir);
}

GameState* game_state_create(GameConfig *cfg)
{
	if (!cfg) return NULL;

	GameState *state = malloc(sizeof(GameState));
	if (!state) return NULL;

	memset(state, 0, sizeof(GameState));
	state->current_map_index = 0;
	discover_maps(state);

	if (cfg->map_path && cfg->map_path[0] != '\0') {
		if (!world_load_map(cfg->map_path)) {
			fprintf(stderr, "warning: failed to load map '%s', using built-in map\n", cfg->map_path);
		}

		for (int i = 0; i < state->map_count; i++) {
			if (strcmp(state->map_paths[i], cfg->map_path) == 0) {
				state->current_map_index = i;
				break;
			}
		}
	}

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
	state->flySpeed = (cfg->gameplay.fly_speed > 0.0) ? cfg->gameplay.fly_speed : 2.0;
	state->minCameraZ = cfg->gameplay.min_camera_z;
	state->maxCameraZ = cfg->gameplay.max_camera_z;
	if (state->maxCameraZ <= state->minCameraZ) {
		state->minCameraZ = -0.75;
		state->maxCameraZ = 0.75;
	}
	state->camera_z = cfg->player.start_z;
	if (state->camera_z < state->minCameraZ) state->camera_z = state->minCameraZ;
	if (state->camera_z > state->maxCameraZ) state->camera_z = state->maxCameraZ;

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

	game_state_prepare_test_scene(state, false);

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
