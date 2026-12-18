/* agH_xyrun.c (agent H, round 7): build the candidate-3 home tape from X, Y (binary, MSB first) and a right tail,
 *   tape = [X as words v0000, MSB first] [1 0101] [Y as pairs v1, LSB first] [tail]   head on the '1' after X, state A,
 * run N steps and print the tape at the first K home moments (state A reading 1 followed by 0101) and on halting.
 *   ./agH_xyrun SPEC X Y TAIL N K */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1], *X = v[2], *Y = v[3], *TL = v[4]; long long N = atoll(v[5]); int K = atoi(v[6]);
    int W[6][2], M[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; H[q][k] = f[0] == '-'; W[q][k] = H[q][k] ? 0 : f[0] - '0'; M[q][k] = f[1] == 'R' ? 1 : -1; S[q][k] = H[q][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 22; unsigned char *t = calloc(2 * span, 1); long p = span, lo, hi; int st = 0;
    long q = span; int nx = strlen(X), ny = strlen(Y);
    q -= 5L * nx; lo = q; for (int i = 0; i < nx; i++) { t[q + 5 * i] = X[i] - '0'; }
    q = span; t[q] = 1; t[q + 1] = 0; t[q + 2] = 1; t[q + 3] = 0; t[q + 4] = 1; q += 5;
    for (int i = 0; i < ny; i++) { t[q] = Y[ny - 1 - i] - '0'; t[q + 1] = 1; q += 2; }
    for (int i = 0; TL[i]; i++) t[q++] = TL[i] - '0';
    hi = q - 1; p = span;
    int shown = 0;
    for (long long i = 0; i < N; i++) {
        int x = t[p];
        if (H[st][x]) { printf("HALT at %lld:\n", i); for (long r = lo; r <= hi; r++) putchar(r == p ? 'a' + st : '0' + t[r]); putchar('\n'); return 1; }
        if (i > 0 && st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1 && shown < K) {
            int ok = 1; long r = p - 5; while (r >= lo) { if (t[r + 1] | t[r + 2] | t[r + 3] | t[r + 4]) ok = 0; r -= 5; }
            for (long z = lo; z < r + 5; z++) if (t[z]) ok = 0;
            if (ok || getenv("ALL")) {
                if (getenv("DEC") && ok) {
                    printf("%10lld X=", i); int any = 0; for (long z = lo; z < p; z += 5) { if (t[z]) any = 1; if (any) putchar('0' + t[z]); } if (!any) putchar('0');
                    long z = p + 5; char yb[8192]; int ny2 = 0, okp = 1; while (z + 1 <= hi && t[z + 1] == 1) { yb[ny2++] = '0' + t[z]; z += 2; }
                    printf(" W=%d Y=", ny2); for (int k = ny2 - 1; k >= 0; k--) putchar(yb[k]); printf(" tail="); for (; z <= hi; z++) putchar('0' + t[z]); (void)okp; putchar('\n');
                } else { printf("%10lld %s ", i, ok ? "home" : "----"); for (long z = lo; z <= hi; z++) putchar(z == p ? '|' : '0' + t[z]); putchar('\n'); }
                shown++;
            }
        }
        t[p] = W[st][x]; p += M[st][x]; st = S[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 3 || p > 2 * span - 3) { printf("tape\n"); return 2; }
    }
    printf("no halt in %lld\n", N); return 0;
}
