/* agDD_z.c (agent DD, 2026-12-20): residues of closed 0-runs strictly left of the head (bounded by 1s at cells < h),
 * classified by (residue of the 1-run on the left, residue of the 1-run on the right if that run is closed, else 3), plus
 * the distance rank k (1 = nearest to the head).  Sampled every EVERY steps.  Usage: agDD_z MACHINE STEPS START EVERY */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static uint64_t H[3][4][3], K[8][3];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10), every = strtoull(argv[4], 0, 10), t, nextchk = 0;
    int q = argv[3][0] - 'A';
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h;
    int runs[4096]; int nr;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (t == nextchk && t > 1000) {
            nextchk += every;
            /* runs from the first 1 at or after lo up to h-1: alternating 1-run,0-run,... */
            int64_t i = lo; while (i < h && !tape[i]) i++;
            nr = 0;
            while (i < h) { int b = tape[i]; int64_t st = i; while (i < h && tape[i] == b) i++; runs[nr++] = (int)(i - st); }
            /* runs[0] is a 1-run; even index = 1-run, odd = 0-run; the last run touches h-1 (open) */
            for (int j = 1; j < nr - 1; j += 2) {      /* closed 0-run: followed by a 1-run at j+1 */
                int lr = runs[j - 1] % 3, rr = (j + 1 < nr - 1) ? runs[j + 1] % 3 : 3;
                H[lr][rr][runs[j] % 3]++;
                int k = (nr - 1 - j) / 2; K[k > 7 ? 7 : k][runs[j] % 3]++;
            }
        } else if (t == nextchk) nextchk += every;
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
    }
    printf("end t=%llu\n", (unsigned long long)t);
    for (int a = 0; a < 3; a++) for (int b = 0; b < 4; b++) if (H[a][b][0] + H[a][b][1] + H[a][b][2])
        printf("left1run%%3=%d right1run%%3=%s : 0-run mod3 %llu %llu %llu\n", a, b == 3 ? "open" : (char[]){'0' + b, 0},
               (unsigned long long)H[a][b][0], (unsigned long long)H[a][b][1], (unsigned long long)H[a][b][2]);
    for (int k = 1; k < 8; k++) printf("rank %d: %llu %llu %llu\n", k, (unsigned long long)K[k][0], (unsigned long long)K[k][1], (unsigned long long)K[k][2]);
    return 0;
}
