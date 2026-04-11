#include <stdlib.h>
#include <stdio.h>
#include <SDL2/SDL.h>

#include "config_loader.h"
#include "engine.h"
#include "game_state.h"

int main(void)
{
	SDL_Init(SDL_INIT_VIDEO);

	GameConfig cfg = {0};
	if (!config_load("config/engine.json", &cfg)) {
		fprintf(stderr, "Failed to load config\n");
		SDL_Quit();
		return 1;
	}

	GameState *state = game_state_create(&cfg);
	if (!state) {
		fprintf(stderr, "Failed to create game state\n");
		config_free(&cfg);
		SDL_Quit();
		return 1;
	}

	engine_run(state);

	game_state_destroy(state);
	config_free(&cfg);
	SDL_Quit();
	return 0;
}
