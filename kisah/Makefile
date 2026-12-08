# Kisah di Tanah Perbatasan — build grafis (raylib) & build konsol asli.
#   make            -> game grafis (butuh raylib)
#   make console    -> game konsol (tanpa raylib; perilaku identik dengan V0.0.0.3)
#   make assets     -> regenerasi pixel art (python3 + pillow + numpy)
#   make test       -> uji paritas logika (konsol asli vs jembatan grafis), tanpa raylib
# Variabel: RAYLIB=<folder berisi include/ dan lib/>   (Windows default C:/raylib/raylib)
CC      ?= gcc
SRC     := $(wildcard src/*.c) $(wildcard src/gfx/*.c)
CFLAGS  := -std=gnu99 -O2 -Wall -Wextra -DGFX -Isrc -Isrc/gfx
ifeq ($(OS),Windows_NT)
  RAYLIB ?= C:/raylib/raylib
  EXE    := KisahTanahPerbatasan.exe
  LIBS   := -lraylib -lopengl32 -lgdi32 -lwinmm -pthread
else
  RAYLIB ?= /usr/local
  EXE    := kisah
  LIBS   := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif
CFLAGS  += -I$(RAYLIB)/include
LDFLAGS := -L$(RAYLIB)/lib

all: $(EXE)
$(EXE): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS) $(LIBS)

release: $(SRC)   # tanpa jendela konsol (Windows)
	$(CC) $(CFLAGS) -mwindows $(SRC) -o $(EXE) $(LDFLAGS) $(LIBS)

console:
	$(CC) -std=gnu99 -O2 -Wall -Wextra -Isrc -Isrc/gfx $(wildcard src/*.c) -o kisah_console

assets:
	python3 tools/gen_assets.py

test:
	python3 tests/run_parity.py 40
	SMART=1 python3 tests/run_parity.py 30

clean:
	rm -f $(EXE) kisah_console
.PHONY: all release console assets test clean
