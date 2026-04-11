#ifndef ENGINE_H
#define ENGINE_H

#include "game_state.h"

/**
 * Run the main game loop until exit.
 *
 * \param state Engine/game runtime state.
 */
void engine_run(GameState *state);

#endif
