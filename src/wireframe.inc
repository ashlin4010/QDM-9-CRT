// 6144 / depth, for depths 64..127. The models fit inside a 28-dot radius.
const uint8_t perspective[] PROGMEM = {
    96, 94, 93, 91, 90, 89, 87, 86, 85, 84, 83, 81, 80, 79, 78, 77,
    76, 75, 74, 74, 73, 72, 71, 70, 69, 69, 68, 67, 66, 66, 65, 64,
    64, 63, 62, 62, 61, 60, 60, 59, 59, 58, 57, 57, 56, 56, 55, 55,
    54, 54, 53, 53, 52, 52, 52, 51, 51, 50, 50, 49, 49, 49, 48, 48,
};

struct Wireframe : Canvas<24> {
    uint8_t angle, scene, zoom;

    // Fixed-point rotation (64 = 1.0), followed by perspective projection.
    Point project(int x, int y, int z) {
        int s = sine(angle), c = cosine(angle);
        int u = (x*c - z*s) >> 6;
        int v = (x*s + z*c) >> 6;
        s = sine(angle * 3 + 19);
        c = cosine(angle * 3 + 19);
        int depth = 96 + ((y*s + v*c) >> 6);
        int scale = (pgm_read_byte(perspective + depth - 64) * zoom) >> 6;
        Point p;
        p.x = 40 + ((u * scale) >> 6);
        p.y = 36 + ((((y*c - v*s) >> 6) * scale) >> 6);
        return p;
    }

    void cube() {
        Point vertex[8];
        for (uint8_t i = 0; i < 8; ++i) {
            vertex[i] = project(i & 1 ? 15 : -15, i & 2 ? 15 : -15, i & 4 ? 15 : -15);
            // Each edge joins corners differing in just one coordinate.
            for (uint8_t bit = 1; bit <= 4; bit <<= 1)
                if (i & bit) line(vertex[i], vertex[i ^ bit]);
        }
    }

    void crystal() {
        Point top = project(0, -26, 0), bottom = project(0, 26, 0);
        Point prev = project(18, 0, 0);
        for (uint8_t i = 1; i <= 8; ++i) {
            uint8_t a = i * 32;
            Point p = project(18 * cosine(a) >> 6, 0, 18 * sine(a) >> 6);
            line(prev, p);
            line(p, i & 1 ? top : bottom);
            prev = p;
        }
    }

    void orbits() {
        for (uint8_t ring = 0; ring < 3; ++ring) {
            Point prev = {0,0};
            for (uint8_t i = 0; i <= 16; ++i) {
                int a = 24 * cosine(i * 16) >> 6;
                int b = 24 * sine(i * 16) >> 6;
                Point p = ring == 0 ? project(a,b,0) :
                          ring == 1 ? project(0,a,b) : project(b,0,a);
                if (i) line(prev, p);
                prev = p;
            }
        }
    }

    void stars() {
        for (uint8_t i = 0; i < 48; ++i) {
            uint8_t a = i * 97;
            int radius = (angle + i * 37) & 63;
            int8_t x = 40 + ((radius * cosine(a)) >> 6);
            int8_t y = 36 + ((radius * sine(a)) >> 6);
            dot(x,y);
            if (radius > 27) {
                dot(40 + (((radius-2) * cosine(a)) >> 6),
                    36 + (((radius-2) * sine(a)) >> 6));
            }
        }
    }

    void drawScene() {
        stars();

        // Scale up and down at the ends of each full rotation.
        const uint8_t ramp = angle < 128 ? angle : 256 - angle;
        zoom = ramp < 26 ? 3 * ramp : 78;
        if (scene == 0) cube();
        else if (scene == 1) crystal();
        else orbits();

        angle += 2;
        if (!angle && ++scene == 3) scene = 0;
    }
};
