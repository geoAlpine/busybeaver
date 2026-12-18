/* agH_gap.c (agent H, round 7): candidate 3 in a frame with a gap G between the left words and the middle:
 *   tape at a home = [X words v0000] G [1 0101] [Y pairs v1] [tail]   (G = "" is the normal frame).
 * Builds the tape from X, Y, G, tail (or continues from agH_ymap's X_pre/Y_pre), runs N steps, and at every
 * home moment of the given gap decodes X and Y, checks X+1 and Y+1, prints the first K and every change of G
 * family (homes of the other gaps listed in GAPS are also decoded).   ./agH_gap SPEC X Y G TAIL N K GAPS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *s = v[1], *X = v[2], *Y = v[3], *G = v[4], *TL = v[5]; long long N = atoll(v[6]); int K = atoi(v[7]);
    char gaps[16][16]; int ng = 0; { char *q = strdup(v[8]); for (char *g = strtok(q, ","); g; g = strtok(0, ",")) strcpy(gaps[ng++], strcmp(g, "-") ? g : ""); }
    int W[6][2], M[6][2], S[6][2], H[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; H[q][k] = f[0] == '-'; W[q][k] = H[q][k] ? 0 : f[0] - '0'; M[q][k] = f[1] == 'R' ? 1 : -1; S[q][k] = H[q][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 22; unsigned char *t = calloc(2 * span, 1); long p = span, lo, hi; int st = 0;
    int nx = strlen(X), ny = strlen(Y), lg = strlen(G); long q = span - lg - 5L * nx; lo = q;
    for (int i = 0; i < nx; i++) t[q + 5 * i] = X[i] - '0';
    for (int i = 0; i < lg; i++) t[span - lg + i] = G[i] - '0';
    q = span; t[q] = 1; t[q + 1] = 0; t[q + 2] = 1; t[q + 3] = 0; t[q + 4] = 1; q += 5;
    for (int i = 0; i < ny; i++) { t[q] = Y[ny - 1 - i] - '0'; t[q + 1] = 1; q += 2; }
    for (int i = 0; TL[i]; i++) t[q++] = TL[i] - '0';
    hi = q - 1;
    static char px[8192], py[8192], cx[8192], cy[8192]; int pg = -2, shown = 0; long long homes = 0, notinc = 0;
    for (long long i = 0; i < N; i++) {
        int x = t[p];
        if (H[st][x]) { printf("HALT at %lld\n", i); for (long r = lo; r <= hi; r++) putchar(r == p ? 'a' + st : '0' + t[r]); putchar('\n'); return 1; }
        if (st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) {
            for (int g = 0; g < ng; g++) {
                int L = strlen(gaps[g]), ok = 1; for (int k = 0; k < L; k++) if (t[p - L + k] != gaps[g][k] - '0') ok = 0;
                if (!ok) continue;
                long r = p - L - 5; int n1 = 0; while (r >= lo) { if (t[r + 1] | t[r + 2] | t[r + 3] | t[r + 4]) ok = 0; cx[n1++] = '0' + t[r]; r -= 5; }
                for (long z = lo; z < r + 5; z++) if (t[z]) ok = 0;
                long z = p + 5; int n2 = 0; while (z + 1 <= hi && t[z + 1] == 1) { cy[n2++] = '0' + t[z]; z += 2; }
                if (hi - z + 1 > 4) ok = 0;
                if (!ok) continue;
                cx[n1] = 0; cy[n2] = 0; homes++;
                /* check +1 (strings LSB first) */
                if (pg == g) {
                    char a[8192]; strcpy(a, px); int k = 0, la = strlen(a); while (k < la && a[k] == '1') a[k++] = '0'; if (k == la) { a[la] = '1'; a[la + 1] = 0; } else a[k] = '1';
                    int la2 = strlen(a), lc = strlen(cx); int eq = 1; for (int u = 0; u < (la2 > lc ? la2 : lc); u++) { char e1 = u < la2 ? a[u] : '0', e2 = u < lc ? cx[u] : '0'; if (e1 != e2) eq = 0; }
                    char b[8192]; strcpy(b, py); k = 0; la = strlen(b); while (k < la && b[k] == '1') b[k++] = '0'; if (k == la) { b[la] = '1'; b[la + 1] = 0; } else b[k] = '1';
                    int lb = strlen(b), ld = strlen(cy); for (int u = 0; u < (lb > ld ? lb : ld); u++) { char e1 = u < lb ? b[u] : '0', e2 = u < ld ? cy[u] : '0'; if (e1 != e2) eq = 0; }
                    if (!eq) notinc++;
                }
                if (pg != g || shown < K) {
                    printf("%10lld gap=\"%s\" X=", i, gaps[g]); for (int u = n1 - 1; u >= 0; u--) putchar(cx[u]); printf(" W=%d Y=", n2); for (int u = n2 - 1; u >= 0; u--) putchar(cy[u]);
                    printf(" tail="); for (; z <= hi; z++) putchar('0' + t[z]); putchar('\n'); shown++;
                }
                strcpy(px, cx); strcpy(py, cy); pg = g; break;
            }
        }
        t[p] = W[st][x]; p += M[st][x]; st = S[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 3 || p > 2 * span - 3) { printf("tape\n"); return 2; }
    }
    printf("homes %lld, not +1 %lld\n", homes, notinc); return 0;
}
