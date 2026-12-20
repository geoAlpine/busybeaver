/* agCY_htest.c (agent CY, 2026-12-20): random tests of Theorem Y for F08 (AGCY §2).
 * K = "state E reads 0 and the cell to its right is 0".
 * Part 1 (forward): configurations  0 0 1^p [C0] R  with p odd, R = 111 (10)^i 0 ...   (H1)
 *                                                  or p even, R = 11001 (01)^i 00 ...  (H2)
 *   with random other cells; check that K occurs.
 * Part 2 (backward): random tapes, random state and head; run until the first K.  Walk back through the history:
 *   the proof says the steps before it are   C0 [D1 E1 (F1 | F0 A0 B1)] (B1|F1)* B0 C0 D1 E0 (C1 C0 D1 E0)*  ending in K,
 *   with the C0 at the start matching H1 or H2.  The case "A1 F1 B0" with the A step at time 0 is inconclusive
 *   (the proof excludes it by the step that entered A, F0, which wrote 1 left of B).  Count: confirmed / history too short (inconclusive) / mismatch.
 * Usage: agCY_htest TRIALS SEED */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *M = "1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB";
static int wr[6][2], mv[6][2], nx[6][2];
#define W 600
#define LIM 4000
enum { A, B, C, D, E, F };
static int hq[LIM + 1], hr[LIM + 1], hh[LIM + 1];
/* does the configuration (tp, z) with C reading 0 at z match H1 or H2?  cells outside [0,W) count as 0 */
static int cell(const unsigned char *tp, int i) { return i < 0 || i >= W ? 0 : tp[i]; }
static int matchH(const unsigned char *tp, int z) {
    if (cell(tp, z)) return 0;
    int i = z - 1; while (i >= 0 && cell(tp, i)) i--;
    int p = z - 1 - i;
    if (cell(tp, i) || cell(tp, i - 1)) return 0;
    int c = z + 1;
    if (p & 1) {
        if (!(cell(tp, c) && cell(tp, c + 1) && cell(tp, c + 2))) return 0;
        c += 3;
        for (;;) { if (!cell(tp, c)) return 1; if (cell(tp, c + 1)) return 0; c += 2; }
    } else {
        int s[5] = {1, 1, 0, 0, 1}; for (int a = 0; a < 5; a++) if (cell(tp, c + a) != s[a]) return 0;
        c += 5;
        for (;;) { if (cell(tp, c)) return 0; if (!cell(tp, c + 1)) return 1; c += 2; }
    }
}
static int isK(const unsigned char *tp, int h, int q) { return q == E && tp[h] == 0 && cell(tp, h + 1) == 0; }
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    long T = atol(argv[1]); srand(atoi(argv[2]));
    unsigned char tp[W], t0[W];
    /* part 1 */
    long ok = 0, bad = 0;
    for (long k = 0; k < T; k++) {
        int shape = rand() & 1, p, i = rand() % 6;
        do p = rand() % 30; while ((p & 1) != (shape == 0));
        for (int j = 0; j < W; j++) tp[j] = rand() & 1;
        int z = 200 + rand() % 50, x = z - p - 1;
        tp[x] = 0; tp[x - 1] = 0;
        for (int j = x + 1; j < z; j++) tp[j] = 1;
        tp[z] = 0;
        int c = z + 1;
        if (shape == 0) { tp[c++] = 1; tp[c++] = 1; tp[c++] = 1; for (int a = 0; a < i; a++) { tp[c++] = 1; tp[c++] = 0; } tp[c++] = 0; }
        else { int s[5] = {1, 1, 0, 0, 1}; for (int a = 0; a < 5; a++) tp[c++] = s[a]; for (int a = 0; a < i; a++) { tp[c++] = 0; tp[c++] = 1; } tp[c++] = 0; tp[c++] = 0; }
        if (!matchH(tp, z)) { printf("builder bug\n"); return 2; }
        int h = z, q = C, hit = 0;
        for (int t = 0; t < LIM && !hit; t++) {
            if (isK(tp, h, q)) { hit = 1; break; }
            int r = tp[h]; if (nx[q][r] < 0) break;
            tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        }
        if (hit) ok++; else bad++;
    }
    printf("part 1: H1/H2 configurations: %ld reach K, %ld do not\n", ok, bad);
    /* part 2 */
    long conf = 0, inc = 0, mism = 0, noK = 0;
    for (long k = 0; k < T; k++) {
        int dens = 1 + rand() % 7;   /* density of 1s: dens/8 */
        for (int j = 0; j < W; j++) t0[j] = (rand() & 7) < dens;
        memcpy(tp, t0, W);
        int h = W / 2, q = rand() % 6, Tk = -1;
        for (int t = 0; t < LIM; t++) {
            if (isK(tp, h, q)) { Tk = t; break; }
            int r = tp[h]; hq[t] = q; hr[t] = r; hh[t] = h;
            if (nx[q][r] < 0) break;
            tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
            if (h < 2 || h > W - 3) break;
        }
        if (Tk < 0) { noK++; continue; }
        /* walk back */
        int t = Tk - 1, okk = 1;
#define NEED(Q, R) do { if (t < 0) { okk = 2; goto done; } if (hq[t] != (Q) || hr[t] != (R)) { okk = 0; goto done; } t--; } while (0)
        /* (C1 C0 D1 E0)* then B0 C0 D1 E0 ... read backwards: before K at E: D1, C0, then C1+E0 (continuation) or B0 (fresh) */
        for (;;) {
            NEED(D, 1); NEED(C, 0);
            if (t < 0) { okk = 2; goto done; }
            if (hq[t] == C && hr[t] == 1) { t--; NEED(E, 0); continue; }
            NEED(B, 0); break;
        }
        /* chain (B1|F1)+ */
        { int n = 0; while (t >= 0 && ((hq[t] == B || hq[t] == F) && hr[t] == 1)) { t--; n++; } if (t < 0) { okk = 2; goto done; } if (n < 2) { okk = (n == 1 && t == 0 && hq[0] == A && hr[0] == 1) ? 2 : 0; goto done; } }
        /* entry: E1 (then D1 C0) or A0 (then F0 E1 D1 C0) */
        if (hq[t] == E && hr[t] == 1) { t--; NEED(D, 1); NEED(C, 0); }
        else if (hq[t] == A && hr[t] == 0) { t--; NEED(F, 0); NEED(E, 1); NEED(D, 1); NEED(C, 0); }
        else { okk = 0; goto done; }
        t++;   /* t = the trigger C0 step: replay to it */
        { memcpy(tp, t0, W); int hh2 = W / 2, q2 = hq[0];
          for (int s = 0; s < t; s++) { int r = tp[hh2]; tp[hh2] = wr[q2][r]; hh2 += mv[q2][r]; q2 = nx[q2][r]; }
          if (!(q2 == C && hh2 == hh[t] && matchH(tp, hh2))) okk = 0; }
    done:
        if (okk == 1) conf++; else if (okk == 2) inc++; else { mism++; if (mism < 4) { printf("MISMATCH trial %ld Tk %d at back-step %d:", k, Tk, t); for (int u = 0; u < Tk; u++) printf(" %c%d", 'A' + hq[u], hr[u]); printf("\n"); } }
    }
    printf("part 2: first K reached in %ld runs: confirmed %ld, history too short %ld, MISMATCH %ld (no K: %ld)\n", conf + inc + mism, conf, inc, mism, noK);
    return bad || mism;
}
