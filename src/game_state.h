#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "config.h"
#include "config_types.h"

typedef struct Sprite {
    double x, y;
    int texture_id;
    double size;
    unsigned int flags;
}Sprite;

typedef struct PlayerState {
    double xPos, yPos;
    double xDir, yDir;
    double xPlane, yPlane;
    double pitch;
}PlayerState;

typedef struct InputState {
    bool keyUp;
    bool keyDown;
    bool keyLeft;
    bool keyRight;
    bool keyFlyUp;
    bool keyFlyDown;
    bool relMouse;
    double dxYaw;
    double dxPitch;
    double mouseSensitivity;
}InputState;

typedef struct TimeState {
    double time;
    double prevTime;
    double frameTime;
    unsigned long long frameCount;
    double totalFrameTime;
    double avgFps;
    double fps;
    double fpsDisplay;
    double avgFpsDisplay;
    double fpsSampleTime;
    unsigned long long fpsSampleFrames;
    double moveSpeedMultiplier;
}TimeState;

typedef struct GameState {
    bool done;
    bool debugMode;
    bool noclip;
    SDL_Window *window;
    SDL_Surface *canvas;
    TTF_Font *font;

    int windowWidth;
    int windowHeight;
    int renderWidth;
    int renderHeight;
    double renderScale;
    double renderScaleCooldownSec;
    bool adaptiveScaleEnabled;
    SDL_Surface *renderSurface;
    Uint32 *buffer;
    Uint32 *textures[NUM_TEX];

    Sprite sprites[MAX_SPRITES];
    int sprite_count;
    double *zbuffer;

    char map_paths[MAX_MAPS][MAX_MAP_PATH_LEN];
    int map_count;
    int current_map_index;
    double camera_z;
    double flySpeed;
    double minCameraZ;
    double maxCameraZ;
    double renderDistance;

    PlayerState player;
    InputState input;
    TimeState timing;
}GameState;

/**
 * Create and initialize a GameState from configuration.
 * 
 * \param cfg Configuration loaded from config file.
 * \return Pointer to new GameState, or NULL on failure.
 */
GameState* game_state_create(GameConfig *cfg);

/**
 * Reseed test sprites for the current map and optionally reset player spawn.
 *
 * \param state GameState to update.
 * \param resetPlayer If true, player is moved to nearest valid empty tile.
 */
void game_state_prepare_test_scene(GameState *state, bool resetPlayer);

/**
 * Load a map reference path (.txt or map.json package reference).
 *
 * If applySpawnAndReset is true, map default spawn is used when present,
 * otherwise player position is reset to a nearby valid empty tile.
 */
bool game_state_load_map_path(GameState *state, const char *path, bool applySpawnAndReset);

/**
 * Destroy and free a GameState.
 * 
 * \param state GameState to free.
 */
void game_state_destroy(GameState *state);

#endif
