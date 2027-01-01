#!/bin/sh
set -eu
cd "$(dirname "$0")"
obj=$(mktemp -d)
trap 'rm -rf "$obj"' EXIT
compiler=${CXX:-clang++}
linker=${WASM_LD:-wasm-ld}
if ! command -v "$linker" >/dev/null && command -v rustc >/dev/null; then
  linker="$(rustc --print sysroot)/lib/rustlib/$(rustc -vV | sed -n 's/^host: //p')/bin/gcc-ld/wasm-ld"
fi
"$compiler" --target=wasm32 -std=c++20 -O3 -ffreestanding -fno-exceptions -fno-rtti -nostdlib -fno-builtin -c src/cell.cpp -o "$obj/cell.o"
"$linker" --no-entry --strip-all --export=logoBuffer --export=lineAt --export=control --export=state --export=feed --export=frame --export-memory "$obj/cell.o" -o "$obj/cell.wasm"
cp "$obj/cell.wasm" cell.wasm
if [ -f src/page.html ]; then
  node src/bundle.mjs "$obj/cell.wasm"
fi
