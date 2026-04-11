#include "render.h"
#include <math.h>
#include <string.h>
#include "world.h"

static Uint32 darken_color(Uint32 color)
{
	return (color & 0xff000000) | ((color & 0x00ffffff) >> 1);
}

static void sort_sprites(
	const Sprite *sprites,
	int spriteCount,
	double xPos,
	double yPos,
	int *order,
	double *dist
)
{
	for (int i = 0; i < spriteCount; i++) {
		order[i] = i;
		double dx = xPos - sprites[i].x;
		double dy = yPos - sprites[i].y;
		dist[i] = dx * dx + dy * dy;
	}

	for (int i = 0; i < spriteCount - 1; i++) {
		for (int j = i + 1; j < spriteCount; j++) {
			if (dist[i] < dist[j]) {
				double tmpDist = dist[i];
				dist[i] = dist[j];
				dist[j] = tmpDist;

				int tmpOrder = order[i];
				order[i] = order[j];
				order[j] = tmpOrder;
			}
		}
	}
}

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
	Uint32 *textures[NUM_TEX],
	double *zbuffer
)
{
	int pitch = (int)(cameraZ * windowHeight);
	for(int x = 0; x < windowWidth; x++)
	{
		double xCam = 2 * x / (double)windowWidth - 1;
		double xRayDir = xDir+ xPlane * xCam;
		double yRayDir = yDir + yPlane * xCam;

		int xMap = (int)xPos;
		int yMap = (int)yPos;

		double xLateral;
		double yLateral;

		double dx = (xRayDir == 0) ? 1e30 : fabs(1.0 / xRayDir);
		double dy = (yRayDir == 0) ? 1e30 : fabs(1.0 / yRayDir);

		double perpWallDist;

		int xStep;
		int yStep;

		int hit = 0;
		int side;

		if(xRayDir < 0)
		{
			xStep = -1;
			xLateral = (xPos - xMap) * dx;
		}
		else
		{
			xStep = 1;
			xLateral = (xMap + 1.0 - xPos) * dx;
		}
		if(yRayDir < 0)
		{
			yStep = -1;
			yLateral = (yPos - yMap) * dy;
		}
		else
		{
			yStep = 1;
			yLateral = (yMap + 1.0 - yPos) * dy;
		}

		while(hit == 0)
		{
			if(xLateral < yLateral)
			{
				xLateral += dx;
				xMap += xStep;
				side = 0;
			}
			else
			{
				yLateral += dy;
				yMap += yStep;
				side = 1;
			}

			if(world_is_blocking(xMap, yMap)) hit = 1;
		}

		if(side == 0) perpWallDist = (xLateral - dx);
		else          perpWallDist = (yLateral - dy);

		if(zbuffer)
		{
			zbuffer[x] = perpWallDist;
		}

		int lineHeight = (int)(windowHeight / perpWallDist);

		int drawStart = -lineHeight / 2 + windowHeight / 2 + pitch;
		if(drawStart < 0) drawStart = 0;
		int drawEnd = lineHeight / 2 + windowHeight / 2 + pitch;
		if(drawEnd >= windowHeight) drawEnd = windowHeight - 1;

		int texNum = world_get_tile(xMap, yMap) - 1;

		double wallX;
		if(side == 0) wallX = yPos + perpWallDist * yRayDir;
		else          wallX = xPos + perpWallDist * xRayDir;
		wallX -= floor((wallX));

		int texX = (int)(wallX * (double)TEX_WIDTH);
		if(side == 0 && xRayDir > 0) texX = TEX_WIDTH - texX - 1;
		if(side == 1 && yRayDir < 0) texX = TEX_WIDTH - texX - 1;

		double step = 1.0 * TEX_HEIGHT / lineHeight;

		double texPos = (drawStart - pitch - windowHeight / 2 + lineHeight / 2) * step;
		for(int y = drawStart; y < drawEnd; y++)
		{
			int texY = (int)texPos & (TEX_HEIGHT - 1);
			texPos += step;
			Uint32 color = textures[texNum][TEX_HEIGHT * texY + texX];
			if(side == 1) color = darken_color(color);
			buffer[y * windowWidth + x] = color;
		}
	}
}

void blit_composite_buffer(
	SDL_Surface *canvas,
	Uint32 *buffer,
	int windowWidth,
	int windowHeight
)
{
	if(SDL_MUSTLOCK(canvas)) SDL_LockSurface(canvas);
	memcpy(canvas->pixels, buffer, (size_t)windowHeight * (size_t)windowWidth * sizeof(Uint32));
	if(SDL_MUSTLOCK(canvas)) SDL_UnlockSurface(canvas);
}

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
	const Sprite *sprites,
	int spriteCount,
	Uint32 *textures[NUM_TEX],
	const double *zbuffer
)
{
	if (!sprites || spriteCount <= 0 || !zbuffer) {
		return;
	}

	int order[MAX_SPRITES];
	double dist[MAX_SPRITES];
	int clampedCount = (spriteCount > MAX_SPRITES) ? MAX_SPRITES : spriteCount;
	sort_sprites(sprites, clampedCount, xPos, yPos, order, dist);

	int pitch = (int)(cameraZ * windowHeight);

	for (int i = 0; i < clampedCount; i++) {
		const Sprite *sprite = &sprites[order[i]];
		if ((sprite->flags & SPRITE_VISIBLE) == 0) {
			continue;
		}

		double spriteX = sprite->x - xPos;
		double spriteY = sprite->y - yPos;

		double invDet = 1.0 / (xPlane * yDir - xDir * yPlane);
		double transformX = invDet * (yDir * spriteX - xDir * spriteY);
		double transformY = invDet * (-yPlane * spriteX + xPlane * spriteY);
		if (transformY <= 0.0) {
			continue;
		}

		int spriteScreenX = (int)((windowWidth / 2.0) * (1.0 + transformX / transformY));
		int spriteHeight = (int)fabs((windowHeight / transformY) * sprite->size);
		if (spriteHeight <= 0) {
			continue;
		}

		int drawStartY = -spriteHeight / 2 + windowHeight / 2 + pitch;
		if (drawStartY < 0) drawStartY = 0;
		int drawEndY = spriteHeight / 2 + windowHeight / 2 + pitch;
		if (drawEndY >= windowHeight) drawEndY = windowHeight - 1;

		int spriteWidth = spriteHeight;
		int drawStartX = -spriteWidth / 2 + spriteScreenX;
		if (drawStartX < 0) drawStartX = 0;
		int drawEndX = spriteWidth / 2 + spriteScreenX;
		if (drawEndX >= windowWidth) drawEndX = windowWidth - 1;

		if (sprite->texture_id < 0 || sprite->texture_id >= NUM_TEX) {
			continue;
		}

		for (int stripe = drawStartX; stripe <= drawEndX; stripe++) {
			int texX = (int)((stripe - (-spriteWidth / 2 + spriteScreenX)) * TEX_WIDTH / (double)spriteWidth);
			if (transformY >= zbuffer[stripe]) {
				continue;
			}

			for (int y = drawStartY; y <= drawEndY; y++) {
				int d = (y - pitch - windowHeight / 2 + spriteHeight / 2);
				int texY = (d * TEX_HEIGHT) / spriteHeight;
				if (texX < 0 || texX >= TEX_WIDTH || texY < 0 || texY >= TEX_HEIGHT) {
					continue;
				}

				Uint32 color = textures[sprite->texture_id][TEX_WIDTH * texY + texX];
				buffer[y * windowWidth + stripe] = color;
			}
		}
	}
}
