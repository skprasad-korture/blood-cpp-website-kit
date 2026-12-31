# C++ website kit

**Write a website in C++. Or in Blood.** One file makes the words, the buttons and the live picture. The result is a folder of static files that any host can serve.

![The example site: words on the left, 3,000 moving dots on the right](docs/example.png)

| | Example site | Source |
|---|---|---|
| C++ | [open it](https://cpp-website-kit.amplify.app) | [`cpp/site.cpp`](cpp/site.cpp) |
| Blood | [open it](https://blood-website-kit.amplify.app) | [`blood/site.blood`](blood/site.blood) |

> [!NOTE]
> This is a new kit for one-page sites with a live picture: a launch page, a portfolio, a game page. It is not for a blog with 200 posts, and it is not faster than plain HTML. Please do not rewrite your bank in it.

Made by S K Prasad. The website of the game [The Spark](https://the-spark.amplify.app) runs C++ behind the words too.

## Start with your coding agent

Paste this into your agent:

```text
Clone https://github.com/skprasad-korture/cpp-website-kit and read AGENTS.md.
Then build me a website in C++ about: <say what it is about>.
```

Change "in C++" to "in Blood" if you like. The repo has the rules, a [skill](skills/build-a-website/SKILL.md) and a [check tool](check/check.mjs), so the agent can see its own mistakes before you do.

## Made by an agent from one sentence

We gave a fresh coding agent only this repo and one short request. It wrote these two sites. The clock shop and the supper club are invented.

| "Nila Clocks, a two-person workshop in Kochi that repairs old wall clocks" | "Tide Table, a free evening where 12 strangers cook one fish curry" |
|---|---|
| ![A wall clock whose door opens on moving gears](examples/clock-repair/picture.png) | ![A red curry pot with 12 bowls around it](examples/supper-club/picture.png) |
| C++, [the file](examples/clock-repair/site.cpp) | Blood, [the file](examples/supper-club/site.blood) |

Those agents also told us what was wrong with the kit. We repaired it, and that is the version you have. In the two files we then changed only the lines that place the picture, and one link.

## Start by hand

You need [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), the C++ compiler for the browser:

```sh
git clone https://github.com/emscripten-core/emsdk && ./emsdk/emsdk install latest && ./emsdk/emsdk activate latest
. ./emsdk/emsdk_env.sh

git clone https://github.com/skprasad-korture/cpp-website-kit && cd cpp-website-kit
./cpp/build.sh
python3 -m http.server -d cpp/dist 8000      # open http://localhost:8000
```

For Blood you need [Blood](https://github.com/anomalyco/blood) 0.0.28, `clang` and `wasm-ld` (the `lld` package). Then run `./blood/build.sh`.

## What you write

```cpp
#include "kit.h"
using namespace kit;

static float jump = 0;

int main(int argc, char** argv) {
    Site s;
    s.title = "Ravi fixes bicycles";
    s.description = "Bicycle repair in Kochi. Same day.";
    s.draw = [](Canvas& c, const Frame& f) {            // 60 times a second
        c.clear({255, 255, 255});
        jump -= jump * 3 * f.dt;                        // the ball falls back
        c.circle(f.cx, f.cy - jump * f.room, f.room * 0.4f, {200, 60, 20});
    };
    s.section("start")
        .title("Your bicycle, fixed today.")
        .text("Bring it before 11. Ride it home at 6.")
        .button("Ring the bell", [] { jump = 0.6f; });  // this runs C++
    return s.run(argc, argv);
}
```

The words become normal HTML. The button calls your C++ function. `f.scroll` tells your picture which section the visitor is in.

To work on the picture without a browser, open it in a window. You need SDL2 on your computer:

```sh
c++ -std=c++17 -O2 cpp/site.cpp $(sdl2-config --cflags --libs) -o window && ./window
```

## How it works

```mermaid
flowchart LR
    A[site.cpp] -->|compile 1: a small program| B[index.html<br>all the words]
    A -->|compile 2: WebAssembly| C[site.wasm<br>the live picture]
    B --> D[dist folder]
    C --> D
    D --> E[any static host]
```

The same file is compiled twice. The first program prints the page and is thrown away. The second one draws. So the words are there before the picture loads, without JavaScript, for search engines and for screen readers. [How it was done, and what went wrong on the way](docs/how-it-was-done.md) has the full story.

## What is in the box

| | |
|---|---|
| `cpp/kit.h` | The whole C++ kit in one header. It is in your folder, so change it when you want. |
| `cpp/site.cpp` | The example site. Start here. |
| `blood/` | The same kit and the same site in Blood. |
| `AGENTS.md`, `skills/` | The rules and the steps for a coding agent. |
| `check/` | Opens your site in Chrome and uses it with a real wheel, a finger and keys. |
| `examples/` | Two sites made by an agent. To try one, copy it over `cpp/site.cpp` or `blood/site.blood`. |
| `docs/` | How it was done, and how to put your site online. |

## C++ or Blood?

| The example site | C++ | Blood |
|---|---|---|
| Lines you write | 174 | 222 |
| WebAssembly after gzip | 177 KB | 23 KB |
| JavaScript after gzip | 37 KB | 3 KB |
| What it stands on | SDL2, a library that many games use | Nothing. The kit talks to WebGL itself |
| Will it still build in a year? | Very likely | Blood is early pre-alpha and changes often |

The C++ site is larger because SDL2 comes with it. In return you get what SDL2 can draw.

## Limits

- One page per site. For more pages, build more folders.
- The picture is made of triangles that you draw. There are circles, lines and squares, but no 3D model loader and no text in the picture.
- Tested in Chrome, at laptop and phone sizes, and live on AWS Amplify: 53 of 53 checks passed on each site. There we also opened both sites in Playwright's WebKit, the engine that Safari uses. We also tried both sites by hand on one phone and one laptop. The check tool also plays the browser bars that come and go, and a phone that turns. Not tested yet: Safari itself and Firefox.
- In a browser with no JavaScript, the words stay but the buttons and text boxes that call your code are hidden.
- In a browser with its graphics turned off, there is no moving picture. The words, buttons, links and text boxes work, and a small note tells the visitor how to turn the graphics on. The same note comes if the graphics stop in the middle of a visit.
- The words of the kit's page are in English. Change `lang` in C++, or `kit.blood` in Blood. The words of the note are `note`, `note_chrome`, `note_other` and `note_close`.

## Questions and changes

One person looks after this kit, with coding agents. Open an issue if something breaks: say which browser, and paste what `check/` printed. Small repairs are welcome. For a big change, ask first. `kit.h` is in your folder, so you never have to wait for us.

## Licence

MIT. The C++ build puts [SDL2](https://github.com/libsdl-org/SDL) (zlib licence) and parts of [Emscripten](https://github.com/emscripten-core/emscripten) (MIT) in your site. Both let you use them in anything, also for money.
