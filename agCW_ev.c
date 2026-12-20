/* agCW_ev.c (agent CW, 2026-12-20): print every occurrence of the event (state Q reads R) from the blank tape:
 * step, head position relative to the leftmost / rightmost visited cell, and the window of radius RADW.
 * Usage: agCW_ev MACHINE STEPS Q R RADW MAXPRINT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 25)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    if (argc < 7) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int Q = argv[3][0] - 'A', RR = atoi(argv[4]), rad = atoi(argv[5]);
    long maxp = atol(argv[6]), np = 0, tot = 0;
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (q == Q && r == RR) {
            tot++;
            if (np < maxp) {
                np++;
                printf("t=%llu pos-lo=%lld hi-pos=%lld  ", (unsigned long long)t, (long long)(h - lo), (long long)(hi - h));
                for (int64_t i = h - rad; i <= h + rad; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar(i < lo || i > hi ? '_' : '0' + tape[i]); }
                putchar('\n');
            }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("total %ld\n", tot);
    return 0;
}
