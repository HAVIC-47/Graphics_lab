// Interactive Graphics Clock System — Scene Edition
// CSE 426 Lab Assignment - Fall 2025
// Same raster algorithms (midpoint circle + Bresenham + Cohen-Sutherland clip)
// 6 scenes painted through the watch face:
//   1 Night (stars + moon)
//   2 Day (sun + clouds + birds)
//   3 Forest
//   4 Desert (dunes)
//   5 Ocean (animated waves)
//   6 Mechanical movement (rotating gears + balance wheel + hairspring)
//
// Controls:
//   s : next scene    a : previous scene
//   c : toggle clipping window
//   + / - : grow / shrink clip window
//   arrows : move clip window
//   h : toggle help overlay
//   q / ESC : quit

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

static const char* sceneNames[6] = {
    "Night - Stars & Moon",
    "Day - Sun & Birds",
    "Forest",
    "Desert Dunes",
    "Ocean Waves",
    "Mechanical Movement"
};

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
    snprintf(buf, sizeof(buf), "Scene: %s   [%d/6]", sceneNames[sceneId], sceneId + 1);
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
        case 0: drawScene_Night(faceR); break;
        case 1: drawScene_Day(faceR); break;
        case 2: drawScene_Forest(faceR); break;
        case 3: drawScene_Desert(faceR); break;
        case 4: drawScene_Ocean(faceR); break;
        case 5: drawScene_Mechanical(faceR); break;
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
        case 's': case 'S': sceneId = (sceneId + 1) % 6; break;
        case 'a': case 'A': sceneId = (sceneId + 5) % 6; break;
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
    glutCreateWindow("Graphics Clock - Scene Edition - CSE 426");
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
