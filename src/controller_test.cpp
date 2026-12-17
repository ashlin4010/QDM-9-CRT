#include "demo.h"
#include "snes.h"
#include <avr/pgmspace.h>
#include <string.h>

namespace {
struct Key {
    snes::Button button;
    uint8_t x, y;
    char label[7];
};

const Key keys[] PROGMEM = {
    {snes::L, 4, 5, "L"},       {snes::R, 33, 5, "R"},
    {snes::Up, 6, 9, "^"},      {snes::X, 31, 9, "X"},
    {snes::Left, 2, 12, "<"},   {snes::Right, 10, 12, ">"},
    {snes::Y, 27, 12, "Y"},     {snes::A, 35, 12, "A"},
    {snes::Down, 6, 15, "v"},   {snes::B, 31, 15, "B"},
    {snes::Select, 12, 18, "SELECT"}, {snes::Start, 22, 18, "START"}
};

void label(uint8_t y, uint8_t x, const char* text) {
    while (char c = pgm_read_byte(text++)) video_memory[y][x++] = c;
}
}

void controllerFrame(uint16_t held, bool entering) {
    static uint16_t tested;
    if (entering) {
        tested = 0;
        label(1, 10, PSTR("SNES CONTROLLER TEST"));
        label(3, 3, PSTR("----------------------------------"));
        label(21, 3, PSTR("----------------------------------"));
        label(23, 5, PSTR("[ ] HELD    ( ) TESTED    00/12"));
        label(25, 10, PSTR("BUTTON MASK: 000"));
    }
    tested |= held;
    uint8_t count = 0;
    for (const Key& entry : keys) {
        Key key;
        memcpy_P(&key, &entry, sizeof key);
        const uint8_t length = strlen(key.label);
        if (entering) memcpy(&video_memory[key.y][key.x+1], key.label, length);
        const bool down = held & key.button;
        const bool seen = tested & key.button;
        count += seen;
        video_memory[key.y][key.x] = down ? '[' : seen ? '(' : ' ';
        video_memory[key.y][key.x + length + 1] = down ? ']' : seen ? ')' : ' ';
    }
    video_memory[23][31] = '0' + count / 10;
    video_memory[23][32] = '0' + count % 10;
    for (uint8_t i = 0; i < 3; ++i) {
        uint8_t n = (held >> (4*i)) & 15;
        video_memory[25][25-i] = n < 10 ? '0'+n : 'A'+n-10;
    }
}
