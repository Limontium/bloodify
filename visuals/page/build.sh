#!/bin/bash
# Build the WebAssembly preview with clang and wasm-ld.
# The folder site/ is then the whole page: put it on any web server, or run `vis web`.
set -e
cd "$(dirname "$0")/.."
./embed.sh
cd ..
. ./env-linux.sh
blood build visuals.page --emit cdylib --target wasm32-unknown-unknown -o "$PWD/visuals/page/site/visuals.wasm"
