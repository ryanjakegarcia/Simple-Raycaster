#include "world.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int worldWallHeights[MAP_WIDTH][MAP_HEIGHT];
static bool worldHeightsInitialized = false;

static void world_sync_heights_from_world_map(void)
{
  for (int x = 0; x < MAP_WIDTH; x++) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
      worldWallHeights[x][y] = (worldMap[x][y] > 0) ? 1 : 0;
    }
  }
  worldHeightsInitialized = true;
}

static bool parse_map_values_file(const char *path, int outValues[MAP_WIDTH * MAP_HEIGHT])
{
  if (!path || !outValues) {
    return false;
  }

  FILE *f = fopen(path, "r");
  if (!f) {
    return false;
  }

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
        outValues[count++] = sign * value;
      }
      inNumber = 0;
      sign = 1;
      value = 0;
    }
  }

  if (inNumber && count < MAP_WIDTH * MAP_HEIGHT) {
    outValues[count++] = sign * value;
  }

  fclose(f);
  return count == MAP_WIDTH * MAP_HEIGHT;
}

int world_get_tile(int x, int y)
{
	if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) {
		return 1;
	}
	return worldMap[x][y];
}

int world_get_wall_height(int x, int y)
{
  if (!worldHeightsInitialized) {
    world_sync_heights_from_world_map();
  }

  if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) {
    return 1;
  }
  return worldWallHeights[x][y];
}

int world_get_max_wall_height(void)
{
  if (!worldHeightsInitialized) {
    world_sync_heights_from_world_map();
  }

  int maxHeight = 1;
  for (int x = 0; x < MAP_WIDTH; x++) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
      if (worldWallHeights[x][y] > maxHeight) {
        maxHeight = worldWallHeights[x][y];
      }
    }
  }

  return maxHeight;
}

bool world_is_blocking(int x, int y)
{
	return world_get_tile(x, y) > 0;
}

bool world_load_map(const char *path)
{
  int values[MAP_WIDTH * MAP_HEIGHT];
  if (!parse_map_values_file(path, values)) {
    return false;
  }

  for (int x = 0; x < MAP_WIDTH; x++) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
      worldMap[x][y] = values[x * MAP_HEIGHT + y];
      worldWallHeights[x][y] = (worldMap[x][y] > 0) ? 1 : 0;
    }
  }

  worldHeightsInitialized = true;

  return true;
}

static char *read_text_file(const char *path)
{
  FILE *f = fopen(path, "rb");
  if (!f) {
    return NULL;
  }

  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return NULL;
  }

  long size = ftell(f);
  if (size < 0) {
    fclose(f);
    return NULL;
  }

  if (fseek(f, 0, SEEK_SET) != 0) {
    fclose(f);
    return NULL;
  }

  char *buf = malloc((size_t)size + 1);
  if (!buf) {
    fclose(f);
    return NULL;
  }

  size_t readSize = fread(buf, 1, (size_t)size, f);
  fclose(f);
  if (readSize != (size_t)size) {
    free(buf);
    return NULL;
  }

  buf[size] = '\0';
  return buf;
}

static bool extract_json_string(const char *json, const char *key, char *out, size_t outSize)
{
  char pattern[128];
  snprintf(pattern, sizeof(pattern), "\"%s\"", key);

  const char *p = strstr(json, pattern);
  if (!p) {
    return false;
  }

  p = strchr(p, ':');
  if (!p) {
    return false;
  }
  p++;

  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
    p++;
  }

  if (*p != '"') {
    return false;
  }
  p++;

  size_t i = 0;
  while (*p && *p != '"' && i + 1 < outSize) {
    out[i++] = *p++;
  }
  out[i] = '\0';

  return *p == '"';
}

static bool extract_layer_grid_path(const char *json, char *out, size_t outSize)
{
  const char *layers = strstr(json, "\"layers\"");
  if (!layers) {
    return false;
  }

  const char *arrayStart = strchr(layers, '[');
  if (!arrayStart) {
    return false;
  }

  const char *arrayEnd = strchr(arrayStart, ']');
  if (!arrayEnd) {
    return false;
  }

  const char *entry = arrayStart;
  while (entry && entry < arrayEnd) {
    const char *layerObj = strchr(entry, '{');
    if (!layerObj || layerObj >= arrayEnd) {
      break;
    }

    const char *layerObjEnd = strchr(layerObj, '}');
    if (!layerObjEnd || layerObjEnd > arrayEnd) {
      break;
    }

    const char *gridKey = strstr(layerObj, "\"grid\"");
    if (gridKey && gridKey < layerObjEnd) {
      const char *p = strchr(gridKey, ':');
      if (!p || p > layerObjEnd) {
        return false;
      }
      p++;

      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        p++;
      }

      if (*p != '"') {
        return false;
      }
      p++;

      size_t i = 0;
      while (*p && *p != '"' && i + 1 < outSize) {
        out[i++] = *p++;
      }
      out[i] = '\0';
      return *p == '"';
    }

    entry = layerObjEnd + 1;
  }

  return false;
}

static bool extract_json_double_in_section(const char *json, const char *section, const char *key, double *out)
{
  char sectionPattern[128];
  snprintf(sectionPattern, sizeof(sectionPattern), "\"%s\"", section);
  const char *s = strstr(json, sectionPattern);
  if (!s) {
    return false;
  }

  const char *sectionStart = strchr(s, '{');
  if (!sectionStart) {
    return false;
  }

  const char *sectionEnd = strchr(sectionStart, '}');
  if (!sectionEnd) {
    return false;
  }

  char keyPattern[128];
  snprintf(keyPattern, sizeof(keyPattern), "\"%s\"", key);
  const char *k = strstr(sectionStart, keyPattern);
  if (!k || k > sectionEnd) {
    return false;
  }

  k = strchr(k, ':');
  if (!k || k > sectionEnd) {
    return false;
  }
  k++;

  while (*k == ' ' || *k == '\t' || *k == '\r' || *k == '\n') {
    k++;
  }

  return sscanf(k, "%lf", out) == 1;
}

static bool ends_with(const char *s, const char *suffix)
{
  size_t sl = strlen(s);
  size_t tl = strlen(suffix);
  if (tl > sl) {
    return false;
  }
  return strcmp(s + sl - tl, suffix) == 0;
}

static const char *find_key_in_range(const char *start, const char *end, const char *key)
{
  char pattern[64];
  snprintf(pattern, sizeof(pattern), "\"%s\"", key);

  const char *p = start;
  while ((p = strstr(p, pattern)) != NULL) {
    if (p < end) {
      return p;
    }
    break;
  }
  return NULL;
}

static bool extract_string_in_range(const char *start, const char *end, const char *key, char *out, size_t outSize)
{
  const char *k = find_key_in_range(start, end, key);
  if (!k) {
    return false;
  }

  const char *p = strchr(k, ':');
  if (!p || p >= end) {
    return false;
  }
  p++;

  while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    p++;
  }

  if (p >= end || *p != '"') {
    return false;
  }
  p++;

  size_t i = 0;
  while (p < end && *p && *p != '"' && i + 1 < outSize) {
    out[i++] = *p++;
  }
  out[i] = '\0';

  return p < end && *p == '"';
}

static bool extract_double_in_range(const char *start, const char *end, const char *key, double *out)
{
  const char *k = find_key_in_range(start, end, key);
  if (!k) {
    return false;
  }

  const char *p = strchr(k, ':');
  if (!p || p >= end) {
    return false;
  }
  p++;

  while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    p++;
  }

  return sscanf(p, "%lf", out) == 1;
}

static bool extract_int_in_range(const char *start, const char *end, const char *key, int *out)
{
  const char *k = find_key_in_range(start, end, key);
  if (!k) {
    return false;
  }

  const char *p = strchr(k, ':');
  if (!p || p >= end) {
    return false;
  }
  p++;

  while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
    p++;
  }

  return sscanf(p, "%d", out) == 1;
}

int world_load_map_sprite_entities(const char *path, WorldSpriteEntity *outEntities, int maxEntities)
{
  if (!path || !outEntities || maxEntities <= 0) {
    return 0;
  }

  if (!ends_with(path, "map.json")) {
    return 0;
  }

  char *json = read_text_file(path);
  if (!json) {
    return 0;
  }

  const char *entities = strstr(json, "\"entities\"");
  if (!entities) {
    free(json);
    return 0;
  }

  const char *arrayStart = strchr(entities, '[');
  if (!arrayStart) {
    free(json);
    return 0;
  }

  const char *arrayEnd = strchr(arrayStart, ']');
  if (!arrayEnd) {
    free(json);
    return 0;
  }

  int count = 0;
  const char *cursor = arrayStart;
  while (cursor && cursor < arrayEnd && count < maxEntities) {
    const char *objStart = strchr(cursor, '{');
    if (!objStart || objStart >= arrayEnd) {
      break;
    }

    const char *objEnd = strchr(objStart, '}');
    if (!objEnd || objEnd > arrayEnd) {
      break;
    }

    char kind[32];
    bool hasKind = extract_string_in_range(objStart, objEnd, "kind", kind, sizeof(kind));
    if (hasKind && strcmp(kind, "sprite") != 0) {
      cursor = objEnd + 1;
      continue;
    }

    double x = 0.0;
    double y = 0.0;
    if (!extract_double_in_range(objStart, objEnd, "x", &x) ||
        !extract_double_in_range(objStart, objEnd, "y", &y)) {
      cursor = objEnd + 1;
      continue;
    }

    int textureId = 0;
    double size = 1.0;
    int flags = (int)SPRITE_VISIBLE;
    (void)extract_int_in_range(objStart, objEnd, "texture_id", &textureId);
    (void)extract_double_in_range(objStart, objEnd, "size", &size);
    (void)extract_int_in_range(objStart, objEnd, "flags", &flags);

    if (textureId < 0) {
      textureId = 0;
    }
    if (textureId >= NUM_TEX) {
      textureId %= NUM_TEX;
    }
    if (size <= 0.0) {
      size = 1.0;
    }

    outEntities[count].x = x;
    outEntities[count].y = y;
    outEntities[count].texture_id = textureId;
    outEntities[count].size = size;
    outEntities[count].flags = (unsigned int)flags;
    count++;

    cursor = objEnd + 1;
  }

  free(json);
  return count;
}

bool world_load_map_reference(
  const char *path,
  double *outSpawnX,
  double *outSpawnY,
  double *outSpawnZ,
  bool *outHasSpawn
)
{
  if (outHasSpawn) {
    *outHasSpawn = false;
  }

  if (!path) {
    return false;
  }

  if (ends_with(path, ".txt")) {
    return world_load_map(path);
  }

  if (!ends_with(path, "map.json")) {
    return false;
  }

  char *json = read_text_file(path);
  if (!json) {
    return false;
  }

  int baseValues[MAP_WIDTH * MAP_HEIGHT];
  int heights[MAP_WIDTH * MAP_HEIGHT];
  memset(baseValues, 0, sizeof(baseValues));
  memset(heights, 0, sizeof(heights));

  const char *mapSlash = strrchr(path, '/');
  size_t mapDirLen = mapSlash ? (size_t)(mapSlash - path) : 0;

  bool loadedLayeredWalls = false;
  const char *layers = strstr(json, "\"layers\"");
  if (layers) {
    const char *arrayStart = strchr(layers, '[');
    const char *arrayEnd = arrayStart ? strchr(arrayStart, ']') : NULL;
    if (arrayStart && arrayEnd) {
      const char *cursor = arrayStart;
      int fallbackZ = 0;
      while (cursor && cursor < arrayEnd) {
        const char *objStart = strchr(cursor, '{');
        if (!objStart || objStart >= arrayEnd) {
          break;
        }

        const char *objEnd = strchr(objStart, '}');
        if (!objEnd || objEnd > arrayEnd) {
          break;
        }

        char type[32];
        bool hasType = extract_string_in_range(objStart, objEnd, "type", type, sizeof(type));
        if (hasType && strcmp(type, "walls") != 0) {
          cursor = objEnd + 1;
          continue;
        }

        char grid[256];
        if (!extract_string_in_range(objStart, objEnd, "grid", grid, sizeof(grid))) {
          cursor = objEnd + 1;
          continue;
        }

        int layerZ = fallbackZ;
        (void)extract_int_in_range(objStart, objEnd, "z", &layerZ);

        char gridPath[512];
        if (mapSlash) {
          if (mapDirLen + 1 + strlen(grid) + 1 > sizeof(gridPath)) {
            free(json);
            return false;
          }
          memcpy(gridPath, path, mapDirLen);
          gridPath[mapDirLen] = '/';
          strcpy(gridPath + mapDirLen + 1, grid);
        } else {
          if (strlen(grid) + 1 > sizeof(gridPath)) {
            free(json);
            return false;
          }
          strcpy(gridPath, grid);
        }

        int layerValues[MAP_WIDTH * MAP_HEIGHT];
        if (!parse_map_values_file(gridPath, layerValues)) {
          free(json);
          return false;
        }

        for (int i = 0; i < MAP_WIDTH * MAP_HEIGHT; i++) {
          if (layerValues[i] > 0) {
            if (baseValues[i] == 0) {
              baseValues[i] = layerValues[i];
            }
            int h = (layerZ >= 0) ? (layerZ + 1) : 1;
            if (h > heights[i]) {
              heights[i] = h;
            }
          }
        }

        loadedLayeredWalls = true;
        fallbackZ += 1;
        cursor = objEnd + 1;
      }
    }
  }

  if (!loadedLayeredWalls) {
    char baseLayer[256];
    bool hasLayerGrid = extract_layer_grid_path(json, baseLayer, sizeof(baseLayer));
    if (!hasLayerGrid && !extract_json_string(json, "base_layer", baseLayer, sizeof(baseLayer))) {
      free(json);
      return false;
    }

    char basePath[512];
    if (mapSlash) {
      if (mapDirLen + 1 + strlen(baseLayer) + 1 > sizeof(basePath)) {
        free(json);
        return false;
      }
      memcpy(basePath, path, mapDirLen);
      basePath[mapDirLen] = '/';
      strcpy(basePath + mapDirLen + 1, baseLayer);
    } else {
      if (strlen(baseLayer) + 1 > sizeof(basePath)) {
        free(json);
        return false;
      }
      strcpy(basePath, baseLayer);
    }

    int values[MAP_WIDTH * MAP_HEIGHT];
    if (!parse_map_values_file(basePath, values)) {
      free(json);
      return false;
    }

    for (int i = 0; i < MAP_WIDTH * MAP_HEIGHT; i++) {
      baseValues[i] = values[i];
      heights[i] = (values[i] > 0) ? 1 : 0;
    }
  }

  for (int x = 0; x < MAP_WIDTH; x++) {
    for (int y = 0; y < MAP_HEIGHT; y++) {
      int idx = x * MAP_HEIGHT + y;
      int tile = baseValues[idx];
      int h = heights[idx];
      if (tile <= 0 && h > 0) {
        tile = 1;
      }
      if (tile > 0 && h <= 0) {
        h = 1;
      }
      worldMap[x][y] = tile;
      worldWallHeights[x][y] = h;
    }
  }
  worldHeightsInitialized = true;

  double sx = 0.0;
  double sy = 0.0;
  double sz = 0.0;
  bool hasX = extract_json_double_in_section(json, "default_spawn", "x", &sx);
  bool hasY = extract_json_double_in_section(json, "default_spawn", "y", &sy);
  bool hasZ = extract_json_double_in_section(json, "default_spawn", "z", &sz);
  if (hasX && hasY) {
    if (outSpawnX) *outSpawnX = sx;
    if (outSpawnY) *outSpawnY = sy;
    if (outSpawnZ) *outSpawnZ = hasZ ? sz : 0.0;
    if (outHasSpawn) *outHasSpawn = true;
  }

  free(json);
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
