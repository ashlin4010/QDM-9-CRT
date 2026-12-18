#ifndef NOVA_IMMORTAL
#define NOVA_IMMORTAL 1  // Set to 0 for normal damage.
#endif

// NOVA. Coordinates are in 80 x 60 graphics dots, with the HUD outside.
// A slot with x == 0 is free. All artwork and strings live in flash.
const uint8_t fighter[] PROGMEM = {0x80,0xc0,0x7c,0xff,0x7c,0xc0,0x80};
const uint8_t bug[] PROGMEM = {0x42,0x7e,0xdb,0xff,0x24,0x42};
const uint8_t dart[] PROGMEM = {0x0e,0x38,0x7e,0xe7,0x7e,0x38,0x0e};
const uint8_t logo[][7] PROGMEM = {
    {99,115,123,111,103,99,99}, {62,99,99,99,99,99,62},
    {99,99,99,99,54,28,8}, {28,54,99,99,127,99,99}
};

uint16_t record; // Survives trips to the menu.

struct Nova : Canvas<20> {
    enum Mode { Title, Flight, Victory, Lost };
    Mode mode;
    bool autopilot, paused, newFlight;
    uint16_t previous, score;
    uint8_t tick, sector, hull, shield, cooldown, pulse, reloadTime;
    uint8_t age, spawned, bossHP, beamY, flash;
    int8_t px, py, bossY;
    Point shots[10], pod;
    uint8_t twin;
    struct Drone { int8_t x, y, drift; };
    Drone fleet[4], sparks[5];
    Point blast;
    uint8_t burst;

    void sprite8(int x, int y, const uint8_t* data, uint8_t rows) {
        for (uint8_t i = 0; i < rows; ++i) {
            uint8_t bits = pgm_read_byte(data+i);
            for (uint8_t j = 0; bits; ++j, bits <<= 1)
                if (bits & 128) dot(x+j,y+i);
        }
    }

    void textAt(uint8_t row, uint8_t col, const char* str) {
        char c;
        while ((c = pgm_read_byte(str++))) video_memory[row][col++] = c;
    }

    void digits(uint8_t col, uint16_t value) {
        for (int i = 4; i >= 0; --i) {
            video_memory[1][col+i] = '0' + value % 10;
            value /= 10;
        }
    }

    void background() {
        for (uint8_t i = 0; i < 34; ++i) {
            uint8_t x = (i*53 - (tick >> (i&1))) & 127;
            if (x >= 80) continue;
            uint8_t y = (i*37 + i*i) % 57;
            if (mode == Title && y >= 7 && y <= 24) continue;
            dot(x,y);
            if ((i & 3) == 0) dot(x+1,y);
        }
        // Two layers of passing terrain, or the illuminated walls of the dock.
        for (int x = 0; x < 80; ++x) {
            int u = x + tick;
            if (sector == 3) {
                int edge = (u & 8) ? 2 : 0;
                dot(x,edge); dot(x,59-edge);
            } else {
                int ridge = 55 + (sine(u*5)>>5) + (sine(u*13)>>5);
                dot(x,ridge);
                if ((x+tick*2) & 2) dot(x,58 + (sine(12*(x+tick*2))>>6));
            }
        }
    }

    void titleScreen() {
        if (tick == 1) {
            promptLine(1, 9, PSTR("Q D M  -  9    /    01"));
            memset(video_memory[3], ' ', TEXT_COLUMNS);
            promptLine(25, 8, PSTR("START  /  LAUNCH MISSION"));
            promptLine(27, 10, PSTR("SELECT  /  AUTOPILOT"));
        }
        for (uint8_t n = 0; n < 4; ++n)
            for (uint8_t r = 0; r < 7; ++r) {
                uint8_t bits = pgm_read_byte(&logo[n][r]);
                for (uint8_t c = 0; c < 7; ++c) {
                    if (!(bits & (64 >> c))) continue;
                    int x = 6 + 17*n + 2*c + (6-r)/2;
                    int y = 9 + 2*r;
                    dot(x,y); dot(x+1,y); dot(x,y+1); dot(x+1,y+1);
                }
            }
        const int y = 39 + (sine(tick*4)>>4);
        sprite8(36,y-3,fighter,7);
        // Start at the engine centre, then trace the ship's earlier positions.
        for (int i = 0; i < 25; ++i) {
            dot(35-i, 39 + (sine((tick-i)*4)>>4));
        }
        for (int i = 0; i < 3; ++i) sprite8(51+i*10,32+(sine(4*tick+32*i)>>3),bug,6);
    }

    void beginSector() {
        memset(fleet,0,sizeof fleet);
        memset(shots,0,sizeof shots);
        memset(sparks,0,sizeof sparks);
        px = 12; py = 29;
        age = spawned = burst = flash = cooldown = pulse = reloadTime = 0;
        pod.x = 0;
        shield = 20;
        bossHP = 32;
        bossY = 30;
        beamY = 30;
    }

    void launch(bool automatic) {
        newFlight = true;
        mode = Flight;
        autopilot = automatic;
        paused = false;
        score = 0;
        hull = 5;
        twin = 0;
        sector = 1;
        beginSector();
    }

    void explode(int x, int y) {
        blast.x = x; blast.y = y;
        burst = 7;
    }

    void damage() {
        if (shield || !hull) return;
        // Keep the last hull point in manual play without changing hit feedback.
        if (!NOVA_IMMORTAL || autopilot || hull > 1) --hull;
        shield = 30;
        explode(px,py);
    }

    void fireAtPlayer(int x, int y) {
        for (Drone& b : sparks) {
            if (b.x) continue;
            b.x = x; b.y = y;
            b.drift = py > y+8 ? 1 : py < y-8 ? -1 : 0;
            return;
        }
    }

    void destroy(Drone& d) {
        explode(d.x,d.y);
        d.x = 0;
        score += 100;
    }

    uint16_t pilot() {
        int target = bossY;
        bool danger = false;
        if (sector != 3) {
            int closest = 90;
            target = 30;
            for (const Drone& d : fleet)
                if (d.x > px && d.x < closest) {
                    closest = d.x;
                    target = d.y;
                    danger = closest < 29;
                }
        } else if (age % 80 >= 54) target = beamY > 28 ? 12 : 45;
        for (const Drone& b : sparks)
            if (b.x && b.x < px+14 && abs(py-b.y) < 7) danger = true;
        if (pod.x > px && pod.x < px+24) target = pod.y;
        uint16_t keys = snes::B;
        if (danger && !cooldown) keys |= snes::A;
        if (target < py-1) keys |= snes::Up;
        if (target > py+1) keys |= snes::Down;
        return keys;
    }

    void fly(uint16_t keys) {
        if (twin) --twin;
        if (shield) --shield;
        if (cooldown) --cooldown;
        if (pulse) --pulse;
        if (reloadTime) --reloadTime;
        if (flash) --flash;
        if (burst) --burst;
        if ((keys & snes::Left) && px > 7) px -= 2;
        if ((keys & snes::Right) && px < 46) px += 2;
        if ((keys & snes::Up) && py > 7) py -= 2;
        if ((keys & snes::Down) && py < 49) py += 2;
        if ((keys & snes::A) && !cooldown) {
            cooldown = 96;
            pulse = 10;
            shield = 18;
            memset(sparks,0,sizeof sparks);
            for (Drone& d : fleet) if (d.x) destroy(d);
            if (sector == 3) {
                bossHP = bossHP > 4 ? bossHP - 4 : 0;
                flash = 4;
            }
        }
        if ((keys & (snes::B | snes::Y)) && !reloadTime) {
            int remaining = twin ? 2 : 1;
            for (Point& p : shots) if (!p.x) {
                p.x = px+3;
                p.y = py + (twin ? (remaining == 2 ? -3 : 3) : 0);
                reloadTime = 4;
                if (!--remaining) break;
            }
        }
    }

    void rescue() {
        if (age == 65 || age == 170) {
            pod.x = 76;
            pod.y = age == 65 ? 15 : 41;
        }
        if (pod.x && --pod.x && abs(pod.x-px) < 6 && abs(pod.y-py) < 6) {
            pod.x = 0;
            twin = 90;
            score += 250;
        }
    }

    void enemies() {
        if (sector == 3) {
            // Warn along a fixed lane, then sweep it with the carrier beam.
            uint8_t beat = age % 80;
            if (beat < 54) bossY = 30 + ((sine(age*3)*16)>>6);
            if (beat == 54) beamY = bossY;
            if (beat < 50 && !(beat % 12)) fireAtPlayer(59,bossY);
            if (beat >= 68 && beat < 76 && abs(py-beamY) <= 4) damage();
        } else {
            // Release four flights of three, with a short break between flights.
            if (spawned < 12 && age >= (spawned/3)*(sector == 1 ? 56 : 44) + (spawned%3)*7) {
                for (Drone& d : fleet) if (!d.x) {
                    d.x = 76;
                    d.y = 9 + ((spawned*17 + sector*7) % 39);
                    d.drift = spawned & 1 ? 1 : -1;
                    ++spawned;
                    break;
                }
            }
            for (Drone& d : fleet) if (d.x) {
                d.x -= (sector == 2 && (age&1)) ? 2 : 1;
                if (!(age & 1)) d.y += d.drift;
                if (d.y <= 7) d.drift = 1;
                if (d.y >= 49) d.drift = -1;
                if (d.x == 53 || (sector == 2 && d.x == 32)) fireAtPlayer(d.x,d.y);
                if (abs(d.x-px) < 7 && abs(d.y-py) < 5) {
                    damage();
                    d.x = 0;
                } else if (d.x < 2) d.x = 0;
            }
        }
        for (Drone& b : sparks) if (b.x) {
            b.x -= 2;
            if (age & 1) b.y += b.drift;
            if (abs(b.x-px) < 5 && abs(b.y-py) < 4) {
                damage();
                b.x = 0;
            } else if (b.x < 2 || b.y < 1 || b.y > 58) b.x = 0;
        }
    }

    void shoot() {
        for (Point& p : shots) if (p.x) {
            p.x += 4;
            if (p.x >= 80) { p.x = 0; continue; }
            if (sector == 3 && p.x >= 59 && abs(p.y-bossY) < 9) {
                if (bossHP) --bossHP;
                score += 25;
                flash = 2;
                p.x = 0;
                continue;
            }
            for (Drone& d : fleet)
                if (d.x && abs(p.x-d.x) <= 5 && abs(p.y-d.y) <= 4) {
                    destroy(d);
                    p.x = 0;
                    break;
                }
        }
    }

    void carrier() {
        int8_t y = bossY;
        for (int sign = -1; sign <= 1; sign += 2) {
            Point tip = {55,int8_t(y + sign*11)};
            Point rear = {76,int8_t(y + sign*13)};
            Point core = {62,int8_t(y + sign*4)};
            line(tip,rear); line(tip,core);
            line(core,{72,int8_t(y + sign*6)});
            line(rear,{72,int8_t(y + sign*6)});
            for (int i = 0; i < 4; ++i)
                dot(62 + i*3, y + sign*9);
        }
        line({72,int8_t(y-6)},{72,int8_t(y+6)});
        for (int i = 0; i < 16; ++i) {
            dot(63 + ((cosine(i*16)*4)>>6), y + ((sine(i*16)*4)>>6));
            if (flash) dot(59 + i%8,y-1+i/8);
        }
        uint8_t beat = age % 80;
        if (beat >= 54 && beat < 76) {
            for (int i = 0; i < 60; ++i) {
                if (beat < 68) {
                    if (!((i+age) & 3)) dot(i,beamY);
                } else {
                    dot(i,beamY-1); dot(i,beamY+1);
                    if (i & 1) dot(i,beamY);
                }
            }
        }
    }

    void renderFlight() {
        if (sector == 3) carrier();
        if (pod.x) {
            dot(pod.x-1,pod.y); dot(pod.x,pod.y); dot(pod.x+1,pod.y);
            dot(pod.x,pod.y-1); dot(pod.x,pod.y+1);
            for (int i = -4; i <= 4; ++i) {
                int h = 4-abs(i);
                dot(pod.x+i,pod.y-h); dot(pod.x+i,pod.y+h);
            }
        }
        for (const Drone& d : fleet)
            if (d.x) sprite8(d.x-4,d.y-3,sector == 1 ? bug : dart,sector == 1 ? 6 : 7);
        for (const Drone& b : sparks) if (b.x) {
            dot(b.x,b.y-1); dot(b.x,b.y+1); dot(b.x-1,b.y); dot(b.x+1,b.y);
        }
        for (const Point& p : shots) if (p.x)
            for (int j = 0; j < 4; ++j) dot(p.x-j,p.y);
        if (!shield || (tick & 3)) sprite8(px-4,py-3,fighter,7);
        dot(px-5,py); dot(px-6-(tick&1),py);
        if (pulse || burst) {
            for (int a = 0; a < 256; a += 8) {
                int c = cosine(a), s = sine(a);
                if (pulse) {
                    int radius = (11-pulse)*7;
                    dot(px+((c*radius)>>6),py+((s*radius)>>6));
                }
                if (burst && !(a & 16)) {
                    int radius = 9-burst;
                    dot(blast.x+((c*radius)>>6),blast.y+((s*radius)>>6));
                }
            }
        }
    }

    void instruments() {
        if (newFlight) {
            newFlight = false;
            promptLine(1,1,PSTR("HULL         SCORE         HI"));
            promptLine(3,1,PSTR("PULSE"));
        }
        for (uint8_t i = 0; i < 5; ++i) video_memory[1][6+i] = i < hull ? '#' : '.';
        digits(20,score);
        digits(31,record);
        for (int i = 0; i < 8; ++i)
            video_memory[3][7+i] = cooldown <= (7-i)*12 ? '=' : '.';
        if (sector == 1) textAt(3,22,PSTR("01 / MOON PASS"));
        if (sector == 2) textAt(3,22,PSTR("02 / THE SWARM"));
        if (sector == 3) {
            textAt(3,18,PSTR("CARRIER  "));
            for (int i = 0; i < 11; ++i) video_memory[3][27+i] = bossHP > i*3 ? '#' : '.';
        }
        if (paused) {
            promptLine(25,10,PSTR("PAUSED  /  START"));
            promptLine(27,0,nullptr);
        } else if (mode == Victory || mode == Lost) {
            if (mode == Victory) promptLine(25,9,PSTR("CARRIER DOWN  /  CLEAR"));
            else promptLine(25,11,PSTR("SIGNAL LOST"));
            promptLine(27,10,PSTR("START  /  RETRY"));
        } else {
            if (autopilot) promptLine(25,5,PSTR("DEMO   /   PRESS START TO FLY"));
            else promptLine(25,3,PSTR("B  FIRE     A  PULSE     START  II"));
            if (sector == 3 && age%80 >= 54 && age%80 < 68)
                promptLine(27,10,PSTR("!  BEAM LOCK  !"));
            else if (pod.x) promptLine(27,6,PSTR("RESCUE  +  FOR TWIN FIRE"));
            else if (twin) promptLine(27,11,PSTR("TWIN FIRE ONLINE"));
            else promptLine(27,0,nullptr);
        }
    }

    void novaFrame(uint16_t keys) {
        const uint16_t pressed = keys & ~previous;
        previous = keys;
        if (pressed & snes::Start) {
            if (mode != Flight || autopilot) launch(false);
            else paused = !paused;
        } else if (pressed & snes::Select) {
            if (mode == Title) launch(true);
            else { mode = Title; tick = 0; paused = false; }
        }
        if (!paused) ++tick;
        if (mode == Title) {
            background();
            titleScreen();
            if (tick == 112) launch(true);
            return;
        }
        if (mode == Flight && !paused) {
            fly(autopilot ? pilot() : keys);
            rescue();
            enemies();
            shoot();
            bool empty = true;
            for (const Drone& d : fleet) if (d.x) empty = false;
            if (!hull) {
                mode = Lost;
                tick = 0;
            } else if (sector == 3 && !bossHP) {
                score += 1000;
                mode = Victory;
                tick = 0;
            } else if (sector < 3 && spawned == 12 && empty) {
                ++sector;
                if (hull < 5) ++hull;
                beginSector();
            } else if (++age == 240 && sector == 3) age = 0;
            if (!autopilot && score > record) record = score;
        }
        background();
        if (mode == Flight) renderFlight();
        else {
            for (int i = 0; i < 48; ++i) {
                int r = (tick + 7*i) & 63;
                dot(40+((cosine(i*37)*r)>>6),30+((sine(i*37)*r)>>6));
            }
            if (mode == Victory) sprite8(12+tick,28,fighter,7);
            if (tick >= 80) { mode = Title; tick = 0; }
        }
        instruments();
    }
};
