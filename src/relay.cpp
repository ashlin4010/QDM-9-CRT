#include "demo.h"
#include "snes.h"
#include <avr/pgmspace.h>
#include <string.h>

namespace {
// 64 units per cell. The closed perimeter bounds every ray and movement.
const char station[][14] PROGMEM = {
    "#############",
    "#...#...#...3",
    "#.#.#.#.#.#.#",
    "#.#...#...#.#",
    "#.###.#####.#",
    "#...#...#...#",
    "###.###.#.#.#",
    "#...#...#.#.#",
    "#.#.2.#.#.#.#",
    "#.#...#...#.#",
    "#.#####.###.#",
    "E.......D...1",
    "#############"
};
const int8_t quarter[] PROGMEM = {
    0,2,3,5,6,8,9,11,12,14,16,17,19,20,22,23,24,26,27,29,30,32,
    33,34,36,37,38,39,41,42,43,44,45,46,47,48,49,50,51,52,53,54,
    55,56,56,57,58,59,59,60,60,61,61,62,62,62,63,63,63,64,64,64,64,64,64
};

int16_t px, py;
uint8_t heading, online;
bool doorOpen, escaped, mapOpen;
uint16_t previous;
bool demo;
uint8_t action, remaining;

int sine(uint8_t a) {
    uint8_t i = a & 63;
    int v = pgm_read_byte(quarter + ((a & 64) ? 64-i : i));
    return a & 128 ? -v : v;
}

void reset() {
    px = 96; py = 11*64 + 32;
    heading = online = 0;
    doorOpen = escaped = mapOpen = false;
    action = remaining = 0;
}

// Replay pad inputs through normal movement and interaction. A quarter turn
// takes 16 updates, and running covers one cell in four updates.
struct Step { uint16_t keys; uint8_t frames; };
const uint16_t run = snes::Up | snes::B;
const Step route[] PROGMEM = {
    {0,8}, {snes::Select,1}, {0,18}, {snes::Select,1},
    {run,24}, {0,5}, {snes::A,1}, {0,5},  // Bulkhead
    {run,16}, {0,5}, {snes::A,1}, {0,8},  // Relay 1
    {snes::Left,16}, {run,40}, {snes::Right,16},
    {0,5}, {snes::A,1}, {0,8},            // Relay 3
    {snes::Right,16}, {run,40}, {snes::Right,16}, {run,16},
    {snes::Right,16}, {run,16}, {snes::Left,16}, {run,8},
    {snes::Left,16}, {run,4}, {snes::Right,16},
    {0,5}, {snes::A,1}, {0,8},            // Relay 2
    {snes::Right,16}, {run,4}, {snes::Right,16}, {run,8},
    {snes::Right,16}, {run,16}, {snes::Right,16}, {run,24},
    {0,5}, {snes::A,1}, {0,120}           // Exit and hold the result
};

uint16_t demoInput() {
    if (action == sizeof route / sizeof route[0]) reset();
    if (!remaining) remaining = pgm_read_byte(&route[action].frames);
    uint16_t keys = pgm_read_word(&route[action].keys);
    if (!--remaining) ++action;
    return keys;
}

char cell(int x, int y) {
    char tile = pgm_read_byte(&station[y][x]);
    return tile == 'D' && doorOpen ? '.' : tile;
}

bool clearAt(int x, int y) {
    const int margin = 12;
    for (int i = -margin; i <= margin; i += 2*margin)
        for (int j = -margin; j <= margin; j += 2*margin)
            if (cell((x+i)>>6,(y+j)>>6) != '.') return false;
    return true;
}

void move(uint16_t buttons) {
    if (buttons & snes::Left) heading -= 4;
    if (buttons & snes::Right) heading += 4;
    int forward = !!(buttons & snes::Up) - !!(buttons & snes::Down);
    int side = !!(buttons & snes::R) - !!(buttons & snes::L);
    int speed = buttons & snes::B ? 16 : 10;
    if (forward && side) speed = speed*3/4;
    int dx = sine(heading+64), dy = sine(heading);
    int x = px + (forward*dx - side*dy)*speed/64;
    int y = py + (forward*dy + side*dx)*speed/64;
    // Resolve axes separately to slide along walls.
    if (clearAt(x,py)) px = x;
    if (clearAt(px,y)) py = y;
}

struct Hit {
    char tile;
    uint8_t u, shade;
    uint16_t distance;
};

// Grid DDA. Compare the next X/Y crossing by cross multiplication.
// The direction includes the camera plane, so t is the perpendicular depth.
Hit cast(int dx, int dy) {
    int x = px >> 6, y = py >> 6;
    int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    uint16_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    uint16_t nx = dx < 0 ? px & 63 : 64 - (px & 63);
    uint16_t ny = dy < 0 ? py & 63 : 64 - (py & 63);
    uint16_t tx = nx*ay, ty = ny*ax;
    bool vertical;
    char tile;
    do {
        vertical = !dy || (dx && tx <= ty);
        if (vertical) { x += sx; tx += 64*ay; nx += 64; }
        else { y += sy; ty += 64*ax; ny += 64; }
        tile = cell(x,y);
    } while (tile == '.');
    Hit h;
    h.tile = tile;
    h.distance = vertical ? (nx-64)*64/ax : (ny-64)*64/ay;
    // Only the low six coordinate bits select the repeating wall texture.
    uint16_t along = vertical ? py : px;
    along += (uint16_t(h.distance * uint16_t(vertical ? dy : dx)) >> 6);
    h.u = (along & 63) >> 2;
    h.shade = (vertical ? 0 : 1) + (h.distance > 145) + (h.distance > 260);
    return h;
}

bool relay(char t) { return t >= '1' && t <= '3'; }
bool powered(char t) { return relay(t) && (online & (1 << (t-'1'))); }

// 16 x 16 station panels. Sample a whole texture column with one depth step.
uint8_t surface(const Hit& h, uint8_t v) {
    uint8_t u = h.u;
    if (v == 0 || v == 15 || u == 0) return 0;
    if (v == 1 && u > 2 && u < 13) return 7;
    if (h.tile == '#') {
        if (v == 12 || u == 15) return 1;
        if (v > 12) return 2;
        if (u >= 4 && u <= 11 && v >= 4 && v <= 8) return (v & 1) ? 1 : 3;
        return 5 - h.shade;
    }
    if (h.tile == 'D') {
        if (u == 8 || u == 7) return 0;
        if (v == 7 || v == 8) return ((u+v)&2) ? 7 : 0;
        return 3;
    }
    if (u < 3 || u > 12) return (v & 2) ? 6 : 1;
    if (v < 3 || v > 12) return 2;
    if (h.tile == 'E') {
        if (online == 7) return 7;
        return u == v || u+v == 15 ? 7 : 0;
    }
    if (powered(h.tile)) return 6;
    return (u == 7 || u == 8 || v == 7 || v == 8) ? 7 : 0;
}

// Floor intersections for rows 13..23, in world units. Only the repeating
// tile coordinates matter, so the products can wrap at 16 bits.
uint8_t floorShade(uint8_t row, int dx, int dy) {
    static const uint16_t depths[] PROGMEM = {683,410,293,228,186,158,137,120,108,98,89};
    if (row < 13) return 0;
    uint16_t depth = pgm_read_word(depths + row - 13);
    uint8_t x = px + (uint16_t(depth * uint16_t(dx)) >> 6);
    uint8_t y = py + (uint16_t(depth * uint16_t(dy)) >> 6);
    if ((x & 63) < 3 || (y & 63) < 3) return 0;
    return 1 + (((x ^ y) >> 6) & 1);
}

void column(uint8_t* strip, int dx, int dy) {
    Hit h = cast(dx,dy);
    // Texture centre is 8.0 in 8.8 fixed point, horizon between rows 11 and 12.
    int16_t step = h.distance;
    int16_t sample = 2048 - 23*step;
    for (uint8_t row = 0; row < 24; ++row, sample += 2*step) {
        if (sample < 0) strip[row] = 0;
        else if (sample >= 4096) strip[row] = floorShade(row,dx,dy);
        else strip[row] = surface(h,sample >> 8);
    }
}

void view(RayBuffer& rays) {
    int dx = sine(heading+64), dy = sine(heading);

    // Two adjacent rays select the two dithered halves of a single glyph.
    for (int x = 0; x < 40; ++x) {
        int a = 4*x-79;
        column(rays.left, dx-dy*a/100, dy+dx*a/100);
        column(rays.right, dx-dy*(a+2)/100, dy+dx*(a+2)/100);
        for (int r = 0; r < 24; ++r) {
            uint8_t shades = 8*rays.left[r] + rays.right[r];
            video_memory[r+2][x] = shades ? 192 + shades : ' ';
        }
    }
}

void label(uint8_t row, uint8_t x, const char* p) {
    while (char c = pgm_read_byte(p++)) video_memory[row][x++] = c;
}

void map() {
    for (int r = 2; r < 26; ++r) memset(video_memory[r],' ',40);
    label(3,12,PSTR("STATION SCHEMATIC"));
    for (int y = 0; y < 13; ++y) {
        for (int x = 0; x < 13; ++x) {
            char t = cell(x,y);
            int col = 7 + 2*x;
            if (t == '#') video_memory[y+5][col] = video_memory[y+5][col+1] = '#';
            else if (t != '.') video_memory[y+5][col] = powered(t) ? '+' : t;
        }
    }
    static const char arrows[] PROGMEM = ">v<^";
    video_memory[5+(py>>6)][7+2*(px>>6)] = pgm_read_byte(arrows + (((heading+32)>>6)&3));
    label(19,5,PSTR("1 2 3  RELAYS      +  ONLINE"));
    label(21,5,PSTR("D  DOOR            E  EXIT"));
    label(24,7,PSTR("SELECT  /  RETURN TO VIEW"));
}

void hud(const Hit& target) {
    label(0,1,demo ? PSTR("RELAY  DEMO ") : PSTR("RELAY  /  09"));
    static const char compass[][3] PROGMEM = {"E ","SE","S ","SW","W ","NW","N ","NE"};
    label(0,17,compass[((heading+16)>>5)&7]);
    label(0,24,PSTR("POWER  ["));
    for (int i = 0; i < 3; ++i) video_memory[0][32+i*2] = online & (1<<i) ? '+' : '1'+i;
    video_memory[0][37] = ']';
    if (mapOpen) return;
    if (demo) promptLine(27,6,PSTR("PRESS A BUTTON TO TAKE OVER"));
    else if (target.distance > 88 || target.tile == '#') promptLine(27,2,PSTR("L/R STRAFE   B RUN   MAP SEL  X DEMO"));
    else if (target.tile == 'D') promptLine(27,10,PSTR("A  /  OPEN BULKHEAD"));
    else if (target.tile == 'E') {
        if (online == 7) promptLine(27,11,PSTR("A  /  EVACUATE"));
        else promptLine(27,6,PSTR("EXIT LOCKED  /  POWER 3 RELAYS"));
    } else if (powered(target.tile)) promptLine(27,12,PSTR("RELAY ONLINE"));
    else promptLine(27,9,PSTR("A  /  ACTIVATE RELAY"));
}
}

void relayFrame(uint16_t buttons, bool entering, RayBuffer& rays) {
    if (entering) { previous = 0; demo = false; }
    const uint16_t pressed = buttons & ~previous;
    previous = buttons;
    if (!demo && (pressed & snes::X)) {
        demo = true;
        reset();
    } else if (demo && pressed) {
        demo = false;
        mapOpen = false;
        if (escaped) reset();
        buttons = 0;
    } else if (entering || (pressed & snes::Start)) reset();
    const uint16_t input = demo ? demoInput() : pressed & buttons;
    if (escaped) return;
    if (input & snes::Select) mapOpen = !mapOpen;
    if (!mapOpen) move(demo ? input : buttons);
    Hit target = cast(sine(heading+64),sine(heading));
    if (!mapOpen && (input & snes::A) && target.distance <= 88) {
        if (target.tile == 'D') doorOpen = true;
        if (relay(target.tile)) online |= 1 << (target.tile-'1');
        if (target.tile == 'E' && online == 7) escaped = true;
        target = cast(sine(heading+64),sine(heading));
    }
    hud(target);
    if (escaped) {
        memset(video_memory,' ',sizeof video_memory);
        label(10,10,PSTR("ALL RELAYS ONLINE"));
        label(13,9,PSTR("EVACUATION COMPLETE"));
        label(17,10,demo ? PSTR("DEMO  /  LOOPING") : PSTR("START  /  REPLAY"));
    } else if (mapOpen) {
        // Movement and interactions are suspended while the map is open.
        if (input & snes::Select) {
            memset(video_memory[27], ' ', TEXT_COLUMNS);
            map();
        }
    } else view(rays);
}
