/* agDH_k13.c (agent DH, 2026-12-20): exhaustive window check of the hand lemmas for Skelet-1-like #13
 * 1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC. Every state, every W-cell tape, every head position; run <= MAXT steps inside the window.
 *  (H)  every halt (D reads 1) at step t >= 4 is preceded by E0 A0 B0 C0 at cells w..w+3 (t-4..t-1), and if t >= 5 the step t-5 is A1 or B1 at w-1.
 *  (W)  in a run with no 0 0 0 0 1 window strictly right of the head at time 0, the first time one appears (inside the tape window) is
 *       created by a step t with t < 6 (history too short for the hand proof, which looks back 6 steps), or steps t-4..t are E0(y-2) A1(y-1) E1(y) F0(y-1) F1(y) and, at step t-4,
 *       cells y-1..y+4 = 1 1 0 0 0 1 (event K13), the new window being y..y+4.
 *  (K)  every K13 step t (E0 at p, cells p+1..p+6 = 1 1 0 0 0 1) has 0 1 1 0 0 0 1 at p..p+6 strictly right of the head at step t-1
 *       (E entered by A1/B1 at p-1) or at step t-3 (A0 B0 C1 at p-1, p, p+1), or t < 3.
 * Usage: agDH_k13 W MAXT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const char *M = "1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC";
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    for (int a = 0; a < 6; a++) for (int r = 0; r < 2; r++) {
        const char *p = M + a * 7 + r * 3;
        if (p[0] == '-') { nx[a][r] = -1; continue; }
        wr[a][r] = p[0] - '0'; mv[a][r] = p[1] == 'R' ? 1 : -1; nx[a][r] = p[2] - 'A';
    }
    int W = atoi(argv[1]), MAXT = atoi(argv[2]);
    static int hs[100000], qs[100000], rs[100000]; static uint8_t hist[100000][32];
    long k13 = 0, k13a = 0, k13b = 0, k13c = 0, k13bad = 0;
    long runs = 0, halts = 0, hok = 0, hshort = 0, hbad = 0, wcre = 0, wa = 0, wb = 0, wc = 0, wbad = 0;
    uint8_t c[32];
    for (int q0 = 0; q0 < 6; q0++) for (long m = 0; m < (1L << W); m++) for (int h0 = 0; h0 < W; h0++) {
        for (int i = 0; i < W; i++) c[i] = (m >> i) & 1;
        int h = h0, q = q0; runs++;
        int first = 1, done = 0;
        for (int u = h0 + 1; u + 4 < W; u++) if (!c[u] && !c[u+1] && !c[u+2] && !c[u+3] && c[u+4]) { done = 1; wa++; break; }
        for (int t = 0; t < MAXT; t++) {
            int r = c[h]; hs[t] = h; qs[t] = q; rs[t] = r; memcpy(hist[t], c, W);
            if (nx[q][r] < 0) {
                halts++;
                if (t < 4) { hshort++; break; }
                int w = h - 4, ok = 1;
                int want[4][2] = {{4,0},{0,0},{1,0},{2,0}};
                for (int j = 0; j < 4; j++) if (qs[t - 4 + j] != want[j][0] || rs[t - 4 + j] != 0 || hs[t - 4 + j] != w + j) ok = 0;
                /* E at w entered by A1/B1 at w-1; entry by D0 at w+1 needs C0 at w before it, which writes 1 at w: allowed only without history (t == 5) */
                if (t >= 5 && !((qs[t - 5] == 0 || qs[t - 5] == 1) && rs[t - 5] == 1 && hs[t - 5] == w - 1)
                           && !(t == 5 && qs[0] == 3 && rs[0] == 0 && hs[0] == w + 1)) ok = 0;
                if (ok) hok++; else { hbad++; if (hbad < 5) printf("HBAD q0=%c m=%lx h0=%d t=%d\n", 'A' + q0, m, h0, t); }
                break;
            }
            if (q == 4 && r == 0 && h + 6 < W && c[h+1] && c[h+2] && !c[h+3] && !c[h+4] && !c[h+5] && c[h+6]) {   /* K13 at step t, p = h */
                int p = h; k13++;
                #define WIN7(z) (z[p] == 0 && z[p+1] && z[p+2] && !z[p+3] && !z[p+4] && !z[p+5] && z[p+6])
                if (t >= 1 && (qs[t-1] == 0 || qs[t-1] == 1) && rs[t-1] == 1 && hs[t-1] == p - 1 && WIN7(hist[t-1])) k13a++;
                else if (t >= 3 && qs[t-3] == 0 && rs[t-3] == 0 && hs[t-3] == p - 1 && qs[t-2] == 1 && rs[t-2] == 0 && hs[t-2] == p
                         && qs[t-1] == 2 && rs[t-1] == 1 && hs[t-1] == p + 1 && WIN7(hist[t-3])) k13b++;
                else if (t < 3) k13c++;
                else { k13bad++; if (k13bad < 5) printf("K13BAD q0=%c m=%lx h0=%d t=%d\n", 'A' + q0, m, h0, t); }
            }
            c[h] = wr[q][r]; int d = mv[q][r]; int y = h; h += d; q = nx[q][r]; (void)y;
            if (first >= 0 && !done) {
                int ex = 0;
                if (h >= 0 && h < W) for (int u = h + 1; u + 4 < W; u++) if (!c[u] && !c[u+1] && !c[u+2] && !c[u+3] && c[u+4]) { ex = u; break; }
                if (ex) { done = 1; wcre++; int tt = t;  /* step tt created the first counted window */
                    if (tt < 6) wc++;  /* the hand proof looks back up to 6 steps (case delta: B0 or F1 before C0 at tt-4, and the entry of that F) */
                    else {
                        int yy = hs[tt];
                        int ok = qs[tt - 4] == 4 && rs[tt - 4] == 0 && hs[tt - 4] == yy - 2 && qs[tt - 3] == 0 && rs[tt - 3] == 1 && hs[tt - 3] == yy - 1
                              && qs[tt - 2] == 4 && rs[tt - 2] == 1 && hs[tt - 2] == yy && qs[tt - 1] == 5 && rs[tt - 1] == 0 && hs[tt - 1] == yy - 1
                              && qs[tt] == 5 && rs[tt] == 1 && ex == yy;
                        const uint8_t *z = hist[tt - 4];
                        if (ok) ok = yy - 1 >= 0 && yy + 4 < W && z[yy - 1] == 1 && z[yy] == 1 && z[yy + 1] == 0 && z[yy + 2] == 0 && z[yy + 3] == 0 && z[yy + 4] == 1;
                        if (ok) wb++; else { wbad++; if (wbad < 5) printf("WBAD q0=%c m=%lx h0=%d t=%d\n", 'A' + q0, m, h0, tt); }
                    }
                }
            }
            if (h < 0 || h >= W) break;
        }
    }
    printf("W=%d MAXT=%d runs %ld | halts %ld: pattern-confirmed %ld, t<4 %ld, violations %ld | runs whose first counted 00001 appears at t>0 %ld: (present at t=0, skipped) %ld (b K13) %ld (c t<6) %ld violations %ld\n",
           W, MAXT, runs, halts, hok, hshort, hbad, wcre, wa, wb, wc, wbad);
    printf("K13 events %ld: from A1/B1 with 0110001 right of head one step earlier %ld; via A0 B0 C1 with 0110001 right of head 3 steps earlier %ld; t<3 %ld; violations %ld\n", k13, k13a, k13b, k13c, k13bad);
    return 0;
}
