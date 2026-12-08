/* Implementasi stub: menjalankan loop game sungguhan dengan bot input + merekam perintah gambar. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <sys/stat.h>
#include "raylib.h"

static FILE *dump = NULL; static long frame = 0, maxFrames = 2000; static int inTex = 0, blend = 0, period = 9;
static char *paths[512]; static int npaths = 1; static int dumpEvery = 0; static int dumping = 0;
static int dumpFrom = -1, dumpTo = -1;
static unsigned long drawCalls = 0, maxCalls = 0;

void InitWindow(int w, int h, const char *t) { (void)w; (void)h; (void)t;
    if (getenv("KP_FRAMES")) maxFrames = atol(getenv("KP_FRAMES"));
    if (getenv("KP_BOT")) period = atoi(getenv("KP_BOT"));
    if (getenv("KP_DUMP")) { dump = fopen(getenv("KP_DUMP"), "w"); }
    if (getenv("KP_DUMP_EVERY")) dumpEvery = atoi(getenv("KP_DUMP_EVERY"));
    if (getenv("KP_DUMP_FROM")) { dumpFrom = atoi(getenv("KP_DUMP_FROM")); dumpTo = atoi(getenv("KP_DUMP_TO")); }
}
void CloseWindow(void) { if (dump) fclose(dump); fprintf(stderr, "[stub] frames=%ld maxDrawCallsPerFrame=%lu\n", frame, maxCalls); }
bool WindowShouldClose(void) { return frame >= maxFrames; }
void SetConfigFlags(unsigned int f) { (void)f; } void SetWindowMinSize(int w, int h) { (void)w; (void)h; }
void SetExitKey(int k) { (void)k; } void SetTargetFPS(int f) { (void)f; }
int GetScreenWidth(void) { return 1280; } int GetScreenHeight(void) { return 720; }
float GetFrameTime(void) { return 1.0f / 60.0f; } void ToggleFullscreen(void) {}
RenderTexture2D LoadRenderTexture(int w, int h) { RenderTexture r = {1, {1, w, h, 1, 0}, {0}}; return r; }
void UnloadRenderTexture(RenderTexture2D t) { (void)t; }
void BeginTextureMode(RenderTexture2D t) { (void)t; inTex = 1; drawCalls = 0;
    dumping = dump && ((dumpEvery && frame % dumpEvery == 0) || (dumpFrom >= 0 && frame >= dumpFrom && frame <= dumpTo));
    if (dumping) fprintf(dump, "F %ld\n", frame); }
void EndTextureMode(void) { inTex = 0; if (drawCalls > maxCalls) maxCalls = drawCalls; }
void BeginDrawing(void) {} void EndDrawing(void) { frame++; }
void ClearBackground(Color c) { (void)c; }
void BeginBlendMode(int m) { blend = m; } void EndBlendMode(void) { blend = 0; }
Texture2D LoadTexture(const char *f) {
    Texture2D t = {0}; FILE *fp = fopen(f, "rb"); unsigned char h[32];
    if (!fp) return t;
    if (fread(h, 1, 24, fp) == 24) { t.width = (h[16] << 24) | (h[17] << 16) | (h[18] << 8) | h[19]; t.height = (h[20] << 24) | (h[21] << 16) | (h[22] << 8) | h[23]; }
    fclose(fp); t.id = (unsigned)npaths; paths[npaths++] = strdup(f); return t;
}
void UnloadTexture(Texture2D t) { (void)t; } void SetTextureFilter(Texture2D t, int f) { (void)t; (void)f; }
Image GenImageColor(int w, int h, Color c) { Image i = {0}; i.width = w; i.height = h; (void)c; return i; }
Texture2D LoadTextureFromImage(Image i) { Texture2D t = {(unsigned)npaths, i.width, i.height, 1, 0}; paths[npaths++] = strdup("PLACEHOLDER"); return t; }
void UnloadImage(Image i) { (void)i; }
void DrawTexturePro(Texture2D t, Rectangle s, Rectangle d, Vector2 o, float rot, Color c) {
    drawCalls++;
    if (dumping && inTex) fprintf(dump, "T %s %g %g %g %g %g %g %g %g %g %g %g %d %d %d %d %d\n", t.id < (unsigned)npaths ? paths[t.id] : "?",
                                  s.x, s.y, s.width, s.height, d.x, d.y, d.width, d.height, o.x, o.y, rot, c.r, c.g, c.b, c.a, blend);
}
void DrawTexture(Texture2D t, int x, int y, Color c) { DrawTexturePro(t, (Rectangle){0, 0, (float)t.width, (float)t.height}, (Rectangle){(float)x, (float)y, (float)t.width, (float)t.height}, (Vector2){0, 0}, 0, c); }
void DrawRectangle(int x, int y, int w, int h, Color c) { drawCalls++; if (dumping && inTex) fprintf(dump, "R %d %d %d %d %d %d %d %d\n", x, y, w, h, c.r, c.g, c.b, c.a); }
void DrawRectangleGradientV(int x, int y, int w, int h, Color a, Color b) {
    drawCalls++; if (dumping && inTex) fprintf(dump, "G %d %d %d %d %d %d %d %d %d %d %d %d\n", x, y, w, h, a.r, a.g, a.b, a.a, b.r, b.g, b.b, b.a); }
Font GetFontDefault(void) { Font f = {10, 95, 0, {99, 1, 1, 1, 0}, 0, 0}; return f; }
Font LoadFontEx(const char *f, int s, int *cp, int n) { (void)f; (void)s; (void)cp; (void)n; Font r = {0}; return r; }
void UnloadFont(Font f) { (void)f; }
/* perkiraan KONSERVATIF lebar font default raylib: ~7px/karakter pada size 10 (nyata sekitar 6) */
Vector2 MeasureTextEx(Font f, const char *t, float size, float sp) { (void)f; return (Vector2){(float)strlen(t) * (size * 0.6f + sp), size}; }
void DrawTextEx(Font f, const char *t, Vector2 p, float size, float sp, Color c) {
    (void)f; (void)sp; drawCalls++; if (dumping && inTex) fprintf(dump, "S %g %g %g %d %d %d %d %s\n", p.x, p.y, size, c.r, c.g, c.b, c.a, t); }
bool FileExists(const char *p) { struct stat st; return stat(p, &st) == 0; }
const char *GetApplicationDirectory(void) { return "./"; }
const char *TextFormat(const char *fmt, ...) { static char buf[8][512]; static int i = 0; va_list ap; i = (i + 1) % 8; va_start(ap, fmt); vsnprintf(buf[i], 512, fmt, ap); va_end(ap); return buf[i]; }
/* Bot: ENTER tiap `period` frame; sesekali DOWN agar toko/pertarungan ikut terjangkau */
bool IsKeyPressed(int key) {
    if (key == KEY_ENTER) return frame > 0 && frame % period == 0;
    if (key == KEY_DOWN)  return frame % (period * 7) == period * 3;
    if (key == KEY_ESCAPE) return getenv("KP_ESC_AT") && frame == atol(getenv("KP_ESC_AT"));
    return false;
}
Color Fade(Color c, float a) { if (a < 0) a = 0; if (a > 1) a = 1; c.a = (unsigned char)(255 * a); return c; }
void TraceLog(int l, const char *t, ...) { va_list ap; (void)l; va_start(ap, t); fprintf(stderr, "[log] "); vfprintf(stderr, t, ap); fprintf(stderr, "\n"); va_end(ap); }
