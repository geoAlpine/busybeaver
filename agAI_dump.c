/* agAI_dump.c (agent AI, 2026-12-19): machine #1 from a tape written in words (as agAE_tok: "w^n" tokens, "<S>" puts the head),
 * run until the K-th turn of kind KIND (env KIND: "D" = D turning left after moving right (default), "B", "any") or MAXSTEPS,
 * then print the raw cells:  STATE left | right  (left from the first nonblank, right to the last nonblank), and the step count.
 *   ./_build/agAI_dump MAXSTEPS K "tape"    (used to write the Q side of a rule from a concrete instance; it proves nothing) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); long K = atol(v[2]); const char *kind = getenv("KIND") ? getenv("KIND") : "D";
    long span = 1L << 22; unsigned char *t = calloc(2 * span, 1); long j = span, p = -1; int st = 0;
    char *s = strdup(v[3]); for (char *tk = strtok(s, " "); tk; tk = strtok(0, " ")) {
        if (tk[0] == '<') { st = tk[1] - 'A'; p = j; continue; }
        char *e = strchr(tk, '^'); long n = 1; if (e) { *e = 0; n = atol(e + 1); }
        for (long u = 0; u < n; u++) for (char *q = tk; *q; q++) t[j++] = *q - '0'; }
    long lo = span, hi = j > p ? j : p; int dir = 0; long cnt = 0; long long i;
    for (i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (dir && d != dir && ((!strcmp(kind, "any")) || (kind[0] == 'A' + st && d < 0)) && ++cnt == K) break;
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
    }
    long f = lo; while (f < p && !t[f]) f++; long l = hi; while (l >= p && !t[l]) l--;
    printf("%c ", 'A' + st); for (long q = f; q < p; q++) putchar('0' + t[q]); printf(" | "); for (long q = p; q <= l; q++) putchar('0' + t[q]); printf("   (step %lld)\n", i);
}
