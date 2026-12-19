/* agAA_gtrace.c (agent AA, 2026-12-19): machine #1 from HOME(0,k,r) (as agAA_reorg.c); at every head turn whose
 * excursion since the last printed turn is >= MINSPAN, print the tape as a compressed word:  the tape is cut into
 * tokens "0^g 1" (g = number of 0s before each 1), printed as g; runs of equal tokens as g*n; the head as [S c] where
 * c is the cell it reads, placed between tokens (head inside a token: the token is split, printed as z<j>).
 *   ./_build/agAA_gtrace MAXSTEPS MINSPAN r k_1 ... k_m          (env HOMEA=a: start from HOME(a,k,r) instead) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *t;
static void emit(long a, long b) {  /* cells [a,b): print as tokens, trailing zeros as z<j> */
    int prev = -1, cnt = 0; long g = 0;
    for (long q = a; q < b; q++) {
        if (t[q]) { if ((int)g == prev) cnt++; else { if (prev >= 0) { if (cnt > 1) printf(" %d*%d", prev, cnt); else printf(" %d", prev); } prev = (int)g; cnt = 1; } g = 0; }
        else g++;
    }
    if (prev >= 0) { if (cnt > 1) printf(" %d*%d", prev, cnt); else printf(" %d", prev); }
    if (g) printf(" z%ld", g);
}
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); long MS = atol(v[2]); long R0 = atol(v[3]); long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0;
    long span = 1L << 22; t = calloc(2 * span, 1); long j = span;
    t[j++] = 1; for (long i = 0; i < A0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
    for (int i = 4; i < c; i++) { long k = atol(v[i]); for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    long lo = span, p = j + 1, hi = p, lastp = p; int st = 3, dir = 1;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (d != dir && labs(p - lastp) >= MS) { lastp = p; printf("%8lld", i); long f = lo; while (f < p && !t[f]) f++;
            emit(f, p); printf("  [%c%d]", 'A' + st, x); long l = hi; while (l > p && !t[l]) l--; emit(p + 1, l + 1); printf(" |\n"); }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
