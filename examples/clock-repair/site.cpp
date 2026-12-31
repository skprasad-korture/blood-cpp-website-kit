// The website of Nila Clocks. The words, the button and the clock all come from this file.
// The picture is one old wall clock. It hangs crooked and stopped, somebody takes its photo,
// its door opens, and in the end it runs again, as a wrist watch that shows the visitor's own time.
#include "kit.h"
#include <ctime>

using namespace kit;

static const Color GROUND{205, 226, 214}, INK{20, 48, 41}, RED{158, 45, 26};
static const Color WOOD{110, 58, 30}, WOOD_DARK{72, 35, 20}, INSIDE{26, 34, 30}, PAPER{246, 242, 226};
static const Color BRASS{200, 154, 62}, BRASS_DARK{146, 104, 38}, STEEL{120, 134, 134};
static const float PI = 3.14159265f, TAU = 2 * PI;
// The spaces in the number are \u00a0, so a phone does not break it over two lines.
static const std::string NUMBER = "+91\u00a000000\u00a000000";
static const char* WHATSAPP = "https://example.com"  /* put your wa.me link here */;

// ------------------------------------------------------------------ state

static bool wound = false;                  // the visitor pressed the button
static float swing = 0, swing_speed = 0;    // the pendulum, in radians
static float repaired = 0;                  // 0 = the hands stand at 4:37, 1 = the hands show the real time
static float ticks = 0;                     // how far the gears have turned
static float last_px = -1;

// ------------------------------------------------------------------ shapes
// Shapes are written in clock units: 0, 0 is the middle of the picture and 1 is half its height.

struct Point { float x, y; };

static float cx, cy, unit, turn_c = 1, turn_s = 0;   // where the clock hangs, its size and its tilt
static float door = 1;                               // 1 = shut, 0 = seen from the side, below 0 = its back
static const float HINGE = -.47f;

static Point at(float x, float y) {
    x = HINGE + (x - HINGE) * door;
    return {cx + (x * turn_c - y * turn_s) * unit, cy + (x * turn_s + y * turn_c) * unit};
}

// Fills a shape with a soft edge of one pixel. The middle must see every corner.
static void fill(Canvas& c, Point middle, const Point* p, int n, Color color) {
    float area = 0;
    for (int i = 0; i < n; i++) { const Point a = p[i], b = p[(i + 1) % n]; area += a.x * b.y - b.x * a.y; }
    if (std::abs(area) < 4) return;
    const float side = area > 0 ? 1.f : -1.f;
    static Point out[256];
    for (int i = 0; i < n; i++) {
        const Point a = p[(i + n - 1) % n], b = p[(i + 1) % n];
        const float dx = b.x - a.x, dy = b.y - a.y, len = std::max(std::sqrt(dx * dx + dy * dy), .001f);
        out[i] = {dy / len * side, -dx / len * side};
    }
    for (int i = 0; i < n; i++) {
        const int j = (i + 1) % n;
        auto edge = [&](int k, float d) { return Point{p[k].x + out[k].x * d, p[k].y + out[k].y * d}; };
        Point a = edge(i, -.6f), b = edge(j, -.6f);
        c.tri(middle.x, middle.y, a.x, a.y, b.x, b.y, color);
        for (int s = 0; s < 4; s++) {
            const Point a2 = edge(i, -.3f + s * .3f), b2 = edge(j, -.3f + s * .3f);
            Color soft = color;
            soft.a = uint8_t(color.a * (.8f - s * .2f));
            c.tri(a.x, a.y, b.x, b.y, b2.x, b2.y, soft);
            c.tri(a.x, a.y, b2.x, b2.y, a2.x, a2.y, soft);
            a = a2; b = b2;
        }
    }
}

static void quad(Canvas& c, Point a, Point b, Point d, Point e, Color color) {
    const Point p[4] = {at(a.x, a.y), at(b.x, b.y), at(d.x, d.y), at(e.x, e.y)};
    fill(c, {(p[0].x + p[2].x) / 2, (p[0].y + p[2].y) / 2}, p, 4, color);
}

static void line(Canvas& c, float x1, float y1, float x2, float y2, float wide, Color color) {
    const float dx = x2 - x1, dy = y2 - y1, len = std::max(std::sqrt(dx * dx + dy * dy), .0001f);
    const float half = std::max(wide / 2, 1.f / unit), nx = -dy / len * half, ny = dx / len * half;
    quad(c, {x1 + nx, y1 + ny}, {x2 + nx, y2 + ny}, {x2 - nx, y2 - ny}, {x1 - nx, y1 - ny}, color);
}

// A box that can be narrower at the bottom.
static void box(Canvas& c, float x, float top, float bottom, float half_top, float half_bottom, Color color) {
    quad(c, {x - half_top, top}, {x + half_top, top}, {x + half_bottom, bottom}, {x - half_bottom, bottom}, color);
}

// Eight sides when round = 0, a circle when round = 1. r is the distance to the flat sides.
static void disc(Canvas& c, float x, float y, float r, Color color, float round = 1) {
    static Point p[96];
    for (int i = 0; i < 96; i++) {
        const float a = TAU * i / 96, part = std::fmod(a + PI / 8, PI / 4) - PI / 8;
        const float d = r * (round + (1 - round) / std::cos(part));
        p[i] = at(x + std::cos(a) * d, y + std::sin(a) * d);
    }
    fill(c, at(x, y), p, 96, color);
}

static const float TOOTH = .0142f;   // the radius of a gear is its number of teeth times this, divided by 2

static void gear(Canvas& c, float x, float y, int teeth, float angle, Color color, Color dark) {
    static Point p[256];
    const float r = teeth * TOOTH / 2, step = TAU / teeth;
    for (int i = 0; i < teeth; i++) {
        const float place[4] = {-.30f, -.14f, .14f, .30f}, high[4] = {-.0085f, .0065f, .0065f, -.0085f};
        for (int k = 0; k < 4; k++) {
            const float a = angle + (i + place[k]) * step, d = r + high[k];
            p[i * 4 + k] = at(x + std::cos(a) * d, y + std::sin(a) * d);
        }
    }
    fill(c, at(x, y), p, teeth * 4, color);
    disc(c, x, y, r * .76f, dark);
    for (int i = 0; i < 5; i++) {
        const float a = angle + TAU * i / 5;
        line(c, x, y, x + std::cos(a) * r * .8f, y + std::sin(a) * r * .8f, r * .16f, color);
    }
    disc(c, x, y, r * .26f, color);
    disc(c, x, y, r * .1f, INSIDE);
}

// The angle that puts the teeth of gear 2 between the teeth of gear 1.
static float meshed(float angle1, int teeth1, int teeth2, float way) {
    return way + PI + PI / teeth2 - (angle1 - way) * teeth1 / teeth2;
}

static float ease(float from, float to, float x) {
    x = std::clamp((x - from) / (to - from), 0.f, 1.f);
    return x * x * (3 - 2 * x);
}
static float between(float a, float b, float t) { return a + (b - a) * t; }

// ------------------------------------------------------------------ the picture

static void move(const Frame& f, bool runs) {
    if (f.calm) {
        swing = swing_speed = 0;
        repaired = runs;
        return;
    }
    repaired += (float(runs) - repaired) * std::min(1.f, 2.5f * f.dt);
    if (runs) ticks += f.dt * 2;
    // One full swing takes one second. A running clock keeps its swing, a stopped one loses it.
    const float w = TAU, size = std::sqrt(swing * swing + swing_speed * swing_speed / (w * w));
    if (runs && size < .01f) swing_speed += .1f;
    const float loss = runs ? 3 * (size / .085f - 1) : .5f;
    // The mouse or a finger pushes the pendulum.
    if (f.px >= 0 && last_px >= 0 && std::abs(f.px - cx) < unit * .4f && f.py > cy && f.py < cy + unit)
        swing_speed -= std::clamp((f.px - last_px) / unit, -.2f, .2f) * 1.5f;
    last_px = f.px;
    swing_speed -= (swing * w * w + swing_speed * loss) * f.dt;
    swing = std::clamp(swing + swing_speed * f.dt, -.1f, .1f);
}

static void hands(Canvas& c, float y, float r, float watch, bool calm) {
    static const std::time_t first = std::time(nullptr);
    const std::time_t now = calm ? first : std::time(nullptr);
    const std::tm* t = std::localtime(&now);
    auto go = [](float a, float b) {   // the short way round
        return a + std::remainder(b - a, TAU) * repaired;
    };
    const float minute = go(TAU * 37 / 60, TAU * (t->tm_min + t->tm_sec / 60.f) / 60);
    const float hour = go(TAU * (4 + 37 / 60.f) / 12, TAU * (t->tm_hour % 12 + t->tm_min / 60.f) / 12);
    auto hand = [&](float a, float back, float len, float wide, Color color) {
        const float x = std::sin(a), up = -std::cos(a);
        line(c, -x * back, y - up * back, x * len, y + up * len, wide, color);
    };
    hand(hour, 0, r * .52f, r * .085f, INK);
    hand(minute, 0, r * .8f, r * .055f, INK);
    if (watch > .9f && !calm) hand(TAU * t->tm_sec / 60, r * .2f, r * .84f, r * .022f, RED);
    disc(c, 0, y, r * .075f, watch > .9f ? RED : INK);
}

static void draw(Canvas& c, const Frame& f) {
    const float s = f.scroll;
    const float photo = ease(.35f, .95f, s) * (1 - ease(1.05f, 1.5f, s));
    const float open = ease(1.3f, 1.95f, s) * (1 - ease(2.05f, 2.5f, s));
    const float watch = ease(2.45f, 2.95f, s);

    cx = f.cx;
    cy = f.cy;
    unit = f.room;
    const float tilt = -.11f * (1 - ease(.2f, .9f, s));
    turn_c = std::cos(tilt); turn_s = std::sin(tilt);
    door = 1;
    move(f, wound || s > 2.4f);

    c.clear(GROUND);
    const float y = between(-.38f, 0, watch), r = between(.56f, .47f, watch);   // the middle and size of the dial
    const Color wood = mix(WOOD, STEEL, watch), below = WOOD_DARK;
    const float half = between(.33f, .27f, watch), foot = between(.27f, .2f, watch);

    // The shadow on the wall.
    const Color shadow = mix(GROUND, INK, .16f);
    cx += unit * .045f; cy += unit * .055f;
    disc(c, 0, y, r, shadow, watch);
    box(c, 0, y + .3f, .97f, half, foot, shadow);
    if (watch > 0) box(c, 0, between(y, -.97f, watch), y, foot, half, shadow);
    cx -= unit * .045f; cy -= unit * .055f;

    // The strap of the watch, and the box of the wall clock, which becomes the other strap.
    if (watch > 0) {
        box(c, 0, between(y, -.97f, watch), y, foot, half, below);
        line(c, r * .9f, y, r + .075f * watch, y, .12f, STEEL);
    }
    box(c, 0, y + .3f, .97f, half, foot, below);
    if (watch < 1) {
        const float k = 1 - watch;
        box(c, 0, .16f, .9f, .27f * k, .22f * k, WOOD);
        box(c, 0, .16f, .85f, .225f * k, .18f * k, INSIDE);
        const float x = -std::sin(swing) * 1.f, up = std::cos(swing);
        line(c, 0, y, x * k, y + .98f * up, .022f * k, BRASS);
        disc(c, x * k, y + .98f * up, .095f * k, BRASS_DARK);
        disc(c, x * k, y + .98f * up, .075f * k, BRASS);
    } else {
        for (int i = 0; i < 4; i++) disc(c, 0, .6f + i * .09f, .016f, GROUND);
    }

    // The case.
    disc(c, 0, y, r, wood, watch);
    disc(c, 0, y, r * .9f, mix(WOOD_DARK, INK, watch), watch);

    if (open > 0) {   // the gears, behind the door
        disc(c, 0, y, .45f, INSIDE);
        const float whole = std::floor(ticks), beat = f.calm ? 0 : whole + ease(0, .35f, ticks - whole);
        const float a = beat * TAU / 28;
        const int n[4] = {28, 14, 20, 10};
        auto reach = [&](int i, int j) { return (n[i] + n[j]) * TOOTH / 2; };
        const float w1 = -.55f, w2 = 1.1f, w3 = -2.3f;
        const Point p0{-.04f, y - .07f};
        const Point p1{p0.x + std::cos(w1) * reach(0, 1), p0.y + std::sin(w1) * reach(0, 1)};
        const Point p2{p0.x + std::cos(w2) * reach(0, 2), p0.y + std::sin(w2) * reach(0, 2)};
        const Point p3{p0.x + std::cos(w3) * reach(0, 3), p0.y + std::sin(w3) * reach(0, 3)};
        gear(c, p2.x, p2.y, n[2], meshed(a, n[0], n[2], w2), BRASS_DARK, INSIDE);
        gear(c, p0.x, p0.y, n[0], a, BRASS, INSIDE);
        gear(c, p1.x, p1.y, n[1], meshed(a, n[0], n[1], w1), STEEL, INSIDE);
        gear(c, p3.x, p3.y, n[3], meshed(a, n[0], n[3], w3), PAPER, INSIDE);
    }

    // The dial is the door. It turns on its left side.
    door = std::cos(open * 1.95f);
    const float ring = between(.48f, .425f, watch), face = ring - .035f;
    disc(c, 0, y, ring, mix(BRASS, PAPER, watch));
    if (door < 0) {
        disc(c, 0, y, face, BRASS_DARK);
    } else {
        disc(c, 0, y, face, PAPER);
        for (int i = 0; i < 60; i++) {
            const bool hour = i % 5 == 0, big = i % 15 == 0;
            const float a = TAU * i / 60, x = std::sin(a), up = -std::cos(a);
            const float inner = face * (big ? .72f : hour ? .8f : .9f);
            line(c, x * inner, y + up * inner, x * face * .94f, y + up * face * .94f, big ? .036f : hour ? .02f : .007f, INK);
        }
        hands(c, y, face, watch, f.calm);
    }
    door = 1;

    // The corners of a camera, for the photo.
    if (photo > 0) {
        const float x = between(1.25f, .78f, photo), top = between(1.35f, 1.07f, photo), len = .2f;
        Color ink = RED;
        ink.a = uint8_t(255 * photo);
        for (int i = 0; i < 4; i++) {
            const float sx = i % 2 ? 1.f : -1.f, sy = i / 2 ? 1.f : -1.f;
            line(c, sx * x, sy * top, sx * (x - len), sy * top, .03f, ink);
            line(c, sx * x, sy * (top + .015f), sx * x, sy * (top - len), .03f, ink);
        }
    }
}

// ------------------------------------------------------------------ the page

int main(int argc, char** argv) {
    Site s;
    s.title = "Nila Clocks: clock and watch repair in Kochi";
    s.description = "A two-person workshop in Kochi that repairs old wall clocks and wrist watches. Send a photo on WhatsApp and get a price the same day.";
    s.ground = GROUND;
    s.ink = INK;
    s.accent = RED;
    s.draw = draw;

    s.section("start")
        .title("We repair old clocks and watches.")
        .text("Nila Clocks is a two-person workshop in Kochi.")
        .link("Send a photo on WhatsApp", WHATSAPP);

    s.section("price")
        .title("Send a photo. Get a price the same day.")
        .text("Send it on WhatsApp to " + NUMBER + ".")
        .link("Open WhatsApp", WHATSAPP);

    s.section("repair")
        .title("A repair takes about one week.")
        .text("Wind this old clock and its gears turn.")
        .button("Wind the clock", [] {
            wound = true;
            set_text("state", "The clock is running.");
        })
        .text("The clock is stopped.", "state");

    s.section("contact")
        .title("Has yours stopped? Show us.")
        .text("WhatsApp " + NUMBER + " with a photo of your wall clock or wrist watch.")
        .link("Send a photo on WhatsApp", WHATSAPP);

    return s.run(argc, argv);
}
