/* agAT_at.c (agent AT, 2026-12-19): machine #1 from a word tape; stop the FIRST time the head stands on the cell marked by
 * the token "|" (placed between words; the head cell is the first cell after it) and print state, the cells left of the
 * head and the cells from the head on (raw 0/1, with spaces between the original words is not attempted).
 *   ./_build/agAT_at MAXSTEPS "<A> 011^11 01 011^5 | 0111 011011 0111 01"     (env SKIP=k: stop at the (k+1)-th visit) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---"; int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 22; unsigned char *t = calloc(2 * span, 1); long j = span, p = -1, mark = -1; int st = 0; long skip = getenv("SKIP") ? atol(getenv("SKIP")) : 0;
    char *ss = strdup(argv[2]);
    for (char *tk = strtok(ss, " "); tk; tk = strtok(0, " ")) {
        if (tk[0] == '<') { st = tk[1] - 'A'; p = j; continue; }
        if (tk[0] == '|') { mark = j; continue; }
        char *ee = strchr(tk, '^'); long nn = 1; if (ee) { *ee = 0; nn = atol(ee + 1); } for (long u = 0; u < nn; u++) for (char *q = tk; *q; q++) t[j++] = *q - '0'; }
    long lo = span, hi = j; long MX = atol(argv[1]);
    for (long i = 0; i <= MX; i++) {
        if (p == mark && i > 0 && skip-- <= 0) {
            long f = lo; while (f < p && !t[f]) f++; long l = hi; while (l > p && !t[l]) l--;
            printf("step %ld state %c  L: ", i, 'A' + st); for (long q = f; q < p; q++) putchar('0' + t[q]); printf("  R: "); for (long q = p; q <= l; q++) putchar('0' + t[q]); printf("\n"); return 0; }
        int x = t[p]; if (H[st][x]) { printf("HALT %ld\n", i); return 0; }
        int d = D[st][x]; t[p] = W[st][x]; p += d; st = S[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    printf("not reached\n"); return 0;
}
