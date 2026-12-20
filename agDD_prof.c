/* agDD_prof.c (agent DD, 2026-12-20): for F15-family machines, profile the tape LEFT of the head.
 * At every step (or every EVERY-th), let L0 = length of the 1-run ending at h-1 (0 if c(h-1)=0), and Z0 = the 0-run
 * left of it, L1 = the next 1-run to the left, ... (runs read leftwards from h-1).  Histogram per (state,read)
 * the tuple (L0 mod 3, L1 mod 3, Z0 capped at 3, r0 = length of 1-run starting at h, capped 9).
 * Also checks, at EVERY step, the invariant I3: no closed 1-run (both bounding 0s strictly left of h) has length = 1 mod 3,
 * incrementally: a new closed run appears only on a right move writing 0; we report each creation.
 * Usage: agDD_prof MACHINE STEPS START EVERY */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static uint64_t hist[6][2][3][3][4][10];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10), every = strtoull(argv[4], 0, 10), t, bad = 0, nextchk = 0;
    int q = argv[3][0] - 'A';
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (t == nextchk) {
            nextchk += every;
            int64_t i = h - 1; int L0 = 0, Z0 = 0, L1 = 0, r0 = 0;
            while (i >= lo && tape[i]) { L0++; i--; }
            while (i >= lo - 2 && !tape[i]) { Z0++; i--; if (Z0 > 3) break; }
            if (i >= lo) while (tape[i]) { L1++; i--; }
            for (int64_t j = h; tape[j] && r0 < 9; j++) r0++;
            hist[q][r][L0 % 3][L1 % 3][Z0 > 3 ? 3 : Z0][r0]++;
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        if (mv[q][r] > 0 && wr[q][r] == 0) { /* new closed run ending at h-1 */
            int64_t i = h - 1; int L = 0; while (tape[i]) { L++; i--; }
            if (L % 3 == 1) { bad++; if (bad <= 20) printf("I3-create t=%llu state=%c L=%d\n", (unsigned long long)t, 'A' + q, L); }
        }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("end t=%llu I3-creations=%llu width=%lld\n", (unsigned long long)t, (unsigned long long)bad, (long long)(hi - lo + 1));
    for (int a = 0; a < 6; a++) for (int b = 0; b < 2; b++) for (int x = 0; x < 3; x++) for (int y = 0; y < 3; y++)
        for (int z = 0; z < 4; z++) for (int w = 0; w < 10; w++) if (hist[a][b][x][y][z][w])
            printf("%c%d L0%%3=%d L1%%3=%d Z0=%d%s r0=%d%s : %llu\n", 'A' + a, b, x, y, z, z == 3 ? "+" : "", w, w == 9 ? "+" : "",
                   (unsigned long long)hist[a][b][x][y][z][w]);
    return 0;
}
