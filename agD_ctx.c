/* agD_ctx.c: count head letters with right context of R cells and left context of L cells, for steps T0..T1.
 *   ./_build/agD_ctx SPEC T0 T1 L R */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1]; long long T0 = atoll(v[2]), T1 = atoll(v[3]); int L = atoi(v[4]), R = atoi(v[5]);
    int W[6][2], M[6][2], X[6][2], H[6][2];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
    long S = 1 << 24; unsigned char *t = calloc(2 * S, 1); long p = S; int st = 0;
    static long long cnt[12][1 << 12];
    for (long long i = 0; i < T1; i++) {
        int x = t[p];
        if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        if (i >= T0) { int k = 0; for (int u = -L; u <= R; u++) if (u) k = 2 * k + t[p + u]; cnt[2 * st + x][k]++; }
        t[p] = W[st][x]; p += M[st][x]; st = X[st][x];
    }
    for (int h = 0; h < 12; h++) for (int k = 0; k < (1 << (L + R)); k++) if (cnt[h][k]) {
        printf("%c%d ", 'A' + h / 2, h % 2);
        for (int u = L + R - 1; u >= R; u--) putchar('0' + (k >> u & 1)); printf("[.]");
        for (int u = R - 1; u >= 0; u--) putchar('0' + (k >> u & 1)); printf(" %lld\n", cnt[h][k]);
    }
    return 0;
}
