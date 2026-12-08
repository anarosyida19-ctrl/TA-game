/* fx.c — partikel ambient, kabut, ledakan percikan, efek sekali-main, teks damage melayang.
 * PENTING: memakai PRNG sendiri. Jangan pernah memakai rand()/GetRandomValue() di frontend,
 * karena akan menggeser urutan RNG logika game (deterministik per seed). */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "gfx_ui.h"

typedef struct { float x, y, vx, vy, life, max, size, phase; Color c; int kind, on; } Particle;
typedef struct { int fx, flip, on; float x, y, t, scale; Color tint; } Oneshot;
typedef struct { float x, y, t; char s[16]; Color c; int on; } FloatTxt;

#define NP 110
static Particle  P[NP];
static Oneshot   O[10];
static FloatTxt  F[14];
static int   amb = AMB_NONE;
static float acc = 0, mistT = 0;
static unsigned fxr = 12345u;

static float frnd(void) { fxr = fxr * 1664525u + 1013904223u; return (float)((fxr >> 8) & 0xFFFF) / 65535.0f; }
static float rr(float a, float b) { return a + (b - a) * frnd(); }

void fx_init(void) { fx_clear(); }
void fx_clear(void) { memset(P, 0, sizeof P); memset(O, 0, sizeof O); memset(F, 0, sizeof F); acc = 0; }
void fx_ambient(int kind) { if (kind != amb) { amb = kind; memset(P, 0, sizeof P); } }

static Particle *alloc_p(void) { int i; for (i = 0; i < NP; i++) if (!P[i].on) return &P[i]; return NULL; }

static int count_kind(int k) { int i, n = 0; for (i = 0; i < NP; i++) if (P[i].on && P[i].kind == k) n++; return n; }

void fx_burst(float x, float y, Color c, int n, float speed) {
    int i;
    for (i = 0; i < n; i++) {
        Particle *p = alloc_p(); float a = rr(0, 6.2832f), s = rr(0.4f, 1.0f) * speed;
        if (!p) return;
        p->on = 1; p->kind = 9; p->x = x; p->y = y; p->vx = cosf(a) * s; p->vy = sinf(a) * s - 20;
        p->life = p->max = rr(0.3f, 0.6f); p->size = frnd() < 0.5f ? 1.0f : 2.0f; p->c = c;
    }
}

void fx_update(float dt) {
    int i; Particle *p;
    mistT += dt; acc += dt;
    while (acc > 0.12f) {
        acc -= 0.12f;
        switch (amb) {
            case AMB_FOREST: case AMB_VILLAGE:
                if (count_kind(0) < 16 && (p = alloc_p())) { p->on = 1; p->kind = 0; p->x = rr(20, 620); p->y = rr(110, 215); p->vx = rr(-4, 4); p->vy = rr(-3, 3);
                    p->life = p->max = rr(4, 8); p->size = 2; p->phase = rr(0, 6); p->c = (Color){200, 240, 110, 255}; } break;
            case AMB_EMBER:
                if (count_kind(1) < 34 && (p = alloc_p())) { p->on = 1; p->kind = 1; p->x = rr(0, 640); p->y = rr(200, 250); p->vx = rr(-6, 6); p->vy = rr(-46, -20);
                    p->life = p->max = rr(2, 4.5f); p->size = frnd() < 0.7f ? 1.0f : 2.0f; p->phase = rr(0, 6); p->c = (Color){255, (unsigned char)rr(110, 200), 50, 255}; } break;
            case AMB_DUST:
                if (count_kind(2) < 20 && (p = alloc_p())) { p->on = 1; p->kind = 2; p->x = rr(0, 640); p->y = rr(120, 215); p->vx = rr(6, 14); p->vy = rr(-2, 2);
                    p->life = p->max = rr(3, 6); p->size = 1; p->phase = rr(0, 6); p->c = (Color){190, 170, 150, 255}; } break;
            case AMB_FROST: case AMB_ASH:
                if (count_kind(3) < 30 && (p = alloc_p())) { p->on = 1; p->kind = 3; p->x = rr(0, 640); p->y = rr(-10, 60); p->vx = rr(-8, 4); p->vy = rr(10, 24);
                    p->life = p->max = rr(5, 9); p->size = frnd() < 0.7f ? 1.0f : 2.0f; p->phase = rr(0, 6);
                    p->c = amb == AMB_FROST ? (Color){190, 225, 255, 255} : (Color){150, 110, 110, 255}; } break;
            default: break;
        }
    }
    for (i = 0; i < NP; i++) {
        p = &P[i]; if (!p->on) continue;
        p->life -= dt; if (p->life <= 0) { p->on = 0; continue; }
        if (p->kind == 9) p->vy += 160 * dt;
        p->x += p->vx * dt + (p->kind == 0 || p->kind == 3 ? sinf(mistT * 1.5f + p->phase) * 6 * dt : 0);
        p->y += p->vy * dt + (p->kind == 0 ? cosf(mistT * 1.2f + p->phase) * 6 * dt : 0);
        if (p->x < -8) { p->x = 648; }
        if (p->x > 648) { p->x = -8; }
    }
    for (i = 0; i < 10; i++) if (O[i].on) {
        O[i].t += dt;
        if ((int)(O[i].t * g_fx[O[i].fx].fps) >= g_fx[O[i].fx].frames) O[i].on = 0;
    }
    for (i = 0; i < 14; i++) if (F[i].on) { F[i].t += dt; F[i].y -= 16 * dt; if (F[i].t > 1.0f) F[i].on = 0; }
}

void fx_draw_mist(float alpha) {
    int k;
    if (amb == AMB_NONE) return;
    for (k = 0; k < 5; k++) {
        float w = 300, sp = 5.0f + k * 2.5f;
        float x = fmodf(mistT * sp + k * 170, 640 + w) - w, y = 150 + k * 12;
        Color a = {170, 160, 200, 0}, b = {170, 160, 200, (unsigned char)(26 * alpha)};
        DrawRectangleGradientV((int)x, (int)y, (int)w, 12, a, b);
        DrawRectangleGradientV((int)x, (int)y + 12, (int)w, 12, b, a);
    }
}

void fx_draw_particles(void) {
    int i;
    for (i = 0; i < NP; i++) {
        const Particle *p = &P[i]; float a;
        if (!p->on) continue;
        a = p->life / p->max; if (a > 1) a = 1;
        if (p->kind == 0) a = 0.5f + 0.5f * sinf(mistT * 4 + p->phase) * (a > 0.2f ? 1 : a * 5);
        else if (p->kind != 9) a = a < 0.3f ? a / 0.3f : 1;
        if (a < 0) a = 0;
        DrawRectangle((int)p->x, (int)p->y, (int)p->size, (int)p->size, Fade(p->c, a));
        if (p->kind == 0 && a > 0.6f) DrawRectangle((int)p->x - 1, (int)p->y, (int)p->size + 2, 1, Fade(p->c, 0.25f));
    }
}

void fx_sheet(int fxid, float x, float y, int flip, Color tint, float scale) {
    int i;
    for (i = 0; i < 10; i++) if (!O[i].on) {
        O[i].on = 1; O[i].fx = fxid; O[i].x = x; O[i].y = y; O[i].t = 0; O[i].flip = flip; O[i].tint = tint; O[i].scale = scale;
        return;
    }
}

void fx_float_text(float x, float y, const char *txt, Color c) {
    int i;
    for (i = 0; i < 14; i++) if (!F[i].on) {
        F[i].on = 1; F[i].x = x; F[i].y = y; F[i].t = 0; F[i].c = c;
        strncpy(F[i].s, txt, sizeof F[i].s - 1); F[i].s[sizeof F[i].s - 1] = 0;
        return;
    }
}

void fx_draw_overlays(void) {
    int i;
    for (i = 0; i < 10; i++) if (O[i].on) {
        const FxSheet *f = &g_fx[O[i].fx]; int fr = (int)(O[i].t * f->fps);
        float w = f->fw * O[i].scale, h = f->fh * O[i].scale;
        if (fr >= f->frames) continue;
        DrawTexturePro(f->tex, (Rectangle){(float)(fr * f->fw), 0, (float)(O[i].flip ? -f->fw : f->fw), (float)f->fh},
                       (Rectangle){floorf(O[i].x - w / 2), floorf(O[i].y - h / 2), w, h}, (Vector2){0, 0}, 0, O[i].tint);
    }
    for (i = 0; i < 14; i++) if (F[i].on) {
        float a = F[i].t < 0.6f ? 1 : 1 - (F[i].t - 0.6f) / 0.4f;
        int w = ui_text_w(F[i].s, ui_fs() * 2), x = (int)F[i].x - w / 2;
        ui_text((const char *)F[i].s, x + 1, (int)F[i].y + 1, ui_fs() * 2, Fade(BLACK, a));
        ui_text((const char *)F[i].s, x, (int)F[i].y, ui_fs() * 2, Fade(F[i].c, a));
    }
}
