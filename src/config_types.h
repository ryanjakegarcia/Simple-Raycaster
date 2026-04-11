#ifndef CONFIG_TYPES_H
#define CONFIG_TYPES_H

typedef struct {
	int width;
	int height;
	const char *title;
} WindowConfig;

typedef struct {
	const char *font_path;
	int font_size;
	const char *texture_directory;
} AssetsConfig;

typedef struct {
	double start_x;
	double start_y;
	double start_dir_x;
	double start_dir_y;
	double plane_x;
	double plane_y;
} PlayerConfig;

typedef struct {
	double mouse_sensitivity;
} InputConfig;

typedef struct {
	double move_speed_multiplier;
} GameplayConfig;

typedef struct {
	WindowConfig window;
	AssetsConfig assets;
	PlayerConfig player;
	InputConfig input;
	GameplayConfig gameplay;
} GameConfig;

#endif
