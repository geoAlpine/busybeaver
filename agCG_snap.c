/* agCG_snap.c (agent CG, 2026-12-20): tape snapshots at visits of the tape ends.
 *   ./_build/agCG_snap SPEC N SIDE MAXPRINT [T0]
 * Runs N steps from the blank tape. SIDE = L / R: print the tape each time the head stands on the leftmost
 * (rightmost) visited cell, having arrived there by a move (not staying); only events with step >= T0, at most
 * MAXPRINT lines. SIDE = l / r: only new records on that side.
 * Each Line: step state width tape (head shown as the state letter before its cell). */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    if (c < 5) { fprintf(stderr, "usage\n"); return 2; }
    const char *s = v[1]; long long N = atoll(v[2]); char side = v[3][0]; long long mx = atoll(v[4]);
    long long t0 = c > 5 ? atoll(v[5]) : 0;
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k;
        H[q][k] = f[0] == '-'; W[q][k] = H[q][k] ? 0 : f[0] - '0'; D[q][k] = f[1] == 'R' ? 1 : -1; S[q][k] = H[q][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 24; unsigned char *t = calloc(2 * span, 1);
    long p = span, lo = p, hi = p; int q = 0; long long np = 0;
    for (long long i = 1; i <= N; i++) {
        int x = t[p];
        if (H[q][x]) { printf("HALT %lld\n", i); return 0; }
        t[p] = W[q][x]; p += D[q][x]; q = S[q][x];
        int rec = p > hi || p < lo; if (p > hi) hi = p; if (p < lo) lo = p;
        if (lo < 2 || hi > 2 * span - 2) { printf("OVF %lld\n", i); return 0; }
        if (i >= t0 && ((side == 'L' && p == lo) || (side == 'R' && p == hi) || (rec && ((side == 'l' && p == lo) || (side == 'r' && p == hi))))) {
            printf("%lld %c %ld ", i, 'A' + q, hi - lo + 1);
            for (long r = lo; r <= hi; r++) { if (r == p) putchar('A' + q); putchar('0' + t[r]); }
            putchar('\n'); if (++np >= mx) return 0;
        }
    }
    return 0;
}
