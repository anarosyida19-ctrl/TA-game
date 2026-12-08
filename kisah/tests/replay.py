#!/usr/bin/env python3
"""Replay dump perintah gambar dari stub raylib -> PNG 640x360 (verifikasi visual layout tanpa raylib)."""
import sys, os, numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_tex = {}; _font = {}

def tex(p):
    if not os.path.isabs(p): p = os.path.join(ROOT, p)
    if p not in _tex:
        _tex[p] = Image.open(p).convert("RGBA") if os.path.exists(p) else Image.new("RGBA", (64, 64), (255, 0, 255, 255))
    return _tex[p]

def font(sz):
    sz = max(6, int(round(sz)))
    if sz not in _font: _font[sz] = ImageFont.load_default(size=sz)
    return _font[sz]

def parse(path):
    frames, cur = {}, None
    for ln in open(path, encoding="utf-8", errors="replace"):
        ln = ln.rstrip("\n")
        if ln.startswith("F "): cur = int(ln[2:]); frames[cur] = []
        elif cur is not None and ln: frames[cur].append(ln)
    return frames

def render(cmds, W=640, H=360):
    img = Image.new("RGBA", (W, H), (0, 0, 0, 255))
    for ln in cmds:
        c = ln[0]
        if c == "R":
            x, y, w, h, r, g, b, a = map(int, ln.split()[1:9])
            if w <= 0 or h <= 0: continue
            ov = Image.new("RGBA", (w, h), (r, g, b, a)); img.alpha_composite(ov, (x, y)) if 0 <= x and 0 <= y and x + w <= W and y + h <= H else img.paste(Image.alpha_composite(img.crop((x, y, x + w, y + h)), ov), (x, y))
        elif c == "G":
            x, y, w, h, r1, g1, b1, a1, r2, g2, b2, a2 = map(int, ln.split()[1:13])
            if w <= 0 or h <= 0: continue
            t = np.linspace(0, 1, h)[:, None, None]
            c1 = np.array([r1, g1, b1, a1], float); c2 = np.array([r2, g2, b2, a2], float)
            arr = (c1 + (c2 - c1) * t) * np.ones((1, w, 1))
            ov = Image.fromarray(arr.astype(np.uint8), "RGBA")
            img.paste(Image.alpha_composite(img.crop((x, y, x + w, y + h)), ov), (x, y))
        elif c == "T":
            p = ln.split(); path = p[1]; v = list(map(float, p[2:]))
            sx, sy, sw, sh, dx, dy, dw, dh, ox, oy, rot, r, g, b, a, bl = v
            t = tex(path); flip = sw < 0; sw_ = abs(sw)
            if dw <= 0 or dh <= 0 or sw_ <= 0 or sh <= 0: continue
            crop = t.crop((int(sx), int(sy), int(sx + sw_), int(sy + sh)))
            if flip: crop = crop.transpose(Image.FLIP_LEFT_RIGHT)
            crop = crop.resize((max(1, int(dw)), max(1, int(dh))), Image.NEAREST)
            arr = np.array(crop).astype(float)
            arr[:, :, 0] *= r / 255; arr[:, :, 1] *= g / 255; arr[:, :, 2] *= b / 255; arr[:, :, 3] *= a / 255
            crop = Image.fromarray(arr.astype(np.uint8), "RGBA")
            if abs(rot) > 0.01:
                S = int(max(dw, dh) * 2 + 4); canvas = Image.new("RGBA", (S, S), (0, 0, 0, 0))
                canvas.paste(crop, (S // 2 - int(ox), S // 2 - int(oy)))
                canvas = canvas.rotate(-rot, center=(S // 2, S // 2), resample=Image.NEAREST)
                px, py = int(dx - S // 2), int(dy - S // 2); crop = canvas
            else:
                px, py = int(dx - ox), int(dy - oy)
            if bl == 1:   # additif
                x0, y0 = max(px, 0), max(py, 0); x1, y1 = min(px + crop.width, W), min(py + crop.height, H)
                if x1 <= x0 or y1 <= y0: continue
                cc = np.array(crop.crop((x0 - px, y0 - py, x1 - px, y1 - py))).astype(float)
                base = np.array(img.crop((x0, y0, x1, y1))).astype(float)
                base[:, :, :3] = np.minimum(255, base[:, :, :3] + cc[:, :, :3] * cc[:, :, 3:4] / 255)
                img.paste(Image.fromarray(base.astype(np.uint8), "RGBA"), (x0, y0))
            else:
                layer = Image.new("RGBA", (W, H), (0, 0, 0, 0)); layer.paste(crop, (px, py)); img.alpha_composite(layer)
        elif c == "S":
            p = ln.split(" ", 8); x, y, sz = float(p[1]), float(p[2]), float(p[3]); r, g, b, a = map(int, p[4:8]); txt = p[8] if len(p) > 8 else ""
            ov = Image.new("RGBA", (W, H), (0, 0, 0, 0)); ImageDraw.Draw(ov).text((x, y), txt, font=font(sz * 0.95), fill=(r, g, b, a)); img.alpha_composite(ov)
    return img

if __name__ == "__main__":
    dump, out = sys.argv[1], sys.argv[2]
    frames = parse(dump); want = [int(x) for x in sys.argv[3:]] or sorted(frames)[:6]
    for f in want:
        k = min(frames, key=lambda z: abs(z - f))
        render(frames[k]).convert("RGB").save(f"{out}_{k}.png"); print("frame", k, len(frames[k]), "cmds")
