/* agDD_tr.c (agent DD, 2026-12-20): print the tape (whole used part) with the head marked, for steps T0..T1.
 * Usage: agDD_tr MACHINE START T0 T1 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    int q = argv[2][0] - 'A';
    uint64_t t0 = strtoull(argv[3], 0, 10), t1 = strtoull(argv[4], 0, 10), t;
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h;
    for (t = 0; t <= t1; t++) {
        int r = tape[h];
        if (t >= t0) {
            printf("%10llu %c%d %4lld ", (unsigned long long)t, 'A' + q, r, (long long)(h - lo));
            for (int64_t i = lo; i <= hi; i++) { if (i == h) putchar('['); putchar('0' + tape[i]); if (i == h) putchar(']'); }
            putchar('\n');
        }
        if (nx[q][r] < 0) { printf("HALT\n"); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
    }
    return 0;
}
