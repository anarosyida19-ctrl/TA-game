/* animation.c — pemuatan aset (spritesheet, background, ikon, fx) dan animasi aktor. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "gfx_ui.h"

#define FOOT 3   /* piksel kosong di bawah kaki pada setiap frame (lihat tools/chars.py) */

Sprite    g_spr[SPR_COUNT];
Texture2D g_bg[BG_COUNT];
FxSheet   g_fx[FX_COUNT];
Texture2D g_icons; int g_iconCount = 0;

static const char *SPR_KEY[SPR_COUNT] = {"hero", "serigala", "bandit", "beruang", "pedagang", "alfa", "kepala", "naga"};
static const char *BG_KEY[BG_COUNT]   = {"title", "village", "forest", "shop", "smith", "b_forest", "b_road", "b_cliff", "end_bad", "end_good"};
static const char *FX_KEY[FX_COUNT]   = {"slash", "claw", "fire", "heal"};
/* nilai bawaan bila assets.cfg hilang; sprite tetap bisa diganti dengan mengubah cfg + PNG */
static const int DEF_DIM[SPR_COUNT][2] = {{48,64},{64,48},{48,64},{64,64},{48,64},{128,96},{112,112},{160,128}};

static Texture2D load_or_placeholder(const char *rel, int w, int h, Color col) {
    Texture2D t = {0};
    const char *p = gfx_asset_path(rel);
    if (FileExists(p)) t = LoadTexture(p);
    if (t.id == 0) {   /* aset hilang: placeholder agar game tetap berjalan */
        Image im = GenImageColor(w, h, col);
        t = LoadTextureFromImage(im);
        UnloadImage(im);
        TraceLog(LOG_WARNING, "ASET HILANG: %s (placeholder dipakai)", rel);
    }
    SetTextureFilter(t, TEXTURE_FILTER_POINT);   /* pixel tajam, tanpa blur */
    return t;
}

void art_load(void) {
    char line[256], key[32], file[128];
    FILE *f = fopen(gfx_asset_path("assets.cfg"), "r");
    int i, got[SPR_COUNT] = {0};
    memset(g_spr, 0, sizeof g_spr); memset(g_fx, 0, sizeof g_fx);
    for (i = 0; i < SPR_COUNT; i++) { g_spr[i].fw = DEF_DIM[i][0]; g_spr[i].fh = DEF_DIM[i][1]; g_spr[i].idleFrames = 4; g_spr[i].idleFps = 5; }
    for (i = 0; i < FX_COUNT; i++) { g_fx[i].fw = g_fx[i].fh = 64; g_fx[i].frames = 5; g_fx[i].fps = 14; }
    if (f) {
        while (fgets(line, sizeof line, f)) {
            int a, b, c, d, e;
            float fps;
            if (sscanf(line, "spr %31s %127s %d %d %d %f %d", key, file, &a, &b, &c, &fps, &d) == 7) {
                for (i = 0; i < SPR_COUNT; i++) if (!strcmp(key, SPR_KEY[i])) {
                    g_spr[i].fw = a; g_spr[i].fh = b; g_spr[i].idleFrames = c; g_spr[i].idleFps = fps; g_spr[i].deathStyle = d;
                    g_spr[i].tex = load_or_placeholder(file, a * 7, b, (Color){200, 0, 200, 255});
                    got[i] = 1;
                }
            } else if (sscanf(line, "fx %31s %127s %d %d %d %f", key, file, &a, &b, &c, &fps) == 6) {
                for (i = 0; i < FX_COUNT; i++) if (!strcmp(key, FX_KEY[i])) {
                    g_fx[i].fw = a; g_fx[i].fh = b; g_fx[i].frames = c; g_fx[i].fps = fps;
                    g_fx[i].tex = load_or_placeholder(file, a * c, b, (Color){255, 255, 255, 80});
                }
            } else if (sscanf(line, "bg %31s %127s", key, file) == 2) {
                for (i = 0; i < BG_COUNT; i++) if (!strcmp(key, BG_KEY[i])) g_bg[i] = load_or_placeholder(file, VW, VH, (Color){20, 14, 30, 255});
            } else if (sscanf(line, "icons %127s %d %d", file, &e, &a) == 3) {
                g_icons = load_or_placeholder(file, 16 * a, 16, (Color){255, 0, 255, 255}); g_iconCount = a;
            }
        }
        fclose(f);
    } else TraceLog(LOG_WARNING, "assets/assets.cfg tidak ditemukan; memakai placeholder");
    for (i = 0; i < SPR_COUNT; i++) if (!got[i]) {
        g_spr[i].tex = load_or_placeholder(TextFormat("sprites/%s.png", SPR_KEY[i]), g_spr[i].fw * 7, g_spr[i].fh, (Color){200, 0, 200, 255});
    }
    for (i = 0; i < SPR_COUNT; i++) {
        g_spr[i].frames = g_spr[i].fw > 0 ? g_spr[i].tex.width / g_spr[i].fw : 1;
        if (g_spr[i].frames < 1) g_spr[i].frames = 1;
        if (g_spr[i].idleFrames > g_spr[i].frames) g_spr[i].idleFrames = g_spr[i].frames;
        g_spr[i].loaded = 1;
    }
    for (i = 0; i < BG_COUNT; i++) if (g_bg[i].id == 0) g_bg[i] = load_or_placeholder(TextFormat("backgrounds/%s.png", BG_KEY[i]), VW, VH, (Color){20, 14, 30, 255});
    for (i = 0; i < FX_COUNT; i++) if (g_fx[i].tex.id == 0) g_fx[i].tex = load_or_placeholder(TextFormat("fx/%s.png", FX_KEY[i]), 64 * 5, 64, (Color){255, 255, 255, 80});
    if (g_icons.id == 0) { g_icons = load_or_placeholder("ui/icons.png", 16 * 19, 16, (Color){255, 0, 255, 255}); g_iconCount = 19; }
}

void art_unload(void) {   /* semua tekstur dilepas tepat sekali */
    int i;
    for (i = 0; i < SPR_COUNT; i++) if (g_spr[i].tex.id) { UnloadTexture(g_spr[i].tex); g_spr[i].tex.id = 0; }
    for (i = 0; i < BG_COUNT; i++)  if (g_bg[i].id)      { UnloadTexture(g_bg[i]);      g_bg[i].id = 0; }
    for (i = 0; i < FX_COUNT; i++)  if (g_fx[i].tex.id)  { UnloadTexture(g_fx[i].tex);  g_fx[i].tex.id = 0; }
    if (g_icons.id) { UnloadTexture(g_icons); g_icons.id = 0; }
}

int art_sprite_for(const char *n) {
    if (!strcmp(n, "Serigala Lapar"))    return SPR_SERIGALA;
    if (!strcmp(n, "Bandit Jalanan"))    return SPR_BANDIT;
    if (!strcmp(n, "Beruang Hutan"))     return SPR_BERUANG;
    if (!strcmp(n, "Pedagang Keliling")) return SPR_PEDAGANG;
    if (!strcmp(n, "Alfa Serigala"))     return SPR_ALFA;
    if (!strcmp(n, "Kepala Bandit"))     return SPR_KEPALA;
    if (!strcmp(n, "Naga Perbatasan"))   return SPR_NAGA;
    return SPR_BANDIT;
}

void draw_bg(int bg) { DrawTexture(g_bg[bg], 0, 0, WHITE); }
void draw_bg_dim(int bg, float dim) { draw_bg(bg); if (dim > 0) DrawRectangle(0, 0, VW, VH, Fade(BLACK, dim)); }

/* ---------------- aktor ---------------- */
void actor_init(Actor *a, int spr, float x, float y, int flip) {
    memset(a, 0, sizeof *a);
    a->spr = spr; a->x = x; a->y = y; a->flip = flip; a->alpha = 1; a->st = ANIM_IDLE; a->flashCol = WHITE;
}
void actor_start_death(Actor *a, float dur) { a->st = ANIM_DEAD; a->dead = 1; a->deathT = 0; a->deathDur = dur > 0.1f ? dur : 0.1f; }
void actor_update(Actor *a, float dt) {
    a->t += dt;
    if (a->flash > 0) { a->flash -= dt * 3.5f; if (a->flash < 0) a->flash = 0; }
    if (a->st == ANIM_DEAD) { a->deathT += dt; if (a->deathT >= a->deathDur) a->deathT = a->deathDur; }
}

static int frame_for(const Actor *a) {
    const Sprite *s = &g_spr[a->spr]; int f;
    switch (a->st) {
        case ANIM_WINDUP: f = s->idleFrames; break;
        case ANIM_STRIKE: f = s->idleFrames + 1; break;
        case ANIM_HURT: case ANIM_DEAD: f = s->idleFrames + 2; break;
        default: f = (int)(a->t * s->idleFps) % (s->idleFrames > 0 ? s->idleFrames : 1); break;
    }
    return f >= s->frames ? s->frames - 1 : f;   /* tidak pernah keluar dari sheet */
}

void actor_draw_additive(const Actor *a, Color tint, float amount, int dx, int dy);

void actor_draw(const Actor *a) {
    const Sprite *s = &g_spr[a->spr];
    int fr = frame_for(a), fw = s->fw, fh = s->fh, style = s->deathStyle;
    float px = floorf(a->x + a->ox + 0.5f), py = floorf(a->y + a->oy + 0.5f);
    float sx = (float)(fr * fw), p = 0;
    Rectangle src = {sx, 0, (float)(a->flip ? -fw : fw), (float)fh};
    Vector2 org = {(float)(fw / 2), (float)(fh - FOOT)};
    if (a->st == ANIM_DEAD) {
        p = a->deathT / a->deathDur;
        if (p >= 1) return;
    }
    if (a->st == ANIM_DEAD && style == 1) {         /* hancur berkeping-keping dari atas */
        int rows = fh / 2, r;
        for (r = 0; r < rows; r++) {
            float delay = (float)r / (float)rows * 0.4f, l = (p - delay) / 0.6f;
            float dx, dy;
            if (l < 0) { l = 0; }
            if (l > 1) { l = 1; }
            dx = sinf(r * 1.7f) * l * 12.0f; dy = l * l * 20.0f;
            DrawTexturePro(s->tex, (Rectangle){sx, (float)(r * 2), src.width, 2},
                           (Rectangle){px - fw / 2 + dx, py - (fh - FOOT) + r * 2 + dy, (float)fw, 2},
                           (Vector2){0, 0}, 0, Fade(WHITE, 1 - l));
        }
        return;
    }
    if (a->st == ANIM_DEAD && style == 2) {         /* runtuh: gepeng, memerah, memudar */
        float sq = 1 - 0.55f * p, al = p < 0.6f ? 1 : 1 - (p - 0.6f) / 0.4f;
        float shake = sinf(p * 60) * (1 - p) * 3;
        DrawTexturePro(s->tex, src, (Rectangle){px + shake, py, (float)fw, fh * sq}, (Vector2){org.x, (fh - FOOT) * sq}, 0,
                       (Color){255, (unsigned char)(255 - 120 * p), (unsigned char)(255 - 160 * p), (unsigned char)(255 * al)});
        return;
    }
    {
        float rot = 0, al = 1;
        if (a->st == ANIM_DEAD) { rot = p * 82.0f * (a->flip ? 1.0f : -1.0f); al = p < 0.6f ? 1 : 1 - (p - 0.6f) / 0.4f; }
        DrawTexturePro(s->tex, src, (Rectangle){px, py, (float)fw, (float)fh}, org, rot, Fade(WHITE, al * a->alpha));
        if (a->flash > 0) actor_draw_additive(a, a->flashCol, a->flash > 1 ? 1 : a->flash, 0, 0);
    }
}

/* Pass additif: menyala hanya di atas piksel sprite (kilau damage, aura boss). */
void actor_draw_additive(const Actor *a, Color tint, float amount, int dx, int dy) {
    const Sprite *s = &g_spr[a->spr];
    int fr = frame_for(a), fw = s->fw, fh = s->fh;
    float px = floorf(a->x + a->ox + 0.5f) + dx, py = floorf(a->y + a->oy + 0.5f) + dy;
    if (a->st == ANIM_DEAD || amount <= 0) return;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(s->tex, (Rectangle){(float)(fr * fw), 0, (float)(a->flip ? -fw : fw), (float)fh},
                   (Rectangle){px, py, (float)fw, (float)fh}, (Vector2){(float)(fw / 2), (float)(fh - FOOT)}, 0, Fade(tint, amount));
    EndBlendMode();
}
