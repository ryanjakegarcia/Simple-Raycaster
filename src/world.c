#include "world.h"

#include <ctype.h>
#include <stdio.h>

int worldMap[MAP_WIDTH][MAP_HEIGHT] =
{
  {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,7,7,7,7,7,7,7},
  {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
  {4,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
  {4,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
  {4,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
  {4,0,4,0,0,0,0,5,5,5,5,5,5,5,5,5,7,7,0,7,7,7,7,7},
  {4,0,5,0,0,0,0,5,0,5,0,5,0,5,0,5,7,0,0,0,7,7,7,1},
  {4,0,6,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
  {4,0,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,1},
  {4,0,8,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
  {4,0,0,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,7,7,7,1},
  {4,0,0,0,0,0,0,5,5,5,5,0,5,5,5,5,7,7,7,7,7,7,7,1},
  {6,6,6,6,6,6,6,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
  {8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
  {6,6,6,6,6,6,0,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
  {4,4,4,4,4,4,0,4,4,4,6,0,6,2,2,2,2,2,2,2,3,3,3,3},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,0,0,0,6,2,0,0,5,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
  {4,0,6,0,6,0,0,0,0,4,6,0,0,0,0,0,5,0,0,0,0,0,0,2},
  {4,0,0,5,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
  {4,0,6,0,6,0,0,0,0,4,6,0,6,2,0,0,5,0,0,2,0,0,0,2},
  {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
  {4,4,4,4,4,4,4,4,4,4,1,1,1,2,2,2,2,2,2,3,3,3,3,3}
};

int world_get_tile(int x, int y)
{
	if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) {
		return 1;
	}
	return worldMap[x][y];
}

bool world_is_blocking(int x, int y)
{
	return world_get_tile(x, y) > 0;
}

bool world_load_map(const char *path)
{
  if (!path) {
    return false;
  }

  FILE *f = fopen(path, "r");
  if (!f) {
    return false;
  }

  int values[MAP_WIDTH * MAP_HEIGHT];
  int count = 0;
  int c = 0;
  int sign = 1;
  int inNumber = 0;
  int value = 0;

  while ((c = fgetc(f)) != EOF) {
    if (!inNumber && c == '-') {
      sign = -1;
      inNumber = 1;
      value = 0;
      continue;
    }

    if (isdigit(c)) {
      if (!inNumber) {
        inNumber = 1;
        sign = 1;
        value = 0;
      }
      value = value * 10 + (c - '0');
      continue;
    }

    if (inNumber) {
      if (count < MAP_WIDTH * MAP_HEIGHT) {
        values[count++] = sign * value;
      }
      inNumber = 0;
      sign = 1;
      value = 0;
    }
  }

  if (inNumber && count < MAP_WIDTH * MAP_HEIGHT) {
    values[count++] = sign * value;
  }

  fclose(f);

  if (count != MAP_WIDTH * MAP_HEIGHT) {
    return false;
  }

  for (int x = 0; x < MAP_WIDTH; x++) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
      worldMap[x][y] = values[x * MAP_HEIGHT + y];
    }
  }

  return true;
}

int world_get_empty_tiles(WorldTile *outTiles, int maxTiles)
{
  int count = 0;

  for (int y = 0; y < MAP_HEIGHT; y++) {
    for (int x = 0; x < MAP_WIDTH; x++) {
      if (world_get_tile(x, y) == 0) {
        if (outTiles && count < maxTiles) {
          outTiles[count].x = x;
          outTiles[count].y = y;
        }
        count++;
      }
    }
  }

  if (!outTiles || maxTiles < 0) {
    return 0;
  }

  return (count < maxTiles) ? count : maxTiles;
}
