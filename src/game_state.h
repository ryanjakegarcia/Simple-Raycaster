#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <stdbool.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "config.h"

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

    PlayerState player;
    InputState input;
    TimeState timing;
}GameState;

#endif
