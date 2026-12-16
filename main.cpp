#ifndef __AVR_ATmega328P__
#define __AVR_ATmega328P__
#endif

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <string.h>
#include <avr/interrupt.h>

#include "font.h"
#include "nopDelay.h"

const int VSYNC_ROWS = 10; // The number of rows to keep the pulse on
const int SCREEN_END = 306;
const uint8_t TEXT_ROW_START = 1;
const uint8_t TEXT_ROW_END = 30;
const uint8_t TEXT_COLUMNS = 42;
const uint8_t TEXT_ROWS = 28;
const uint8_t bitMask = (1 << PB4);  // Bit mask for the pin

int row = 0;
uint8_t font_row = 0;
uint8_t character_row = 0;


// Store ASCII literals directly. Valid codes are 32..128, including the custom glyph.
uint8_t video_memory[TEXT_ROWS][TEXT_COLUMNS];

void setupPins() {
    // Disable the receiver and transmitter
    UCSR0B &= ~( (1 << RXEN0) | (1 << TXEN0) );

    // Disable RX and TX interrupts
    UCSR0B &= ~( (1 << RXCIE0) | (1 << TXCIE0) );

    // Set pins as outputs
    DDRB |= (1 << PB0);  // Vsync
    DDRB |= (1 << PB1);  // Hsync (Timer1 - Port B)
    DDRB |= (1 << PB2);  // Data (PB2)
    DDRB |= (1 << PB3);  // DOT Clock (Timer2 - Port B)
    DDRB |= (1 << PB4);  // Parallel load (PB4) (74LS165)

    PORTB &= ~(1 << PB4); // Set parallel load LOW (Parallel Entry)
    DDRD = 0xFF; // Set all port D pins to output
}

void setupTimers() {
    // Disable Timer0
    TCCR0B = 0;
    TIMSK0 &= ~(1 << TOIE0);  // Disable Timer0 overflow interrupt

    // Disable Timer2
    TCCR2B = 0;
    TIMSK2 &= ~(1 << TOIE2);  // Disable Timer2 overflow interrupt

    // Fast PWM mode 14. OC1A (PB1) goes high at the start of each line
    // and low at compare A, which also starts the only raster interrupt.
    TCCR1B = 0;
    TCCR1A = 0;
    TCNT1 = 0;
    ICR1 = 865;   // 866 clocks per line
    OCR1A = 74;   // 75 clocks high, matching the old software pulse
    TCCR1A = (1 << COM1A1) | (1 << WGM11);
    TIFR1 = (1 << OCF1A);
    TIMSK1 = (1 << OCIE1A);
    TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);

    // Configure Timer2 for Fast PWM mode
    TCCR2A = (1 << COM2A0) | (1 << WGM21) | (1 << WGM20); // Fast PWM, toggle OC2A
    TCCR2B = (1 << WGM22) | (1 << CS20); // No prescaler, timer running at 16 MHz
    OCR2A = 0; // Set Timer2 Compare Match A Register
}

void delay(unsigned long iterations) {
    for (unsigned long i = 0; i < iterations; ++i) {
        asm volatile("");
    }
}

int main()
{
    memset(video_memory, ' ', sizeof video_memory);
    setupTimers();
    setupPins();
    sei();

    const int rows = TEXT_ROWS;
    const int cols = TEXT_COLUMNS;

    while (1) {
        for (unsigned char value = 32; value <= 128; ++value) {
            delay(40000);
            for (int row = 0; row < rows; ++row) {
                for (int col = 0; col < cols; ++col) {
                    video_memory[row][col] = value;
                }
            }
        }
    }
}

// Align video to Timer1 after HSYNC. Poll every five clocks, then
// compensate for the 0..4 clocks of overshoot as before.
static inline __attribute__((always_inline)) void waitForVideo() {
    uint8_t tick;
    asm volatile(
        "1: lds %0, %1\n\t"
        "cpi %0, 126\n\t"
        "brlo 1b\n\t"
        "cpi %0, 127\n\t"
        "brlo .+0\n\t"
        "cpi %0, 128\n\t"
        "brlo .+0\n\t"
        "cpi %0, 129\n\t"
        "brlo .+0\n\t"
        "cpi %0, 130\n\t"
        "brlo .+0\n\t"
        : "=&d" (tick)
        : "n" (_SFR_MEM_ADDR(TCNT1L))
        : "cc", "memory");
}

// Interrupt Service Routine for Timer1 Compare Match A
ISR(TIMER1_COMPA_vect) {
    if (row == 0) {
        PORTB &= ~(1 << PB0); // Start VSYNC (active low)
    }

    if (row == VSYNC_ROWS) {
        PORTB |= (1 << PB0);  // End VSYNC (inactive high)
    }

    waitForVideo();

    if (character_row > TEXT_ROW_START && character_row < TEXT_ROW_END) {
        const char line = character_row - (TEXT_ROW_START + 1);
        const unsigned char* text_row = *(video_memory + line);

        // Keep ASCII in video RAM. Bias the integer index, never a pointer before FONT.
        const int scanBase = font_row * GLYPH_COUNT - ' ';
        const uint8_t portState = PORTB;
        const uint8_t loadLow  = portState & ~bitMask;
        const uint8_t loadHigh = portState | bitMask;

        for (char i = 0; i < TEXT_COLUMNS; i++) {
            PORTD = pgm_read_byte(&FONT[scanBase + text_row[i]]);
            PORTB = loadLow;
            PORTB = loadHigh;
            // Flash lookup brings the loop to 16 cycles (8 dots) with AVR-G++ 7.3 -Os.
        }
    }


    // font_row is 9 then we are at the end of the char line
    if (font_row > 8 || row > SCREEN_END) {
        character_row++;
        font_row = 0;
    } else {
        NopDelay<1>();
        font_row++;
    }

    if (character_row > TEXT_ROWS + 1 || row > SCREEN_END) {
        character_row = 0;
    } else {
        NopDelay<1>();
    }

    // Reset row counter
    if (row > SCREEN_END) {
        row = 0;
    } else {
        row++;
    }
}
