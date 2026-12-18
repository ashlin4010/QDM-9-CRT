#include "demo.h"
#include "snes.h"
#include <avr/pgmspace.h>
#include <stdlib.h>
#include <string.h>

#ifdef __AVR__
// The bare AVR toolchain has no <new>. Placement new starts a game in
// existing storage, without allocating from the heap or copying a temporary.
inline void* operator new(size_t, void* address) noexcept { return address; }
#else
#include <new>
#endif

namespace {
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

struct Point { int8_t x, y; };

template<uint8_t graphicsRows>
struct Canvas {
    static const uint8_t graphicsTop = (TEXT_ROWS - graphicsRows) / 2;
    uint8_t pixels[graphicsRows * 3][10];

    void dot(int8_t x, int8_t y) {
        if ((uint8_t)x < 80 && (uint8_t)y < graphicsRows * 3)
            pixels[y][x >> 3] |= 1 << (x & 7);
    }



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

    void prepare() {
        present();
        memset(pixels, 0, sizeof pixels);
    }
};

#include "nova.inc"
#include "selene.inc"
#include "starflight.inc"
#include "wireframe.inc"
#include "drop_lab.inc"
#include "racer.inc"

// Only one application runs at a time. All members are trivially destructible.
union Workspace {
    Nova nova;
    Selene selene;
    Wireframe wireframe;
    Starflight starflight;
    DropLab dropLab;
    Racer racer;
    RayBuffer rays;
} game;
static_assert(sizeof(Workspace) <= 728, "Game exceeds the Nano RAM budget");
}

// Keep raycasting separate from the graphics stack frame.
void runRelay(uint16_t buttons, bool entering) {
    if (entering) new (&game.rays) RayBuffer();
    relayFrame(buttons, entering, game.rays);
}

void graphicsFrame(App app, uint16_t buttons, bool entering) {
    switch (app) {
    case App::Racer:
        if (entering) new (&game.racer) Racer();
        game.racer.frame(buttons);
        break;
    case App::Nova:
        if (entering) new (&game.nova) Nova();
        game.nova.prepare();
        game.nova.novaFrame(buttons);
        break;
    case App::Selene:
        if (entering) {
            new (&game.selene) Selene();
            game.selene.approach(0);
            game.selene.lastPrompt = 0xff;
        }
        game.selene.instruments();
        game.selene.prepare();
        game.selene.seleneFrame(buttons);
        break;
    case App::Wireframe:
        if (entering) new (&game.wireframe) Wireframe();
        game.wireframe.prepare();
        game.wireframe.drawScene();
        break;
    case App::Starflight:
        if (entering) new (&game.starflight) Starflight();
        game.starflight.prepare();
        game.starflight.drawScene();
        break;
    case App::DropLab:
        if (entering) new (&game.dropLab) DropLab();
        game.dropLab.frame(buttons);
        break;
    default: break;
    }
}
