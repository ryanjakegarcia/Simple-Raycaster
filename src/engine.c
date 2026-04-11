#include "engine.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "render.h"
#include "world.h"

static void cycle_map(GameState *state, int direction)
{
	if (!state || state->map_count <= 0) {
		return;
	}

	int next = state->current_map_index + direction;
	if (next < 0) {
		next = state->map_count - 1;
	}
	if (next >= state->map_count) {
		next = 0;
	}

	if (game_state_load_map_path(state, state->map_paths[next], true)) {
		state->current_map_index = next;
		fprintf(stderr, "loaded map: %s\n", state->map_paths[next]);
	} else {
		fprintf(stderr, "failed to load map: %s\n", state->map_paths[next]);
	}
}

static void handle_events(GameState *state)
{
	state->input.dxYaw = 0.0;
	state->input.dxPitch = 0.0;
	SDL_Event event;
	while(SDL_PollEvent(&event))
	{
		switch(event.type)
		{
			case SDL_QUIT:
				state->done = true;
				break;
			case SDL_KEYDOWN:
				switch(event.key.keysym.sym)
				{
					case SDLK_UP:     state->input.keyUp = true; break;
					case SDLK_w:      state->input.keyUp = true; break;
					case SDLK_DOWN:   state->input.keyDown = true; break;
					case SDLK_s:      state->input.keyDown = true; break;
					case SDLK_a:      state->input.keyLeft = true; break;
					case SDLK_LEFT:   state->input.keyLeft = true; break;
					case SDLK_d:      state->input.keyRight = true; break;
					case SDLK_RIGHT:  state->input.keyRight = true; break;
					case SDLK_SPACE:  state->input.keyFlyUp = true; break;
					case SDLK_LSHIFT: state->input.keyFlyDown = true; break;
					case SDLK_RSHIFT: state->input.keyFlyDown = true; break;
					case SDLK_n:      state->noclip = !state->noclip; break;
					case SDLK_LEFTBRACKET: cycle_map(state, -1); break;
					case SDLK_RIGHTBRACKET: cycle_map(state, 1); break;
					case SDLK_ESCAPE: state->done = true; break;
					case SDLK_BACKQUOTE: state->debugMode = !state->debugMode; break;
					case SDLK_TAB:
						state->input.relMouse = !state->input.relMouse;
						SDL_SetRelativeMouseMode(state->input.relMouse);
						SDL_SetWindowGrab(state->window, state->input.relMouse);
						break;
				}
				break;
			case SDL_KEYUP:
				switch(event.key.keysym.sym)
				{
					case SDLK_UP:   state->input.keyUp = false; break;
					case SDLK_w:    state->input.keyUp = false; break;
					case SDLK_DOWN: state->input.keyDown = false; break;
					case SDLK_s:    state->input.keyDown = false; break;
					case SDLK_a:    state->input.keyLeft = false; break;
					case SDLK_LEFT: state->input.keyLeft = false; break;
					case SDLK_d:    state->input.keyRight = false; break;
					case SDLK_RIGHT: state->input.keyRight = false; break;
					case SDLK_SPACE:  state->input.keyFlyUp = false; break;
					case SDLK_LSHIFT: state->input.keyFlyDown = false; break;
					case SDLK_RSHIFT: state->input.keyFlyDown = false; break;
				}
				break;
			case SDL_MOUSEMOTION:
				state->input.dxYaw += event.motion.xrel * state->input.mouseSensitivity;
				state->input.dxPitch += event.motion.yrel * state->input.mouseSensitivity;
				break;
			case SDL_MOUSEWHEEL:
				state->renderDistance += (double)event.wheel.y * 1.0;
				if (state->renderDistance < 4.0) state->renderDistance = 4.0;
				if (state->renderDistance > 64.0) state->renderDistance = 64.0;
				break;
			case SDL_WINDOWEVENT:
				switch(event.window.event)
				{
					case SDL_WINDOWEVENT_SIZE_CHANGED: {
                        int newWindowHeight, newWindowWidth;
						SDL_GetWindowSize(state->window, &newWindowWidth, &newWindowHeight);
						SDL_Surface *newCanvas = SDL_GetWindowSurface(state->window);
                        Uint32 *newBuffer = malloc((size_t)newWindowHeight * (size_t)newWindowWidth * sizeof(*newBuffer));
                        double *newZBuffer = malloc((size_t)newWindowWidth * sizeof(*newZBuffer));
                        if (!newBuffer || !newZBuffer) {
                            free(newBuffer);
                            free(newZBuffer);
                            state->done = true;
                            break;
                        }
						free(state->buffer);
                        free(state->zbuffer);
						state->buffer       = newBuffer;
                        state->zbuffer      = newZBuffer;
                        state->canvas       = newCanvas;
                        state->windowHeight = newWindowHeight;
                        state->windowWidth  = newWindowWidth;
                    }
						break;
				}
				break;
		}
	}

}

static void update_timing(GameState *state)
{
	state->timing.prevTime = state->timing.time;
	state->timing.time = SDL_GetTicks64();
	state->timing.frameTime = (state->timing.time - state->timing.prevTime) / 1000.0;
	state->timing.fps = (state->timing.frameTime > 0.0) ? (1.0 / state->timing.frameTime) : 0.0;
	state->timing.frameCount += 1;
	state->timing.totalFrameTime += state->timing.frameTime;
	if(state->timing.totalFrameTime > 0.0)
	{
		state->timing.avgFps = state->timing.frameCount / state->timing.totalFrameTime;
	}
}

static void update_player(GameState *state)
{
	double moveSpeed = state->timing.frameTime * state->timing.moveSpeedMultiplier;

	if(state->input.keyUp)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos + state->player.xDir * moveSpeed), (int)state->player.yPos))
			state->player.xPos += state->player.xDir * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos + state->player.yDir * moveSpeed)))
			state->player.yPos += state->player.yDir * moveSpeed;
	}

	if(state->input.keyDown)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos - state->player.xDir * moveSpeed), (int)state->player.yPos))
			state->player.xPos -= state->player.xDir * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos - state->player.yDir * moveSpeed)))
			state->player.yPos -= state->player.yDir * moveSpeed;
	}

	if(state->input.keyLeft)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos - state->player.xPlane * moveSpeed), (int)state->player.yPos))
			state->player.xPos -= state->player.xPlane * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos - state->player.yPlane * moveSpeed)))
			state->player.yPos -= state->player.yPlane * moveSpeed;
	}

	if(state->input.keyRight)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos + state->player.xPlane * moveSpeed), (int)state->player.yPos))
			state->player.xPos += state->player.xPlane * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos + state->player.yPlane * moveSpeed)))
			state->player.yPos += state->player.yPlane * moveSpeed;
	}

	if(state->input.dxYaw != 0.0)
	{
		double prevXDir = state->player.xDir;
		state->player.xDir = state->player.xDir * cos(state->input.dxYaw) - state->player.yDir * sin(state->input.dxYaw);
		state->player.yDir = prevXDir * sin(state->input.dxYaw) + state->player.yDir * cos(state->input.dxYaw);

		double prevXPlane = state->player.xPlane;
		state->player.xPlane = state->player.xPlane * cos(state->input.dxYaw) - state->player.yPlane * sin(state->input.dxYaw);
		state->player.yPlane = prevXPlane * sin(state->input.dxYaw) + state->player.yPlane * cos(state->input.dxYaw);
	}

	if(state->input.dxPitch != 0.0)
	{
		state->player.pitch += state->input.dxPitch;
	}

	if (state->noclip) {
		double flyStep = state->timing.frameTime * state->flySpeed;
		double floorMin = (state->minCameraZ < 0.0) ? 0.0 : state->minCameraZ;
		if (state->input.keyFlyUp) {
			state->camera_z += flyStep;
		}
		if (state->input.keyFlyDown) {
			state->camera_z -= flyStep;
		}
		if (state->camera_z < floorMin) state->camera_z = floorMin;
		if (state->camera_z > state->maxCameraZ) state->camera_z = state->maxCameraZ;
	}
}

static void render_frame(GameState *state, bool *textRenderErrorLogged)
{
	render_floor_ceiling(
		state->buffer,
		state->windowWidth,
		state->windowHeight,
		state->player.xPos,
		state->player.yPos,
		state->player.xDir,
		state->player.yDir,
		state->player.xPlane,
		state->player.yPlane,
		state->camera_z,
		state->player.pitch,
		state->renderDistance,
		state->textures
	);

	render_walls(
		state->buffer,
		state->windowWidth,
		state->windowHeight,
		state->player.xPos,
		state->player.yPos,
		state->player.xDir,
		state->player.yDir,
		state->player.xPlane,
		state->player.yPlane,
		state->camera_z,
		state->player.pitch,
		state->renderDistance,
		state->textures,
		state->zbuffer
	);

	render_sprites(
		state->buffer,
		state->windowWidth,
		state->windowHeight,
		state->player.xPos,
		state->player.yPos,
		state->player.xDir,
		state->player.yDir,
		state->player.xPlane,
		state->player.yPlane,
		state->camera_z,
		state->player.pitch,
		state->renderDistance,
		state->sprites,
		state->sprite_count,
		state->textures,
		state->zbuffer
	);

	char fpsText[64];
	char avgFpsText[64];
	snprintf(fpsText, sizeof(fpsText), "FPS: %.2f", state->timing.fps);
	snprintf(avgFpsText, sizeof(avgFpsText), "AVG FPS: %.2f", state->timing.avgFps);

	blit_composite_buffer(state->canvas, state->buffer, state->windowWidth, state->windowHeight);

	SDL_Color white = {255, 255, 255, 255};
	bool textOk = true;
	textOk = assets_draw_text(state->canvas, state->font, 12, 12, fpsText, white) && textOk;
	textOk = assets_draw_text(state->canvas, state->font, 12, 12 + TTF_FontLineSkip(state->font), avgFpsText, white) && textOk;
	if(!textOk && !*textRenderErrorLogged)
	{
		fprintf(stderr, "assets_draw_text failed; text overlay may be missing\n");
		*textRenderErrorLogged = true;
	}

	if(state->debugMode)
	{
		int debugY = 12 + TTF_FontLineSkip(state->font) * 2;
		char posText[64];
		char dirText[64];
		char yawText[64];
		char pitchText[64];
		char cellText[64];
		char frameTimeText[64];
		char mapText[320];
		char noclipText[32];
		char cameraZText[64];
		char renderDistText[64];
		snprintf(posText, sizeof(posText), "Pos: (%.1f, %.1f)", state->player.xPos, state->player.yPos);
		snprintf(dirText, sizeof(dirText), "Dir: (%.2f, %.2f)", state->player.xDir, state->player.yDir);
		snprintf(yawText, sizeof(yawText), "Yaw: %.1f deg", atan2(state->player.yDir, state->player.xDir) * 57.29577951308232);
		snprintf(pitchText, sizeof(pitchText), "Pitch: %.3f", state->player.pitch);
		snprintf(cellText, sizeof(cellText), "Cell: [%d, %d]", (int)state->player.xPos, (int)state->player.yPos);
		snprintf(frameTimeText, sizeof(frameTimeText), "Frame: %.1f ms", state->timing.frameTime * 1000.0);
		snprintf(noclipText, sizeof(noclipText), "Noclip: %s", state->noclip ? "ON" : "OFF");
		snprintf(cameraZText, sizeof(cameraZText), "CamZ: %.2f", state->camera_z);
		snprintf(renderDistText, sizeof(renderDistText), "Render Dist: %.1f", state->renderDistance);
		if (state->map_count > 0 && state->current_map_index >= 0 && state->current_map_index < state->map_count) {
			snprintf(
				mapText,
				sizeof(mapText),
				"Map: %s (%d/%d)",
				state->map_paths[state->current_map_index],
				state->current_map_index + 1,
				state->map_count
			);
		} else {
			snprintf(mapText, sizeof(mapText), "Map: (none)");
		}
		int timingY = 12 + TTF_FontLineSkip(state->font) * 8;
		assets_draw_text(state->canvas, state->font, 12, debugY, posText, white);
		assets_draw_text(state->canvas, state->font, 12, debugY + TTF_FontLineSkip(state->font), dirText, white);
		assets_draw_text(state->canvas, state->font, 12, debugY + TTF_FontLineSkip(state->font) * 2, yawText, white);
		assets_draw_text(state->canvas, state->font, 12, debugY + TTF_FontLineSkip(state->font) * 3, pitchText, white);
		assets_draw_text(state->canvas, state->font, 12, debugY + TTF_FontLineSkip(state->font) * 4, cellText, white);
		assets_draw_text(state->canvas, state->font, 12, debugY + TTF_FontLineSkip(state->font) * 5, renderDistText, white);
		assets_draw_text(state->canvas, state->font, 12, timingY, frameTimeText, white);
		assets_draw_text(state->canvas, state->font, 12, timingY + TTF_FontLineSkip(state->font), noclipText, white);
		assets_draw_text(state->canvas, state->font, 12, timingY + TTF_FontLineSkip(state->font) * 2, cameraZText, white);
		assets_draw_text(state->canvas, state->font, 12, timingY + TTF_FontLineSkip(state->font) * 3, mapText, white);
	}

	SDL_UpdateWindowSurface(state->window);
	memset(state->buffer, 0, (size_t)state->windowHeight * (size_t)state->windowWidth * sizeof(*state->buffer));
}

void engine_run(GameState *state)
{
	bool textRenderErrorLogged = false;
	SDL_SetRelativeMouseMode(state->input.relMouse);

	while(!state->done)
	{
		handle_events(state);
        if(state->done) break;
		update_timing(state);
		render_frame(state, &textRenderErrorLogged);
		update_player(state);
	}
}
