---
name: build-a-website
description: Build a one-page website in Blood or C++ with this kit, with real HTML words and a live picture that reacts to scroll, pointer and buttons. Use when someone asks for a website, a landing page or a portfolio in Blood or C++, or wants to change a site made with blood-cpp-website-kit.
---

# Build a website in Blood or C++

Read `AGENTS.md` in the repo first. It has the commands and the rules.

## 1. Know what the site is for

You need four things: who it is for, what it offers, the one action a visitor should take, and the facts. Take them from what the person said. Ask only for what you cannot work out, in one message. Never invent facts, prices, reviews or numbers. If a fact is missing, leave it out and say so. If a phone number or address is only a placeholder, tell the person where to change it.

## 2. Write the words

Three to six sections. Each has a short title (under 8 words), one or two short sentences, and at most one button. Say what the thing is in the first title. Use the visitor's words.

## 3. Choose one idea for the picture

One idea for the whole site, that belongs to this subject. A bicycle shop could have a wheel that turns as you scroll. Then decide what it does in each section, and what the pointer or a button changes.

Do not reuse the dots of the example unless the person asks for them. Do not add things that only fill space. Pick three colours for the page: ground, ink and one accent. The picture may use more if the subject needs them. The ink must be easy to read on the ground, and the ground must be easy to read on the accent, because that is the text of the buttons.

## 4. Build it

Replace the content of `site.cpp` or `site.blood`. Keep the shape of the file: state, drawing, then the page.

### C++

| You want | Write |
|---|---|
| Title, colours, language | `s.title`, `s.description`, `s.ground`, `s.ink`, `s.accent`, `s.lang` |
| A section | `s.section("id").title("...").text("...")` |
| A link that looks like a button | `.link("Book a time", "https://...")` |
| A button that runs C++ | `.button("Ring", [] { ring = true; })` |
| A text box | `.input("Your name", 20, [](std::string t) { name = t; })` |
| A line that C++ changes | `.text("0 rings", "count")`, later `set_text("count", "1 ring")` |
| Your own HTML, or an image | `.raw("<img src='shop.jpg' alt='The shop' width='600' height='400'>")` |
| Your own CSS, or tags in the head | `s.css = "..."`, `s.head = "..."` |
| Draw | `c.clear(color)` first, then `c.circle(x, y, radius, color)`, `c.line(x1, y1, x2, y2, wide, color)`, `c.square(x, y, half, color)`, `c.tri(x1, y1, x2, y2, x3, y3, color)` |
| A colour | `Color{r, g, b}` or `Color{r, g, b, a}`, from 0 to 255. `mix(a, b, 0.5f)` is halfway |
| The rest of SDL2 | `c.flush()`, then use `c.sdl` |

`s.draw` must be set, and `main` must end with `return s.run(argc, argv);`.

### Blood

| You want | Write |
|---|---|
| A section | `p.section("id", "Title")`, then `p.text("...")` |
| A link that looks like a button | `p.link("Book a time", "https://...")` |
| A button | `p.button("ring", "Ring")`, and handle `"ring"` in `on_click` |
| A text box | `p.input("name", "Your name", 20)`, and handle `"name"` in `on_type` |
| A line that Blood changes | `p.live_text("count", "0 rings")`, later `texts.set("count", "1 ring")` |
| Title and colours | the fields of `kit.Page { title, description, ground, ink, accent }` |
| Your own HTML or CSS | `p.raw("...")`, `p.css = "..."` |
| Draw | `c.circle(x, y, radius, color)`, `c.line((x1, y1), (x2, y2), wide, color)`, `c.square(x, y, half, color)`, `c.tri((x1, y1), (x2, y2), (x3, y3), color)`. The kit clears to `ground` for you |
| A colour | `kit.rgb(200.0, 60.0, 20.0)`, from 0 to 255. `kit.mix(a, b, 0.5)` is halfway |

All state lives in `State`. If you have no button or text box, leave `on_click` or `on_type` empty: `pub fn on_type(mut _s: State, _id: str, _text: str) {}`. `letters.blood` is only for the dot words of the example. `main.blood` needs these six in `site.blood`: `State`, `start`, `draw`, `on_click`, `on_type` and `page`. Blood is new and changes often, so do not write it from memory: copy the style of `site.blood`, go into the `blood` folder, run `blood check` after each edit, and use `blood guide language` and `blood map --sig 'std.f32.*'`. Give whole numbers a type: `let n: u64 = 28`.

### In both languages

| In the frame | Meaning |
|---|---|
| `f.cx`, `f.cy`, `f.room` | The free space. Its middle, and how far you can go to each side without touching the words |
| `f.scroll` | 0 = first section, 1 = second, 1.5 = halfway from the second to the third |
| `f.t`, `f.dt` | Seconds since the start, seconds since the last frame |
| `f.px`, `f.py` | The pointer, in the same pixels as `f.w` and `f.h`. -1 when there is none |
| `f.calm` | The visitor asked for less motion. Draw the final state |
| `f.tall()` | The screen is higher than it is wide |

Later shapes are on top. Words do not go in the picture, they go in the page. Your CSS comes after the kit's: use `var(--ground)`, `var(--ink)`, `var(--accent)`. An email button is a normal link: `mailto:...`. Use `\u00a0` for the spaces inside a phone number, so that it stays on one line.

## 5. Check it

```sh
npm install --prefix check       # once
./cpp/build.sh && node check/check.mjs cpp/dist
./blood/build.sh && node check/check.mjs blood/dist      # for Blood
```

Fix every FAIL and look at every LOOK. Then open the pictures in `check/shots` and ask:

- Does the picture sit on top of any words, or look cut off?
- In the `no-graphics-...` pictures: does the page still make sense without the moving picture?
- Would a stranger know in 5 seconds what this is and what to do?
- Does the picture belong to this subject, or could it be on any site?

If an answer is bad, change it and check again.

## 6. Put it online

`docs/put-it-online.md` has the steps. Ask the person before you make anything public.
