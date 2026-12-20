/* agCY_c0.c (agent CY, 2026-12-20): classify every C0 step of F08 by its left context.
 * p = length of the run of 1s immediately left of the head; the run is "closed" if the two cells left of it are
 * 0 0 (or lie beyond the left end of the visited tape) -- the shape "0 0 1^p [C0]".  For the closed ones print
 * step, p, whether at the left end, and the W (default 12) cells right of the head.  At the end print counts.
 * Usage: agCY_c0 MACHINE STEPS MAXPRINT [W] */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 22)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); long maxp = atol(argv[3]), np = 0; int W = argc > 4 ? atoi(argv[4]) : 12;
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    uint64_t nc0 = 0, closed_end = 0, closed_in = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (q == 2 && r == 0) {
            nc0++;
            int64_t i = h - 1; while (i >= lo && tape[i]) i--;
            long p = (long)(h - 1 - i);
            int atend = i < lo, closed = atend || (!tape[i] && (i - 1 < lo || !tape[i - 1]));
            if (closed) {
                if (atend) closed_end++; else closed_in++;
                if (np < maxp) {
                    np++;
                    printf("%llu p=%ld %s ", (unsigned long long)t, p, atend ? "end" : "in");
                    for (int64_t j = h + 1; j <= h + W; j++) putchar(j > hi ? '_' : '0' + tape[j]);
                    putchar('\n');
                }
            }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 0; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 0; }
    }
    printf("C0 %llu closed_end %llu closed_in %llu\n", (unsigned long long)nc0, (unsigned long long)closed_end, (unsigned long long)closed_in);
    return 0;
}
