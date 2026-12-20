/* agCZ_xcheck.c (agent CZ, 2026-12-20): exhaustive small-window cross-check of F06's Lemma 1 and Lemma R.
 * Every configuration: state q (A..F), window of W cells (all 2^W contents), head at every position.
 * Run up to T steps while the head stays inside the window. When a run halts (F reads 0) at step j:
 *  (1) Lemma 1: if j >= 1, the step history must end with a chain E0 at y, C0 at y+1, F1 at y, C0 at y-1, F1 at y-2, ...,
 *      C0 at x, F0 at x-1 (C reads 0 at y+1, y-1, y-3, ..., F reads 1 at y, y-2, ...), i.e. the last E step is E0 at y and
 *      every step after it is in the chain; unless the run started inside the chain (the E0 is before step 0).
 *      A start in state B reading 0 is exempt: B is entered only by A0 at x-1, which writes 1 where C then reads.
 *      Also checked: c(y+1) = 0 and the pair pattern of Lemma 1 on the cells at the time of the E0.
 *  (2) Lemma R: if that E0 at y is at step s >= 1 and was entered from y-1 by B1, then the halting chain must have
 *      c(y-1) = 1, i.e. it cannot halt: so the check is "E0 entered by B1 never halts" and, if entered by E1 from a
 *      walk whose B1 start is in the history, the right side at the B1 step is 1^k 0 0 with k >= 1.
 * Conversely, every E0 configuration (state E at y reading 0) is classified by Lemma 1's predicate and compared with
 * the simulated outcome inside the window (when the chain stays inside).
 * Usage: agCZ_xcheck W T
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *M = "1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
static int Wr[6][2], Mv[6][2], Nx[6][2];
int main(int argc, char **argv) {
    int W = atoi(argv[1]), T = atoi(argv[2]);
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M + q * 7 + r * 3;
        if (p[0] == '-') { Nx[q][r] = -1; continue; }
        Wr[q][r] = p[0] - '0'; Mv[q][r] = p[1] == 'R' ? 1 : -1; Nx[q][r] = p[2] - 'A';
    }
    long runs = 0, halts = 0, bad1 = 0, bad2 = 0, e0cls = 0, e0bad = 0, walkchk = 0;
    int hq[256], hh[256], hr[256]; char snap[256][64];
    for (int q0 = 0; q0 < 6; q0++) for (int h0 = 0; h0 < W; h0++) for (long c = 0; c < (1L << W); c++) {
        char tp[64]; for (int i = 0; i < W; i++) tp[i] = (c >> i) & 1;
        int q = q0, h = h0, j;
        /* Lemma 1 predicate for E0 starts */
        int pred = -1;
        if (q0 == 4 && tp[h0] == 0) {
            /* chain: C reads h0+1; if 1 -> no halt. else m=0..: C reads h0-1-2m, F reads h0-2-2m */
            if (h0 + 1 < W) {
                if (tp[h0 + 1] == 1) pred = 0;
                else for (int m = 0;; m++) {
                    int a = h0 - 1 - 2 * m, b = h0 - 2 - 2 * m;
                    if (a < 0) { pred = -1; break; }
                    if (tp[a] == 1) { pred = 0; break; }
                    if (b < 0) { pred = -1; break; }
                    if (tp[b] == 0) { pred = 1; break; }
                }
            }
        }
        int out = -1;  /* 1 halt, 0 chain ended (C1 reached) without halt, -1 unknown */
        for (j = 0; j < T; j++) {
            int r = tp[h];
            hq[j] = q; hh[j] = h; hr[j] = r; memcpy(snap[j], tp, W);
            if (pred >= 0 && out < 0 && q == 2 && r == 1) out = 0;
            if (Nx[q][r] < 0) {
                halts++; if (pred >= 0 && out < 0) out = 1;
                /* (1): find last E step */
                int s = -1; for (int i = j - 1; i >= 0; i--) if (hq[i] == 4) { s = i; break; }
                int ok = 1;
                if (s < 0) { /* started inside the chain, or a B start (B0 at step 0 puts C on a cell that A0 would have set to 1: unreachable) */
                    for (int i = (hq[0] == 1 && hr[0] == 0) ? 1 : 0; i < j; i++) if (hq[i] != 2 && hq[i] != 5) ok = 0; }
                else {
                    int y = hh[s];
                    if (hr[s] != 0) ok = 0;
                    for (int i = s + 1; i <= j && ok; i++) {
                        int k = i - s;  /* k=1: C at y+1 reads 0; k=2: F at y reads 1; k=3: C at y-1 reads 0; ... */
                        int expq = (k % 2) ? 2 : 5, exph = y + 2 - k;
                        int expr = (i == j) ? 0 : ((k % 2) ? 0 : 1);
                        if (hq[i] != expq || hh[i] != exph || hr[i] != expr) ok = 0;
                    }
                    /* (2): how E entered y */
                    if (ok && s >= 1) {
                        if (hq[s - 1] == 1) ok = 0;   /* B1 entry would make c(y-1)=1: no halt possible */
                        if (hq[s - 1] == 4) {         /* E1 entry: find the B1 start */
                            int b = -1; for (int i = s - 1; i >= 0; i--) { if (hq[i] == 1) { b = i; break; } if (hq[i] != 4) break; }
                            if (b >= 0) {
                                walkchk++;
                                int bp = hh[b], kk = y - 1 - bp;
                                if (hr[b] != 1 || kk < 1) ok = 0;
                                for (int x = bp + 1; x <= y - 1 && ok; x++) if (snap[b][x] != 1) ok = 0;
                                if (ok && (snap[b][y] != 0 || y + 1 >= W || snap[b][y + 1] != 0)) ok = 0;
                            }
                        }
                    }
                }
                if (!ok) { bad1++; if (bad1 < 5) printf("MISMATCH q0=%c h0=%d c=%lx j=%d\n", 'A' + q0, h0, c, j); }
                break;
            }
            tp[h] = Wr[q][r]; h += Mv[q][r]; q = Nx[q][r];
            if (h < 0 || h >= W) break;
        }
        runs++;
        if (pred >= 0) { if (out >= 0) { e0cls++; if (out != pred) { e0bad++; if (e0bad < 5) printf("E0 PRED MISMATCH h0=%d c=%lx pred=%d out=%d\n", h0, c, pred, out); } } }
    }
    printf("W=%d T=%d runs=%ld halts=%ld lemma1/R mismatches=%ld (walk starts checked %ld); E0 starts classified=%ld mismatches=%ld\n",
           W, T, runs, halts, bad1, walkchk, e0cls, e0bad);
    (void)bad2;
    return 0;
}
