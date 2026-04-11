#include "config_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* read_file(const char *path)
{
	FILE *f = fopen(path, "rb");
	if (!f) return NULL;

	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);

	char *buf = malloc(size + 1);
	if (!buf) {
		fclose(f);
		return NULL;
	}

	size_t readCount = fread(buf, 1, (size_t)size, f);
	if (readCount != (size_t)size) {
		free(buf);
		fclose(f);
		return NULL;
	}
	buf[size] = '\0';
	fclose(f);
	return buf;
}

static const char* find_value(const char *json, const char *key, char *out, int outlen)
{
	(void)out;
	(void)outlen;
	char search[256];
	snprintf(search, sizeof(search), "\"%s\"", key);
	
	const char *pos = strstr(json, search);
	if (!pos) return NULL;

	pos = strchr(pos, ':');
	if (!pos) return NULL;
	pos++;

	while (*pos && (*pos == ' ' || *pos == '\t' || *pos == '\n')) pos++;

	return pos;
}

static int extract_int(const char *json, const char *key)
{
	char temp[32];
	const char *pos = find_value(json, key, temp, sizeof(temp));
	if (!pos) return 0;

	int val = 0;
	sscanf(pos, "%d", &val);
	return val;
}

static double extract_double(const char *json, const char *key)
{
	const char *pos = find_value(json, key, NULL, 0);
	if (!pos) return 0.0;

	double val = 0.0;
	sscanf(pos, "%lf", &val);
	return val;
}

static const char* extract_string(const char *json, const char *key, char *out, int outlen)
{
	const char *pos = find_value(json, key, NULL, 0);
	if (!pos || *pos != '"') return NULL;

	pos++;
	int i = 0;
	while (i < outlen - 1 && *pos && *pos != '"') {
		out[i++] = *pos++;
	}
	out[i] = '\0';
	return out;
}

bool config_load(const char *path, GameConfig *out)
{
	if (!out) return false;

	out->window.title = NULL;
	out->assets.font_path = NULL;
	out->assets.texture_directory = NULL;
	out->map_path = NULL;

	char *json = read_file(path);
	if (!json) {
		fprintf(stderr, "config_load: failed to read %s\n", path);
		return false;
	}

	char strbuf[256];

	out->window.width = extract_int(json, "width");
	out->window.height = extract_int(json, "height");
	extract_string(json, "title", strbuf, sizeof(strbuf));
	out->window.title = strdup(strbuf);

	extract_string(json, "font_path", strbuf, sizeof(strbuf));
	out->assets.font_path = strdup(strbuf);
	out->assets.font_size = extract_int(json, "font_size");
	extract_string(json, "texture_directory", strbuf, sizeof(strbuf));
	out->assets.texture_directory = strdup(strbuf);

	if (extract_string(json, "map_path", strbuf, sizeof(strbuf))) {
		out->map_path = strdup(strbuf);
	}

	out->player.start_x = extract_double(json, "start_x");
	out->player.start_y = extract_double(json, "start_y");
	out->player.start_dir_x = extract_double(json, "start_dir_x");
	out->player.start_dir_y = extract_double(json, "start_dir_y");
	out->player.plane_x = extract_double(json, "plane_x");
	out->player.plane_y = extract_double(json, "plane_y");
	out->player.start_z = extract_double(json, "start_z");

	out->input.mouse_sensitivity = extract_double(json, "mouse_sensitivity");
	out->gameplay.move_speed_multiplier = extract_double(json, "move_speed_multiplier");
	out->gameplay.fly_speed = extract_double(json, "fly_speed");
	out->gameplay.min_camera_z = extract_double(json, "min_camera_z");
	out->gameplay.max_camera_z = extract_double(json, "max_camera_z");
	out->gameplay.render_distance = extract_double(json, "render_distance");

	free(json);
	return true;
}

void config_free(GameConfig *cfg)
{
	if (!cfg) {
		return;
	}

	free((void *)cfg->window.title);
	free((void *)cfg->assets.font_path);
	free((void *)cfg->assets.texture_directory);
	free((void *)cfg->map_path);

	cfg->window.title = NULL;
	cfg->assets.font_path = NULL;
	cfg->assets.texture_directory = NULL;
	cfg->map_path = NULL;
}
