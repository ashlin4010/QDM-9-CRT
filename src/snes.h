#pragma once

#include <avr/io.h>
#include <util/delay.h>

namespace snes {
const uint8_t Clock = _BV(PB2); // D10
const uint8_t Latch = _BV(PB5); // D13
const uint8_t Data  = _BV(PC0); // A0

// Bit order on the wire. Pressed buttons are set in the returned mask.
enum Button : uint16_t {
    B = 1 << 0, Y = 1 << 1, Select = 1 << 2, Start = 1 << 3,
    Up = 1 << 4, Down = 1 << 5, Left = 1 << 6, Right = 1 << 7,
    A = 1 << 8, X = 1 << 9, L = 1 << 10, R = 1 << 11
};

inline void begin() {
    DDRC &= ~Data;
    PORTC |= Data; // Pull-up keeps the input idle when unplugged.
    PORTB |= Clock;
    PORTB &= ~Latch;
    DDRB |= Clock | Latch;
}

// Poll in the foreground during vertical blanking. Keep the raster ISR
// enabled throughout. It may stretch a clock phase but never clocks the pad.
inline uint16_t read() {
    PORTB |= Latch;
    _delay_us(12);
    PORTB &= ~Latch;

    uint16_t buttons = 0;
    for (uint16_t bit = 1; bit; bit <<= 1) {
        _delay_us(6);
        PORTB &= ~Clock;
        _delay_us(6);
        if (!(PINC & Data)) buttons |= bit;
        PORTB |= Clock;
    }
    return buttons & 0x0fff; // The last four clocks are padding.
}
}
