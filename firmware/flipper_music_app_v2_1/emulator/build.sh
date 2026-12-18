#!/bin/bash
# Baut die App 2.1 (unveraenderte Quellen im Ordner darueber) als WebAssembly fuer das Klanglabor.
cd "$(dirname "$0")"
clang --target=wasm32 -O2 -nostdlib -ffreestanding -fno-builtin -Iinc -I.. -Wall -Wno-unused-function -Wno-macro-redefined \
  -Wl,--no-entry -Wl,--export-dynamic -Wl,--initial-memory=1048576 -Wl,-z,stack-size=65536 -o emu.wasm emu.c && ls -la emu.wasm
