/* agAA_w0.c (agent AA, 2026-12-19): machine #1 from HOME(a,k,r) (env HOMEA, default 0): print every configuration
 * "$ A | w" (state A at the left end of the tape, everything left of it blank, A reading 0) and every HOME-shaped
 * D record "1 (001)^a 01 ... 0 D | $", up to MAXSTEPS steps; w is printed split before every "0" that follows a 1-run
 * (so complemented segments show as 011 011 0111 ...).   ./_build/agAA_w0 MAXSTEPS r k_1 .. k_m */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); long R0 = atol(v[2]); long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0;
    long span = 1L << 22; unsigned char *t = calloc(2 * span, 1); long j = span;
    t[j++] = 1; for (long i = 0; i < A0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
    for (int i = 3; i < c; i++) { long k = atol(v[i]); for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    long lo = span, p = j + 1, hi = p; int st = 3;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        long f0 = lo; while (f0 < p && !t[f0]) f0++;
        if (st == 0 && x == 0 && f0 == p && (p == lo || 1)) {   /* A on the blank left of the tape (no 1 left of it) */
            long l = hi; while (l > p && !t[l]) l--;
            printf("%lld W0:", i);
            for (long q = p + 1; q <= l + 1; q++) { if (!t[q] && t[q - 1] && q > p + 1) putchar(' '); putchar('0' + t[q]); }
            putchar('\n');
        }
        t[p] = W[st][x]; p += D[st][x]; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
