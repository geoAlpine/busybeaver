/* agDB_tr.c (agent DB, 2026-12-20): print the full tape with head after every step in [T0, T0+N).
 * Usage: agDB_tr MACHINE START T0 N [onlyturn]   onlyturn=1: print only at steps where the move direction changes. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 24)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    int q = argv[2][0] - 'A';
    uint64_t T0 = strtoull(argv[3], 0, 10), N = strtoull(argv[4], 0, 10);
    int ot = argc > 5 ? atoi(argv[5]) : 0;
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int lastmv = 0;
    for (uint64_t t = 0; t < T0 + N; t++) {
        int r = tape[h];
        if (t >= T0 && (!ot || mv[q][r] != lastmv)) {
            printf("%llu ", (unsigned long long)t);
            for (int64_t i = lo; i <= hi; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar('0' + tape[i]); }
            putchar('\n');
        }
        if (nx[q][r] < 0) { printf("HALT\n"); return 0; }
        lastmv = mv[q][r];
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
    }
    return 0;
}
