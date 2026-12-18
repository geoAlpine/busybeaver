/* agD_gap.c: at every step in [T0,T1], find the first "00" in the tape; r = length of the 1-run just before it,
 * g = length of that 0-run.  Count (state, head position class, r mod 2, g mod 5).
 * head class: L = left of the 1-run, R = inside the 1-run, G = inside the gap, X = right of the gap.
 *   ./_build/agD_gap SPEC T0 T1 */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]);
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 22; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S; int st = 0;
    static long long cnt[6][2][4][2][5];
    for (long long i = 0; i < T1; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        if (i >= T0) {
            long a = lo; while (!t[a]) a++;
            long z = a; while (!(t[z] == 0 && t[z + 1] == 0)) z++;      /* first 00 */
            long r0 = z; while (t[r0 - 1]) r0--;                         /* 1-run [r0, z) */
            long g1 = z; while (!t[g1]) g1++;                             /* gap [z, g1) */
            int cls = p < r0 ? 0 : p < z ? 1 : p < g1 ? 2 : 3;
            cnt[st][x][cls][(z - r0) & 1][(g1 - z) % 5]++;
        }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x]; if (p < lo) lo = p;
    }
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) for (int k = 0; k < 4; k++) for (int r = 0; r < 2; r++) for (int g = 0; g < 5; g++)
        if (cnt[f][b][k][r][g]) printf("%c%d %c r%%2=%d g%%5=%d %lld\n", 'A' + f, b, "LRGX"[k], r, g, cnt[f][b][k][r][g]);
    return 0;
}
