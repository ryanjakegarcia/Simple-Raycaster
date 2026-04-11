#include "render.h"
#include <math.h>
#include <string.h>
#include "world.h"

static Uint32 darken_color(Uint32 color)
{
	return (color & 0xff000000) | ((color & 0x00ffffff) >> 1);
}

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
)
{
	if (!buffer || !textures) {
		return;
	}

	const int floorTex = 6;
	const int screenCenter = windowHeight / 2;
	const int centerOffset = (int)(pitch * (double)windowHeight / 2.0);
	const int center = screenCenter - centerOffset;
	const double eyeZ = 0.5 + cameraZ;
	const double floorZ = 0.0;
	const double ceilZ = 1.0;

	const double rayDirX0 = xDir - xPlane;
	const double rayDirY0 = yDir - yPlane;
	const double rayDirX1 = xDir + xPlane;
	const double rayDirY1 = yDir + yPlane;

	for (int y = 0; y < windowHeight; y++) {
		double p = (double)(y - center);
		if (p == 0.0) {
			continue;
		}

		double planeDelta = (p > 0.0) ? (eyeZ - floorZ) : (ceilZ - eyeZ);
		if (planeDelta < 0.0) {
			planeDelta = -planeDelta;
		}
		double rowDistance = (planeDelta * (double)windowHeight) / fabs(p);
		if (rowDistance < 1e-6) {
			rowDistance = 1e-6;
		}

		double stepX = rowDistance * (rayDirX1 - rayDirX0) / windowWidth;
		double stepY = rowDistance * (rayDirY1 - rayDirY0) / windowWidth;

		double worldX = xPos + rowDistance * rayDirX0;
		double worldY = yPos + rowDistance * rayDirY0;

		if (p > 0.0) {
			if (rowDistance > renderDistance) {
				for (int x = 0; x < windowWidth; x++) {
					buffer[y * windowWidth + x] = 0x000000;
				}
				continue;
			}
			for (int x = 0; x < windowWidth; x++) {
				double fracX = worldX - floor(worldX);
				double fracY = worldY - floor(worldY);
				if (fracX < 0.0) fracX += 1.0;
				if (fracY < 0.0) fracY += 1.0;
				int tx = (int)(TEX_WIDTH * fracX);
				int ty = (int)(TEX_HEIGHT * fracY);
				if (tx >= TEX_WIDTH) tx = TEX_WIDTH - 1;
				if (ty >= TEX_HEIGHT) ty = TEX_HEIGHT - 1;
				buffer[y * windowWidth + x] = textures[floorTex][TEX_WIDTH * ty + tx];

				worldX += stepX;
				worldY += stepY;
			}
		} else {
			for (int x = 0; x < windowWidth; x++) {
				buffer[y * windowWidth + x] = 0x000000;
			}
		}
	}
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
	double pitch,
	double renderDistance,
	Uint32 *textures[NUM_TEX],
	double *zbuffer
)
{
	int screenCenter = windowHeight / 2;
	int centerOffset = (int)(pitch * (double)windowHeight / 2.0);
	int center = screenCenter - centerOffset;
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

		if (perpWallDist < 1e-6) {
			perpWallDist = 1e-6;
		}

		if (perpWallDist > renderDistance) {
			if (zbuffer) {
				zbuffer[x] = renderDistance;
			}
			continue;
		}

		if(zbuffer)
		{
			zbuffer[x] = perpWallDist;
		}

		double projected = (double)windowHeight / perpWallDist;
		if (projected > (double)windowHeight * 64.0) {
			projected = (double)windowHeight * 64.0;
		}

		int wallHeight = world_get_wall_height(xMap, yMap);
		if (wallHeight < 1) {
			wallHeight = 1;
		}

		double eyeZ = 0.5 + cameraZ;
		double yBottom = center + (eyeZ - 0.0) * projected;
		double yTop = center + (eyeZ - (double)wallHeight) * projected;

		int drawStart = (int)ceil(yTop);
		int drawEnd = (int)floor(yBottom);
		if (drawEnd >= windowHeight) drawEnd = windowHeight - 1;
		if (drawStart < 0) drawStart = 0;
		if (drawStart >= windowHeight || drawEnd < 0 || drawStart > drawEnd) {
			continue;
		}

		double wallSpan = yBottom - yTop;
		if (wallSpan < 1e-6) {
			continue;
		}

		int texNum = world_get_tile(xMap, yMap) - 1;

		double wallX;
		if(side == 0) wallX = yPos + perpWallDist * yRayDir;
		else          wallX = xPos + perpWallDist * xRayDir;
		wallX -= floor((wallX));

		int texX = (int)(wallX * (double)TEX_WIDTH);
		if(side == 0 && xRayDir > 0) texX = TEX_WIDTH - texX - 1;
		if(side == 1 && yRayDir < 0) texX = TEX_WIDTH - texX - 1;
		if (texX < 0) texX = 0;
		if (texX >= TEX_WIDTH) texX = TEX_WIDTH - 1;

		for(int y = drawStart; y <= drawEnd; y++)
		{
			double zAtPixel = eyeZ - ((((double)y + 0.5) - center) / projected);
			double localZ = zAtPixel - floor(zAtPixel);
			if (localZ < 0.0) {
				localZ += 1.0;
			}
			int texY = (int)((1.0 - localZ) * (double)TEX_HEIGHT);
			if (texY < 0) texY = 0;
			if (texY >= TEX_HEIGHT) texY = TEX_HEIGHT - 1;
			Uint32 color = textures[texNum][TEX_HEIGHT * texY + texX];
			if(side == 1) color = darken_color(color);
			buffer[y * windowWidth + x] = color;
		}
	}

	for (int x = 0; x < windowWidth; x++) {
		if (zbuffer && zbuffer[x] < 1e-6) {
			zbuffer[x] = 1e-6;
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
	double pitch,
	double renderDistance,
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

	int screenCenter = windowHeight / 2;
	int centerOffset = (int)(pitch * (double)windowHeight / 2.0);
	int center = screenCenter - centerOffset;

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
		if (transformY > renderDistance) {
			continue;
		}

		int spriteScreenX = (int)((windowWidth / 2.0) * (1.0 + transformX / transformY));
		int spriteHeight = (int)fabs((windowHeight / transformY) * sprite->size);
		if (spriteHeight <= 0) {
			continue;
		}

		int verticalOffset = (int)(cameraZ * windowHeight / transformY);
		int drawStartY = -spriteHeight / 2 + center + verticalOffset;
		if (drawStartY < 0) drawStartY = 0;
		int drawEndY = spriteHeight / 2 + center + verticalOffset;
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
				int d = (y - verticalOffset - center + spriteHeight / 2);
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
