#ifndef CONFIG_LOADER_H
#define CONFIG_LOADER_H

#include <stdbool.h>
#include "config_types.h"

/**
 * Load engine configuration from a JSON file.
 * 
 * \param path Path to the config JSON file (e.g., "config/engine.json").
 * \param out Pointer to GameConfig struct to populate.
 * \return true on success, false on parse/file error.
 */
bool config_load(const char *path, GameConfig *out);

/**
 * Release any heap allocations owned by a GameConfig.
 *
 * \\param cfg Pointer to config struct previously filled by config_load.
 */
void config_free(GameConfig *cfg);

#endif
