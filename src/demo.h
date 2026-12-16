#pragma once
#include <stdint.h>

const uint8_t TEXT_ROWS = 28;
const uint8_t TEXT_COLUMNS = 40;
extern uint8_t video_memory[TEXT_ROWS][TEXT_COLUMNS];

// Call once per display frame.
void demoFrame();

#define DEMO_DROP_LAB   1
#define DEMO_WIREFRAME  2
#define DEMO_STARFLIGHT 3
#define DEMO_CONTROLLER 4
#define GAME_NOVA       5
#define DEMO_RELAY      6
#define GAME_SELENE     7

// Pick one of the demos above.
#ifndef ACTIVE_DEMO
#define ACTIVE_DEMO GAME_SELENE
#endif

#if ACTIVE_DEMO != DEMO_DROP_LAB && ACTIVE_DEMO != DEMO_WIREFRAME && \
    ACTIVE_DEMO != DEMO_STARFLIGHT && ACTIVE_DEMO != DEMO_CONTROLLER && ACTIVE_DEMO != GAME_NOVA && \
    ACTIVE_DEMO != DEMO_RELAY && ACTIVE_DEMO != GAME_SELENE
#error "Choose a valid ACTIVE_DEMO in demo.h"
#endif
