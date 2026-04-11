#include <stdlib.h>
#include <SDL2/SDL.h>

#include "assets.h"
#include "config.h"
#include "engine.h"
#include "game_state.h"

int main(void)
{
	SDL_Init(SDL_INIT_VIDEO);

	GameState state = {0};

	state.window = SDL_CreateWindow(
		"Raycaster",
		SDL_WINDOWPOS_CENTERED_DISPLAY(0),
		SDL_WINDOWPOS_CENTERED_DISPLAY(0),
		SCREEN_WIDTH,
		SCREEN_HEIGHT,
		SDL_WINDOW_RESIZABLE
	);

	if (!assets_init_font(&state.font, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18)) {
		return 1;
	}

	SDL_ShowWindow(state.window);
	SDL_MaximizeWindow(state.window);
	state.canvas = SDL_GetWindowSurface(state.window);

	SDL_GetWindowSize(state.window, &state.windowWidth, &state.windowHeight);

	state.buffer = malloc((size_t)state.windowHeight * (size_t)state.windowWidth * sizeof(*state.buffer));
	if(!state.buffer)
	{
		assets_free_font(state.font);
		SDL_DestroyWindow(state.window);
		SDL_Quit();
		return 1;
	}

	state.player.xPos = 22.0;
	state.player.yPos = 12.0;
	state.player.xDir = -1.0;
	state.player.yDir = 0.0;
	state.player.xPlane = 0.0;
	state.player.yPlane = 0.66;

	state.input.relMouse = true;
	state.input.mouseSensitivity = 0.002;

	if(!assets_init_textures(state.textures))
	{
		free(state.buffer);
		assets_free_font(state.font);
		SDL_DestroyWindow(state.window);
		SDL_Quit();
		return 1;
	}

	engine_run(&state);

	free(state.buffer);
	assets_free_textures(state.textures);
	SDL_DestroyWindow(state.window);
	assets_free_font(state.font);
	SDL_Quit();
	return 0;
}
