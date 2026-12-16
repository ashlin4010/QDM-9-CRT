#include "demo.h"
#define GRAPHICS_GAME (ACTIVE_DEMO == GAME_NOVA || ACTIVE_DEMO == GAME_SELENE)
#if ACTIVE_DEMO == DEMO_WIREFRAME || ACTIVE_DEMO == DEMO_STARFLIGHT || GRAPHICS_GAME
#if GRAPHICS_GAME
#include "snes.h"
#endif
#include <avr/pgmspace.h>
#include <stdlib.h>
#include <string.h>

namespace {
// One bit per dot, off screen. Pack three scanlines into character codes
// at the next VSYNC so a partly drawn wireframe never reaches the CRT.
// Games reserve four text rows at each edge for instruments and prompts.
const uint8_t graphicsRows = GRAPHICS_GAME ? 20 : 24;
const uint8_t graphicsTop = (TEXT_ROWS - graphicsRows) / 2;
uint8_t pixels[graphicsRows * 3][10];
const int8_t wave[256] PROGMEM = {
    0, 2, 3, 5, 6, 8, 9, 11, 12, 14, 16, 17, 19, 20, 22, 23,
    24, 26, 27, 29, 30, 32, 33, 34, 36, 37, 38, 39, 41, 42, 43, 44,
    45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 56, 57, 58, 59,
    59, 60, 60, 61, 61, 62, 62, 62, 63, 63, 63, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 63, 63, 63, 62, 62, 62, 61, 61, 60, 60,
    59, 59, 58, 57, 56, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46,
    45, 44, 43, 42, 41, 39, 38, 37, 36, 34, 33, 32, 30, 29, 27, 26,
    24, 23, 22, 20, 19, 17, 16, 14, 12, 11, 9, 8, 6, 5, 3, 2,
    0, -2, -3, -5, -6, -8, -9, -11, -12, -14, -16, -17, -19, -20, -22, -23,
    -24, -26, -27, -29, -30, -32, -33, -34, -36, -37, -38, -39, -41, -42, -43, -44,
    -45, -46, -47, -48, -49, -50, -51, -52, -53, -54, -55, -56, -56, -57, -58, -59,
    -59, -60, -60, -61, -61, -62, -62, -62, -63, -63, -63, -64, -64, -64, -64, -64,
    -64, -64, -64, -64, -64, -64, -63, -63, -63, -62, -62, -62, -61, -61, -60, -60,
    -59, -59, -58, -57, -56, -56, -55, -54, -53, -52, -51, -50, -49, -48, -47, -46,
    -45, -44, -43, -42, -41, -39, -38, -37, -36, -34, -33, -32, -30, -29, -27, -26,
    -24, -23, -22, -20, -19, -17, -16, -14, -12, -11, -9, -8, -6, -5, -3, -2,
};

int8_t sine(uint8_t a) { return (int8_t)pgm_read_byte(wave + a); }
int8_t cosine(uint8_t a) { return sine(a + 64); }

void dot(int8_t x, int8_t y) {
    if ((uint8_t)x < 80 && (uint8_t)y < graphicsRows * 3)
        pixels[y][x >> 3] |= 1 << (x & 7);
}

struct Point { int8_t x, y; };

void line(Point a, Point b) {
    int8_t dx = abs(b.x - a.x), sx = a.x < b.x ? 1 : -1;
    int8_t dy = -abs(b.y - a.y), sy = a.y < b.y ? 1 : -1;
    int8_t error = dx + dy;
    for (;;) {
        dot(a.x, a.y);
        if (a.x == b.x && a.y == b.y) return;
        int twice = 2 * error;
        if (twice >= dy) { error += dy; a.x += sx; }
        if (twice <= dx) { error += dx; a.y += sy; }
    }
}


void present() {
    for (uint8_t row = 0; row < graphicsRows; ++row) {
        uint8_t* out = video_memory[row + graphicsTop];
        for (uint8_t col = 0; col < 10; ++col) {
            uint8_t a = pixels[3*row][col];
            uint8_t b = pixels[3*row+1][col];
            uint8_t c = pixels[3*row+2][col];
            for (uint8_t i = 0; i < 4; ++i) {
                *out++ = 129 + (a & 3) + ((b & 3) << 2) + ((c & 3) << 4);
                a >>= 2;
                b >>= 2;
                c >>= 2;
            }
        }
    }
}

#if ACTIVE_DEMO == GAME_SELENE
#include "selene.inc"
#elif ACTIVE_DEMO == GAME_NOVA
#include "nova.inc"
#elif ACTIVE_DEMO == DEMO_STARFLIGHT
#include "starflight.inc"
#elif ACTIVE_DEMO == DEMO_WIREFRAME
#include "wireframe.inc"
#endif
}

void demoFrame() {
#if GRAPHICS_GAME
    const uint16_t buttons = snes::read();
#endif
#if ACTIVE_DEMO == GAME_SELENE
    // Update the HUD during blanking, using the same state as the pending image.
    static bool initialised;
    if (!initialised) { approach(0); initialised = true; }
    instruments();
#endif
    present();
    memset(pixels, 0, sizeof pixels);
#if ACTIVE_DEMO == GAME_SELENE
    seleneFrame(buttons);
#elif ACTIVE_DEMO == GAME_NOVA
    novaFrame(buttons);
#else
    drawScene();
#endif
}
#endif
