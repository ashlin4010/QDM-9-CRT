#include "demo.h"
#if ACTIVE_DEMO == DEMO_DROP_LAB
#include <string.h>

namespace {
const int Width = 12, Height = 22;
const uint16_t Full = (1u << Width) - 1;
const uint8_t FallFrames = 2;

// Each row is a bitmap, starting at the floor. Bit zero is the left edge.
uint16_t board[Height];
struct Piece {
    uint8_t bits[3];
    uint8_t w, h;
};
const Piece shapes[] = {
    {{7,0,0},3,1}, {{3,1,0},2,2}, {{7,5,0},3,2}, {{3,3,1},2,3},
    {{2,7,2},3,3}, {{7,1,1},3,3}, {{3,0,0},2,1}, {{3,3,0},2,2},
    {{6,3,1},3,3}, {{7,2,0},3,2}
};

Piece rotate(const Piece& p) {
    Piece result = {{0,0,0}, p.h, p.w};
    for (int y = 0; y < p.h; ++y)
        for (int x = 0; x < p.w; ++x)
            if (p.bits[y] & (1 << x))
                result.bits[p.w - 1 - x] |= 1 << y;
    return result;
}

uint16_t seed = 371;
Piece drawPiece() {
    seed = seed * 25173u + 13849u;
    return shapes[(seed >> 8) % (sizeof shapes / sizeof shapes[0])];
}

bool fits(const Piece& p, int x, int y) {
    if (y < 0 || y + p.h > Height || x < 0 || x + p.w > Width) return false;
    for (int i = 0; i < p.h; ++i)
        if (board[y + i] & (p.bits[i] << x)) return false;
    return true;
}

Piece active, nextPiece, choice;
int8_t x, y, targetX, targetY;
uint16_t lines, best;
uint32_t score;
uint8_t timer;
enum Phase { Start, Spawn, Falling, Clearing, Finished };
Phase phase = Start;

// Prefer low placements, reward full rows and avoid trapping air.
// Only consider routes reachable by sliding across the top before dropping.
bool planDrop() {
    int bestCost = 32767;
    Piece p = active;
    for (int turn = 0; turn < 4; ++turn, p = rotate(p)) {
        int top = Height - p.h;
        int left = (Width - p.w) / 2;
        if (!fits(p, left, top)) continue;
        while (fits(p, left - 1, top)) --left;
        for (int col = left; fits(p, col, top); ++col) {
            int bottom = top;
            while (fits(p, col, bottom - 1)) --bottom;
            int cost = 5 * bottom + 3 * p.h;
            uint16_t below = bottom ? board[bottom - 1] : Full;
            for (int i = 0; i < p.h; ++i) {
                uint16_t cells = p.bits[i] << col;
                uint16_t gaps = cells & ~below;
                while (gaps) {
                    cost += 24;
                    gaps &= gaps - 1;
                }
                below = board[bottom + i] | cells;
                if (below == Full) cost -= 45;
            }
            if (cost < bestCost) {
                bestCost = cost;
                choice = p;
                targetX = col;
                targetY = bottom;
            }
        }
    }
    return bestCost != 32767;
}

void label(int col, int row, const char* text) {
    while (*text) video_memory[row][col++] = *text++;
}

void number(int row, uint32_t n) {
    for (int col = 37; col >= 30; --col) {
        video_memory[row][col] = '0' + n % 10;
        n /= 10;
    }
}

void panel() {
    memset(video_memory, ' ', sizeof video_memory);
    label(1, 1, "+------------------------+");
    label(1, 24,"+------------------------+");
    for (int r = 2; r < 24; ++r)
        video_memory[r][1] = video_memory[r][26] = '|';
    label(29, 2, "DROP LAB");
    label(29, 3, "--------");
    label(29, 5, "NEXT");
    label(29, 11, "SCORE");
    label(29, 15, "LINES");
    label(29, 19, "BEST");
    label(29, 23, "AUTOPLAY");
    label(2, 26, "FILL ROWS   /   CHAIN CLEARS");
    number(12, score);
    number(16, lines);
    number(20, best);
}

void preview() {
    for (int i = 0; i < 3; ++i) {
        label(30, 9 - i, "      ");
        for (int j = 0; j < nextPiece.w; ++j)
            if (nextPiece.bits[i] & (1 << j))
                label(30 + 2 * j, 9 - i, "[]");
    }
}

void paintPiece(int col, int row, const char* glyph) {
    for (int i = 0; i < active.h; ++i)
        for (int j = 0; j < active.w; ++j)
            if (active.bits[i] & (1 << j))
                label(2 + 2 * (col + j), 23 - row - i, glyph);
}

void drawBoard(bool flash) {
    for (int i = 0; i < Height; ++i)
        for (int j = 0; j < Width; ++j)
            label(2 + 2*j, 23-i, flash && board[i] == Full ? "==" :
                  (board[i] & (1 << j)) ? "[]" : "  ");
}

void settle() {
    bool clear = false;
    for (int i = 0; i < active.h; ++i) {
        board[y + i] |= active.bits[i] << x;
        if (board[y + i] == Full) clear = true;
    }
    paintPiece(x, y, "[]");
    score += 5;
    number(12, score);
    if (clear) {
        drawBoard(true);
        timer = 10;
        phase = Clearing;
    } else phase = Spawn;
}

void removeRows() {
    int out = 0;
    for (int i = 0; i < Height; ++i)
        if (board[i] != Full) board[out++] = board[i];
    int count = Height - out;
    while (out < Height) board[out++] = 0;
    lines += count;
    score += 100 * count * count;
    if (lines > best) best = lines;
    number(12, score);
    number(16, lines);
    number(20, best);
    drawBoard(false);
}
}

void demoFrame() {
    switch (phase) {
    case Start:
        memset(board, 0, sizeof board);
        lines = score = 0;
        panel();
        nextPiece = drawPiece();
        phase = Spawn;
        break;
    case Spawn:
        active = nextPiece;
        if (!planDrop()) {
            label(7, 12, "  STACK FULL  ");
            timer = 100;
            phase = Finished;
            break;
        }
        active = choice;
        nextPiece = drawPiece();
        preview();
        x = (Width - active.w) / 2;
        y = Height - active.h;
        paintPiece(targetX, targetY, "..");
        paintPiece(x, y, "<>");
        timer = FallFrames;
        phase = Falling;
        break;
    case Falling:
        if (--timer) break;
        timer = FallFrames;
        if (x == targetX && y == targetY) {
            settle();
            break;
        }
        paintPiece(x, y, "  ");
        if (x != targetX) x += x < targetX ? 1 : -1;
        else --y;
        paintPiece(targetX, targetY, "..");
        paintPiece(x, y, "<>");
        break;
    case Clearing:
        if (--timer) break;
        removeRows();
        phase = Spawn;
        break;
    case Finished:
        if (!--timer) phase = Start;
        break;
    }
}
#endif
