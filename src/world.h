#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "config.h"

typedef struct {
	int x;
	int y;
} WorldTile;

typedef struct {
	double x;
	double y;
	int texture_id;
	double size;
	unsigned int flags;
} WorldSpriteEntity;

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
 * Return stacked wall height at a map coordinate.
 *
 * Height is measured in tile units derived from loaded wall layers.
 * Out-of-bounds coordinates return 1.
 *
 * \param x Map X coordinate.
 * \param y Map Y coordinate.
 * \returns Stacked wall height, where 0 means empty.
 */
int world_get_wall_height(int x, int y);

/**
 * Return the highest stacked wall height present in the loaded map.
 *
 * \\returns Maximum wall height in tile units, at least 1.
 */
int world_get_max_wall_height(void);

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
 * Load map data from either a legacy .txt map file or a map.json manifest.
 *
 * For manifests, this loader reads the base layer file and optional
 * default_spawn {x,y,z} values.
 *
 * \param path Path to .txt map or map.json manifest.
 * \param outSpawnX Optional output for manifest/default spawn X.
 * \param outSpawnY Optional output for manifest/default spawn Y.
 * \param outSpawnZ Optional output for manifest/default spawn Z.
 * \param outHasSpawn Optional output set true when default_spawn was present.
 * \returns true on successful map load, false on parse/file error.
 */
bool world_load_map_reference(
	const char *path,
	double *outSpawnX,
	double *outSpawnY,
	double *outSpawnZ,
	bool *outHasSpawn
);

/**
 * Load optional sprite entities from a map.json manifest.
 *
 * Each entity object can define: kind, x, y, texture_id, size, flags.
 * Only kind="sprite" entries with valid x/y are returned.
 *
 * \\param path Path to map.json (legacy .txt returns 0 entries).
 * \\param outEntities Output buffer for parsed entities.
 * \\param maxEntities Capacity of output buffer.
 * \\returns Number of entities written to outEntities.
 */
int world_load_map_sprite_entities(
	const char *path,
	WorldSpriteEntity *outEntities,
	int maxEntities
);

/**
 * Collect empty (non-blocking) tiles from the world map.
 *
 * \param outTiles Output array for tile coordinates. Can be NULL to only count.
 * \param maxTiles Capacity of outTiles.
 * \returns Number of tiles written to outTiles.
 */
int world_get_empty_tiles(WorldTile *outTiles, int maxTiles);

#endif
