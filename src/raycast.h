#include <SDL2/SDL.h>

//Screen
#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 800

//World
#define MAP_WIDTH 24
#define MAP_HEIGHT 24

//Colors
#define BLACK  0x00000000
#define WHITE  0xffffffff
#define RED    0xffff0000
#define GREEN  0xff00ff00
#define BLUE   0xff0000ff
#define YELLOW 0xffffff00

typedef struct {
    int x, y;
}Point;

void draw_pixel(int x, int y, SDL_Surface* canvas, Uint32 color);
Uint32 darken_color(Uint32 color);
void draw_vert(int x, int start, int end, SDL_Surface* canvas, Uint32 color);
void draw_minimap(double xPos, double yPos, double xDir, double yDir, SDL_Surface* canvas);
