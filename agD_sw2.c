/* agD_sweep.c: at every B0 step (B writes 1, C starts a sweep) in [T0,T1]: r = 1-run right of B's cell,
 * g = 0-run after it, a = 1-run left of B's cell (0 if B's cell is left of the leftmost 1), nL = number of runs
 * of 1s left of B's cell.  Count (r%2, g%5 (g>=5 ? g%5 : g exact as g+10), a%2, a==0, nL%2).
 *   ./_build/agD_sweep SPEC T0 T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]);
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 22; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S; int st = 0;
    static long long cnt2[16][16][16];
    for (long long i = 0; i < T1; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        if (i >= T0 && st == 1 && x == 0) {
            long u = p + 1; while (t[u]) u++; long r = u - p - 1; long e = u; while (!t[e] && e < p + 100000) e++; long g = e - u;
            long w = p - 1; while (w >= lo && t[w]) w--; long a = p - 1 - w;
            long first = lo; while (!t[first]) first++; int nL = 0; for (long k = first; k < p; k++) if (t[k] && !t[k - 1]) nL++;
            int gc = g < 5 ? 10 + g : g % 5;
            cnt2[r > 14 ? 15 : r][gc][a > 14 ? 15 : a]++; (void)nL;
        }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x]; if (p < lo) lo = p;
    }
    for (int r = 0; r < 16; r++) for (int g = 0; g < 16; g++) for (int a = 0; a < 16; a++) if (cnt2[r][g][a]) printf("r=%d g%s%d a=%d %lld\n", r, g >= 10 ? "=" : "%5=", g >= 10 ? g - 10 : g, a, cnt2[r][g][a]);
    return 0;
}
