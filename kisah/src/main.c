#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "util.h"

#ifdef GFX
/* Build grafis: logika game berjalan di thread jembatan; main thread menjalankan jendela raylib. */
extern int gfx_run(void);

/* Dipanggil gfxb_start() di thread game. Isinya sama dengan main() asli. */
void gfx_game_entry(void) {
    const char *seed = getenv("KP_SEED");   /* hanya untuk pengujian deterministik */
    srand(seed ? (unsigned)atoi(seed) : (unsigned)time(NULL));
    jalankanGame();
    gfx_attach(NULL);   /* Player milik jalankanGame sudah tidak valid: lepas pointer sebelum jeda akhir */
    tungguEnter(); /* jeda akhir, seperti versi konsol */
}

#ifndef GFX_TEST_FRONTEND
int main(void) {
    return gfx_run();
}
#endif

#else
int main(void) {
    srand((unsigned)time(NULL));
    jalankanGame();
    tungguEnter(); /* biar window tidak tertutup */
    return 0;
}
#endif
