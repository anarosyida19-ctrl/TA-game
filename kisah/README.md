# Kisah di Tanah Perbatasan — Edisi Grafis (RPG 2D Pixel Art, Dark Fantasy)

Versi grafis dari proyek C **V0.0.0.3**, memakai **raylib**. Logika game asli (stat, combat, RNG, toko, ending)
**tidak diubah**; yang ditambahkan hanya lapisan presentasi.

## Status pengujian (jujur)
| Diuji | Cara | Hasil |
|---|---|---|
| Logika game identik dengan aslinya | `make test`: build konsol ASLI vs build jembatan grafis, seed & jawaban sama, bandingkan transkrip byte-per-byte | **70/70 transkrip identik** (40 acak + 30 "pemain waras", termasuk boss) |
| Ekstraksi menu dari teks | frontend headless memeriksa tiap prompt | 0 error |
| Kode frontend (render, animasi, UI) | dikompilasi `-Wall -Wextra` dan **dijalankan** melawan *stub* raylib + bot input, di bawah AddressSanitizer + UBSan; seluruh boss, ending, kematian, jeda | 0 warning, 0 error memori. (1 bug nyata ditemukan & diperbaiki: pointer Player menggantung) |
| Tata letak | screenshot dari stub (`tests/replay.py`) diperiksa manual | tidak ada teks/UI keluar layar |
| **Jendela raylib asli di Windows** | **BELUM diuji** (sandbox tanpa internet & tanpa raylib) | tolong verifikasi di mesin Anda |

Kemungkinan perbedaan saat pertama jalan di raylib asli: lebar font bawaan raylib sedikit berbeda dari stub (teks dibungkus
berdasar ukuran nyata, jadi aman), dan warna/animasi mungkin perlu penyetelan halus.

## Persyaratan & build (Windows)
1. Compiler MinGW-w64 modern (disarankan **w64devkit**; GCC 4.9 Dev-C++ lama tidak cukup untuk raylib).
2. raylib 5.x untuk MinGW-w64: https://github.com/raysan5/raylib/releases (`raylib-5.x_win64_mingw-w64.zip`). Ekstrak ke `C:/raylib/raylib` (berisi `include/` dan `lib/libraylib.a`).
3. Di folder proyek: `make` (atau `make RAYLIB=D:/jalan/ke/raylib`). Hasil: `KisahTanahPerbatasan.exe`. Jalankan dari folder proyek (agar `assets/` ketemu).
   `make release` = tanpa jendela konsol. Perintah manual setara:
   `gcc -std=gnu99 -O2 -DGFX -Isrc -Isrc/gfx -IC:/raylib/raylib/include src/*.c src/gfx/*.c -o game.exe -LC:/raylib/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -pthread`
4. `make console` membangun versi konsol tanpa raylib (perilaku sama dengan V0.0.0.3).

## Kontrol
Panah / WASD pilih · Enter / Z / Spasi konfirmasi & lewati teks · Esc / X kembali (di toko = Keluar; selain itu membuka Jeda) · F11 layar penuh. Satu tombol = satu aksi.

## Struktur
```
src/            kode game asli (action, combat, player, shop, ending, game, outcome, util, main) + hook kecil
src/gfx/        gfx_bridge.c (jembatan I/O thread)  render.c  ui.c  scene_ui.c  battle_ui.c  animation.c  fx.c  *.h
assets/         sprites/ (sheet 8 karakter), backgrounds/ (10), ui/icons.png, fx/, assets.cfg, fonts/ (opsional)
tools/          gen_assets.py chars.py pixlib.py  (pembuat pixel art; ORIGINAL, bukan salinan referensi)
tests/          run_parity.py, headless_frontend.c, raylib_stub/, replay.py
original_V0.0.0.3/   salinan kode asli untuk uji paritas
```
Resolusi internal 640×360 → render-texture, filter *point*, skala bilangan bulat (letterbox, rasio 16:9 dijaga).

## Cara kerja integrasi
Game berjalan di **thread terpisah**; `printf/bacaAngka/tungguEnter/bersihkanLayar` dialihkan (`util.h`/`util.c`) ke `gfx_bridge.c`.
Daftar "N. teks" di akhir log otomatis jadi menu. Hook `gfx_event(...)` di `combat.c`/`player.c` hanya **memberi tahu** UI
(serangan, hit, mati, ramuan, kabur…); logika **menunggu** animasi selesai sehingga **satu aksi = satu perhitungan damage**
dan HP di layar berubah tepat saat pukulan mengenai. Frontend tidak pernah menyentuh state/RNG game
(efek visual memakai PRNG sendiri, tidak memakai `rand()`).

## Fungsi/berkas yang diubah di kode asli
- `util.h`: `#include "gfx.h"` (mengalihkan `printf` hanya di build `-DGFX`). `util.c`: 3 fungsi I/O punya versi GFX.
- `ending.c`: tambah `#include "util.h"`. `main.c`: titik masuk GFX (+ seed opsional `KP_SEED`).
- `game.c`: 6 hook scene/ending + **teks prolog dibuat lebih kelam** (satu-satunya perubahan konten).
- `action.c`: toko/pandai besi dibungkus `gfx_push/pop`. `player.c`: 1 event ramuan.
- `combat.c`: hook event (`gfx_battle_begin/end`, `gfx_event`, `gfx_battle_status`) — tanpa perubahan rumus.
- Build konsol: semua hook menjadi no-op (macro kosong).
- Tambahan UI: jeda "[Enter] Lanjut" di akhir tiap pertarungan agar hasil bisa dibaca (hanya di build GFX).

## Yang TIDAK ada (karena tidak ada di game asli)
Save/Load, Settings, nama karakter, sistem dialog bercabang/potret. Karena itu menu utama hanya: Permainan Baru, Kontrol, Keluar.

## Batasan yang diketahui
- Pixel art dibuat prosedural lewat skrip: konsisten & unik per karakter, tetapi bukan sekualitas seniman manusia. Semua sprite
  bisa diganti: timpa PNG di `assets/` dan sesuaikan `assets/assets.cfg` (ukuran frame, jumlah idle, gaya mati).
  Urutan frame sheet: idle×4, windup, strike, hurt; animasi mati dilakukan lewat kode.
- Font memakai font bitmap bawaan raylib. Untuk font pixel kustom (mis. lisensi OFL) taruh `assets/fonts/pixel.ttf`.
- Tidak ada audio (game asli tidak punya audio).
- Hook debug `KP_DEBUG_AGE` hanya aktif jika dikompilasi dengan `-DGFX_DEBUG` (bukan di build biasa).
