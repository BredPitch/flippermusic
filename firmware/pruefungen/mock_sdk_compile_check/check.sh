#!/bin/sh
# Syntax-Check der App-Quellen gegen Mock-Header (nur API-Signaturen, keine Implementierung).
# Die Signaturen in inc/mock_all.h stammen aus den im Bericht genannten Quellen
# (developer.flipper.net Doxygen, code.popov.link-Mirror der Firmware).
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${1:-/mnt/user-data/outputs/flipper_music_app/src}
for f in main.c drum_machine.c synthesizer.c gpio_handler.c; do
  echo "=== $f"
  gcc -std=gnu17 -fsyntax-only -Wall -Wextra -I"$HERE/inc" "$SRC/$f" 2>&1 | grep -E "error|warning"
done
