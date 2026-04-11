#ifndef RENDER_H
#define RENDER_H

#include <SDL2/SDL.h>
#include "config.h"
#include "game_state.h"

/**
 * Raycast wall geometry into the software pixel buffer.
 *
 * \param buffer Output pixel buffer in row-major order.
 * \param windowWidth Current render width in pixels.
 * \param windowHeight Current render height in pixels.
 * \param xPos Player/camera world X position.
 * \param yPos Player/camera world Y position.
 * \param xDir Camera direction X.
 * \param yDir Camera direction Y.
 * \param xPlane Camera plane X.
 * \param yPlane Camera plane Y.
 * \param textures Texture table indexed by world tile id minus one.
 * \param zbuffer Per-column wall depth buffer written for later sprite occlusion.
 */
void render_walls(
	Uint32 *buffer,
	int windowWidth,
	int windowHeight,
	double xPos,
	double yPos,
	double xDir,
	double yDir,
	double xPlane,
	double yPlane,
	double cameraZ,
	double pitch,
	double renderDistance,
	Uint32 *textures[NUM_TEX],
	double *zbuffer
);

/**
 * Render textured floor and ceiling using scanline floor casting.
 *
 * \param buffer Output pixel buffer in row-major order.
 * \param windowWidth Current render width in pixels.
 * \param windowHeight Current render height in pixels.
 * \param xPos Player/camera world X position.
 * \param yPos Player/camera world Y position.
 * \param xDir Camera direction X.
 * \param yDir Camera direction Y.
 * \param xPlane Camera plane X.
 * \param yPlane Camera plane Y.
 * \param cameraZ Camera height offset used for vertical projection shift.
 * \param textures Texture table.
 */
void render_floor_ceiling(
	Uint32 *buffer,
	int windowWidth,
	int windowHeight,
	double xPos,
	double yPos,
	double xDir,
	double yDir,
	double xPlane,
	double yPlane,
	double cameraZ,
	double pitch,
	double renderDistance,
	Uint32 *textures[NUM_TEX]
);

/**
 * Blit the software pixel buffer onto the SDL surface.
 *
 * This function performs only buffer-to-surface copy work. Overlay drawing,
 * window presentation, and buffer clearing are caller responsibilities.
 *
 * \param canvas Destination SDL surface.
 * \param buffer Source pixel buffer in row-major order.
 * \param windowWidth Current render width in pixels.
 * \param windowHeight Current render height in pixels.
 */
void blit_composite_buffer(
	SDL_Surface *canvas,
	Uint32 *buffer,
	int windowWidth,
	int windowHeight
);

/**
 * Render billboard sprites using zbuffer wall-depth occlusion.
 *
 * \/param buffer Output pixel buffer in row-major order.
 * \/param windowWidth Current render width in pixels.
 * \/param windowHeight Current render height in pixels.
 * \/param xPos Player/camera world X position.
 * \/param yPos Player/camera world Y position.
 * \/param xDir Camera direction X.
 * \/param yDir Camera direction Y.
 * \/param xPlane Camera plane X.
 * \/param yPlane Camera plane Y.
 * \/param sprites Sprite array to draw.
 * \/param spriteCount Number of valid sprites.
 * \/param textures Texture table indexed by sprite texture id.
 * \/param zbuffer Per-column wall depth for occlusion.
 */
void render_sprites(
	Uint32 *buffer,
	int windowWidth,
	int windowHeight,
	double xPos,
	double yPos,
	double xDir,
	double yDir,
	double xPlane,
	double yPlane,
	double cameraZ,
	double pitch,
	double renderDistance,
	const Sprite *sprites,
	int spriteCount,
	Uint32 *textures[NUM_TEX],
	const double *zbuffer
);

#endif
