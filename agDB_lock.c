/* agDB_lock.c (agent DB, 2026-12-20): run two machines in lockstep from the blank tape (same start state) and report
 * the first step where their writes, moves, or states differ, where states B and E are treated as equal
 * (F13's A1 chain visits B,E and F15's visits E,B).  Usage: agDB_lock M1 M2 STEPS START */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 24)
static int wr[2][6][2], mv[2][6][2], nx[2][6][2];
static void parse(int m, const char *s) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[m][q][r] = -1; continue; }
        wr[m][q][r] = p[0] - '0'; mv[m][q][r] = p[1] == 'R' ? 1 : -1; nx[m][q][r] = p[2] - 'A';
    }
}
static int cls(int q) { return q == 4 ? 1 : q; }
int main(int argc, char **argv) {
    parse(0, argv[1]); parse(1, argv[2]);
    uint64_t steps = strtoull(argv[3], 0, 10);
    int q0 = argv[4][0] - 'A', q1 = q0;
    uint8_t *tape = calloc(TAPE, 1);   /* one tape suffices while the runs agree */
    int64_t h = TAPE / 2; uint64_t t;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (cls(q0) != cls(q1)) { printf("DIVERGE (state) t=%llu %c%d vs %c%d\n", (unsigned long long)t, 'A'+q0, r, 'A'+q1, r); return 0; }
        if (nx[0][q0][r] < 0 || nx[1][q1][r] < 0) { printf("HALT t=%llu (%c%d / %c%d)\n", (unsigned long long)t, 'A'+q0, r, 'A'+q1, r); return 0; }
        if (wr[0][q0][r] != wr[1][q1][r] || mv[0][q0][r] != mv[1][q1][r]) { printf("DIVERGE (write/move) t=%llu %c%d vs %c%d\n", (unsigned long long)t, 'A'+q0, r, 'A'+q1, r); return 0; }
        tape[h] = wr[0][q0][r]; h += mv[0][q0][r];
        int n0 = nx[0][q0][r], n1 = nx[1][q1][r]; q0 = n0; q1 = n1;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 0; }
    }
    printf("AGREE for %llu steps\n", (unsigned long long)t);
    return 0;
}
