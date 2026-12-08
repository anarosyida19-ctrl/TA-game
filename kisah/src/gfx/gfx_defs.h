#ifndef GFX_DEFS_H
#define GFX_DEFS_H
/* Konstanta bersama antara logika game (hook) dan frontend grafis. Tanpa dependensi. */

enum { GFX_SC_PROLOG, GFX_SC_DAY, GFX_SC_RANDOM, GFX_SC_SHOP, GFX_SC_SMITH, GFX_SC_BATTLE, GFX_SC_ENDING };

enum {
    GFX_EV_PLAYER_ATTACK,  /* a = damage, b = HP musuh setelah serangan */
    GFX_EV_ENEMY_ATTACK,   /* a = damage ke pemain */
    GFX_EV_ENEMY_DEATH,
    GFX_EV_PLAYER_DEATH,
    GFX_EV_POTION,         /* a = jenis ramuan */
    GFX_EV_ASSESS,
    GFX_EV_TALK,
    GFX_EV_FLEE,
    GFX_EV_BOSS_INTRO,
    GFX_EV_ROB             /* merampok pedagang */
};

enum { GFX_TARGET_MUSUH, GFX_TARGET_PEDAGANG, GFX_TARGET_BOSS };

#endif
