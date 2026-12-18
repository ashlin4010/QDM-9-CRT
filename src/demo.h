#pragma once
#include <stdint.h>

const uint8_t TEXT_ROWS = 28;
const uint8_t TEXT_COLUMNS = 40;
extern uint8_t video_memory[TEXT_ROWS][TEXT_COLUMNS];

enum class App : uint8_t {
    Nova, Selene, Relay, DropLab, Racer, Starflight, Wireframe, Controller, Menu
};

void demoFrame();
void promptLine(uint8_t row, uint8_t col, const char* flashText);
void graphicsFrame(App app, uint16_t buttons, bool entering);
struct RayBuffer {
    uint8_t left[24], right[24];
};
void relayFrame(uint16_t buttons, bool entering, RayBuffer& rays);
void runRelay(uint16_t buttons, bool entering);
void controllerFrame(uint16_t buttons, bool entering);
