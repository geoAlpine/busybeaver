/* agCY_tr.c (agent CY, 2026-12-20): print the whole visited tape (head as [Sr]) at every step t in [T0,T1]
 * for which the head is within DL cells of the left end (DL<0: every step).
 * Usage: agCY_tr MACHINE T0 T1 DL
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    if (argc < 5) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t t0 = strtoull(argv[2], 0, 10), t1 = strtoull(argv[3], 0, 10); long dl = atol(argv[4]);
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t <= t1; t++) {
        int r = tape[h];
        if (t >= t0 && (dl < 0 || h - lo <= dl)) {
            printf("%llu %lld ", (unsigned long long)t, (long long)(h - lo));
            for (int64_t i = lo; i <= hi; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar('0' + tape[i]); }
            putchar('\n');
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 0; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 0; }
    }
    return 0;
}
