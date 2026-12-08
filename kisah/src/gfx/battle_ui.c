/* battle_ui.c — layar pertarungan: aktor, timeline animasi per event, panel status, tombol aksi.
 *
 * ATURAN EMAS: animasi hanya MEMUTAR ulang hasil yang sudah diputuskan logika game.
 * Satu event = satu timeline = satu perubahan HP yang ditampilkan. Frontend tidak pernah
 * mengubah state game; logika game menunggu (diblokir di gfx_event) sampai timeline selesai.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include "gfx_ui.h"

Actor g_hero, g_enemy;

typedef struct { int active; GfxEvent e; float t, dur; int hit, hit2; } Timeline;
static Timeline TL;
static unsigned lastEv = 0, curBattle = 0;
static float heroOx = 0, enemyOx = 0, slideOx = 0, introWait = 0;
static int   holdSlide = 0;
static float shakeAmp = 0, redFlash = 0, blackout = 0, uiTime = 0;
static int   plTarget = 0, enTarget = 0;
static float plTrail = 0, enTrail = 0;
static int   isBoss = 0, tier = 0, hasBar = 1, sprE = SPR_BANDIT;

#define GROUND_Y 214

static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static float lerpf(float a, float b, float t) { return a + (b - a) * clamp01(t); }
static int   enemy_w(void) { return g_spr[g_enemy.spr].fw; }
static int   enemy_h(void) { return g_spr[g_enemy.spr].fh; }

void battle_ui_reset(void) {
    memset(&TL, 0, sizeof TL);
    heroOx = enemyOx = slideOx = introWait = 0; holdSlide = 0;
    shakeAmp = redFlash = blackout = 0; curBattle = 0;
    actor_init(&g_hero, SPR_HERO, 110, GROUND_Y, 0);
    actor_init(&g_enemy, SPR_BANDIT, 470, GROUND_Y, 1);
}
int battle_ui_busy(void) { return TL.active; }

static void begin_battle(const GfxView *v) {
    curBattle = v->battleSerial;
    isBoss = (v->enemyKind == GFX_TARGET_BOSS); tier = v->bossTier;
    hasBar = (v->enemyKind != GFX_TARGET_PEDAGANG);
    sprE = art_sprite_for(v->enemyName);
    actor_init(&g_hero, SPR_HERO, 150, GROUND_Y, 0);
    actor_init(&g_enemy, sprE, isBoss ? 478 : 470, GROUND_Y, 1);
    enTarget = (int)v->enemyHp; plTarget = v->p.stat[STAT_KESEHATAN];
    enTrail = (float)enTarget; plTrail = (float)plTarget;
    slideOx = isBoss ? 300.0f : 140.0f; holdSlide = isBoss; introWait = 1.2f;
    heroOx = enemyOx = 0; blackout = 0; redFlash = 0; shakeAmp = 0;
    memset(&TL, 0, sizeof TL);
    fx_clear();
    if (isBoss) fx_ambient(tier == 0 ? AMB_FROST : (tier == 1 ? AMB_DUST : AMB_EMBER));
    else fx_ambient(sprE == SPR_SERIGALA || sprE == SPR_BERUANG ? AMB_FOREST : AMB_DUST);
}

static void tl_start(const GfxEvent *e) {
    memset(&TL, 0, sizeof TL);
    TL.active = 1; TL.e = *e; lastEv = e->serial;
    switch (e->type) {
        case GFX_EV_PLAYER_ATTACK: TL.dur = 0.62f; break;
        case GFX_EV_ENEMY_ATTACK:  TL.dur = isBoss ? 0.95f : 0.78f; break;
        case GFX_EV_ENEMY_DEATH:   TL.dur = isBoss ? 2.0f : 1.05f; break;
        case GFX_EV_PLAYER_DEATH:  TL.dur = 1.5f; break;
        case GFX_EV_POTION:        TL.dur = 0.75f; break;
        case GFX_EV_BOSS_INTRO:    TL.dur = 2.3f; break;
        case GFX_EV_FLEE:          TL.dur = 0.6f; break;
        default:                   TL.dur = 0.6f; break;
    }
}

static void tl_finish(void) {
    int type = TL.e.type;
    TL.active = 0;
    heroOx = enemyOx = 0;
    if (!g_hero.dead && type != GFX_EV_FLEE) g_hero.st = ANIM_IDLE;
    if (!g_enemy.dead) g_enemy.st = ANIM_IDLE;
    if (type == GFX_EV_BOSS_INTRO) { holdSlide = 0; slideOx = 0; }
    gfxb_event_done();   /* logika game boleh melanjutkan */
}

static void tint_for_enemy(Color *c, int *fxid, float *scale) {
    *scale = isBoss ? 1.3f : 1.0f;
    if (sprE == SPR_NAGA)        { *fxid = FX_FIRE;  *c = WHITE; *scale = 2.2f; }
    else if (sprE == SPR_KEPALA || sprE == SPR_BANDIT) { *fxid = FX_SLASH; *c = (Color){255, 120, 110, 255}; }
    else                         { *fxid = FX_CLAW;  *c = (Color){255, 90, 90, 255}; }
}

static void step_timeline(const GfxView *v, float dt) {
    float t, dash;
    char buf[16];
    (void)dt;
    if (!TL.active) return;
    TL.t += dt; t = TL.t;
    switch (TL.e.type) {
    case GFX_EV_PLAYER_ATTACK: case GFX_EV_ROB:
        dash = (g_enemy.x - g_hero.x) - 0.35f * enemy_w() - 30.0f;
        if (t < 0.18f)      { g_hero.st = ANIM_WINDUP; heroOx = -4 * (t / 0.18f); }
        else if (t < 0.30f) { g_hero.st = ANIM_STRIKE; heroOx = lerpf(-4, dash, (t - 0.18f) / 0.12f); }
        else                { g_hero.st = t < 0.40f ? ANIM_STRIKE : ANIM_IDLE; heroOx = lerpf(dash, 0, (t - 0.36f) / 0.26f); }
        if (!TL.hit && t >= 0.26f) {
            TL.hit = 1;
            if (TL.e.type == GFX_EV_PLAYER_ATTACK) {
                g_enemy.st = ANIM_HURT; g_enemy.flash = 1; g_enemy.flashCol = WHITE;
                fx_sheet(FX_SLASH, g_enemy.x - enemy_w() * 0.12f, g_enemy.y - enemy_h() * 0.5f, 1, (Color){210, 240, 255, 255}, isBoss ? 1.7f : 1.25f);
                fx_burst(g_enemy.x, g_enemy.y - enemy_h() * 0.5f, (Color){255, 240, 200, 255}, 10, 90);
                snprintf(buf, sizeof buf, "-%d", TL.e.a);
                fx_float_text(g_enemy.x, g_enemy.y - enemy_h() - 4 < 48 ? 48 : g_enemy.y - enemy_h() - 4, buf, (Color){255, 236, 140, 255});
                shakeAmp = isBoss ? 4.0f : 3.0f;
                enTarget = TL.e.b;     /* HP musuh baru tampil tepat saat pukulan mengenai */
            } else {
                fx_burst(g_enemy.x, g_enemy.y - enemy_h() * 0.5f, (Color){240, 200, 80, 255}, 14, 110);
            }
        }
        if (TL.hit) {
            float d = t - 0.26f;
            enemyOx = TL.e.type == GFX_EV_PLAYER_ATTACK ? 8.0f * expf(-d * 9) : 0;
            if (d > 0.26f && g_enemy.st == ANIM_HURT && !g_enemy.dead) g_enemy.st = ANIM_IDLE;
        }
        break;
    case GFX_EV_ENEMY_ATTACK: {
        float lunge = (sprE == SPR_NAGA) ? 40 : (isBoss ? 70 : 120), hit = isBoss ? 0.42f : 0.38f;
        Color tc; int fxid; float sc;
        if (t < 0.30f)      { g_enemy.st = ANIM_WINDUP; enemyOx = 6 * (t / 0.30f); }
        else if (t < 0.46f) { g_enemy.st = ANIM_STRIKE; enemyOx = lerpf(6, -lunge, (t - 0.30f) / 0.12f); }
        else                { g_enemy.st = t < 0.55f ? ANIM_STRIKE : ANIM_IDLE; enemyOx = lerpf(-lunge, 0, (t - 0.5f) / 0.35f); }
        if (!TL.hit && t >= hit) {
            TL.hit = 1;
            tint_for_enemy(&tc, &fxid, &sc);
            g_hero.st = ANIM_HURT; g_hero.flash = 1; g_hero.flashCol = (Color){255, 60, 60, 255};
            fx_sheet(fxid, g_hero.x + 6, g_hero.y - 30, 0, tc, sc);
            fx_burst(g_hero.x, g_hero.y - 30, (Color){255, 80, 80, 255}, 12, 100);
            snprintf(buf, sizeof buf, "-%d", TL.e.a);
            fx_float_text(g_hero.x, g_hero.y - 78, buf, (Color){255, 110, 110, 255});
            shakeAmp = isBoss ? 7.0f : 4.0f; redFlash = isBoss ? 0.35f : 0.2f;
            plTarget = v->p.stat[STAT_KESEHATAN];   /* HP pemain baru tampil saat terkena */
        }
        if (TL.hit) {
            float d = t - hit;
            heroOx = -9.0f * expf(-d * 8);
            if (d > 0.3f && g_hero.st == ANIM_HURT && !g_hero.dead) g_hero.st = ANIM_IDLE;
        }
        break; }
    case GFX_EV_ENEMY_DEATH:
        if (t < 0.12f) { g_enemy.flash = 1; g_enemy.flashCol = WHITE; }
        if (!TL.hit && t >= 0.12f) { TL.hit = 1; actor_start_death(&g_enemy, TL.dur - 0.12f); }
        while (isBoss && TL.hit2 < 9 && TL.hit2 * 0.2f <= t) {
            int k = TL.hit2++;
            fx_burst(g_enemy.x + (float)((k * 37) % 70 - 35), g_enemy.y - 20 - (float)((k * 23) % 90),
                     sprE == SPR_NAGA ? (Color){255, 150, 60, 255} : (Color){230, 230, 255, 255}, 12, 120);
            shakeAmp = 4.0f;
        }
        break;
    case GFX_EV_PLAYER_DEATH:
        if (!TL.hit && t >= 0.05f) { TL.hit = 1; actor_start_death(&g_hero, TL.dur - 0.05f); shakeAmp = 2; }
        blackout = clamp01((t - 0.5f) / 1.0f) * 0.55f;
        break;
    case GFX_EV_POTION: {
        static const Color pc[3] = {{110, 230, 140, 255}, {255, 160, 60, 255}, {170, 120, 240, 255}};
        int k = TL.e.a >= 0 && TL.e.a < 3 ? TL.e.a : 0;
        if (!TL.hit) {
            TL.hit = 1; g_hero.flash = 0.9f; g_hero.flashCol = pc[k];
            fx_sheet(FX_HEAL, g_hero.x, g_hero.y - 30, 0, pc[k], 1.3f);
        }
        if (t >= 0.2f) plTarget = v->p.stat[STAT_KESEHATAN];
        break; }
    case GFX_EV_FLEE:
        g_hero.st = ANIM_WINDUP;
        heroOx = -(t / 0.55f) * 240.0f; g_hero.alpha = 1 - clamp01(t / 0.55f);
        break;
    case GFX_EV_BOSS_INTRO:
        if (!TL.hit) { TL.hit = 1; redFlash = 0.5f; shakeAmp = 5; }
        slideOx = 300.0f * (1 - clamp01(t / 1.0f)) * (1 - clamp01(t / 1.0f)) * 1.0f;
        break;
    default: break;   /* ASSESS, TALK: hanya ikon di draw */
    }
    if (TL.t >= TL.dur) tl_finish();
}

void battle_ui_update(const GfxView *v, float dt, int paused) {
    GfxEvent e;
    if (paused) return;
    uiTime += dt;
    if (v->battle && v->battleSerial != curBattle) begin_battle(v);
    if (!TL.active && gfxb_event_peek(&e) && e.serial != lastEv) tl_start(&e);
    if (!TL.active && v->battle) { plTarget = v->p.stat[STAT_KESEHATAN]; enTarget = v->enemyHp; }
    step_timeline(v, dt);
    /* masuknya musuh (non-boss); boss ditahan sampai event BOSS_INTRO, dengan pengaman waktu */
    if (v->battle && !(TL.active && TL.e.type == GFX_EV_BOSS_INTRO)) {
        if (holdSlide) { introWait -= dt; if (introWait <= 0) holdSlide = 0; }
        else if (slideOx > 0) { slideOx -= dt * 520.0f; if (slideOx < 0) slideOx = 0; }
    }
    g_hero.ox = heroOx; g_enemy.ox = enemyOx + (v->battle ? slideOx : 0);
    actor_update(&g_hero, dt);
    if (v->battle) actor_update(&g_enemy, dt);
    if (plTrail > (float)plTarget) { plTrail -= 45.0f * dt; if (plTrail < (float)plTarget) plTrail = (float)plTarget; } else plTrail = (float)plTarget;
    if (enTrail > (float)enTarget) { enTrail -= 45.0f * dt; if (enTrail < (float)enTarget) enTrail = (float)enTarget; } else enTrail = (float)enTarget;
    if (shakeAmp > 0) { shakeAmp -= dt * 14.0f; if (shakeAmp < 0) shakeAmp = 0; }
    if (redFlash > 0) { redFlash -= dt * 1.6f; if (redFlash < 0) redFlash = 0; }
    if (!v->battle) blackout = 0;
}

/* ---------------------------------------------------------------- gambar */
static void shadow(int cx, int y, int w) {
    DrawRectangle(cx - w / 2 + w / 6, y - 1, w - w / 3, 1, Fade(BLACK, 0.35f));
    DrawRectangle(cx - w / 2, y, w, 2, Fade(BLACK, 0.45f));
    DrawRectangle(cx - w / 2 + w / 6, y + 2, w - w / 3, 1, Fade(BLACK, 0.35f));
}

static void icon2x(int id, int x, int y) {
    if (id < 0 || id >= g_iconCount) return;
    DrawTexturePro(g_icons, (Rectangle){(float)(id * 16), 0, 16, 16}, (Rectangle){(float)x, (float)y, 32, 32}, (Vector2){0, 0}, 0, WHITE);
}

static void upper(char *dst, const char *src, size_t n) {
    size_t i; for (i = 0; i + 1 < n && src[i]; i++) dst[i] = (char)toupper((unsigned char)src[i]); dst[i] = 0;
}

static int bg_for(const GfxView *v) {
    if (v->enemyKind == GFX_TARGET_BOSS) return v->bossTier == 0 ? BG_B_FOREST : (v->bossTier == 1 ? BG_B_ROAD : BG_B_CLIFF);
    return (sprE == SPR_SERIGALA || sprE == SPR_BERUANG) ? BG_B_FOREST : BG_B_ROAD;
}

static const char *kondisi_txt(int k) {
    switch (k) { case 1: return "Terluka"; case 2: return "Sakit"; case 3: return "Kesulitan"; case 0: return "Normal"; default: return "???"; }
}

static void draw_enemy_panel(const GfxView *v) {
    char nm[48], num[24]; int bx, bw;
    if (!hasBar) {   /* pedagang: bukan musuh, tanpa HP bar */
        ui_panel(400, 8, 230, 34);
        ui_text_shadow(v->enemyName, 410, 14, ui_fs(), C_TEXT);
        ui_text_shadow(TextFormat("Kondisi: %s", kondisi_txt(v->enemyStatus)), 410, 27, ui_fs(), v->enemyStatus < 0 ? C_DIM : C_GOLD);
        return;
    }
    snprintf(num, sizeof num, "%d/%d", enTarget < 0 ? 0 : enTarget, v->enemyHpMax);
    if (isBoss) {
        upper(nm, v->enemyName, sizeof nm);
        ui_panel_c(110, 6, 420, 50, (Color){150, 46, 56, 255});
        ui_title(nm, VW / 2, 10, 2, (Color){255, 214, 190, 255}, (Color){130, 30, 40, 255});
        bw = 396; bx = 122;
        ui_bar(bx, 37, bw - 40, 9, (float)enTarget, (float)v->enemyHpMax, enTrail, C_RED);
        ui_text_shadow(num, bx + bw - 34, 36, ui_fs(), C_TEXT);
        ui_text_shadow(TextFormat("Kondisi: %s", kondisi_txt(v->enemyStatus)), 122, 46, ui_fs() - 2 > 6 ? ui_fs() - 2 : 8, v->enemyStatus < 0 ? C_DIM : C_GOLD);
    } else {
        ui_panel(360, 8, 270, 40);
        ui_text_shadow(v->enemyName, 370, 13, ui_fs(), C_TEXT);
        ui_text_shadow(TextFormat("Kondisi: %s", kondisi_txt(v->enemyStatus)), 500, 13, ui_fs(), v->enemyStatus < 0 ? C_DIM : C_GOLD);
        ui_bar(370, 28, 190, 9, (float)enTarget, (float)v->enemyHpMax, enTrail, C_RED);
        ui_text_shadow(num, 566, 27, ui_fs(), C_TEXT);
    }
}

static void draw_player_panel(const GfxView *v) {
    const Player *p = &v->p; int x = 6, y = 232, i, nw;
    char num[24];
    static const int eqIco[3] = {ICO_SWORD, ICO_ARMOR, ICO_AMULET};
    static const int poIco[3] = {ICO_POTION_R, ICO_POTION_O, ICO_POTION_G};
    ui_panel(x, y, 206, 122);
    ui_text_shadow("KAMU", x + 8, y + 6, ui_fs(), C_GOLD);
    ui_text_shadow(TextFormat("Umur %d", p->umur), x + 206 - 8 - ui_text_w(TextFormat("Umur %d", p->umur), ui_fs()), y + 6, ui_fs(), C_DIM);
    snprintf(num, sizeof num, "%d/100", p->stat[STAT_KESEHATAN] < 0 ? 0 : p->stat[STAT_KESEHATAN]);
    nw = ui_text_w("100/100", ui_fs());
    ui_icon(ICO_HEART, x + 6, y + 20);
    ui_bar(x + 26, y + 23, 206 - 26 - 10 - nw - 6, 9, (float)plTarget, 100, plTrail, C_RED);
    ui_text_shadow(num, x + 206 - 8 - ui_text_w(num, ui_fs()), y + 22, ui_fs(), C_TEXT);
    snprintf(num, sizeof num, "%d/100", p->stat[STAT_MENTAL]);
    ui_icon(ICO_MIND, x + 6, y + 38);
    ui_bar(x + 26, y + 41, 206 - 26 - 10 - nw - 6, 9, (float)p->stat[STAT_MENTAL], 100, (float)p->stat[STAT_MENTAL], C_VIOLET);
    ui_text_shadow(num, x + 206 - 8 - ui_text_w(num, ui_fs()), y + 40, ui_fs(), C_TEXT);
    for (i = 0; i < 3; i++) {
        int ex = x + 8 + i * 64;
        ui_icon(eqIco[i], ex, y + 58);
        ui_text_shadow(p->levelEq[i] >= 0 ? TextFormat("Lv%d", p->levelEq[i]) : "-", ex + 18, y + 62, ui_fs(), p->levelEq[i] >= 0 ? C_TEXT : C_DIM);
    }
    for (i = 0; i < 3; i++) {
        int px = x + 8 + i * 64;
        ui_icon(poIco[i], px, y + 78);
        ui_text_shadow(TextFormat("x%d", p->ramuan[i]), px + 18, y + 82, ui_fs(), p->ramuan[i] > 0 ? C_TEXT : C_DIM);
    }
    ui_icon(ICO_KARMA, x + 8, y + 99);
    ui_text_shadow(TextFormat("Karma %+d", p->karma), x + 26, y + 103, ui_fs(), C_TEXT);
    if (p->buffDmg)   ui_text_shadow("ATK+", x + 110, y + 103, ui_fs(), (Color){255, 170, 70, 255});
    if (p->buffKarma) ui_text_shadow("LUCK", x + 150, y + 103, ui_fs(), C_GREEN);
}

static void label_of(const char *opt, char *out, size_t n) {
    size_t i = 0;
    while (opt[i] && opt[i] != ' ' && opt[i] != '(' && i + 1 < n) { out[i] = opt[i]; i++; }
    out[i] = 0;
}

static void draw_buttons(const GfxView *v, const MenuState *m, int active) {
    static const int ico[5] = {ICO_SWORD, ICO_TALK, ICO_POTION_R, ICO_EYE, ICO_BOOTS};
    int i, x0 = 217, y = 304, w = 80, h = 24;
    for (i = 0; i < 5 && i < v->optCount; i++) {
        int x = x0 + i * (w + 4), sel = (i == m->sel) && active; char lb[16];
        int dim = isBoss && (i == 1 || i == 4);   /* boss: negosiasi & kabur tetap bisa dipilih, tapi diberi tanda */
        label_of(v->opt[i], lb, sizeof lb);
        ui_panel_c(x, y, w, h, sel ? C_BORDER2 : C_BORDER);
        if (sel) DrawRectangle(x + 3, y + 3, w - 6, h - 6, (Color){92, 46, 60, 255});
        ui_icon(ico[i], x + 6, y + 4);
        ui_text_shadow(lb, x + 25, y + 7, ui_fs(), sel ? C_GOLD : (!active || dim ? C_DIM : C_TEXT));
        if (sel) {   /* jiwa kecil yang memantul, gaya Undertale */
            int by = y - 9 + (int)(sinf(uiTime * 9) * 1.5f);
            DrawRectangle(x + w / 2 - 3, by, 6, 4, C_RED); DrawRectangle(x + w / 2 - 2, by + 4, 4, 2, C_RED); DrawRectangle(x + w / 2 - 1, by + 6, 2, 1, C_RED);
        }
    }
}

void battle_ui_draw(const GfxView *v, MenuState *m, int menuActive, int promptReady) {
    Actor aura; int main_menu = (v->promptKind == 1 && v->optCount == 5 && !strncmp(v->opt[0], "Serang", 6));
    int sx = 0, sy = 0;
    float ax, ay;
    if (shakeAmp > 0) { sx = (int)(sinf(uiTime * 97) * shakeAmp); sy = (int)(cosf(uiTime * 83) * shakeAmp * 0.6f); }
    draw_bg(bg_for(v));
    fx_draw_mist(isBoss ? 1.4f : 1.0f);
    shadow((int)g_enemy.x + (int)g_enemy.ox, GROUND_Y + 1, enemy_w() * 3 / 4);
    shadow((int)g_hero.x + (int)g_hero.ox, GROUND_Y + 1, 30);
    g_hero.ox += sx; g_hero.oy = (float)sy; g_enemy.ox += sx; g_enemy.oy = (float)sy;
    aura = g_enemy;
    ax = 0.10f + 0.07f * sinf(uiTime * 3);
    ay = isBoss ? 1 : 0;
    if (ay > 0 && !g_enemy.dead) {   /* aura berdenyut di sekeliling siluet boss */
        Color ac = sprE == SPR_NAGA ? (Color){255, 120, 40, 255} : (sprE == SPR_ALFA ? (Color){110, 200, 255, 255} : (Color){255, 60, 60, 255});
        actor_draw_additive(&aura, ac, ax, -2, 0); actor_draw_additive(&aura, ac, ax, 2, 0);
        actor_draw_additive(&aura, ac, ax, 0, -2); actor_draw_additive(&aura, ac, ax, 0, 2);
    }
    actor_draw(&g_enemy);
    actor_draw(&g_hero);
    g_hero.ox -= sx; g_hero.oy = 0; g_enemy.ox -= sx; g_enemy.oy = 0;
    if (TL.active && TL.e.type == GFX_EV_ASSESS) icon2x(ICO_EYE, (int)g_enemy.x - 16, (int)(g_enemy.y - enemy_h()) - 30 + (int)(sinf(uiTime * 10) * 2));
    if (TL.active && TL.e.type == GFX_EV_TALK)   icon2x(ICO_TALK, (int)g_hero.x - 4, (int)(g_hero.y - 90) + (int)(sinf(uiTime * 10) * 2));
    fx_draw_particles();
    fx_draw_overlays();
    DrawRectangleGradientV(0, 214, VW, 18, Fade(BLACK, 0.0f), Fade(BLACK, 0.55f));
    DrawRectangle(0, 232, VW, 128, Fade(BLACK, 0.55f));

    draw_enemy_panel(v);
    draw_player_panel(v);
    if (v->promptKind == 1 && !main_menu) {            /* submenu (ramuan, dll.) */
        ui_panel(216, 232, 418, 122);
        ui_menu_vertical(v, m, 230, 242, 392, 104, menuActive, uiTime);
    } else {
        ui_panel(216, 232, 418, 66);
        dialog_draw(v, 224, 237, 402, 56, ui_fs());
        if (main_menu) draw_buttons(v, m, menuActive);
        else if (v->promptKind == 2 && promptReady) {
            if (((int)(uiTime * 2)) % 2 == 0) ui_text_shadow("[Enter] Lanjut", 640 - 12 - ui_text_w("[Enter] Lanjut", ui_fs()), 306, ui_fs(), C_GOLD);
        }
        if (main_menu)
            ui_text_shadow("Panah/WASD: pilih   Enter/Z: konfirmasi", 217, 334, ui_fs(), C_DIM);
    }
}

void battle_ui_draw_overlay(const GfxView *v) {
    if (redFlash > 0) DrawRectangle(0, 0, VW, VH, Fade((Color){200, 20, 30, 255}, redFlash * 0.6f));
    if (blackout > 0) DrawRectangle(0, 0, VW, VH, Fade(BLACK, blackout));
    if (TL.active && TL.e.type == GFX_EV_BOSS_INTRO) {   /* spanduk perkenalan boss */
        float t = TL.t, k = clamp01(t / 0.3f) * clamp01((TL.dur - t) / 0.3f);
        float a = clamp01((t - 0.5f) / 0.4f) * clamp01((TL.dur - t) / 0.3f);
        int bar = (int)(46 * k);
        char nm[48];
        DrawRectangle(0, 0, VW, bar, BLACK); DrawRectangle(0, VH - bar, VW, bar, BLACK);
        if (a > 0) {
            upper(nm, v->enemyName, sizeof nm);
            ui_title(nm, VW / 2, 150, 4, Fade((Color){255, 224, 200, 255}, a), Fade((Color){140, 30, 40, 255}, a));
        }
    }
}
