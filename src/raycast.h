#include <SDL2/SDL.h>

typedef struct {
    int x, y;
}Point;

void draw_pixel(int x, int y, SDL_Surface* canvas, Uint32 color);
Uint32 darken_color(Uint32 color);
void draw_vert(int x, int start, int end, SDL_Surface* canvas, Uint32 color);
void draw_minimap(double xPos, double yPos, double xDir, double yDir, SDL_Surface* canvas);
