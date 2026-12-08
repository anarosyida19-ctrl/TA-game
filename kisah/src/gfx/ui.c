/* ui.c — font, input, panel, bar, ikon, pembungkus teks, menu vertikal. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "gfx_ui.h"

static Font g_font;
static int  g_customFont = 0;
static int  g_fs = 10;

static const char *asset_path(const char *rel);

void ui_init(void) {
    const char *p = asset_path("fonts/pixel.ttf");
    g_font = GetFontDefault();
    if (FileExists(p)) {   /* font pixel opsional: letakkan pixel.ttf di assets/fonts/ */
        Font f = LoadFontEx(p, 8, NULL, 0);
        if (f.texture.id != 0) { g_font = f; g_customFont = 1; g_fs = 8; }
    }
    SetTextureFilter(g_font.texture, TEXTURE_FILTER_POINT);
}
void ui_shutdown(void) { if (g_customFont) UnloadFont(g_font); }
int  ui_fs(void) { return g_fs; }
int  ui_clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* ---- path aset: cwd dulu, lalu folder executable ---- */
static const char *asset_path(const char *rel) {
    const char *a = TextFormat("assets/%s", rel);
    if (FileExists(a)) return a;
    return TextFormat("%sassets/%s", GetApplicationDirectory(), rel);
}
const char *gfx_asset_path(const char *rel) { return asset_path(rel); }

/* ---- input: satu tombol = satu aksi (hanya tepi-tekan) ---- */
Input ui_poll_input(void) {
    Input in;
    in.up    = IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W);
    in.down  = IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S);
    in.left  = IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A);
    in.right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
    in.ok    = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_SPACE);
    in.back  = IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_X);
    return in;
}

/* ---- teks ---- */
static float spacing_for(int size) { return size >= 10 ? (float)(size / 10) : 1.0f; }
int ui_text_w(const char *s, int size) { return (int)MeasureTextEx(g_font, s, (float)size, spacing_for(size)).x; }
void ui_text(const char *s, int x, int y, int size, Color c) {
    DrawTextEx(g_font, s, (Vector2){(float)x, (float)y}, (float)size, spacing_for(size), c);
}
void ui_text_shadow(const char *s, int x, int y, int size, Color c) {
    ui_text(s, x + 1, y + 1, size, (Color){0, 0, 0, 220});
    ui_text(s, x, y, size, c);
}
void ui_text_center(const char *s, int cx, int y, int size, Color c) {
    ui_text_shadow(s, cx - ui_text_w(s, size) / 2, y, size, c);
}
/* judul dekoratif: font diperbesar kelipatan bulat + kontur */
void ui_title(const char *s, int cx, int y, int scale, Color c, Color shade) {
    int size = g_fs * scale, x = cx - ui_text_w(s, size) / 2, dx, dy;
    for (dy = -scale; dy <= scale; dy += scale)
        for (dx = -scale; dx <= scale; dx += scale)
            if (dx || dy) ui_text(s, x + dx, y + dy, size, (Color){6, 4, 10, 255});
    ui_text(s, x + scale, y + scale, size, shade);
    ui_text(s, x, y, size, c);
}

/* ---- panel & bar ---- */
void ui_panel_c(int x, int y, int w, int h, Color border) {
    DrawRectangle(x + 2, y + 2, w - 4, h - 4, C_PANEL);
    DrawRectangle(x + 1, y, w - 2, 1, C_INK);          DrawRectangle(x + 1, y + h - 1, w - 2, 1, C_INK);
    DrawRectangle(x, y + 1, 1, h - 2, C_INK);          DrawRectangle(x + w - 1, y + 1, 1, h - 2, C_INK);
    DrawRectangle(x + 2, y + 1, w - 4, 1, border);     DrawRectangle(x + 2, y + h - 2, w - 4, 1, border);
    DrawRectangle(x + 1, y + 2, 1, h - 4, border);     DrawRectangle(x + w - 2, y + 2, 1, h - 4, border);
    DrawRectangle(x + 3, y + 2, w - 6, 1, (Color){36, 28, 44, 255});
    DrawRectangle(x + 2, y + 2, 2, 2, C_BORDER2);      DrawRectangle(x + w - 4, y + 2, 2, 2, C_BORDER2);
    DrawRectangle(x + 2, y + h - 4, 2, 2, C_BORDER2);  DrawRectangle(x + w - 4, y + h - 4, 2, 2, C_BORDER2);
}
void ui_panel(int x, int y, int w, int h) { ui_panel_c(x, y, w, h, C_BORDER); }

/* v = nilai sebenarnya, shown = nilai yang sedang dianimasikan (jejak damage). */
void ui_bar(int x, int y, int w, int h, float v, float vmax, float shown, Color fg) {
    float fv, fs; int wv, ws;
    if (vmax < 1) vmax = 1;
    fv = v < 0 ? 0 : (v > vmax ? 1 : v / vmax);
    fs = shown < 0 ? 0 : (shown > vmax ? 1 : shown / vmax);
    DrawRectangle(x - 1, y - 1, w + 2, h + 2, C_INK);
    DrawRectangle(x, y, w, h, (Color){38, 30, 44, 255});
    wv = (int)(w * fv + 0.5f); ws = (int)(w * fs + 0.5f);
    if (ws > wv) DrawRectangle(x + wv, y, ws - wv, h, (Color){236, 226, 206, 255});   /* jejak damage */
    if (wv > 0) {
        DrawRectangle(x, y, wv, h, fg);
        DrawRectangle(x, y, wv, 1, (Color){255, 255, 255, 90});
        DrawRectangle(x, y + h - 1, wv, 1, (Color){0, 0, 0, 80});
    }
}
void ui_icon(int id, int x, int y) {
    if (g_icons.id == 0 || id < 0 || id >= g_iconCount) return;
    DrawTexturePro(g_icons, (Rectangle){(float)(id * 16), 0, 16, 16}, (Rectangle){(float)x, (float)y, 16, 16}, (Vector2){0, 0}, 0, WHITE);
}

/* ---- pembungkus teks dengan lebar terukur (tidak ada teks terpotong) ---- */
static int push_row(WrapRow *rows, int n, int maxrows, const char *s, int abs) {
    if (n >= maxrows) return n;
    strncpy(rows[n].s, s, GFXB_LINE - 1); rows[n].s[GFXB_LINE - 1] = 0;
    rows[n].abs = abs; rows[n].blank = (s[0] == 0);
    return n + 1;
}
int ui_wrap(const char *text, int maxw, int size, WrapRow *rows, int maxrows, int absIdx) {
    char line[GFXB_LINE], trial[GFXB_LINE * 2], word[GFXB_LINE];
    int n = 0, ll = 0; const char *p = text;
    line[0] = 0;
    if (text[0] == 0) return push_row(rows, n, maxrows, "", absIdx);
    while (*p) {
        const char *q = p; int wl;
        while (*q && *q != ' ') q++;
        wl = (int)(q - p); if (wl > GFXB_LINE - 1) wl = GFXB_LINE - 1;
        memcpy(word, p, (size_t)wl); word[wl] = 0;
        snprintf(trial, sizeof trial, ll ? "%s %s" : "%s%s", line, word);
        if (ui_text_w(trial, size) <= maxw) {
            strncpy(line, trial, GFXB_LINE - 1); line[GFXB_LINE - 1] = 0; ll = (int)strlen(line);
        } else {
            if (ll) { n = push_row(rows, n, maxrows, line, absIdx); line[0] = 0; ll = 0; }
            /* kata lebih lebar dari baris: potong per karakter */
            while (ui_text_w(word, size) > maxw && strlen(word) > 1) {
                int k = (int)strlen(word) - 1; char tmp[GFXB_LINE];
                while (k > 1) { memcpy(tmp, word, (size_t)k); tmp[k] = 0; if (ui_text_w(tmp, size) <= maxw) break; k--; }
                memcpy(tmp, word, (size_t)k); tmp[k] = 0;
                n = push_row(rows, n, maxrows, tmp, absIdx);
                memmove(word, word + k, strlen(word + k) + 1);
            }
            strncpy(line, word, GFXB_LINE - 1); line[GFXB_LINE - 1] = 0; ll = (int)strlen(line);
        }
        p = q; while (*p == ' ') p++;
    }
    if (ll) n = push_row(rows, n, maxrows, line, absIdx);
    return n;
}

/* ---- menu vertikal ---- */
void ui_menu_vertical(const GfxView *v, MenuState *m, int x, int y, int w, int h, int active, float t) {
    WrapRow rows[GFXB_MAX_OPT][3]; int cnt[GFXB_MAX_OPT], hts[GFXB_MAX_OPT], i, lh = 11, total = 0;
    int textw = w - 22, top, yy, selTop = 0, selBot = 0;
    for (i = 0; i < v->optCount; i++) {
        cnt[i] = ui_wrap(v->opt[i], textw, ui_fs(), rows[i], 3, 0);
        if (cnt[i] < 1) cnt[i] = 1;
        hts[i] = cnt[i] * lh + 3; total += hts[i];
    }
    m->sel = ui_clampi(m->sel, 0, v->optCount > 0 ? v->optCount - 1 : 0);
    for (i = 0, yy = 0; i < v->optCount; i++) { if (i == m->sel) { selTop = yy; selBot = yy + hts[i]; } yy += hts[i]; }
    /* scroll agar opsi terpilih selalu terlihat */
    if (selTop < m->scroll) m->scroll = selTop;
    if (selBot > m->scroll + h) m->scroll = selBot - h;
    if (total <= h) m->scroll = 0;
    top = m->scroll;
    for (i = 0, yy = 0; i < v->optCount; i++) {
        int ry = y + yy - top, r;
        if (yy + hts[i] > top && yy < top + h) {
            if (ry >= y && ry + hts[i] <= y + h) {
                int sel = (i == m->sel);
                if (sel && active) {
                    DrawRectangle(x - 3, ry - 1, w - 2, hts[i], (Color){70, 40, 52, 255});
                    DrawRectangle(x - 3, ry - 1, 2, hts[i], C_GOLD);
                    ui_icon(ICO_ARROW, x - 1 + (int)(sinf(t * 10) * 1.5f), ry + (hts[i] - 16) / 2 - 1);
                }
                for (r = 0; r < cnt[i]; r++)
                    ui_text_shadow(rows[i][r].s, x + 14, ry + r * lh, ui_fs(),
                                   sel && active ? C_GOLD : (active ? C_TEXT : C_DIM));
            }
        }
        yy += hts[i];
    }
    if (total > h) {   /* indikator scroll */
        if (top > 0) DrawRectangle(x + w - 12, y - 2, 6, 2, C_GOLD);
        if (top + h < total) DrawRectangle(x + w - 12, y + h, 6, 2, C_GOLD);
    }
}
