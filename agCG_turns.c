/* agCG_turns.c (agent CG, 2026-12-20): tape at every turning point of the head in a step window.
 *   ./_build/agCG_turns SPEC T0 T1 KIND
 * KIND = L: print when the head turns from moving left to moving right (a left turning point); R: the converse; B: both.
 * Line: step state position-from-left-end tape (head = state letter before its cell). */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *s = v[1]; long long t0 = atoll(v[2]), t1 = atoll(v[3]); char kind = v[4][0];
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int b = 0; b < 2; b++) { const char *f = s + q * 7 + 3 * b;
        H[q][b] = f[0] == '-'; W[q][b] = H[q][b] ? 0 : f[0] - '0'; D[q][b] = f[1] == 'R' ? 1 : -1; S[q][b] = H[q][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 24; unsigned char *t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int q = 0, last = 0;
    for (long long i = 1; i <= t1; i++) {
        int x = t[p]; if (H[q][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[q][x];
        if (i >= t0 && last && d != last && (kind == 'B' || (kind == 'L' && d == 1) || (kind == 'R' && d == -1))) {
            printf("%lld %c %ld ", i, 'A' + q, p - lo);
            for (long r = lo; r <= hi; r++) { if (r == p) putchar('A' + q); putchar('0' + t[r]); } putchar('\n');
        }
        last = d; t[p] = W[q][x]; p += d; q = S[q][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
    return 0;
}
