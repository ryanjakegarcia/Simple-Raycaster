#include "engine.h"

#include <math.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "assets.h"
#include "render.h"
#include "world.h"

#ifndef BUILD_VARIANT
#define BUILD_VARIANT "unknown"
#endif

#define OVERLAY_CACHE_SLOTS 13

enum OverlaySlot {
	OVERLAY_SLOT_FPS = 0,
	OVERLAY_SLOT_AVG_FPS,
	OVERLAY_SLOT_POS,
	OVERLAY_SLOT_DIR,
	OVERLAY_SLOT_YAW,
	OVERLAY_SLOT_PITCH,
	OVERLAY_SLOT_CELL,
	OVERLAY_SLOT_RENDER_DIST,
	OVERLAY_SLOT_FRAME,
	OVERLAY_SLOT_NOCLIP,
	OVERLAY_SLOT_CAM_Z,
	OVERLAY_SLOT_MAP,
	OVERLAY_SLOT_RESOLUTION
};

typedef struct OverlayTextCache {
	SDL_Surface *surfaces[OVERLAY_CACHE_SLOTS];
	char texts[OVERLAY_CACHE_SLOTS][320];
} OverlayTextCache;

#define BENCHMARK_MAX_WAYPOINTS 12
#define BENCHMARK_MAX_SAMPLES 64

typedef struct BenchmarkSample {
	double elapsedSec;
	double fps;
	double frameMsAvg;
	double frameMsMin;
	double frameMsMax;
} BenchmarkSample;

typedef struct BenchmarkState {
	bool active;
	bool aborted;
	double durationLimitSec;
	double elapsedSec;
	double moveSpeed;
	double fixedRenderDistance;
	double fixedPitch;
	double fixedCameraZ;
	double savedRenderDistance;
	double savedRenderScale;
	double savedPitch;
	double savedCameraZ;
	bool savedDebugMode;
	bool savedAdaptiveScaleEnabled;
	double waypoints[BENCHMARK_MAX_WAYPOINTS][2];
	int waypointCount;
	int segmentIndex;
	double *frameTimes;
	size_t frameTimeCount;
	size_t frameTimeCap;
	double secAccumSec;
	double secAccumMs;
	double secMinMs;
	double secMaxMs;
	unsigned long long secFrames;
	BenchmarkSample samples[BENCHMARK_MAX_SAMPLES];
	int sampleCount;
} BenchmarkState;

static BenchmarkState gBenchmark;
static int gBenchmarkBatchTotal = 0;
static int gBenchmarkBatchRemaining = 0;

static void benchmark_start(GameState *state, BenchmarkState *bench);

static void get_binary_sha256(char *out, size_t outSize)
{
	if (!out || outSize == 0) {
		return;
	}

	snprintf(out, outSize, "unknown");
	FILE *fp = popen("sha256sum /proc/self/exe 2>/dev/null", "r");
	if (!fp) {
		return;
	}

	char line[256];
	if (fgets(line, sizeof(line), fp)) {
		char hash[129];
		if (sscanf(line, "%128s", hash) == 1) {
			hash[64] = '\0';
			if (strlen(hash) >= 16) {
				snprintf(out, outSize, "%s", hash);
			}
		}
	}

	pclose(fp);
}

static int clamp_render_dimension(int dim, double scale)
{
	if (dim < 1) {
		return 1;
	}

	int out = (int)lrint((double)dim * scale);
	if (out < 160) out = 160;
	if (out > dim) out = dim;
	return out;
}

static bool reallocate_render_targets(GameState *state, int windowWidth, int windowHeight, double renderScale)
{
	if (!state || windowWidth < 1 || windowHeight < 1) {
		return false;
	}

	int renderWidth = clamp_render_dimension(windowWidth, renderScale);
	int renderHeight = clamp_render_dimension(windowHeight, renderScale);

	Uint32 *newBuffer = malloc((size_t)renderWidth * (size_t)renderHeight * sizeof(*newBuffer));
	double *newZBuffer = malloc((size_t)renderWidth * sizeof(*newZBuffer));
	if (!newBuffer || !newZBuffer) {
		free(newBuffer);
		free(newZBuffer);
		return false;
	}

	SDL_Surface *newRenderSurface = SDL_CreateRGBSurfaceWithFormatFrom(
		newBuffer,
		renderWidth,
		renderHeight,
		32,
		renderWidth * (int)sizeof(*newBuffer),
		SDL_PIXELFORMAT_ARGB8888
	);
	if (!newRenderSurface) {
		free(newBuffer);
		free(newZBuffer);
		return false;
	}
	SDL_SetSurfaceBlendMode(newRenderSurface, SDL_BLENDMODE_NONE);

	if (state->renderSurface) {
		SDL_FreeSurface(state->renderSurface);
	}
	free(state->buffer);
	free(state->zbuffer);

	state->canvas = SDL_GetWindowSurface(state->window);
	state->windowWidth = windowWidth;
	state->windowHeight = windowHeight;
	state->renderScale = renderScale;
	state->renderWidth = renderWidth;
	state->renderHeight = renderHeight;
	state->buffer = newBuffer;
	state->zbuffer = newZBuffer;
	state->renderSurface = newRenderSurface;

	return true;
}

static int compare_double_asc(const void *a, const void *b)
{
	const double da = *(const double *)a;
	const double db = *(const double *)b;
	if (da < db) return -1;
	if (da > db) return 1;
	return 0;
}

static int nearest_empty_tile_index(const WorldTile *tiles, int tileCount, double x, double y)
{
	int best = -1;
	double bestDist = 0.0;
	for (int i = 0; i < tileCount; i++) {
		double dx = ((double)tiles[i].x + 0.5) - x;
		double dy = ((double)tiles[i].y + 0.5) - y;
		double d2 = dx * dx + dy * dy;
		if (best < 0 || d2 < bestDist) {
			best = i;
			bestDist = d2;
		}
	}
	return best;
}

static void benchmark_append_frame_time(BenchmarkState *bench, double frameMs)
{
	if (!bench) {
		return;
	}

	if (bench->frameTimeCount == bench->frameTimeCap) {
		size_t nextCap = (bench->frameTimeCap == 0) ? 4096 : bench->frameTimeCap * 2;
		double *next = realloc(bench->frameTimes, nextCap * sizeof(*next));
		if (!next) {
			return;
		}
		bench->frameTimes = next;
		bench->frameTimeCap = nextCap;
	}

	bench->frameTimes[bench->frameTimeCount++] = frameMs;
}

static void benchmark_record_sample_if_needed(BenchmarkState *bench)
{
	if (!bench || bench->secAccumSec < 1.0 || bench->sampleCount >= BENCHMARK_MAX_SAMPLES) {
		return;
	}

	BenchmarkSample *s = &bench->samples[bench->sampleCount++];
	s->elapsedSec = bench->elapsedSec;
	s->fps = (bench->secAccumSec > 0.0) ? ((double)bench->secFrames / bench->secAccumSec) : 0.0;
	s->frameMsAvg = (bench->secFrames > 0) ? (bench->secAccumMs / (double)bench->secFrames) : 0.0;
	s->frameMsMin = (bench->secFrames > 0) ? bench->secMinMs : 0.0;
	s->frameMsMax = (bench->secFrames > 0) ? bench->secMaxMs : 0.0;

	bench->secAccumSec = 0.0;
	bench->secAccumMs = 0.0;
	bench->secFrames = 0;
	bench->secMinMs = 0.0;
	bench->secMaxMs = 0.0;
}

static void benchmark_collect_metrics(BenchmarkState *bench, double frameTimeSec)
{
	if (!bench || !bench->active) {
		return;
	}

	const double frameMs = frameTimeSec * 1000.0;
	benchmark_append_frame_time(bench, frameMs);

	bench->elapsedSec += frameTimeSec;
	bench->secAccumSec += frameTimeSec;
	bench->secAccumMs += frameMs;
	bench->secFrames += 1;
	if (bench->secFrames == 1) {
		bench->secMinMs = frameMs;
		bench->secMaxMs = frameMs;
	} else {
		if (frameMs < bench->secMinMs) bench->secMinMs = frameMs;
		if (frameMs > bench->secMaxMs) bench->secMaxMs = frameMs;
	}

	benchmark_record_sample_if_needed(bench);
}

static void benchmark_clear(BenchmarkState *bench)
{
	if (!bench) {
		return;
	}

	free(bench->frameTimes);
	memset(bench, 0, sizeof(*bench));
	bench->durationLimitSec = 30.0;
	bench->moveSpeed = 2.2;
	bench->fixedRenderDistance = 12.0;
	bench->fixedPitch = 0.0;
	bench->fixedCameraZ = 0.0;
}

static void benchmark_emit_report(
	FILE *f,
	const GameState *state,
	const BenchmarkState *bench,
	const char *binarySha256,
	double avgFps,
	double minFps,
	double maxFps,
	double avgFrameMs,
	double p95,
	double p99
)
{
	if (!f || !state || !bench) {
		return;
	}

	fprintf(f, "section,key,value\n");
	fprintf(f, "summary,status,%s\n", bench->aborted ? "aborted" : "completed");
	fprintf(f, "summary,build_variant,%s\n", BUILD_VARIANT);
	fprintf(f, "summary,build_binary_sha256,%s\n", binarySha256 ? binarySha256 : "unknown");
	fprintf(f, "summary,map,%s\n", (state->map_count > 0) ? state->map_paths[state->current_map_index] : "(none)");
	fprintf(f, "summary,resolution,%dx%d\n", state->windowWidth, state->windowHeight);
	fprintf(f, "summary,render_distance,%.1f\n", bench->fixedRenderDistance);
	fprintf(f, "summary,duration_sec,%.3f\n", bench->elapsedSec);
	fprintf(f, "summary,frames,%zu\n", bench->frameTimeCount);
	fprintf(f, "summary,avg_fps,%.3f\n", avgFps);
	fprintf(f, "summary,min_fps,%.3f\n", minFps);
	fprintf(f, "summary,max_fps,%.3f\n", maxFps);
	fprintf(f, "summary,avg_frametime_ms,%.3f\n", avgFrameMs);
	fprintf(f, "summary,p95_frametime_ms,%.3f\n", p95);
	fprintf(f, "summary,p99_frametime_ms,%.3f\n", p99);

	fprintf(f, "\n");
	fprintf(f, "per_second,second,fps,avg_frame_ms,min_frame_ms,max_frame_ms\n");
	for (int i = 0; i < bench->sampleCount; i++) {
		fprintf(
			f,
			"per_second,%.3f,%.3f,%.3f,%.3f,%.3f\n",
			bench->samples[i].elapsedSec,
			bench->samples[i].fps,
			bench->samples[i].frameMsAvg,
			bench->samples[i].frameMsMin,
			bench->samples[i].frameMsMax
		);
	}
}

static void benchmark_write_report(const GameState *state, const BenchmarkState *bench)
{
	if (!state || !bench || bench->frameTimeCount == 0) {
		return;
	}

	if (mkdir("benchmarks", 0755) != 0 && errno != EEXIST) {
		fprintf(stderr, "benchmark: failed to create benchmarks directory\n");
		return;
	}

	double *sorted = malloc(bench->frameTimeCount * sizeof(*sorted));
	if (!sorted) {
		fprintf(stderr, "benchmark: failed to allocate summary buffer\n");
		return;
	}
	memcpy(sorted, bench->frameTimes, bench->frameTimeCount * sizeof(*sorted));
	qsort(sorted, bench->frameTimeCount, sizeof(*sorted), compare_double_asc);

	double totalMs = 0.0;
	double minMs = sorted[0];
	double maxMs = sorted[bench->frameTimeCount - 1];
	for (size_t i = 0; i < bench->frameTimeCount; i++) {
		totalMs += bench->frameTimes[i];
	}

	const double avgFrameMs = totalMs / (double)bench->frameTimeCount;
	const double avgFps = (bench->elapsedSec > 0.0) ? ((double)bench->frameTimeCount / bench->elapsedSec) : 0.0;
	const double minFps = (maxMs > 0.0) ? (1000.0 / maxMs) : 0.0;
	const double maxFps = (minMs > 0.0) ? (1000.0 / minMs) : 0.0;
	const size_t idx95 = (size_t)floor(((double)bench->frameTimeCount - 1.0) * 0.95);
	const size_t idx99 = (size_t)floor(((double)bench->frameTimeCount - 1.0) * 0.99);
	const double p95 = sorted[idx95];
	const double p99 = sorted[idx99];
	char binarySha256[80];
	char shortSha[13];
	get_binary_sha256(binarySha256, sizeof(binarySha256));
	if (strlen(binarySha256) >= 12) {
		memcpy(shortSha, binarySha256, 12);
		shortSha[12] = '\0';
	} else {
		snprintf(shortSha, sizeof(shortSha), "unknown");
	}

	FILE *latest = fopen("benchmarks/latest.csv", "w");
	if (!latest) {
		fprintf(stderr, "benchmark: failed to open benchmarks/latest.csv\n");
		free(sorted);
		return;
	}
	benchmark_emit_report(latest, state, bench, binarySha256, avgFps, minFps, maxFps, avgFrameMs, p95, p99);
	fclose(latest);

	char timestampPath[128];
	time_t now = time(NULL);
	struct tm nowTm;
	if (localtime_r(&now, &nowTm) != NULL) {
		snprintf(
			timestampPath,
			sizeof(timestampPath),
			"benchmarks/run_%s_%s_%04d%02d%02d_%02d%02d%02d.csv",
			BUILD_VARIANT,
			shortSha,
			nowTm.tm_year + 1900,
			nowTm.tm_mon + 1,
			nowTm.tm_mday,
			nowTm.tm_hour,
			nowTm.tm_min,
			nowTm.tm_sec
		);
	} else {
		snprintf(
			timestampPath,
			sizeof(timestampPath),
			"benchmarks/run_%s_%s_unix_%lld.csv",
			BUILD_VARIANT,
			shortSha,
			(long long)now
		);
	}

	FILE *run = fopen(timestampPath, "w");
	if (run) {
		benchmark_emit_report(run, state, bench, binarySha256, avgFps, minFps, maxFps, avgFrameMs, p95, p99);
		fclose(run);
	} else {
		fprintf(stderr, "benchmark: failed to open %s\n", timestampPath);
	}

	free(sorted);

	fprintf(
		stderr,
		"benchmark: wrote benchmarks/latest.csv and %s (%zu frames, %.2fs)\n",
		timestampPath,
		bench->frameTimeCount,
		bench->elapsedSec
	);
}

static void benchmark_build_fixed_path(BenchmarkState *bench, const GameState *state)
{
	if (!bench || !state) {
		return;
	}

	WorldTile emptyTiles[MAP_WIDTH * MAP_HEIGHT];
	int emptyCount = world_get_empty_tiles(emptyTiles, MAP_WIDTH * MAP_HEIGHT);
	if (emptyCount <= 0) {
		bench->waypointCount = 0;
		return;
	}

	const double anchors[][2] = {
		{state->player.xPos, state->player.yPos},
		{1.5, 1.5},
		{(double)MAP_WIDTH - 2.5, 1.5},
		{(double)MAP_WIDTH - 2.5, (double)MAP_HEIGHT - 2.5},
		{1.5, (double)MAP_HEIGHT - 2.5},
		{(double)MAP_WIDTH * 0.5, (double)MAP_HEIGHT * 0.5},
		{(double)MAP_WIDTH * 0.75, (double)MAP_HEIGHT * 0.25},
		{(double)MAP_WIDTH * 0.25, (double)MAP_HEIGHT * 0.75},
		{(double)MAP_WIDTH * 0.5, (double)MAP_HEIGHT * 0.5}
	};

	bench->waypointCount = 0;
	for (size_t i = 0; i < sizeof(anchors) / sizeof(anchors[0]); i++) {
		int idx = nearest_empty_tile_index(emptyTiles, emptyCount, anchors[i][0], anchors[i][1]);
		if (idx < 0) {
			continue;
		}

		double wx = (double)emptyTiles[idx].x + 0.5;
		double wy = (double)emptyTiles[idx].y + 0.5;
		bool duplicate = false;
		for (int j = 0; j < bench->waypointCount; j++) {
			double dx = bench->waypoints[j][0] - wx;
			double dy = bench->waypoints[j][1] - wy;
			if ((dx * dx + dy * dy) < 1e-6) {
				duplicate = true;
				break;
			}
		}
		if (duplicate) {
			continue;
		}

		bench->waypoints[bench->waypointCount][0] = wx;
		bench->waypoints[bench->waypointCount][1] = wy;
		bench->waypointCount += 1;
		if (bench->waypointCount >= BENCHMARK_MAX_WAYPOINTS) {
			break;
		}
	}
}

static void clear_movement_input(GameState *state)
{
	if (!state) {
		return;
	}

	state->input.keyUp = false;
	state->input.keyDown = false;
	state->input.keyLeft = false;
	state->input.keyRight = false;
	state->input.keyFlyUp = false;
	state->input.keyFlyDown = false;
	state->input.dxYaw = 0.0;
	state->input.dxPitch = 0.0;
}

static void benchmark_stop(GameState *state, BenchmarkState *bench, bool aborted)
{
	if (!state || !bench || !bench->active) {
		return;
	}

	benchmark_record_sample_if_needed(bench);
	bench->aborted = aborted;
	bench->active = false;

	state->renderDistance = bench->savedRenderDistance;
	state->player.pitch = bench->savedPitch;
	state->camera_z = bench->savedCameraZ;
	state->debugMode = bench->savedDebugMode;
	state->adaptiveScaleEnabled = bench->savedAdaptiveScaleEnabled;
	if (fabs(state->renderScale - bench->savedRenderScale) > 1e-9) {
		reallocate_render_targets(state, state->windowWidth, state->windowHeight, bench->savedRenderScale);
	}
	clear_movement_input(state);

	benchmark_write_report(state, bench);

	if (aborted) {
		gBenchmarkBatchRemaining = 0;
		gBenchmarkBatchTotal = 0;
		fprintf(stderr, "benchmark: batch aborted\n");
		return;
	}

	if (gBenchmarkBatchRemaining > 1) {
		gBenchmarkBatchRemaining -= 1;
		benchmark_start(state, bench);
		if (bench->active) {
			int completed = gBenchmarkBatchTotal - gBenchmarkBatchRemaining;
			fprintf(
				stderr,
				"benchmark: auto-started batch run %d/%d\n",
				completed + 1,
				gBenchmarkBatchTotal
			);
		} else {
			gBenchmarkBatchRemaining = 0;
			gBenchmarkBatchTotal = 0;
		}
	} else {
		gBenchmarkBatchRemaining = 0;
		gBenchmarkBatchTotal = 0;
		fprintf(stderr, "benchmark: batch completed\n");
	}
}

static void benchmark_start(GameState *state, BenchmarkState *bench)
{
	if (!state || !bench || bench->active) {
		return;
	}

	benchmark_clear(bench);
	benchmark_build_fixed_path(bench, state);
	if (bench->waypointCount < 2) {
		fprintf(stderr, "benchmark: not enough waypoints on current map\n");
		return;
	}

	bench->savedRenderDistance = state->renderDistance;
	bench->savedRenderScale = state->renderScale;
	bench->savedPitch = state->player.pitch;
	bench->savedCameraZ = state->camera_z;
	bench->savedDebugMode = state->debugMode;
	bench->savedAdaptiveScaleEnabled = state->adaptiveScaleEnabled;

	state->debugMode = false;
	state->adaptiveScaleEnabled = false;
	state->renderDistance = bench->fixedRenderDistance;
	state->player.pitch = bench->fixedPitch;
	state->camera_z = bench->fixedCameraZ;
	state->renderScaleCooldownSec = 0.0;
	if (fabs(state->renderScale - 1.0) > 1e-9) {
		if (!reallocate_render_targets(state, state->windowWidth, state->windowHeight, 1.0)) {
			fprintf(stderr, "benchmark: failed to set fixed render scale\n");
			state->adaptiveScaleEnabled = bench->savedAdaptiveScaleEnabled;
			state->debugMode = bench->savedDebugMode;
			return;
		}
	}
	state->player.xPos = bench->waypoints[0][0];
	state->player.yPos = bench->waypoints[0][1];
	clear_movement_input(state);

	bench->active = true;
	bench->segmentIndex = 0;
	fprintf(stderr, "benchmark: started (auto stop at 30s or end of path)\n");
}

static void benchmark_update_camera(GameState *state, BenchmarkState *bench)
{
	if (!state || !bench || !bench->active) {
		return;
	}

	state->renderDistance = bench->fixedRenderDistance;
	state->player.pitch = bench->fixedPitch;
	state->camera_z = bench->fixedCameraZ;

	if (bench->elapsedSec >= bench->durationLimitSec || bench->segmentIndex >= bench->waypointCount - 1) {
		benchmark_stop(state, bench, false);
		return;
	}

	double targetX = bench->waypoints[bench->segmentIndex + 1][0];
	double targetY = bench->waypoints[bench->segmentIndex + 1][1];
	double dx = targetX - state->player.xPos;
	double dy = targetY - state->player.yPos;
	double dist = sqrt(dx * dx + dy * dy);

	if (dist < 1e-6) {
		bench->segmentIndex += 1;
		return;
	}

	double step = bench->moveSpeed * state->timing.frameTime;
	if (step >= dist) {
		state->player.xPos = targetX;
		state->player.yPos = targetY;
		bench->segmentIndex += 1;
	} else {
		double inv = 1.0 / dist;
		state->player.xPos += dx * inv * step;
		state->player.yPos += dy * inv * step;
	}

	double dirLen = sqrt(dx * dx + dy * dy);
	if (dirLen > 1e-6) {
		state->player.xDir = dx / dirLen;
		state->player.yDir = dy / dirLen;
		state->player.xPlane = -state->player.yDir * 0.66;
		state->player.yPlane = state->player.xDir * 0.66;
	}
}

static void overlay_cache_init(OverlayTextCache *cache)
{
	if (!cache) {
		return;
	}

	for (int i = 0; i < OVERLAY_CACHE_SLOTS; i++) {
		cache->surfaces[i] = NULL;
		cache->texts[i][0] = '\0';
	}
}

static void overlay_cache_free(OverlayTextCache *cache)
{
	if (!cache) {
		return;
	}

	for (int i = 0; i < OVERLAY_CACHE_SLOTS; i++) {
		if (cache->surfaces[i]) {
			SDL_FreeSurface(cache->surfaces[i]);
			cache->surfaces[i] = NULL;
		}
		cache->texts[i][0] = '\0';
	}
}

static bool draw_cached_text(
	SDL_Surface *canvas,
	TTF_Font *font,
	OverlayTextCache *cache,
	int slot,
	int x,
	int y,
	const char *text,
	SDL_Color color
)
{
	if (!canvas || !font || !cache || !text) {
		return false;
	}
	if (slot < 0 || slot >= OVERLAY_CACHE_SLOTS) {
		return false;
	}

	if (!cache->surfaces[slot] || strcmp(cache->texts[slot], text) != 0) {
		SDL_Surface *newSurface = TTF_RenderUTF8_Blended(font, text, color);
		if (!newSurface) {
			return false;
		}

		if (cache->surfaces[slot]) {
			SDL_FreeSurface(cache->surfaces[slot]);
		}
		cache->surfaces[slot] = newSurface;
		snprintf(cache->texts[slot], sizeof(cache->texts[slot]), "%s", text);
	}

	SDL_Rect dst = {x, y, cache->surfaces[slot]->w, cache->surfaces[slot]->h};
	return SDL_BlitSurface(cache->surfaces[slot], NULL, canvas, &dst) == 0;
}

static void cycle_map(GameState *state, int direction)
{
	if (!state || state->map_count <= 0) {
		return;
	}

	int next = state->current_map_index + direction;
	if (next < 0) {
		next = state->map_count - 1;
	}
	if (next >= state->map_count) {
		next = 0;
	}

	if (game_state_load_map_path(state, state->map_paths[next], true)) {
		state->current_map_index = next;
		fprintf(stderr, "loaded map: %s\n", state->map_paths[next]);
	} else {
		fprintf(stderr, "failed to load map: %s\n", state->map_paths[next]);
	}
}

static void handle_events(GameState *state)
{
	state->input.dxYaw = 0.0;
	state->input.dxPitch = 0.0;
	SDL_Event event;
	while(SDL_PollEvent(&event))
	{
		if (gBenchmark.active) {
			if (event.type == SDL_QUIT) {
				state->done = true;
				continue;
			}
			if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
				benchmark_stop(state, &gBenchmark, true);
				continue;
			}
			if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
				int newWindowHeight, newWindowWidth;
				SDL_GetWindowSize(state->window, &newWindowWidth, &newWindowHeight);
				if (!reallocate_render_targets(state, newWindowWidth, newWindowHeight, state->renderScale)) {
					state->done = true;
					continue;
				}
			}
			continue;
		}

		switch(event.type)
		{
			case SDL_QUIT:
				state->done = true;
				break;
			case SDL_KEYDOWN:
				switch(event.key.keysym.sym)
				{
					case SDLK_F6:
						if (!gBenchmark.active) {
							gBenchmarkBatchTotal = 5;
							gBenchmarkBatchRemaining = 5;
							benchmark_start(state, &gBenchmark);
							if (gBenchmark.active) {
								fprintf(stderr, "benchmark: batch run 1/%d\n", gBenchmarkBatchTotal);
							} else {
								gBenchmarkBatchTotal = 0;
								gBenchmarkBatchRemaining = 0;
							}
						}
						break;
					case SDLK_UP:     state->input.keyUp = true; break;
					case SDLK_w:      state->input.keyUp = true; break;
					case SDLK_DOWN:   state->input.keyDown = true; break;
					case SDLK_s:      state->input.keyDown = true; break;
					case SDLK_a:      state->input.keyLeft = true; break;
					case SDLK_LEFT:   state->input.keyLeft = true; break;
					case SDLK_d:      state->input.keyRight = true; break;
					case SDLK_RIGHT:  state->input.keyRight = true; break;
					case SDLK_SPACE:  state->input.keyFlyUp = true; break;
					case SDLK_LSHIFT: state->input.keyFlyDown = true; break;
					case SDLK_RSHIFT: state->input.keyFlyDown = true; break;
					case SDLK_n:      state->noclip = !state->noclip; break;
					case SDLK_LEFTBRACKET: cycle_map(state, -1); break;
					case SDLK_RIGHTBRACKET: cycle_map(state, 1); break;
					case SDLK_ESCAPE: state->done = true; break;
					case SDLK_BACKQUOTE: state->debugMode = !state->debugMode; break;
					case SDLK_TAB:
						state->input.relMouse = !state->input.relMouse;
						SDL_SetRelativeMouseMode(state->input.relMouse);
						SDL_SetWindowGrab(state->window, state->input.relMouse);
						break;
				}
				break;
			case SDL_KEYUP:
				switch(event.key.keysym.sym)
				{
					case SDLK_UP:   state->input.keyUp = false; break;
					case SDLK_w:    state->input.keyUp = false; break;
					case SDLK_DOWN: state->input.keyDown = false; break;
					case SDLK_s:    state->input.keyDown = false; break;
					case SDLK_a:    state->input.keyLeft = false; break;
					case SDLK_LEFT: state->input.keyLeft = false; break;
					case SDLK_d:    state->input.keyRight = false; break;
					case SDLK_RIGHT: state->input.keyRight = false; break;
					case SDLK_SPACE:  state->input.keyFlyUp = false; break;
					case SDLK_LSHIFT: state->input.keyFlyDown = false; break;
					case SDLK_RSHIFT: state->input.keyFlyDown = false; break;
				}
				break;
			case SDL_MOUSEMOTION:
				state->input.dxYaw += event.motion.xrel * state->input.mouseSensitivity;
				state->input.dxPitch += event.motion.yrel * state->input.mouseSensitivity;
				break;
			case SDL_MOUSEWHEEL:
				state->renderDistance += (double)event.wheel.y * 1.0;
				if (state->renderDistance < 4.0) state->renderDistance = 4.0;
				if (state->renderDistance > 64.0) state->renderDistance = 64.0;
				break;
			case SDL_WINDOWEVENT:
				switch(event.window.event)
				{
					case SDL_WINDOWEVENT_SIZE_CHANGED: {
                        int newWindowHeight, newWindowWidth;
						SDL_GetWindowSize(state->window, &newWindowWidth, &newWindowHeight);
						if (!reallocate_render_targets(state, newWindowWidth, newWindowHeight, state->renderScale)) {
                            state->done = true;
                            break;
                        }
                    }
						break;
				}
				break;
		}
	}

}

static void update_timing(GameState *state)
{
	state->timing.prevTime = state->timing.time;
	state->timing.time = SDL_GetTicks64();
	state->timing.frameTime = (state->timing.time - state->timing.prevTime) / 1000.0;
	state->timing.fps = (state->timing.frameTime > 0.0) ? (1.0 / state->timing.frameTime) : 0.0;
	state->timing.frameCount += 1;
	state->timing.totalFrameTime += state->timing.frameTime;
	state->timing.fpsSampleFrames += 1;
	state->timing.fpsSampleTime += state->timing.frameTime;
	if(state->timing.totalFrameTime > 0.0)
	{
		state->timing.avgFps = state->timing.frameCount / state->timing.totalFrameTime;
	}

	if (state->timing.fpsSampleTime >= 1.0) {
		if (state->timing.fpsSampleTime > 0.0) {
			state->timing.fpsDisplay = (double)state->timing.fpsSampleFrames / state->timing.fpsSampleTime;
		}
		state->timing.avgFpsDisplay = floor(state->timing.avgFps + 0.5);
		state->timing.fpsSampleFrames = 0;
		state->timing.fpsSampleTime = 0.0;
	}

	if (state->timing.fpsDisplay <= 0.0) {
		state->timing.fpsDisplay = state->timing.fps;
	}
	if (state->timing.avgFpsDisplay <= 0.0) {
		state->timing.avgFpsDisplay = floor(state->timing.avgFps + 0.5);
	}

	benchmark_collect_metrics(&gBenchmark, state->timing.frameTime);

	if (state->adaptiveScaleEnabled && !gBenchmark.active) {
		if (state->renderScaleCooldownSec > 0.0) {
			state->renderScaleCooldownSec -= state->timing.frameTime;
			if (state->renderScaleCooldownSec < 0.0) state->renderScaleCooldownSec = 0.0;
		}

		double nextScale = state->renderScale;
		if (state->renderScaleCooldownSec <= 0.0) {
			const double dt = state->timing.frameTime;
			if (dt > 0.024 && state->renderScale > 0.60) {
				nextScale = state->renderScale - 0.10;
			} else if (dt < 0.016 && state->renderScale < 1.0) {
				nextScale = state->renderScale + 0.10;
			}

			if (nextScale < 0.60) nextScale = 0.60;
			if (nextScale > 1.0) nextScale = 1.0;
			nextScale = floor(nextScale * 10.0 + 0.5) / 10.0;

			if (fabs(nextScale - state->renderScale) > 1e-9) {
				if (reallocate_render_targets(state, state->windowWidth, state->windowHeight, nextScale)) {
					state->renderScaleCooldownSec = 0.75;
				}
			}
		}
	}
}

static void update_player(GameState *state)
{
	if (gBenchmark.active) {
		return;
	}

	double moveSpeed = state->timing.frameTime * state->timing.moveSpeedMultiplier;

	if(state->input.keyUp)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos + state->player.xDir * moveSpeed), (int)state->player.yPos))
			state->player.xPos += state->player.xDir * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos + state->player.yDir * moveSpeed)))
			state->player.yPos += state->player.yDir * moveSpeed;
	}

	if(state->input.keyDown)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos - state->player.xDir * moveSpeed), (int)state->player.yPos))
			state->player.xPos -= state->player.xDir * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos - state->player.yDir * moveSpeed)))
			state->player.yPos -= state->player.yDir * moveSpeed;
	}

	if(state->input.keyLeft)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos - state->player.xPlane * moveSpeed), (int)state->player.yPos))
			state->player.xPos -= state->player.xPlane * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos - state->player.yPlane * moveSpeed)))
			state->player.yPos -= state->player.yPlane * moveSpeed;
	}

	if(state->input.keyRight)
	{
		if(state->noclip || !world_is_blocking((int)(state->player.xPos + state->player.xPlane * moveSpeed), (int)state->player.yPos))
			state->player.xPos += state->player.xPlane * moveSpeed;
		if(state->noclip || !world_is_blocking((int)state->player.xPos, (int)(state->player.yPos + state->player.yPlane * moveSpeed)))
			state->player.yPos += state->player.yPlane * moveSpeed;
	}

	if(state->input.dxYaw != 0.0)
	{
		double yawSin = sin(state->input.dxYaw);
		double yawCos = cos(state->input.dxYaw);
		double prevXDir = state->player.xDir;
		state->player.xDir = state->player.xDir * yawCos - state->player.yDir * yawSin;
		state->player.yDir = prevXDir * yawSin + state->player.yDir * yawCos;

		double prevXPlane = state->player.xPlane;
		state->player.xPlane = state->player.xPlane * yawCos - state->player.yPlane * yawSin;
		state->player.yPlane = prevXPlane * yawSin + state->player.yPlane * yawCos;
	}

	if(state->input.dxPitch != 0.0)
	{
		state->player.pitch += state->input.dxPitch;
	}

	if (state->noclip) {
		double flyStep = state->timing.frameTime * state->flySpeed;
		double floorMin = (state->minCameraZ < 0.0) ? 0.0 : state->minCameraZ;
		if (state->input.keyFlyUp) {
			state->camera_z += flyStep;
		}
		if (state->input.keyFlyDown) {
			state->camera_z -= flyStep;
		}
		if (state->camera_z < floorMin) state->camera_z = floorMin;
		if (state->camera_z > state->maxCameraZ) state->camera_z = state->maxCameraZ;
	}
}

static void render_frame(GameState *state, bool *textRenderErrorLogged, OverlayTextCache *overlayCache)
{
	render_floor_ceiling(
		state->buffer,
		state->renderWidth,
		state->renderHeight,
		state->player.xPos,
		state->player.yPos,
		state->player.xDir,
		state->player.yDir,
		state->player.xPlane,
		state->player.yPlane,
		state->camera_z,
		state->player.pitch,
		state->renderDistance,
		state->textures
	);

	render_walls(
		state->buffer,
		state->renderWidth,
		state->renderHeight,
		state->player.xPos,
		state->player.yPos,
		state->player.xDir,
		state->player.yDir,
		state->player.xPlane,
		state->player.yPlane,
		state->camera_z,
		state->player.pitch,
		state->renderDistance,
		state->textures,
		state->zbuffer
	);

	render_sprites(
		state->buffer,
		state->renderWidth,
		state->renderHeight,
		state->player.xPos,
		state->player.yPos,
		state->player.xDir,
		state->player.yDir,
		state->player.xPlane,
		state->player.yPlane,
		state->camera_z,
		state->player.pitch,
		state->renderDistance,
		state->sprites,
		state->sprite_count,
		state->textures,
		state->zbuffer
	);

	char fpsText[64];
	char avgFpsText[64];
	snprintf(fpsText, sizeof(fpsText), "FPS: %.1f", state->timing.fpsDisplay);
	snprintf(avgFpsText, sizeof(avgFpsText), "AVG FPS: %.0f", state->timing.avgFpsDisplay);

	blit_composite_buffer(state->canvas, state->renderSurface);

	SDL_Color white = {255, 255, 255, 255};
	int lineSkip = TTF_FontLineSkip(state->font);
	bool textOk = true;
	if (!gBenchmark.active) {
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_FPS, 12, 12, fpsText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_AVG_FPS, 12, 12 + lineSkip, avgFpsText, white) && textOk;
		if(!textOk && !*textRenderErrorLogged)
		{
			fprintf(stderr, "assets_draw_text failed; text overlay may be missing\n");
			*textRenderErrorLogged = true;
		}
	}

	if(state->debugMode && !gBenchmark.active)
	{
		int debugY = 12 + lineSkip * 2;
		char posText[64];
		char dirText[64];
		char yawText[64];
		char pitchText[64];
		char cellText[64];
		char frameTimeText[64];
		char mapText[320];
		char resolutionText[64];
		char noclipText[32];
		char cameraZText[64];
		char renderDistText[64];
		snprintf(posText, sizeof(posText), "Pos: (%.1f, %.1f)", state->player.xPos, state->player.yPos);
		snprintf(dirText, sizeof(dirText), "Dir: (%.2f, %.2f)", state->player.xDir, state->player.yDir);
		snprintf(yawText, sizeof(yawText), "Yaw: %.1f deg", atan2(state->player.yDir, state->player.xDir) * 57.29577951308232);
		snprintf(pitchText, sizeof(pitchText), "Pitch: %.3f", state->player.pitch);
		snprintf(cellText, sizeof(cellText), "Cell: [%d, %d]", (int)state->player.xPos, (int)state->player.yPos);
		snprintf(frameTimeText, sizeof(frameTimeText), "Frame: %.1f ms", state->timing.frameTime * 1000.0);
		snprintf(noclipText, sizeof(noclipText), "Noclip: %s", state->noclip ? "ON" : "OFF");
		snprintf(cameraZText, sizeof(cameraZText), "CamZ: %.2f", state->camera_z);
		snprintf(renderDistText, sizeof(renderDistText), "Render Dist: %.1f", state->renderDistance);
		snprintf(resolutionText, sizeof(resolutionText), "Res: %dx%d", state->windowWidth, state->windowHeight);
		if (state->map_count > 0 && state->current_map_index >= 0 && state->current_map_index < state->map_count) {
			snprintf(
				mapText,
				sizeof(mapText),
				"Map: %s (%d/%d)",
				state->map_paths[state->current_map_index],
				state->current_map_index + 1,
				state->map_count
			);
		} else {
			snprintf(mapText, sizeof(mapText), "Map: (none)");
		}
		int timingY = 12 + lineSkip * 8;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_POS, 12, debugY, posText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_DIR, 12, debugY + lineSkip, dirText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_YAW, 12, debugY + lineSkip * 2, yawText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_PITCH, 12, debugY + lineSkip * 3, pitchText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_CELL, 12, debugY + lineSkip * 4, cellText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_RENDER_DIST, 12, debugY + lineSkip * 5, renderDistText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_FRAME, 12, timingY, frameTimeText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_NOCLIP, 12, timingY + lineSkip, noclipText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_CAM_Z, 12, timingY + lineSkip * 2, cameraZText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_MAP, 12, timingY + lineSkip * 3, mapText, white) && textOk;
		textOk = draw_cached_text(state->canvas, state->font, overlayCache, OVERLAY_SLOT_RESOLUTION, 12, timingY + lineSkip * 4, resolutionText, white) && textOk;
		if(!textOk && !*textRenderErrorLogged)
		{
			fprintf(stderr, "assets_draw_text failed; text overlay may be missing\n");
			*textRenderErrorLogged = true;
		}
	}

	SDL_UpdateWindowSurface(state->window);
}

void engine_run(GameState *state)
{
	bool textRenderErrorLogged = false;
	OverlayTextCache overlayCache;
	overlay_cache_init(&overlayCache);
	benchmark_clear(&gBenchmark);
	SDL_SetRelativeMouseMode(state->input.relMouse);

	while(!state->done)
	{
		handle_events(state);
        if(state->done) break;
		update_timing(state);
		benchmark_update_camera(state, &gBenchmark);
		render_frame(state, &textRenderErrorLogged, &overlayCache);
		update_player(state);
	}

	if (gBenchmark.active) {
		benchmark_stop(state, &gBenchmark, true);
	}
	benchmark_clear(&gBenchmark);

	overlay_cache_free(&overlayCache);
}
