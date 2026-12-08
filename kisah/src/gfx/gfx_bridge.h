#ifndef GFX_BRIDGE_H
#define GFX_BRIDGE_H
/* API sisi frontend (main thread). Logika game berjalan di thread lain. */
#include "player.h"
#include "gfx_defs.h"

#define GFXB_LOG_LINES 48
#define GFXB_LINE      200
#define GFXB_MAX_OPT   16

typedef struct {
    Player p;  int hasPlayer;
    int scene; unsigned sceneSerial;
    char header[GFXB_LINE];
    char log[GFXB_LOG_LINES][GFXB_LINE];
    int logCount; unsigned logSerial;        /* log[i] punya indeks absolut logSerial-logCount+i */
    int promptKind;                           /* 0 tidak ada, 1 pilihan, 2 lanjut */
    unsigned promptSerial;
    int optMin, optMax, optCount;
    char opt[GFXB_MAX_OPT][GFXB_LINE];
    int battle; unsigned battleSerial;
    char enemyName[32];
    int enemyKind, bossTier, enemyHp, enemyHpMax, enemyStatus;  /* enemyStatus -1 = belum diketahui */
    int ending;
    int running, finished;
} GfxView;

typedef struct { int type, a, b; unsigned serial; } GfxEvent;

int  gfxb_start(void);                 /* mulai game baru di thread terpisah */
void gfxb_snapshot(GfxView *out);
void gfxb_answer(int n);               /* jawab prompt aktif */
int  gfxb_event_peek(GfxEvent *e);     /* 1 bila ada animasi yang ditunggu logika */
void gfxb_event_done(void);
void gfxb_abort(void);                 /* hentikan & join thread (aman dipanggil kapan saja) */

#endif
