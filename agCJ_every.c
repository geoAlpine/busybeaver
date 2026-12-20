/* agCJ_every.c (agent CJ, 2026-12-20): print the tape every K steps in [T0,T1], from the blank tape or from a given tape.
 *   ./_build/agCJ_every SPEC T0 T1 K [TAPE]
 * TAPE (optional): cells 0/1 with the head shown as the state letter before its cell (blank outside). Steps count from it.
 * Line: step state headpos(from left end of visited span) width tape (head = state letter before its cell). HALT <step> on halt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    if (c < 5) { fprintf(stderr, "usage\n"); return 2; }
    const char *s = v[1]; long long t0 = atoll(v[2]), t1 = atoll(v[3]), K = atoll(v[4]);
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int b = 0; b < 2; b++) { const char *f = s + q * 7 + 3 * b;
        H[q][b] = f[0] == '-'; W[q][b] = H[q][b] ? 0 : f[0] - '0'; D[q][b] = f[1] == 'R' ? 1 : -1; S[q][b] = H[q][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 24; unsigned char *t = calloc(2 * span, 1); long p = span, lo = p, hi = p; int q = 0;
    if (c > 5) { long pos = span; p = -1; for (char *x = v[5]; *x; x++) { if (*x >= 'A' && *x <= 'F') { q = *x - 'A'; p = pos; } else t[pos++] = *x - '0'; }
        if (p < 0) { printf("BADTAPE\n"); return 1; } hi = pos - 1; if (hi < p) hi = p; }
    for (long long i = 0; i <= t1; i++) {
        if (i >= t0 && (i - t0) % K == 0) {
            printf("%lld %c %ld %ld ", i, 'A' + q, p - lo, hi - lo + 1);
            for (long r = lo; r <= hi; r++) { if (r == p) putchar('A' + q); putchar('0' + t[r]); } putchar('\n');
        }
        if (i == t1) break;
        int x = t[p]; if (H[q][x]) { printf("HALT %lld\n", i + 1); return 0; }
        t[p] = W[q][x]; p += D[q][x]; q = S[q][x]; if (p > hi) hi = p; if (p < lo) lo = p;
        if (lo < 2 || hi > 2 * span - 2) { printf("OVF %lld\n", i); return 0; }
    }
    return 0;
}
