#!/bin/bash
# Baut die App (unveraenderte Quellen aus ../flipper_music_app_v2_1) als WebAssembly fuer das Klanglabor.
# Stand des eingebauten emu.wasm: App 2.1 (12.11.2026). Fuer App 2.2/2.3 muessen emu.c und die Shims angepasst werden.
cd "$(dirname "$0")"
clang --target=wasm32 -O2 -nostdlib -ffreestanding -fno-builtin -Iinc -I../flipper_music_app_v2_1 -Wall -Wno-unused-function -Wno-macro-redefined \
  -Wl,--no-entry -Wl,--export-dynamic -Wl,--initial-memory=1048576 -Wl,-z,stack-size=65536 -o emu.wasm emu.c && ls -la emu.wasm
