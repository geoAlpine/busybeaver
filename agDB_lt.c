/* agDB_lt.c (agent DB, 2026-12-20): histogram of the "left processes" of the F13 family.
 * After every C0 or F0 step, record the transitions (state+read) up to and including the first A0 or D1
 * (cap 60), and count each distinct string.  Also records, for strings containing A1, the step.
 * Usage: agDB_lt MACHINE STEPS START */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 24)
#define NS 4096
static int wr[6][2], mv[6][2], nx[6][2];
static char key[NS][128]; static uint64_t kc[NS], kfirst[NS], klast[NS]; static int nk;
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int q = argv[3][0] - 'A';
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2;
    char cur[128]; int clen = -1; uint64_t cstart = 0; uint64_t t;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (clen >= 0) {
            if (clen < 120) { cur[clen++] = 'A' + q; cur[clen++] = '0' + r; }
            if ((q == 0 && r == 0) || (q == 3 && r == 1) || clen >= 120) {
                cur[clen] = 0;
                int i; for (i = 0; i < nk; i++) if (!strcmp(key[i], cur)) break;
                if (i == nk && nk < NS) { strcpy(key[nk], cur); kfirst[nk] = cstart; nk++; }
                if (i < NS) { kc[i]++; klast[i] = cstart; }
                clen = -1;
            }
        }
        if (clen < 0 && ((q == 2 && r == 0) || (q == 5 && r == 0))) { clen = 0; cstart = t; cur[clen++] = 'A' + q; cur[clen++] = '0' + r; }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    for (int i = 0; i < nk; i++) printf("%12llu first=%llu last=%llu %s\n", (unsigned long long)kc[i], (unsigned long long)kfirst[i], (unsigned long long)klast[i], key[i]);
    printf("end t=%llu\n", (unsigned long long)t);
    return 0;
}
