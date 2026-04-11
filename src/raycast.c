#include <stdio.h> 
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "raycast.h"
#include "config.h"
#include "assets.h"
#include "world.h"

bool done = false;

void draw_vert(int x, int start, int end, SDL_Surface* canvas, Uint32 color)
{
    for(int y = start; y < end; y++)
    {
        draw_pixel(x, y, canvas, color);
    }
}

/**
 * Keeps alpha channel, but halves color values for given 32-bit color value
 * (color bitwise & 0xff000000) gives us current alpha chanel
 */
Uint32 darken_color(Uint32 color) {
    return (color & 0xff000000) | ((color & 0x00ffffff) >> 1);
}

void draw_pixel(int x, int y, SDL_Surface* canvas, Uint32 color)
{
    SDL_Rect rect = {x, y, 1, 1};
    SDL_FillRect(canvas, &rect, color);
}

void draw_minimap(double xPos, double yPos, double xDir, double yDir, SDL_Surface* canvas)
{
    int minimapSize = 150;
    int minimapX = SCREEN_WIDTH - minimapSize - 5;
    int minimapY = 5;
    double scale = minimapSize / (double)MAP_WIDTH;

    SDL_Rect minimapBg = { minimapX, minimapY, minimapSize, minimapSize };
    SDL_FillRect(canvas, &minimapBg, 0xff000000);

    SDL_Rect minimapBorder = { minimapX, minimapY, minimapSize, minimapSize };
    SDL_FillRect(canvas, &minimapBorder, WHITE);
    SDL_Rect minimapInner = { minimapX + 1, minimapY + 1, minimapSize - 2, minimapSize - 2 };
    SDL_FillRect(canvas, &minimapInner, 0xff000000);

    for (int mapY = 0; mapY < MAP_HEIGHT; mapY++) {
        for (int mapX = 0; mapX < MAP_WIDTH; mapX++) {
            if (world_get_tile(mapX, mapY) > 0) {
                int px = minimapX + (int)(mapX * scale);
                int py = minimapY + (int)(mapY * scale);
                int tileSize = (int)scale + 1;
                SDL_Rect tile = { px, py, tileSize, tileSize };
                SDL_FillRect(canvas, &tile, WHITE);
            }
        }
    }

    int playerMinimapX = minimapX + (int)(xPos * scale);
    int playerMinimapY = minimapY + (int)(yPos * scale);
    SDL_Rect playerRect = { playerMinimapX - 2, playerMinimapY - 2, 4, 4 };
    SDL_FillRect(canvas, &playerRect, RED);

    for (int i = 0; i < 10; i++) {
        int x = playerMinimapX + (int)(xDir * i);
        int y = playerMinimapY + (int)(yDir * i);
        draw_pixel(x, y, canvas, GREEN);
    }
}

int main()
{
    int windowWidth, windowHeight;
    double xPos = 22, yPos = 12;
    double xDir = -1, yDir = 0;
    double xPlane = 0, yPlane = 0.66;

    double time = 0;
    double prevTime = 0;

    bool keyUp    = false;
    bool keyDown  = false;
    double mouseSensitivity = 0.002;
    double dxYaw = 0.0;
    double pitchOffset = 0.0;
    double pitchSensitivity = 0.55;
    double maxPitchOffset =  SCREEN_HEIGHT * 0.75;

    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *window = SDL_CreateWindow(
        "Raycaster",
        SDL_WINDOWPOS_CENTERED_DISPLAY(0),
        SDL_WINDOWPOS_CENTERED_DISPLAY(0),
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );

    TTF_Font *font = NULL;
    if (!assets_init_font(&font, "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18)) {
        return 1;
    }

    SDL_ShowWindow(window);
    SDL_MaximizeWindow(window);
    SDL_Surface *canvas = SDL_GetWindowSurface(window);
    
    bool relMouse = true;
    SDL_SetRelativeMouseMode(relMouse);

    SDL_GetWindowSize(window, &windowWidth, &windowHeight);

    Uint32 *buffer = malloc((size_t)windowHeight * (size_t)windowWidth * sizeof(*buffer));
    Uint32 *textures[NUM_TEX] = {0};

    // for(int x = 0; x < TEX_WIDTH; x++)
    // {
    //     for(int y = 0; y < TEX_HEIGHT; y++)
    //     {
    //         int xorcolor = (x * 256 / TEX_WIDTH) ^ (y * 256 / TEX_HEIGHT);
    //         //int xcolor = x * 256 / TEX_WIDTH;
    //         int ycolor = y * 256 / TEX_HEIGHT;
    //         int xycolor = y * 128 / TEX_HEIGHT + x * 128 / TEX_WIDTH;
    //         textures[0][TEX_WIDTH * y + x] = 65536 * 254 * (x != y && x != TEX_WIDTH - y); //flat red texture with black cross
    //         textures[1][TEX_WIDTH * y + x] = xycolor + 256 * xycolor + 65536 * xycolor; //sloped greyscale
    //         textures[2][TEX_WIDTH * y + x] = 256 * xycolor + 65536 * xycolor; //sloped yellow gradient
    //         textures[3][TEX_WIDTH * y + x] = xorcolor + 256 * xorcolor + 65536 * xorcolor; //xor greyscale
    //         textures[4][TEX_WIDTH * y + x] = 256 * xorcolor; //xor green
    //         textures[5][TEX_WIDTH * y + x] = 65536 * 192 * (x % 16 && y % 16); //red bricks
    //         textures[6][TEX_WIDTH * y + x] = 65536 * ycolor; //red gradient
    //         textures[7][TEX_WIDTH * y + x] = 128 + 256 * 128 + 65536 * 128; //flat grey texture
    //     }
    // }

    if(!assets_init_textures(textures))
    {
        done = true;
    }

    // Disabled transpose pass because it rotates textures with the current sampler.
    // for(size_t i = 0; i < 8; i++)
    // {
    //     for(size_t x = 0; x < TEX_HEIGHT; x++)
    //     {
    //         for(size_t y = 0; y < x; y++)
    //         {
    //             Uint32 tmp = textures[i][TEX_HEIGHT * y + x];
    //             textures[i][TEX_HEIGHT * y + x] = textures[i][TEX_HEIGHT * x + y];
    //             textures[i][TEX_HEIGHT * x + y] = tmp;
    //         }
    //     }
    // }

    int frameCount = 0;
    double totalFrameTime = 0.0;
    double avgFps = 0.0;
    bool textRenderErrorLogged = false;

    while(!done)
    {
        dxYaw = 0.0;
        SDL_Event event;
        while(SDL_PollEvent(&event))
        {
            switch(event.type)
            {
                case SDL_QUIT:
                    done = true;
                    break;
                case SDL_KEYDOWN:
                    switch(event.key.keysym.sym)
                    {
                        case SDLK_UP:     keyUp    = true; break;
                        case SDLK_w:      keyUp    = true; break;
                        case SDLK_DOWN:   keyDown  = true; break;
                        case SDLK_s:      keyDown  = true; break;
                        case SDLK_ESCAPE: done     = true; break;
                        case SDLK_TAB:    relMouse = !relMouse; SDL_SetRelativeMouseMode(relMouse); SDL_SetWindowGrab(window, relMouse); break;
                    }
                    break;
                case SDL_KEYUP:
                    switch(event.key.keysym.sym)
                    {
                        case SDLK_UP:    keyUp    = false; break;
                        case SDLK_w:     keyUp    = false; break;
                        case SDLK_DOWN:  keyDown  = false; break;
                        case SDLK_s:     keyDown  = false; break;
                    }
                    break;
                case SDL_MOUSEMOTION:
                    dxYaw += event.motion.xrel * mouseSensitivity;
                    // pitchOffset -= event.motion.yrel * pitchSensitivity;
                    // if(pitchOffset > maxPitchOffset) pitchOffset = maxPitchOffset;
                    // if(pitchOffset < -maxPitchOffset) pitchOffset = -maxPitchOffset;
                    break;
                case SDL_WINDOWEVENT: //resize
                    switch(event.window.event)
                    {
                        case SDL_WINDOWEVENT_SIZE_CHANGED:
                            SDL_GetWindowSize(window, &windowWidth, &windowHeight);
                            canvas = SDL_GetWindowSurface(window);
                            // maxPitchOffset = windowHeight * 0.75;
                            free(buffer);
                            buffer = malloc((size_t)windowHeight * (size_t)windowWidth * sizeof(*buffer));
                            if(!buffer)
                                done = true;
                            break;
                    }
                    
            }
        }

        SDL_FillRect(canvas, NULL, BLACK);

        for(int x = 0; x < windowWidth; x++)
        {
            double xCam = 2 * x / (double)windowWidth - 1;
            double xRayDir = xDir+ xPlane * xCam;
            double yRayDir = yDir + yPlane * xCam;

            int xMap = (int)xPos;
            int yMap = (int)yPos;

            double xLateral;
            double yLateral;

            double dx = (xRayDir == 0) ? 1e30 : fabs(1.0 / xRayDir);
            double dy = (yRayDir == 0) ? 1e30 : fabs(1.0 / yRayDir);

            double perpWallDist;

            int xStep;
            int yStep;

            int hit = 0;
            int side;

            if(xRayDir < 0)
            {
                xStep = -1;
                xLateral = (xPos - xMap) * dx;
            }
            else
            {
                xStep = 1;
                xLateral = (xMap + 1.0 - xPos) * dx;
            }
            if(yRayDir < 0)
            {
                yStep = -1;
                yLateral = (yPos - yMap) * dy;
            }
            else
            {
                yStep = 1;
                yLateral = (yMap + 1.0 - yPos) * dy;
            }

            while(hit == 0)
            {
                if(xLateral < yLateral)
                {
                    xLateral += dx;
                    xMap += xStep;
                    side = 0;
                }
                else
                {
                    yLateral += dy;
                    yMap += yStep;
                    side = 1;
                }

                if(world_is_blocking(xMap, yMap)) hit = 1;
            }

            if(side == 0) perpWallDist = (xLateral - dx);
            else          perpWallDist = (yLateral - dy);

            int lineHeight = (int)(windowHeight / perpWallDist);

            // int drawStart = -lineHeight / 2 + windowHeight / 2 + (int)pitchOffset;
            int drawStart = -lineHeight / 2 + windowHeight / 2;
            if(drawStart < 0) drawStart = 0;
            // int drawEnd = lineHeight / 2 + windowHeight / 2 + (int)pitchOffset;
            int drawEnd = lineHeight / 2 + windowHeight / 2;
            if(drawEnd >= windowHeight) drawEnd = windowHeight - 1;

            // Uint32 color;
            // switch(worldMap[xMap][yMap])
            // {
            //     case 1: color = RED;     break;
            //     case 2: color = GREEN;   break;
            //     case 3: color = BLUE;    break;
            //     case 4: color = WHITE;   break;
            //     default: color = YELLOW; break;
            // }

            //if(side == 1) { color = darken_color(color); }

            int texNum = world_get_tile(xMap, yMap) - 1;

            double wallX;
            if(side == 0) wallX = yPos + perpWallDist * yRayDir;
            else          wallX = xPos + perpWallDist * xRayDir;
            wallX -= floor((wallX));

            int texX = (int)(wallX * (double)TEX_WIDTH);
            if(side == 0 && xRayDir > 0) texX = TEX_WIDTH - texX - 1;
            if(side == 1 && yRayDir < 0) texX = TEX_WIDTH - texX - 1;

            double step = 1.0 * TEX_HEIGHT / lineHeight;

            double texPos = (drawStart - windowHeight / 2 + lineHeight / 2) * step;
            for(int y = drawStart; y < drawEnd; y++)
            {
                int texY = (int)texPos & (TEX_HEIGHT - 1);
                texPos += step;
                Uint32 color = textures[texNum][TEX_HEIGHT * texY + texX];
                if(side == 1) color = darken_color(color);
                buffer[y * windowWidth + x] = color;
            }

            //draw_vert(x, drawStart, drawEnd, canvas, color);
        }

        if(SDL_MUSTLOCK(canvas)) SDL_LockSurface(canvas);
        memcpy(canvas->pixels, buffer, (size_t)windowHeight * (size_t)windowWidth * sizeof(Uint32));
        if(SDL_MUSTLOCK(canvas)) SDL_UnlockSurface(canvas);

        prevTime = time;
        time = SDL_GetTicks64();
        double frameTime = (time - prevTime) / 1000.0;
        double fps = (frameTime > 0.0) ? (1.0 / frameTime) : 0.0;
        frameCount += 1;
        totalFrameTime += frameTime;
        if(totalFrameTime > 0) avgFps = frameCount / totalFrameTime;

        char fpsText[64];
        char avgFpsText[64];
        snprintf(fpsText, sizeof(fpsText), "FPS: %.2f", fps);
        snprintf(avgFpsText, sizeof(avgFpsText), "AVG FPS: %.2f", avgFps);
        SDL_Color white = {255, 255, 255, 255};
        bool textOk = true;
        textOk = assets_draw_text(canvas, font, 12, 12, fpsText, white) && textOk;
        textOk = assets_draw_text(canvas, font, 12, 12 + TTF_FontLineSkip(font), avgFpsText, white) && textOk;
        if(!textOk && !textRenderErrorLogged)
        {
            fprintf(stderr, "assets_draw_text failed; text overlay may be missing\n");
            textRenderErrorLogged = true;
        }

        SDL_UpdateWindowSurface(window);

        memset(buffer, 0, (size_t)windowHeight * (size_t)windowWidth * sizeof(*buffer));

        //double dotProduct = xDir * xPlane + yDir * yPlane;
        //printf("Perpendicularity check (should be ~0): %.6f\n", dotProduct);

        //SDL_UpdateWindowSurface(window);

        double moveSpeed = frameTime * 2.0;
        //double rotSpeed = frameTime * 3.0;

        if(keyUp)
        {
            if(!world_is_blocking((int)(xPos + xDir * moveSpeed), (int)yPos)) xPos += xDir * moveSpeed;
            if(!world_is_blocking((int)xPos, (int)(yPos + yDir * moveSpeed))) yPos += yDir * moveSpeed;
        }

        if(keyDown)
        {
            if(!world_is_blocking((int)(xPos - xDir * moveSpeed), (int)yPos)) xPos -= xDir * moveSpeed;
            if(!world_is_blocking((int)xPos, (int)(yPos - yDir * moveSpeed))) yPos -= yDir * moveSpeed;
        }

        if(dxYaw != 0.0)
        {
            double prevXDir = xDir;
            xDir = xDir * cos(-dxYaw) - yDir * sin(-dxYaw);
            yDir = prevXDir * sin(-dxYaw) + yDir * cos(-dxYaw);

            double prevXPlane = xPlane;
            xPlane = xPlane * cos(-dxYaw) - yPlane * sin(-dxYaw);
            yPlane = prevXPlane * sin(-dxYaw) + yPlane * cos(-dxYaw);
        }
    }

    free(buffer);
    assets_shutdown_textures(textures);

    SDL_DestroyWindow(window);

    assets_shutdown_font(font);
    SDL_Quit();
    return 0;
}
