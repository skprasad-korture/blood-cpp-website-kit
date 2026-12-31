// The C++ website kit. One header.
//
// You write site.cpp. It is compiled twice:
//   1. with -DKIT_PAGE it is a small program that prints index.html
//   2. without it, it is the live picture (WebAssembly in the browser, or a desktop window)
//
// MIT licence. See LICENSE.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

namespace kit {

struct Color { uint8_t r = 0, g = 0, b = 0, a = 255; };

inline Color mix(Color a, Color b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    auto m = [t](uint8_t x, uint8_t y) { return uint8_t(x + (y - x) * t); };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)};
}

// ---------------------------------------------------------------- the picture

// What your draw function gets, 60 times a second. All sizes are in real screen pixels.
struct Frame {
    float w = 0, h = 0;        // size of the picture
    float cx = 0, cy = 0;      // the middle of the free space beside or above the words
    float room = 0;            // from that middle you can go this far to each side without touching the words
    float t = 0, dt = 0;       // seconds since the start, seconds since the last frame
    float scroll = 0;          // 0 = first section, 1 = second section, 1.5 = halfway to the third
    float px = -1, py = -1;    // mouse or finger, -1 when there is none
    bool calm = false;         // the visitor asked for less motion: do not animate
    bool tall() const { return h > w; }
};

// Collects triangles and sends them to the graphics chip in one go. What you draw later is on top.
class Canvas {
public:
    SDL_Renderer* sdl = nullptr;   // everything else SDL2 can draw. Call flush() before you use it. Empty when the browser cannot draw.

    void clear(Color c) {
        if (!sdl) return;
        SDL_SetRenderDrawColor(sdl, c.r, c.g, c.b, 255);
        SDL_RenderClear(sdl);
    }
    void tri(float x1, float y1, float x2, float y2, float x3, float y3, Color c) {
        SDL_Color k{c.r, c.g, c.b, c.a};
        v_.push_back({{x1, y1}, k, {0, 0}});
        v_.push_back({{x2, y2}, k, {0, 0}});
        v_.push_back({{x3, y3}, k, {0, 0}});
        if (v_.size() > 60000) flush();
    }
    void square(float x, float y, float half, Color c) {
        tri(x - half, y - half, x + half, y - half, x + half, y + half, c);
        tri(x - half, y - half, x + half, y + half, x - half, y + half, c);
    }
    void circle(float x, float y, float r, Color c) {
        const int n = std::clamp(int(r * 0.6f) + 12, 12, 160);
        float px = x + r, py = y;
        for (int i = 1; i <= n; i++) {
            const float a = 6.2831853f * i / n, qx = x + r * std::cos(a), qy = y + r * std::sin(a);
            tri(x, y, px, py, qx, qy, c);
            px = qx; py = qy;
        }
    }
    void line(float x1, float y1, float x2, float y2, float wide, Color c) {
        const float dx = x2 - x1, dy = y2 - y1, len = std::max(std::sqrt(dx * dx + dy * dy), 1e-4f);
        const float nx = -dy / len * wide / 2, ny = dx / len * wide / 2;
        tri(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, c);
        tri(x1 + nx, y1 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, c);
    }
    void flush() {
        if (sdl && !v_.empty()) SDL_RenderGeometry(sdl, nullptr, v_.data(), int(v_.size()), nullptr, 0);
        v_.clear();
    }
private:
    std::vector<SDL_Vertex> v_;
};

// ------------------------------------------------------------------- the page

inline std::string escape(const std::string& s) {
    std::string o;
    for (char c : s) switch (c) {
        case '&': o += "&amp;"; break;
        case '<': o += "&lt;"; break;
        case '>': o += "&gt;"; break;
        case '"': o += "&quot;"; break;
        default: o += c;
    }
    return o;
}

// Change the text of an element from C++. The element is made with Section::text(..., id).
void set_text(const std::string& id, const std::string& text);

struct Section {
    std::string id, html;
    std::vector<std::function<void()>>* clicks = nullptr;
    std::vector<std::function<void(std::string)>>* inputs = nullptr;

    Section& title(const std::string& s) {
        html += (first ? "<h1>" + escape(s) + "</h1>" : "<h2>" + escape(s) + "</h2>");
        return *this;
    }
    Section& text(const std::string& s, const std::string& elementId = "") {
        html += elementId.empty() ? "<p>" : "<p id=\"" + escape(elementId) + "\" aria-live=\"polite\">";
        html += escape(s) + "</p>";
        return *this;
    }
    Section& code(const std::string& s) { html += "<pre><code>" + escape(s) + "</code></pre>"; return *this; }
    Section& link(const std::string& s, const std::string& url) {
        html += "<a class=\"button\" href=\"" + escape(url) + "\">" + escape(s) + "</a>";
        return *this;
    }
    // A button that calls a C++ function.
    Section& button(const std::string& s, std::function<void()> f) {
        html += "<button data-click=\"" + std::to_string(clicks->size()) + "\">" + escape(s) + "</button>";
        clicks->push_back(std::move(f));
        return *this;
    }
    // A text box. The C++ function gets the text after every key press.
    Section& input(const std::string& label, int maxLength, std::function<void(std::string)> f) {
        html += "<label data-live>" + escape(label) + "<input data-input=\"" + std::to_string(inputs->size()) +
                "\" maxlength=\"" + std::to_string(maxLength) +
                "\" autocomplete=\"off\" autocapitalize=\"characters\" spellcheck=\"false\"></label>";
        inputs->push_back(std::move(f));
        return *this;
    }
    // Any HTML you like. It is not escaped.
    Section& raw(const std::string& s) { html += s; return *this; }
    bool first = false;
};

struct Site {
    std::string title, description, lang = "en", head, css;
    Color ground{255, 255, 255}, ink{20, 20, 20}, accent{0, 90, 200};
    std::function<void(Canvas&, const Frame&)> draw;

    // A visitor whose browser cannot draw sees this note. Everything else on the page still works.
    std::string note = "The moving picture is off, because this browser's graphics are turned off or missing.";
    std::string note_chrome = "Type chrome://settings/system in the address bar. Check that \"Use graphics acceleration when available\" is on. Then quit the browser and open it again.";   // Chrome, Edge and others like them, on a computer
    std::string note_other = "To turn them on: look for \"hardware acceleration\" in the browser settings, or try a different browser.";
    std::string note_close = "Close";

    // The reference stays good only until the next call to section().
    Section& section(const std::string& id) {
        sections_.push_back({id, "", &clicks_, &inputs_, sections_.empty()});
        return sections_.back();
    }

    int run(int argc, char** argv);
    void click(int i) { if (i >= 0 && i < int(clicks_.size())) clicks_[i](); }
    void typed(int i, const char* s) { if (i >= 0 && i < int(inputs_.size())) inputs_[i](s); }
    int count() const { return int(sections_.size()); }

private:
    std::vector<Section> sections_;
    std::vector<std::function<void()>> clicks_;
    std::vector<std::function<void(std::string)>> inputs_;
    std::string page(const std::string& version) const;
};

#ifdef KIT_PAGE   // ------------------------------------------- 1. print index.html

inline void set_text(const std::string&, const std::string&) {}

inline std::string Site::page(const std::string& version) const {
    auto rgb = [](Color c) {
        char b[8];
        snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b);
        return std::string(b);
    };
    const std::string v = version.empty() ? "" : "?v=" + version;
    std::string o = "<!doctype html>\n<html lang=\"" + escape(lang) + "\">\n<head>\n<meta charset=\"utf-8\">\n"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1,viewport-fit=cover\">\n"
        "<title>" + escape(title) + "</title>\n<meta name=\"description\" content=\"" + escape(description) + "\">\n"
        "<meta name=\"theme-color\" content=\"" + rgb(ground) + "\">\n"
        "<link rel=\"icon\" href=\"data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1 1'>"
        "<path fill='%23" + rgb(accent).substr(1) + "' d='M0 0h1v1H0z'/></svg>\">\n" + head +
        "<style>\n:root{--ground:" + rgb(ground) + ";--ink:" + rgb(ink) + ";--accent:" + rgb(accent) + "}\n";
    o += R"CSS(*{box-sizing:border-box}
html{background:var(--ground);color:var(--ink);font:400 clamp(17px,1.05rem + .3vw,22px)/1.5 system-ui,sans-serif;-webkit-text-size-adjust:100%}
body{margin:0}
/* The picture is as tall as the screen with the browser bars hidden, so the bars never stretch it. */
#canvas{position:fixed!important;left:0;top:0;width:100%!important;height:100lvh!important;pointer-events:none}
main{position:relative}
section{min-height:100vh;min-height:100svh;display:flex;flex-direction:column;justify-content:center;align-items:flex-start;gap:1.1rem;padding:2rem max(6vw,20px);padding-left:max(6vw,20px,env(safe-area-inset-left) + 12px);width:min(100%,52vw)}
@media (max-aspect-ratio:1/1){section{width:100%;justify-content:flex-end;padding-bottom:max(9svh,48px)}}
h1,h2{margin:0;font-weight:800;line-height:1;letter-spacing:-.035em;text-wrap:balance;font-size:clamp(2.5rem,1.3rem + 4.6vw,6rem)}
h2{font-size:clamp(2.1rem,1.2rem + 3.4vw,4.4rem)}
@media (max-height:500px){h1,h2{font-size:clamp(1.6rem,8.5vh,2.5rem)}section{gap:.6rem;padding-top:1rem;padding-bottom:1rem}p,pre{font-size:.88em}pre{padding:.6rem}}
p{margin:0;max-width:34em;text-wrap:pretty}
a{color:inherit}
.button,button{display:inline-flex;align-items:center;min-height:48px;padding:.6rem 1.2rem;border:0;background:var(--accent);color:var(--ground);font:inherit;font-weight:700;text-decoration:none;cursor:pointer;touch-action:manipulation;-webkit-tap-highlight-color:transparent}
:is(.button,button):active{background:var(--ink)}
label{display:grid;gap:.4rem;font-weight:700}
input{min-height:52px;width:min(100%,15em);padding:.4rem .8rem;border:2px solid var(--ink);border-radius:0;background:var(--ground);color:var(--ink);font:inherit}
pre{margin:0;max-width:100%;white-space:pre-wrap;overflow-wrap:anywhere;padding:1rem;background:var(--ink);color:var(--ground);font-size:.85em}
:focus-visible{outline:3px solid var(--ink);outline-offset:3px}
/* The note for a browser that cannot draw. It stands where the picture would be. */
#kit-note{position:fixed;z-index:1;left:calc(52vw + 1rem);right:max(4vw,16px);top:50%;transform:translateY(-50%);max-width:26em;margin:auto;padding:1rem 1.2rem;background:var(--ground);border:2px solid var(--ink);font-size:.9em;line-height:1.4}
#kit-note[hidden],#kit-note [hidden]{display:none}
#kit-note p{margin:0 0 .6rem}
#kit-note button{min-height:44px}
@media (max-aspect-ratio:1/1){#kit-note{left:16px;right:16px;top:max(12px,env(safe-area-inset-top));transform:none;padding:.7rem .9rem;font-size:.8em}}
/* These need C++, so they stay hidden until C++ is running. */
html:not(.live) [data-click],html:not(.live) [data-live]{visibility:hidden}
)CSS";
    o += css + "</style>\n</head>\n<body>\n<canvas id=\"canvas\" aria-hidden=\"true\"></canvas>\n<main>\n";
    for (auto& s : sections_) o += "<section id=\"" + escape(s.id) + "\">" + s.html + "</section>\n";
    o += "</main>\n<aside id=\"kit-note\" role=\"status\" hidden><p>" + escape(note) + "</p><p data-chrome hidden>" + escape(note_chrome) +
         "</p><p data-other>" + escape(note_other) + "</p><button>" + escape(note_close) + "</button></aside>\n<script>var Module={canvas:document.getElementById('canvas'),"
         "locateFile:function(f){return f+'" + v + "'}}</script>\n<script src=\"site.js" + v +
         "\" async></script>\n</body>\n</html>\n";
    return o;
}

inline int Site::run(int argc, char** argv) {
    fputs(page(argc > 1 ? argv[1] : "").c_str(), stdout);
    return 0;
}

#else             // ------------------------------------------- 2. draw the live picture

inline Site* running = nullptr;
inline Canvas canvas;
inline Frame frame;
inline SDL_Window* window = nullptr;

inline void draw_one(double now) {
    static double start = now, last = now;
    frame.t = float(now - start);
    frame.dt = float(std::clamp(now - last, 0.0, 0.05));   // a long stop must not become a jump
    last = now;
    running->draw(canvas, frame);
    canvas.flush();
    if (canvas.sdl) SDL_RenderPresent(canvas.sdl);
}

inline bool open_renderer() {
    canvas.sdl = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (canvas.sdl) SDL_SetRenderDrawBlendMode(canvas.sdl, SDL_BLENDMODE_BLEND);
    return canvas.sdl;
}

inline bool open_window(int w, int h, Uint32 flags) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return false;
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);   // smooth edges
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
    window = SDL_CreateWindow(running->title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    return window && open_renderer();
}

#ifdef __EMSCRIPTEN__

EM_JS(void, kit_set_text, (const char* id, const char* text), {
    const e = document.getElementById(UTF8ToString(id));
    if (e) e.textContent = UTF8ToString(text);
});

// The browser owns the page. This is all the JavaScript between it and C++.
EM_JS(void, kit_listen, (int canDraw), {
    const k = Module.kit = {x: -1, y: -1, sections: [...document.querySelectorAll('main>section')], where() {
        const s = k.sections, y = scrollY;   // 1.5 = halfway between the second and the third section
        let i = 0;
        while (i < s.length - 1 && s[i + 1].offsetTop <= y) i++;
        return Math.max(0, Math.min(s.length - 1, i + (y - s[i].offsetTop) / (s[i].offsetHeight || 1)));
    }};
    // The free space: beside the words on a wide screen, above them on a tall one. The same in every section.
    k.space = () => {
        const c = Module.canvas, w = c.clientWidth, h = c.clientHeight, s = k.sections;
        if (w > h) {
            const words = Math.max(...s.map(e => e.offsetLeft + e.offsetWidth));
            return [(words + w) / 2, innerHeight / 2, Math.min((w - words) / 2 * .88, innerHeight * .42)];
        }
        const words = Math.min(...s.map(e => e.firstElementChild ? e.firstElementChild.offsetTop - e.offsetTop : h));
        return [w / 2, words * .5, Math.max(20, Math.min(w * .43, words * .45))];
    };
    const at = e => { k.x = e.clientX; k.y = e.clientY; };
    const away = () => { k.x = k.y = -1; };
    addEventListener('pointermove', at, {passive: true});
    addEventListener('pointerdown', at, {passive: true});
    addEventListener('pointerup', e => { if (e.pointerType !== 'mouse') away(); });
    addEventListener('pointercancel', away);
    document.documentElement.addEventListener('pointerleave', away);
    document.addEventListener('click', e => {
        const b = e.target.closest('[data-click]');
        if (b) _kit_click(+b.dataset.click);
    });
    document.addEventListener('input', e => {
        const i = e.target.dataset.input;
        if (i === undefined) return;
        const p = stringToNewUTF8(e.target.value);
        _kit_typed(+i, p);
        _free(p);
    });

    // One flick of the wheel, one swipe or one arrow key = one section. The page itself does the scrolling.
    // When a section is taller than the screen, all of this steps aside.
    const s = k.sections, here = k.where;
    const fits = () => s.every(e => e.offsetHeight <= innerHeight + 1);
    const typing = () => /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName);
    const still = matchMedia('(prefers-reduced-motion:reduce)');
    let home = Math.round(here()), lastWheel = -1e9, timer = 0, finger = false;
    const go = i => {
        home = Math.max(0, Math.min(s.length - 1, i));
        scrollTo({top: s[home].offsetTop, behavior: still.matches ? 'instant' : 'smooth'});
    };
    addEventListener('wheel', e => {
        if (e.ctrlKey || !e.deltaY || Math.abs(e.deltaX) > Math.abs(e.deltaY) || !fits()) return;
        e.preventDefault();
        if (e.timeStamp - lastWheel > 200) go(Math.round(here()) + Math.sign(e.deltaY));
        lastWheel = e.timeStamp;   // a trackpad keeps sending for a while: that is still the same flick
    }, {passive: false});
    const settle = () => {
        const moved = here() - home;
        if (finger || !fits() || Math.abs(moved) < .01) return;
        if (typing() && keyboard()) return;
        go(Math.abs(moved) < .08 ? home : moved > 0 ? Math.ceil(here() - .02) : Math.floor(here() + .02));
    };
    // An open phone keyboard makes the visible part smaller. Do not move the page then.
    const keyboard = () => window.visualViewport && visualViewport.height < innerHeight * .85;
    addEventListener('scroll', () => { clearTimeout(timer); timer = setTimeout(settle, 110); }, {passive: true});
    addEventListener('touchstart', () => { finger = true; }, {passive: true});
    for (const n of ['touchend', 'touchcancel']) addEventListener(n, e => {
        finger = e.touches.length > 0;
        clearTimeout(timer);
        timer = setTimeout(settle, 110);
    }, {passive: true});
    // Turn the phone, or change the window: stay in the same section. (Browser bars change only the height.)
    let wide = innerWidth;
    addEventListener('resize', () => {
        if (innerWidth !== wide) scrollTo({top: s[home].offsetTop, behavior: 'instant'});
        wide = innerWidth;
    });

    // The graphics can be off from the start, or stop in the middle of a visit. Then the note comes, and the rest goes on.
    const note = document.getElementById('kit-note');
    note.querySelector('button').addEventListener('click', () => { note.hidden = true; });
    const picture = on => {
        Module.canvas.style.visibility = on ? 'visible' : 'hidden';
        const chrome = /Chrome[/]/.test(navigator.userAgent) && !/Mobile|Android/.test(navigator.userAgent);
        note.querySelector('[data-chrome]').hidden = !chrome;
        note.querySelector('[data-other]').hidden = chrome;
        note.hidden = on;
    };
    if (!canDraw) picture(false);
    let wait = 0;
    Module.canvas.addEventListener('webglcontextlost', e => {
        e.preventDefault();   // ask the browser to give the graphics back
        _kit_graphics(0);
        wait = setTimeout(picture, 1500, false);   // often they are back at once
    });
    Module.canvas.addEventListener('webglcontextrestored', () => {
        clearTimeout(wait);
        picture(_kit_graphics(1));
    });

    document.documentElement.classList.add('live');
});

// Writes: width, height, screen density, scroll, pointer x, pointer y, less motion, the free space.
EM_JS(void, kit_look, (float* out), {
    const k = Module.kit, c = Module.canvas;
    HEAPF32.set([c.clientWidth, c.clientHeight, Math.min(devicePixelRatio || 1, 3), k.where(), k.x, k.y,
                 matchMedia('(prefers-reduced-motion:reduce)').matches ? 1 : 0, ...k.space()], out >> 2);
});

extern "C" {
EMSCRIPTEN_KEEPALIVE inline void kit_click(int i) { running->click(i); }
EMSCRIPTEN_KEEPALIVE inline void kit_typed(int i, const char* s) { running->typed(i, s); }
// The browser took the graphics away (0) or gives them back (1). Without them your draw function still runs,
// but nothing it draws is seen.
EMSCRIPTEN_KEEPALIVE inline int kit_graphics(int on) {
    if (canvas.sdl) SDL_DestroyRenderer(canvas.sdl);
    canvas.sdl = nullptr;
    frame.w = frame.h = 0;   // set the size again
    return on && window && open_renderer();
}
}

inline void set_text(const std::string& id, const std::string& text) { kit_set_text(id.c_str(), text.c_str()); }

inline void web_frame() {
    float in[10];
    kit_look(in);
    const float d = in[2], w = std::round(in[0] * d), h = std::round(in[1] * d);
    if (w < 1 || h < 1) return;
    if (window && (w != frame.w || h != frame.h)) SDL_SetWindowSize(window, int(w), int(h));
    frame.w = w;
    frame.h = h;
    frame.scroll = in[3];
    frame.px = in[4] < 0 ? -1 : in[4] * d;
    frame.py = in[5] < 0 ? -1 : in[5] * d;
    frame.calm = in[6] > 0;
    frame.cx = in[7] * d;
    frame.cy = in[8] * d;
    frame.room = in[9] * d;
    draw_one(emscripten_get_now() / 1000);
}

inline int Site::run(int, char**) {
    static Site keep = *this;   // main() ends, the site goes on
    running = &keep;
    // SDL normally takes every key press on the page. Then nobody can type in a text box.
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");
    // Not SDL_WINDOW_RESIZABLE: with it, SDL makes the picture small and blocky each time the browser bars of a phone
    // come or go. web_frame() sets the size.
    const bool can_draw = open_window(16, 16, 0);
    // SDL also listens for the wheel and for fingers on the canvas, and that disturbs normal scrolling.
    emscripten_set_wheel_callback("#canvas", nullptr, false, nullptr);
    emscripten_set_touchstart_callback("#canvas", nullptr, false, nullptr);
    emscripten_set_touchmove_callback("#canvas", nullptr, false, nullptr);
    emscripten_set_touchend_callback("#canvas", nullptr, false, nullptr);
    emscripten_set_touchcancel_callback("#canvas", nullptr, false, nullptr);
    kit_listen(can_draw);
    emscripten_set_main_loop(web_frame, 0, false);   // the browser stops this when the tab is hidden
    return 0;
}

#else   // a desktop window, for quick work on the picture. The words are not shown here.

inline void set_text(const std::string&, const std::string& text) { printf("%s\n", text.c_str()); }

inline int Site::run(int, char**) {
    running = this;
    if (!open_window(1280, 800, SDL_WINDOW_RESIZABLE)) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    float want = 0;
    for (bool on = true; on;) {
        for (SDL_Event e; SDL_PollEvent(&e);) {
            if (e.type == SDL_QUIT) on = false;
            if (e.type == SDL_MOUSEMOTION) { frame.px = float(e.motion.x); frame.py = float(e.motion.y); }
            if (e.type == SDL_MOUSEWHEEL) want -= e.wheel.y > 0 ? 1.f : -1.f;
            if (e.type == SDL_MOUSEBUTTONDOWN) click(0);
        }
        want = std::clamp(want, 0.f, float(count() - 1));
        frame.scroll += (want - frame.scroll) * 0.12f;
        int w, h;
        SDL_GetRendererOutputSize(canvas.sdl, &w, &h);
        frame.w = float(w);
        frame.h = float(h);
        frame.cx = frame.tall() ? w * .5f : w * .76f;
        frame.cy = frame.tall() ? h * .25f : h * .5f;
        frame.room = frame.tall() ? std::min(w * .43f, h * .2f) : std::min(w * .21f, h * .42f);
        draw_one(SDL_GetTicks64() / 1000.0);
    }
    return 0;
}

#endif
#endif

}  // namespace kit
