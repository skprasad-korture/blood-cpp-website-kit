---
name: build-a-website
description: Build a one-page website in C++ or Blood with this kit, with real HTML words and a live picture that reacts to scroll, pointer and buttons. Use when someone asks for a website, a landing page or a portfolio in C++ or Blood, or wants to change a site made with cpp-website-kit.
---

# Build a website in C++ or Blood

Read `AGENTS.md` in the repo first. It has the commands and the rules.

## 1. Know what the site is for

You need four things: who it is for, what it offers, the one action a visitor should take, and the facts. Take them from what the person said. Ask only for what you cannot work out, in one message. Never invent facts, prices, reviews or numbers. If a fact is missing, leave it out and say so.

## 2. Write the words

Three to six sections. Each has a short title (under 8 words), one or two short sentences, and at most one button. Say what the thing is in the first title. Use the visitor's words.

## 3. Choose one idea for the picture

One idea for the whole site, that belongs to this subject. A bicycle shop could have a wheel that turns as you scroll. Then decide what it does in each section, and what the pointer or a button changes.

Do not reuse the dots of the example unless the person asks for them. Do not add things that only fill space. Pick three colours: ground, ink and one accent. The ink must be easy to read on the ground, and the ground must be easy to read on the accent, because that is the text of the buttons.

## 4. Build it

Replace the content of `site.cpp` or `site.blood`. Keep the shape of the file: state, drawing, then the page.

### C++

| You want | Write |
|---|---|
| A section | `s.section("id").title("...").text("...")` |
| A link that looks like a button | `.link("Book a time", "https://...")` |
| A button that runs C++ | `.button("Ring", [] { ring = true; })` |
| A text box | `.input("Your name", 20, [](std::string t) { name = t; })` |
| A line that C++ changes | `.text("0 rings", "count")`, later `set_text("count", "1 ring")` |
| Your own HTML, or an image | `.raw("<img src='shop.jpg' alt='The shop' width='600' height='400'>")` |
| Your own CSS, or tags in the head | `s.css = "..."`, `s.head = "..."` |
| Draw | `c.clear(color)`, `c.square(x, y, half, color)`, `c.tri(x1, y1, x2, y2, x3, y3, color)`, `c.sdl` for the rest of SDL2 |
| Know what happens | `f.w f.h f.t f.dt f.scroll f.px f.py f.calm f.tall()` |

`s.draw` must be set. Build a circle, a line or a wheel from triangles. There is no text drawing in the picture, because words belong in the page.

### Blood

| You want | Write |
|---|---|
| A section | `p.section("id", "Title")`, then `p.text("...")` |
| A link that looks like a button | `p.link("Book a time", "https://...")` |
| A button | `p.button("ring", "Ring")`, and handle `"ring"` in `on_click` |
| A text box | `p.input("name", "Your name", 20)`, and handle `"name"` in `on_type` |
| A line that Blood changes | `p.live_text("count", "0 rings")`, later `texts.set("count", "1 ring")` |
| Your own HTML or CSS | `p.raw("...")`, `p.css = "..."` |
| Draw | `c.square(x, y, half, color)`, `c.tri((x1, y1), (x2, y2), (x3, y3), color)`. The kit clears to `ground` for you |

All state lives in `State`. `main.blood` needs these six in `site.blood`: `State`, `start`, `draw`, `on_click`, `on_type` and `page`. Blood is new and changes often, so do not write it from memory: copy the style of `site.blood`, run `blood check` after each edit, and use `blood guide language` and `blood map --sig 'std.f32.*'`.

## 5. Check it

```sh
./cpp/build.sh && node check/check.mjs cpp/dist
```

Fix every FAIL. Then open the pictures in `check/shots` and ask:

- Does the picture sit on top of any words, or look cut off?
- Would a stranger know in 5 seconds what this is and what to do?
- Does the picture belong to this subject, or could it be on any site?

If an answer is bad, change it and check again.

## 6. Put it online

`docs/put-it-online.md` has the steps. Ask the person before you make anything public.
