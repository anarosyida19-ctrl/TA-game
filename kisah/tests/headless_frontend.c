/* Frontend uji tanpa jendela: menjawab prompt dengan kebijakan pseudo-acak, merekam jawaban,
 * dan memverifikasi bahwa ekstraksi menu dari log selalu lengkap. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "gfx_bridge.h"

static unsigned rng = 1;
static int smart = 0;

static int find(const GfxView *v, const char *needle) {
    int k;
    for (k = 0; k < v->optCount; k++) {
        const char *e;
        if (!strstr(v->opt[k], needle)) continue;
        e = strstr(v->opt[k], "[Energi -");
        if (e && atoi(e + 9) > v->p.energi) continue;   /* tidak terjangkau: lewati */
        return v->optMin + k;
    }
    return 0;
}
/* Kebijakan "pemain waras": cari uang & pulih, serang di combat, keluar toko. Agar boss & ending tercapai. */
static int smart_pick(const GfxView *v, int fallback) {
    int r;
    if (v->scene == GFX_SC_BATTLE && v->optCount == 5) {
        if (v->p.stat[STAT_KESEHATAN] < 35 && v->p.ramuan[RAMUAN_HEAL] > 0) return v->optMin + 2;
        return v->optMin;
    }
    if (v->scene == GFX_SC_BATTLE) {   /* submenu ramuan */
        return v->p.stat[STAT_KESEHATAN] < 35 ? v->optMin : v->optMax;
    }
    if (v->scene == GFX_SC_SHOP || v->scene == GFX_SC_SMITH) return v->optMax;
    if ((r = find(v, "Akhiri hari")) != 0) {
        int m = v->p.stat[STAT_MENTAL] < 55, k = v->p.stat[STAT_KESEHATAN] < 60;
        if (v->p.energi <= 0) return r;
        if (k && (find(v, "Meramu"))) return find(v, "Meramu");
        if (m && find(v, "Bermain")) return find(v, "Bermain");
        if (find(v, "Bergaul") && v->p.stat[STAT_REPUTASI] < 70) return find(v, "Bergaul");
        if (find(v, "ladang")) return find(v, "ladang");
        if (find(v, "kayu")) return find(v, "kayu");
        if (find(v, "Bermain")) return find(v, "Bermain");
        return r;
    }
    return fallback;
}
static unsigned rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

int main(int argc, char **argv) {
    FILE *ans = fopen(argc > 1 ? argv[1] : "answers.txt", "w");
    const char *pol = getenv("KP_POLICY");
    GfxView v; GfxEvent e; unsigned last = 0; long prompts = 0, bad = 0, events = 0;
    int maxScene = 0, sawBattle = 0, sawShop = 0, sawSmith = 0, k;
    if (pol) rng = (unsigned)atoi(pol);
    smart = getenv("KP_SMART") != NULL;
    if (!ans || !gfxb_start()) return 2;
    for (;;) {
        if (gfxb_event_peek(&e)) { events++; gfxb_event_done(); continue; }
        gfxb_snapshot(&v);
        if (v.finished) break;
        if (v.scene > maxScene) maxScene = v.scene;
        if (v.scene == GFX_SC_BATTLE) sawBattle = 1;
        if (v.scene == GFX_SC_SHOP) sawShop = 1;
        if (v.scene == GFX_SC_SMITH) sawSmith = 1;
        if (v.promptKind && v.promptSerial != last) {
            last = v.promptSerial; prompts++;
            if (v.promptKind == 1) {
                int n = v.optMax - v.optMin + 1, pick;
                if (v.optCount != n) bad++;
                for (k = 0; k < v.optCount; k++)
                    if (!strncmp(v.opt[k], "Pilihan ", 8) || v.opt[k][0] == 0) bad++;
                /* bias: hindari menumpuk di menu toko/akhiri-hari agar game cukup panjang */
                pick = v.optMin + (int)(rnd() % (unsigned)n);
                if (smart) pick = smart_pick(&v, pick);
                fprintf(ans, "%d\n", pick);
                gfxb_answer(pick);
            } else {
                fprintf(ans, "\n");
                gfxb_answer(1);
            }
        }
        usleep(30);
    }
    fclose(ans);
    gfxb_abort();
    fprintf(stderr, "prompts=%ld events=%ld menu_extraction_errors=%ld battle=%d shop=%d smith=%d\n",
            prompts, events, bad, sawBattle, sawShop, sawSmith);
    return bad ? 1 : 0;
}
