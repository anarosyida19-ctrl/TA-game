"""Desain karakter & boss (pixel art prosedural, ORIGINAL). Setiap karakter punya siluet sendiri.
Urutan frame per sheet: idle x4, windup, strike, hurt."""
import math
from pixlib import Canvas, finish, sheet, shade, mix

OUT = (14, 10, 20)


def pol(a, r):
    return (math.cos(math.radians(a)) * r, math.sin(math.radians(a)) * r)


# ------------------------------------------------------------------ PEMAIN (48x64)
def hero(p):
    c = Canvas(48, 64)
    dy = p.get("dy", 0); sw = p.get("sway", 0); ln = p.get("lean", 0)
    hx, hy = p.get("hand", (35, 40)); sa = p.get("sword", 62)
    cl, cl2, cld = (78, 94, 136), (110, 130, 176), (44, 52, 82)
    scarf, leather, steel = (176, 46, 54), (118, 84, 52), (206, 216, 232)
    # jubah belakang
    c.poly([(17 + ln, 24 + dy), (31 + ln, 24 + dy), (34, 44), (33, 58), (13 - sw, 58), (14 - sw, 44)], cld)
    for i in range(4):  # tepi jubah compang-camping
        c.poly([(13 - sw + i * 5, 57), (16 - sw + i * 5, 57), (14.5 - sw + i * 5, 61)], cld)
    # kaki
    c.rect(19, 50, 24, 59, (58, 46, 44)); c.rect(26, 50, 31, 59, (58, 46, 44))
    c.rect(18, 58, 25, 61, (30, 24, 28)); c.rect(26, 58, 33, 61, (30, 24, 28))
    # badan
    c.poly([(18 + ln, 26 + dy), (31 + ln, 26 + dy), (33, 52), (17, 52)], cl)
    c.poly([(18 + ln, 26 + dy), (23 + ln, 26 + dy), (22, 52), (17, 52)], cl2)
    c.rect(17, 44, 33, 46, leather); c.rect(24, 44, 26, 46, (214, 174, 72))
    c.rect(17, 48, 33, 50, cl2)
    # syal
    c.rect(19 + ln, 25 + dy, 31 + ln, 28 + dy, scarf)
    c.poly([(19, 27 + dy), (13 - sw, 34), (16 - sw, 37), (22, 29 + dy)], scarf)
    # tudung
    c.ell(16 + ln, 8 + dy, 33 + ln, 27 + dy, cl)
    c.poly([(16 + ln, 15 + dy), (10 + ln - sw, 27 + dy), (20 + ln, 25 + dy)], cl)
    c.ell(22 + ln, 13 + dy, 33 + ln, 24 + dy, (22, 18, 30))
    c.rect(26 + ln, 18 + dy, 27 + ln, 19 + dy, (150, 236, 255)); c.rect(30 + ln, 18 + dy, 31 + ln, 19 + dy, (150, 236, 255))
    c.rect(25 + ln, 23 + dy, 30 + ln, 24 + dy, (214, 176, 150))
    # lengan + pedang
    c.limb((29 + ln, 29 + dy), (hx, hy), 5, cl2)
    tip = (hx + pol(sa, 19)[0], hy + pol(sa, 19)[1])
    gx, gy = pol(sa + 90, 4)
    c.limb((hx - pol(sa, 4)[0], hy - pol(sa, 4)[1]), (hx, hy), 3, leather)
    c.limb((hx, hy), tip, 3, steel)
    c.limb((hx + pol(sa, 2)[0], hy + pol(sa, 2)[1]), (tip[0] - pol(sa, 3)[0], tip[1] - pol(sa, 3)[1]), 1, (250, 252, 255))
    c.limb((hx - gx, hy - gy), (hx + gx, hy + gy), 2, (214, 174, 72))
    c.ell(hx - 2, hy - 2, hx + 2, hy + 2, (214, 176, 150))
    return finish(c, OUT)


HERO_POSES = [dict(dy=0, sway=0), dict(dy=0, sway=1), dict(dy=1, sway=2), dict(dy=1, sway=1),
              dict(dy=1, lean=-2, sway=3, hand=(28, 22), sword=-125),
              dict(dy=0, lean=3, sway=-2, hand=(40, 36), sword=8),
              dict(dy=0, lean=-4, sway=4, hand=(33, 44), sword=75)]


# ------------------------------------------------------------------ SERIGALA LAPAR (64x48)
def serigala(p):
    c = Canvas(64, 48)
    dy = p.get("dy", 0); hd = p.get("head", (0, 0)); jaw = p.get("jaw", 0); cr = p.get("crouch", 0)
    fur, fd, fl = (108, 110, 124), (64, 66, 82), (156, 158, 172)
    # ekor kurus
    c.limb((14, 22 + cr), (6, 17 + cr + dy), 4, fur); c.limb((6, 17 + cr + dy), (3, 10 + cr), 3, fd)
    # kaki belakang (jauh)
    c.limb((17, 27 + cr), (14, 41), 4, fd); c.rect(11, 41, 17, 44, fd)
    c.limb((38, 29 + cr), (39, 41), 4, fd); c.rect(36, 41, 42, 44, fd)
    # badan kurus
    c.poly([(12, 22 + cr), (20, 17 + cr + dy), (38, 17 + cr + dy), (45, 21 + cr), (45, 30 + cr), (35, 33 + cr), (20, 33 + cr), (12, 29 + cr)], fur)
    c.poly([(20, 33 + cr), (35, 33 + cr), (30, 36 + cr), (24, 36 + cr)], fd)
    for i in range(4):   # tulang rusuk terlihat (lapar)
        c.line((22 + i * 5, 22 + cr + dy), (23 + i * 5, 30 + cr), fd, 1)
    for i in range(6):   # bulu punggung runcing
        x = 16 + i * 5
        c.poly([(x, 18 + cr + dy), (x + 2, 14 + cr + dy), (x + 4, 18 + cr + dy)], fl)
    # kaki depan & belakang (dekat)
    c.limb((19, 28 + cr), (18, 41), 5, fur); c.rect(15, 41, 22, 44, fur)
    c.limb((42, 28 + cr), (43, 41), 5, fur); c.rect(40, 41, 47, 44, fur)
    # leher & kepala
    hx, hy = 38 + hd[0], 13 + cr + hd[1]
    c.poly([(35, 19 + cr), (43, 17 + cr), (hx + 8, hy + 8), (hx + 1, hy + 11)], fur)
    c.poly([(hx, hy), (hx + 9, hy - 2), (hx + 19, hy + 4), (hx + 20, hy + 8), (hx + 9, hy + 10), (hx, hy + 9)], fur)
    c.poly([(hx + 2, hy), (hx + 3, hy - 7), (hx + 8, hy - 1)], fd)
    c.poly([(hx + 11, hy + 8), (hx + 20, hy + 8 + jaw), (hx + 17, hy + 12 + jaw), (hx + 10, hy + 12)], (118, 30, 44) if jaw else fd)
    if jaw:
        for t in (13, 16, 19):
            c.poly([(hx + t, hy + 8), (hx + t + 1, hy + 11), (hx + t + 2, hy + 8)], (240, 236, 226))
    c.rect(hx + 10, hy + 3, hx + 12, hy + 4, (240, 204, 60))
    c.rect(hx + 19, hy + 5, hx + 20, hy + 6, (16, 12, 18))
    return finish(c, OUT)


SERIGALA_POSES = [dict(dy=0, head=(0, 0)), dict(dy=0, head=(1, 1)), dict(dy=1, head=(0, 2)), dict(dy=1, head=(-1, 1)),
                  dict(crouch=3, head=(-3, 3), jaw=0), dict(crouch=0, head=(5, 0), jaw=6), dict(crouch=-1, head=(-4, -2), jaw=2)]


# ------------------------------------------------------------------ BANDIT JALANAN (48x64)
def bandit(p):
    c = Canvas(48, 64)
    dy = p.get("dy", 0); ln = p.get("lean", 6); hx, hy = p.get("hand", (36, 40)); da = p.get("dag", 40)
    pants, boot, vest, shirt = (64, 54, 44), (38, 28, 24), (98, 74, 48), (160, 148, 124)
    band, skin = (170, 42, 42), (204, 164, 132)
    c.rect(18, 46, 24, 58, pants); c.rect(25, 46, 32, 58, pants)
    c.rect(16, 57, 25, 61, boot); c.rect(25, 57, 35, 61, boot)
    c.poly([(16 + ln, 25 + dy), (32 + ln, 25 + dy), (33, 48), (17, 48)], shirt)
    c.poly([(16 + ln, 25 + dy), (31 + ln, 25 + dy), (32, 47), (17, 47)], vest)
    c.line((24 + ln // 2, 26 + dy), (24, 46), shade(vest, 0.6), 1)
    c.rect(16, 43, 33, 45, (60, 40, 28)); c.rect(27, 44, 31, 49, (150, 104, 56))   # sabuk + kantong
    for i in range(3):   # kain compang-camping
        c.poly([(17 + i * 5, 47), (21 + i * 5, 47), (19 + i * 5, 52)], shirt)
    # kepala
    c.ell(18 + ln, 9 + dy, 31 + ln, 25 + dy, skin)
    c.poly([(17 + ln, 11 + dy), (20 + ln, 5 + dy), (26 + ln, 8 + dy), (32 + ln, 6 + dy), (32 + ln, 13 + dy)], (60, 42, 34))
    c.rect(17 + ln, 10 + dy, 32 + ln, 13 + dy, band)
    c.poly([(17 + ln, 11 + dy), (11 + ln, 16 + dy), (14 + ln, 17 + dy)], band)
    c.rect(18 + ln, 18 + dy, 31 + ln, 24 + dy, band)   # penutup wajah
    c.rect(22 + ln, 14 + dy, 24 + ln, 15 + dy, (255, 232, 120)); c.rect(27 + ln, 14 + dy, 29 + ln, 15 + dy, (255, 232, 120))
    c.line((21 + ln, 13 + dy), (25 + ln, 14 + dy), (30, 20, 20), 1); c.line((30 + ln, 13 + dy), (26 + ln, 14 + dy), (30, 20, 20), 1)
    # lengan belakang & depan + belati
    c.limb((19 + ln, 29 + dy), (16, 42), 4, shade(shirt, 0.8))
    c.limb((30 + ln, 29 + dy), (hx, hy), 5, shirt)
    tip = (hx + pol(da, 13)[0], hy + pol(da, 13)[1])
    c.limb((hx, hy), tip, 3, (200, 206, 220)); c.limb((hx - 1, hy), (hx + 1, hy), 3, (120, 80, 48))
    c.ell(hx - 2, hy - 2, hx + 2, hy + 2, skin)
    return finish(c, OUT)


BANDIT_POSES = [dict(dy=0), dict(dy=0, lean=7), dict(dy=1, lean=6), dict(dy=1, lean=5),
                dict(dy=1, lean=3, hand=(30, 20), dag=-60), dict(dy=0, lean=9, hand=(42, 38), dag=5),
                dict(dy=0, lean=1, hand=(32, 44), dag=60)]


# ------------------------------------------------------------------ PEDAGANG KELILING (48x64)
def pedagang(p):
    c = Canvas(48, 64)
    dy = p.get("dy", 0); sw = p.get("sway", 0); hx, hy = p.get("hand", (38, 38))
    coat, apron, boot = (46, 112, 116), (220, 206, 170), (66, 46, 34)
    wood, skin = (124, 88, 56), (214, 170, 140)
    # ransel besar
    c.rect(4, 17 + dy, 21, 49 + dy, wood); c.rect(4, 17 + dy, 21, 20 + dy, shade(wood, 1.25))
    c.ell(3, 10 + dy, 22, 22 + dy, (66, 132, 124))       # gulungan selimut
    c.ell(5, 38 + dy, 14, 47 + dy, (150, 154, 164))      # panci
    c.line((5, 38 + dy), (14, 38 + dy), (60, 62, 72), 1)
    c.line((9, 22 + dy), (22, 30), (60, 40, 28), 1); c.line((16, 22 + dy), (23, 40), (60, 40, 28), 1)
    # kaki
    c.rect(20, 52, 26, 59, (70, 60, 56)); c.rect(28, 52, 34, 59, (70, 60, 56))
    c.rect(19, 58, 27, 61, boot); c.rect(28, 58, 36, 61, boot)
    # mantel
    c.poly([(20, 24 + dy), (35, 24 + dy), (37, 54), (18, 54)], coat)
    c.poly([(23, 30 + dy), (33, 30 + dy), (34, 54), (22, 54)], apron)
    c.rect(20, 40, 36, 41, (110, 76, 44))
    # kepala
    c.ell(22, 12 + dy, 35, 28 + dy, skin)
    c.poly([(23, 22 + dy), (35, 22 + dy), (33, 33 + dy), (27, 35 + dy), (24, 30 + dy)], (226, 224, 218))   # janggut
    c.rect(29, 18 + dy, 30, 19 + dy, (30, 24, 28)); c.rect(33, 18 + dy, 34, 19 + dy, (30, 24, 28))
    # topi lebar
    c.ell(16, 10 + dy, 40, 16 + dy, (104, 72, 50)); c.poly([(21, 11 + dy), (24, 3 + dy), (33, 3 + dy), (36, 11 + dy)], (122, 86, 58))
    c.rect(22, 9 + dy, 35, 10 + dy, (170, 50, 50))
    # lengan + lentera
    c.limb((33, 30 + dy), (hx, hy), 5, coat)
    c.limb((hx + 1, hy), (hx + 1, hy + 4), 2, (96, 70, 44))
    c.rect(hx - 3, hy + 3, hx + 5, hy + 12, (255, 196, 84)); c.rect(hx - 4, hy + 2, hx + 6, hy + 3, (60, 44, 34)); c.rect(hx - 4, hy + 12, hx + 6, hy + 13, (60, 44, 34))
    c.rect(hx - 1, hy + 5, hx + 3, hy + 10, (255, 244, 170))
    c.ell(hx - 2, hy - 2, hx + 2, hy + 2, skin)
    return finish(c, OUT)


PEDAGANG_POSES = [dict(dy=0), dict(dy=0, hand=(38, 39)), dict(dy=1, hand=(38, 40)), dict(dy=1, hand=(38, 39)),
                  dict(dy=0, hand=(36, 34)), dict(dy=0, hand=(40, 38)), dict(dy=0, hand=(34, 42))]


# ------------------------------------------------------------------ BERUANG HUTAN (64x64)
def beruang(p):
    c = Canvas(64, 64)
    dy = p.get("dy", 0); aa = p.get("arm", 20); jaw = p.get("jaw", 0); lean = p.get("lean", 0)
    fur, fd, fl, claw = (112, 72, 46), (68, 42, 30), (156, 106, 70), (236, 230, 212)
    c.ell(14, 50, 30, 62, fd); c.ell(34, 50, 52, 62, fd)                     # kaki
    c.ell(12 + lean, 18 + dy, 54 + lean, 56 + dy, fur)                         # badan
    c.ell(22 + lean, 28 + dy, 46 + lean, 54 + dy, fl)                          # perut
    c.poly([(14 + lean, 24 + dy), (24 + lean, 14 + dy), (38 + lean, 16 + dy), (30 + lean, 26 + dy)], fur)   # punuk bahu
    for i in range(3):                                                       # bekas luka
        c.line((26 + i * 3 + lean, 32 + dy), (29 + i * 3 + lean, 42 + dy), (196, 150, 120), 1)
    # lengan
    for sx, sgn in ((16 + lean, -1), (50 + lean, 1)):
        a = aa if sgn > 0 else 180 - aa
        ex, ey = sx + pol(a, 16)[0], 30 + dy + pol(a, 16)[1]
        c.limb((sx, 30 + dy), (ex, ey), 9, fur)
        c.ell(ex - 5, ey - 5, ex + 5, ey + 5, fd)
        for k in (-3, 0, 3):
            cx, cy = pol(a + k * 6, 5)
            c.line((ex + cx, ey + cy), (ex + cx * 2.1, ey + cy * 2.1), claw, 1)
    # kepala
    c.ell(22 + lean, 5 + dy, 46 + lean, 29 + dy, fur)
    c.ell(21 + lean, 3 + dy, 28 + lean, 10 + dy, fd); c.ell(40 + lean, 3 + dy, 47 + lean, 10 + dy, fd)
    c.ell(32 + lean, 14 + dy, 52 + lean, 28 + dy, fl)
    c.rect(48 + lean, 16 + dy, 51 + lean, 19 + dy, (18, 12, 16))
    if jaw:
        c.poly([(34 + lean, 22 + dy), (50 + lean, 22 + dy), (48 + lean, 27 + jaw + dy), (36 + lean, 27 + jaw + dy)], (120, 30, 44))
        for x in (37, 41, 45):
            c.poly([(x + lean, 22 + dy), (x + 1 + lean, 25 + dy), (x + 2 + lean, 22 + dy)], (244, 240, 230))
    else:
        c.line((36 + lean, 24 + dy), (49 + lean, 24 + dy), fd, 1)
    c.rect(34 + lean, 11 + dy, 36 + lean, 13 + dy, (240, 176, 64)); c.rect(41 + lean, 11 + dy, 43 + lean, 13 + dy, (240, 176, 64))
    c.line((33 + lean, 9 + dy), (37 + lean, 11 + dy), (30, 20, 20), 1); c.line((44 + lean, 9 + dy), (40 + lean, 11 + dy), (30, 20, 20), 1)
    return finish(c, OUT)


BERUANG_POSES = [dict(dy=0, arm=35), dict(dy=0, arm=38), dict(dy=1, arm=40), dict(dy=1, arm=38),
                 dict(dy=-1, arm=-70, lean=-2), dict(dy=1, arm=55, lean=4, jaw=5), dict(dy=0, arm=60, lean=-3)]


# ------------------------------------------------------------------ KEPALA BANDIT — BOSS 2 (112x112)
def kepala(p):
    c = Canvas(112, 112)
    dy = p.get("dy", 0); sw = p.get("sway", 0); ln = p.get("ln", 0)
    hx, hy = p.get("hand", (88, 62)); ca = p.get("cleaver", 70)
    iron, irond, ironl = (84, 88, 106), (44, 46, 62), (130, 136, 158)
    crim, crimd, gold, skin = (156, 36, 46), (96, 22, 34), (216, 170, 66), (178, 124, 98)
    # jubah merah panjang
    c.poly([(30 + ln, 30 + dy), (72 + ln, 30 + dy), (82, 98), (88 - sw, 108), (22 - sw, 108), (28, 98)], crimd)
    c.poly([(34 + ln, 34 + dy), (46 + ln, 34 + dy), (44, 100), (26 - sw, 108), (24, 98)], crim)
    # kaki bersepatu baja
    c.rect(34, 78, 48, 104, irond); c.rect(54, 78, 70, 104, irond)
    c.rect(32, 100, 51, 110, iron); c.rect(53, 100, 74, 110, iron)
    c.rect(34, 84, 48, 88, ironl); c.rect(54, 84, 70, 88, ironl)
    # torso baja
    c.poly([(30 + ln, 34 + dy), (74 + ln, 34 + dy), (70, 80), (36, 80)], iron)
    c.poly([(30 + ln, 34 + dy), (46 + ln, 34 + dy), (44, 80), (36, 80)], ironl)
    c.poly([(40 + ln, 42 + dy), (64 + ln, 42 + dy), (60, 62 + dy), (44, 62 + dy)], irond)
    c.ell(47 + ln, 44 + dy, 57 + ln, 56 + dy, (226, 222, 206))               # lambang tengkorak
    c.rect(49 + ln, 48 + dy, 51 + ln, 50 + dy, (20, 16, 22)); c.rect(54 + ln, 48 + dy, 56 + ln, 50 + dy, (20, 16, 22))
    c.rect(52 + ln, 52 + dy, 53 + ln, 54 + dy, (20, 16, 22))
    c.rect(34, 72, 70, 78, (60, 42, 30)); c.rect(48, 71, 58, 79, gold)
    # bahu berduri
    for sx in (26, 78):
        c.ell(sx - 12 + ln, 28 + dy, sx + 12 + ln, 48 + dy, iron)
        c.ell(sx - 9 + ln, 29 + dy, sx + 4 + ln, 38 + dy, ironl)
        for k in range(3):
            c.poly([(sx - 9 + k * 8 + ln, 30 + dy), (sx - 6 + k * 8 + ln, 18 + dy - k % 2 * 3), (sx - 3 + k * 8 + ln, 30 + dy)], ironl)
    # lengan kiri (rantai + tinju)
    c.limb((24 + ln, 44 + dy), (20, 70), 11, (160, 108, 84)); c.ell(13, 66, 28, 80, (178, 126, 100))
    c.rect(12, 54, 28, 58, gold)
    # kepala: helm bertanduk
    c.ell(36 + ln, 8 + dy, 68 + ln, 40 + dy, iron)
    c.rect(38 + ln, 24 + dy, 66 + ln, 38 + dy, irond)
    c.rect(40 + ln, 21 + dy, 64 + ln, 26 + dy, (10, 6, 12))
    c.rect(44 + ln, 22 + dy, 49 + ln, 24 + dy, (255, 70, 60)); c.rect(55 + ln, 22 + dy, 60 + ln, 24 + dy, (255, 70, 60))
    c.line((52 + ln, 26 + dy), (52 + ln, 38 + dy), ironl, 1)
    c.poly([(40 + ln, 14 + dy), (22 + ln, 2 + dy), (14 + ln, 6 + dy), (20 + ln, 12 + dy), (30 + ln, 22 + dy), (42 + ln, 24 + dy)], (226, 214, 184))
    c.poly([(64 + ln, 14 + dy), (82 + ln, 2 + dy), (90 + ln, 6 + dy), (84 + ln, 12 + dy), (74 + ln, 22 + dy), (62 + ln, 24 + dy)], (226, 214, 184))
    for k in range(5):  # jambul merah
        c.poly([(46 + k * 5 + ln, 10 + dy), (46 + k * 5 + 2 + ln, 0 + dy + abs(k - 2) * 2), (50 + k * 5 + ln, 10 + dy)], crim)
    # lengan kanan + golok raksasa
    c.limb((76 + ln, 44 + dy), (hx, hy), 11, (170, 116, 90))
    c.rect(hx - 8, hy - 6, hx + 8, hy + 2, iron)
    tipx, tipy = hx + pol(ca, 44)[0], hy + pol(ca, 44)[1]
    bx, by = pol(ca + 90, 11)
    c.poly([(hx - bx * .4, hy - by * .4), (tipx - bx, tipy - by), (tipx + bx * .4, tipy + by * .4), (hx + bx * .6, hy + by * .6)], (190, 198, 214))
    c.poly([(hx - bx * .4, hy - by * .4), (tipx - bx, tipy - by), (tipx - bx * .6, tipy - by * .6), (hx, hy)], (236, 240, 250))
    for k in (0.4, 0.6, 0.8):   # gerigi bilah
        nx, ny = hx + (tipx - hx) * k, hy + (tipy - hy) * k
        c.rect(nx + bx * .6 - 1, ny + by * .6 - 1, nx + bx * .6 + 1, ny + by * .6 + 1, (40, 40, 52))
    hxx, hyy = pol(ca, -12)
    c.limb((hx + hxx, hy + hyy), (hx, hy), 5, (96, 66, 44))
    c.ell(hx - 7, hy - 7, hx + 7, hy + 7, (178, 126, 100))
    return finish(c, OUT)


KEPALA_POSES = [dict(dy=0), dict(dy=0, sway=1), dict(dy=1, sway=2, hand=(88, 63)), dict(dy=1, sway=1),
                dict(dy=1, ln=-3, hand=(80, 36), cleaver=-110, sway=3), dict(dy=0, ln=5, hand=(96, 66), cleaver=20, sway=-2),
                dict(dy=0, ln=-5, hand=(86, 70), cleaver=90, sway=4)]


# ------------------------------------------------------------------ ALFA SERIGALA — BOSS 1 (128x96)
def alfa(p):
    c = Canvas(128, 96)
    dy = p.get("dy", 0); ln = p.get("ln", 0); jaw = p.get("jaw", 0); armA = p.get("arm", 70); hd = p.get("head", (0, 0))
    fur, furd, furl = (116, 124, 150), (56, 62, 88), (184, 196, 218)
    ice, claw = (130, 228, 255), (244, 244, 252)
    # ekor lebat
    c.poly([(30, 62), (10, 56), (2, 68), (10, 82), (34, 78)], furd)
    c.poly([(30, 64), (14, 60), (8, 68), (14, 78), (32, 76)], fur)
    # kaki belakang digitigrade
    for fx in (40, 62):
        c.limb((fx, 62), (fx - 8, 78), 14, furd)
        c.limb((fx - 8, 78), (fx - 2, 90), 8, fur)
        c.rect(fx - 8, 89, fx + 8, 94, furd)
        for k in range(3): c.rect(fx + 3 + k * 2, 93, fx + 4 + k * 2, 95, claw)
    # badan membungkuk
    c.poly([(30 + ln, 44 + dy), (50 + ln, 26 + dy), (82 + ln, 24 + dy), (92 + ln, 40 + dy), (80, 70), (42, 74)], fur)
    c.poly([(60 + ln, 34 + dy), (90 + ln, 40 + dy), (80, 68), (56, 64)], furl)            # dada terang
    for i in range(6):                                                                    # surai berduri di punggung
        x = 36 + i * 8 + ln
        c.poly([(x, 38 + dy - i * 2), (x + 3, 20 + dy - i * 3), (x + 9, 32 + dy - i * 2)], furl)
    for i in range(7):                                                                    # bekas es / bulu kusut
        c.px(58 + i * 4, 48 + dy + (i * 7) % 11, (236, 246, 255))
    c.line((62, 54), (78, 58), (70, 40, 58), 1)
    # lengan panjang bercakar
    ex, ey = 84 + pol(armA, 30)[0] + ln, 40 + dy + pol(armA, 30)[1]
    c.limb((78 + ln, 38 + dy), (ex, ey), 14, furd)
    c.limb((ex, ey), (ex + 6, ey + 14), 11, fur)
    c.ell(ex - 3, ey + 10, ex + 15, ey + 22, furd)
    for k in range(4):
        c.limb((ex + 1 + k * 4, ey + 18), (ex + 3 + k * 5, ey + 31), 3, claw)
    # kepala serigala
    hx, hy = 86 + ln + hd[0], 14 + dy + hd[1]
    c.poly([(hx - 6, hy + 10), (hx + 6, hy + 2), (hx + 22, hy + 4), (hx + 38, hy + 16), (hx + 38, hy + 22), (hx + 20, hy + 26), (hx - 2, hy + 28)], fur)
    c.poly([(hx + 20, hy + 22 + jaw), (hx + 38, hy + 20 + jaw), (hx + 34, hy + 31 + jaw), (hx + 16, hy + 32 + jaw)], furd)
    if jaw:
        c.poly([(hx + 18, hy + 24), (hx + 38, hy + 22), (hx + 36, hy + 22 + jaw), (hx + 18, hy + 24 + jaw)], (140, 28, 50))
    for t in range(4):
        c.poly([(hx + 22 + t * 4, hy + 24), (hx + 23 + t * 4, hy + 24 + 6), (hx + 25 + t * 4, hy + 24)], (248, 246, 240))
    c.poly([(hx + 2, hy + 4), (hx + 2, hy - 12), (hx + 11, hy - 1)], furd)               # telinga robek
    c.poly([(hx + 11, hy + 2), (hx + 16, hy - 9), (hx + 20, hy + 3)], furl)
    c.rect(hx + 16, hy + 10, hx + 22, hy + 14, ice); c.rect(hx + 17, hy + 11, hx + 20, hy + 12, (240, 252, 255))   # mata bercahaya
    c.line((hx + 12, hy + 6), (hx + 24, hy + 19), (230, 220, 230), 1)                  # bekas luka
    c.rect(hx + 36, hy + 15, hx + 38, hy + 17, (14, 10, 18))
    # kalung tulang
    for k in range(5):
        c.ell(52 + k * 6 + ln, 38 + dy + abs(k - 2) * 2, 56 + k * 6 + ln, 43 + dy + abs(k - 2) * 2, (232, 224, 200))
    return finish(c, OUT)


ALFA_POSES = [dict(dy=0), dict(dy=0, head=(1, 1), arm=72), dict(dy=1, head=(0, 2), arm=74), dict(dy=1, head=(-1, 1), arm=72),
              dict(dy=2, ln=-6, head=(-4, 4), arm=-30), dict(dy=0, ln=9, head=(7, 0), jaw=9, arm=50),
              dict(dy=0, ln=-6, head=(-5, -1), arm=85, jaw=3)]


# ------------------------------------------------------------------ NAGA PERBATASAN — BOSS 3 (160x128)
def naga(p):
    c = Canvas(160, 128)
    dy = p.get("dy", 0); wing = p.get("wing", 0.0); jaw = p.get("jaw", 0); hd = p.get("head", (0, 0)); ln = p.get("ln", 0)
    sc, scd, scl = (96, 28, 38), (52, 16, 28), (150, 52, 54)
    ember, bone, memb = (236, 128, 44), (226, 212, 182), (74, 24, 44)
    # sayap jauh (gelap)
    def wing_poly(ox, oy, col, spread):
        tipy = 8 - int(wing * 14)
        pts = [(ox, oy), (ox - 36 * spread, tipy + 10), (ox - 30 * spread, tipy + 38), (ox - 14 * spread, tipy + 30),
               (ox - 6 * spread, tipy + 54), (ox + 8, oy + 12)]
        c.poly(pts, col)
        for (px_, py_) in pts[1:5]:
            c.line((ox, oy), (px_, py_), bone, 2)
        return pts
    wing_poly(78 + ln, 54 + dy, scd, 0.95)
    # ekor melengkung
    seg = [(46, 92), (32, 100), (20, 108), (10, 114), (4, 108)]
    for i in range(len(seg) - 1):
        c.limb(seg[i], seg[i + 1], 16 - i * 3, sc)
    c.poly([(4, 108), (0, 98), (10, 100), (12, 108)], bone)
    # kaki belakang
    c.limb((56, 92), (50, 112), 18, scd); c.rect(40, 114, 62, 123, sc)
    for k in range(3): c.poly([(41 + k * 7, 122), (44 + k * 7, 127), (47 + k * 7, 122)], bone)
    # badan
    c.poly([(40 + ln, 78 + dy), (60 + ln, 56 + dy), (98 + ln, 52 + dy), (122 + ln, 70 + dy), (118, 100), (86, 112), (48, 108)], sc)
    c.poly([(60, 100), (116, 92), (112, 106), (84, 112), (52, 108)], ember)            # perut membara
    for i in range(6):
        c.line((60 + i * 9, 100 - i), (62 + i * 9, 110 - i // 2), (170, 70, 36), 1)
    for i in range(7):   # duri punggung
        x = 50 + i * 10 + ln
        c.poly([(x, 66 + dy - i), (x + 4, 52 + dy - i - (i % 2) * 3), (x + 9, 62 + dy - i)], bone)
    for i in range(10):  # sisik
        c.px(66 + i * 5 + ln, 70 + dy + (i * 5) % 17, scl)
        c.px(70 + i * 4 + ln, 82 + dy + (i * 3) % 11, scl)
    # kaki depan
    c.limb((104, 94), (112, 112), 16, sc); c.rect(104, 114, 128, 123, scd)
    for k in range(3): c.poly([(106 + k * 8, 122), (109 + k * 8, 127), (112 + k * 8, 122)], bone)
    # leher S
    neck = [(106 + ln, 66 + dy), (118 + ln, 52 + dy), (122 + ln + hd[0], 40 + dy + hd[1])]
    c.limb(neck[0], neck[1], 22, sc); c.limb(neck[1], neck[2], 17, sc)
    for i in range(3): c.poly([(114 + ln + i * 3, 58 + dy - i * 6), (118 + ln + i * 3, 50 + dy - i * 6), (121 + ln + i * 3, 58 + dy - i * 6)], bone)
    # kepala
    hx, hy = 118 + ln + hd[0], 24 + dy + hd[1]
    c.poly([(hx, hy + 6), (hx + 12, hy), (hx + 30, hy + 6), (hx + 38, hy + 14), (hx + 36, hy + 19), (hx + 6, hy + 22), (hx - 2, hy + 16)], sc)
    c.poly([(hx + 6, hy + 20 + jaw), (hx + 36, hy + 18 + jaw), (hx + 32, hy + 27 + jaw), (hx + 4, hy + 27 + jaw)], scd)
    if jaw:
        c.poly([(hx + 8, hy + 20), (hx + 36, hy + 18), (hx + 36, hy + 18 + jaw), (hx + 8, hy + 20 + jaw)], (255, 150, 40))
        c.poly([(hx + 14, hy + 20), (hx + 34, hy + 19), (hx + 33, hy + 19 + jaw), (hx + 14, hy + 20 + jaw)], (255, 226, 120))
    for t in range(5):
        c.poly([(hx + 10 + t * 5, hy + 19), (hx + 11 + t * 5, hy + 25), (hx + 13 + t * 5, hy + 19)], bone)
    c.poly([(hx + 4, hy + 4), (hx - 14, hy - 10), (hx - 18, hy - 4), (hx - 6, hy + 8)], bone)       # tanduk
    c.poly([(hx + 14, hy + 2), (hx + 8, hy - 16), (hx + 20, hy - 6)], bone)
    c.rect(hx + 16, hy + 7, hx + 22, hy + 11, (255, 224, 80)); c.rect(hx + 18, hy + 8, hx + 20, hy + 10, (80, 20, 10))
    c.rect(hx + 34, hy + 11, hx + 36, hy + 13, (20, 10, 14))
    # sayap dekat
    wing_poly(88 + ln, 56 + dy, memb, 1.15)
    return finish(c, OUT)


NAGA_POSES = [dict(dy=0, wing=0.0), dict(dy=0, wing=0.5, head=(1, 0)), dict(dy=1, wing=1.0, head=(0, 1)), dict(dy=1, wing=0.5, head=(-1, 0)),
              dict(dy=2, wing=1.0, head=(-5, 4), ln=-3), dict(dy=0, wing=0.2, head=(10, 2), jaw=10, ln=4),
              dict(dy=0, wing=0.7, head=(-8, -2), jaw=3, ln=-4)]


CHARS = [
    # key, fn, poses, idleFps, deathStyle
    ("hero", hero, HERO_POSES, 5, 0),
    ("serigala", serigala, SERIGALA_POSES, 5, 0),
    ("bandit", bandit, BANDIT_POSES, 5, 0),
    ("beruang", beruang, BERUANG_POSES, 4, 0),
    ("pedagang", pedagang, PEDAGANG_POSES, 3, 0),
    ("alfa", alfa, ALFA_POSES, 5, 1),
    ("kepala", kepala, KEPALA_POSES, 4, 1),
    ("naga", naga, NAGA_POSES, 4, 2),
]
