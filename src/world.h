#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "config.h"

typedef struct {
	int x;
	int y;
} WorldTile;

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

/**
 * Load world map tile values from a text file.
 *
 * The loader reads MAP_WIDTH * MAP_HEIGHT integer values from the file.
 * Extra non-numeric characters (braces, commas, whitespace) are ignored.
 *
 * \param path Path to map file.
 * \returns true on success, false if file is missing/invalid.
 */
bool world_load_map(const char *path);

/**
 * Collect empty (non-blocking) tiles from the world map.
 *
 * \param outTiles Output array for tile coordinates. Can be NULL to only count.
 * \param maxTiles Capacity of outTiles.
 * \returns Number of tiles written to outTiles.
 */
int world_get_empty_tiles(WorldTile *outTiles, int maxTiles);

#endif
