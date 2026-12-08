#ifndef GFX_UI_H
#define GFX_UI_H
/* Header internal frontend raylib. Tidak menyertakan util.h/gfx.h (agar printf tidak dialihkan). */
#include "raylib.h"
#include "gfx_bridge.h"

#define VW 640   /* resolusi internal (pixel art) */
#define VH 360

#define C_PANEL   ((Color){16, 12, 26, 238})
#define C_BORDER  ((Color){112, 86, 62, 255})
#define C_BORDER2 ((Color){204, 166, 100, 255})
#define C_TEXT    ((Color){234, 224, 204, 255})
#define C_DIM     ((Color){140, 130, 128, 255})
#define C_GOLD    ((Color){240, 200, 100, 255})
#define C_RED     ((Color){212, 58, 68, 255})
#define C_GREEN   ((Color){110, 206, 124, 255})
#define C_VIOLET  ((Color){160, 104, 224, 255})
#define C_BLUE    ((Color){88, 156, 236, 255})
#define C_INK     ((Color){10, 8, 16, 255})

/* ---------------- render.c ---------------- */
void  render_init(void);
void  render_begin(void);
void  render_end(void);
void  render_shutdown(void);
int   gfx_run(void);

/* ---------------- ui.c ---------------- */
typedef struct { int up, down, left, right, ok, back; } Input;
typedef struct { char s[GFXB_LINE]; int abs; int blank; } WrapRow;

void  ui_init(void);
void  ui_shutdown(void);
Input ui_poll_input(void);
int   ui_fs(void);
int   ui_text_w(const char *s, int size);
void  ui_text(const char *s, int x, int y, int size, Color c);
void  ui_text_shadow(const char *s, int x, int y, int size, Color c);
void  ui_text_center(const char *s, int cx, int y, int size, Color c);
void  ui_title(const char *s, int cx, int y, int scale, Color c, Color shade);
void  ui_panel(int x, int y, int w, int h);
void  ui_panel_c(int x, int y, int w, int h, Color border);
void  ui_bar(int x, int y, int w, int h, float v, float vmax, float shown, Color fg);
void  ui_icon(int id, int x, int y);
int   ui_wrap(const char *text, int maxw, int size, WrapRow *rows, int maxrows, int absIdx);
int   ui_clampi(int v, int lo, int hi);
const char *gfx_asset_path(const char *rel);

typedef struct { int sel, scroll; } MenuState;
/* menu vertikal dengan scroll otomatis; kembalikan jumlah baris yang tampak. */
void  ui_menu_vertical(const GfxView *v, MenuState *m, int x, int y, int w, int h, int active, float t);

/* ---------------- animation.c ---------------- */
enum { SPR_HERO, SPR_SERIGALA, SPR_BANDIT, SPR_BERUANG, SPR_PEDAGANG, SPR_ALFA, SPR_KEPALA, SPR_NAGA, SPR_COUNT };
enum { BG_TITLE, BG_VILLAGE, BG_FOREST, BG_SHOP, BG_SMITH, BG_B_FOREST, BG_B_ROAD, BG_B_CLIFF, BG_END_BAD, BG_END_GOOD, BG_COUNT };
enum { FX_SLASH, FX_CLAW, FX_FIRE, FX_HEAL, FX_COUNT };
enum { ICO_HEART, ICO_MIND, ICO_COIN, ICO_STAR, ICO_ENERGY, ICO_KARMA, ICO_POTION_R, ICO_POTION_O, ICO_POTION_G,
       ICO_SWORD, ICO_ARMOR, ICO_AMULET, ICO_TALK, ICO_EYE, ICO_BOOTS, ICO_BAG, ICO_ARROW, ICO_SKULL, ICO_LOCK };
typedef enum { ANIM_IDLE, ANIM_WINDUP, ANIM_STRIKE, ANIM_HURT, ANIM_DEAD } AnimState;

typedef struct {
    Texture2D tex; int fw, fh, idleFrames, frames, deathStyle; float idleFps; int loaded;
} Sprite;
typedef struct { Texture2D tex; int fw, fh, frames; float fps; } FxSheet;

typedef struct {
    int spr; float x, y;            /* titik pijakan (tengah-bawah) */
    float t;                        /* waktu animasi idle */
    AnimState st;
    float ox, oy;                   /* offset sementara (dash, getar) */
    float flash; Color flashCol;    /* kilau terkena damage */
    float alpha, deathT, deathDur;
    int flip, dead;
} Actor;

extern Sprite    g_spr[SPR_COUNT];
extern Texture2D g_bg[BG_COUNT];
extern FxSheet   g_fx[FX_COUNT];
extern Texture2D g_icons; extern int g_iconCount;

void art_load(void);
void art_unload(void);
int  art_sprite_for(const char *nama);
void actor_init(Actor *a, int spr, float x, float y, int flip);
void actor_update(Actor *a, float dt);
void actor_draw(const Actor *a);
void actor_draw_additive(const Actor *a, Color tint, float amount, int dx, int dy);
void actor_start_death(Actor *a, float dur);
void draw_bg(int bg);
void draw_bg_dim(int bg, float dim);

/* ---------------- fx.c ---------------- */
enum { AMB_NONE, AMB_FOREST, AMB_VILLAGE, AMB_EMBER, AMB_DUST, AMB_FROST, AMB_ASH };
void fx_init(void);
void fx_ambient(int kind);
void fx_update(float dt);
void fx_draw_mist(float alpha);      /* kabut: gambar SEBELUM sprite */
void fx_draw_particles(void);        /* partikel: gambar SESUDAH sprite */
void fx_burst(float x, float y, Color c, int n, float speed);
void fx_sheet(int fxid, float x, float y, int flip, Color tint, float scale);
void fx_float_text(float x, float y, const char *txt, Color c);
void fx_draw_overlays(void);         /* efek sekali-main + teks melayang */
void fx_clear(void);

/* ---------------- battle_ui.c ---------------- */
extern Actor g_hero, g_enemy;
void battle_ui_reset(void);
int  battle_ui_busy(void);
void battle_ui_update(const GfxView *v, float dt, int paused);
void battle_ui_draw(const GfxView *v, MenuState *m, int menuActive, int promptReady);
void battle_ui_draw_overlay(const GfxView *v);   /* spanduk boss, kilat merah, dll. (paling atas) */

/* ---------------- scene_ui.c ---------------- */
void game_ui_reset(void);
void game_ui_update(const GfxView *v, const Input *in, float dt, int paused);
void game_ui_draw(const GfxView *v);
int  game_ui_cancel_option(const GfxView *v);   /* indeks opsi "Batal/Keluar" untuk tombol kembali, 0 jika tidak ada */
void dialog_update(const GfxView *v, float dt, int skip);
void dialog_draw(const GfxView *v, int x, int y, int w, int h, int size);
int  dialog_typing(const GfxView *v);
void draw_stat_hud(const GfxView *v);
void title_reset(void);
int  title_update(const Input *in, float dt);   /* 0 tetap, 1 permainan baru, 2 keluar */
void title_draw(void);
#endif
