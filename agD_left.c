/* agD_left.c: print the configurations (first 1..last 1, head marked) whenever the head is at or left of the
 * leftmost 1, for steps T0..T1 (at most MAX lines).   ./_build/agD_left SPEC T0 T1 MAX */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]); int MAX = atoi(v[4]), out = 0;
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 22; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    for (long long i = 0; i < T1; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        if (i >= T0) {
            long a = lo; while (a < p && !t[a]) a++;
            if (p <= a) {
                long b = hi; while (b > p && !t[b]) b--;
                printf("%lld ", i); for (long u = p; u <= b && u < p + 120; u++) { if (u == p) printf("[%c%d]", 'A' + st, t[u]); else putchar('0' + t[u]); } printf("\n");
                if (++out >= MAX) return 0;
            }
        }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
    }
    return 0;
}
