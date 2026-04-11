#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "config.h"

extern int worldMap[MAP_WIDTH][MAP_HEIGHT];

/**
 * Return the tile value at a map coordinate.
 * Out-of-bounds coordinates are treated as solid wall tiles.
 *
 * \param x Map X coordinate.
 * \param y Map Y coordinate.
 * \returns Tile value at the coordinate, or 1 for out-of-bounds.
 */
int world_get_tile(int x, int y);

/**
 * Check whether a map coordinate blocks movement/raycast traversal.
 *
 * \param x Map X coordinate.
 * \param y Map Y coordinate.
 * \returns true if the tile is blocking, false otherwise.
 */
bool world_is_blocking(int x, int y);

#endif
