// midpoint circle algo used from line 91   to line 112
// line algo used             from line 128  to line 158
// clipping used              from line 62   to line 89
// real time                  from line 2458 to line 2470
// theme 1  (Night)           from line 280  to line 387
// theme 2  (Day)             from line 388  to line 513
// theme 3  (Forest)          from line 514  to line 644
// theme 4  (Desert)          from line 645  to line 709
// theme 5  (Ocean)           from line 710  to line 816
// theme 6  (Mechanical)      from line 817  to line 1050
// theme 7  (City Skyline)    from line 1051 to line 1294
// theme 8  (Mountain & Sky)  from line 1295 to line 1457
// theme 9  (Ice & Snow)      from line 1458 to line 1613
// theme 10 (Outer Space)     from line 1614 to line 1775
// theme 11 (Volcano)         from line 1776 to line 1950
// theme 12 (Sakura Bloom)    from line 1951 to line 2135

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <sys/timeb.h>

// ----------------------------- globals -----------------------------
static int   winW = 800, winH = 800;
static int   cx, cy;
static int   R;

static int   sceneId = 0;
static bool  clipOn  = false;
static bool  helpOn  = true;
static int   clipHalfW = 220, clipHalfH = 160;
static int   clipCx = 0, clipCy = 0;

static double curSec = 0.0, curMin = 0.0, curHour = 0.0;

struct Color { float r, g, b; };

static const char* sceneNames[12] = {
    "Night - Stars & Moon",
    "Day - Sun & Birds",
    "Forest",
    "Desert Dunes",
    "Ocean Waves",
    "Mechanical Movement",
    "City Skyline",
    "Mountain & Sky",
    "Ice & Snow",
    "Outer Space",
    "Volcano",
    "Sakura Bloom"
};
static const int NUM_SCENES = 12;

// ------------------------- pixel & clipping ------------------------
static int  cs_xmin, cs_xmax, cs_ymin, cs_ymax;
static bool faceClipOn = false;
static int  faceClipR  = 0;

static inline void setClipRect() {
    cs_xmin = cx + clipCx - clipHalfW;
    cs_xmax = cx + clipCx + clipHalfW;
    cs_ymin = cy + clipCy - clipHalfH;
    cs_ymax = cy + clipCy + clipHalfH;
}

static inline bool inClip(int x, int y) {
    if (!clipOn) return true;
    return x >= cs_xmin && x <= cs_xmax && y >= cs_ymin && y <= cs_ymax;
}

static inline bool insideFace(int x, int y) {
    if (!faceClipOn) return true;
    int dx = x - cx, dy = y - cy;
    return dx*dx + dy*dy <= faceClipR * faceClipR;
}

static inline void putPixel(int x, int y) {
    if (!inClip(x, y)) return;
    if (!insideFace(x, y)) return;
    glVertex2i(x, y);
}

// ---------------------- midpoint circle algorithm ------------------
static void plot8(int xc_, int yc_, int x, int y) {
    putPixel(xc_ + x, yc_ + y); putPixel(xc_ - x, yc_ + y);
    putPixel(xc_ + x, yc_ - y); putPixel(xc_ - x, yc_ - y);
    putPixel(xc_ + y, yc_ + x); putPixel(xc_ - y, yc_ + x);
    putPixel(xc_ + y, yc_ - x); putPixel(xc_ - y, yc_ - x);
}

static void midpointCircle(int xc_, int yc_, int r) {
    if (r <= 0) { glBegin(GL_POINTS); putPixel(xc_, yc_); glEnd(); return; }
    int x = 0, y = r;
    int d = 1 - r;
    glBegin(GL_POINTS);
    plot8(xc_, yc_, x, y);
    while (x < y) {
        x++;
        if (d < 0) d += 2 * x + 1;
        else { y--; d += 2 * (x - y) + 1; }
        plot8(xc_, yc_, x, y);
    }
    glEnd();
}

static void thickCircle(int xc_, int yc_, int r, int t) {
    for (int i = 0; i < t; ++i) midpointCircle(xc_, yc_, r + i);
}

static void filledDisc(int xc_, int yc_, int r) {
    if (r <= 0) { glBegin(GL_POINTS); putPixel(xc_, yc_); glEnd(); return; }
    glBegin(GL_POINTS);
    for (int y = -r; y <= r; ++y) {
        int dx = (int)floor(sqrt((double)(r*r - y*y)) + 0.5);
        for (int x = -dx; x <= dx; ++x) putPixel(xc_ + x, yc_ + y);
    }
    glEnd();
}

// ----------------------- Bresenham line -----------------------------
static void bresenhamLine(int x0, int y0, int x1, int y1) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    glBegin(GL_POINTS);
    while (true) {
        putPixel(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
    glEnd();
}

static void thickLine(int x0, int y0, int x1, int y1, int thickness) {
    double dx = x1 - x0, dy = y1 - y0;
    double len = sqrt(dx*dx + dy*dy);
    if (len < 1e-6) { bresenhamLine(x0, y0, x1, y1); return; }
    double px = -dy / len;
    double py =  dx / len;
    int half = thickness / 2;
    for (int i = -half; i <= half; ++i) {
        int ox = (int)floor(px * i + 0.5);
        int oy = (int)floor(py * i + 0.5);
        bresenhamLine(x0 + ox, y0 + oy, x1 + ox, y1 + oy);
    }
}

// ----------------------- filled triangle (scanline) -----------------
static void filledTriangle(int x0, int y0, int x1, int y1, int x2, int y2) {
    if (y0 > y1) { std::swap(y0,y1); std::swap(x0,x1); }
    if (y0 > y2) { std::swap(y0,y2); std::swap(x0,x2); }
    if (y1 > y2) { std::swap(y1,y2); std::swap(x1,x2); }
    glBegin(GL_POINTS);
    for (int y = y0; y <= y2; ++y) {
        double xa, xb;
        if (y < y1) {
            double t1 = (y2==y0)?0:(double)(y-y0)/(y2-y0);
            double t2 = (y1==y0)?0:(double)(y-y0)/(y1-y0);
            xa = x0 + (x2-x0)*t1;
            xb = x0 + (x1-x0)*t2;
        } else {
            double t1 = (y2==y0)?0:(double)(y-y0)/(y2-y0);
            double t2 = (y2==y1)?0:(double)(y-y1)/(y2-y1);
            xa = x0 + (x2-x0)*t1;
            xb = x1 + (x2-x1)*t2;
        }
        int ia = (int)xa, ib = (int)xb;
        if (ia > ib) std::swap(ia, ib);
        for (int x = ia; x <= ib; ++x) putPixel(x, y);
    }
    glEnd();
}

// ------------------------ helpers -----------------------------
static void setColor(const Color& c) { glColor3f(c.r, c.g, c.b); }

static inline Color lerp(const Color& a, const Color& b, float t) {
    return { a.r + (b.r-a.r)*t, a.g + (b.g-a.g)*t, a.b + (b.b-a.b)*t };
}

static inline Color cclamp(Color c) {
    if (c.r > 1) c.r = 1; if (c.g > 1) c.g = 1; if (c.b > 1) c.b = 1;
    if (c.r < 0) c.r = 0; if (c.g < 0) c.g = 0; if (c.b < 0) c.b = 0;
    return c;
}

static void drawBackground(Color bg) {
    setColor(bg);
    glBegin(GL_QUADS);
        glVertex2i(0, 0); glVertex2i(winW, 0);
        glVertex2i(winW, winH); glVertex2i(0, winH);
    glEnd();
}

// fill the whole face circle with a vertical scanline gradient (top -> bottom)
static void fillFaceVerticalGradient(int faceR, Color top, Color bot) {
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= cy + faceR; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(cy + faceR - y) / (float)(2*faceR);
        Color c = lerp(top, bot, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();
}

// fill bottom band of face (y <= yTop) with given color — used for ground
static void fillGroundBand(int faceR, int yTop, Color c) {
    setColor(c);
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= yTop; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();
}

// stylised sitting-person silhouette at ground level (gx, groundY)
// flip = mirror horizontally
static void drawSittingPerson(int gx, int groundY, bool flip, Color body, Color head) {
    int d = flip ? -1 : 1;
    setColor(body);
    // bent legs (front)
    filledTriangle(gx, groundY, gx + d*22, groundY, gx + d*20, groundY + 10);
    filledTriangle(gx + d*8, groundY, gx + d*22, groundY, gx + d*22, groundY + 12);
    // torso (leaning slightly back)
    filledTriangle(gx, groundY, gx + d*4, groundY + 22, gx - d*6, groundY + 22);
    filledTriangle(gx, groundY, gx + d*4, groundY + 22, gx + d*8, groundY + 4);
    // arm propping behind
    thickLine(gx - d*2, groundY + 14, gx - d*12, groundY + 2, 3);
    // head
    setColor(head);
    filledDisc(gx + d*2, groundY + 28, 5);
    // shoulder bump
    setColor(body);
    filledDisc(gx + d*2, groundY + 22, 3);
}

// standing-person silhouette
static void drawStandingPerson(int gx, int groundY, Color body, Color head) {
    setColor(body);
    // legs
    thickLine(gx - 4, groundY, gx - 4, groundY + 18, 4);
    thickLine(gx + 4, groundY, gx + 4, groundY + 18, 4);
    // torso
    filledTriangle(gx - 7, groundY + 18, gx + 7, groundY + 18, gx, groundY + 34);
    filledTriangle(gx - 7, groundY + 18, gx + 7, groundY + 18, gx - 4, groundY + 34);
    filledTriangle(gx + 7, groundY + 18, gx + 4, groundY + 34, gx, groundY + 34);
    // arms
    thickLine(gx - 6, groundY + 30, gx - 12, groundY + 18, 3);
    thickLine(gx + 6, groundY + 30, gx + 12, groundY + 18, 3);
    // head
    setColor(head);
    filledDisc(gx, groundY + 40, 5);
    setColor(body);
    filledDisc(gx, groundY + 34, 3); // neck
}

// ============================================================
//   SCENE 1 — NIGHT
// ============================================================
static unsigned starSeed = 12345;
static unsigned rngNext() { starSeed = starSeed * 1103515245u + 12345u; return (starSeed >> 16) & 0x7FFF; }

static void drawScene_Night(int faceR) {
    // radial dark gradient
    for (int r = faceR; r >= 0; --r) {
        float t = (float)r / faceR;
        Color c = lerp({0.02f,0.02f,0.10f}, {0.06f,0.09f,0.24f}, t);
        setColor(c);
        midpointCircle(cx, cy, r);
    }

    // stars — deterministic positions, twinkle by curSec
    starSeed = 24680;
    int starCount = 90;
    for (int i = 0; i < starCount; ++i) {
        int sx, sy;
        do {
            sx = cx - faceR + rngNext() % (2 * faceR);
            sy = cy - faceR + rngNext() % (2 * faceR);
        } while ((sx-cx)*(sx-cx) + (sy-cy)*(sy-cy) > (int)(faceR*faceR * 0.88));
        double phase = i * 0.6 + curSec * 0.8;
        float br = 0.55f + 0.45f * (float)sin(phase);
        Color st = { br, br, br * 0.9f + 0.05f };
        setColor(st);
        int sz = (i % 11 == 0) ? 2 : 1;
        filledDisc(sx, sy, sz);
        // tiny cross for bright stars
        if (i % 17 == 0) {
            bresenhamLine(sx - 3, sy, sx + 3, sy);
            bresenhamLine(sx, sy - 3, sx, sy + 3);
        }
    }

    // shooting star animated
    double sh = fmod(curSec * 0.4, 4.0);
    if (sh < 1.0) {
        int shx = cx - faceR/2 + (int)(faceR * sh);
        int shy = cy + faceR/3 - (int)(faceR * sh * 0.3);
        setColor({1.0f, 1.0f, 0.9f});
        thickLine(shx - 20, shy + 6, shx, shy, 2);
        filledDisc(shx, shy, 2);
    }

    // crescent moon upper-right
    int mx = cx + (int)(R * 0.45);
    int my = cy + (int)(R * 0.45);
    int mr = (int)(R * 0.18);
    // glow halo
    for (int i = 8; i >= 1; --i) {
        float a = 0.05f + i * 0.02f;
        Color g = { 0.50f * a + 0.06f, 0.50f * a + 0.08f, 0.45f * a + 0.18f };
        setColor(g);
        midpointCircle(mx, my, mr + i * 2);
    }
    setColor({0.96f, 0.94f, 0.82f});
    filledDisc(mx, my, mr);
    // shadow disc to cut crescent
    setColor({0.06f, 0.09f, 0.24f});
    filledDisc(mx + mr/3, my + mr/4, (int)(mr * 0.92));
    // craters
    setColor({0.80f, 0.78f, 0.66f});
    filledDisc(mx - mr/3, my + mr/4, mr/8);
    filledDisc(mx - mr/2, my - mr/3, mr/10);
    filledDisc(mx - mr/5, my - mr/2, mr/12);

    // ground: very dark green hilly silhouette band along bottom
    int groundY = cy - (int)(R * 0.45);
    // soft hill curve via filled scanline using sin
    setColor({0.02f, 0.06f, 0.025f});
    glBegin(GL_POINTS);
    for (int x = cx - faceR; x <= cx + faceR; ++x) {
        double rel = (double)(x - cx) / faceR;
        int yTop = groundY + (int)(R * 0.05 * sin(rel * 3.2 + 0.5))
                          + (int)(R * 0.03 * sin(rel * 7.0));
        for (int y = cy - faceR; y <= yTop; ++y) {
            int dy = y - cy, dx = x - cx;
            if (dx*dx + dy*dy > faceR*faceR) continue;
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // 2 people sitting on ground looking up at moon — darker gray silhouettes
    Color silBody = {0.10f, 0.10f, 0.12f};
    Color silHead = {0.14f, 0.14f, 0.16f};
    int p1x = cx - (int)(R * 0.15), p1y = groundY + 4;
    int p2x = cx + (int)(R * 0.05), p2y = groundY + 2;
    drawSittingPerson(p1x, p1y, false, silBody, silHead); // facing right (toward moon)
    drawSittingPerson(p2x, p2y, false, silBody, silHead);

    // small campfire glow between them
    int fx = (p1x + p2x) / 2 + 14;
    int fy = groundY + 2;
    setColor({1.0f, 0.55f, 0.10f});
    filledDisc(fx, fy, 4);
    setColor({1.0f, 0.80f, 0.30f});
    filledDisc(fx, fy, 2);
    // flame flicker
    double fl = sin(curSec * 6.0) * 0.5 + 0.5;
    setColor({1.0f, 0.40f, 0.10f});
    filledTriangle(fx - 3, fy, fx + 3, fy, fx, fy + 8 + (int)(fl * 4));
}

// ============================================================
//   SCENE 2 — DAY
// ============================================================
static void drawScene_Day(int faceR) {
    fillFaceVerticalGradient(faceR,
        {0.30f, 0.60f, 0.95f},   // top deep sky
        {0.80f, 0.92f, 1.00f});  // bottom hazy

    // sun upper-left with rays
    int sxs = cx - (int)(R * 0.45);
    int sys = cy + (int)(R * 0.40);
    int sr  = (int)(R * 0.13);
    setColor({1.0f, 0.85f, 0.30f});
    for (int i = 0; i < 12; ++i) {
        double a = i * (M_PI / 6.0) + curSec * 0.02;
        int x0 = sxs + (int)(sr * 1.4 * cos(a));
        int y0 = sys + (int)(sr * 1.4 * sin(a));
        int x1 = sxs + (int)(sr * 2.1 * cos(a));
        int y1 = sys + (int)(sr * 2.1 * sin(a));
        thickLine(x0, y0, x1, y1, 4);
    }
    for (int i = 6; i >= 0; --i) {
        Color c = lerp({1.0f,0.85f,0.30f}, {1.0f,0.98f,0.75f}, 1.0f - i / 6.0f);
        setColor(c);
        filledDisc(sxs, sys, sr + i);
    }
    setColor({1.0f, 1.0f, 0.90f});
    filledDisc(sxs, sys, (int)(sr * 0.55));

    // clouds (groups of discs)
    auto cloud = [&](int x, int y, int s) {
        setColor({1.0f, 1.0f, 1.0f});
        filledDisc(x, y, s);
        filledDisc(x + s, y - s/3, (int)(s * 1.1));
        filledDisc(x + 2*s, y, s);
        filledDisc(x - s, y - s/4, s);
        setColor({0.85f, 0.88f, 0.95f});
        filledDisc(x + s, y + s/2, s);
    };
    cloud(cx + (int)(R*0.05), cy + (int)(R*0.55), (int)(R*0.06));
    cloud(cx - (int)(R*0.05), cy - (int)(R*0.30), (int)(R*0.05));
    cloud(cx + (int)(R*0.45), cy - (int)(R*0.10), (int)(R*0.045));

    // animated birds (M shapes), drift across face
    double drift = fmod(curSec * 8.0, R * 2.0) - R;
    setColor({0.10f, 0.10f, 0.18f});
    for (int b = 0; b < 5; ++b) {
        int bx = cx + (int)drift + b * 35 - 70;
        int by = cy + (int)(R * 0.18) - b * 7;
        thickLine(bx - 12, by, bx - 6, by + 5, 2);
        thickLine(bx - 6, by + 5, bx, by, 2);
        thickLine(bx, by, bx + 6, by + 5, 2);
        thickLine(bx + 6, by + 5, bx + 12, by, 2);
    }

    // grass ground band with gradient (light green → darker green)
    int groundY = cy - (int)(R * 0.40);
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= groundY; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(groundY - y) / (float)(groundY - (cy - faceR));
        Color g = lerp({0.30f, 0.65f, 0.20f}, {0.10f, 0.35f, 0.08f}, t);
        glColor3f(g.r, g.g, g.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // grass blades (vertical Bresenham strokes)
    setColor({0.15f, 0.45f, 0.12f});
    starSeed = 55731;
    for (int i = 0; i < 60; ++i) {
        int gx = cx - faceR + rngNext() % (2 * faceR);
        int gyBase = groundY - (rngNext() % (int)(R * 0.25));
        int dyB = gyBase - cy;
        if (gx*gx > 0 && (gx - cx)*(gx - cx) + dyB*dyB > faceR*faceR) continue;
        bresenhamLine(gx, gyBase, gx + ((int)rngNext() % 5 - 2), gyBase + 4);
    }

    // park: tree on the left + bench + 3 people
    // tree
    setColor({0.30f, 0.18f, 0.08f});
    int trX = cx - (int)(R * 0.55);
    int trBase = groundY;
    filledTriangle(trX - 4, trBase, trX + 4, trBase, trX - 4, trBase + 35);
    filledTriangle(trX + 4, trBase, trX + 4, trBase + 35, trX - 4, trBase + 35);
    // canopy
    setColor({0.20f, 0.55f, 0.18f});
    filledDisc(trX, trBase + 50, 22);
    filledDisc(trX - 14, trBase + 45, 16);
    filledDisc(trX + 12, trBase + 48, 18);
    setColor({0.10f, 0.35f, 0.10f});
    filledDisc(trX - 8, trBase + 38, 12);

    // bench
    int benchY = groundY + 2;
    int benchX = cx + (int)(R * 0.20);
    setColor({0.30f, 0.18f, 0.08f});
    thickLine(benchX - 20, benchY, benchX + 20, benchY, 4); // seat
    thickLine(benchX - 18, benchY, benchX - 18, benchY - 10, 3); // leg L
    thickLine(benchX + 18, benchY, benchX + 18, benchY - 10, 3); // leg R
    thickLine(benchX - 20, benchY + 4, benchX + 20, benchY + 4, 2); // backrest top
    thickLine(benchX - 20, benchY, benchX - 20, benchY + 4, 2);
    thickLine(benchX + 20, benchY, benchX + 20, benchY + 4, 2);

    // 3 people: child running left, two adults standing
    drawStandingPerson(cx - (int)(R * 0.10), groundY + 2,
                       {0.85f, 0.20f, 0.25f}, {0.90f, 0.75f, 0.60f}); // red shirt
    drawStandingPerson(cx + (int)(R * 0.50), groundY + 2,
                       {0.20f, 0.30f, 0.65f}, {0.85f, 0.70f, 0.55f}); // blue shirt
    // child (smaller) — animated walk
    double walk = fmod(curSec * 0.5, 2.0);
    int chX = cx - (int)(R * 0.30) + (int)(walk * R * 0.05);
    setColor({0.95f, 0.85f, 0.20f}); // yellow shirt
    int chY = groundY + 2;
    thickLine(chX - 3, chY, chX - 3 + (int)(2 * sin(curSec * 8)), chY + 12, 3);
    thickLine(chX + 3, chY, chX + 3 - (int)(2 * sin(curSec * 8)), chY + 12, 3);
    filledTriangle(chX - 5, chY + 12, chX + 5, chY + 12, chX, chY + 22);
    filledTriangle(chX - 5, chY + 12, chX + 5, chY + 12, chX - 3, chY + 22);
    setColor({0.95f, 0.80f, 0.65f});
    filledDisc(chX, chY + 27, 4);
}

// ============================================================
//   SCENE 3 — FOREST
// ============================================================
static void drawScene_Forest(int faceR) {
    int horizon = cy - (int)(R * 0.44);

    // sky scan + ground scan
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= cy + faceR; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        Color c;
        if (y > horizon) {
            float t = (float)(y - horizon) / (float)((cy+faceR) - horizon);
            c = lerp({1.00f, 0.78f, 0.55f}, {0.55f, 0.78f, 0.95f}, t);
        } else {
            float t = (float)(horizon - y) / (float)(horizon - (cy-faceR));
            c = lerp({0.20f, 0.30f, 0.12f}, {0.08f, 0.14f, 0.05f}, t);
        }
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // distant sun
    int sxs = cx + (int)(R * 0.25);
    int sys = horizon + (int)(R * 0.08);
    setColor({1.0f, 0.78f, 0.45f});
    filledDisc(sxs, sys, (int)(R * 0.10));
    setColor({1.0f, 0.92f, 0.65f});
    filledDisc(sxs, sys, (int)(R * 0.06));

    // farthest tree line — tiny silhouettes blending with horizon
    Color veryFar = {0.10f, 0.18f, 0.12f};
    setColor(veryFar);
    int nFar = 16;
    for (int i = 0; i < nFar; ++i) {
        int tx = cx - faceR + i * (2*faceR / nFar) + 4;
        int base = horizon - 2;
        int h = 14 + (i * 11) % 14;
        filledTriangle(tx - 7, base, tx + 7, base, tx, base + h);
    }

    // mid-distance trees
    Color midTree = {0.07f, 0.16f, 0.10f};
    setColor(midTree);
    int nMid = 12;
    for (int i = 0; i < nMid; ++i) {
        int tx = cx - faceR + i * (2*faceR / nMid) + 14;
        int base = horizon + 2;
        int h = 28 + (i * 17) % 28;
        int hw = 10 + (i * 7) % 6;
        filledTriangle(tx - hw, base, tx + hw, base, tx, base + h);
    }

    // foreground trees (bigger pines, layered) + edge trees that extend beyond face
    Color nearTree = {0.04f, 0.10f, 0.05f};
    int trX[] = { -130, -90, -50, -15,  20,  55,  95, 130, -110,  75,
                  // left edge — pack right up to face boundary
                  -160, -180, -200, -215, -232, -248, -260, -272,
                  -148, -222, -240,
                  // right edge — pack right up to face boundary
                   160,  180,  200,  215,  232,  248,  260,  272,
                   148,  222,  240 };
    int trH[] = {   85, 130, 110, 160, 120, 105, 140,  95,  72,  82,
                   100,  88, 105,  95, 110,  78,  92,  82,
                    95, 108,  85,
                   105,  90, 115,  88,  95, 100,  82,  78,
                    98,  92, 105 };
    int trW[] = {   22,  28,  26,  36,  28,  24,  30,  22,  20,  20,
                    24,  22,  26,  22,  24,  20,  22,  20,
                    22,  24,  20,
                    26,  22,  28,  22,  24,  22,  20,  20,
                    22,  22,  24 };
    int n = sizeof(trX)/sizeof(int);
    for (int i = 0; i < n; ++i) {
        int tx = cx + trX[i];
        int base = horizon + 6 + (i % 3) * 4;
        int h = trH[i];
        int half = trW[i];
        // 4 stacked triangles for fuller pine
        for (int layer = 0; layer < 4; ++layer) {
            int by = base + layer * h / 5;
            int ty = by + h * 3 / 5;
            int hw = half + layer * 5;
            float shade = (float)layer * 0.018f;
            setColor({nearTree.r + shade, nearTree.g + shade*1.5f, nearTree.b + shade});
            filledTriangle(tx - hw, by, tx + hw, by, tx, ty);
        }
        // trunk
        setColor({0.18f, 0.09f, 0.04f});
        filledTriangle(tx - 4, base - 14, tx + 4, base - 14, tx - 4, base + 6);
        filledTriangle(tx + 4, base - 14, tx + 4, base + 6, tx - 4, base + 6);
    }

    // small bushes in front (close to viewer, low)
    Color bush  = {0.07f, 0.20f, 0.09f};
    Color bushD = {0.04f, 0.13f, 0.06f};
    int bx[] = { -160, -125, -95, -65, -30,   0,  25,  55,  85, 115, 145,
                  -80,   40,  100, -45 };
    int by[] = {  -25,  -32, -28, -30, -24, -34, -30, -22, -28, -34, -26,
                  -38,  -38,  -36, -42 };
    int br[] = {    9,    7,  10,   6,  11,   8,  10,   7,   9,   6,   8,
                    6,    7,    6,   5 };
    int nb = sizeof(bx) / sizeof(int);
    for (int i = 0; i < nb; ++i) {
        int bxp = cx + bx[i];
        int byp = horizon + by[i];
        setColor(bushD);
        filledDisc(bxp, byp, br[i] + 1);
        setColor(bush);
        filledDisc(bxp - br[i]/2, byp + 1, br[i] - 1);
        filledDisc(bxp + br[i]/2, byp + 1, br[i] - 2);
    }

    // fireflies (small glowing dots) animated
    starSeed = 99887;
    for (int i = 0; i < 20; ++i) {
        int fx = cx - faceR/2 + rngNext() % faceR;
        int fy = horizon - rngNext() % (faceR/3) - 10;
        double ph = i * 0.5 + curSec;
        int wob = (int)(3 * sin(ph));
        float br = 0.5f + 0.5f * (float)sin(ph * 1.7);
        setColor({1.0f * br, 1.0f * br, 0.4f * br});
        filledDisc(fx + wob, fy, 2);
    }
}

// ============================================================
//   SCENE 4 — DESERT
// ============================================================
static void drawScene_Desert(int faceR) {
    fillFaceVerticalGradient(faceR,
        {0.45f, 0.15f, 0.35f},   // top: deep purple
        {1.00f, 0.55f, 0.25f});  // bottom: hot orange

    // setting sun on horizon
    int sxs = cx + (int)(R * 0.15);
    int sys = cy - (int)(R * 0.05);
    setColor({1.0f, 0.92f, 0.55f});
    for (int i = 10; i >= 0; --i) {
        float a = 1.0f - i / 10.0f;
        Color c = lerp({1.0f,0.50f,0.20f}, {1.0f,0.95f,0.70f}, a);
        setColor(c);
        filledDisc(sxs, sys, (int)(R * 0.18) - i * 2);
    }

    // dunes — fill area under sine curves
    auto dune = [&](double phase, double freq, double ampFrac, double baseFrac, Color c) {
        setColor(c);
        glBegin(GL_POINTS);
        for (int x = cx - faceR; x <= cx + faceR; ++x) {
            double rel = (double)(x - cx) / faceR;
            int yTop = cy - (int)(R * baseFrac) + (int)(R * ampFrac * sin(rel * freq + phase));
            for (int y = cy - faceR; y <= yTop; ++y) {
                int dy = y - cy, dx = x - cx;
                if (dx*dx + dy*dy > faceR*faceR) continue;
                if (!inClip(x, y)) continue;
                glVertex2i(x, y);
            }
        }
        glEnd();
    };
    dune(0.4, 3.2, 0.06, 0.10, {0.85f, 0.55f, 0.25f});
    dune(1.6, 4.0, 0.05, 0.25, {0.65f, 0.38f, 0.18f});
    dune(2.8, 5.5, 0.04, 0.40, {0.45f, 0.25f, 0.12f});
    dune(4.2, 6.5, 0.03, 0.55, {0.28f, 0.15f, 0.08f});

    // cactus silhouette
    setColor({0.05f, 0.12f, 0.05f});
    int cxc = cx - (int)(R * 0.55);
    int cyc = cy - (int)(R * 0.30);
    // trunk
    filledTriangle(cxc - 5, cyc, cxc + 5, cyc, cxc - 5, cyc + 60);
    filledTriangle(cxc + 5, cyc, cxc + 5, cyc + 60, cxc - 5, cyc + 60);
    // left arm
    filledTriangle(cxc - 5, cyc + 20, cxc - 18, cyc + 20, cxc - 18, cyc + 35);
    filledTriangle(cxc - 18, cyc + 35, cxc - 13, cyc + 35, cxc - 18, cyc + 45);
    filledTriangle(cxc - 18, cyc + 35, cxc - 13, cyc + 35, cxc - 13, cyc + 45);
    // right arm
    filledTriangle(cxc + 5, cyc + 30, cxc + 18, cyc + 30, cxc + 18, cyc + 42);
    filledTriangle(cxc + 18, cyc + 42, cxc + 12, cyc + 42, cxc + 18, cyc + 52);
    filledTriangle(cxc + 18, cyc + 42, cxc + 12, cyc + 42, cxc + 12, cyc + 52);

    // distant pyramid
    setColor({0.30f, 0.18f, 0.10f});
    int pxc = cx + (int)(R * 0.50);
    int pyc = cy - (int)(R * 0.12);
    filledTriangle(pxc - 50, pyc, pxc + 50, pyc, pxc, pyc + 60);
    setColor({0.20f, 0.12f, 0.06f});
    filledTriangle(pxc, pyc, pxc + 50, pyc, pxc, pyc + 60);
}

// ============================================================
//   SCENE 5 — OCEAN WAVES
// ============================================================
static void drawScene_Ocean(int faceR) {
    int horizon = cy + (int)(R * 0.10);

    // 1. Sky scanlines (above horizon only)
    glBegin(GL_POINTS);
    for (int y = horizon; y <= cy + faceR; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(y - horizon) / (float)((cy+faceR) - horizon);
        Color c = lerp({0.95f,0.70f,0.55f}, {0.20f,0.15f,0.45f}, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // 2. Sun centered AT horizon — most above, ~30% below (will be hidden by water)
    int sunR = (int)(R * 0.16);
    int sxs = cx;
    int sys = horizon + (int)(sunR * 0.35);
    // outer glow halo
    for (int i = 10; i >= 0; --i) {
        float a = i / 10.0f;
        Color glow = lerp({1.0f, 0.85f, 0.50f}, {1.0f, 0.55f, 0.20f}, a);
        glow.r *= (0.4f + 0.6f * (1.0f - a));
        glow.g *= (0.4f + 0.6f * (1.0f - a));
        glow.b *= (0.4f + 0.6f * (1.0f - a));
        setColor(glow);
        midpointCircle(sxs, sys, sunR + i * 2);
    }
    setColor({1.0f, 0.85f, 0.50f});
    filledDisc(sxs, sys, sunR);
    setColor({1.0f, 0.93f, 0.70f});
    filledDisc(sxs, sys, (int)(sunR * 0.7));
    setColor({1.0f, 0.98f, 0.85f});
    filledDisc(sxs, sys, (int)(sunR * 0.4));

    // 3. Water scanlines (below horizon) — covers sun's lower half = sun sets behind sea
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y < horizon; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(horizon - y) / (float)(horizon - (cy-faceR));
        Color c = lerp({0.15f,0.40f,0.65f}, {0.02f,0.08f,0.20f}, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // sun reflection on water (broken streaks)
    setColor({1.0f, 0.85f, 0.55f});
    double ph = curSec * 1.5;
    for (int y = horizon + 4; y < cy + faceR; y += 4) {
        double w = 10 + (y - horizon) * 0.2;
        double wob = sin(y * 0.2 + ph) * w * 0.6;
        bresenhamLine(sxs - (int)w + (int)wob, y, sxs + (int)w + (int)wob, y);
    }

    // animated wave lines (sine curves built from Bresenham segments)
    double phase = curSec * 0.6;
    for (int row = 0; row < 14; ++row) {
        int yMid = cy - (int)(R * 0.05) - row * 9;
        if (yMid < cy - faceR + 8) break;
        double amp = 3.5 + row * 0.4;
        float shade = 0.50f + row * 0.030f;
        if (shade > 0.95f) shade = 0.95f;
        setColor({shade, shade + 0.10f, shade + 0.20f});
        int prevX = cx - faceR, prevY = yMid;
        for (int x = cx - faceR; x <= cx + faceR; x += 5) {
            int y = yMid + (int)(amp * sin(x * 0.06 + phase + row * 0.5));
            bresenhamLine(prevX, prevY, x, y);
            prevX = x; prevY = y;
        }
    }

    // foam crests near bottom
    setColor({1.0f, 1.0f, 1.0f});
    for (int i = 0; i < 30; ++i) {
        double a = i * 0.4 + phase * 2.0;
        int fx = cx - faceR + (i * 27) % (2*faceR);
        int fy = cy + faceR - 10 - (i * 7) % 40;
        int sz = 1 + (i % 2);
        filledDisc(fx, fy, sz);
    }

    // distant boat — hull tapers DOWN, mast goes UP (in gluOrtho2D y-up coords)
    setColor({0.10f, 0.08f, 0.06f});
    int boatX = cx - (int)(R * 0.40);
    int boatY = horizon - 2;   // hull deck at water level (just below horizon)
    // hull: wider top (deck at boatY) tapering to narrow bottom (boatY - 6)
    filledTriangle(boatX - 14, boatY, boatX + 14, boatY, boatX + 10, boatY - 6);
    filledTriangle(boatX - 14, boatY, boatX + 10, boatY - 6, boatX - 10, boatY - 6);
    // mast — upward
    thickLine(boatX, boatY, boatX, boatY + 22, 2);
    // sail — apex high, base at deck
    setColor({0.95f, 0.92f, 0.85f});
    filledTriangle(boatX, boatY + 22, boatX + 14, boatY + 4, boatX, boatY + 4);
}

// ============================================================
//   SCENE 6 — MECHANICAL MOVEMENT (showpiece)
// ============================================================
// gear: filled body + triangular teeth + spokes + jewel + axle
static void drawGear(int xc_, int yc_, int rad, int teeth, double rotAng,
                     Color body, Color tooth, Color hub) {
    // teeth first (so body covers tooth bases)
    setColor(tooth);
    double halfWidth = (M_PI / teeth) * 0.45;
    int toothH = (int)(rad * 0.22);
    for (int i = 0; i < teeth; ++i) {
        double a = rotAng + i * (2 * M_PI / teeth);
        double a1 = a - halfWidth;
        double a2 = a + halfWidth;
        int bx1 = xc_ + (int)(rad * cos(a1));
        int by1 = yc_ + (int)(rad * sin(a1));
        int bx2 = xc_ + (int)(rad * cos(a2));
        int by2 = yc_ + (int)(rad * sin(a2));
        int tx_ = xc_ + (int)((rad + toothH) * cos(a));
        int ty_ = yc_ + (int)((rad + toothH) * sin(a));
        filledTriangle(bx1, by1, bx2, by2, tx_, ty_);
    }

    // body disc
    setColor(body);
    filledDisc(xc_, yc_, rad);

    // rim line
    Color rimC = { body.r * 0.5f, body.g * 0.5f, body.b * 0.5f };
    setColor(rimC);
    thickCircle(xc_, yc_, rad - 1, 2);

    // inner cutout (lighter "machined" ring)
    Color hollow = { body.r * 0.7f, body.g * 0.7f, body.b * 0.7f };
    setColor(hollow);
    filledDisc(xc_, yc_, (int)(rad * 0.55));

    // spokes (cut-outs giving skeleton look) — radial bars in body color
    setColor(body);
    int spokeW = std::max(3, rad / 7);
    for (int i = 0; i < 5; ++i) {
        double a = rotAng + i * (2 * M_PI / 5);
        int x1 = xc_ + (int)(rad * 0.88 * cos(a));
        int y1 = yc_ + (int)(rad * 0.88 * sin(a));
        int x0 = xc_ + (int)(rad * 0.18 * cos(a));
        int y0 = yc_ + (int)(rad * 0.18 * sin(a));
        thickLine(x0, y0, x1, y1, spokeW);
    }

    // hub
    setColor(hub);
    filledDisc(xc_, yc_, std::max(4, rad / 6));
    // jewel
    setColor({0.92f, 0.10f, 0.20f});
    filledDisc(xc_, yc_, std::max(2, rad / 12));
    // specular
    setColor({1.0f, 0.6f, 0.65f});
    filledDisc(xc_ - rad/30, yc_ + rad/30, std::max(1, rad / 28));
}

// balance wheel: rim ring + 4 spokes + hairspring spiral; ang = oscillation angle
static void drawBalanceWheel(int xc_, int yc_, int rad, double ang) {
    // rim
    Color rim = {0.85f, 0.65f, 0.20f};
    Color rimDark = {0.45f, 0.30f, 0.05f};
    setColor(rim);
    thickCircle(xc_, yc_, rad - 4, 4);
    setColor(rimDark);
    thickCircle(xc_, yc_, rad, 1);
    setColor(rimDark);
    thickCircle(xc_, yc_, rad - 7, 1);

    // 4 spokes
    setColor(rim);
    for (int i = 0; i < 4; ++i) {
        double a = ang + i * (M_PI / 2);
        int x1 = xc_ + (int)((rad - 4) * cos(a));
        int y1 = yc_ + (int)((rad - 4) * sin(a));
        thickLine(xc_, yc_, x1, y1, 3);
    }

    // hairspring spiral (hand-drawn via points)
    setColor({0.85f, 0.88f, 0.95f});
    glBegin(GL_POINTS);
    double r0 = rad * 0.85;
    for (double t = 0; t < 5.5 * M_PI; t += 0.04) {
        double r = r0 - (t / (5.5 * M_PI)) * rad * 0.75;
        int x = xc_ + (int)(r * cos(t + ang * 0.5));
        int y = yc_ + (int)(r * sin(t + ang * 0.5));
        putPixel(x, y);
        putPixel(x + 1, y);
    }
    glEnd();

    // center
    setColor({0.92f, 0.10f, 0.20f});
    filledDisc(xc_, yc_, 4);
    setColor({1.0f, 0.85f, 0.30f});
    filledDisc(xc_, yc_, 2);
}

static void drawScrew(int xc_, int yc_, int rad, double ang) {
    setColor({0.55f, 0.55f, 0.60f});
    filledDisc(xc_, yc_, rad);
    setColor({0.30f, 0.30f, 0.35f});
    thickCircle(xc_, yc_, rad - 1, 1);
    // slot
    setColor({0.10f, 0.10f, 0.12f});
    int x1 = xc_ + (int)(rad * 0.85 * cos(ang));
    int y1 = yc_ + (int)(rad * 0.85 * sin(ang));
    int x0 = xc_ - (int)(rad * 0.85 * cos(ang));
    int y0 = yc_ - (int)(rad * 0.85 * sin(ang));
    thickLine(x0, y0, x1, y1, 2);
}

static void drawScene_Mechanical(int faceR) {
    // plate background — dark gunmetal with radial gradient
    for (int r = faceR; r >= 0; --r) {
        float t = (float)r / faceR;
        Color plate = lerp({0.10f, 0.10f, 0.12f}, {0.32f, 0.28f, 0.22f}, 1.0f - t);
        setColor(plate);
        midpointCircle(cx, cy, r);
    }

    // engraving — subtle concentric rings (geneva stripes look)
    Color engrave = {0.36f, 0.32f, 0.24f};
    setColor(engrave);
    for (int i = 0; i < 14; ++i) {
        midpointCircle(cx, cy, (int)(faceR * (0.20f + i * 0.055f)));
    }

    Color brass     = {0.85f, 0.62f, 0.18f};
    Color brassEdge = {0.50f, 0.35f, 0.05f};
    Color brassHub  = {0.65f, 0.45f, 0.10f};
    Color steel     = {0.70f, 0.72f, 0.76f};
    Color steelEdge = {0.35f, 0.37f, 0.40f};
    Color steelHub  = {0.50f, 0.52f, 0.55f};
    Color gold      = {1.00f, 0.82f, 0.30f};
    Color goldEdge  = {0.65f, 0.42f, 0.05f};
    Color goldHub   = {0.85f, 0.55f, 0.10f};

    // rotation rates tied to time — all visibly moving
    double mainRot   =  curSec * (2 * M_PI / 30.0);  // center wheel: 1 rev / 30s
    double goldRot   =  curSec * (2 * M_PI / 60.0);  // top-right:    1 rev / 60s
    double hourRot   = -curSec * (2 * M_PI / 45.0);  // bottom-left:  reverse 1 rev / 45s
    double minRot    =  curSec * (2 * M_PI / 20.0);  // bottom-right: 1 rev / 20s
    double escapeRot =  curSec * (2 * M_PI /  6.0);  // escapement:   1 rev / 6s
    double balanceA  = sin(curSec * 2 * M_PI * 2.5) * (M_PI / 4); // balance osc ±45°

    // off-center gear positions (revealed under hands later — like a skeleton watch)
    // Top-right: small fast gear (driven by second)
    int g1x = cx + (int)(R * 0.42), g1y = cy + (int)(R * 0.32);
    int g1r = (int)(R * 0.16);

    // Bottom-left: hour wheel (slow)
    int g2x = cx - (int)(R * 0.42), g2y = cy - (int)(R * 0.32);
    int g2r = (int)(R * 0.22);

    // Bottom-right: minute wheel
    int g3x = cx + (int)(R * 0.38), g3y = cy - (int)(R * 0.38);
    int g3r = (int)(R * 0.17);

    // Top-left: balance wheel + hairspring (oscillating)
    int g4x = cx - (int)(R * 0.40), g4y = cy + (int)(R * 0.32);
    int g4r = (int)(R * 0.20);

    // Center: main wheel (large)
    drawGear(cx, cy, (int)(R * 0.32), 28, mainRot,
             brass, brassEdge, brassHub);

    // outer gears
    drawGear(g1x, g1y, g1r, 14, goldRot,
             gold, goldEdge, goldHub);
    drawGear(g2x, g2y, g2r, 22, hourRot,
             brass, brassEdge, brassHub);
    drawGear(g3x, g3y, g3r, 16, minRot,
             steel, steelEdge, steelHub);

    // escapement wheel — sharp triangular teeth like a Swiss lever
    {
        int ex_ = cx, ey_ = cy - (int)(R * 0.50);
        int er = (int)(R * 0.12);
        int teeth = 15;
        // pointy escapement teeth
        setColor(steel);
        for (int i = 0; i < teeth; ++i) {
            double a = escapeRot + i * (2 * M_PI / teeth);
            double a2 = a + (2 * M_PI / teeth) * 0.6;
            int bx1 = ex_ + (int)(er * cos(a));
            int by1 = ey_ + (int)(er * sin(a));
            int bx2 = ex_ + (int)(er * cos(a2));
            int by2 = ey_ + (int)(er * sin(a2));
            int tx_ = ex_ + (int)((er + er * 0.35) * cos(a + (a2 - a) * 0.3));
            int ty_ = ey_ + (int)((er + er * 0.35) * sin(a + (a2 - a) * 0.3));
            filledTriangle(bx1, by1, bx2, by2, tx_, ty_);
        }
        setColor(steel);
        filledDisc(ex_, ey_, (int)(er * 0.7));
        setColor(steelEdge);
        thickCircle(ex_, ey_, (int)(er * 0.7), 2);
        setColor({0.92f, 0.10f, 0.20f});
        filledDisc(ex_, ey_, 3);
    }

    // balance wheel last (largest visual)
    drawBalanceWheel(g4x, g4y, g4r, balanceA);

    // bridges (decorative plate covers between gears) — gold lines
    setColor({0.55f, 0.40f, 0.10f});
    thickLine(g4x, g4y, g2x, g2y, 6);
    thickLine(g1x, g1y, g3x, g3y, 6);
    setColor({0.85f, 0.65f, 0.25f});
    thickLine(g4x, g4y, g2x, g2y, 2);
    thickLine(g1x, g1y, g3x, g3y, 2);

    // screws at corners
    drawScrew(g4x, g4y, 5, 0.4);
    drawScrew(g2x, g2y, 5, 1.2);
    drawScrew(g1x, g1y, 5, 0.0);
    drawScrew(g3x, g3y, 5, 0.7);
    drawScrew(cx, cy + (int)(R*0.78),  4, 0.2);
    drawScrew(cx, cy - (int)(R*0.78),  4, 1.5);
    drawScrew(cx + (int)(R*0.78), cy,  4, 0.8);
    drawScrew(cx - (int)(R*0.78), cy,  4, 1.1);

    // brand marker
    setColor({0.85f, 0.65f, 0.20f});
    for (int i = 0; i < 12; ++i) {
        double a = i * (2 * M_PI / 12) + M_PI / 12;
        int x = cx + (int)(R * 0.72 * cos(a));
        int y = cy + (int)(R * 0.72 * sin(a));
        filledDisc(x, y, 2);
    }
}

// ============================================================
//   SCENE 7 — CITY SKYLINE (after sunset)
// ============================================================
static void drawScene_City(int faceR) {
    // sky gradient: warm orange near horizon -> deep purple at top
    fillFaceVerticalGradient(faceR,
        {0.10f, 0.06f, 0.22f},      // top
        {1.00f, 0.45f, 0.25f});     // bottom-warm horizon

    int horizon = cy - (int)(R * 0.30);   // lower horizon — leaves room for ground

    // last sun glow just above horizon
    int sxs = cx + (int)(R * 0.15);
    for (int i = 6; i >= 0; --i) {
        float a = i / 6.0f;
        Color c = lerp({1.00f, 0.85f, 0.55f}, {1.00f, 0.55f, 0.20f}, a);
        setColor(c);
        filledDisc(sxs, horizon, (int)(R * 0.10) - i * 2);
    }
    // sun reflection band along horizon
    setColor({1.00f, 0.65f, 0.30f});
    for (int x = cx - faceR; x <= cx + faceR; x += 2) {
        bresenhamLine(x, horizon - 1, x, horizon + 1);
    }

    // distant city silhouette (far) — small thin buildings, dense
    Color farB = {0.18f, 0.10f, 0.20f};
    setColor(farB);
    int nFar = 40;
    for (int i = 0; i < nFar; ++i) {
        int bxp = cx - faceR + i * (2*faceR / nFar);
        int bw  = 8 + (i * 7) % 10;
        int bh  = 14 + (i * 13) % 28;
        filledTriangle(bxp, horizon - 2, bxp + bw, horizon - 2, bxp, horizon - 2 + bh);
        filledTriangle(bxp + bw, horizon - 2, bxp + bw, horizon - 2 + bh, bxp, horizon - 2 + bh);
    }

    // mid layer buildings
    Color midB = {0.10f, 0.06f, 0.14f};
    setColor(midB);
    int nMid = 24;
    for (int i = 0; i < nMid; ++i) {
        int bxp = cx - faceR + i * (2*faceR / nMid) + 5;
        int bw  = 14 + (i * 11) % 14;
        int bh  = 28 + (i * 19) % 48;
        filledTriangle(bxp, horizon - 3, bxp + bw, horizon - 3, bxp, horizon - 3 + bh);
        filledTriangle(bxp + bw, horizon - 3, bxp + bw, horizon - 3 + bh, bxp, horizon - 3 + bh);
        // sparse windows
        for (int wy = horizon + 4; wy < horizon - 3 + bh - 4; wy += 7) {
            for (int wx = bxp + 2; wx < bxp + bw - 2; wx += 5) {
                if ((wx * 11 + wy * 19 + i) % 7 < 2) {
                    setColor({1.00f, 0.80f, 0.35f});
                    filledTriangle(wx, wy, wx + 2, wy, wx, wy + 3);
                    filledTriangle(wx + 2, wy, wx + 2, wy + 3, wx, wy + 3);
                    setColor(midB);
                }
            }
        }
    }

    // near city silhouette (dark, tall, blocky) — denser
    Color nearB = {0.04f, 0.03f, 0.08f};
    setColor(nearB);
    int buildX[] = { -250, -225, -200, -175, -150, -125, -100, -75, -50, -25,
                       0,   25,   50,  75,  100, 125,  150,  175, 200, 225, 250,
                     -210, -135,  -55,  20,   85, 165,  225 };
    int buildW[] = {   24,   22,   28,   20,   25,   22,   20,   25,  24,  20,
                       26,  22,   28,   22,   25,   22,   24,   22,  26,  22,  24,
                       28,  26,   24,   30,   22,   26,   22 };
    int buildH[] = {   55,   75,   95,   65,   60,   90,  110,   70, 100, 130,
                       80, 105,   75,   95,   85,  115,   60,   95,  78, 120,  68,
                      140, 125,  145,  135,  100,  155,  130 };
    int nB = sizeof(buildX) / sizeof(int);
    for (int i = 0; i < nB; ++i) {
        int bxp = cx + buildX[i];
        int by  = horizon - 4;
        int bw  = buildW[i];
        int bh  = buildH[i];
        filledTriangle(bxp, by, bxp + bw, by, bxp, by + bh);
        filledTriangle(bxp + bw, by, bxp + bw, by + bh, bxp, by + bh);
        // antenna spike on some
        if (i % 3 == 0) {
            setColor({0.04f, 0.03f, 0.08f});
            thickLine(bxp + bw/2, by + bh, bxp + bw/2, by + bh + 12, 2);
            setColor({1.00f, 0.20f, 0.10f});
            filledDisc(bxp + bw/2, by + bh + 12, 2);
            setColor(nearB);
        }
        // lit windows (yellow rectangles via small triangles)
        for (int wy = by + 6; wy < by + bh - 4; wy += 8) {
            for (int wx = bxp + 3; wx < bxp + bw - 3; wx += 6) {
                if ((wx * 17 + wy * 31 + i) % 5 < 2) {
                    setColor({1.00f, 0.85f, 0.40f});
                    filledTriangle(wx, wy, wx + 3, wy, wx, wy + 4);
                    filledTriangle(wx + 3, wy, wx + 3, wy + 4, wx, wy + 4);
                    setColor(nearB);
                }
            }
        }
    }

    // tall tower with blinking light
    int twX = cx + (int)(R * 0.40);
    int twY = horizon - 4;
    int twH = 160;
    setColor(nearB);
    filledTriangle(twX, twY, twX + 12, twY, twX + 4, twY + twH);
    filledTriangle(twX + 12, twY, twX + 4, twY + twH, twX + 12, twY + twH);
    // blink red light at top
    bool blink = ((int)(curSec * 2) % 2) == 0;
    setColor(blink ? Color{1.0f, 0.20f, 0.10f} : Color{0.30f, 0.06f, 0.04f});
    filledDisc(twX + 6, twY + twH + 6, 4);

    // few stars at top
    starSeed = 88123;
    setColor({1.0f, 1.0f, 0.95f});
    for (int i = 0; i < 25; ++i) {
        int sx, sy;
        do {
            sx = cx - faceR + rngNext() % (2*faceR);
            sy = cy - faceR + rngNext() % (2*faceR);
        } while (sy < horizon + 60 || (sx-cx)*(sx-cx) + (sy-cy)*(sy-cy) > (int)(faceR*faceR * 0.88));
        double ph = i * 0.6 + curSec * 0.5;
        float br = 0.5f + 0.5f * (float)sin(ph);
        setColor({br, br, br * 0.95f});
        filledDisc(sx, sy, 1);
    }

    // ground: dark street with reflected city glow
    int groundY = horizon - 6;
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= groundY; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(groundY - y) / (float)(groundY - (cy - faceR));
        Color c = lerp({0.55f, 0.25f, 0.18f}, {0.05f, 0.03f, 0.08f}, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // street: horizontal lighter band right under buildings (reflective wet asphalt)
    setColor({0.35f, 0.18f, 0.12f});
    for (int y = groundY - 2; y >= groundY - 8; --y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        bresenhamLine(cx - dx, y, cx + dx, y);
    }

    // ROAD — dark asphalt band running across ground in front of buildings
    int roadTop = groundY - 10;
    int roadBot = groundY - 38;
    int roadMidY = (roadTop + roadBot) / 2;
    // asphalt
    glBegin(GL_POINTS);
    for (int y = roadBot; y <= roadTop; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        // slight gradient — lighter at far edge (top), darker near
        float t = (float)(y - roadBot) / (float)(roadTop - roadBot);
        Color c = lerp({0.08f, 0.07f, 0.10f}, {0.18f, 0.14f, 0.16f}, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();
    // curb edges (lighter Bresenham lines top and bottom)
    setColor({0.30f, 0.22f, 0.20f});
    {
        int dy = roadTop - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        bresenhamLine(cx - dx, roadTop, cx + dx, roadTop);
        bresenhamLine(cx - dx, roadTop - 1, cx + dx, roadTop - 1);
        dy = roadBot - cy;
        dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        bresenhamLine(cx - dx, roadBot, cx + dx, roadBot);
    }
    // dashed yellow center line
    setColor({1.00f, 0.85f, 0.30f});
    {
        int dy = roadMidY - cy;
        int dxw = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        for (int x = cx - dxw; x <= cx + dxw; x += 22) {
            int x2 = x + 12;
            if (x2 > cx + dxw) x2 = cx + dxw;
            thickLine(x, roadMidY, x2, roadMidY, 2);
        }
    }
    // side lane dashed white lines (thinner)
    setColor({0.85f, 0.85f, 0.85f});
    {
        int laneTop = roadMidY + 9;
        int laneBot = roadMidY - 9;
        for (int yy : { laneTop, laneBot }) {
            int dy = yy - cy;
            int dxw = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
            for (int x = cx - dxw; x <= cx + dxw; x += 18) {
                int x2 = x + 8;
                if (x2 > cx + dxw) x2 = cx + dxw;
                bresenhamLine(x, yy, x2, yy);
            }
        }
    }
    // a few headlights (small bright dots on road)
    setColor({1.00f, 0.95f, 0.70f});
    filledDisc(cx - (int)(R * 0.28), roadMidY + 3, 2);
    filledDisc(cx - (int)(R * 0.28) + 8, roadMidY + 3, 2);
    filledDisc(cx + (int)(R * 0.15), roadMidY - 6, 2);
    filledDisc(cx + (int)(R * 0.15) + 8, roadMidY - 6, 2);
    setColor({1.00f, 0.20f, 0.10f});
    filledDisc(cx + (int)(R * 0.50), roadMidY + 5, 2);
    filledDisc(cx + (int)(R * 0.50) - 8, roadMidY + 5, 2);

    // street lamps (along ground) — pole goes UP from ground (y-up)
    setColor({0.05f, 0.04f, 0.08f});
    for (int i = 0; i < 4; ++i) {
        int lx = cx - faceR + (i+1) * (2*faceR / 5);
        int ly = groundY - 6;                   // base on ground
        int topY = ly + 36;                     // pole top above ground
        // pole upward
        thickLine(lx, ly, lx, topY, 2);
        // arm extends sideways at top
        thickLine(lx, topY, lx + 10, topY, 2);
        // bulb at end of arm
        int bulbX = lx + 10, bulbY = topY;
        // glow halo first
        setColor({0.45f, 0.30f, 0.10f});
        for (int g = 4; g >= 1; --g) midpointCircle(bulbX, bulbY, 3 + g * 2);
        setColor({1.0f, 0.85f, 0.45f});
        filledDisc(bulbX, bulbY, 3);
        setColor({1.0f, 0.98f, 0.75f});
        filledDisc(bulbX, bulbY, 1);
        // base plate
        setColor({0.05f, 0.04f, 0.08f});
        thickLine(lx - 4, ly, lx + 4, ly, 3);
    }
}

// ============================================================
//   SCENE 8 — MOUNTAIN & SKY
// ============================================================
static void drawScene_Mountain(int faceR) {
    fillFaceVerticalGradient(faceR,
        {0.20f, 0.45f, 0.85f},      // top deep sky
        {0.85f, 0.92f, 0.98f});     // bottom hazy

    // sun
    int sxs = cx - (int)(R * 0.40);
    int sys = cy + (int)(R * 0.40);
    for (int i = 6; i >= 0; --i) {
        float a = i / 6.0f;
        Color c = lerp({1.0f,0.95f,0.55f}, {1.0f,1.0f,0.85f}, a);
        setColor(c);
        filledDisc(sxs, sys, (int)(R * 0.10) - i);
    }

    // clouds
    setColor({1.0f, 1.0f, 1.0f});
    auto cloud = [&](int x, int y, int s) {
        filledDisc(x, y, s);
        filledDisc(x + s, y - s/3, (int)(s * 1.1));
        filledDisc(x + 2*s, y, s);
        filledDisc(x - s, y - s/4, s);
    };
    cloud(cx + (int)(R*0.15), cy + (int)(R*0.50), (int)(R*0.04));
    cloud(cx + (int)(R*0.40), cy + (int)(R*0.20), (int)(R*0.035));

    // far mountains (light blue-gray) — denser, varied
    Color farMt  = {0.55f, 0.65f, 0.75f};
    Color farMtD = {0.40f, 0.50f, 0.62f};   // shaded face
    Color farSnow = {0.85f, 0.90f, 0.96f};
    int farX[] = { -260, -230, -195, -160, -125, -90, -55, -20,  15,  50,  85,
                    120, 155, 190, 225, 260, -210, -75,  35, 145, 240 };
    int farH[] = {   65,  85, 110,  75, 100,  90, 125,  80, 115, 100, 130,
                     95, 105,  88, 120,  70,  70,  95,  92, 108,  78 };
    int nFarMt = sizeof(farX)/sizeof(int);
    for (int i = 0; i < nFarMt; ++i) {
        int mx = cx + farX[i];
        int by = cy - 30;
        int ty = by + farH[i];
        // shaded right face first (darker)
        setColor(farMtD);
        filledTriangle(mx, by, mx + 70, by, mx, ty);
        // lit left face
        setColor(farMt);
        filledTriangle(mx - 70, by, mx, by, mx, ty);
        // small snow cap on bigger ones
        if (farH[i] > 95) {
            int snowH = farH[i] / 5;
            int snowW = 70 * snowH / farH[i];
            setColor(farSnow);
            filledTriangle(mx - snowW, ty - snowH, mx + snowW, ty - snowH, mx, ty);
        }
        // ridge line down the spine
        setColor(farMtD);
        bresenhamLine(mx, by, mx, ty);
    }

    // mid mountains (mid blue-gray) with snow caps
    Color midMt = {0.30f, 0.40f, 0.55f};
    Color snow  = {0.95f, 0.97f, 1.00f};
    int midX[] = { -220, -130, -50,  60, 150, 220 };
    int midH[] = {  150, 180, 200, 170, 160, 140 };
    int midW[] = {   90, 100, 110, 100,  90,  85 };
    for (int i = 0; i < 6; ++i) {
        int mx = cx + midX[i];
        int by = cy - 70;
        int ty = by + midH[i];
        setColor(midMt);
        filledTriangle(mx - midW[i], by, mx + midW[i], by, mx, ty);
        // snow cap (top 30%)
        int sy0 = ty;
        int sy1 = by + (int)(midH[i] * 0.7);
        // snow as smaller triangle on top
        int snowW = (int)(midW[i] * 0.30);
        setColor(snow);
        filledTriangle(mx - snowW, sy1, mx + snowW, sy1, mx, sy0);
        // jagged drips on snow base
        setColor(snow);
        filledTriangle(mx - snowW - 6, sy1 - 3, mx - snowW + 3, sy1 - 3, mx - snowW, sy1 + 4);
        filledTriangle(mx + snowW - 3, sy1 - 3, mx + snowW + 6, sy1 - 3, mx + snowW, sy1 + 4);
    }

    // near mountains (dark) — detailed: lit face, shaded face, snow cap, ridges
    Color nearMt    = {0.10f, 0.15f, 0.22f};
    Color nearMtLit = {0.18f, 0.25f, 0.34f};   // sun-lit face (left)
    Color nearMtShd = {0.05f, 0.08f, 0.14f};   // shadowed face (right)
    Color nearSnow  = {0.92f, 0.96f, 1.00f};
    Color nearSnowShd = {0.75f, 0.82f, 0.92f};
    Color nearRock  = {0.22f, 0.18f, 0.16f};   // rocky outcrops
    int nX[] = { -180, -50, 60, 180 };
    int nH[] = {  120, 160, 140, 110 };
    int nW[] = {   80,  90,  85,  75 };
    for (int i = 0; i < 4; ++i) {
        int mx = cx + nX[i];
        int by = cy - (int)(R * 0.50);
        int ty = by + nH[i];
        // lit left face
        setColor(nearMtLit);
        filledTriangle(mx - nW[i], by, mx, by, mx, ty);
        // shadowed right face
        setColor(nearMtShd);
        filledTriangle(mx, by, mx + nW[i], by, mx, ty);
        // secondary ridge spurs (sub-peaks on left side)
        setColor(nearMt);
        int spurH = nH[i] / 3;
        int spurX = mx - nW[i] / 2;
        filledTriangle(spurX - 22, by, spurX + 22, by, spurX, by + spurH);
        // sub-peak on right
        int spurX2 = mx + nW[i] / 2;
        setColor(nearMtShd);
        filledTriangle(spurX2 - 18, by, spurX2 + 18, by, spurX2, by + spurH - 4);

        // snow cap (irregular, two-tone)
        int snowH = nH[i] / 3;
        int snowW = nW[i] * snowH / nH[i];
        // shaded snow (right portion)
        setColor(nearSnowShd);
        filledTriangle(mx, ty - snowH, mx + snowW, ty - snowH, mx, ty);
        // lit snow (left)
        setColor(nearSnow);
        filledTriangle(mx - snowW, ty - snowH, mx, ty - snowH, mx, ty);
        // snow drips along base of cap
        setColor(nearSnow);
        int dripBase = ty - snowH;
        int dx[5] = {-snowW + 4, -snowW/2, 0, snowW/2, snowW - 4};
        int dh[5] = { 6, 12, 8, 14, 6 };
        for (int j = 0; j < 5; ++j) {
            int xx = mx + dx[j];
            filledTriangle(xx - 4, dripBase, xx + 4, dripBase, xx, dripBase - dh[j]);
        }

        // rocky outcrops (small dark triangles on lit face)
        setColor(nearRock);
        filledTriangle(mx - nW[i] * 2/3, by + nH[i] / 5,
                       mx - nW[i] * 2/3 + 10, by + nH[i] / 5,
                       mx - nW[i] * 2/3 + 4, by + nH[i] / 5 + 18);
        filledTriangle(mx - nW[i] / 3, by + nH[i] / 3,
                       mx - nW[i] / 3 + 8, by + nH[i] / 3,
                       mx - nW[i] / 3 + 3, by + nH[i] / 3 + 14);

        // spine ridge from peak down to base
        setColor(nearMtShd);
        thickLine(mx, ty - snowH, mx + 1, by, 2);
        // diagonal crevice lines
        setColor({nearMtShd.r * 0.6f, nearMtShd.g * 0.6f, nearMtShd.b * 0.6f});
        bresenhamLine(mx - nW[i] * 2/3, by + nH[i] / 4, mx - 10, ty - snowH - 6);
        bresenhamLine(mx + nW[i] * 2/3, by + nH[i] / 5, mx + 8, ty - snowH - 4);
    }

    // pine trees at base
    Color pine = {0.05f, 0.15f, 0.08f};
    setColor(pine);
    for (int i = 0; i < 26; ++i) {
        int tx = cx - faceR + i * (2*faceR / 26);
        int by = cy - (int)(R * 0.48);
        int h = 12 + (i*7) % 12;
        filledTriangle(tx - 5, by, tx + 5, by, tx, by + h);
    }
}

// ============================================================
//   SCENE 9 — ICE & SNOW
// ============================================================
static void drawScene_Ice(int faceR) {
    fillFaceVerticalGradient(faceR,
        {0.45f, 0.60f, 0.85f},      // top icy blue
        {0.85f, 0.92f, 1.00f});     // bottom near white

    int horizon = cy - (int)(R * 0.20);

    // distant snow mountains
    Color farIce = {0.70f, 0.80f, 0.95f};
    setColor(farIce);
    int fX[] = { -200, -120, -40, 50, 130, 210 };
    int fH[] = {   90, 130, 105, 140, 100, 115 };
    for (int i = 0; i < 6; ++i) {
        int mx = cx + fX[i];
        filledTriangle(mx - 70, horizon - 5, mx + 70, horizon - 5, mx, horizon - 5 + fH[i]);
    }

    // snow ground gradient
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= horizon; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(horizon - y) / (float)(horizon - (cy-faceR));
        Color c = lerp({0.92f, 0.95f, 1.00f}, {0.70f, 0.80f, 0.95f}, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // snow drifts (curved bumps)
    setColor({0.98f, 0.99f, 1.00f});
    for (int i = 0; i < 8; ++i) {
        int dx = cx - faceR + i * (2*faceR / 8) + 20;
        int dyp = horizon - 4 - (i % 2) * 6;
        filledDisc(dx, dyp, 16 + (i*3) % 6);
        filledDisc(dx + 8, dyp - 2, 12);
        filledDisc(dx - 8, dyp + 1, 10);
    }

    // pine trees with snow on tops
    Color pine = {0.05f, 0.15f, 0.10f};
    int trX[] = { -200, -150, -90, -40, 20, 70, 130, 180, 230 };
    int trH[] = {   60,  80,  70,  90, 75,  85, 70,  90,  65 };
    int trW[] = {   16,  20,  16,  22, 18,  20, 16,  22,  16 };
    for (int i = 0; i < 9; ++i) {
        int tx = cx + trX[i];
        int by = horizon + 4 + (i % 2) * 2;
        for (int layer = 0; layer < 3; ++layer) {
            int ly = by + layer * trH[i] / 4;
            int ty = ly + trH[i] * 2 / 3;
            int hw = trW[i] + layer * 4;
            setColor(pine);
            filledTriangle(tx - hw, ly, tx + hw, ly, tx, ty);
            // snow on the layer tip
            setColor({0.98f, 0.99f, 1.00f});
            filledTriangle(tx - hw/3, ly + trH[i]/3, tx + hw/3, ly + trH[i]/3, tx, ty);
        }
    }

    // falling snowflakes (animated)
    starSeed = 31415;
    setColor({1.0f, 1.0f, 1.0f});
    for (int i = 0; i < 80; ++i) {
        int fx = cx - faceR + rngNext() % (2*faceR);
        int baseY = cy + faceR - (int)fmod(rngNext() + curSec * 60.0, 2.0 * faceR);
        int fy = baseY;
        // wobble
        fy += (int)(3 * sin((i + curSec) * 0.5));
        int sz = (i % 5 == 0) ? 2 : 1;
        filledDisc(fx, fy, sz);
        // bigger flakes get cross
        if (sz == 2) {
            bresenhamLine(fx - 3, fy, fx + 3, fy);
            bresenhamLine(fx, fy - 3, fx, fy + 3);
        }
    }

    // pale sun
    setColor({1.0f, 0.95f, 0.80f});
    filledDisc(cx + (int)(R*0.35), cy + (int)(R*0.45), (int)(R*0.07));
    setColor({1.0f, 0.98f, 0.92f});
    filledDisc(cx + (int)(R*0.35), cy + (int)(R*0.45), (int)(R*0.04));

    // SNOWMAN (front center-left, on ground)
    int snX = cx - (int)(R * 0.10);
    int snY = horizon - 30;
    // bottom snowball
    setColor({0.98f, 0.99f, 1.00f});
    filledDisc(snX, snY, 26);
    setColor({0.78f, 0.85f, 0.95f}); // shadow side
    filledDisc(snX + 8, snY, 22);
    setColor({0.98f, 0.99f, 1.00f});
    filledDisc(snX - 4, snY + 2, 22);
    // middle ball
    int snY2 = snY + 36;
    setColor({0.98f, 0.99f, 1.00f});
    filledDisc(snX, snY2, 18);
    setColor({0.80f, 0.87f, 0.96f});
    filledDisc(snX + 6, snY2, 14);
    setColor({0.98f, 0.99f, 1.00f});
    filledDisc(snX - 3, snY2 + 1, 15);
    // head
    int snY3 = snY2 + 28;
    setColor({0.98f, 0.99f, 1.00f});
    filledDisc(snX, snY3, 13);
    setColor({0.82f, 0.88f, 0.96f});
    filledDisc(snX + 4, snY3, 10);
    setColor({0.98f, 0.99f, 1.00f});
    filledDisc(snX - 2, snY3 + 1, 10);
    // eyes (coal)
    setColor({0.05f, 0.05f, 0.08f});
    filledDisc(snX - 4, snY3 + 3, 2);
    filledDisc(snX + 4, snY3 + 3, 2);
    // carrot nose (orange triangle pointing right)
    setColor({1.0f, 0.55f, 0.10f});
    filledTriangle(snX, snY3, snX + 12, snY3 + 1, snX, snY3 - 2);
    // mouth (3 coal dots)
    setColor({0.05f, 0.05f, 0.08f});
    filledDisc(snX - 3, snY3 - 5, 1);
    filledDisc(snX, snY3 - 6, 1);
    filledDisc(snX + 3, snY3 - 5, 1);
    // buttons on middle ball
    filledDisc(snX, snY2 + 6, 2);
    filledDisc(snX, snY2 - 2, 2);
    filledDisc(snX, snY2 - 10, 2);
    // arms (Bresenham sticks)
    setColor({0.30f, 0.18f, 0.08f});
    thickLine(snX - 16, snY2 + 4, snX - 32, snY2 + 14, 3);
    thickLine(snX - 32, snY2 + 14, snX - 38, snY2 + 8, 2);
    thickLine(snX - 32, snY2 + 14, snX - 36, snY2 + 22, 2);
    thickLine(snX + 16, snY2 + 4, snX + 32, snY2 + 16, 3);
    thickLine(snX + 32, snY2 + 16, snX + 40, snY2 + 12, 2);
    thickLine(snX + 32, snY2 + 16, snX + 38, snY2 + 24, 2);
    // top hat
    setColor({0.05f, 0.05f, 0.08f});
    // brim
    thickLine(snX - 14, snY3 + 12, snX + 14, snY3 + 12, 4);
    // crown
    filledTriangle(snX - 10, snY3 + 13, snX + 10, snY3 + 13, snX - 10, snY3 + 28);
    filledTriangle(snX + 10, snY3 + 13, snX + 10, snY3 + 28, snX - 10, snY3 + 28);
    // hat band
    setColor({0.75f, 0.10f, 0.15f});
    thickLine(snX - 10, snY3 + 15, snX + 10, snY3 + 15, 3);
    // scarf around neck
    setColor({0.85f, 0.15f, 0.20f});
    thickLine(snX - 14, snY3 - 12, snX + 14, snY3 - 12, 5);
    filledTriangle(snX + 6, snY3 - 12, snX + 16, snY3 - 12, snX + 8, snY3 - 26);
    filledTriangle(snX + 16, snY3 - 12, snX + 8, snY3 - 26, snX + 16, snY3 - 22);
}

// ============================================================
//   SCENE 10 — OUTER SPACE
// ============================================================
static void drawScene_Space(int faceR) {
    // deep space gradient (black with faint purple nebula)
    for (int r = faceR; r >= 0; --r) {
        float t = (float)r / faceR;
        Color c = lerp({0.00f, 0.00f, 0.02f}, {0.05f, 0.02f, 0.12f}, t);
        setColor(c);
        midpointCircle(cx, cy, r);
    }

    // nebula (color cloud) — concentric tinted rings off-center
    int nx = cx - (int)(R * 0.30), ny = cy - (int)(R * 0.30);
    for (int r = 0; r < (int)(R * 0.55); r += 2) {
        float t = (float)r / (R * 0.55f);
        Color c;
        if (t < 0.5f) {
            c = lerp({0.55f, 0.10f, 0.45f}, {0.20f, 0.10f, 0.55f}, t * 2.0f);
        } else {
            c = lerp({0.20f, 0.10f, 0.55f}, {0.05f, 0.02f, 0.12f}, (t - 0.5f) * 2.0f);
        }
        // simulate transparency by mixing toward bg
        c = lerp({0.02f,0.02f,0.08f}, c, 0.35f - t * 0.30f);
        setColor(c);
        midpointCircle(nx, ny, r);
    }

    // dense star field
    starSeed = 67890;
    for (int i = 0; i < 200; ++i) {
        int sx = cx - faceR + rngNext() % (2*faceR);
        int sy = cy - faceR + rngNext() % (2*faceR);
        if ((sx-cx)*(sx-cx) + (sy-cy)*(sy-cy) > (int)(faceR*faceR * 0.95)) continue;
        double ph = i * 0.7 + curSec * 0.6;
        float br = 0.4f + 0.6f * (float)sin(ph);
        if (i % 13 == 0) { setColor({br, br * 0.8f, br * 0.6f}); } // orange star
        else if (i % 17 == 0) { setColor({br * 0.7f, br * 0.85f, br}); } // blue star
        else { setColor({br, br, br}); }
        int sz = (i % 23 == 0) ? 2 : 1;
        filledDisc(sx, sy, sz);
    }

    // ringed planet (Saturn-like) bottom-right
    int px = cx + (int)(R * 0.30), py = cy - (int)(R * 0.25);
    int pr = (int)(R * 0.20);
    // ring (back half — behind planet)
    setColor({0.85f, 0.70f, 0.45f});
    double tilt = 0.3;
    for (int i = -pr*2; i <= pr*2; ++i) {
        double rel = (double)i / (pr * 2);
        if (rel*rel >= 1) continue;
        int rx = px + i;
        int ry = py + (int)(i * tilt - sqrt(1 - rel*rel) * pr * 0.45 * 0.5);
        if (rx > px - pr / 2 && rx < px + pr / 2) continue; // behind planet
        filledDisc(rx, ry, 2);
    }
    // planet body — gradient stripes
    for (int r = pr; r >= 0; --r) {
        float t = (float)r / pr;
        Color c = lerp({0.85f, 0.60f, 0.25f}, {0.55f, 0.30f, 0.10f}, t);
        setColor(c);
        midpointCircle(px, py, r);
    }
    // bands
    setColor({0.40f, 0.22f, 0.08f});
    for (int by = -pr/2; by < pr; by += pr/4) {
        int dxw = (int)sqrt((double)(pr*pr - by*by));
        bresenhamLine(px - dxw, py + by, px + dxw, py + by);
    }
    // ring (front half)
    setColor({0.95f, 0.85f, 0.55f});
    for (int i = -pr*2; i <= pr*2; ++i) {
        double rel = (double)i / (pr * 2);
        if (rel*rel >= 1) continue;
        int rx = px + i;
        int ry = py + (int)(i * tilt + sqrt(1 - rel*rel) * pr * 0.45 * 0.5);
        if (rx > px - pr / 2 && rx < px + pr / 2) continue;
        filledDisc(rx, ry, 2);
    }

    // small moon top-left
    int mx2 = cx - (int)(R * 0.45);
    int my2 = cy + (int)(R * 0.40);
    setColor({0.85f, 0.85f, 0.90f});
    filledDisc(mx2, my2, (int)(R * 0.06));
    setColor({0.65f, 0.65f, 0.72f});
    filledDisc(mx2 - 3, my2 - 2, (int)(R * 0.012));
    filledDisc(mx2 + 4, my2 + 3, (int)(R * 0.008));

    // SECOND PLANET — blue Earth-like, bottom-left
    int p2x = cx - (int)(R * 0.42);
    int p2y = cy - (int)(R * 0.32);
    int p2r = (int)(R * 0.13);
    // gradient body (deep ocean blue -> lighter)
    for (int r = p2r; r >= 0; --r) {
        float t = (float)r / p2r;
        Color c = lerp({0.20f, 0.55f, 0.90f}, {0.05f, 0.20f, 0.55f}, t);
        setColor(c);
        midpointCircle(p2x, p2y, r);
    }
    // green "land" patches
    setColor({0.20f, 0.55f, 0.30f});
    filledDisc(p2x - p2r/3, p2y + p2r/4, p2r/3);
    filledDisc(p2x + p2r/4, p2y - p2r/3, p2r/4);
    filledDisc(p2x + p2r/2, p2y + p2r/2, p2r/5);
    setColor({0.30f, 0.65f, 0.35f});
    filledDisc(p2x - p2r/3 + 2, p2y + p2r/4 + 1, p2r/5);
    // cloud swirl
    setColor({0.95f, 0.95f, 1.00f});
    filledDisc(p2x + p2r/3, p2y - p2r/5, p2r/8);
    filledDisc(p2x + p2r/2 - 2, p2y - p2r/5 - 2, p2r/10);
    filledDisc(p2x - p2r/2, p2y - p2r/2, p2r/10);
    // night-side shadow (right half darker overlay)
    setColor({0.02f, 0.05f, 0.15f});
    for (int dy = -p2r; dy <= p2r; ++dy) {
        int dxw = (int)floor(sqrt((double)(p2r*p2r - dy*dy)) + 0.5);
        // only draw rightmost 25%
        int start = dxw * 60 / 100;
        for (int dx = start; dx <= dxw; ++dx) {
            float a = (float)(dx - start) / (float)(dxw - start + 1);
            // mix darker for shadow edge fade
            (void)a;
            putPixel(p2x + dx, p2y + dy);
        }
    }
    // atmosphere glow
    Color atmo = {0.30f, 0.50f, 0.85f};
    for (int g = 1; g <= 3; ++g) {
        Color gc = {atmo.r * 0.5f, atmo.g * 0.5f, atmo.b * 0.5f + 0.1f};
        setColor(gc);
        midpointCircle(p2x, p2y, p2r + g);
    }

    // THIRD distant planet — small red, top-right
    int p3x = cx + (int)(R * 0.42);
    int p3y = cy + (int)(R * 0.18);
    int p3r = (int)(R * 0.05);
    for (int r = p3r; r >= 0; --r) {
        float t = (float)r / p3r;
        Color c = lerp({0.95f, 0.55f, 0.25f}, {0.60f, 0.20f, 0.10f}, t);
        setColor(c);
        midpointCircle(p3x, p3y, r);
    }
    // craters
    setColor({0.45f, 0.15f, 0.08f});
    filledDisc(p3x - 2, p3y + 1, 1);
    filledDisc(p3x + 2, p3y - 2, 1);

    // comet (animated)
    double t = fmod(curSec * 0.5, 4.0);
    if (t < 1.0) {
        int hx = cx + faceR/2 - (int)(faceR * t * 1.2);
        int hy = cy - faceR/3 + (int)(faceR * t * 0.5);
        setColor({1.0f, 0.95f, 0.85f});
        thickLine(hx + 40, hy - 16, hx, hy, 2);
        filledDisc(hx, hy, 4);
        setColor({0.7f, 0.85f, 1.0f});
        filledDisc(hx, hy, 2);
    }
}

// ============================================================
//   SCENE 11 — VOLCANO
// ============================================================
static void drawScene_Volcano(int faceR) {
    fillFaceVerticalGradient(faceR,
        {0.10f, 0.02f, 0.08f},      // top: dark smoky
        {0.85f, 0.20f, 0.10f});     // bottom: red glow

    int horizon = cy - (int)(R * 0.20);

    // distant volcano mountains
    Color farMt = {0.20f, 0.10f, 0.10f};
    setColor(farMt);
    int fX[] = { -220, -150, 50, 180 };
    int fH[] = {   80,  90, 100, 75 };
    for (int i = 0; i < 4; ++i) {
        int mx = cx + fX[i];
        filledTriangle(mx - 70, horizon - 5, mx + 70, horizon - 5, mx, horizon - 5 + fH[i]);
    }

    // main volcano cone (center, large)
    Color cone = {0.10f, 0.05f, 0.05f};
    setColor(cone);
    int vx = cx;
    int vBase = horizon;
    int vH = (int)(R * 0.55);
    int vW = (int)(R * 0.55);
    // main triangle with truncated top (crater)
    int craterY = vBase + vH;
    int craterHW = (int)(vW * 0.18);
    // left slope
    filledTriangle(vx - vW, vBase, vx - craterHW, craterY, vx - vW, vBase);
    filledTriangle(vx - vW, vBase, vx - craterHW, craterY, vx - craterHW, vBase);
    // body using larger trapezoid: 4 triangles
    filledTriangle(vx - vW, vBase, vx + vW, vBase, vx + craterHW, craterY);
    filledTriangle(vx - vW, vBase, vx + craterHW, craterY, vx - craterHW, craterY);

    // crater glow
    setColor({1.0f, 0.55f, 0.15f});
    filledDisc(vx, craterY, craterHW);
    setColor({1.0f, 0.85f, 0.30f});
    filledDisc(vx, craterY, (int)(craterHW * 0.6));
    setColor({1.0f, 1.0f, 0.70f});
    filledDisc(vx, craterY, (int)(craterHW * 0.3));

    // lava flow down right slope (zigzag)
    setColor({1.0f, 0.40f, 0.05f});
    int flowPts = 8;
    int lx0 = vx + craterHW;
    int ly0 = craterY;
    for (int i = 0; i < flowPts; ++i) {
        double t = (double)i / flowPts;
        int lx1 = vx + craterHW + (int)((vW - craterHW) * t) + ((i % 2) ? 4 : -4);
        int ly1 = craterY - (int)((vH * 0.95) * t);
        thickLine(lx0, ly0, lx1, ly1, 5);
        lx0 = lx1; ly0 = ly1;
    }
    // brighter core
    setColor({1.0f, 0.85f, 0.30f});
    lx0 = vx + craterHW; ly0 = craterY;
    for (int i = 0; i < flowPts; ++i) {
        double t = (double)i / flowPts;
        int lx1 = vx + craterHW + (int)((vW - craterHW) * t) + ((i % 2) ? 4 : -4);
        int ly1 = craterY - (int)((vH * 0.95) * t);
        thickLine(lx0, ly0, lx1, ly1, 2);
        lx0 = lx1; ly0 = ly1;
    }

    // smoke plume (animated rising clouds)
    starSeed = 13579;
    for (int i = 0; i < 18; ++i) {
        double phase = i * 0.4 + curSec * 0.3;
        int sx = vx + (int)(20 * sin(phase));
        int sy = craterY + 15 + i * 14 + (int)(5 * sin(phase * 1.5));
        float gray = 0.30f + (i / 18.0f) * 0.35f;
        setColor({gray, gray * 0.95f, gray * 0.90f});
        filledDisc(sx, sy, 14 + i);
        setColor({gray * 0.6f, gray * 0.6f, gray * 0.55f});
        filledDisc(sx + 6, sy - 4, 10 + i / 2);
    }

    // sparks / lava droplets (animated)
    for (int i = 0; i < 25; ++i) {
        double phase = i * 0.5 + curSec * 2.0;
        double t = fmod(phase, 2.0) / 2.0;  // 0..1 lifecycle
        if (t > 0.9) continue;
        int sx = vx + (int)(60 * sin(i + curSec * 1.5));
        int sy = craterY + (int)(80 * (1.0 - (1.0 - t) * (1.0 - t)));
        setColor({1.0f, 0.55f - 0.5f * (float)t, 0.10f});
        filledDisc(sx, sy, 2);
    }

    // dark ground gradient at bottom (rock — darker near top)
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= horizon - 8; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(horizon - 8 - y) / (float)(horizon - 8 - (cy - faceR));
        Color rock = lerp({0.04f, 0.02f, 0.02f}, {0.18f, 0.08f, 0.06f}, t);
        glColor3f(rock.r, rock.g, rock.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // lava POOL pulse on ground (animated brightness)
    double pulse = 0.5 + 0.5 * sin(curSec * 3.0);

    // main lava river flowing down from volcano base — winding sine curve
    int riverY = horizon - 20;
    for (int x = cx - faceR; x <= cx + faceR; x += 2) {
        double rel = (double)(x - cx) / faceR;
        int wave = (int)(8 * sin(rel * 5.0 + curSec * 0.5));
        int yMid = riverY + wave;
        // bright outer glow
        setColor({1.00f, 0.40f * (0.5f + (float)pulse * 0.5f), 0.05f});
        bresenhamLine(x, yMid - 10, x, yMid + 10);
        // hot core
        setColor({1.00f, 0.70f, 0.20f});
        bresenhamLine(x, yMid - 6, x, yMid + 6);
        // brightest center
        setColor({1.00f, 0.95f, 0.55f});
        bresenhamLine(x, yMid - 2, x, yMid + 2);
    }

    // additional lava POOL at lower-right
    int poolX = cx + (int)(R * 0.30);
    int poolY = horizon - 50;
    // glow halo
    for (int g = 14; g >= 0; --g) {
        float a = g / 14.0f;
        Color c = lerp({1.00f, 0.55f, 0.10f}, {0.35f, 0.10f, 0.04f}, a);
        setColor(c);
        filledDisc(poolX, poolY, 28 - g);
    }
    setColor({1.00f, 0.85f, 0.30f});
    filledDisc(poolX, poolY, 12);
    setColor({1.00f, 1.00f, 0.75f});
    filledDisc(poolX + 2, poolY - 1, 6);
    // animated bubble
    int bubblePh = (int)(curSec * 4) % 4;
    setColor({1.00f, 0.70f, 0.20f});
    filledDisc(poolX - 8 + bubblePh * 3, poolY + 4, 3);
    filledDisc(poolX + 5 - bubblePh * 2, poolY - 3, 2);

    // second small pool lower-left
    int p2X = cx - (int)(R * 0.35);
    int p2Y = horizon - 45;
    for (int g = 8; g >= 0; --g) {
        float a = g / 8.0f;
        Color c = lerp({1.00f, 0.45f, 0.08f}, {0.30f, 0.08f, 0.03f}, a);
        setColor(c);
        filledDisc(p2X, p2Y, 16 - g);
    }
    setColor({1.00f, 0.80f, 0.25f});
    filledDisc(p2X, p2Y, 7);

    // cracks in ground glowing (orange Bresenham lines radiating from pools)
    setColor({1.00f, 0.35f, 0.05f});
    for (int i = 0; i < 8; ++i) {
        double a = i * (M_PI / 4) + curSec * 0.1;
        int x1 = poolX + (int)(80 * cos(a));
        int y1 = poolY + (int)(30 * sin(a));
        thickLine(poolX, poolY, x1, y1, 1);
    }
    for (int i = 0; i < 6; ++i) {
        double a = i * (M_PI / 3) - curSec * 0.15;
        int x1 = p2X + (int)(60 * cos(a));
        int y1 = p2Y + (int)(25 * sin(a));
        thickLine(p2X, p2Y, x1, y1, 1);
    }
}

// ============================================================
//   SCENE 12 — SAKURA BLOOM
// ============================================================
static void drawScene_Sakura(int faceR) {
    fillFaceVerticalGradient(faceR,
        {0.98f, 0.85f, 0.92f},      // top: soft pink
        {1.00f, 0.95f, 0.97f});     // bottom: nearly white

    int groundY = cy - (int)(R * 0.50);

    // soft path/ground
    glBegin(GL_POINTS);
    for (int y = cy - faceR; y <= groundY; ++y) {
        int dy = y - cy;
        int dx = (int)floor(sqrt((double)(faceR*faceR - dy*dy)) + 0.5);
        float t = (float)(groundY - y) / (float)(groundY - (cy-faceR));
        Color c = lerp({0.65f, 0.80f, 0.55f}, {0.40f, 0.60f, 0.30f}, t);
        glColor3f(c.r, c.g, c.b);
        for (int x = cx - dx; x <= cx + dx; ++x) {
            if (!inClip(x, y)) continue;
            glVertex2i(x, y);
        }
    }
    glEnd();

    // MT. FUJI — single big faint mountain, centered (extends past face border)
    int fuX = cx;
    int fuBase = groundY - 2;
    int fuH = (int)(R * 0.78);
    int fuW = (int)(R * 1.20);   // wider than face — sides clipped by face circle
    // faint base (low-contrast soft pink-gray)
    Color fujiBase = {0.78f, 0.68f, 0.78f};
    Color fujiMid  = {0.85f, 0.78f, 0.85f};
    setColor(fujiBase);
    // main triangle — truncated top (flat snow plateau)
    int topW = (int)(fuW * 0.18);
    int topY = fuBase + fuH;
    filledTriangle(fuX - fuW, fuBase, fuX + fuW, fuBase, fuX + topW, topY);
    filledTriangle(fuX - fuW, fuBase, fuX + topW, topY, fuX - topW, topY);
    // shaded right face
    setColor(fujiMid);
    filledTriangle(fuX, fuBase, fuX + fuW, fuBase, fuX + topW, topY);
    // snow cap (broader, very pale)
    Color fujiSnow = {0.96f, 0.93f, 0.97f};
    setColor(fujiSnow);
    int snowBaseY = fuBase + (int)(fuH * 0.55);
    int snowBaseW = (int)(fuW * 0.55);
    // snow shape: irregular bottom (drips) + flat top
    filledTriangle(fuX - snowBaseW, snowBaseY, fuX + snowBaseW, snowBaseY, fuX + topW, topY);
    filledTriangle(fuX - snowBaseW, snowBaseY, fuX + topW, topY, fuX - topW, topY);
    // snow drips (small triangles hanging below snow line)
    int dripX[] = { -25, -10, 8, 20, -38 };
    int dripD[] = {  10,  14, 12, 8, 6 };
    for (int i = 0; i < 5; ++i) {
        setColor(fujiSnow);
        int dx = fuX + dripX[i] * (snowBaseW / 30);
        filledTriangle(dx - 6, snowBaseY, dx + 6, snowBaseY, dx, snowBaseY - dripD[i]);
    }
    // shade line down center spine
    setColor({0.70f, 0.60f, 0.72f});
    bresenhamLine(fuX + topW, topY, fuX + topW + 2, fuBase);

    // path stones
    setColor({0.75f, 0.70f, 0.65f});
    for (int i = 0; i < 6; ++i) {
        int sx_ = cx - (int)(R * 0.40) + i * 25;
        int sy_ = cy - (int)(R * 0.55) + (i % 2) * 3;
        filledDisc(sx_, sy_, 10);
        setColor({0.85f, 0.80f, 0.75f});
        filledDisc(sx_ - 2, sy_ + 1, 7);
        setColor({0.75f, 0.70f, 0.65f});
    }

    // big cherry tree (left)
    int trX = cx - (int)(R * 0.45);
    int trBase = groundY;
    // trunk
    Color bark = {0.30f, 0.18f, 0.12f};
    setColor(bark);
    int trH = 90;
    filledTriangle(trX - 8, trBase, trX + 6, trBase, trX - 8, trBase + trH);
    filledTriangle(trX + 6, trBase, trX + 6, trBase + trH, trX - 8, trBase + trH);
    // branches (Bresenham)
    thickLine(trX - 4, trBase + 60, trX - 30, trBase + 90, 5);
    thickLine(trX + 2, trBase + 70, trX + 30, trBase + 100, 5);
    thickLine(trX + 0, trBase + 80, trX + 10, trBase + 110, 5);
    thickLine(trX - 30, trBase + 90, trX - 50, trBase + 110, 3);

    // blossoms (pink disc clusters)
    Color blossomDark  = {0.95f, 0.55f, 0.70f};
    Color blossomMid   = {1.00f, 0.75f, 0.85f};
    Color blossomLight = {1.00f, 0.90f, 0.95f};
    auto blossomCluster = [&](int bx, int by, int rad) {
        setColor(blossomDark);
        filledDisc(bx, by, rad);
        filledDisc(bx + rad/2, by, rad);
        filledDisc(bx - rad/2, by, rad);
        filledDisc(bx, by + rad/2, rad);
        filledDisc(bx, by - rad/2, rad);
        setColor(blossomMid);
        filledDisc(bx, by, (int)(rad * 0.7));
        filledDisc(bx + rad/3, by + rad/3, (int)(rad * 0.5));
        setColor(blossomLight);
        filledDisc(bx, by, (int)(rad * 0.35));
    };
    blossomCluster(trX - 35, trBase + 105, 18);
    blossomCluster(trX - 18, trBase + 120, 22);
    blossomCluster(trX + 5, trBase + 130, 24);
    blossomCluster(trX + 32, trBase + 115, 20);
    blossomCluster(trX + 50, trBase + 105, 16);
    blossomCluster(trX - 50, trBase + 115, 18);
    blossomCluster(trX + 18, trBase + 145, 22);
    blossomCluster(trX - 8, trBase + 100, 16);

    // smaller second tree (right)
    int t2X = cx + (int)(R * 0.40);
    int t2Y = groundY;
    setColor(bark);
    filledTriangle(t2X - 5, t2Y, t2X + 4, t2Y, t2X - 5, t2Y + 70);
    filledTriangle(t2X + 4, t2Y, t2X + 4, t2Y + 70, t2X - 5, t2Y + 70);
    thickLine(t2X, t2Y + 50, t2X + 18, t2Y + 75, 3);
    thickLine(t2X, t2Y + 60, t2X - 18, t2Y + 80, 3);
    blossomCluster(t2X, t2Y + 85, 18);
    blossomCluster(t2X + 18, t2Y + 80, 14);
    blossomCluster(t2X - 18, t2Y + 85, 14);

    // additional trees scattered across foreground
    auto smallTree = [&](int sx, int sy, int trunkH, int blossomR) {
        setColor(bark);
        filledTriangle(sx - 4, sy, sx + 3, sy, sx - 4, sy + trunkH);
        filledTriangle(sx + 3, sy, sx + 3, sy + trunkH, sx - 4, sy + trunkH);
        // small branches
        thickLine(sx, sy + trunkH * 2/3, sx + 12, sy + trunkH + 8, 2);
        thickLine(sx, sy + trunkH * 4/5, sx - 12, sy + trunkH + 10, 2);
        // blossoms
        blossomCluster(sx, sy + trunkH + blossomR, blossomR);
        blossomCluster(sx + 12, sy + trunkH + blossomR - 4, blossomR - 4);
        blossomCluster(sx - 12, sy + trunkH + blossomR - 2, blossomR - 4);
    };
    smallTree(cx + (int)(R * 0.05),  groundY + 4, 55, 14);
    smallTree(cx - (int)(R * 0.20),  groundY + 6, 50, 13);
    smallTree(cx + (int)(R * 0.18),  groundY + 2, 60, 16);
    smallTree(cx - (int)(R * 0.62),  groundY + 5, 45, 12);
    smallTree(cx + (int)(R * 0.60),  groundY + 5, 48, 13);
    smallTree(cx - (int)(R * 0.05),  groundY + 8, 40, 11);

    // very-distant tiny trees on far left/right
    auto tinyTree = [&](int sx, int sy, int blossomR) {
        setColor(bark);
        filledTriangle(sx - 2, sy, sx + 2, sy, sx - 2, sy + 22);
        filledTriangle(sx + 2, sy, sx + 2, sy + 22, sx - 2, sy + 22);
        setColor({0.95f, 0.70f, 0.85f});
        filledDisc(sx, sy + 22 + blossomR/2, blossomR);
        filledDisc(sx - blossomR/2, sy + 22 + blossomR/2, blossomR - 2);
        filledDisc(sx + blossomR/2, sy + 22 + blossomR/2, blossomR - 2);
    };
    tinyTree(cx - (int)(R * 0.80), groundY + 4, 8);
    tinyTree(cx - (int)(R * 0.75), groundY + 8, 7);
    tinyTree(cx + (int)(R * 0.78), groundY + 6, 8);
    tinyTree(cx + (int)(R * 0.72), groundY + 10, 7);
    tinyTree(cx - (int)(R * 0.35), groundY + 12, 6);
    tinyTree(cx + (int)(R * 0.30), groundY + 14, 6);

    // falling petals (animated)
    starSeed = 24681;
    for (int i = 0; i < 50; ++i) {
        int px = cx - faceR + rngNext() % (2*faceR);
        double fall = fmod(rngNext() / 100.0 + curSec * 25.0, 2.0 * faceR);
        int py = cy + faceR - (int)fall;
        // sway
        py += (int)(8 * sin((i + curSec) * 0.4));
        px += (int)(15 * sin((i * 0.3 + curSec) * 0.6));
        setColor({1.0f, 0.65f - (i%3)*0.05f, 0.80f - (i%3)*0.05f});
        filledDisc(px, py, 2);
        // petal tail
        setColor({1.0f, 0.85f, 0.90f});
        filledDisc(px - 1, py + 1, 1);
    }

    // sun glow upper right
    setColor({1.0f, 0.92f, 0.85f});
    filledDisc(cx + (int)(R*0.35), cy + (int)(R*0.45), (int)(R*0.10));
    setColor({1.0f, 0.98f, 0.92f});
    filledDisc(cx + (int)(R*0.35), cy + (int)(R*0.45), (int)(R*0.06));
}

// ============================================================
//   BOUNDARY — multiple concentric circles (midpoint algorithm)
//   PDF spec: "Draw multiple concentric circles for the clock boundary"
// ============================================================
static void drawBoundary() {
    Color shade  = {0.08f, 0.09f, 0.11f};
    Color dark   = {0.28f, 0.30f, 0.34f};
    Color mid    = {0.55f, 0.58f, 0.62f};
    Color bright = {0.82f, 0.84f, 0.88f};
    Color white  = {0.95f, 0.96f, 0.98f};

    // 1. bold outer rim — thick stack of midpoint circles
    setColor(shade);
    thickCircle(cx, cy, (int)(R * 0.995), 4);

    // 2. bright sheen ring (thin)
    setColor(white);
    midpointCircle(cx, cy, (int)(R * 0.985));

    // 3. mid metallic ring
    setColor(mid);
    thickCircle(cx, cy, (int)(R * 0.975), 2);

    // 4. dark separator ring
    setColor(dark);
    midpointCircle(cx, cy, (int)(R * 0.965));

    // 5. inner accent thick ring (chapter ring outer)
    setColor(bright);
    thickCircle(cx, cy, (int)(R * 0.955), 2);

    // 6. innermost thin ring (chapter ring inner)
    setColor(shade);
    midpointCircle(cx, cy, (int)(R * 0.945));

    // chapter ring inner edge — below numerals
    setColor(dark);
    midpointCircle(cx, cy, (int)(R * 0.78));
    setColor(shade);
    midpointCircle(cx, cy, (int)(R * 0.775));
}

// ============================================================
//   MARKERS — minute ticks + hour numerals (per-scene palette)
// ============================================================
static void getMarkerColors(Color& major, Color& minor, Color& num) {
    switch (sceneId) {
        case 0: major={0.95f,0.95f,1.00f}; minor={0.55f,0.60f,0.80f}; num={0.95f,0.95f,1.00f}; break;
        case 1: major={0.08f,0.10f,0.25f}; minor={0.25f,0.30f,0.45f}; num={0.08f,0.10f,0.25f}; break;
        case 2: major={1.00f,0.95f,0.80f}; minor={0.80f,0.75f,0.60f}; num={1.00f,0.95f,0.80f}; break;
        case 3: major={1.00f,0.95f,0.75f}; minor={0.80f,0.70f,0.50f}; num={1.00f,0.95f,0.75f}; break;
        case 4: major={1.00f,1.00f,1.00f}; minor={0.75f,0.85f,0.95f}; num={1.00f,1.00f,1.00f}; break;
        case 5: major={1.00f,0.85f,0.30f}; minor={0.65f,0.50f,0.18f}; num={1.00f,0.85f,0.30f}; break;
        case 6: major={1.00f,0.85f,0.55f}; minor={0.70f,0.55f,0.40f}; num={1.00f,0.85f,0.55f}; break;
        case 7: major={0.10f,0.18f,0.30f}; minor={0.30f,0.40f,0.55f}; num={0.10f,0.18f,0.30f}; break;
        case 8: major={0.15f,0.25f,0.45f}; minor={0.40f,0.55f,0.70f}; num={0.15f,0.25f,0.45f}; break;
        case 9: major={1.00f,1.00f,0.95f}; minor={0.75f,0.80f,0.95f}; num={1.00f,1.00f,0.95f}; break;
        case 10: major={1.00f,0.85f,0.30f}; minor={0.70f,0.55f,0.20f}; num={1.00f,0.85f,0.30f}; break;
        case 11: major={0.40f,0.20f,0.30f}; minor={0.55f,0.35f,0.45f}; num={0.40f,0.20f,0.30f}; break;
    }
}

// 7-segment digit (Bresenham thickLine segments)
static void drawSeg(int xc_, int yc_, int w, int h, int seg) {
    int l = xc_ - w/2, r = xc_ + w/2;
    int t = yc_ + h/2, b = yc_ - h/2;
    int m = yc_;
    int th = 2;
    switch (seg) {
        case 0: thickLine(l, t, r, t, th); break;
        case 1: thickLine(r, t, r, m, th); break;
        case 2: thickLine(r, m, r, b, th); break;
        case 3: thickLine(l, b, r, b, th); break;
        case 4: thickLine(l, m, l, b, th); break;
        case 5: thickLine(l, t, l, m, th); break;
        case 6: thickLine(l, m, r, m, th); break;
    }
}

static void drawDigit(int xc_, int yc_, int d) {
    static const int map[10][7] = {
        {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},
        {1,1,1,1,0,0,1},{0,1,1,0,0,1,1},{1,0,1,1,0,1,1},
        {1,0,1,1,1,1,1},{1,1,1,0,0,0,0},{1,1,1,1,1,1,1},{1,1,1,1,0,1,1}
    };
    int w = 14, h = 22;
    for (int s = 0; s < 7; ++s) if (map[d][s]) drawSeg(xc_, yc_, w, h, s);
}

static void drawNumber(int xc_, int yc_, int n) {
    if (n < 10) { drawDigit(xc_, yc_, n); return; }
    drawDigit(xc_ - 9, yc_, n / 10);
    drawDigit(xc_ + 9, yc_, n % 10);
}

static void drawMarkers() {
    Color majorC, minorC, numC;
    getMarkerColors(majorC, minorC, numC);

    // 60 minute ticks
    for (int i = 0; i < 60; ++i) {
        double ang = (M_PI / 2.0) - (i * (2.0 * M_PI / 60.0));
        bool isMajor = (i % 5 == 0);
        int rOut = (int)(R * 0.92);
        int rIn  = isMajor ? (int)(R * 0.83) : (int)(R * 0.88);
        int x0 = cx + (int)(rIn  * cos(ang));
        int y0 = cy + (int)(rIn  * sin(ang));
        int x1 = cx + (int)(rOut * cos(ang));
        int y1 = cy + (int)(rOut * sin(ang));
        if (isMajor) {
            setColor(majorC);
            thickLine(x0, y0, x1, y1, 4);
            // diamond tip at outer end
            double px = -sin(ang), py = cos(ang);
            int side = 4;
            int ax = x1 + (int)(px * side), ay = y1 + (int)(py * side);
            int bx = x1 + (int)(cos(ang) * side), by = y1 + (int)(sin(ang) * side);
            int dx = x1 - (int)(px * side), dy = y1 - (int)(py * side);
            bresenhamLine(ax, ay, bx, by);
            bresenhamLine(bx, by, dx, dy);
        } else {
            setColor(minorC);
            bresenhamLine(x0, y0, x1, y1);
        }
    }

    // hour numerals (7-seg) at R*0.73
    setColor(numC);
    int r = (int)(R * 0.73);
    for (int i = 1; i <= 12; ++i) {
        double ang = (M_PI / 2.0) - (i * (2.0 * M_PI / 12.0));
        int x = cx + (int)(r * cos(ang));
        int y = cy + (int)(r * sin(ang));
        drawNumber(x, y, i);
    }
}

// ============================================================
//   HANDS  (Bresenham via thickLine)
// ============================================================
static void drawHand(double angleRad, double lenFrac, int thickness, Color c, double tailFrac = 0.0) {
    double ang = (M_PI / 2.0) - angleRad;
    int len  = (int)(R * lenFrac);
    int tail = (int)(R * tailFrac);
    int x0 = cx - (int)(tail * cos(ang));
    int y0 = cy - (int)(tail * sin(ang));
    int x1 = cx + (int)(len  * cos(ang));
    int y1 = cy + (int)(len  * sin(ang));
    setColor(c);
    thickLine(x0, y0, x1, y1, thickness);
}

// per-scene hand palette (high contrast against scene)
static void getHandColors(Color& hourC, Color& minC, Color& secC, Color& dotC) {
    switch (sceneId) {
        case 0: hourC={0.95f,0.95f,1.0f}; minC={0.80f,0.90f,1.0f}; secC={1.0f,0.55f,0.30f}; dotC={1.0f,0.55f,0.30f}; break;
        case 1: hourC={0.10f,0.10f,0.20f}; minC={0.15f,0.20f,0.45f}; secC={0.90f,0.10f,0.15f}; dotC={0.90f,0.10f,0.15f}; break;
        case 2: hourC={0.95f,0.95f,0.85f}; minC={0.85f,0.90f,0.75f}; secC={1.0f,0.85f,0.30f}; dotC={1.0f,0.85f,0.30f}; break;
        case 3: hourC={0.05f,0.05f,0.10f}; minC={0.10f,0.10f,0.15f}; secC={0.95f,0.95f,0.95f}; dotC={1.0f,1.0f,1.0f}; break;
        case 4: hourC={1.0f,1.0f,1.0f};    minC={0.85f,0.95f,1.0f}; secC={1.0f,0.55f,0.30f}; dotC={1.0f,0.55f,0.30f}; break;
        case 5: hourC={0.80f,0.85f,0.95f}; minC={0.95f,0.95f,1.0f}; secC={0.95f,0.20f,0.30f}; dotC={1.0f,0.30f,0.30f}; break;
        case 6: hourC={1.0f,0.95f,0.75f};  minC={1.0f,0.85f,0.55f}; secC={1.0f,0.30f,0.10f}; dotC={1.0f,0.30f,0.10f}; break;
        case 7: hourC={0.10f,0.15f,0.30f}; minC={0.20f,0.30f,0.50f}; secC={0.95f,0.20f,0.25f}; dotC={0.95f,0.20f,0.25f}; break;
        case 8: hourC={0.10f,0.20f,0.40f}; minC={0.25f,0.40f,0.60f}; secC={1.0f,0.30f,0.20f}; dotC={1.0f,0.30f,0.20f}; break;
        case 9: hourC={1.0f,0.95f,0.40f};  minC={1.0f,0.85f,0.30f}; secC={1.0f,0.30f,0.10f}; dotC={1.0f,0.50f,0.20f}; break;
        case 10: hourC={1.0f,0.85f,0.30f}; minC={1.0f,0.95f,0.55f}; secC={1.0f,0.20f,0.20f}; dotC={1.0f,0.20f,0.20f}; break;
        case 11: hourC={0.30f,0.10f,0.20f}; minC={0.50f,0.20f,0.35f}; secC={0.70f,0.10f,0.30f}; dotC={0.70f,0.10f,0.30f}; break;
    }
}

static void drawHands() {
    double hourAng = curHour * (2 * M_PI / 12.0);
    double minAng  = curMin  * (2 * M_PI / 60.0);
    double secAng  = curSec  * (2 * M_PI / 60.0);

    Color hc, mc, sc, dot;
    getHandColors(hc, mc, sc, dot);

    drawHand(hourAng, 0.42, 9, hc, 0.08);
    drawHand(minAng,  0.60, 6, mc, 0.10);
    drawHand(secAng,  0.70, 2, sc, 0.14);

    // hub
    setColor({0.10f, 0.10f, 0.10f});
    filledDisc(cx, cy, 11);
    setColor(dot);
    filledDisc(cx, cy, 7);
    setColor({1.0f, 1.0f, 1.0f});
    filledDisc(cx, cy, 2);

    double sA = (M_PI / 2.0) - secAng;
    int tx_ = cx - (int)(R * 0.14 * cos(sA));
    int ty_ = cy - (int)(R * 0.14 * sin(sA));
    setColor(sc);
    filledDisc(tx_, ty_, 4);
}

// ============================================================
//   OCTAGON FRAME (bullet gray, outside circle)
// ============================================================
static void octagonEdges(int xc_, int yc_, int rad, double rot, int thickness) {
    int px[8], py[8];
    for (int i = 0; i < 8; ++i) {
        double a = rot + i * (M_PI / 4.0);
        px[i] = xc_ + (int)(rad * cos(a));
        py[i] = yc_ + (int)(rad * sin(a));
    }
    for (int i = 0; i < 8; ++i) {
        int j = (i + 1) % 8;
        thickLine(px[i], py[i], px[j], py[j], thickness);
    }
}

static void drawOctagonFrame() {
    Color silverShade  = {0.08f, 0.09f, 0.11f};
    Color silverDark   = {0.22f, 0.23f, 0.26f};
    Color silverMid    = {0.40f, 0.42f, 0.46f};
    Color silverBright = {0.60f, 0.62f, 0.66f};
    Color silverWhite  = {0.78f, 0.79f, 0.82f};

    double rot = M_PI / 8.0;
    int rOuter   = (int)(R * 1.24);
    int rMid     = (int)(R * 1.16);
    int rInner   = (int)(R * 1.085);
    int rFillMin = (int)(R * 1.00);

    int fillLayers = rInner - rFillMin;
    for (int i = 0; i < fillLayers; ++i) {
        float t = (float)i / (float)(fillLayers - 1);
        setColor(lerp(silverShade, silverMid, t));
        octagonEdges(cx, cy, rFillMin + i, rot, 1);
    }
    int layers = rOuter - rInner;
    for (int i = 0; i < layers; ++i) {
        float t = (float)i / (float)(layers - 1);
        float sheen = 1.0f - fabsf(t - 0.5f) * 2.0f;
        setColor(lerp(silverDark, silverBright, sheen));
        octagonEdges(cx, cy, rInner + i, rot, 1);
    }
    setColor(silverShade); octagonEdges(cx, cy, rOuter, rot, 4);
    setColor(silverWhite); octagonEdges(cx, cy, rMid,   rot, 1);
    setColor(silverShade); octagonEdges(cx, cy, rInner, rot, 3);

    for (int i = 0; i < 8; ++i) {
        double a = rot + i * (M_PI / 4.0);
        int x = cx + (int)(rOuter * cos(a));
        int y = cy + (int)(rOuter * sin(a));
        setColor(silverShade);  filledDisc(x, y, 8);
        setColor(silverMid);    filledDisc(x, y, 6);
        setColor(silverBright); filledDisc(x, y, 4);
        setColor(silverWhite);  filledDisc(x, y, 1);
    }
    setColor(silverBright);
    for (int i = 0; i < 8; ++i) {
        double a = rot + i * (M_PI / 4.0) + M_PI / 8.0;
        int x0 = cx + (int)(rOuter * 0.99 * cos(a));
        int y0 = cy + (int)(rOuter * 0.99 * sin(a));
        int x1 = cx + (int)((rOuter + 10) * cos(a));
        int y1 = cy + (int)((rOuter + 10) * sin(a));
        thickLine(x0, y0, x1, y1, 3);
    }
}

// ============================================================
//   OVERLAY + CLIP FRAME + TIME + GLUT
// ============================================================
static void drawString(int x, int y, const char* str, void* font = GLUT_BITMAP_9_BY_15) {
    glRasterPos2i(x, y);
    for (const char* p = str; *p; ++p) glutBitmapCharacter(font, *p);
}

static void drawHelpOverlay() {
    int pad = 10, lineH = 16, lines = 8;
    int w = 360, h = lines * lineH + pad * 2;
    int x0 = 12, y0 = 12;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);
        glColor4f(0, 0, 0, 0.60f);
        glVertex2i(x0, y0); glVertex2i(x0 + w, y0);
        glVertex2i(x0 + w, y0 + h); glVertex2i(x0, y0 + h);
    glEnd();
    glDisable(GL_BLEND);

    bool save = clipOn; clipOn = false;
    bool saveF = faceClipOn; faceClipOn = false;
    glColor3f(0.85f, 0.85f, 0.90f);
    bresenhamLine(x0, y0, x0 + w, y0);
    bresenhamLine(x0 + w, y0, x0 + w, y0 + h);
    bresenhamLine(x0 + w, y0 + h, x0, y0 + h);
    bresenhamLine(x0, y0 + h, x0, y0);
    clipOn = save; faceClipOn = saveF;

    int tx = x0 + pad, ty = y0 + h - pad - 12;
    glColor3f(1, 1, 1);
    char buf[160];
    snprintf(buf, sizeof(buf), "Scene: %s   [%d/%d]", sceneNames[sceneId], sceneId + 1, NUM_SCENES);
    drawString(tx, ty, buf); ty -= lineH;
    drawString(tx, ty, "s : next scene    a : previous scene"); ty -= lineH;
    drawString(tx, ty, "c : toggle clipping window"); ty -= lineH;
    drawString(tx, ty, "+ / - : resize clip   arrows : move clip"); ty -= lineH;
    drawString(tx, ty, "h : hide / show this help"); ty -= lineH;
    drawString(tx, ty, "q / ESC : quit"); ty -= lineH;
    int hDisp = (int)curHour; if (hDisp == 0) hDisp = 12;
    snprintf(buf, sizeof(buf), "Local time: %02d:%02d:%02d",
             hDisp, (int)curMin, (int)curSec);
    drawString(tx, ty, buf);
}

static void drawClipFrame() {
    setClipRect();
    bool save = clipOn; clipOn = false;
    bool saveF = faceClipOn; faceClipOn = false;
    glColor3f(1.0f, 0.9f, 0.2f);
    bresenhamLine(cs_xmin, cs_ymin, cs_xmax, cs_ymin);
    bresenhamLine(cs_xmax, cs_ymin, cs_xmax, cs_ymax);
    bresenhamLine(cs_xmax, cs_ymax, cs_xmin, cs_ymax);
    bresenhamLine(cs_xmin, cs_ymax, cs_xmin, cs_ymin);
    clipOn = save; faceClipOn = saveF;
}

static void updateTime() {
    struct timeb tb;
    ftime(&tb);
    time_t t = tb.time;
    struct tm* lt = localtime(&t);
    double frac = tb.millitm / 1000.0;
    int h12 = lt->tm_hour % 12;
    int mn  = lt->tm_min;
    int sc  = lt->tm_sec;
    curSec  = sc + frac;
    curMin  = mn + curSec / 60.0;
    curHour = h12 + curMin / 60.0;
}

static void drawScene() {
    int faceR = R - 1;
    faceClipR = faceR;
    faceClipOn = true;
    switch (sceneId) {
        case 0:  drawScene_Night(faceR); break;
        case 1:  drawScene_Day(faceR); break;
        case 2:  drawScene_Forest(faceR); break;
        case 3:  drawScene_Desert(faceR); break;
        case 4:  drawScene_Ocean(faceR); break;
        case 5:  drawScene_Mechanical(faceR); break;
        case 6:  drawScene_City(faceR); break;
        case 7:  drawScene_Mountain(faceR); break;
        case 8:  drawScene_Ice(faceR); break;
        case 9:  drawScene_Space(faceR); break;
        case 10: drawScene_Volcano(faceR); break;
        case 11: drawScene_Sakura(faceR); break;
    }
    faceClipOn = false;
}

static void display() {
    // backdrop outside octagon
    drawBackground({0.02f, 0.02f, 0.03f});
    if (clipOn) setClipRect();

    drawOctagonFrame();
    drawScene();
    drawBoundary();
    drawMarkers();
    drawHands();

    if (clipOn) drawClipFrame();
    if (helpOn) drawHelpOverlay();
    glutSwapBuffers();
}

static void reshape(int w, int h) {
    winW = w; winH = h;
    cx = w / 2; cy = h / 2;
    R = (int)(0.36 * std::min(w, h));
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}

static void timer(int) {
    updateTime();
    glutPostRedisplay();
    glutTimerFunc(33, timer, 0);
}

static void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 's': case 'S': sceneId = (sceneId + 1) % NUM_SCENES; break;
        case 'a': case 'A': sceneId = (sceneId + NUM_SCENES - 1) % NUM_SCENES; break;
        case 'h': case 'H': helpOn = !helpOn; break;
        case 'c': case 'C': clipOn = !clipOn; break;
        case '+': case '=': clipHalfW += 10; clipHalfH += 10; break;
        case '-': case '_':
            clipHalfW = std::max(20, clipHalfW - 10);
            clipHalfH = std::max(20, clipHalfH - 10);
            break;
        case 'q': case 'Q': case 27: exit(0);
    }
    glutPostRedisplay();
}

static void special(int key, int, int) {
    int step = 10;
    switch (key) {
        case GLUT_KEY_LEFT:  clipCx -= step; break;
        case GLUT_KEY_RIGHT: clipCx += step; break;
        case GLUT_KEY_UP:    clipCy += step; break;
        case GLUT_KEY_DOWN:  clipCy -= step; break;
    }
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Graphics Clock - 12 Scene Edition - CSE 426");
    glClearColor(0, 0, 0, 1);
    glPointSize(1.0f);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    updateTime();
    glutTimerFunc(0, timer, 0);
    glutMainLoop();
    return 0;
}
