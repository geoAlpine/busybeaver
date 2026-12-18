/* agH_ovtab.c (agent H, round 8): candidate 3, table of the right-counter overflow.
 * For X = HIGH followed by every L-bit low pattern, and Y = 2^W - 1 (the home just before the overflow is built
 * with X-1 and 2^W - 2), runs the real machine step by step until the first home moment after the overflow in any
 * frame G of the list (tape = [X words] G 1 0101 [Y pairs] tail), at most CAP steps, and prints
 *   low pattern | steps | G | X' as HIGH>>k plus its low bits | W' | Y' | tail
 *   ./agH_ovtab SPEC HIGH L W CAP GAPS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
int main(int c, char **v) {
    const char *s = v[1], *HIGH = v[2]; int L = atoi(v[3]), W = atoi(v[4]); long long CAP = atoll(v[5]);
    char gaps[16][16]; int ng = 0; { char *q = strdup(v[6]); for (char *g = strtok(q, ","); g; g = strtok(0, ",")) strcpy(gaps[ng++], strcmp(g, "-") ? g : ""); }
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = s + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 20; unsigned char *t = malloc(2 * span);
    int nh = strlen(HIGH);
    for (int pat = 0; pat < (1 << L); pat++) {
        /* X bits MSB first = HIGH then pat (L bits); build X-1 */
        char X[256]; int nx = nh + L; strcpy(X, HIGH); for (int i = 0; i < L; i++) X[nh + i] = '0' + ((pat >> (L - 1 - i)) & 1); X[nx] = 0;
        char Xm[256]; strcpy(Xm, X); { int i = nx - 1; while (i >= 0 && Xm[i] == '0') Xm[i--] = '1'; if (i < 0) continue; Xm[i] = '0'; }
        memset(t, 0, 2 * span); long p = span, lo = span - 5L * nx, hi, q;
        for (int i = 0; i < nx; i++) t[lo + 5 * i] = Xm[i] - '0';
        t[p] = 1; t[p + 1] = 0; t[p + 2] = 1; t[p + 3] = 0; t[p + 4] = 1; q = p + 5;
        for (int i = 0; i < W; i++) { t[q] = i ? 1 : 0; t[q + 1] = 1; q += 2; }
        t[q] = 1; hi = q;
        int st = 0, seen = 0, lastg = -1, changes = 0, MAXCH = getenv("MAXCH") ? atoi(getenv("MAXCH")) : 1; long long i;
        printf("%s |", X + nh);
        for (i = 0; i < CAP; i++) {
            int x = t[p];
            if (Hl[st][x]) { printf(" HALT after %lld\n", i); break; }
            if (i > 0 && st == 0 && x == 1 && t[p + 1] == 0 && t[p + 2] == 1 && t[p + 3] == 0 && t[p + 4] == 1) {
                int done = 0;
                for (int g = 0; g < ng && !done; g++) {
                    int lg = strlen(gaps[g]), ok = 1; for (int k = 0; k < lg; k++) if (t[p - lg + k] != gaps[g][k] - '0') ok = 0;
                    if (!ok) continue;
                    long r = p - lg - 5; char cx[512]; int n1 = 0; while (r >= lo) { if (t[r + 1] | t[r + 2] | t[r + 3] | t[r + 4]) ok = 0; cx[n1++] = '0' + t[r]; r -= 5; }
                    for (long z = lo; z < r + 5; z++) if (t[z]) ok = 0;
                    long z = p + 5; char cy[2048]; int n2 = 0; while (z + 1 <= hi && t[z + 1] == 1) { cy[n2++] = '0' + t[z]; z += 2; }
                    if (hi - z + 1 > 3 || !ok) continue;
                    seen++;
                    if (seen == 1) { lastg = g; done = 1; continue; }   /* the home with Y = 2^W - 1 */
                    if (g == lastg) { done = 1; continue; }
                    lastg = g; changes++;
                    /* X' : strip leading zeros */
                    while (n1 > 0 && cx[n1 - 1] == '0') n1--;
                    int k = -1; for (int kk = 0; kk <= nx; kk++) { /* X' == X >> kk ? */ int m = nx - kk; int eq = (m == n1 || (m <= 0 && n1 == 0)); if (m < 0) m = 0;
                        if (eq) for (int u = 0; u < m; u++) if (X[u] != cx[n1 - 1 - u]) { eq = 0; break; } if (eq && m >= 0) { k = kk; break; } }
                    printf(" %8lld G=\"%s\" X'=", i, gaps[g]); if (k >= 0) printf("X>>%d", k); else { printf("?"); for (int u = n1 - 1; u >= 0 && u >= n1 - 40; u--) putchar(cx[u]); }
                    printf(" W'=%d Y'=", n2); int top = n2 - 1; while (top > 0 && cy[top] == '0') top--; for (int u = top; u >= 0; u--) putchar(cy[u]);
                    printf(" tail="); for (; z <= hi; z++) putchar('0' + t[z]); printf(changes >= MAXCH ? "\n" : " ;"); done = 1;
                }
                if (done && changes >= MAXCH) break;
            }
            t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
        }
        if (i >= CAP) printf(" no home within %lld\n", CAP);
    }
    return 0;
}
