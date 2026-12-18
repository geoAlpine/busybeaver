/* agE_find.c: print configurations (first 1..last 1, head marked) at steps T0..T1 where the head letter is H
 * (e.g. B1) and the cells to the right of the head start with the string PAT. At most MAX lines.
 *   ./_build/agE_find SPEC T0 T1 HEAD PAT MAX */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]); int hs = v[4][0] - 'A', hb = v[4][1] - '0';
    const char *pat = v[5]; int pl = strlen(pat), MAX = atoi(v[6]), out = 0;
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 23; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    for (long long i = 0; i < T1; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        if (i >= T0 && st == hs && x == hb) {
            int ok = 1; for (int u = 0; u < pl; u++) if (t[p + 1 + u] != pat[u] - '0') { ok = 0; break; }
            if (ok) {
                long a = lo, b = hi; while (a < p && !t[a]) a++; while (b > p && !t[b]) b--;
                printf("%lld ", i);
                for (long u = a; u <= b; u++) { if (u == p) printf("[%c%d]", 'A' + st, t[u]); else putchar('0' + t[u]); }
                putchar('\n'); if (++out >= MAX) return 0;
            }
        }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x];
        if (p < lo) lo = p;
        if (p > hi) hi = p;
    }
    return 0;
}
