#!/usr/bin/env python3
"""Bandingkan transkrip build konsol ASLI (V0.0.0.3) dengan build jembatan GFX (headless)
untuk seed RNG dan rangkaian jawaban yang sama."""
import subprocess, sys, os, re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = os.path.join(ROOT, "tests"); SMART = os.environ.get("SMART") == "1"; B = "/tmp/kp_build"; os.makedirs(B, exist_ok=True)

def sh(cmd, **kw): return subprocess.run(cmd, shell=True, capture_output=True, text=True, **kw)

def build_gfx():
    r = sh(f"gcc -std=c99 -O1 -g -Wall -Wextra -DGFX -DGFX_TEST_FRONTEND -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE "
           f"-I{ROOT}/src -I{ROOT}/src/gfx -o {B}/gfx_head {ROOT}/src/*.c {ROOT}/src/gfx/gfx_bridge.c "
           f"{T}/headless_frontend.c -pthread")
    if r.returncode: print(r.stderr); sys.exit(1)
    if r.stderr.strip(): print("[gcc GFX warnings]\n" + r.stderr)

def orig_dir():
    """Salinan kode asli + HANYA perubahan teks prolog yang disengaja (selain itu byte-identik)."""
    d = f"{B}/orig_src"
    if not os.path.isdir(d):
        sh(f"cp -r {ROOT}/original_V0.0.0.3 {d}")
        g = open(f"{d}/game.c", encoding="utf-8").read()
        a = 'Kamu membuka mata di tepi hutan. Tanpa ingatan, tanpa nama, tanpa harta.\\n'
        b = 'Desa terdekat terlihat samar di kejauhan.\\n\\n'
        assert a in g and b in g
        g = g.replace(a, 'Kamu membuka mata di tepi hutan yang diselimuti kabut pekat. Tanpa ingatan, tanpa nama, tanpa harta.\\n')
        g = g.replace(b, 'Obor-obor desa terdekat berkedip lemah di kejauhan, dan di balik pepohonan sesuatu mengawasimu.\\n\\n')
        open(f"{d}/game.c", "w", encoding="utf-8").write(g)
    return d

def build_orig(seed):
    r = sh(f"gcc -std=gnu99 -O1 -w -include {T}/seedhack.h -DSEED={seed} -o {B}/orig_{seed} {orig_dir()}/*.c")
    if r.returncode: print(r.stderr); sys.exit(1)

def run(seed, policy):
    ans = f"{B}/ans_{seed}_{policy}.txt"
    env = dict(os.environ, KP_SEED=str(seed), KP_POLICY=str(policy), KP_TRACE="1", KP_PARITY="1", **({"KP_SMART":"1"} if SMART else {}))
    g = subprocess.run([f"{B}/gfx_head", ans], env=env, capture_output=True, text=True, timeout=120)
    build_orig(seed)
    with open(ans) as f:
        o = subprocess.run([f"{B}/orig_{seed}"], stdin=f, capture_output=True, text=True, timeout=60)
    return g, o

if __name__ == "__main__":
    build_gfx()
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 20
    ok = 0; stats = []
    for i in range(n):
        seed, pol = 1000 + i, 77 + i * 13
        g, o = run(seed, pol)
        same = (g.stdout == o.stdout)
        endmark = re.findall(r"=+ TAMAT =+\n(.*)", o.stdout)
        stats.append((seed, len(o.stdout), endmark[0][:40] if endmark else "(belum tamat)", g.stderr.strip().split("\n")[-1]))
        if same and g.returncode == 0: ok += 1
        else:
            print(f"SEED {seed}: BEDA (gfx rc={g.returncode})  {g.stderr.strip()[-200:]}")
            a, b = g.stdout, o.stdout
            k = next((j for j in range(min(len(a), len(b))) if a[j] != b[j]), min(len(a), len(b)))
            print("  beda di char", k, "\n  gfx :", repr(a[max(0,k-60):k+80]), "\n  orig:", repr(b[max(0,k-60):k+80]))
    for s in stats[:6]: print(s)
    print(f"\nPARITAS: {ok}/{n} seed menghasilkan transkrip identik byte-per-byte")
    sys.exit(0 if ok == n else 1)
