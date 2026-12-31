// The example site. The words, the buttons and the moving dots all come from this file.
// Change it, run ./build.sh, and put the dist folder online.
#include "kit.h"
#include "letters.h"

using namespace kit;

struct Point { float x = 0, y = 0, size = 0, shade = 1; };   // shade 0 = as faint as the background
struct Dot { float x = 0, y = 0, vx = 0, vy = 0, luck = 0; };

static const int DOTS = 3000;
static const Color GROUND{232, 238, 242}, INK{16, 38, 62}, HOT{196, 52, 16};

static std::vector<Dot> dots(DOTS);
static float now = 0, wave_start = -10;
static int waves = 0;

// ------------------------------------------------------------------ shapes
// Every shape answers one question: where does dot number i go? The answer is
// in a square from -1 to 1. The site moves from shape to shape as you scroll.

struct Word {
    int columns = 1;
    std::vector<int> cells;   // the squares of the 5 x 7 letters that are on
    Word(const std::string& s) : columns(int(s.size()) * 6 - 1) {
        for (int c = 0; c < int(s.size()); c++)
            for (int y = 0; y < 7; y++)
                for (int x = 0; x < 5; x++)
                    if (letter_dot(s[c], x, y)) cells.push_back(y * columns + c * 6 + x);
    }
};

static Point word(const Word& w, int i) {
    const int n = int(w.cells.size()), k = int(int64_t(i) * n / DOTS);
    const int side = std::max(1, int(std::sqrt(float(DOTS) / n)));   // each square is side x side dots
    const int j = (i - int(int64_t(k) * DOTS / n)) % (side * side);
    const float cell = 2.f / std::max(w.columns, 9), step = cell / side;
    return {(w.cells[k] % w.columns - w.columns / 2.f) * cell + (j % side + .5f) * step,
            (w.cells[k] / w.columns - 3.5f) * cell + (j / side + .5f) * step, step * .36f, 1};
}

static Point ball(int i) {
    const float up = 1 - 2 * (i + .5f) / DOTS, r = std::sqrt(1 - up * up);
    const float a = i * 2.39996f + now * .35f, tilt = .4f;
    const float x = r * std::cos(a), z = r * std::sin(a);
    const float y2 = up * std::cos(tilt) - z * std::sin(tilt), z2 = up * std::sin(tilt) + z * std::cos(tilt);
    return {x * .85f, y2 * .85f, .009f + .005f * z2, .55f + .45f * z2};
}

static Point water(int i) {
    const int side = int(std::sqrt(float(DOTS)));
    const float x = (i % side + .5f) / side * 2 - 1, z = float(i / side % side) / side * 2 - 1;
    const float far = std::sqrt(x * x + z * z), age = now - wave_start;
    float lift = .03f * std::sin(x * 5 + now) + .03f * std::cos(z * 6 + now * .8f);
    const float ring = far - age * .9f;                       // one ring runs out from the middle
    lift += .42f * std::exp(-ring * ring * 40) * std::exp(-age * .7f);
    const float depth = 1 / (1.9f - z * .7f);
    return {x * depth * 1.25f, .1f + z * depth * .55f - lift * depth * 1.4f, .013f * depth, .35f + .5f * depth};
}

static const Word CPP("C++"), HTML("HTML"), YOURS("YOURS");
static Word typed("HELLO");

static Point shape(int section, int i) {
    switch (section) {
        case 0: return word(CPP, i);
        case 1: return ball(i);
        case 2: return water(i);
        case 3: return word(typed, i);
        case 4: return word(HTML, i);
        default: return word(YOURS, i);
    }
}

// ------------------------------------------------------------------ the picture

static void draw(Canvas& c, const Frame& f) {
    now = f.calm ? 0 : f.t;
    const float size = f.room, cx = f.cx, cy = f.cy;   // the free space that the words leave
    const int from = int(f.scroll);
    const float part = f.scroll - from;

    c.clear(GROUND);
    for (int i = 0; i < DOTS; i++) {
        Dot& d = dots[i];
        if (d.luck == 0) d.luck = .001f + float((i * 7919) % 1000) / 1000;
        Point p = shape(from, i);
        // Each dot leaves at its own moment, so they go as a flock and not as a block.
        float go = std::clamp(part * 1.8f - d.luck * .8f, 0.f, 1.f);
        go = go * go * (3 - 2 * go);
        if (go > 0) {
            const Point q = shape(from + 1, i);
            p = {p.x + (q.x - p.x) * go, p.y + (q.y - p.y) * go, p.size + (q.size - p.size) * go,
                 p.shade + (q.shade - p.shade) * go};
        }
        const float tx = cx + p.x * size, ty = cy + p.y * size;
        if (f.calm || f.t == 0) {
            d.x = tx; d.y = ty; d.vx = d.vy = 0;
        } else {
            // A spring pulls the dot to its place. The pointer pushes it away.
            const float pull = 60 + 90 * d.luck;
            float ax = (tx - d.x) * pull - d.vx * 13, ay = (ty - d.y) * pull - d.vy * 13;
            if (f.px >= 0) {
                const float dx = d.x - f.px, dy = d.y - f.py, near = size * .3f;
                const float far2 = dx * dx + dy * dy;
                if (far2 < near * near && far2 > 1) {
                    const float far = std::sqrt(far2), push = (1 - far / near) * size * 45 / far;
                    ax += dx * push; ay += dy * push;
                }
            }
            d.vx += ax * f.dt; d.vy += ay * f.dt;
            d.x += d.vx * f.dt; d.y += d.vy * f.dt;
        }
        const float speed = std::sqrt(d.vx * d.vx + d.vy * d.vy) / size;
        c.square(d.x, d.y, std::max(p.size * size, .7f), mix(GROUND, mix(INK, HOT, speed * .9f), p.shade));
    }
}

// ------------------------------------------------------------------ the page

int main(int argc, char** argv) {
    Site s;
    s.title = "A website written in C++";
    s.description = "An open source kit to build a website in C++. The words, the buttons and the picture come from one C++ file.";
    s.ground = GROUND;
    s.ink = INK;
    s.accent = HOT;
    s.draw = draw;

    s.section("start")
        .title("This website is written in C++.")
        .text("The words, the buttons and the moving dots all come from one C++ file. You can take the kit and write yours.")
        .link("Get the kit", "https://github.com/skprasad-korture/blood-cpp-website-kit");

    s.section("scroll")
        .title("You scroll. C++ moves the dots.")
        .text("The browser does the scrolling. C++ reads the position and decides where each of the 3,000 dots goes.");

    s.section("button")
        .title("This button calls a C++ function.")
        .text("The function makes the wave. It also changes the line below.")
        .button("Make a wave", [] {
            wave_start = now;
            waves++;
            set_text("count", "Waves so far: " + std::to_string(waves));
        })
        .text("Waves so far: 0", "count");

    s.section("type")
        .title("Type a word. C++ writes it in dots.")
        .input("Your word", 8, [](std::string s) {
            std::string clean;
            for (char c : s) {
                if (c >= 'a' && c <= 'z') c = char(c - 32);
                if (has_letter(c) || c == ' ') clean += c;
            }
            typed = Word(clean.find_first_not_of(' ') == std::string::npos ? "HELLO" : clean);
        })
        .text("Letters A to Z, numbers and the plus sign.");

    s.section("words")
        .title("The words are normal HTML.")
        .text("The same C++ file is compiled twice. One program writes this page. The other draws the dots. "
              "So search engines and screen readers get the words, and the page can be read without JavaScript.");

    s.section("yours")
        .title("Make yours.")
        .code("git clone https://github.com/skprasad-korture/blood-cpp-website-kit\ncd blood-cpp-website-kit\n./cpp/build.sh")
        .text("Change site.cpp and build again. Any static host can serve the dist folder.")
        // The credit of the example site. Put your own here.
        .raw(R"(<p style="font-size:.85em">Made by S K Prasad. The website of the game <a href="https://the-spark.amplify.app">The Spark</a> runs C++ too.</p>)");

    return s.run(argc, argv);
}
