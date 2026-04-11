#include "render.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "world.h"

static Uint32 darken_color(Uint32 color)
{
	return (color & 0xff000000) | ((color & 0x00ffffff) >> 1);
}

typedef struct {
	int order;
	double dist;
} SpriteSortEntry;

static int compare_sprite_sort_desc(const void *a, const void *b)
{
	const SpriteSortEntry *ea = (const SpriteSortEntry *)a;
	const SpriteSortEntry *eb = (const SpriteSortEntry *)b;
	if (ea->dist < eb->dist) return 1;
	if (ea->dist > eb->dist) return -1;
	return 0;
}

static int collect_visible_sprites(
	const Sprite *sprites,
	int spriteCount,
	double xPos,
	double yPos,
	double xDir,
	double yDir,
	double renderDistance,
	SpriteSortEntry *entries,
	int maxEntries
)
{
	if (!sprites || !entries || spriteCount <= 0 || maxEntries <= 0) {
		return 0;
	}

	const double renderDistanceSq = renderDistance * renderDistance;
	int visibleCount = 0;
	for (int i = 0; i < spriteCount && visibleCount < maxEntries; i++) {
		if ((sprites[i].flags & SPRITE_VISIBLE) == 0) {
			continue;
		}

		double dx = sprites[i].x - xPos;
		double dy = sprites[i].y - yPos;
		double dist2 = dx * dx + dy * dy;
		if (dist2 > renderDistanceSq) {
			continue;
		}

		double forward = dx * xDir + dy * yDir;
		if (forward <= 0.0) {
			continue;
		}

		/* Broad cone gate: keep sprites near the camera forward vector. */
		double side = fabs(dx * yDir - dy * xDir);
		if (side > forward * 2.0) {
			continue;
		}

		entries[visibleCount].order = i;
		entries[visibleCount].dist = dist2;
		visibleCount += 1;
	}

	return visibleCount;
}

static bool compute_floor_visible_span(
	double rayDirX0,
	double rayDirY0,
	double rayDirStepX,
	double rayDirStepY,
	double rowDistance,
	double renderDistance,
	int windowWidth,
	int *outStartX,
	int *outEndX
)
{
	if (!outStartX || !outEndX || windowWidth <= 0 || rowDistance <= 1e-9) {
		return false;
	}

	const double invWindowWidth = 1.0 / (double)windowWidth;
	const double bx = rayDirStepX * invWindowWidth;
	const double by = rayDirStepY * invWindowWidth;
	const double k = renderDistance / rowDistance;
	const double k2 = k * k;

	/* Solve ||(ray0 + b * x)||^2 <= k^2 as a quadratic in x. */
	const double A = bx * bx + by * by;
	const double B = 2.0 * (rayDirX0 * bx + rayDirY0 * by);
	const double C = (rayDirX0 * rayDirX0 + rayDirY0 * rayDirY0) - k2;

	if (A <= 1e-12) {
		if (C <= 0.0) {
			*outStartX = 0;
			*outEndX = windowWidth - 1;
			return true;
		}
		return false;
	}

	double disc = B * B - 4.0 * A * C;
	if (disc < 0.0) {
		return false;
	}

	double sqrtDisc = sqrt(disc);
	double x0 = (-B - sqrtDisc) / (2.0 * A);
	double x1 = (-B + sqrtDisc) / (2.0 * A);
	if (x0 > x1) {
		double t = x0;
		x0 = x1;
		x1 = t;
	}

	int startX = (int)ceil(x0);
	int endX = (int)floor(x1);
	if (endX < 0 || startX >= windowWidth) {
		return false;
	}
	if (startX < 0) startX = 0;
	if (endX >= windowWidth) endX = windowWidth - 1;
	if (startX > endX) {
		return false;
	}

	*outStartX = startX;
	*outEndX = endX;
	return true;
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
	const double invWindowWidth = 1.0 / (double)windowWidth;

	const double rayDirX0 = xDir - xPlane;
	const double rayDirY0 = yDir - yPlane;
	const double rayDirX1 = xDir + xPlane;
	const double rayDirY1 = yDir + yPlane;
	const int coarseStride = 2;

	for (int y = 0; y < windowHeight; y++) {
		Uint32 *row = &buffer[y * windowWidth];
		double p = (double)(y - center);
		if (p == 0.0) {
			for (int x = 0; x < windowWidth; x++) {
				row[x] = 0xFF000000;
			}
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

		double stepX = rowDistance * (rayDirX1 - rayDirX0) * invWindowWidth;
		double stepY = rowDistance * (rayDirY1 - rayDirY0) * invWindowWidth;

		double worldX = xPos + rowDistance * rayDirX0;
		double worldY = yPos + rowDistance * rayDirY0;

		if (p > 0.0) {
			if (rowDistance > renderDistance) {
				for (int x = 0; x < windowWidth; x++) {
					row[x] = 0xFF000000;
				}
				continue;
			}

			if (windowWidth < 960) {
				int startX = 0;
				int endX = windowWidth - 1;
				if (!compute_floor_visible_span(
					rayDirX0,
					rayDirY0,
					rayDirX1 - rayDirX0,
					rayDirY1 - rayDirY0,
					rowDistance,
					renderDistance,
					windowWidth,
					&startX,
					&endX
				)) {
					for (int x = 0; x < windowWidth; x++) {
						row[x] = 0xFF000000;
					}
					continue;
				}

				for (int x = 0; x < startX; x++) {
					row[x] = 0xFF000000;
				}
				for (int x = endX + 1; x < windowWidth; x++) {
					row[x] = 0xFF000000;
				}

				double sampleWorldX = worldX + stepX * (double)startX;
				double sampleWorldY = worldY + stepY * (double)startX;
				for (int x = startX; x <= endX; x += coarseStride) {
					int cellX = (int)sampleWorldX;
					int cellY = (int)sampleWorldY;
					if (sampleWorldX < 0.0 && sampleWorldX != (double)cellX) cellX -= 1;
					if (sampleWorldY < 0.0 && sampleWorldY != (double)cellY) cellY -= 1;

					double fracX = sampleWorldX - (double)cellX;
					double fracY = sampleWorldY - (double)cellY;
					int tx = (int)(TEX_WIDTH * fracX);
					int ty = (int)(TEX_HEIGHT * fracY);
					if (tx >= TEX_WIDTH) tx = TEX_WIDTH - 1;
					if (ty >= TEX_HEIGHT) ty = TEX_HEIGHT - 1;
					Uint32 color = textures[floorTex][TEX_WIDTH * ty + tx];
					int fillEnd = x + coarseStride - 1;
					if (fillEnd > endX) fillEnd = endX;
					for (int fx = x; fx <= fillEnd; fx++) {
						row[fx] = color;
					}

					sampleWorldX += stepX * (double)coarseStride;
					sampleWorldY += stepY * (double)coarseStride;
				}
				continue;
			}

			int startX = 0;
			int endX = windowWidth - 1;
			if (!compute_floor_visible_span(
				rayDirX0,
				rayDirY0,
				rayDirX1 - rayDirX0,
				rayDirY1 - rayDirY0,
				rowDistance,
				renderDistance,
				windowWidth,
				&startX,
				&endX
			)) {
				for (int x = 0; x < windowWidth; x++) {
					row[x] = 0xFF000000;
				}
				continue;
			}

			for (int x = 0; x < startX; x++) {
				row[x] = 0xFF000000;
			}
			for (int x = endX + 1; x < windowWidth; x++) {
				row[x] = 0xFF000000;
			}

			double sampleWorldX = worldX + stepX * (double)startX;
			double sampleWorldY = worldY + stepY * (double)startX;
			for (int x = startX; x <= endX; x++) {
				int cellX = (int)sampleWorldX;
				int cellY = (int)sampleWorldY;
				if (sampleWorldX < 0.0 && sampleWorldX != (double)cellX) cellX -= 1;
				if (sampleWorldY < 0.0 && sampleWorldY != (double)cellY) cellY -= 1;

				double fracX = sampleWorldX - (double)cellX;
				double fracY = sampleWorldY - (double)cellY;
				int tx = (int)(TEX_WIDTH * fracX);
				int ty = (int)(TEX_HEIGHT * fracY);
				if (tx >= TEX_WIDTH) tx = TEX_WIDTH - 1;
				if (ty >= TEX_HEIGHT) ty = TEX_HEIGHT - 1;
				row[x] = textures[floorTex][TEX_WIDTH * ty + tx];

				sampleWorldX += stepX;
				sampleWorldY += stepY;
			}
		} else {
			for (int x = 0; x < windowWidth; x++) {
				row[x] = 0xFF000000;
			}
		}
	}
}

static void sort_sprites(
	const Sprite *sprites,
	int spriteCount,
	double xPos,
	double yPos,
	double xDir,
	double yDir,
	double renderDistance,
	int *order,
	double *dist
)
{
	SpriteSortEntry entries[MAX_SPRITES];
	int visibleCount = collect_visible_sprites(
		sprites,
		spriteCount,
		xPos,
		yPos,
		xDir,
		yDir,
		renderDistance,
		entries,
		MAX_SPRITES
	);

	qsort(entries, (size_t)visibleCount, sizeof(entries[0]), compare_sprite_sort_desc);

	for (int i = 0; i < visibleCount; i++) {
		order[i] = entries[i].order;
		dist[i] = entries[i].dist;
	}

	for (int i = visibleCount; i < spriteCount; i++) {
		order[i] = -1;
		dist[i] = 0.0;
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
		double rayLen = sqrt(xRayDir * xRayDir + yRayDir * yRayDir);
		double maxPerpDist = (rayLen > 1e-9) ? (renderDistance * rayLen) : renderDistance;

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
				if ((xLateral - dx) > maxPerpDist) {
					break;
				}
				xLateral += dx;
				xMap += xStep;
				side = 0;
			}
			else
			{
				if ((yLateral - dy) > maxPerpDist) {
					break;
				}
				yLateral += dy;
				yMap += yStep;
				side = 1;
			}

			if(world_is_blocking(xMap, yMap)) hit = 1;
		}

		if (hit == 0) {
			if (zbuffer) {
				zbuffer[x] = renderDistance;
			}
			continue;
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

		Uint32 *columnPixel = &buffer[drawStart * windowWidth + x];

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
			*columnPixel = color;
			columnPixel += windowWidth;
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
	SDL_Surface *renderSurface
)
{
	if (!canvas || !renderSurface) {
		return;
	}

	SDL_BlitScaled(renderSurface, NULL, canvas, NULL);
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
	sort_sprites(sprites, clampedCount, xPos, yPos, xDir, yDir, renderDistance, order, dist);

	int screenCenter = windowHeight / 2;
	int centerOffset = (int)(pitch * (double)windowHeight / 2.0);
	int center = screenCenter - centerOffset;

	for (int i = 0; i < clampedCount; i++) {
		if (order[i] < 0) {
			continue;
		}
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

			double texYStep = (double)TEX_HEIGHT / (double)spriteHeight;
			double texYPos = (double)(drawStartY - verticalOffset - center + spriteHeight / 2) * texYStep;
				Uint32 *spritePixel = &buffer[drawStartY * windowWidth + stripe];
			for (int y = drawStartY; y <= drawEndY; y++) {
				int texY = (int)texYPos;
				texYPos += texYStep;
				if (texX < 0 || texX >= TEX_WIDTH || texY < 0 || texY >= TEX_HEIGHT) {
					continue;
				}

				Uint32 color = textures[sprite->texture_id][TEX_WIDTH * texY + texX];
				if ((color & 0xFF000000) == 0) {
					continue;
				}
					*spritePixel = color;
					spritePixel += windowWidth;
			}
		}
	}
}
