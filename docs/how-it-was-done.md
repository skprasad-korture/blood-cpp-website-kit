# How it was done

This kit came out of a game. The game is written in C++, and its website had to feel like the game. So the website runs the real game code in the browser, behind normal words and buttons. This page is what we learned, so that you do not have to learn it with your own phone at midnight.

## People already use C++ in the browser

[Figma](https://www.figma.com/blog/webassembly-cut-figmas-load-time-by-3x/) is written in C++. [Google Earth](https://web.dev/case-studies/earth-webassembly) brought its C++ to the web. Those are apps with large teams. For a normal website there was no simple start: a template, a guide and rules that a coding agent can follow. That is what this repo is for.

If you need something else, look at these first:

- [webcc](https://github.com/io-eric/webcc): a small C++ toolchain for the browser, without Emscripten. It makes smaller files than this kit.
- [Clay](https://github.com/nicbarker/clay): a layout library in C. Its own website runs on it.
- [modern-wasm-starter](https://github.com/TheLartians/modern-wasm-starter): C++ inside an npm package.
- [blood-web](https://github.com/anomalyco/blood-web): web pages and apps in Blood, by the makers of Blood.

## Why the file is compiled twice

The simple way is to draw everything in the picture, also the words. Then a search engine sees an empty page, a screen reader is silent, nobody can copy a phone number, and the visitor looks at nothing while the file loads.

So the words are HTML. But then you have two sources: an HTML file and a C++ file that must agree about sections and buttons. The kit removes the second source. `site.cpp` describes the page and the picture. Compile 1 makes a program that prints `index.html`. Compile 2 makes the picture. The buttons are numbered in the same order in both, so button 3 on the page always finds function 3 in C++.

In Blood, functions cannot keep values from outside when you store them. So Blood buttons have a name, and one function `on_click` gets the name.

## Problems that cost us time

| What happened | Why | What the kit does |
|---|---|---|
| Nobody could type an email address on the site | SDL2 takes every key press on the page | It tells SDL2 to listen only to the canvas |
| Our tests missed that | They filled the box by script | The check tool presses real keys |
| Scrolling stopped halfway and jumped back | SDL2 also listens for the wheel and fingers on the canvas | It removes those listeners |
| One notch of the wheel did nothing | CSS scroll snapping goes back if you move less than half a screen | One flick moves one section, by a few lines of JavaScript |
| A trackpad can jump many sections | It sends wheel events for a while after your fingers stop | Events less than 0.2 seconds apart are one flick |
| The picture was stretched on an iPad | The browser bars come and go, and the height changes | The canvas is `100lvh` high, the height without the bars |
| On real phones the C++ picture became blocky and slid to the right after the first scroll. 53 checks passed | The browser bars go away, the window changes, and SDL2 sets the picture back to low sharpness. Our test browser had no bars | The window is not "resizable" for SDL2, and the check tool now moves the bars and turns the phone |
| Fading words made the picture late | CSS blur over a moving picture is expensive | No blur. See the numbers below |
| With the browser's graphics turned off, the buttons were gone too and nothing said why | Our code stopped at the first line that needed graphics | The page works without the picture, and a note says how to turn the graphics on |
| Visitors got a new page with an old picture | The browser kept the old file | Each build adds a new version to the file addresses |

## Numbers

Blur over the live picture, one Android phone (Adreno 830 graphics, 1438 x 2674 pixels), about 5 seconds for each test:

| | Pictures that came late, run 1 | Run 2 |
|---|---|---|
| Words fade with blur | 15.8% | 18.0% |
| Words fade without blur | 6.9% | 3.4% |

That was the game's website, not this example. It is one phone. Measure on yours.
