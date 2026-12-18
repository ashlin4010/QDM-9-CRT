struct Racer : Canvas<20> {
    uint16_t distance, best;
    uint8_t x, phase, speed, tick;
    bool crashed;

    static uint8_t centre(uint8_t pos) {
        return 40 + (sine(pos * 2) >> 2);
    }

    void car(uint8_t cx, int8_t y, bool player) {
        static const uint8_t shape[] PROGMEM = {14,31,17,14,14,17,31,10};
        for (uint8_t r = 0; r < 8; ++r) {
            uint8_t bits = pgm_read_byte(shape + (player ? r : 7-r));
            for (int8_t dx = -2; dx <= 2; ++dx, bits >>= 1)
                if (bits & 1) dot(cx + dx, y+r);
        }
    }

    void number(uint8_t col, uint16_t value) {
        for (uint8_t i = 0; i < 5; ++i) {
            video_memory[1][col--] = '0' + value % 10;
            value /= 10;
        }
    }

    void frame(uint16_t keys) {
        if (!x || (crashed && (keys & snes::Start))) {
            distance = phase = tick = speed = 0;
            x = 40;
            crashed = false;
            memcpy_P(video_memory[1], PSTR("  NIGHT RUN     00000     BEST 00000"), 36);
            memcpy_P(video_memory[26], PSTR("    LEFT/RIGHT   B GAS   DOWN BRAKE    "), 39);
        }
        if (crashed) return;
        if (++tick & 1) {
            if (keys & snes::Left) --x;
            if (keys & snes::Right) ++x;
        }
        if (!(tick & 3)) {
            uint8_t target = keys & snes::Down ? 2 : keys & snes::B ? 14 : 6;
            if (speed < target) ++speed;
            if (speed > target) --speed;
        }
        phase += speed;
        if (phase >= 16) {
            phase -= 16;
            ++distance;
        }
        memset(pixels, 0, sizeof pixels);
        for (int8_t y = 0; y < 60; ++y) {
            uint8_t pos = distance + 50 - y;
            uint8_t c = centre(pos);
            dot(c-19,y);
            dot(c+19,y);
            if (pos & 4) {
                dot(c-20,y);
                dot(c+20,y);
                dot(c-6,y);
                dot(c+6,y);
            }
            if (y >= 46 && y < 54 && abs(x-c) >= 17) crashed = true;
        }
        // Each oncoming car stays in its lane as the road bends.
        for (int8_t y = (distance & 31)-8; y < 60; y += 32) {
            uint16_t section = (distance + 24 - y) >> 5;
            int8_t lane = ((section * 13u ^ (section >> 2)) % 3) * 12 - 12;
            uint8_t cx = centre(distance + 46 - y) + lane;
            car(cx,y,false);
            if (abs(y-46) < 8 && abs(x-cx) < 5) crashed = true;
        }
        car(x,46,true);
        present();
        number(20,distance);
        if (crashed) {
            if (distance > best) best = distance;
            memcpy_P(video_memory[26], PSTR("         CRASH!   START TO RETRY       "), 39);
        }
        number(35,best);
    }
};
