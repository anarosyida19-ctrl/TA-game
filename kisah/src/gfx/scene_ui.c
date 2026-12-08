/* scene_ui.c — dialog (teks bertahap), HUD, layar narasi/toko/pandai besi, prolog, ending, menu utama.
 * Hanya membaca snapshot GfxView; satu-satunya "aksi" ke game adalah gfxb_answer(). */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "gfx_ui.h"

static struct {
    unsigned revealedAbs; float chars, acc;
    MenuState menu; unsigned lastPrompt; int lastCount, lastScene;
    float lockout, fade, t;
    unsigned lastSceneSerial;
    float shown[JUMLAH_STAT]; int prev[JUMLAH_STAT]; int hasPrev;
} U;

void game_ui_reset(void) {
    memset(&U, 0, sizeof U);
    U.fade = 1; U.lastScene = -1;
    battle_ui_reset();
    fx_init();
}

/* ------------------------------------------------------------ dialog */
int dialog_typing(const GfxView *v) { return U.revealedAbs < v->logSerial; }

void dialog_update(const GfxView *v, float dt, int skip) {
    unsigned first = v->logSerial - (unsigned)v->logCount;
    float cps = (v->scene == GFX_SC_PROLOG || v->scene == GFX_SC_ENDING) ? 150.0f : 90.0f;
    if (U.revealedAbs > v->logSerial) { U.revealedAbs = v->logSerial; U.chars = 0; }   /* log dipangkas / dibersihkan */
    if (U.revealedAbs < first) { U.revealedAbs = first; U.chars = 0; }
    if (skip) { U.revealedAbs = v->logSerial; U.chars = 0; U.acc = 0; return; }
    U.acc += dt * cps;
    while (U.revealedAbs < v->logSerial) {
        const char *s = v->log[U.revealedAbs - first]; int len = (int)strlen(s);
        if ((int)U.chars < len) { if (U.acc < 1) break; U.chars += 1; U.acc -= 1; }
        else { U.revealedAbs++; U.chars = 0; }
    }
    if (U.revealedAbs >= v->logSerial) U.acc = 0;
}

void dialog_draw(const GfxView *v, int x, int y, int w, int h, int size) {
    static WrapRow rows[160]; static int shownLen[160];
    int n = 0, i, lh = size + 1, first = (int)(v->logSerial - (unsigned)v->logCount), start = v->logCount > 20 ? v->logCount - 20 : 0;
    int total = 0, from;
    for (i = start; i < v->logCount && n < 150; i++) {
        unsigned abs = (unsigned)(first + i); int k, got, budget;
        if (abs > U.revealedAbs) break;                       /* belum sampai baris ini */
        got = ui_wrap(v->log[i], w, size, rows + n, 160 - n, (int)abs);
        budget = abs == U.revealedAbs ? (int)U.chars : 1 << 20;
        for (k = 0; k < got; k++) {
            int len = (int)strlen(rows[n + k].s), show = budget < len ? (budget < 0 ? 0 : budget) : len;
            shownLen[n + k] = show; budget -= len + 1;
        }
        n += got;
    }
    /* tampilkan baris terakhir yang muat (menggulung otomatis seperti log) */
    from = n;
    while (from > 0) {
        int rh = rows[from - 1].blank ? 5 : lh;
        if (total + rh > h) break;
        total += rh; from--;
    }
    {
        int yy = y;
        for (i = from; i < n; i++) {
            if (rows[i].blank) { yy += 5; continue; }
            if (shownLen[i] > 0) {
                char tmp[GFXB_LINE]; memcpy(tmp, rows[i].s, (size_t)shownLen[i]); tmp[shownLen[i]] = 0;
                ui_text_shadow(tmp, x, yy, size, C_TEXT);
            }
            yy += lh;
        }
    }
}

/* ------------------------------------------------------------ HUD */
void draw_stat_hud(const GfxView *v) {
    static const int ico[JUMLAH_STAT] = {ICO_HEART, ICO_MIND, ICO_COIN, ICO_STAR};
    static const Color col[JUMLAH_STAT] = {{212, 58, 68, 255}, {160, 104, 224, 255}, {232, 186, 62, 255}, {88, 156, 236, 255}};
    static const int eqIco[3] = {ICO_SWORD, ICO_ARMOR, ICO_AMULET};
    static const int poIco[3] = {ICO_POTION_R, ICO_POTION_O, ICO_POTION_G};
    const Player *p = &v->p; int i;
    ui_panel(4, 4, 632, 44);
    ui_text_shadow("UMUR", 12, 8, ui_fs(), C_DIM);
    ui_text_shadow(TextFormat("%d", p->umur), 12, 20, ui_fs() * 2, C_GOLD);
    for (i = 0; i < JUMLAH_STAT; i++) {
        int x = 66 + i * 140;
        ui_icon(ico[i], x, 7);
        ui_bar(x + 18, 11, 82, 8, (float)p->stat[i], 100, U.shown[i], col[i]);
        ui_text_shadow(TextFormat("%d", p->stat[i]), x + 104, 9, ui_fs(), C_TEXT);
    }
    ui_icon(ICO_ENERGY, 66, 27);
    ui_text_shadow(TextFormat("%d/%d", p->energi, p->energiMaks), 84, 31, ui_fs(), p->energi > 0 ? C_TEXT : C_DIM);
    ui_icon(ICO_KARMA, 140, 27);
    ui_text_shadow(TextFormat("%+d", p->karma), 158, 31, ui_fs(), C_TEXT);
    for (i = 0; i < 3; i++) {
        int x = 214 + i * 46;
        ui_icon(poIco[i], x, 27);
        ui_text_shadow(TextFormat("x%d", p->ramuan[i]), x + 17, 31, ui_fs(), p->ramuan[i] > 0 ? C_TEXT : C_DIM);
    }
    for (i = 0; i < 3; i++) {
        int x = 358 + i * 52;
        ui_icon(eqIco[i], x, 27);
        ui_text_shadow(p->levelEq[i] >= 0 ? TextFormat("Lv%d", p->levelEq[i]) : "-", x + 17, 31, ui_fs(), p->levelEq[i] >= 0 ? C_TEXT : C_DIM);
    }
    if (p->bonusEnergi > 0) ui_text_shadow(TextFormat("Latih +%d", p->bonusEnergi), 520, 31, ui_fs(), C_GREEN);
    if (p->buffKarma > 0)   ui_text_shadow("LUCK", 590, 31, ui_fs(), C_GREEN);
}

/* ------------------------------------------------------------ util tampilan */
static void shadow_ellipse(int cx, int y, int w) {
    DrawRectangle(cx - w / 2 + w / 6, y - 1, w - w / 3, 1, Fade(BLACK, 0.35f));
    DrawRectangle(cx - w / 2, y, w, 2, Fade(BLACK, 0.45f));
}

static void prompt_hint(const GfxView *v, int ready, int x, int y, int w) {
    if (v->promptKind == 2 && ready && ((int)(U.t * 2)) % 2 == 0)
        ui_text_center("[Enter] Lanjut", x + w / 2, y, ui_fs(), C_GOLD);
}

static void draw_narrative(const GfxView *v, int ready) {
    int sc = v->scene, bg, shop = (sc == GFX_SC_SHOP || sc == GFX_SC_SMITH);
    int logW = shop ? 226 : 388, menuX = shop ? 238 : 400, menuW = shop ? 396 : 234, py = 226, ph = 128;
    bg = sc == GFX_SC_SHOP ? BG_SHOP : (sc == GFX_SC_SMITH ? BG_SMITH : (sc == GFX_SC_RANDOM ? BG_FOREST : BG_VILLAGE));
    draw_bg(bg);
    fx_draw_mist(0.8f);
    shadow_ellipse((int)g_hero.x, 215, 30);
    actor_draw(&g_hero);
    fx_draw_particles();
    fx_draw_overlays();
    DrawRectangleGradientV(0, 190, VW, 36, Fade(BLACK, 0), Fade(BLACK, 0.6f));
    DrawRectangle(0, 226, VW, 134, Fade(BLACK, 0.6f));
    draw_stat_hud(v);
    ui_panel(6, py, logW, ph);
    if (v->header[0]) {
        ui_text_shadow(v->header, 14, py + 6, ui_fs(), C_GOLD);
        DrawRectangle(12, py + 18, logW - 12, 1, C_BORDER);
        dialog_draw(v, 14, py + 23, logW - 20, ph - 28, ui_fs());
    } else dialog_draw(v, 14, py + 8, logW - 20, ph - 14, ui_fs());
    ui_panel(menuX, py, menuW, ph);
    if (v->promptKind == 1) ui_menu_vertical(v, &U.menu, menuX + 10, py + 8, menuW - 20, ph - 16, ready, U.t);
    else prompt_hint(v, ready, menuX, py + ph / 2 - 5, menuW);
}

static void draw_card(const GfxView *v, int ready) {
    int ending = (v->scene == GFX_SC_ENDING), good = v->ending >= 4, scale = 3, i;
    Color tc = ending ? (good ? C_GOLD : (Color){220, 60, 70, 255}) : C_GOLD;
    Color sh = ending ? (good ? (Color){150, 100, 30, 255} : (Color){110, 20, 34, 255}) : (Color){120, 70, 40, 255};
    draw_bg_dim(ending ? (good ? BG_END_GOOD : BG_END_BAD) : BG_FOREST, ending ? 0.15f : 0.35f);
    fx_draw_mist(1.0f);
    fx_draw_particles();
    ui_panel_c(40, 20, 560, 256, ending && !good ? (Color){150, 46, 56, 255} : C_BORDER);
    if (v->header[0]) {
        if (ui_text_w(v->header, ui_fs() * 3) > 520) scale = 2;
        ui_title(v->header, VW / 2, 32, scale, tc, sh);
        DrawRectangle(70, 32 + ui_fs() * scale + 10, 500, 1, C_BORDER);
    }
    dialog_draw(v, 62, 82, 516, ending ? 150 : 186, ui_fs());
    if (ending) {   /* ringkasan akhir hidup, dari data Player sebenarnya */
        static const int ico[JUMLAH_STAT] = {ICO_HEART, ICO_MIND, ICO_COIN, ICO_STAR};
        DrawRectangle(62, 238, 516, 1, C_BORDER);
        ui_text_shadow(TextFormat("Umur %d", v->p.umur), 66, 250, ui_fs(), C_GOLD);
        for (i = 0; i < JUMLAH_STAT; i++) {
            int x = 150 + i * 105;
            ui_icon(ico[i], x, 246);
            ui_text_shadow(TextFormat("%d", v->p.stat[i]), x + 20, 250, ui_fs(), C_TEXT);
        }
    }
    ui_panel(150, 288, 340, 52);
    if (v->promptKind == 1) ui_menu_vertical(v, &U.menu, 164, 296, 312, 38, ready, U.t);
    else prompt_hint(v, ready, 150, 308, 340);
}

/* ------------------------------------------------------------ update/draw utama */
int game_ui_cancel_option(const GfxView *v) {
    int i;
    if (v->promptKind != 1) return 0;
    for (i = v->optCount - 1; i >= 0; i--)
        if (!strncmp(v->opt[i], "Batal", 5) || !strncmp(v->opt[i], "Keluar", 6)) return i + 1;
    return 0;
}

static void on_scene_enter(const GfxView *v) {
    switch (v->scene) {
        case GFX_SC_PROLOG: fx_ambient(AMB_FOREST); break;
        case GFX_SC_DAY:    fx_ambient(AMB_VILLAGE); break;
        case GFX_SC_RANDOM: fx_ambient(AMB_FOREST); break;
        case GFX_SC_SHOP:   fx_ambient(AMB_DUST); break;
        case GFX_SC_SMITH:  fx_ambient(AMB_EMBER); break;
        case GFX_SC_ENDING: fx_ambient(v->ending >= 4 ? AMB_VILLAGE : AMB_ASH); break;
        default: break;   /* BATTLE diatur battle_ui */
    }
    if (v->scene != GFX_SC_BATTLE) actor_init(&g_hero, SPR_HERO, 110, 214, 0);
}

void game_ui_update(const GfxView *v, const Input *in, float dt, int paused) {
    int i, typing, ready, battleMain;
    if (!paused) {
        U.t += dt; fx_update(dt);
        if (U.fade > 0) { U.fade -= dt * 2.2f; if (U.fade < 0) U.fade = 0; }
    }
    if (v->sceneSerial != U.lastSceneSerial) { U.lastSceneSerial = v->sceneSerial; U.fade = 1; on_scene_enter(v); }
    battle_ui_update(v, dt, paused);

    /* popup perubahan stat (di luar combat; di combat damage sudah dianimasikan lewat event) */
    for (i = 0; i < JUMLAH_STAT; i++) {
        float tgt = (float)v->p.stat[i];
        if (!paused) U.shown[i] += (tgt - U.shown[i]) * (dt * 8 > 1 ? 1 : dt * 8);
        if (U.hasPrev && U.prev[i] != v->p.stat[i] && v->scene != GFX_SC_BATTLE && v->scene != GFX_SC_PROLOG && v->scene != GFX_SC_ENDING) {
            int d = v->p.stat[i] - U.prev[i];
            fx_float_text((float)(66 + i * 140 + 60), 50.0f, TextFormat("%+d", d), d > 0 ? C_GREEN : (Color){255, 110, 110, 255});
        }
        U.prev[i] = v->p.stat[i];
    }
    if (!U.hasPrev) { U.hasPrev = 1; for (i = 0; i < JUMLAH_STAT; i++) U.shown[i] = (float)v->p.stat[i]; }

    /* prompt baru: reset kursor (atau pertahankan bila menu yang sama diulang) */
    if (v->promptKind && v->promptSerial != U.lastPrompt) {
        U.lastPrompt = v->promptSerial; U.lockout = 0.18f;
        if (!(v->promptKind == 1 && v->optCount == U.lastCount && v->scene == U.lastScene)) { U.menu.sel = 0; U.menu.scroll = 0; }
        U.lastCount = v->promptKind == 1 ? v->optCount : -1; U.lastScene = v->scene;
    }
    if (U.lockout > 0 && !paused) U.lockout -= dt;

    typing = dialog_typing(v);
    dialog_update(v, paused ? 0 : dt, !paused && in->ok && typing);   /* Enter saat teks berjalan = lewati teks */
    typing = dialog_typing(v);
    ready = v->promptKind && !typing && U.lockout <= 0 && !battle_ui_busy() && !paused;
    battleMain = (v->scene == GFX_SC_BATTLE && v->promptKind == 1 && v->optCount == 5 && !strncmp(v->opt[0], "Serang", 6));

    if (ready) {
        if (v->promptKind == 1) {
            int n = v->optCount, back = game_ui_cancel_option(v);
            if (battleMain) {
                if (in->left || in->up)    U.menu.sel = ui_clampi(U.menu.sel - 1, 0, n - 1);
                if (in->right || in->down) U.menu.sel = ui_clampi(U.menu.sel + 1, 0, n - 1);
            } else {
                if (in->up)   U.menu.sel = (U.menu.sel + n - 1) % n;
                if (in->down) U.menu.sel = (U.menu.sel + 1) % n;
            }
            if (in->ok) gfxb_answer(v->optMin + ui_clampi(U.menu.sel, 0, n - 1));
            else if (in->back && back) gfxb_answer(v->optMin + back - 1);
        } else if (v->promptKind == 2 && in->ok) {
            gfxb_answer(1);
        }
    }
}

void game_ui_draw(const GfxView *v) {
    int typing = dialog_typing(v), ready = v->promptKind && !typing && U.lockout <= 0 && !battle_ui_busy();
    switch (v->scene) {
        case GFX_SC_BATTLE:
            battle_ui_draw(v, &U.menu, ready, ready);
            break;
        case GFX_SC_PROLOG: case GFX_SC_ENDING:
            draw_card(v, ready);
            break;
        default:
            draw_narrative(v, ready);
            break;
    }
    battle_ui_draw_overlay(v);
    if (U.fade > 0) DrawRectangle(0, 0, VW, VH, Fade(BLACK, U.fade));
}

/* ------------------------------------------------------------ menu utama */
static int tsel = 0, tcontrols = 0; static float tt = 0, tfade = 1;
static Actor tHero;

void title_reset(void) {
    tsel = 0; tcontrols = 0; tt = 0; tfade = 1;
    actor_init(&tHero, SPR_HERO, 150, 312, 0);
    fx_clear(); fx_ambient(AMB_FROST);
}

/* kembalikan 0 = tetap, 1 = permainan baru, 2 = keluar */
int title_update(const Input *in, float dt) {
    tt += dt; fx_update(dt); actor_update(&tHero, dt);
    if (tfade > 0) { tfade -= dt * 1.5f; if (tfade < 0) tfade = 0; }
    if (tcontrols) { if (in->ok || in->back) tcontrols = 0; return 0; }
    if (in->up)   tsel = (tsel + 2) % 3;
    if (in->down) tsel = (tsel + 1) % 3;
    if (in->ok) { if (tsel == 0) return 1; if (tsel == 1) tcontrols = 1; if (tsel == 2) return 2; }
    return 0;
}

void title_draw(void) {
    static const char *items[3] = {"Permainan Baru", "Kontrol", "Keluar"};
    int i;
    draw_bg(BG_TITLE);
    fx_draw_mist(1.2f);
    actor_draw(&tHero);
    fx_draw_particles();
    ui_title("KISAH DI", VW / 2, 30, 3, (Color){214, 206, 224, 255}, (Color){70, 50, 100, 255});
    ui_title("TANAH PERBATASAN", VW / 2, 66, 4, C_GOLD, (Color){150, 40, 50, 255});
    if (tcontrols) {
        static const char *ln[] = {"Panah / W A S D   : pindah pilihan", "Enter / Z / Spasi  : konfirmasi, lewati teks",
                                   "Esc / X            : kembali, atau jeda", "F11                : layar penuh"};
        ui_panel(150, 150, 340, 130);
        ui_text_center("KONTROL", VW / 2, 158, ui_fs(), C_GOLD);
        for (i = 0; i < 4; i++) ui_text_shadow(ln[i], 164, 180 + i * 16, ui_fs(), C_TEXT);
        ui_text_center("[Enter] kembali", VW / 2, 262, ui_fs(), C_DIM);
    } else {
        ui_panel(230, 190, 180, 92);
        for (i = 0; i < 3; i++) {
            int y = 204 + i * 24, sel = (i == tsel);
            ui_text_center(items[i], VW / 2, y, ui_fs(), sel ? C_GOLD : C_TEXT);
            if (sel) {
                int w = ui_text_w(items[i], ui_fs()) / 2 + 18 + (int)(sinf(tt * 8) * 1.5f);
                ui_icon(ICO_ARROW, VW / 2 - w - 8, y - 4);
            }
        }
    }
    ui_text_center("Panah/WASD: pilih    Enter/Z: konfirmasi    F11: layar penuh", VW / 2, 344, ui_fs(), C_DIM);
    if (tfade > 0) DrawRectangle(0, 0, VW, VH, Fade(BLACK, tfade));
}
