/* agAD_words.c (agent AD, 2026-12-19): machine #1 from HOME(a,k,r) (env HOMEA=a, default 0); at every D right-turn
 * (state D, head about to move left after moving right, i.e. the end of a rightward sweep) print the tape cut into
 * words (a cut before every 0 that follows a 1: words 1, 01, 001, 0001, 011, 0111, ...), runs of equal words as w^n,
 * the head as "<D>" before the cell it reads.  Stops at the first HOME after STOPHOME (env, default 1) HOMEs (not counting
 * the start) or after MAXSTEPS.   ./_build/agAD_words MAXSTEPS r k_1 .. k_m     (env ALLTURNS=1: every turn) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *t;
static void pw(long a, long b) { /* print words of cells [a,b) */
    char prev[4096] = "", cur[4096]; int cnt = 0; long q = a;
    while (q < b) { int n = 0; cur[n++] = '0' + t[q++]; while (q < b && !(t[q] == 0 && t[q - 1] == 1) && n < 4000) cur[n++] = '0' + t[q++]; cur[n] = 0;
        if (!strcmp(cur, prev)) cnt++; else { if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); } strcpy(prev, cur); cnt = 1; } }
    if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); }
}
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); long R0 = atol(v[2]); long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0; int all = getenv("ALLTURNS") != 0;
    long span = 1L << 23; t = calloc(2 * span, 1); long j = span;
    t[j++] = 1; for (long i = 0; i < A0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
    for (int i = 3; i < c; i++) { long k = atol(v[i]); for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
    long lo = span, p = j + 1, hi = p; int st = 3, dir = 1;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (d != dir && (all || (st == 3 && d < 0))) { long f = lo; while (f < p && !t[f]) f++; long l = hi; while (l > p && !t[l]) l--;
            printf("%8lld %c", i, 'A' + st); if (f < p) pw(f, p); printf(" <%c>", 'A' + st); if (l >= p) pw(p, l + 1); printf("\n"); }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
}
