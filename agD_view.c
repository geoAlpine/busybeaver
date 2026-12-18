/* agD_view.c: print tape (first 1..last 1, plus head) with head marked [Xb], for steps in [T0,T1] every K steps,
 * or with K=0 only at direction turns.   ./_build/agD_view SPEC T0 T1 K */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]), K = atoll(v[4]);
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 22; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0, lastmv = 0;
    for (long long i = 0; i <= T1; i++) {
        int x = t[p]; int turn = H[st][x] ? 1 : (M[st][x] != lastmv);
        if (i >= T0 && ((K > 0 && (i - T0) % K == 0) || (K == 0 && turn))) {
            long a = lo, b = hi; while (a < p && !t[a]) a++; while (b > p && !t[b]) b--;
            printf("%lld ", i);
            for (long u = a; u <= b; u++) { if (u == p) printf("[%c%d]", 'A' + st, t[u]); else putchar('0' + t[u]); }
            printf("\n");
        }
        if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        lastmv = M[st][x];
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x];
        if (p < lo) lo = p; if (p > hi) hi = p;
    }
    return 0;
}
