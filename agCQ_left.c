/* agCQ_left.c (agent CQ, 2026-12-20): from canonical C(W) of F09's table, print the left part of the tape each time the
 * head comes within 2 cells of the leftmost 1 (a "left visit"), for at most MAXOUT visits (every EVERY-th one), or until
 * the next canonical configuration.  ./_build/agCQ_left W NSTEPS EVERY MAXOUT
 * Line: visit# step state width  <tape from leftmost 1, whole tape to the right end>  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SPAN (1L << 23)
static unsigned char t[2 * SPAN];
static const int WR[6][2] = {{1,1},{1,1},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{1,1},{-1,-1},{1,-1},{-1,-1},{-1,1},{-1,0}};
static const int NS[6][2] = {{1,0},{2,4},{0,3},{1,2},{5,4},{1,-1}};
int main(int c, char **v) {
    long long N = atoll(v[2]), EV = atoll(v[3]), MX = atoll(v[4]);
    long p = SPAN, x = SPAN; t[x++] = 0; t[x++] = 0;
    for (char *s = v[1]; *s; s++) { t[x++] = 1; t[x++] = *s == '1'; }
    t[x++] = 1; t[x++] = 1; long hi = x - 1, lo = p;
    int q = 2, near = 0; long long nv = 0, no = 0;
    for (long long i = 1; i <= N; i++) {
        int b = t[p];
        if (NS[q][b] < 0) { printf("HALT %lld\n", i); return 0; }
        t[p] = WR[q][b]; p += MV[q][b]; q = NS[q][b];
        if (p > hi) hi = p; if (p < lo) lo = p;
        long l1 = lo; while (l1 < hi && !t[l1]) l1++;
        if (p <= l1 + 1) { if (!near) { near = 1; nv++;
            if (nv % EV == 0) { printf("%lld %lld %c %ld ", nv, i, 'A' + q, hi - l1);
                for (long y = l1; y <= hi; y++) putchar(y == p ? 'A' + q : '0' + t[y]); putchar('\n'); fflush(stdout);
                if (++no >= MX) return 0; } } }
        else if (p > l1 + 6) near = 0;
    }
    printf("END\n"); return 0;
}
