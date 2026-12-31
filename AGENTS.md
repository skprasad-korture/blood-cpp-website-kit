# Rules for coding agents

This repo builds a website from one Blood file (`blood/site.blood`) or one C++ file (`cpp/site.cpp`).
To make a site for someone, follow `skills/build-a-website/SKILL.md`.

## Commands

| | |
|---|---|
| Build | `./cpp/build.sh` or `./blood/build.sh` (makes `cpp/dist` or `blood/dist`) |
| Check | `npm install --prefix check` once, then `node check/check.mjs cpp/dist` or `node check/check.mjs blood/dist` |
| Look | open the pictures in `check/shots` |

C++ needs Emscripten. If `em++` is missing, install it (README, "Start by hand") and load `emsdk_env.sh` in each new shell.
Blood needs `blood` 0.0.28, `clang` and `wasm-ld`. It does not need Emscripten. Run `blood check` and `blood map` from inside the `blood` folder.
Run everything else from the top of the repo.

## What to change

- Change `site.cpp` or `site.blood`. That is the website.
- Leave `kit.h`, `kit.blood`, `kit.js` and `main.blood` alone, unless the person needs something the kit cannot do. Then make the smallest change.
- Images and fonts go in `cpp/public/` or `blood/public/`. The build copies them to `dist`.
- Never edit `dist`. The build deletes it.

## Rules that keep the site working

Most of these broke our own site first.

1. **All words go in the page, not in the picture.** The picture is hidden from screen readers and search engines.
2. **Every section must fit on a 375 x 667 phone.** A long section turns off "one flick = one section". Aim for a title of at most 3 lines, 3 lines of text and one button at that size.
3. **Leave room for the words.** The kit measures the free space for you. Its middle is `f.cx`, `f.cy`, and you can go `f.room` to each side without touching the words. Draw everything from these three, and it fits on every screen.
4. **Never write a fixed size.** Use a part of `f.room`, `f.w` or `f.h`. They are screen pixels and they change.
5. **Move with `f.dt`.** Phones run at 60, 90 or 120 pictures a second.
6. **Respect `f.calm`.** When it is true, draw the final state and do not animate.
7. **No CSS `filter` or `blur` over the picture.** On one test phone it made 16 to 18 of 100 pictures late, against 3 to 7 without it.
8. **Do not make memory in the draw function** if you can keep it between pictures.
9. **No sound at the start.** Browsers block it and people hate it.
10. **The page must work without the picture.** Some browsers have their graphics turned off. Then the kit shows a note and your draw function still runs, but nobody sees it. So never put something that people need only in the picture. If the site is not in English, translate the four `note` texts too. In C++, `canvas.sdl` is empty then: test it before you use it.

## Before you say it is done

The check tool must say `0 failed`. A `LOOK` line means that the picture is behind some words. Then look at every picture in `check/shots`: laptop, phone, small phone and phone sideways. Say what you did not test.
