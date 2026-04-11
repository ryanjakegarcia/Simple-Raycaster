#ifndef CONFIG_H
#define CONFIG_H

//Screen
#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 800

//World
#define MAP_WIDTH 24
#define MAP_HEIGHT 24
#define MAX_MAPS 64
#define MAX_MAP_PATH_LEN 256

//Colors
#define BLACK  0x00000000
#define WHITE  0xffffffff
#define RED    0xffff0000
#define GREEN  0xff00ff00
#define BLUE   0xff0000ff
#define YELLOW 0xffffff00

//Textures
#define TEX_WIDTH 64
#define TEX_HEIGHT 64
#define NUM_TEX 8

//Sprites
#define MAX_SPRITES 64
#define SPRITE_VISIBLE  (1u << 0)
#define SPRITE_SOLID    (1u << 1)
#define SPRITE_ANIMATED (1u << 2)

#endif
