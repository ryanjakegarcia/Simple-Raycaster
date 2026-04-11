#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "config.h"

extern int worldMap[MAP_WIDTH][MAP_HEIGHT];

int world_get_tile(int x, int y);
bool world_is_blocking(int x, int y);

#endif
