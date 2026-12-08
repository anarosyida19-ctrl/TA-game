/*
 * gfx_bridge.c
 *
 * Logika game asli (blocking: printf + bacaAngka + tungguEnter) berjalan di thread
 * sendiri. File ini menggantikan fungsi I/O-nya:
 *   printf      -> gx_printf  : teks masuk ke log (dipecah per baris)
 *   bacaAngka   -> gx_pilih   : daftar "N. teks" di akhir log diubah jadi menu, lalu menunggu jawaban UI
 *   tungguEnter -> gx_lanjut  : menunggu konfirmasi UI
 *   bersihkanLayar -> gx_bersih
 * Frontend (main thread) hanya membaca snapshot dan mengirim jawaban.
 *
 * Variabel lingkungan (untuk pengujian):
 *   KP_TRACE=1   : cetak transkrip mentah ke stdout (sama persis dengan versi konsol)
 *   KP_PARITY=1  : lewati jeda presentasi tambahan (supaya transkrip identik dengan aslinya)
 */
#define GFX_KEEP_PRINTF
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <time.h>
#include <pthread.h>
#include "gfx.h"
#include "gfx_bridge.h"

extern void gfx_game_entry(void);   /* main.c */

static GfxView V;
static pthread_mutex_t M = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  CV_ANS = PTHREAD_COND_INITIALIZER;
static pthread_cond_t  CV_EVT = PTHREAD_COND_INITIALIZER;
static pthread_t TH;
static int threadOn = 0, abortFlag = 0;
static int answer = 0, answerReady = 0;
static GfxEvent EV; static int evPending = 0; static unsigned evSerial = 0;
static const Player *att = NULL;
static char partial[GFXB_LINE]; static int partialLen = 0;
static int sceneStack[8]; static int sp = 0;
static int trace = 0, parity = 0;

/* ---------- util internal (semua dipanggil dengan M terkunci) ---------- */

static void die_if_aborted_locked(void) {
    if (abortFlag) { pthread_mutex_unlock(&M); pthread_exit(NULL); }
}

static void snap_player_locked(void) {
    if (att) { V.p = *att; V.hasPlayer = 1; }
}

static int is_status_line(const char *s) {
    static const char *nama[4] = { "Kesehatan", "Mental", "Kekayaan", "Reputasi" };
    int i;
    if (!strncmp(s, "--- Umur ", 9)) return 1;      /* baris status dari tampilStatus: sudah ada di HUD */
    if (!strncmp(s, "[Kesehatan ", 11)) return 1;    /* baris status combat: sudah ada di panel */
    for (i = 0; i < 4; i++) {
        size_t l = strlen(nama[i]);
        if (!strncmp(s, nama[i], l)) {
            const char *q = s + l;
            while (*q == ' ') q++;
            if (*q != ':') continue;
            q++;
            while (*q == ' ') q++;
            if (!isdigit((unsigned char)*q)) continue;
            while (isdigit((unsigned char)*q)) q++;
            if (*q == '/') return 1;
        }
    }
    return 0;
}

static void push_line_locked(const char *s) {
    if (V.logCount == GFXB_LOG_LINES) {
        memmove(V.log[0], V.log[1], sizeof(V.log[0]) * (GFXB_LOG_LINES - 1));
        V.logCount--;
    }
    strncpy(V.log[V.logCount], s, GFXB_LINE - 1);
    V.log[V.logCount][GFXB_LINE - 1] = '\0';
    V.logCount++;
    V.logSerial++;
}

static void add_line_locked(const char *s) {
    int blank = 1; const char *c;
    for (c = s; *c; c++) if (*c != ' ') { blank = 0; break; }
    if (!blank && (s[0] == '#' || s[0] == '=')) {   /* judul: dipindah ke header */
        int a = 0, b = (int)strlen(s);
        while (a < b && (s[a] == '#' || s[a] == '=' || s[a] == ' ')) a++;
        while (b > a && (s[b - 1] == '#' || s[b - 1] == '=' || s[b - 1] == ' ')) b--;
        if (b - a >= GFXB_LINE) b = a + GFXB_LINE - 1;
        memcpy(V.header, s + a, (size_t)(b - a));
        V.header[b - a] = '\0';
        return;
    }
    if (is_status_line(s)) return;
    if (blank) {   /* tidak ada baris kosong di awal / berurutan */
        if (V.logCount == 0 || V.log[V.logCount - 1][0] == '\0') return;
        push_line_locked("");
        return;
    }
    push_line_locked(s);
}

static void flush_partial_locked(void) {
    if (partialLen > 0) {
        partial[partialLen] = '\0';
        add_line_locked(partial);
        partialLen = 0;
    }
}

static void clear_log_locked(void) {
    V.logCount = 0;
    V.header[0] = '\0';
    partialLen = 0;
}

static void set_scene_locked(int sc) {
    V.scene = sc;
    V.sceneSerial++;
    clear_log_locked();
}

/* Ambil "N. teks" dari ujung log menjadi opsi menu, lalu buang dari log. */
static void extract_options_locked(int min, int max) {
    int n = max - min + 1, i, k, removed = 0;
    char flag[GFXB_LOG_LINES];
    int found = 0;
    if (n > GFXB_MAX_OPT) n = GFXB_MAX_OPT;
    V.optMin = min; V.optMax = max; V.optCount = n;
    for (k = 0; k < n; k++) V.opt[k][0] = '\0';
    memset(flag, 0, sizeof flag);
    for (i = V.logCount - 1; i >= 0; i--) {
        const char *s = V.log[i];
        char *end; long num = strtol(s, &end, 10);
        int ok = (end != s && end[0] == '.' && end[1] == ' ' && num >= min && num < min + n
                  && V.opt[num - min][0] == '\0');
        if (!ok) { if (found > 0 && s[0] != '\0') break; else if (found > 0) { flag[i] = 1; removed++; } continue; }
        strncpy(V.opt[num - min], end + 2, GFXB_LINE - 1);
        V.opt[num - min][GFXB_LINE - 1] = '\0';
        flag[i] = 1; removed++; found++;
    }
    for (k = 0; k < n; k++)
        if (V.opt[k][0] == '\0') snprintf(V.opt[k], GFXB_LINE, "Pilihan %d", min + k);
    if (removed > 0) {
        int w = 0;
        for (i = 0; i < V.logCount; i++) {
            if (flag[i]) continue;
            if (w != i) memcpy(V.log[w], V.log[i], GFXB_LINE);
            w++;
        }
        V.logCount = w;
        V.logSerial -= (unsigned)removed;
    }
}

static int wait_answer_locked(void) {
    int a;
    answerReady = 0;
    while (!answerReady) {
        die_if_aborted_locked();
        pthread_cond_wait(&CV_ANS, &M);
    }
    die_if_aborted_locked();
    a = answer;
    V.promptKind = 0;
    V.optCount = 0;
    return a;
}

/* ---------- API sisi logika game ---------- */

void gfx_attach(const Player *p) {
    pthread_mutex_lock(&M);
    att = p;
    if (p) snap_player_locked();
    pthread_mutex_unlock(&M);
}

int gx_printf(const char *fmt, ...) {
    char tmp[4096];
    va_list ap; int n, i;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    if (n < 0) return n;
    if (trace) { fputs(tmp, stdout); fflush(stdout); }
    pthread_mutex_lock(&M);
    die_if_aborted_locked();
    for (i = 0; tmp[i]; i++) {
        char c = tmp[i];
        if (c == '\r') continue;
        if (c == '\n') { partial[partialLen] = '\0'; add_line_locked(partial); partialLen = 0; continue; }
        if (c == '\t') c = ' ';
        partial[partialLen++] = c;
        if (partialLen >= GFXB_LINE - 1) { partial[partialLen] = '\0'; add_line_locked(partial); partialLen = 0; }
    }
    snap_player_locked();
    pthread_mutex_unlock(&M);
    return n;
}

int gx_pilih(int min, int max) {
    int a;
    if (trace) { fputs("> ", stdout); fflush(stdout); }
    pthread_mutex_lock(&M);
    die_if_aborted_locked();
    flush_partial_locked();
    extract_options_locked(min, max);
    snap_player_locked();
    V.promptKind = 1;
    V.promptSerial++;
    a = wait_answer_locked();
    pthread_mutex_unlock(&M);
    return a;
}

void gx_lanjut(void) {
    if (trace) { fputs("\n[Tekan Enter untuk lanjut...]", stdout); fflush(stdout); }
    pthread_mutex_lock(&M);
    die_if_aborted_locked();
    flush_partial_locked();
    snap_player_locked();
    V.promptKind = 2;
    V.promptSerial++;
    V.optCount = 0;
    (void)wait_answer_locked();
    pthread_mutex_unlock(&M);
}

void gx_bersih(void) {
    pthread_mutex_lock(&M);
    die_if_aborted_locked();
    clear_log_locked();
    pthread_mutex_unlock(&M);
}

void gfx_scene_set(int sc) {
    pthread_mutex_lock(&M);
    sp = 0; sceneStack[0] = sc;
    set_scene_locked(sc);
    pthread_mutex_unlock(&M);
}

void gfx_push(int sc) {
    pthread_mutex_lock(&M);
    if (sp < 7) sceneStack[sp++] = V.scene;
    set_scene_locked(sc);
    pthread_mutex_unlock(&M);
}

void gfx_pop(void) {
    pthread_mutex_lock(&M);
    set_scene_locked(sp > 0 ? sceneStack[--sp] : GFX_SC_DAY);
    pthread_mutex_unlock(&M);
}

void gfx_battle_begin(const char *nama, int jenis, int tingkat, int hp) {
    pthread_mutex_lock(&M);
    V.battle = 1; V.battleSerial++;
    strncpy(V.enemyName, nama, sizeof V.enemyName - 1);
    V.enemyName[sizeof V.enemyName - 1] = '\0';
    V.enemyKind = jenis; V.bossTier = tingkat;
    V.enemyHp = V.enemyHpMax = hp; V.enemyStatus = -1;
    pthread_mutex_unlock(&M);
    gfx_push(GFX_SC_BATTLE);
}

void gfx_battle_status(int kondisi) {
    pthread_mutex_lock(&M);
    V.enemyStatus = kondisi;
    pthread_mutex_unlock(&M);
}

void gfx_battle_end(void) {
    if (!parity) gx_lanjut();   /* jeda presentasi: baca hasil pertarungan */
    pthread_mutex_lock(&M);
    V.battle = 0;
    pthread_mutex_unlock(&M);
    gfx_pop();
}

void gfx_event(int type, int a, int b) {
    struct timespec ts;
    pthread_mutex_lock(&M);
    die_if_aborted_locked();
    snap_player_locked();
    if (type == GFX_EV_PLAYER_ATTACK) V.enemyHp = b;
    EV.type = type; EV.a = a; EV.b = b; EV.serial = ++evSerial;
    evPending = 1;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 6;   /* pengaman: jangan pernah softlock bila frontend tidak merespons */
    while (evPending) {
        if (abortFlag) break;
        if (pthread_cond_timedwait(&CV_EVT, &M, &ts) != 0) { evPending = 0; break; }
    }
    die_if_aborted_locked();
    pthread_mutex_unlock(&M);
}

void gfx_ending(int e) {
    gfx_scene_set(GFX_SC_ENDING);
    pthread_mutex_lock(&M);
    V.ending = e;
    snap_player_locked();
    pthread_mutex_unlock(&M);
}

void gfx_debug_setup(Player *p) {
#ifdef GFX_DEBUG
    const char *s = getenv("KP_DEBUG_AGE");
    if (s) {   /* hanya untuk pengujian visual: lompat ke umur tertentu dengan stat tinggi */
        int i;
        p->umur = atoi(s);
        for (i = 0; i < JUMLAH_STAT; i++) p->stat[i] = 80;
        p->ramuan[0] = 2; p->ramuan[1] = 1; p->ramuan[2] = 1;
        p->levelEq[EQ_PEDANG] = 2; p->levelEq[EQ_ZIRAH] = 1;
    }
#else
    (void)p;
#endif
}

/* ---------- API sisi frontend ---------- */

static void *thread_main(void *arg) {
    (void)arg;
    gfx_game_entry();
    pthread_mutex_lock(&M);
    V.finished = 1; V.running = 0; V.promptKind = 0;
    pthread_mutex_unlock(&M);
    return NULL;
}

int gfxb_start(void) {
    gfxb_abort();
    pthread_mutex_lock(&M);
    memset(&V, 0, sizeof V);
    V.enemyStatus = -1;
    V.running = 1;
    att = NULL; partialLen = 0; sp = 0; evPending = 0; answerReady = 0; abortFlag = 0;
    trace  = getenv("KP_TRACE")  != NULL;
    parity = getenv("KP_PARITY") != NULL;
    pthread_mutex_unlock(&M);
    if (pthread_create(&TH, NULL, thread_main, NULL) != 0) return 0;
    threadOn = 1;
    return 1;
}

void gfxb_snapshot(GfxView *out) {
    pthread_mutex_lock(&M);
    *out = V;
    pthread_mutex_unlock(&M);
}

void gfxb_answer(int n) {
    pthread_mutex_lock(&M);
    if (V.promptKind == 1 && n >= V.optMin && n <= V.optMax) {
        answer = n; answerReady = 1; V.promptKind = 0;
        pthread_cond_broadcast(&CV_ANS);
    } else if (V.promptKind == 2) {
        answer = 0; answerReady = 1; V.promptKind = 0;
        pthread_cond_broadcast(&CV_ANS);
    }
    pthread_mutex_unlock(&M);
}

int gfxb_event_peek(GfxEvent *e) {
    int r;
    pthread_mutex_lock(&M);
    r = evPending;
    if (r) *e = EV;
    pthread_mutex_unlock(&M);
    return r;
}

void gfxb_event_done(void) {
    pthread_mutex_lock(&M);
    evPending = 0;
    pthread_cond_broadcast(&CV_EVT);
    pthread_mutex_unlock(&M);
}

void gfxb_abort(void) {
    if (!threadOn) return;
    pthread_mutex_lock(&M);
    abortFlag = 1;
    pthread_cond_broadcast(&CV_ANS);
    pthread_cond_broadcast(&CV_EVT);
    pthread_mutex_unlock(&M);
    pthread_join(TH, NULL);
    threadOn = 0;
    pthread_mutex_lock(&M);
    abortFlag = 0;
    V.running = 0;
    pthread_mutex_unlock(&M);
}
