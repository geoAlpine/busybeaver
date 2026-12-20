/* agDB_runs.c (agent DB, 2026-12-20): residues mod 3 of the maximal 1-runs that lie strictly left of the head and are
 * closed on the right by a 0 that is also left of the head (i.e. the run ends at i with c(i+1)=0, i+1 <= h-1).
 * Counted per (state, read) at sampled steps (every EVERY-th step; EVERY=1 checks every step).  Also histograms the
 * residue of the "open" run ending at h-1 (the 1-run directly left of the head).
 * Usage: agDB_runs MACHINE STEPS START EVERY */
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
    uint64_t steps = strtoull(argv[2], 0, 10), every = strtoull(argv[4], 0, 10);
    int q = argv[3][0] - 'A';
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h;
    uint64_t closed[6][2][3] = {{{0}}}, open[6][2][3] = {{{0}}}, t, firstbad[6][2] = {{0}};
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (t % every == 0) {
            int64_t run = 0;
            for (int64_t i = lo - 1; i <= h - 1; i++) {
                if (tape[i]) run++;
                else { if (run) { closed[q][r][run % 3]++; if (run % 3 && !firstbad[q][r]) firstbad[q][r] = t; } run = 0; }
            }
            open[q][r][run % 3]++;
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    for (int a = 0; a < 6; a++) for (int b = 0; b < 2; b++) {
        uint64_t *c = closed[a][b], *o = open[a][b];
        if (c[0] + c[1] + c[2] + o[0] + o[1] + o[2] == 0) continue;
        printf("%c%d closed-runs mod3: %llu %llu %llu (first nonzero-residue t=%llu) | open run mod3: %llu %llu %llu\n", 'A'+a, b,
               (unsigned long long)c[0], (unsigned long long)c[1], (unsigned long long)c[2], (unsigned long long)firstbad[a][b],
               (unsigned long long)o[0], (unsigned long long)o[1], (unsigned long long)o[2]);
    }
    printf("end t=%llu\n", (unsigned long long)t);
    return 0;
}
