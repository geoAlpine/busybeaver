/* tape_inv.c (2026-12-18, bear): does the real orbit stay inside a tape regex (tape_regex.py DFA)?
 * Runs SPEC from blank for N steps; at every step the tape contents (first 1 .. last 1) must be accepted.
 * Prints the first violation (step, state, head offset, tape as runs) or OK.
 *   ./_build/tape_inv SPEC AFILE N [T0]    (T0: check only from step T0 on, for START certificates) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1]; long long N = atoll(v[3]); long long T0 = c > 4 ? atoll(v[4]) : 0;
    FILE *F = fopen(v[2], "r"); int m; if (!F || fscanf(F, "%d", &m) != 1) return 2;
    static char line[1 << 16]; if (!fgets(line, sizeof line, F) || !fgets(line, sizeof line, F)) return 2;
    int *acc = calloc(m, sizeof(int)); { char *p = line; for (;;) { char *e; long x = strtol(p, &e, 10); if (e == p) break; acc[x] = 1; p = e; } }
    int (*A)[2] = malloc(sizeof(int[2]) * m); for (int i = 0; i < m; i++) if (fscanf(F, "%d %d", &A[i][0], &A[i][1]) != 2) return 2;
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 22; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    for (long long i = 0; i <= N; i++) {
        long a = lo, b = hi; while (a <= b && !t[a]) a++; while (b >= a && !t[b]) b--;
        int q = 0; for (long u = a; u <= b; u++) q = A[q][t[u]];
        if (i >= T0 && !acc[q]) {
            printf("VIOLATION step %lld state %c head-at %ld :", i, 'A' + st, p - a);
            for (long u = a; u <= b;) { long e = u; while (e <= b && t[e] == t[u]) e++; printf(" %d^%ld", t[u], e - u); u = e; }
            printf("\n"); return 1;
        }
        if (i == N) break;
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 1; }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x];
        if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 2 || p > 2 * S - 2) { printf("TAPE END %lld\n", i); return 0; }
    }
    printf("OK %lld\n", N); return 0;
}
