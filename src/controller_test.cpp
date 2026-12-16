#include "demo.h"
#if ACTIVE_DEMO == DEMO_CONTROLLER
#include "snes.h"
#include <string.h>

namespace {
struct Key {
    snes::Button button;
    uint8_t x, y;
    const char* label;
};

const Key keys[] = {
    {snes::L, 4, 5, "L"},       {snes::R, 33, 5, "R"},
    {snes::Up, 6, 9, "^"},      {snes::X, 31, 9, "X"},
    {snes::Left, 2, 12, "<"},   {snes::Right, 10, 12, ">"},
    {snes::Y, 27, 12, "Y"},     {snes::A, 35, 12, "A"},
    {snes::Down, 6, 15, "v"},   {snes::B, 31, 15, "B"},
    {snes::Select, 12, 18, "SELECT"}, {snes::Start, 22, 18, "START"}
};

void label(uint8_t y, uint8_t x, const char* text) {
    memcpy(&video_memory[y][x], text, strlen(text));
}
}

void demoFrame() {
    static uint16_t tested = 0;
    static bool initialised = false;
    const uint16_t held = snes::read();
    tested |= held;

    if (!initialised) {
        label(1, 10, "SNES CONTROLLER TEST");
        label(3, 3, "----------------------------------");
        for (const Key& key : keys) label(key.y, key.x + 1, key.label);
        label(21, 3, "----------------------------------");
        label(23, 5, "[ ] HELD    ( ) TESTED    00/12");
        label(25, 10, "BUTTON MASK: 000");
        initialised = true;
    }

    uint8_t count = 0;
    for (const Key& key : keys) {
        const bool down = held & key.button;
        const bool seen = tested & key.button;
        count += seen;
        video_memory[key.y][key.x] = down ? '[' : seen ? '(' : ' ';
        video_memory[key.y][key.x + strlen(key.label) + 1] = down ? ']' : seen ? ')' : ' ';
    }
    video_memory[23][31] = '0' + count / 10;
    video_memory[23][32] = '0' + count % 10;
    for (uint8_t i = 0; i < 3; ++i)
        video_memory[25][25-i] = "0123456789ABCDEF"[(held >> (4*i)) & 15];
}
#endif
