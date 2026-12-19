/* agBU_sim.c -- agent BU, 2026-12-20. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Minimal independent simulator: parses the machine string, builds HOME(a,k,r) = 1 (001)^a 01 [(001)^k_i 0001]_i (0001)^r with the
 * head two cells right of the last 1 in state D, and runs until the halt or MAXST steps (env, default 4e9). It also reports the first
 * next HOME (state D, head at a new right maximum, tape left of the head of the HOME shape) when NEXT=1.
 * stdin: lines "a r k1 .. km". Output per line: "halt <steps>" / "next HOME a r k.. at <steps>" / "cap".
 * cc -O2 -o _build/agBU_sim agBU_sim.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int home(const unsigned char *T, long lo, long h, long *pa, long *pr, long *K, long *pm) {
    if (T[h - 2] != 1 || T[h - 1] != 0) return 0;
    long x = lo; while (x < h && !T[x]) x++;
    if (x >= h) return 0;
    long a = 0, m = 0, run = 0; int ph = 0; long y = x;
    for (;;) { long z = y + 1; while (z < h && !T[z]) z++; if (z >= h) break; long g = z - y - 1; y = z;
        if (!ph) { if (g == 2) a++; else if (g == 1) ph = 1; else return 0; }
        else { if (g == 2) run++; else if (g == 3) { K[m++] = run; run = 0; if (m > 100000) return 0; } else return 0; } }
    if (ph != 1 || run || !m) return 0;
    long r = 0; while (m > 1 && K[m - 1] == 0) { m--; r++; }
    *pa = a; *pr = r; *pm = m; return 1;
}
int main(void) {
    const char *M = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], N[6][2];
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) { const char *p = M + 7 * s + 3 * b;
        if (p[2] == '-') { N[s][b] = -1; W[s][b] = D[s][b] = 0; continue; } W[s][b] = p[0] - '0'; D[s][b] = p[1] == 'R' ? 1 : -1; N[s][b] = p[2] - 'A'; }
    long long MAX = getenv("MAXST") ? atoll(getenv("MAXST")) : 4000000000LL; int NEXT = getenv("NEXT") != 0;
    static char line[1 << 20]; static long v[200000], K[200001];
    while (fgets(line, sizeof line, stdin)) {
        int c = 0; char *s = line, *e; for (;;) { long x = strtol(s, &e, 10); if (e == s) break; v[c++] = x; s = e; }
        if (c < 3) continue;
        long len = 16; for (int i = 2; i < c; i++) len += 3 * v[i] + 4; len += 3 * v[0] + 4 * v[1];
        long NN = 16 * len + (1 << 24); unsigned char *T = calloc(NN, 1); long x = NN / 2, lo = x;
        T[x++] = 1; for (long i = 0; i < v[0]; i++) { x += 2; T[x++] = 1; } x += 1; T[x++] = 1;
        for (int i = 2; i < c; i++) { for (long j = 0; j < v[i]; j++) { x += 2; T[x++] = 1; } x += 3; T[x++] = 1; }
        for (long i = 0; i < v[1]; i++) { x += 3; T[x++] = 1; }
        long h = x + 1, hi = h; int st = 3; long long t; int done = 0;
        for (t = 0; t < MAX; t++) {
            int b = T[h]; if (N[st][b] < 0) { printf("halt %lld (state %c reads %d)\n", t + 1, 'A' + st, b); done = 1; break; }
            T[h] = W[st][b]; h += D[st][b]; st = N[st][b];
            if (h < lo) lo = h;
            if (h < 8 || h >= NN - 8) { printf("off tape\n"); done = 1; break; }
            if (NEXT && h > hi) { hi = h; long a, r, m; if (st == 3 && home(T, lo, h, &a, &r, K, &m)) {
                printf("next HOME %ld %ld", a, r); for (long i = 0; i < m; i++) printf(" %ld", K[i]); printf(" at %lld\n", t + 1); done = 1; break; } }
        }
        if (!done) printf("cap %lld\n", t);
        free(T);
    }
    return 0;
}
