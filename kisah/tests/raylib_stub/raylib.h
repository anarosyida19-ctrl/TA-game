/* STUB raylib (hanya untuk pengujian di sandbox tanpa raylib). Tanda tangan fungsi mengikuti raylib 5.x. */
#ifndef RAYLIB_STUB_H
#define RAYLIB_STUB_H
#include <stdbool.h>
typedef struct Color { unsigned char r, g, b, a; } Color;
typedef struct Vector2 { float x, y; } Vector2;
typedef struct Rectangle { float x, y, width, height; } Rectangle;
typedef struct Image { void *data; int width, height, mipmaps, format; } Image;
typedef struct Texture { unsigned int id; int width, height, mipmaps, format; } Texture, Texture2D;
typedef struct RenderTexture { unsigned int id; Texture texture; Texture depth; } RenderTexture, RenderTexture2D;
typedef struct Font { int baseSize, glyphCount, glyphPadding; Texture2D texture; void *recs; void *glyphs; } Font;
#define CLITERAL(t) (t)
#define WHITE CLITERAL(Color){255,255,255,255}
#define BLACK CLITERAL(Color){0,0,0,255}
enum { FLAG_VSYNC_HINT = 0x40, FLAG_WINDOW_RESIZABLE = 0x4 };
enum { TEXTURE_FILTER_POINT = 0 };
enum { BLEND_ALPHA = 0, BLEND_ADDITIVE = 1 };
enum { LOG_WARNING = 4 };
enum { KEY_NULL = 0, KEY_SPACE = 32, KEY_A = 65, KEY_D = 68, KEY_S = 83, KEY_W = 87, KEY_X = 88, KEY_Z = 90,
       KEY_ESCAPE = 256, KEY_ENTER = 257, KEY_RIGHT = 262, KEY_LEFT = 263, KEY_DOWN = 264, KEY_UP = 265, KEY_F11 = 300 };
void InitWindow(int w, int h, const char *title); void CloseWindow(void); bool WindowShouldClose(void);
void SetConfigFlags(unsigned int f); void SetWindowMinSize(int w, int h); void SetExitKey(int k); void SetTargetFPS(int fps);
int GetScreenWidth(void); int GetScreenHeight(void); float GetFrameTime(void); void ToggleFullscreen(void);
RenderTexture2D LoadRenderTexture(int w, int h); void UnloadRenderTexture(RenderTexture2D t);
void BeginTextureMode(RenderTexture2D t); void EndTextureMode(void); void BeginDrawing(void); void EndDrawing(void);
void ClearBackground(Color c); void BeginBlendMode(int m); void EndBlendMode(void);
Texture2D LoadTexture(const char *file); void UnloadTexture(Texture2D t); void SetTextureFilter(Texture2D t, int f);
Image GenImageColor(int w, int h, Color c); Texture2D LoadTextureFromImage(Image i); void UnloadImage(Image i);
void DrawTexture(Texture2D t, int x, int y, Color tint);
void DrawTexturePro(Texture2D t, Rectangle src, Rectangle dst, Vector2 origin, float rot, Color tint);
void DrawRectangle(int x, int y, int w, int h, Color c);
void DrawRectangleGradientV(int x, int y, int w, int h, Color c1, Color c2);
Font GetFontDefault(void); Font LoadFontEx(const char *f, int size, int *cp, int n); void UnloadFont(Font f);
Vector2 MeasureTextEx(Font f, const char *text, float size, float spacing);
void DrawTextEx(Font f, const char *text, Vector2 pos, float size, float spacing, Color c);
bool FileExists(const char *p); const char *GetApplicationDirectory(void); const char *TextFormat(const char *text, ...);
bool IsKeyPressed(int key); Color Fade(Color c, float a); void TraceLog(int level, const char *text, ...);
#endif
