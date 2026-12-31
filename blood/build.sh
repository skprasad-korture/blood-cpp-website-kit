#!/bin/sh
# Builds the website into ./dist. Needs Blood 0.0.28 (https://blood-lang.org), clang and wasm-ld (the lld package).
set -e
cd "$(dirname "$0")"
for tool in blood clang wasm-ld; do
  command -v $tool >/dev/null || { echo "$tool is not found. See the README."; exit 1; }
done
rm -rf dist build
mkdir -p dist build
if [ -d public ]; then cp -R public/. dist/; fi   # your images, fonts and other files

# 1. The live picture: Blood to WebAssembly.
blood build site.kit_frame -o build/site.wasm --emit cdylib --target wasm32-unknown-unknown --opt 3 --lto full
cp build/site.wasm kit.js dist/

# 2. The page: the same code, built as a small program that prints index.html.
#    The version changes with each build, so visitors never get an old picture with a new page.
version=$(cat dist/kit.js dist/site.wasm | cksum | cut -d' ' -f1)
blood build site.main -o build/page
./build/page "$version" > dist/index.html

ls -l dist
echo "Done. To look at it: python3 -m http.server -d $(pwd)/dist 8000"
