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

static void reset_player_to_nearest_empty_tile(GameState *state)
{
	WorldTile emptyTiles[MAP_WIDTH * MAP_HEIGHT];
	int emptyCount = world_get_empty_tiles(emptyTiles, MAP_WIDTH * MAP_HEIGHT);
	if (emptyCount <= 0) {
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
		return;
	}

	state->player.xPos = (double)emptyTiles[spawnIndex].x + 0.5;
	state->player.yPos = (double)emptyTiles[spawnIndex].y + 0.5;
}

static void update_camera_max_from_world(GameState *state)
{
	int maxWallHeight = world_get_max_wall_height();
	if (maxWallHeight < 1) {
		maxWallHeight = 1;
	}

	/* camera_z offsets eye height (eyeZ = 0.5 + camera_z), so cap by map ceiling */
	state->maxCameraZ = (double)maxWallHeight - 0.5;
	if (state->maxCameraZ < state->minCameraZ) {
		state->maxCameraZ = state->minCameraZ;
	}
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

bool game_state_load_map_path(GameState *state, const char *path, bool applySpawnAndReset)
{
	if (!state || !path || path[0] == '\0') {
		return false;
	}

	double spawnX = 0.0;
	double spawnY = 0.0;
	double spawnZ = 0.0;
	bool hasSpawn = false;
	if (!world_load_map_reference(path, &spawnX, &spawnY, &spawnZ, &hasSpawn)) {
		return false;
	}

	update_camera_max_from_world(state);
	if (state->camera_z > state->maxCameraZ) state->camera_z = state->maxCameraZ;

	if (applySpawnAndReset && hasSpawn) {
		state->player.xPos = spawnX;
		state->player.yPos = spawnY;
		double floorMin = (state->minCameraZ < 0.0) ? 0.0 : state->minCameraZ;
		if (spawnZ < floorMin) spawnZ = floorMin;
		if (spawnZ > state->maxCameraZ) spawnZ = state->maxCameraZ;
		state->camera_z = spawnZ;
	} else if (applySpawnAndReset) {
		reset_player_to_nearest_empty_tile(state);
	}

	if (applySpawnAndReset) {
		WorldSpriteEntity mapSprites[MAX_SPRITES];
		int mapSpriteCount = world_load_map_sprite_entities(path, mapSprites, MAX_SPRITES);
		if (mapSpriteCount > 0) {
			state->sprite_count = mapSpriteCount;
			for (int i = 0; i < mapSpriteCount; i++) {
				state->sprites[i].x = mapSprites[i].x;
				state->sprites[i].y = mapSprites[i].y;
				state->sprites[i].texture_id = mapSprites[i].texture_id;
				state->sprites[i].size = mapSprites[i].size;
				state->sprites[i].flags = mapSprites[i].flags;
			}
		} else {
			game_state_prepare_test_scene(state, false);
		}
	}

	return true;
}

static bool add_map_path(GameState *state, const char *path)
{
	if (state->map_count >= MAX_MAPS) {
		return false;
	}

	size_t len = strlen(path);
	if (len + 1 > MAX_MAP_PATH_LEN) {
		return false;
	}

	memcpy(state->map_paths[state->map_count], path, len + 1);
	state->map_count += 1;
	return true;
}

static void discover_maps(GameState *state)
{
	DIR *dir = opendir("maps");
	if (!dir) {
		return;
	}

	state->map_count = 0;
	bool foundPackages = false;

	struct dirent *ent;
	while ((ent = readdir(dir)) != NULL) {
		if (ent->d_name[0] == '.') {
			continue;
		}

		char dirPath[MAX_MAP_PATH_LEN];
		if (snprintf(dirPath, sizeof(dirPath), "maps/%s", ent->d_name) >= (int)sizeof(dirPath)) {
			continue;
		}

		DIR *sub = opendir(dirPath);
		if (!sub) {
			continue;
		}
		closedir(sub);

		char manifestPath[MAX_MAP_PATH_LEN];
		if (snprintf(manifestPath, sizeof(manifestPath), "%s/map.json", dirPath) >= (int)sizeof(manifestPath)) {
			continue;
		}

		FILE *f = fopen(manifestPath, "r");
		if (!f) {
			continue;
		}
		fclose(f);

		if (!add_map_path(state, manifestPath)) {
			break;
		}
		foundPackages = true;
	}

	closedir(dir);

	if (!foundPackages) {
		dir = opendir("maps");
		if (!dir) {
			return;
		}

		while ((ent = readdir(dir)) != NULL) {
			if (ent->d_name[0] == '.') {
				continue;
			}

			size_t len = strlen(ent->d_name);
			if (len < 4 || strcmp(ent->d_name + len - 4, ".txt") != 0) {
				continue;
			}

			char legacyPath[MAX_MAP_PATH_LEN];
			if (snprintf(legacyPath, sizeof(legacyPath), "maps/%s", ent->d_name) >= (int)sizeof(legacyPath)) {
				continue;
			}

			if (!add_map_path(state, legacyPath)) {
				break;
			}
		}
		closedir(dir);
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
}

GameState* game_state_create(GameConfig *cfg)
{
	if (!cfg) return NULL;

	GameState *state = malloc(sizeof(GameState));
	if (!state) return NULL;

	memset(state, 0, sizeof(GameState));
	state->current_map_index = 0;
	state->player.xPos = cfg->player.start_x;
	state->player.yPos = cfg->player.start_y;
	state->player.xDir = cfg->player.start_dir_x;
	state->player.yDir = cfg->player.start_dir_y;
	state->player.xPlane = cfg->player.plane_x;
	state->player.yPlane = cfg->player.plane_y;
	state->camera_z = cfg->player.start_z;
	state->player.pitch = 0.0;
	state->flySpeed = (cfg->gameplay.fly_speed > 0.0) ? cfg->gameplay.fly_speed : 2.0;
	state->minCameraZ = cfg->gameplay.min_camera_z;
	state->maxCameraZ = 0.75;
	state->renderDistance = (cfg->gameplay.render_distance > 0.0) ? cfg->gameplay.render_distance : 12.0;
	if (state->renderDistance < 4.0) state->renderDistance = 4.0;
	if (state->renderDistance > 64.0) state->renderDistance = 64.0;
	if (state->maxCameraZ <= state->minCameraZ) {
		state->minCameraZ = 0.0;
		state->maxCameraZ = 0.75;
	}
	if (state->minCameraZ < 0.0) state->minCameraZ = 0.0;
	update_camera_max_from_world(state);
	if (state->camera_z < state->minCameraZ) state->camera_z = state->minCameraZ;
	if (state->camera_z > state->maxCameraZ) state->camera_z = state->maxCameraZ;

	discover_maps(state);

	if (cfg->map_path && cfg->map_path[0] != '\0') {
		if (!game_state_load_map_path(state, cfg->map_path, true)) {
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
	state->renderScale = 1.0;
	state->adaptiveScaleEnabled = true;
	state->renderScaleCooldownSec = 0.0;
	state->renderWidth = state->windowWidth;
	state->renderHeight = state->windowHeight;

	state->buffer = malloc((size_t)state->renderHeight * (size_t)state->renderWidth * sizeof(*state->buffer));
	if (!state->buffer) {
		assets_free_font(state->font);
		SDL_DestroyWindow(state->window);
		free(state);
		return NULL;
	}

	state->renderSurface = SDL_CreateRGBSurfaceWithFormatFrom(
		state->buffer,
		state->renderWidth,
		state->renderHeight,
		32,
		state->renderWidth * (int)sizeof(*state->buffer),
		SDL_PIXELFORMAT_ARGB8888
	);
	if (!state->renderSurface) {
		free(state->buffer);
		assets_free_font(state->font);
		SDL_DestroyWindow(state->window);
		free(state);
		return NULL;
	}
	SDL_SetSurfaceBlendMode(state->renderSurface, SDL_BLENDMODE_NONE);

	state->input.relMouse = true;
	state->input.mouseSensitivity = cfg->input.mouse_sensitivity;

	state->timing.moveSpeedMultiplier = cfg->gameplay.move_speed_multiplier;

	if (!assets_init_textures(state->textures)) {
		SDL_FreeSurface(state->renderSurface);
		free(state->buffer);
		assets_free_font(state->font);
		SDL_DestroyWindow(state->window);
		free(state);
		return NULL;
	}

    state->zbuffer = malloc((size_t)state->renderWidth * sizeof(*state->zbuffer));
    if(!state->zbuffer) 
    {
        assets_free_textures(state->textures);
        SDL_FreeSurface(state->renderSurface);
        free(state->buffer);
        assets_free_font(state->font);
        SDL_DestroyWindow(state->window);
        free(state);
        return NULL;
    }

	if (state->sprite_count == 0) {
		game_state_prepare_test_scene(state, false);
	}

	return state;
}

void game_state_destroy(GameState *state)
{
	if (!state) return;

	if (state->renderSurface) {
		SDL_FreeSurface(state->renderSurface);
	}
	free(state->buffer);
    free(state->zbuffer);
	assets_free_textures(state->textures);
	SDL_DestroyWindow(state->window);
	assets_free_font(state->font);
	free(state);
}
