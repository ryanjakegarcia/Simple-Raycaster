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
}PlayerState;

typedef struct InputState {
    bool keyUp;
    bool keyDown;
    bool keyLeft;
    bool keyRight;
    bool relMouse;
    double dxYaw;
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
    double moveSpeedMultiplier;
}TimeState;

typedef struct GameState {
    bool done;
    bool debugMode;
    SDL_Window *window;
    SDL_Surface *canvas;
    TTF_Font *font;

    int windowWidth;
    int windowHeight;
    Uint32 *buffer;
    Uint32 *textures[NUM_TEX];

    Sprite sprites[MAX_SPRITES];
    int sprite_count;
    double *zbuffer;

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
 * Destroy and free a GameState.
 * 
 * \param state GameState to free.
 */
void game_state_destroy(GameState *state);

#endif
