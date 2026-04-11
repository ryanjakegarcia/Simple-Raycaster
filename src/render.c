#include "render.h"
#include <math.h>
#include <string.h>
#include "world.h"

static Uint32 darken_color(Uint32 color)
{
	return (color & 0xff000000) | ((color & 0x00ffffff) >> 1);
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
	Uint32 *textures[NUM_TEX]
)
{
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

		int lineHeight = (int)(windowHeight / perpWallDist);

		int drawStart = -lineHeight / 2 + windowHeight / 2;
		if(drawStart < 0) drawStart = 0;
		int drawEnd = lineHeight / 2 + windowHeight / 2;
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

		double texPos = (drawStart - windowHeight / 2 + lineHeight / 2) * step;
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
