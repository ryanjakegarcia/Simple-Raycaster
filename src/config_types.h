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
	double start_z;
} PlayerConfig;

typedef struct {
	double mouse_sensitivity;
} InputConfig;

typedef struct {
	double move_speed_multiplier;
	double fly_speed;
	double min_camera_z;
	double max_camera_z;
	double render_distance;
} GameplayConfig;

typedef struct {
	WindowConfig window;
	AssetsConfig assets;
	const char *map_path;
	PlayerConfig player;
	InputConfig input;
	GameplayConfig gameplay;
} GameConfig;

#endif
