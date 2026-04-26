#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

constexpr int kWindowWidth = 800;
constexpr int kWindowHeight = 800;
constexpr float kColorEpsilon = 0.01f;

// Shrink factor applied to the inradius so the inscribed circle
// no longer touches any of the three triangle sides.
constexpr float kCircleInset = 0.85f;

int g_v1x = 0, g_v1y = 0;
int g_v2x = 0, g_v2y = 0;
int g_v3x = 0, g_v3y = 0;

float g_cx = 0.0f, g_cy = 0.0f, g_radius = 0.0f;

float g_scale = 1.0f;
float g_angle = 0.0f;

struct FillSeed {
    int x;
    int y;
    bool inside_circle;
};

std::vector<FillSeed> g_fills;

const float kBorderColor[3] = {1.0f, 1.0f, 1.0f};
const float kBlueColor[3] = {0.0f, 0.0f, 1.0f};
const float kGreenColor[3] = {0.0f, 1.0f, 0.0f};

void draw_pixel(int x, int y) {
    glBegin(GL_POINTS);
    glVertex2i(x, y);
    glEnd();
}

void bresenham_line(int x1, int y1, int x2, int y2) {
    const int dx = std::abs(x2 - x1);
    const int dy = std::abs(y2 - y1);
    const int step_x = (x1 < x2) ? 1 : -1;
    const int step_y = (y1 < y2) ? 1 : -1;

    int x = x1;
    int y = y1;
    draw_pixel(x, y);

    if (dx >= dy) {
        int error = 2 * dy - dx;
        for (int i = 0; i < dx; ++i) {
            x += step_x;
            if (error >= 0) {
                y += step_y;
                error += 2 * (dy - dx);
            } else {
                error += 2 * dy;
            }
            draw_pixel(x, y);
        }
        return;
    }

    int error = 2 * dx - dy;
    for (int i = 0; i < dy; ++i) {
        y += step_y;
        if (error >= 0) {
            x += step_x;
            error += 2 * (dx - dy);
        } else {
            error += 2 * dx;
        }
        draw_pixel(x, y);
    }
}

void plot_circle_points(int xc, int yc, int x, int y) {
    draw_pixel(xc + x, yc + y);
    draw_pixel(xc - x, yc + y);
    draw_pixel(xc + x, yc - y);
    draw_pixel(xc - x, yc - y);
    draw_pixel(xc + y, yc + x);
    draw_pixel(xc - y, yc + x);
    draw_pixel(xc + y, yc - x);
    draw_pixel(xc - y, yc - x);
}

void midpoint_circle(int xc, int yc, int r) {
    int x = 0, y = r;
    int decision = 1 - r;
    plot_circle_points(xc, yc, x, y);
    while (x < y) {
        ++x;
        if (decision < 0) {
            decision += 2 * x + 1;
        } else {
            --y;
            decision += 2 * (x - y) + 1;
        }
        plot_circle_points(xc, yc, x, y);
    }
}

void compute_incircle() {
    const float ax = static_cast<float>(g_v1x);
    const float ay = static_cast<float>(g_v1y);
    const float bx = static_cast<float>(g_v2x);
    const float by = static_cast<float>(g_v2y);
    const float cx = static_cast<float>(g_v3x);
    const float cy = static_cast<float>(g_v3y);

    const float a = std::sqrt((bx - cx) * (bx - cx) + (by - cy) * (by - cy));
    const float b = std::sqrt((ax - cx) * (ax - cx) + (ay - cy) * (ay - cy));
    const float c = std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
    const float perimeter = a + b + c;

    g_cx = (a * ax + b * bx + c * cx) / perimeter;
    g_cy = (a * ay + b * by + c * cy) / perimeter;

    const float s = perimeter / 2.0f;
    const float area =
        std::fabs((bx - ax) * (cy - ay) - (cx - ax) * (by - ay)) / 2.0f;
    // Inradius shrunk by kCircleInset so the circle does not touch the sides.
    g_radius = (area / s) * kCircleInset;
}

struct Point {
    int x;
    int y;
};

void boundary_fill(int start_x, int start_y, const float fill_color[3],
                   const float border_color[3]) {
    std::vector<unsigned char> pixels(kWindowWidth * kWindowHeight * 3);
    glReadPixels(0, 0, kWindowWidth, kWindowHeight, GL_RGB, GL_UNSIGNED_BYTE,
                 pixels.data());

    (void)border_color;
    const unsigned char fr = static_cast<unsigned char>(fill_color[0] * 255);
    const unsigned char fg = static_cast<unsigned char>(fill_color[1] * 255);
    const unsigned char fb = static_cast<unsigned char>(fill_color[2] * 255);

    std::vector<Point> stack;
    stack.push_back({start_x, start_y});

    while (!stack.empty()) {
        const Point p = stack.back();
        stack.pop_back();
        if (p.x < 0 || p.x >= kWindowWidth || p.y < 0 || p.y >= kWindowHeight) {
            continue;
        }
        const int idx = (p.y * kWindowWidth + p.x) * 3;
        if (pixels[idx] != 0 || pixels[idx + 1] != 0 || pixels[idx + 2] != 0) {
            continue;
        }
        pixels[idx] = fr;
        pixels[idx + 1] = fg;
        pixels[idx + 2] = fb;
        stack.push_back({p.x + 1, p.y});
        stack.push_back({p.x - 1, p.y});
        stack.push_back({p.x, p.y + 1});
        stack.push_back({p.x, p.y - 1});
    }

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRasterPos2i(0, 0);
    glDrawPixels(kWindowWidth, kWindowHeight, GL_RGB, GL_UNSIGNED_BYTE,
                 pixels.data());
    glPopMatrix();
}

void transform_vertex(int x, int y, int &out_x, int &out_y) {
    const float dx = static_cast<float>(x) - g_cx;
    const float dy = static_cast<float>(y) - g_cy;
    const float rad = g_angle * 3.14159265f / 180.0f;
    const float rx = (dx * std::cos(rad) - dy * std::sin(rad)) * g_scale;
    const float ry = (dx * std::sin(rad) + dy * std::cos(rad)) * g_scale;
    out_x = static_cast<int>(std::lround(rx + g_cx));
    out_y = static_cast<int>(std::lround(ry + g_cy));
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    int tx1, ty1, tx2, ty2, tx3, ty3;
    transform_vertex(g_v1x, g_v1y, tx1, ty1);
    transform_vertex(g_v2x, g_v2y, tx2, ty2);
    transform_vertex(g_v3x, g_v3y, tx3, ty3);

    glColor3fv(kBorderColor);
    bresenham_line(tx1, ty1, tx2, ty2);
    bresenham_line(tx2, ty2, tx3, ty3);
    bresenham_line(tx3, ty3, tx1, ty1);

    midpoint_circle(static_cast<int>(g_cx), static_cast<int>(g_cy),
                    static_cast<int>(std::lround(g_radius * g_scale)));

    glFinish();
    for (const FillSeed &seed : g_fills) {
        boundary_fill(seed.x, seed.y,
                      seed.inside_circle ? kGreenColor : kBlueColor,
                      kBorderColor);
    }
    glFlush();
}

bool point_in_circle(float x, float y) {
    const float dx = x - g_cx;
    const float dy = y - g_cy;
    return (dx * dx + dy * dy) < (g_radius * g_radius);
}

bool point_in_triangle(float px, float py) {
    const float x1 = static_cast<float>(g_v1x);
    const float y1 = static_cast<float>(g_v1y);
    const float x2 = static_cast<float>(g_v2x);
    const float y2 = static_cast<float>(g_v2y);
    const float x3 = static_cast<float>(g_v3x);
    const float y3 = static_cast<float>(g_v3y);

    const float d1 = (px - x2) * (y1 - y2) - (x1 - x2) * (py - y2);
    const float d2 = (px - x3) * (y2 - y3) - (x2 - x3) * (py - y3);
    const float d3 = (px - x1) * (y3 - y1) - (x3 - x1) * (py - y1);

    const bool has_neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    const bool has_pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
    return !(has_neg && has_pos);
}

void mouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }
    const float sx = static_cast<float>(x);
    const float sy = static_cast<float>(kWindowHeight - y);

    const float dx = (sx - g_cx) / g_scale;
    const float dy = (sy - g_cy) / g_scale;
    const float rad = g_angle * 3.14159265f / 180.0f;
    const float mx = dx * std::cos(rad) + dy * std::sin(rad) + g_cx;
    const float my = -dx * std::sin(rad) + dy * std::cos(rad) + g_cy;

    if (point_in_circle(mx, my)) {
        g_fills.push_back({static_cast<int>(sx), static_cast<int>(sy), true});
    } else if (point_in_triangle(mx, my)) {
        g_fills.push_back({static_cast<int>(sx), static_cast<int>(sy), false});
    } else {
        std::printf("Click inside the triangle.\n");
        return;
    }
    glutPostRedisplay();
}

void menu_handler(int option) {
    float angle_input = 0.0f;
    switch (option) {
    case 1:
        g_scale = 2.0f;
        break;
    case 2:
        g_scale = 1.0f;
        break;
    case 3:
        g_scale = 0.5f;
        break;
    case 4:
        std::printf("Enter clockwise rotation angle (degrees): ");
        std::scanf("%f", &angle_input);
        g_angle -= angle_input;
        break;
    case 5:
        std::printf("Enter anti-clockwise rotation angle (degrees): ");
        std::scanf("%f", &angle_input);
        g_angle += angle_input;
        break;
    default:
        return;
    }
    g_fills.clear();
    glutPostRedisplay();
}

void init() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, kWindowWidth, 0.0, kWindowHeight);
}

int main(int argc, char **argv) {
    std::printf("Enter triangle vertices (x1 y1 x2 y2 x3 y3): ");
    if (std::scanf("%d %d %d %d %d %d", &g_v1x, &g_v1y, &g_v2x, &g_v2y, &g_v3x,
                   &g_v3y) != 6) {
        std::printf("Invalid input.\n");
        return 1;
    }
    compute_incircle();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(kWindowWidth, kWindowHeight);
    glutCreateWindow("Lab Mid Task");
    init();

    glutDisplayFunc(display);
    glutMouseFunc(mouse);

    glutCreateMenu(menu_handler);
    glutAddMenuEntry("Scale 2x", 1);
    glutAddMenuEntry("Scale 1x", 2);
    glutAddMenuEntry("Scale 0.5x", 3);
    glutAddMenuEntry("Rotate Clockwise", 4);
    glutAddMenuEntry("Rotate Anti-Clockwise", 5);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    glutMainLoop();
    return 0;
}
