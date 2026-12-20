/* agCG_run.c (agent CG, 2026-12-20): run a machine from a given finite tape (blank outside).
 *   ./_build/agCG_run SPEC N [PRINT]   reads tapes from stdin, one per line: cells 0/1 with the head shown as the
 *   state letter before its cell. For each line prints "HALT <step> <width>" or "RUN <N> <width>" (width = visited span).
 *   PRINT=1: also print the final tape. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char buf[1 << 22];
int main(int c, char **v) {
    const char *s = v[1]; long long N = atoll(v[2]); int pr = c > 3 ? atoi(v[3]) : 0;
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int b = 0; b < 2; b++) { const char *f = s + q * 7 + 3 * b;
        H[q][b] = f[0] == '-'; W[q][b] = H[q][b] ? 0 : f[0] - '0'; D[q][b] = f[1] == 'R' ? 1 : -1; S[q][b] = H[q][b] ? 0 : f[2] - 'A'; }
    long span = 1L << 24; unsigned char *t = malloc(2 * span);
    while (fgets(buf, sizeof buf, stdin)) {
        memset(t, 0, 2 * span); long pos = span, p = -1; int q = 0;
        for (char *x = buf; *x && *x != '\n'; x++) { if (*x >= 'A' && *x <= 'F') { q = *x - 'A'; p = pos; } else t[pos++] = *x - '0'; }
        long lo = span, hi = pos - 1; if (p < 0) { printf("BADTAPE\n"); continue; }
        long long i; int halted = 0;
        for (i = 1; i <= N; i++) {
            int x = t[p]; if (H[q][x]) { halted = 1; break; }
            t[p] = W[q][x]; p += D[q][x]; q = S[q][x]; if (p > hi) hi = p; if (p < lo) lo = p;
            if (lo < 2 || hi > 2 * span - 2) { printf("OVF %lld\n", i); halted = 2; break; }
        }
        if (halted == 2) continue;
        printf("%s %lld %ld\n", halted ? "HALT" : "RUN", halted ? i : N, hi - lo + 1);
        if (pr) { for (long r = lo; r <= hi; r++) { if (r == p) putchar('A' + q); putchar('0' + t[r]); } putchar('\n'); }
        fflush(stdout);
    }
    return 0;
}
