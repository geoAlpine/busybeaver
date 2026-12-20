/* agCY_00.c (agent CY, 2026-12-20): track interior "00" pairs (both cells inside [lo,hi]) that do not contain the head cell.
 * Every time the number of such pairs grows, print step, the creating transition, offsets from both tape ends and a radius-8 window after the step.
 * At the end print how many steps had at least one 00 pair.  Usage: agCY_00 MACHINE STEPS MAXPRINT [DUMP]  (DUMP: also print a "W" line for every 00 pair away from the head at every step) */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t *tape; static int64_t lo, hi;
static int pr(int64_t i) { return i >= lo && i + 1 <= hi && !tape[i] && !tape[i + 1]; }
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); long maxp = atol(argv[3]), np = 0; int dump = argc > 4;
    tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2; lo = hi = h; int q = 0; long cnt = 0, prevaway = 0; uint64_t with = 0, created = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 0; }
                long before = pr(h - 2) + pr(h - 1) + pr(h) + pr(h + 1);
        int q0 = q; tape[h] = wr[q][r]; int64_t h0 = h; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        long after = pr(h0 - 2) + pr(h0 - 1) + pr(h0) + pr(h0 + 1);
        cnt += after - before;
        long away = cnt - pr(h - 1) - pr(h);
        
        if (away > prevaway) {
            created++;
            if (np < maxp) {
                np++;
                printf("%llu %c%d pos-lo=%lld hi-pos=%lld ", (unsigned long long)t, 'A' + q0, r, (long long)(h0 - lo), (long long)(hi - h0));
                for (int64_t i = h - 8; i <= h + 8; i++) { if (i == h) printf("[%c%d]", 'A' + q, tape[i]); else putchar(i < lo || i > hi ? '_' : '0' + tape[i]); }
                putchar('\n');
            }
        }
        prevaway = away;
        if (away > 0 && dump) {
            for (int64_t i = lo; i + 1 <= hi; i++) if (pr(i) && i != h && i + 1 != h) {
                printf("W ");
                for (int64_t j = i - 6; j <= i + 9; j++) { if (j == h) printf("[%c%d]", 'A' + q, tape[j]); else putchar(j < lo || j > hi ? '_' : '0' + tape[j]); }
                printf(" lo=%lld hi=%lld\n", (long long)(i - lo), (long long)(hi - i));
            }
        }
        if (away > 0) with++;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 0; }
    }
    printf("steps_with_00 %llu created %llu final_cnt %ld\n", (unsigned long long)with, (unsigned long long)created, cnt);
    return 0;
}
