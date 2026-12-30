/* agDT_sim.c (agent DT, 2026-12-31): plain-TM check of the rule LOOP of agDT_lvm.rule / agDT_lv.rule for F06.
 * Tape: random left context, C = (00)^n, head E on b reading 0, R = (1110)^n, random right context.
 * Runs F06 and records every time E is at b reading 0.  Checks: at the k-th such time (k = 0 .. 2^n-1)
 * C's n digits read k in binary (digit 11 = 1, LSB next to b) and R's n digits read 2^n-1-k (111 = 1, 101 = 0,
 * LSB next to b); the head never leaves [b-2n, b+4n]; at k = 2^n-1 the tape is C=(11)^n, R=(1010)^n with the
 * contexts unchanged.  Usage: agDT_sim NMAX SEED
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int M[6][2] = {{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int N[6][2] = {{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T 4096
int main(int argc, char **argv) {
    int nmax = atoi(argv[1]); srand(atoi(argv[2])); int bad = 0;
    for (int n = 0; n <= nmax; n++) {
        unsigned char tp[T], ctx[T]; int b = T / 2;
        for (int i = 0; i < T; i++) tp[i] = rand() & 1;
        for (int i = 0; i < 2 * n; i++) tp[b - 2 * n + i] = 0;
        tp[b] = 0;
        for (int i = 0; i < n; i++) { tp[b + 1 + 4 * i] = 1; tp[b + 2 + 4 * i] = 1; tp[b + 3 + 4 * i] = 1; tp[b + 4 + 4 * i] = 0; }
        memcpy(ctx, tp, T);
        int h = b, s = 4; long k = 0, steps = 0, target = (1L << n) - 1; int ok = 1;
        for (;;) {
            if (h == b && s == 4 && tp[h] == 0) {      /* a return: check the two counters */
                long cv = 0, rv = 0;
                for (int d = 0; d < n; d++) {
                    int c0 = tp[b - 2 - 2 * d], c1 = tp[b - 1 - 2 * d];
                    if (c0 != c1) { ok = 0; printf("n=%d k=%ld: C digit %d not 00/11\n", n, k, d); }
                    cv |= (long)c0 << d;
                    const unsigned char *r = tp + b + 1 + 4 * d;
                    if (!(r[0] == 1 && r[2] == 1 && r[3] == 0)) { ok = 0; printf("n=%d k=%ld: R digit %d not 1x10\n", n, k, d); }
                    rv |= (long)r[1] << d;
                }
                if (cv != k || rv != target - k) { ok = 0; printf("n=%d k=%ld: C=%ld R=%ld\n", n, k, cv, rv); }
                if (k == target) break;
                k++;
            }
            if (h < b - 2 * n || h > b + 4 * n) { ok = 0; printf("n=%d: head leaves the region at %d (k=%ld)\n", n, h - b, k); break; }
            int r = tp[h]; if (s == 5 && r == 0) { ok = 0; printf("halt\n"); break; }
            tp[h] = W[s][r]; h += M[s][r]; s = N[s][r]; steps++;
            if (!ok) break;
        }
        for (int i = 0; i < T; i++) if ((i < b - 2 * n || i > b + 4 * n) && tp[i] != ctx[i]) { ok = 0; printf("n=%d: context changed at %d\n", n, i - b); break; }
        printf("n=%d returns=%ld steps=%ld %s\n", n, k, steps, ok ? "OK" : "BAD");
        bad |= !ok;
    }
    return bad;
}
