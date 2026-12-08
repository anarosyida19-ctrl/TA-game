#ifndef GFX_H
#define GFX_H
/*
 * Hook presentasi untuk logika game.
 * - Build konsol (tanpa -DGFX): seluruh hook menjadi no-op, game tetap identik dengan aslinya.
 * - Build grafis (-DGFX): printf dialihkan ke jembatan (gfx_bridge.c) dan hook menyampaikan
 *   KEJADIAN (read-only) ke frontend. Hook TIDAK pernah mengubah state atau RNG game.
 */
#include "gfx_defs.h"

#ifdef GFX
#include "player.h"

void gfx_attach(const Player *p);
void gfx_scene_set(int scene);
void gfx_push(int scene);
void gfx_pop(void);
void gfx_battle_begin(const char *nama, int jenis, int tingkat, int hp);
void gfx_battle_status(int kondisi);
void gfx_battle_end(void);
void gfx_event(int type, int a, int b);
void gfx_ending(int ending);
void gfx_debug_setup(Player *p);

int  gx_printf(const char *fmt, ...);
int  gx_pilih(int min, int max);
void gx_lanjut(void);
void gx_bersih(void);

#ifndef GFX_KEEP_PRINTF
#define printf gx_printf
#endif

#else /* build konsol */
#define gfx_attach(p)                 ((void)0)
#define gfx_scene_set(s)              ((void)0)
#define gfx_push(s)                   ((void)0)
#define gfx_pop()                     ((void)0)
#define gfx_battle_begin(n,j,t,h)     ((void)0)
#define gfx_battle_status(k)          ((void)0)
#define gfx_battle_end()              ((void)0)
#define gfx_event(t,a,b)              ((void)0)
#define gfx_ending(e)                 ((void)0)
#define gfx_debug_setup(p)            ((void)0)
#endif

#endif
