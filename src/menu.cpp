#include "demo.h"
#include "snes.h"
#include <avr/pgmspace.h>
#include <string.h>

namespace {
const uint16_t MenuChord = snes::Start | snes::Select;
const uint8_t Count = uint8_t(App::Menu);
const char titles[][16] PROGMEM = {
    "NOVA", "SELENE", "RELAY", "DROP LAB", "NIGHT RUN", "STARFLIGHT", "WIREFRAME", "CONTROLLER TEST"
};
static_assert(sizeof titles / sizeof titles[0] == Count, "Missing menu title");

void printAt(uint8_t row, uint8_t col, const char* text) {
    while (char c = pgm_read_byte(text++)) video_memory[row][col++] = c;
}

void drawMenu(uint8_t selected) {
    printAt(2, 9, PSTR("Q D M - 9   /   ARCADE"));
    printAt(4, 4, PSTR("--------------------------------"));
    for (uint8_t i = 0; i < Count; ++i) {
        uint8_t r = 6 + 2*i;
        video_memory[r][6] = i == selected ? '>' : ' ';
        printAt(r, 9, titles[i]);
        printAt(r, 29, i < 5 ? PSTR("GAME") : i < 7 ? PSTR("DEMO") : PSTR("TEST"));
    }
    printAt(21, 4, PSTR("--------------------------------"));
    printAt(23, 5, PSTR("UP / DOWN     A OR START: PLAY"));
    printAt(25, 8, PSTR("START + SELECT: RETURN"));
}
}

// The raster reads live memory. Write each cell's final value just once.
void promptLine(uint8_t row, uint8_t col, const char* flashText) {
    for (uint8_t x = 0; x < TEXT_COLUMNS; ++x) {
        char c = ' ';
        if (x >= col && flashText) {
            c = pgm_read_byte(flashText++);
            if (!c) {
                flashText = nullptr;
                c = ' ';
            }
        }
        video_memory[row][x] = c;
    }
}

void demoFrame() {
    static App app = App::Menu;
    static uint8_t selected;
    static uint16_t previous;
    static bool entering = true;
    static uint16_t suppressed;
    const uint16_t raw = snes::read();

    // Test the chord before dispatch, even if Start was just used to launch.
    // Ignore buttons held across the transition until each is released.
    suppressed &= raw;
    if ((raw & MenuChord) == MenuChord) {
        if (app != App::Menu) entering = true;
        app = App::Menu;
        suppressed = raw;
    }
    const uint16_t held = raw & ~suppressed;
    const uint16_t pressed = held & ~previous;
    previous = held;

    if (app == App::Menu) {
        if (pressed & snes::Up) selected = selected ? selected-1 : Count-1;
        if (pressed & snes::Down) selected = (selected+1) % Count;
        if (entering) memset(video_memory, ' ', sizeof video_memory);
        if (entering || (pressed & (snes::Up | snes::Down))) drawMenu(selected);
        entering = false;
        if (pressed & (snes::Start | snes::A)) {
            app = App(selected);
            entering = true;
            suppressed = raw;
        }
        return;
    }
    if (entering) memset(video_memory, ' ', sizeof video_memory);
    if (app == App::Controller) controllerFrame(held, entering);
    else if (app == App::Relay) runRelay(held, entering);
    else graphicsFrame(app, held, entering);
    entering = false;
}
