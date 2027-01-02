#!/bin/sh
set -eu
cd "$(dirname "$0")"
compiler=${CXX:-clang++}
linker=${WASM_LD:-wasm-ld}
if ! command -v "$linker" >/dev/null && command -v rustc >/dev/null; then
  linker="$(rustc --print sysroot)/lib/rustlib/$(rustc -vV | sed -n 's/^host: //p')/bin/gcc-ld/wasm-ld"
fi
obj=$(mktemp)
trap 'rm -f "$obj"' EXIT
"$compiler" --target=wasm32 -std=c++20 -O3 -ffreestanding -fno-exceptions -fno-rtti -nostdlib -fno-builtin -c home.cpp -o "$obj"
"$linker" --no-entry --strip-all --export-memory --export=go --export=readHome --export=advance \
  --export=toggleParcel --export=resetHome --export=surfaces --export=render "$obj" -o home.wasm
