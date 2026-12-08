/* render.c — jendela, render-texture 640x360 (pixel art), skala bilangan bulat, loop utama & jeda. */
#include <stdio.h>
#include <math.h>
#include "gfx_ui.h"

static RenderTexture2D g_rt;

void render_init(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Kisah di Tanah Perbatasan");
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL);                 /* Esc dipakai untuk kembali/jeda, bukan keluar */
    SetTargetFPS(60);
    g_rt = LoadRenderTexture(VW, VH);
    SetTextureFilter(g_rt.texture, TEXTURE_FILTER_POINT);   /* nearest-neighbor: tidak blur */
}
void render_shutdown(void) { UnloadRenderTexture(g_rt); CloseWindow(); }

void render_begin(void) { BeginTextureMode(g_rt); ClearBackground(BLACK); }

void render_end(void) {
    float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
    float s = fminf(sw / VW, sh / VH), w, h;
    if (s >= 1.0f) s = floorf(s);         /* integer scaling bila memungkinkan; rasio 16:9 selalu dijaga */
    w = VW * s; h = VH * s;
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(g_rt.texture, (Rectangle){0, 0, (float)VW, -(float)VH},
                   (Rectangle){floorf((sw - w) / 2), floorf((sh - h) / 2), w, h}, (Vector2){0, 0}, 0, WHITE);
    EndDrawing();
}

static void draw_pause(int sel) {
    static const char *items[3] = {"Lanjutkan", "Menu Utama", "Keluar ke Desktop"};
    int i;
    DrawRectangle(0, 0, VW, VH, Fade(BLACK, 0.6f));
    ui_panel(210, 110, 220, 120);
    ui_text_center("JEDA", VW / 2, 120, ui_fs() * 2, C_GOLD);
    for (i = 0; i < 3; i++) {
        ui_text_center(items[i], VW / 2, 156 + i * 20, ui_fs(), i == sel ? C_GOLD : C_TEXT);
        if (i == sel) ui_icon(ICO_ARROW, VW / 2 - ui_text_w(items[i], ui_fs()) / 2 - 20, 152 + i * 20);
    }
}

int gfx_run(void) {
    enum { S_TITLE, S_GAME } state = S_TITLE;
    int paused = 0, pauseSel = 0, quit = 0;
    static GfxView v;   /* besar: jangan di stack */

    render_init();
    art_load();
    ui_init();
    fx_init();
    title_reset();

    while (!WindowShouldClose() && !quit) {
        float dt = GetFrameTime();
        Input in = ui_poll_input(), none = {0, 0, 0, 0, 0, 0};
        if (dt > 0.05f) dt = 0.05f;                  /* animasi tidak meloncat saat lag */
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();

        if (state == S_TITLE) {
            int a = title_update(&in, dt);
            if (a == 1) { game_ui_reset(); if (gfxb_start()) { state = S_GAME; paused = 0; } }
            else if (a == 2) quit = 1;
            render_begin(); title_draw(); render_end();
        } else {
            gfxb_snapshot(&v);
            if (paused) {
                if (in.up)   pauseSel = (pauseSel + 2) % 3;
                if (in.down) pauseSel = (pauseSel + 1) % 3;
                if (in.back) paused = 0;
                else if (in.ok) {
                    if (pauseSel == 0) paused = 0;
                    else if (pauseSel == 1) { gfxb_abort(); state = S_TITLE; paused = 0; title_reset(); }
                    else quit = 1;
                }
            } else if (in.back && !game_ui_cancel_option(&v)) { paused = 1; pauseSel = 0; in = none; }
            if (state == S_GAME) {
                game_ui_update(&v, paused ? &none : &in, dt, paused);
                render_begin(); game_ui_draw(&v); if (paused) draw_pause(pauseSel); render_end();
                if (v.finished && !v.promptKind && !battle_ui_busy()) { gfxb_abort(); state = S_TITLE; title_reset(); }
            } else { render_begin(); title_draw(); render_end(); }
        }
    }
    gfxb_abort();            /* hentikan thread game dengan aman */
    art_unload();            /* semua tekstur dilepas tepat sekali */
    ui_shutdown();
    render_shutdown();
    return 0;
}
