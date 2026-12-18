// SELENE: 256 position units per dot, 1024 angle units per revolution.
// Positive Y is down. One simulation step per rendered frame.

struct Selene : Canvas<20> {
    enum FlightState { Ready, Flying, Paused, Landed, Crashed, Returning, Home };
    enum Stage { Descent, Ascent, Orbit };
    Stage stage;
    enum Failure { Terrain, TooFast, Sliding, Tilted, Spinning, LostContact };
    FlightState state;
    Failure failure;
    int16_t x, y, vx, vy, angle;
    int8_t spin, jet;
    uint16_t fuel, previous, points;
    uint8_t terrain[80], site, pad, halfPad, deck, flame, clockTick;
    bool automatic, labelled;
    uint8_t lastPrompt;
    static const int MaxDrift = 48, MaxSink = 64, MaxTilt = 28, MaxSpin = 3;

    int altitude() { return deck - 5 - (y >> 8); }
    int limit(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }

    void loadSite(uint8_t index) {
        site = index;
        pad = site == 1 ? 21 : site == 2 ? 60 : 50;
        halfPad = 11 - 2*site;
        deck = 52 - 3*site;
        for (int i = 0; i < 80; ++i) {
            int d = abs(i-pad) - halfPad;
            int ridge = 45 + (sine(i*5+site*73)>>3) + (sine(i*17)>>4) + (sine(i*41)>>5);
            // Blend into the level pad without hiding its edges in a cliff.
            terrain[i] = d <= 0 ? deck : limit(ridge, deck-2*d, deck+d);
        }
    }

    void approach(uint8_t index) {
        stage = Descent;
        loadSite(index);
        x = (site == 1 ? 65 : 14) * 256;
        y = 10 * 256;
        vx = site == 1 ? -92 : 76;
        vy = 0;
        angle = spin = jet = flame = clockTick = 0;
        fuel = 520 - 50*site;
    }

    Point local(int u, int v) {
        int c = cosine(angle >> 2), s = sine(angle >> 2);
        Point p;
        p.x = (x + 128 + 4*(u*c-v*s)) >> 8;
        p.y = (y + 128 + 4*(u*s+v*c)) >> 8;
        return p;
    }

    void crash(Failure reason) {
        failure = reason;
        state = Crashed;
        clockTick = 0;
        jet = flame = 0;
    }

    void contact() {
        // Sample the hull, gear and foot tips in the same rotation used to draw them.
        static const int8_t probes[][2] PROGMEM = {
            {-5,5},{-3,5},{3,5},{5,5},{-3,3},{3,3},{-3,1},{3,1},
            {-3,-2},{3,-2},{-1,-4},{1,-4},{0,3}
        };
        bool touched = false;
        for (uint8_t i = 0; i < sizeof probes / sizeof probes[0]; ++i) {
            Point p = local((int8_t)pgm_read_byte(&probes[i][0]),
                            (int8_t)pgm_read_byte(&probes[i][1]));
            if (p.y < 0) continue;
            if (p.x < 0 || p.x >= 80) continue;
            if (p.y < terrain[p.x]) continue;
            if (abs(p.x-pad) > halfPad) return crash(Terrain);
            touched = true;
        }
        if (!touched) return;
        if (abs(angle) > MaxTilt) return crash(Tilted);
        if (abs(spin) > MaxSpin) return crash(Spinning);
        if (abs(local(-5,5).x-pad) > halfPad || abs(local(5,5).x-pad) > halfPad)
            return crash(Terrain);
        if (abs(vx) > MaxDrift) return crash(Sliding);
        if (abs(vy) > MaxSink) return crash(TooFast);
        if (stage == Descent)
            points += fuel + 100 + (MaxSink-abs(vy)) + (MaxDrift-abs(vx));
        y = (deck-5)*256;
        angle = spin = jet = flame = clockTick = 0;
        state = Landed;
    }

    bool burn(uint8_t cost) {
        if (fuel < cost) return false;
        fuel -= cost;
        return true;
    }

    void integrate(uint16_t keys) {
        int turn = !!(keys & snes::Right) - !!(keys & snes::Left);
        // Direct steering: release to hold the current angle. A levels without overshoot.
        int desired = (keys & snes::A) ? limit(-angle,-10,10) : turn*8;
        spin = desired && burn(1) ? desired : 0;
        angle += spin;
        if (angle >= 512) angle -= 1024;
        if (angle < -512) angle += 1024;

        int side = !!(keys & snes::R) - !!(keys & snes::L);
        jet = side && burn(2) ? side : 0;
        int power = keys & snes::B ? 6 : keys & snes::Y ? 2 : 0;
        flame = power && burn(power/2) ? power : 0;
        int c = cosine(angle >> 2), s = sine(angle >> 2);
        vx += (flame*s + 4*jet*c)/64;
        vy += 2 + (4*jet*s - flame*c)/64;
        // Substeps prevent a fast descent from skipping over a ridge.
        int steps = 1 + (abs(vx)+abs(vy))/256;
        int lastX = x, lastY = y;
        for (int i = 1; i <= steps && state == Flying; ++i) {
            x = lastX + vx*i/steps;
            y = lastY + vy*i/steps;
            // Switch when the centre crosses. Shift the substep origin too.
            if (x < 0 || x >= 80*256) {
                bool left = x < 0;
                int shift = left ? 80*256 : -80*256;
                lastX += shift;
                x += shift;
                loadSite((site + (left ? 2 : 1)) % 3);
            }
            if (y < 0 && i == steps) {
                rendezvous(!automatic);
                break;
            }
            contact();
        }
    }

    // Steer by banking the main engine. Level out for the final five dots.
    uint16_t pilot() {
        const int dx = pad*256 - x;
        const int targetVx = limit(dx/42, -120, 120);
        const int tilt = altitude() < 5 ? 0 : limit((targetVx-vx)*6, -128, 128);

        // Stay high while crossing the ridges, then descend over the pad.
        const int sink = limit((altitude() - abs(dx)/256)*6, 18, 75);
        uint16_t keys = vy >= sink ? snes::B : 0;
        // Half a rotation step of deadband prevents alternating left/right.
        if (angle < tilt-4) keys |= snes::Right;
        if (angle > tilt+4) keys |= snes::Left;
        return keys;
    }

    void stars() {
        for (int i = 0; i < 32; ++i) {
            int u = (i*37 + site*11)%80, v = (i*i+13*i+site*7)%37;
            if (v < terrain[u]-5) dot(u,v);
        }
    }

    void landscape() {
        stars();
        // A crescent above the landing site.
        int cx = site == 1 ? 12 : 67;
        for (int a = 0; a < 128; a += 4) {
            int h = 11 + ((cosine(a)*7)>>6);
            dot(cx-((sine(a)*7)>>6),h);
            dot(cx-((sine(a)*4)>>6),h);
        }
        for (int i = 0; i < 80; ++i) {
            int h = terrain[i];
            if (i) {
                int old = terrain[i-1];
                while (old != h) {
                    dot(i,old);
                    old += old < h ? 1 : -1;
                }
            }
            dot(i,h);
            if (abs(i-pad) <= halfPad) {
                dot(i,h+1);
                if ((i & 3) == 0) dot(i,h+3);
            } else {
                if (i & 1) dot(i,h+2);
                dot(i,h+4+((i*7)&7));
            }
        }
        for (int sign = -1; sign <= 1; sign += 2) {
            int u = pad+sign*halfPad;
            dot(u,deck-1); dot(u,deck-2);
            if (clockTick & 8) {
                dot(u,deck-4); dot(u-1,deck-4); dot(u+1,deck-4);
            }
        }
    }

    void drawLander() {
        if (state == Crashed) {
            int age = limit(clockTick,0,32);
            for (int i = 0; i < 24; ++i) {
                int u = (x>>8) + ((cosine(i*37)*age)>>6);
                int v = (y>>8) + ((sine(i*37)*age)>>6) + age*age/32 - age;
                if (u >= 0 && u < 80 && v < terrain[u]) dot(u,v);
            }
            return;
        }
        for (int side = -1; side <= 1; side += 2) {
            line(local(0,-4),local(3*side,-2));
            line(local(3*side,-2),local(3*side,1));
            line(local(2*side,1),local(4*side,5));
            line(local(3*side,5),local(5*side,5));
            line(local(side,1),local(2*side,3));
            dot(local(side,-1).x,local(side,-1).y);
        }
        line(local(-3,1),local(3,1));
        line(local(-2,3),local(2,3));
        if (flame) {
            Point tip = local(0,4+flame/2+(clockTick&1));
            line(local(-1,4),tip);
            line(local(1,4),tip);
        }
        if (jet) line(local(-4*jet,0),local(-(5+(clockTick&1))*jet,0));
    }

    void label(uint8_t r, uint8_t c, const char* p) {
        while (char ch = pgm_read_byte(p++)) video_memory[r][c++] = ch;
    }

    void number(int r, int c, int value) {
        for (int i = 2; i >= 0; --i) {
            video_memory[r][c+i] = '0'+value%10;
            value /= 10;
        }
    }

#include "apollo.inc"

    void instruments() {
        if (state == Returning || state == Home) {
            if (lastPrompt != state) {
                lastPrompt = state;
                labelled = false;
                memset(video_memory, ' ', 4*TEXT_COLUMNS);
                promptLine(25,7,state == Home ? PSTR("SPLASHDOWN  /  START NEXT") : PSTR("DOCKED  /  EARTH RETURN"));
                memset(video_memory[27], ' ', TEXT_COLUMNS);
            }
            return;
        }
        if (!labelled) {
            label(0,1,PSTR("SELENE  /  1     FUEL 000     ALT 000"));
            label(2,1,PSTR("DRIFT     SINK      TILT     SPIN"));
            labelled = true;
        }
        video_memory[0][12] = '1'+site;
        number(0,23,fuel);
        number(0,35,limit(stage == Orbit ? (y>>8)-20 : altitude(),0,99));
        int values[] = {vx,vy,stage == Orbit ? (x>>8)-40 : angle,spin};
        for (int i = 0; i < 4; ++i) {
            int n = values[i];
            int maxValue = i==0 ? MaxDrift : i==1 ? MaxSink : i==2 ? (stage == Orbit ? 2 : MaxTilt) : MaxSpin;
            int col = i*10+1;
            video_memory[3][col] = n < 0 ? '-' : '+';
            number(3,col+1,i==2 && stage != Orbit ? abs(n)*45/128 : abs(n));
            video_memory[3][col+5] = abs(n)>maxValue ? '!' : ' ';
        }

        // Leave the live prompt rows alone until the displayed message changes.
        const uint8_t prompt = state | (automatic ? 8 : 0) | (fuel ? 16 : 0) | (stage<<5);
        if (prompt == lastPrompt) return;
        lastPrompt = prompt;
        memset(video_memory[25], ' ', TEXT_COLUMNS);
        memset(video_memory[27], ' ', TEXT_COLUMNS);
        label(0,31,stage == Orbit ? PSTR("GAP") : PSTR("ALT"));
        label(2,21,stage == Orbit ? PSTR("OFFSET") : PSTR("TILT  "));
        if (state == Ready) {
            label(25,2,PSTR("START  /  FLY       SELECT  /  DEMO"));
            label(27,3,PSTR("LAND BETWEEN THE FLASHING LIGHTS"));
        } else if (state == Paused) label(25,10,PSTR("PAUSED  /  START"));
        else if (state == Landed) {
            label(25,2,PSTR("SOFT LANDING"));
            label(25,22,PSTR("SCORE"));
            number(25,29,points/1000);
            number(25,32,points%1000);
            label(27,8,PSTR("HOLD B  /  LAUNCH"));
        } else if (state == Crashed) {
            switch (failure) {
                case Terrain: label(25,12,stage == Orbit ? PSTR("HULL IMPACT") : PSTR("MISSED PAD")); break;
                case TooFast: label(25,10,PSTR("HARD LANDING")); break;
                case Sliding: label(25,10,PSTR("EXCESS DRIFT")); break;
                case Tilted: label(25,10,PSTR("EXCESS TILT")); break;
                case Spinning: label(25,10,PSTR("EXCESS SPIN")); break;
                case LostContact: label(25,10,PSTR("SIGNAL LOST")); break;
            }
            label(27,10,PSTR("START  /  RETRY"));
        } else if (automatic) label(25,6,PSTR("DEMO  /  START TO TAKE OVER"));
        else if (stage == Orbit) {
            label(25,5,PSTR("D-PAD THRUST   SELECT RETRY"));
            label(27,4,PSTR("DOCK SLOWLY UNDER THE CAPSULE"));
        } else if (stage == Ascent) label(25,5,PSTR("B  /  CLIMB INTO ORBIT"));
        else {
            label(25,2,PSTR("B BURN   Y TRIM   A LEVEL   L/R JETS"));
            label(27,4,fuel ? PSTR("! = UNSAFE FOR TOUCHDOWN") : PSTR("FUEL EMPTY  /  COASTING"));
        }
    }

    void seleneFrame(uint16_t buttons) {
        uint16_t pressed = buttons & ~previous;
        previous = buttons;
        if ((pressed & snes::Select) && stage == Orbit && state != Returning && state != Home) {
            automatic = false;
            rendezvous();
        } else if (pressed & snes::Select) {
            points = 0;
            automatic = state == Ready;
            approach(0);
            state = automatic ? Flying : Ready;
        } else if (pressed & snes::Start) {
            if (automatic) automatic = false;
            else if (state == Flying) state = Paused;
            else if (state == Paused) state = Flying;
            else if (state == Crashed && stage == Orbit) rendezvous();
            else if (state == Ready || state == Crashed || state == Home) {
                if (state == Home && site == 2) points = 0;
                approach(state == Home ? (site+1)%3 : site);
                state = Flying;
            }
        }
        if (state != Paused && state != Home && (state != Crashed || clockTick < 32)) ++clockTick;
        if (state == Landed && (automatic ? clockTick >= 50 : (pressed & snes::B))) {
            stage = Ascent;
            state = Flying;
            fuel = 450;
            vx = 0;
            vy = -64;
            y -= 256;
        }
        if (state == Flying) {
            if (stage == Orbit) dock(buttons);
            else integrate(automatic ? (stage == Ascent ? snes::B : pilot()) : buttons);
        }
        if (state == Home && automatic) {
            if (site == 2) points = 0;
            approach((site+1)%3);
            state = Flying;
        }
        if (state == Returning || state == Home) {
            earthReturn();
            return;
        }
        if (stage == Orbit) module();
        else landscape();
        drawLander();
    }
};
