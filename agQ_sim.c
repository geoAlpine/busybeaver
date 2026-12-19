/* agQ_sim.c (agent Q, 2026-12-19): candidate 3, run the real machine step by step from a home description
 * and print snapshots at every "A reads 1 with 0101 to its right" moment.
 *   ./agQ_sim X G Y TAIL CAP [EVERY] [LW]
 * X: binary MSB first (words v0000), G: gap word ("-" = empty), Y: binary MSB first, W = strlen(Y) pairs v1, TAIL.
 * Snapshot line: t, then the tape from the leftmost nonblank cell .. head-1, "|", head .. rightmost nonblank. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC = "1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB";
int main(int c, char **v) {
    int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = SPEC + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    const char *X = v[1], *G = strcmp(v[2], "-") ? v[2] : "", *Y = v[3], *TL = v[4]; long long CAP = atoll(v[5]);
    long long EVERY = c > 6 ? atoll(v[6]) : 1; int LW = c > 7 ? atoi(v[7]) : 100000;
    long span = 1L << 24; unsigned char *t = calloc(2 * span, 1); long p = span, lo, hi;
    int nx = strlen(X), lg = strlen(G), W = strlen(Y);
    for (int i = 0; i < nx; i++) t[span - lg - 5L * (nx - i)] = X[i] - '0';
    lo = span - lg - 5L * nx; for (int i = 0; i < lg; i++) t[span - lg + i] = G[i] - '0';
    t[p] = 1; t[p + 1] = 0; t[p + 2] = 1; t[p + 3] = 0; t[p + 4] = 1; long q = p + 5;
    for (int i = 0; i < W; i++) { t[q] = Y[W - 1 - i] - '0'; t[q + 1] = 1; q += 2; }
    for (int i = 0; TL[i]; i++) t[q++] = TL[i] - '0';
    hi = q - 1; int st = 0; long long n = 0, nh = 0;
    for (long long i = 0; i < CAP; i++) {
        int x = t[p];
        if (Hl[st][x]) { printf("HALT at step %lld\n", i); return 1; }
        if (st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1 && !(t[p - 1] && t[p - 2])) {
            if (nh++ % EVERY == 0) {
                long a = lo; while (a < p && !t[a]) a++; long b = hi; while (b > p && !t[b]) b--;
                if (p - a > LW) a = p - LW;
                printf("%lld P%ld ", i, p - span); for (long z = a; z < p; z++) putchar(48 + t[z]); putchar('|'); for (long z = p; z <= b; z++) putchar(48 + t[z]); printf(" R=%ld\n", b - p + 1);
            }
        }
        t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < lo) lo = p; if (p > hi) hi = p; n++;
        if (p < 3 || p > 2 * span - 3) { printf("tape limit\n"); return 2; }
    }
    printf("END %lld\n", CAP); return 0;
}
