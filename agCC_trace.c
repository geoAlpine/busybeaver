/* agCC_trace.c (agent CC): print the tape (head = state letter before its cell) at steps t0..t1 every k steps.
 *   ./_build/agCC_trace SPEC t0 t1 k */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *s = v[1]; long long t0 = atoll(v[2]), t1 = atoll(v[3]), k = atoll(v[4]);
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int b = 0; b < 2; b++) { const char *f = s + q * 7 + 3 * b;
        H[q][b] = f[0] == '-'; W[q][b] = H[q][b] ? 0 : f[0] - '0'; D[q][b] = f[1] == 'R' ? 1 : -1; S[q][b] = H[q][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 26; unsigned char *t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int q = 0;
    for (long long i = 0; i <= t1; i++) {
        if (i >= t0 && (i - t0) % k == 0) { printf("%lld ", i); for (long r = lo; r <= hi; r++) { if (r == p) putchar('A' + q); putchar('0' + t[r]); } putchar('\n'); }
        int x = t[p]; if (H[q][x]) { printf("HALT %lld\n", i); return 0; }
        t[p] = W[q][x]; p += D[q][x]; q = S[q][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
