// Starflight uses the same off-screen dots, trig table and line routine as
// the wireframe show. Sprites live in flash. Spaces are transparent.
const char skiff[][22] PROGMEM = {
    "  ##                 ",
    "  ###     ####       ",
    "  #.##   #..###      ",
    "  #..####....####    ",
    "####.............##  ",
    "#..###..#######....##",
    "####....#.....###### ",
    "   ######..###       ",
    "      #..##          ",
    "     ####            "
};
const char scout[][16] PROGMEM = {
    "     #####     ",
    "    #..#..#    ",
    "   #.......#   ",
    " ############# ",
    "#..#..#..#..#.#",
    " ############# ",
    "    ##   ##    "
};
const char rock[][12] PROGMEM = {
    "   #####   ",
    "  #...#.## ",
    " #..##...# ",
    "#........# ",
    "#...##....#",
    " #.......##",
    " #..#...#  ",
    "  ######   "
};

struct Starflight : Canvas<24> {
    uint8_t shot, tick;

    template<int H, int W>
    void sprite(int x, int y, const char (&art)[H][W]) {
        for (int r = 0; r < H; ++r) {
            if ((unsigned)(y+r) >= 72) continue;
            for (int c = 0; c < W-1; ++c) {
                if ((unsigned)(x+c) >= 80) continue;
                char ink = pgm_read_byte(&art[r][c]);
                if (ink == ' ') continue;
                uint8_t& byte = pixels[y+r][(x+c) >> 3];
                uint8_t bit = 1 << ((x+c) & 7);
                if (ink == '#') byte |= bit;
                else byte &= ~bit;
            }
        }
    }

    void ship(int x, int y, uint8_t t) {
        sprite(x, y-5, skiff);
        int length = 4 + ((t*5) & 7);
        for (int i = 1; i <= length; ++i) {
            dot(x-i, y);
            if (i < length/2) dot(x-i, y + ((t & 1) ? 1 : -1));
        }
    }

    void sky(uint8_t t) {
        for (uint8_t i = 0; i < 46; ++i) {
            int x = (i*53 + 256 - (t >> (i%3))) & 127;
            int y = (i*23 + i*i) % 69;
            dot(x, y);
            if (i%3 == 0) dot(x+1, y);
            if (((i*13 + t) & 63) < 3) {
                dot(x-1,y); dot(x+1,y); dot(x,y-1); dot(x,y+1);
            }
        }
    }

    // A ringed planet with a dark limb. Hide the far arc behind the disc.
    void planet(int cx) {
        const int cy = 18;
        static const uint8_t halfWidth[] PROGMEM = {12,12,12,12,11,11,10,10,9,8,7,5,0};
        for (int y = -12; y <= 12; ++y) {
            int w = pgm_read_byte(halfWidth + abs(y));
            for (int x = -w; x <= w; ++x) {
                int u = cx+x;
                if (x == -w || x == w || (x < -w/2 && ((x+y)&1) == 0))
                    dot(u,cy+y);
                else
                    pixels[cy+y][u>>3] &= ~(1 << (u&7));
            }
        }
        for (int x = -21; x <= 21; ++x) {
            int y = cy - (x>>2);
            int arc = (441 - x*x) >> 7;
            dot(cx+x, y+arc);
            if (abs(x) > 11) dot(cx+x, y-arc);
        }
    }

    void lunarRun(uint8_t t) {
        sky(t);
        planet(60 - (t>>3));
        for (int i = 0; i < 80; ++i) {
            int a = i + t;
            int ridge = 53 + (sine(5*a)>>3) + (sine(13*a)>>4);
            int nearY = 64 + (sine(8*(i+2*t))>>4) + (sine(19*(i+2*t))>>5);
            dot(i, ridge);
            dot(i, nearY);
            if (!(i & 1)) dot(i, nearY+2);
            if (!((i + 2*t) & 7)) dot(i, nearY+4);
        }
        int x = t < 44 ? t-22 : 22;
        int y = 37 + (sine(4*t)>>4);
        if (t > 96) y -= (t-96)/3;
        ship(x,y,t);
        if (t > 92) sprite(172-t, 10 + (sine(t*5)>>4), scout);
    }

    void pursuit(uint8_t t) {
        sky(t);
        int y = 29 + ((sine(4*t-32)*18)>>6);
        int lead = 29 + ((sine(4*t)*18)>>6);
        for (uint8_t i = 0; i < 5; ++i) {
            int x = 85 - ((2*t + i*27) & 127);
            // Choose a lane from the flight path as the rock passes the ships.
            // x falls by two per tick, keeping this phase fixed for its flight.
            int phase = 4*t + 2*x - 100;
            int h = sine(phase) > 0 ? 4 + i*2 : 51 + i*2;
            h += sine(3*t + i*41) >> 5;
            sprite(x,h,rock);
        }
        int exit = t > 104 ? t - 104 : 0;
        sprite(49 + (sine(t*2)>>3) + 2*exit,lead-3,scout);
        ship(16 + (cosine(2*t)>>4) + exit*2,y,t);
    }

    void jump(uint8_t t) {
        int speed = t < 64 ? t : 127-t;
        for (int i = 0; i < 54; ++i) {
            uint8_t a = i*97;
            int r = (i*31 + t*3) & 63;
            int tail = r - ((r*speed)>>7);
            int c = cosine(a), s = sine(a);
            for (int k = tail; k <= r; ++k)
                dot(40 + ((c*k)>>6),36 + ((s*k)>>6));
        }
        // Rear view of the swept wings shrinking towards the vanishing point.
        int span = 21 - t/5;
        if (span > 1) {
            int8_t y = 36 + span;
            for (int sign = -1; sign <= 1; sign += 2) {
                Point nose = {40, int8_t(y-span/2)};
                Point wing = {int8_t(40+sign*span), int8_t(y+span/4)};
                Point engine = {int8_t(40+sign*span/4),y};
                line(nose,wing);
                line(wing,engine);
                line(engine,nose);
                dot(engine.x, y+2);
                dot(engine.x, y+3+(t&1));
            }
        } else if (t < 108) {
            int radius = (t-99)*2;
            for (int i = -radius; i <= radius; ++i) {
                dot(40+i,36);
                dot(40,36+i);
            }
        }
    }

    void drawScene() {
        if (shot == 0) lunarRun(tick);
        else if (shot == 1) pursuit(tick);
        else jump(tick);
        if (++tick == 128) {
            tick = 0;
            if (++shot == 3) shot = 0;
        }
    }
};
