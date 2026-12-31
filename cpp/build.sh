#!/bin/sh
# Builds the website into ./dist. Needs Emscripten (emcc and node): https://emscripten.org
set -e
cd "$(dirname "$0")"
command -v em++ >/dev/null || { echo "em++ is not found. Install Emscripten and load emsdk_env.sh first."; exit 1; }
rm -rf dist build
mkdir -p dist build
if [ -d public ]; then cp -R public/. dist/; fi   # your images, fonts and other files

# 1. The live picture: C++ to WebAssembly.
em++ site.cpp -std=c++17 -O3 -flto -fno-exceptions -fno-rtti -sUSE_SDL=2 -sALLOW_MEMORY_GROWTH \
  -sENVIRONMENT=web -sEXPORTED_FUNCTIONS=_main,_malloc,_free -sINCOMING_MODULE_JS_API=canvas,locateFile \
  -sEXPORTED_RUNTIME_METHODS=stringToNewUTF8 -o dist/site.js

# 2. The page: the same file, compiled as a small program that prints index.html.
#    The version changes with each build, so visitors never get an old picture with a new page.
version=$(cat dist/site.js dist/site.wasm | cksum | cut -d' ' -f1)
em++ site.cpp -std=c++17 -O1 -DKIT_PAGE -sUSE_SDL=2 -sENVIRONMENT=node -o build/page.js
node build/page.js "$version" > dist/index.html

ls -l dist
echo "Done. To look at it: python3 -m http.server -d $(pwd)/dist 8000"
