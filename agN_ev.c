/* agN_ev.c (agent N, 2026-12-18): candidate 3, run one overflow event step by step from a home tape and print
 * the tape at chosen moments.  Home tape: [X words v0000, MSB first] G [A on 1] 0101 [Y pairs v1, LSB first] TAIL.
 *   ./agN_ev SPEC X G Y TAIL N MODE [EVERY]
 *   X, Y binary MSB first (Y's length = W);  G, TAIL words ("-" = empty).
 *   MODE r : print when the head stands on the rightmost visited cell (right turn)
 *   MODE l : print when the head stands on the leftmost visited cell
 *   MODE h : print at A-reading-1-with-0101 moments (homes of any frame)
 *   prints: step, state, head offset, tape lo..hi with the head marked by [ ]. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1]; int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    const char *X = v[2], *G = strcmp(v[3], "-") ? v[3] : "", *Y = v[4], *TL = strcmp(v[5], "-") ? v[5] : "";
    long long N = atoll(v[6]); char mode = v[7][0]; long long every = c > 8 ? atoll(v[8]) : 1;
    long span = 1L << 24; unsigned char *t = calloc(2 * span, 1); long p = span;
    int nx = strlen(X), lg = strlen(G), W = strlen(Y);
    for (int i = 0; i < nx; i++) t[p - lg - 5L * nx + 5L * i] = X[i] - '0';   /* MSB first: word i starts at p-lg-5(nx-i) */
    long lo = p - lg - 5L * nx; for (int i = 0; i < lg; i++) t[p - lg + i] = G[i] - '0';
    t[p] = 1; t[p + 1] = 0; t[p + 2] = 1; t[p + 3] = 0; t[p + 4] = 1; long q = p + 5;
    for (int i = 0; i < W; i++) { t[q] = Y[W - 1 - i] - '0'; t[q + 1] = 1; q += 2; }
    for (int i = 0; TL[i]; i++) t[q++] = TL[i] - '0';
    long hi = q - 1; int st = 0; long long cnt = 0;
    while (lo < span && !t[lo]) lo++;
    for (long long i = 0; i <= N; i++) {
        int x = t[p];
        int pr = 0;
        if (mode == 'r' && p >= hi) pr = 1;
        if (mode == 'l' && p <= lo) pr = 1;
        if (mode == 'h' && st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) pr = 1;
        if (mode == 'a') pr = 1;
        if (pr && cnt++ % every == 0) {
            long a = lo, b = hi; while (a < p && !t[a]) a++; while (b > p && !t[b]) b--;
            printf("%lld %c %ld ", i, 'A' + st, p - span);
            for (long z = a; z <= b; z++) { if (z == p) putchar('['); putchar('0' + t[z]); if (z == p) putchar(']'); }
            putchar('\n');
        }
        if (Hl[st][x]) { printf("HALT at step %lld\n", i); return 1; }
        t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 3 || p > 2 * span - 3) { printf("tape limit\n"); return 2; }
    }
    return 0;
}
