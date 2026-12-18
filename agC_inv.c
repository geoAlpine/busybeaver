/* agC_inv.c (agent C): like tape_inv.c but lists up to MAXV violations (only when the run-shape changes).
 * ./agC_inv SPEC AFILE N [MAXV]
 * was: tape_inv.c (2026-12-18, bear): does the real orbit stay inside a tape regex (tape_regex.py DFA)?
 * Runs SPEC from blank for N steps; at every step the tape contents (first 1 .. last 1) must be accepted.
 * Prints the first violation (step, state, head offset, tape as runs) or OK.
 *   ./_build/tape_inv SPEC AFILE N */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1]; long long N = atoll(v[3]); int nv = 0, maxv = c > 4 ? atoi(v[4]) : 30;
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
        static unsigned long long seen[1 << 16]; int dup = 0;
        if (!acc[q] && i >= (getenv("T0") ? atoll(getenv("T0")) : 0)) { unsigned long long hh = 1469598103934665603ULL; for (long u = a; u <= b;) { long e = u; while (e <= b && t[e] == t[u]) e++; long L = e - u; if (L > 6) L = 6; hh = (hh ^ (t[u] * 16 + L)) * 1099511628211ULL; u = e; }
          size_t sl = hh & 0xffff; while (seen[sl]) { if (seen[sl] == hh) { dup = 1; break; } sl = (sl + 1) & 0xffff; } if (!dup) seen[sl] = hh; }
        if (!acc[q] && !dup && i >= (getenv("T0") ? atoll(getenv("T0")) : 0)) {
            printf("VIOLATION step %lld state %c head-at %ld :", i, 'A' + st, p - a);
            for (long u = a; u <= b;) { long e = u; while (e <= b && t[e] == t[u]) e++; printf(" %d^%ld", t[u], e - u); u = e; }
            printf("\n"); if (++nv >= maxv) return 1; continue;
        }
        if (i == N) break;
        goto step; step:;
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 1; }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x];
        if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 2 || p > 2 * S - 2) { printf("TAPE END %lld\n", i); return 0; }
    }
    printf("OK %lld\n", N); return 0;
}
