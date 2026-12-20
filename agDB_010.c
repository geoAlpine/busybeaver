/* agDB_010.c (agent DB, 2026-12-20): count, for each (state, read), the steps at which the word 010 occurs strictly
 * left of the head (its last cell <= h-1).  Incremental: occ[i]=1 iff cells i-2,i-1,i are 0,1,0; leftcnt = sum of occ[i], i<=h-1.
 * A write at h changes only occ[h..h+2], which are not counted, so leftcnt changes only when the head moves.
 * --check K: also recompute leftcnt from scratch every K steps and abort on a mismatch.
 * Every step with 010 left of the head is printed with the full tape.
 * Usage: agDB_010 MACHINE STEPS START [K] */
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
    uint64_t steps = strtoull(argv[2], 0, 10), K = argc > 4 ? strtoull(argv[4], 0, 10) : 0;
    int q = argv[3][0] - 'A';
    uint8_t *tape = calloc(TAPE, 1), *occ = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h; int64_t leftcnt = 0;
    uint64_t cnt[6][2] = {{0}}, tot[6][2] = {{0}}, t, first[6][2] = {{0}};
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        tot[q][r]++;
        if (leftcnt > 0) {
            if (!cnt[q][r]) first[q][r] = t;
            cnt[q][r]++;
            printf("t=%llu ", (unsigned long long)t);
            for (int64_t i = lo; i <= hi; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar('0' + tape[i]); }
            putchar('\n');
        }
        if (K && t % K == 0) {
            int64_t c = 0; for (int64_t i = lo; i <= h - 1; i++) c += (tape[i - 2] == 0 && tape[i - 1] == 1 && tape[i] == 0);
            if (c != leftcnt) { printf("CHECK FAIL t=%llu\n", (unsigned long long)t); return 1; }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r];
        for (int64_t i = h; i <= h + 2; i++) occ[i] = (tape[i - 2] == 0 && tape[i - 1] == 1 && tape[i] == 0);
        if (mv[q][r] > 0) { leftcnt += occ[h]; h++; } else { h--; leftcnt -= occ[h]; }
        q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    for (int a = 0; a < 6; a++) for (int b = 0; b < 2; b++) if (tot[a][b]) printf("%c%d steps %llu with-010-left %llu first %llu\n", 'A'+a, b, (unsigned long long)tot[a][b], (unsigned long long)cnt[a][b], (unsigned long long)first[a][b]);
    printf("end t=%llu\n", (unsigned long long)t);
    return 0;
}
