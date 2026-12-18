// Selene's orbital phase. Coordinates are relative to the command module.
void rendezvous(bool crossing = false) {
    stage = Orbit;
    state = Flying;
    angle = spin = jet = flame = 0;
    if (crossing) {
        y += 56*256;
    } else {
        // Scripted demo and explicit retries start on a stable approach.
        x = 18*256;
        y = 51*256;
        vx = 0;
        vy = -32;
    }
    fuel = 500;
}

void dock(uint16_t keys) {
    if (automatic) {
        // Coast across, then cancel drift just before the port.
        keys = x < 40*256-128 ? (vx < 32 ? snes::Right : 0)
                             : (vx > 0 ? snes::Left : 0);
    }
    jet = flame = 0;
    if (fuel) {
        jet = !!(keys & snes::Right) - !!(keys & snes::Left);
        int thrust = !!(keys & snes::Down) - !!(keys & snes::Up);
        if (thrust < 0) flame = 2;
        if (jet || thrust) --fuel;
        vx += 4*jet;
        vy += 4*thrust;
    }
    x += vx;
    y += vy;
    if (x < 0 || x >= 80*256 || y < 4*256)
        return crash(LostContact);
    if (y >= 56*256) {
        // Preserve the distance travelled beyond the screen boundary.
        stage = Descent;
        y -= 56*256;
        jet = flame = 0;
        return;
    }
    int dx = abs(x-40*256);
    if (y > 20*256 || dx > 8*256) return;
    // The docking collar projects below the wider service module.
    if (dx > 2*256 && y > 17*256) return;
    if (dx > 2*256 || y < 19*256 || vy >= 0) return crash(Terrain);
    if (abs(vx) > MaxDrift) return crash(Sliding);
    if (-vy > MaxSink) return crash(TooFast);
    state = Returning;
    clockTick = 0;
    x = 40*256;
    y = 20*256;
    vx = vy = jet = flame = 0;
}

// Eight-bit scanlines, most significant dot first.
void stamp(int8_t u, int8_t v, const uint8_t* art, uint8_t rows) {
    for (uint8_t r=0; r<rows; ++r) {
        uint8_t bits = pgm_read_byte(art+r);
        for (int8_t i=0; bits; ++i, bits <<= 1)
            if (bits & 128) dot(u+i,v+r);
    }
}

static const uint8_t* commandArt() {
    static const uint8_t command[] PROGMEM = {
        0x7e,0x24,0xff,0x81,0xbd,0x81,0xbd,0x81,0xff,0x42,0x24,0x18,0x18
    };
    return command;
}

void module() {
    stars();
    stamp(37,4,commandArt(),13);
    if (clockTick & 8) {
        dot(37,16);
        dot(43,16);
    }
    for (int i=0;i<80;++i) dot(i,55+((i-40)*(i-40)>>8));
}

static const uint8_t* podArt() {
    static const uint8_t art[] PROGMEM = {24,60,102,129,255};
    return art;
}

// Each strip has eight extra dots at either end for the westward drift.
// The coastlines are centred on Africa and Europe, with polar foreshortening.
void earth(uint8_t t) {
    static const uint8_t coast[48][8] PROGMEM = {
        0x00, 0x00, 0xc0, 0x03, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xf8, 0x00, 0x0c, 0xec, 0xff, 0xff,
        0xff, 0xff, 0x86, 0x80, 0xff, 0xff, 0xff, 0xff,
        0xff, 0x7f, 0x00, 0xc0, 0xfd, 0xff, 0xff, 0xff,
        0xff, 0x3f, 0x00, 0x07, 0xff, 0xff, 0xff, 0xff,
        0xff, 0x1f, 0x00, 0xfd, 0xff, 0xff, 0xff, 0xff,
        0xff, 0x07, 0x00, 0xfe, 0xff, 0xff, 0xff, 0xff,
        0xff, 0x03, 0x80, 0xef, 0xfe, 0xff, 0xff, 0xff,
        0xff, 0x01, 0xc0, 0x83, 0xf8, 0xff, 0xff, 0xff,
        0x00, 0x00, 0xc0, 0x01, 0xf1, 0xff, 0xff, 0xff,
        0x00, 0x00, 0x80, 0x7f, 0x00, 0xfc, 0xff, 0xff,
        0x00, 0x00, 0xc0, 0xff, 0x3f, 0xf0, 0xff, 0xff,
        0x00, 0x00, 0xe0, 0xff, 0xff, 0x9e, 0xff, 0xff,
        0x00, 0x00, 0xf0, 0xff, 0xff, 0xfd, 0xfe, 0xff,
        0x00, 0x00, 0xfc, 0xff, 0xff, 0xf9, 0xc1, 0xff,
        0x00, 0x00, 0xfc, 0xff, 0xff, 0xfb, 0x81, 0xfb,
        0x00, 0x00, 0xfe, 0xff, 0xff, 0xf7, 0x01, 0xfb,
        0x00, 0x00, 0xfe, 0xff, 0xff, 0xef, 0x00, 0xf3,
        0x00, 0x00, 0xfe, 0xff, 0xff, 0x1f, 0x00, 0xf2,
        0x0f, 0x00, 0xfc, 0xff, 0xff, 0xff, 0x01, 0x02,
        0x0f, 0x00, 0xf8, 0xff, 0xff, 0xff, 0x00, 0x12,
        0x1f, 0x00, 0xf8, 0xff, 0xff, 0xff, 0x00, 0xe0,
        0x3f, 0x00, 0x00, 0xe0, 0xff, 0x7f, 0x00, 0x00,
        0x3f, 0x00, 0x00, 0xe0, 0xff, 0x3f, 0x00, 0x00,
        0xff, 0x00, 0x00, 0xe0, 0xff, 0x1f, 0x00, 0x00,
        0xff, 0x01, 0x00, 0xe0, 0xff, 0x1f, 0x00, 0x00,
        0xff, 0x03, 0x00, 0xc0, 0xff, 0x0f, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x80, 0xff, 0x0f, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x80, 0xff, 0x0f, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x80, 0xff, 0x07, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x80, 0xff, 0xc3, 0x00, 0x00,
        0xf0, 0x01, 0x00, 0x80, 0xff, 0xe1, 0x00, 0x00,
        0xe0, 0x01, 0x00, 0x80, 0xff, 0x61, 0x00, 0x00,
        0xe0, 0x01, 0x00, 0x80, 0xff, 0x21, 0x00, 0x00,
        0xe0, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00,
        0xc0, 0x00, 0x00, 0x00, 0x7f, 0x00, 0x00, 0x00,
        0x80, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xff, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xff, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xff, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xff, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0xf8, 0xfb, 0xef, 0xef, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    };
    static const uint8_t radius[] PROGMEM = {5,8,11,12,14,15,16,17,18,19,20,20,21,22,22,22,23,23,23,24,24,24,24,24};
    for (uint8_t i=0; i<40; ++i) {
        uint8_t u = (i*37)%80, v = (i*13+i*i)%59;
        if (u < 24 || u > 74 || v < 4 || v > 55) dot(u,v);
    }
    for (uint8_t r=0; r<48; ++r) {
        uint8_t w = pgm_read_byte(radius+(r<24 ? r : 47-r));
        uint8_t h = r+6;
        uint8_t shift = 8 + ((int(t)-60)*w>>8);
        const uint8_t* p = coast[r]+(shift>>3);
        for (uint8_t b=0; b<6; ++b)
            pixels[h][3+b] = (pgm_read_byte(p+b) | (uint16_t(pgm_read_byte(p+b+1))<<8)) >> (shift&7);

        // Clip the moving texture to a sphere. Stipple the night side.
        for (uint8_t i=0; i<24-w; ++i) {
            pixels[h][3+(i>>3)] &= ~(1<<(i&7));
            pixels[h][8-(i>>3)] &= ~(128>>(i&7));
        }
        for (uint8_t i=0;i<w/2;++i) {
            uint8_t u = 47+w-i;
            if ((u+h)&1) pixels[h][u>>3] &= ~(1<<(u&7));
        }
        dot(48-w,h); dot(47+w,h);
        if (!r) for (uint8_t u=48-w; u<48+w; ++u) dot(u,h);
        if (r&1) dot(46-w,h);
    }
    // Broken cloud bands move faster than the continents.
    for (uint8_t i=0;i<38;++i) {
        int a=i*8+t*2;
        if (sine(a)>-25) dot(29+i,25+(sine(a/2)>>4)-(i>>3));
        if (sine(a+80)>0) dot(29+i,40+(sine(a/2+70)>>5));
    }
    // Approach along Earth's equator so the nose always points at its centre.
    // Turn each docking sprite row into a column. Mask only the hull
    // and a one-dot outline so the background shows around the taper.
    static const uint8_t radiusByColumn[] PROGMEM = {
        3,4,4,5,5,5,5,5,5,5,4,3,2,2,1
    };
    for (uint8_t i=0; i<15; ++i) {
        uint8_t x = t/4+i;
        uint8_t half = pgm_read_byte(radiusByColumn+i);
        uint8_t bits = (i && i<14) ? pgm_read_byte(commandArt()+i-1) : 0;
        for (uint8_t y=30-half; y<30+half; ++y) {
            if (y>=26 && y<34 && (bits & (128>>(y-26)))) dot(x,y);
            else pixels[y][x>>3] &= ~(1<<(x&7));
        }
    }
}

void earthReturn() {
    if (clockTick < 28) {
        module();
        drawLander();
    } else if (clockTick < 148) {
        earth(clockTick-28);
    } else {
        int h = (clockTick-148)/2;
        if (h >= 46) {
            state = Home;
            h = 46;
        } else {
            for (int i=-10;i<=10;++i) dot(40+i,h-15+(i*i>>4));
            for (int i=-9;i<=9;i+=9)
                line({int8_t(40+i),int8_t(h-10)},{40,int8_t(h)});
        }
        stamp(36,h,podArt(),5);
        for (int i=0;i<80;++i) dot(i,51+((i+clockTick)>>2&1));
    }
}
