/* agCY_lend.c (agent CY, 2026-12-20): at every step with the head at most DL cells from the left end, print
 * state, symbol, head offset and the tape from the left end up to 3 cells past the first "defect" (two equal adjacent
 * cells) strictly right of head+1.  Usage: agCY_lend MACHINE STEPS DL
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); long dl = atol(argv[3]);
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (h - lo <= dl) {
            int64_t i = h + 2; while (i < hi + 2 && tape[i] != tape[i + 1]) i++;
            printf("%c%d %lld ", 'A' + q, r, (long long)(h - lo));
            for (int64_t j = lo; j <= i + 3; j++) { if (j == h) putchar('['); putchar('0' + tape[j]); if (j == h) putchar(']'); }
            putchar('\n');
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 0; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 0; }
    }
    return 0;
}
