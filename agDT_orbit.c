/* agDT_orbit.c (agent DT, 2026-12-31): does the plain F06 orbit (from blank) ever reach an instance of P(LOOP, n)?
 * At every E0 step at b: n = largest value with c(b-2n..b-1) = 0 and c(b+1..b+4n) = (1110)^n.  Prints a histogram of n
 * and, for each n >= NSHOW, the first time.  Also counts the 1:1 alternation: after an instance with n >= 1, whether
 * the next E0 at b is again an instance.  Usage: agDT_orbit STEPS NSHOW */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2] = {{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int M[6][2] = {{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int N[6][2] = {{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T (1 << 22)
static unsigned char tp[T];
int main(int argc, char **argv) {
    long steps = atol(argv[1]); int nshow = atoi(argv[2]);
    long hist[64] = {0}; long first[64]; for (int i = 0; i < 64; i++) first[i] = -1;
    int h = T / 2, s = 0;
    for (long t = 0; t < steps; t++) {
        int r = tp[h];
        if (s == 4 && r == 0) {
            int n = 0;
            for (;;) {
                int m = n + 1, ok = 1;
                if (h - 2 * m < 1 || h + 4 * m >= T - 1) break;
                if (tp[h - 2 * m] || tp[h - 2 * m + 1]) ok = 0;
                const unsigned char *q = tp + h + 1 + 4 * n;
                if (!(q[0] == 1 && q[1] == 1 && q[2] == 1 && q[3] == 0)) ok = 0;
                if (!ok) break;
                n = m; if (n == 63) break;
            }
            hist[n]++; if (first[n] < 0) first[n] = t;
        }
        if (s == 5 && r == 0) { printf("HALT %ld\n", t); return 0; }
        tp[h] = W[s][r]; h += M[s][r]; s = N[s][r];
        if (h < 1 || h >= T - 1) { printf("tape\n"); return 1; }
    }
    for (int n = 0; n < 64; n++) if (hist[n]) printf("n=%d count=%ld first_t=%ld%s\n", n, hist[n], first[n], n >= nshow ? " *" : "");
    return 0;
}
