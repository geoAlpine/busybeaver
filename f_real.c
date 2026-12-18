/* f_real.c (2026-12-18, bear): F from the blank tape; at every left epoch (new left record in state A,
 * cells lo+1, lo+2 blank, lo+3 = 1, right end = 1) print the gap word with runs of >= 6 one-gaps
 * written as [n].   ./f_real <steps>      cc -O2 -o f_real f_real.c */
#include <stdio.h>
#include <stdlib.h>
static const int W[6][2] = {{1,0},{1,0},{0,0},{1,0},{1,0},{1,0}};
static const int M[6][2] = {{1,-1},{1,1},{1,1},{1,1},{-1,-1},{1,0}};
static const int N[6][2] = {{1,4},{2,5},{3,1},{4,2},{0,0},{0,-1}};
int main(int argc, char **argv) {
    long long steps = atoll(argv[1]);
    long span = 1L << 23;
    unsigned char *tape = calloc(2 * span, 1);
    long pos = span, lo = span, hi = span; int st = 0;
    for (long long t = 1; t <= steps; t++) {
        int s = tape[pos], nx = N[st][s];
        if (nx < 0) { printf("HALT %lld\n", t); return 0; }
        tape[pos] = W[st][s]; pos += M[st][s]; st = nx;
        if (pos > hi) hi = pos;
        if (pos < lo) {
            lo = pos;
            if (lo < 8 || hi > 2 * span - 8) { printf("TAPE END at %lld\n", t); return 0; }
            if (st == 0 && !tape[lo+1] && !tape[lo+2] && tape[lo+3] && tape[hi]) {
                printf("%lld w=%ld ", t, hi - lo);
                long prev = -1, run1 = 0;
                for (long i = lo; i <= hi; i++) if (tape[i]) {
                    if (prev >= 0) {
                        long g = i - prev - 1;
                        if (g == 1) run1++;
                        else {
                            if (run1 >= 6) printf("[%ld]", run1); else while (run1--) putchar('1');
                            run1 = 0;
                            if (g < 10) printf("%ld", g); else printf("(%ld)", g);
                        }
                    }
                    prev = i;
                }
                if (run1 >= 6) printf("[%ld]", run1); else while (run1-- > 0) putchar('1');
                putchar('\n'); fflush(stdout);
            }
        }
    }
    return 0;
}
