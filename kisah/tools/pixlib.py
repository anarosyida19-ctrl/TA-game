"""Helper menggambar pixel art tanpa antialias (Pillow + numpy)."""
import math
import numpy as np
from PIL import Image, ImageDraw


def shade(c, f):
    """f>1 lebih terang, f<1 lebih gelap."""
    if f >= 1:
        return tuple(int(min(255, v + (255 - v) * (f - 1))) for v in c[:3])
    return tuple(int(v * f) for v in c[:3])


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.img)

    def poly(self, pts, col):
        self.d.polygon([(int(round(x)), int(round(y))) for x, y in pts], fill=col + (255,))

    def rect(self, x0, y0, x1, y1, col):
        self.d.rectangle([int(round(x0)), int(round(y0)), int(round(x1)), int(round(y1))], fill=col + (255,))

    def ell(self, x0, y0, x1, y1, col):
        self.d.ellipse([int(round(x0)), int(round(y0)), int(round(x1)), int(round(y1))], fill=col + (255,))

    def line(self, p0, p1, col, w=1):
        self.d.line([(int(round(p0[0])), int(round(p0[1]))), (int(round(p1[0])), int(round(p1[1])))],
                    fill=col + (255,), width=w)

    def px(self, x, y, col):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.img.putpixel((int(x), int(y)), col + (255,))

    def limb(self, p0, p1, w, col):
        """Segmen tebal (lengan/kaki/ekor) sebagai polygon agar tetap tegas."""
        dx, dy = p1[0] - p0[0], p1[1] - p0[1]
        L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L * w / 2, dx / L * w / 2
        self.poly([(p0[0] + nx, p0[1] + ny), (p1[0] + nx, p1[1] + ny),
                   (p1[0] - nx, p1[1] - ny), (p0[0] - nx, p0[1] - ny)], col)


def finish(cv, outline=(14, 10, 20), rim=True, rim_amt=0.28):
    """Beri rim-light (kiri-atas) + bayangan (kanan-bawah) + outline 1px otomatis."""
    a = np.array(cv.img).astype(np.int32)
    h, w = a.shape[:2]
    alpha = a[:, :, 3] > 0
    pad = np.pad(alpha, 1)
    if rim:
        ul = ~pad[0:h, 0:w]            # tetangga kiri-atas kosong
        dr = ~pad[2:h + 2, 2:w + 2]    # tetangga kanan-bawah kosong
        up = ~pad[0:h, 1:w + 1]
        lit = alpha & (ul | up)
        shd = alpha & dr & ~lit
        for ch in range(3):
            c = a[:, :, ch]
            c[lit] = np.minimum(255, c[lit] + (255 - c[lit]) * rim_amt)
            c[shd] = (c[shd] * (1 - rim_amt)).astype(np.int32)
    nb = (pad[0:h, 1:w + 1] | pad[2:h + 2, 1:w + 1] | pad[1:h + 1, 0:w] | pad[1:h + 1, 2:w + 2])
    edge = nb & ~alpha
    a[edge] = (outline[0], outline[1], outline[2], 255)
    return Image.fromarray(a.astype(np.uint8), "RGBA")


def sheet(frames):
    w, h = frames[0].size
    out = Image.new("RGBA", (w * len(frames), h), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        out.paste(f, (i * w, 0))
    return out


# ---------- Latar ----------
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0


def dither_gradient(w, h, top, bot, levels=10, y0=0, y1=None):
    """Gradasi vertikal diposterisasi dengan ordered dithering (tampak 'pixel art')."""
    y1 = h if y1 is None else y1
    ys = np.clip((np.arange(h) - y0) / max(1, (y1 - y0)), 0, 1)[:, None] * np.ones((1, w))
    xs = np.arange(w)[None, :]
    th = BAYER[np.arange(h)[:, None] % 4, xs % 4]
    q = np.floor(ys * (levels - 1) + th) / (levels - 1)
    q = np.clip(q, 0, 1)
    out = np.zeros((h, w, 3))
    for c in range(3):
        out[:, :, c] = top[c] + (bot[c] - top[c]) * q
    return out.astype(np.uint8)


def to_img(arr):
    return Image.fromarray(arr, "RGB").convert("RGBA")
