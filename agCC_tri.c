/* agCC_tri.c (agent CC, 2026-12-20): triage simulator for BB(6) holdouts.
 *   ./_build/agCC_tri SPEC N [OUTTAPE]
 * Runs N steps from the blank tape (own table parser), prints:
 *   width at t = N/10^k, records per side, and "jumps": records whose waiting time since the previous record on
 *   that side exceeds 4x the previous waiting time (epoch-like events), at most 40 per side;
 *   OUTTAPE (optional): final tape, head shown as the state letter before the head cell.
 * Tape: 2^27 cells each side of the start; OVF if exceeded. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    if (c < 3) { fprintf(stderr, "usage\n"); return 2; }
    const char *s = v[1]; long long N = atoll(v[2]);
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k;
        H[q][k] = f[0] == '-'; W[q][k] = H[q][k] ? 0 : f[0] - '0'; D[q][k] = f[1] == 'R' ? 1 : -1; S[q][k] = H[q][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 27; unsigned char *t = calloc(2 * span, 1);
    long p = span, lo = p, hi = p; int q = 0;
    long long nrec[2] = {0, 0}, last[2] = {0, 0}, gap[2] = {1, 1}; int nj[2] = {0, 0};
    long long jt[2][40]; long jw[2][40];
    long long nextck = 1; while (nextck * 10 <= N) nextck *= 10; long long ck = 1;
    long long i;
    for (i = 1; i <= N; i++) {
        int x = t[p];
        if (H[q][x]) { printf("%s HALT %lld\n", s, i); return 0; }
        t[p] = W[q][x]; p += D[q][x]; q = S[q][x];
        int side = -1;
        if (p > hi) { hi = p; side = 1; } else if (p < lo) { lo = p; side = 0; }
        if (side >= 0) {
            long long g = i - last[side];
            if (nrec[side] > 2 && g > 4 * gap[side] && nj[side] < 40) { jt[side][nj[side]] = i; jw[side][nj[side]] = hi - lo + 1; nj[side]++; }
            gap[side] = g; last[side] = i; nrec[side]++;
            if (lo < 2 || hi > 2 * span - 2) { printf("%s OVF %lld\n", s, i); return 0; }
        }
        if (i == ck) { printf("w@%lld=%ld ", i, hi - lo + 1); ck *= 10; }
    }
    printf("\n%s RUN %lld w=%ld recL=%lld recR=%lld lastL=%lld lastR=%lld\n", s, N, hi - lo + 1, nrec[0], nrec[1], last[0], last[1]);
    for (int sd = 0; sd < 2; sd++) { printf("jumps%c:", "LR"[sd]); for (int j = 0; j < nj[sd]; j++) printf(" %lld/%ld", jt[sd][j], jw[sd][j]); printf("\n"); }
    if (c > 3) { FILE *F = fopen(v[3], "w"); for (long r = lo; r <= hi; r++) { if (r == p) fputc('A' + q, F); fputc('0' + t[r], F); } fputc('\n', F); fclose(F); }
    return 0;
}
