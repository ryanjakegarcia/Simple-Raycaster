# Raycaster Engine

A C-based raycasting engine built with SDL2, featuring perspective-correct rendering, layered walls, free pitch, and sprite support.

## Project Description

This is a real-time 3D engine using the raycasting technique (similar to classic Wolfenstein 3D). The engine renders textured walls from a first-person perspective, supports variable wall heights via layered map manifests, and includes sprite rendering and free vertical look.

## Features

- **Raycasting Renderer**: DDA-based raycasting with distance-checked z-buffer
- **Layered Walls**: Per-tile wall heights via map manifest z-levels
- **Pitch Control**: Full mouse Y-axis look up/down with perspective correction
- **Sprite System**: Billboarded sprites with depth sorting and pitch alignment
- **Textured Surfaces**: 8 swappable texture slots for walls, floors, ceilings
- **Perspective-Correct Rendering**: Eliminates distortion at extreme pitch angles
- **JSON Map Format**: Structured map manifests with layers, entities, and spawn points

## Dependencies

- **SDL2**: Graphics and input
- **SDL2_image**: PNG texture loading
- **SDL2_ttf**: FPS overlay text rendering
- **libpng**: PNG support

### Ubuntu/Debian
```bash
sudo apt-get install libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev
```

## Building

```bash
make
```

Binary output: `bin/engine`

Compile flags: `-Wall -Wextra -Wpedantic -Werror`

## Running

```bash
./bin/engine
```

Loads map from `config/engine.json` → `map_path`

## Controls

| Input | Action |
|-------|--------|
| `W` / `↑` | Walk forward |
| `S` / `↓` | Walk backward |
| `A` / `←` | Strafe left |
| `D` / `→` | Strafe right |
| `SPACE` | Fly up (noclip only) |
| `LSHIFT` / `RSHIFT` | Fly down (noclip only) |
| `Mouse X` | Turn left/right |
| `Mouse Y` | Look up/down (pitch) |
| `TAB` | Toggle mouse capture |
| `N` | Toggle noclip mode |
| `[` / `]` | Cycle maps |
| `` ` `` | Toggle debug mode |
| `ESC` | Quit |

## Configuration

**File**: `config/engine.json`

```json
{
  "window": {
    "width": 1280,
    "height": 720,
    "title": "Engine"
  },
  "assets": {
    "font_path": "/path/to/font.ttf",
    "font_size": 18,
    "texture_directory": "images/"
  },
  "map_path": "maps/m1/map.json",
  "player": {
    "start_x": 13.5,
    "start_y": 11.5,
    "start_dir_x": 1.0,
    "start_dir_y": 0.0,
    "plane_x": 0.0,
    "plane_y": 0.66,
    "start_z": 0.0
  },
  "input": {
    "mouse_sensitivity": 0.002
  },
  "gameplay": {
    "move_speed_multiplier": 2.0,
    "fly_speed": 2.0,
    "min_camera_z": -0.75
  }
}
```

## Map Format

Maps are JSON manifests with structured layer and entity data.

**File**: `maps/<name>/map.json`

```json
{
  "default_spawn": {
    "x": 13.5,
    "y": 11.5,
    "z": 0.0
  },
  "layers": [
    {
      "id": "base",
      "type": "walls",
      "grid": "base_layer.txt",
      "z": 0
    },
    {
      "id": "upper",
      "type": "walls",
      "grid": "base_layer.txt",
      "z": 1
    }
  ],
  "entities": [
    {
      "type": "sprite",
      "x": 10.5,
      "y": 10.5,
      "texture_id": 1,
      "size": 0.5
    }
  ]
}
```

### Layer System

Layers define wall height per tile. Layer `z` value is the world-space Z offset. A tile with grids at `z=0` and `z=1` renders as height-2 stacked walls.

**Grid file**: `base_layer.txt` (space-separated tile IDs, 0 = empty)

```
1 1 1 1 2 2 2 1
1 0 0 0 0 0 0 1
1 0 0 3 3 0 0 1
...
```

## File Structure

```
src/
  main.c              - Entry point
  engine.c            - Main loop, event handling, camera updates
  game_state.c/h      - Game state, player/timing/input structures
  render.c/h          - Raycaster, wall/floor/sprite rendering
  world.c/h           - Map loading, layer parsing, tile queries
  assets.c/h          - Texture/font loading
  config_loader.c/h   - JSON config parsing
  config_types.h      - Config structures

config/
  engine.json         - Configuration file

maps/
  m1-m4/              - Map manifests and grids

images/               - PNG texture files
```

## Architecture Notes

### Rendering Pipeline

1. **Floor/Ceiling** (`render_floor_ceiling`): Scanline-based casting. Each scanline calculates distance to a world plane, then steps rays horizontally. Pitch offset applied uniformly per scanline.

2. **Walls** (`render_walls`): Column-based DDA raycasting. Each screen column traces a ray until wall hit. Perpendicular distance stored in z-buffer. Walls rendered at per-tile heights from manifest.

3. **Sprites** (`render_sprites`): Distance-sorted billboarding. Each sprite projects to screen space, then drawn column-by-column behind walls (z-buffer check).

### Pitch Mechanics

- Pitch is unbounded and driven by mouse Y movement
- Applied as screen-space vertical offset: `center = screenCenter - (pitch * windowHeight / 2.0)`
- Affects floor/ceiling and sprite positions, not wall geometry
- Perspective correction prevents distortion

### Layered Heights

`world_get_wall_height(x, y)` sums stacked layers:
- Layer at `z=0`: base height = 1 unit
- Layer at `z=1`: adds 1 unit
- Result: walls render from screen center up by height units

The maximum fly height is derived from the tallest wall stack in the loaded map, not from config.

### Texture Tiling

- **Walls**: Per-unit vertical repeats. Fractional Z coordinate within height unit maps to texture V.
- **Floor/Ceiling**: 1-unit world-space repeats. Fractional world X/Y map directly to texture U/V.

## Development Roadmap

- [ ] Sprite animations/frames
- [ ] Dynamic lighting/shadows
- [ ] Orthogonal map view/editor
- [ ] Asset hot-reload
- [ ] Portal rendering/optimization
- [ ] Enhanced collision/physics
- [ ] Audio system

## Compilation Warnings

Strict flags enabled: `-Wall -Wextra -Wpedantic -Werror`

All warnings must be resolved. See `Makefile` for build details.

## Memory Management

- Config strings freed via `config_free()` on all exit paths
- Textures allocated and freed via `assets_*` functions
- Game state properly destroyed on exit
- Valgrind clean except for NVIDIA driver-owned memory
