/* agAA_rtrace.c (agent AA, 2026-12-19): machine #1, print the tape at every head turn (direction change) starting
 * from HOME(0,k,r) (built as in agAA_reorg.c), up to MAXSTEPS steps.  ./_build/agAA_rtrace MAXSTEPS r k_1 ... k_m
 * Each line: step, state, tape from the left end (head shown as the state letter before its cell). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); long R0 = atol(v[2]);
    long span = 1L << 20; unsigned char *t = calloc(2 * span, 1); long j = span;
    t[j++] = 1; t[j++] = 0; t[j++] = 1;
    for (int i = 3; i < c; i++) { long k = atol(v[i]); for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    long lo = span - 40, p = j + 1, hi = p; int st = 3, dir = 1;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (d != dir) { printf("%7lld %c ", i, 'A' + st); for (long q = lo; q <= hi + 1; q++) { if (q == p) putchar('A' + st); putchar('0' + t[q]); } putchar('\n'); }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
