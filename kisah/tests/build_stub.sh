#!/bin/sh
# Kompilasi frontend GFX penuh melawan STUB raylib (verifikasi tipe/tautan + eksekusi jalur render).
set -e
R=$(cd "$(dirname "$0")/.." && pwd)
gcc -std=c99 -O1 -g -Wall -Wextra -DGFX -DGFX_DEBUG -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE \
    -I"$R/src" -I"$R/src/gfx" -I"$R/tests/raylib_stub" \
    "$R"/src/*.c "$R"/src/gfx/*.c "$R"/tests/raylib_stub/stub.c -o /tmp/kp_stub_game -lm -pthread
echo "build OK -> /tmp/kp_stub_game"
