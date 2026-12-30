/* agEA_init.c (agent EA, 2026-12-31): run F15 from the blank tape (start state A or B) for exactly T steps and print
 * the configuration as a rule_check Q line ("Q <state> $ <L runs> | <R runs> $", runs as 1^k / 0^k), plus the
 * run-length dump in agDW_sim notation.  usage: agEA_init A|B T */
#include <stdio.h>
#include <stdlib.h>
static const char *M = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
#define NC (1L << 24)
static unsigned char tp[NC];
int main(int argc, char **argv) {
    if (argc < 3) return 1;
    int wr[6][2], mv[6][2], nx[6][2];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M + 7 * q + 3 * r;
        if (p[2] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    int q = argv[1][0] - 'A'; long long T = atoll(argv[2]);
    long h = NC / 2, lo = h, hi = h;
    for (long long t = 0; t < T; t++) {
        int r = tp[h];
        if (nx[q][r] < 0) { printf("HALT %lld\n", t); return 0; }
        tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 2 || h > NC - 3) { printf("TAPE\n"); return 1; }
    }
    long a = lo; while (a < h && !tp[a]) a++;
    long b = hi + 1; while (b > h && !tp[b - 1]) b--;
    int nr = 0;
    printf("Q %c $", 'A' + q);
    for (long i = a; i < h;) { long j = i; while (j < h && tp[j] == tp[i]) j++; printf(" %d^%ld", tp[i], j - i); nr++; i = j; }
    printf(" |");
    for (long i = h; i < b;) { long j = i; while (j < b && tp[j] == tp[i]) j++; printf(" %d^%ld", tp[i], j - i); nr++; i = j; }
    printf(" $\n# runs %d  cells L %ld R %ld  state %c  head-cell %d next %d\n", nr, h - a, b - h, 'A' + q, tp[h], tp[h + 1]);
    printf("# DUMP L:");
    for (long i = a; i < h;) { long j = i; while (j < h && tp[j] == tp[i]) j++; printf(" %c%ld", tp[i] ? 'a' : '.', j - i); i = j; }
    printf(" | R:");
    for (long i = h + 2; i < b;) { long j = i; while (j < b && tp[j] == tp[i]) j++; printf(" %c%ld", tp[i] ? 'a' : '.', j - i); i = j; }
    printf("\n");
    return 0;
}
