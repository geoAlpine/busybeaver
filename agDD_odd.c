/* agDD_odd.c (agent DD, 2026-12-20): for F15-family orbits, look at every closed 1-run strictly left of the head whose
 * length is = 2 (mod 3) ("odd run") and histogram the length Z of the 0-run to its right, split by whether that 0-run is
 * closed by a 1 strictly left of the head (Z "closed") or reaches the head (Z "open").  Per (state, read).
 * Usage: agDD_odd MACHINE STEPS START EVERY  (EVERY=1: every step) */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static uint64_t Hc[6][2][8], Ho[6][2][8], nodd[6][2][8];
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
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (t == nextchk) {
            nextchk += every;
            /* scan left to right over cells lo..h-1 */
            int64_t i = lo; int n = 0;
            while (i < h) {
                if (!tape[i]) { i++; continue; }
                int64_t st = i; while (i < h && tape[i]) i++;
                int L = (int)(i - st);
                if (i >= h) break;                       /* open run */
                if (L % 3 == 2) {
                    n++;
                    int64_t j = i; while (j < h && !tape[j]) j++;
                    int Z = (int)(j - i); if (Z > 7) Z = 7;
                    if (j < h) Hc[q][r][Z]++; else Ho[q][r][Z]++;
                }
            }
            nodd[q][r][n > 7 ? 7 : n]++;
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
    }
    printf("end t=%llu\n", (unsigned long long)t);
    for (int a = 0; a < 6; a++) for (int b = 0; b < 2; b++) {
        uint64_t tot = 0; for (int z = 0; z < 8; z++) tot += Hc[a][b][z] + Ho[a][b][z];
        if (!tot) continue;
        printf("%c%d closedZ:", 'A' + a, b); for (int z = 1; z < 8; z++) printf(" %llu", (unsigned long long)Hc[a][b][z]);
        printf(" | openZ:"); for (int z = 1; z < 8; z++) printf(" %llu", (unsigned long long)Ho[a][b][z]);
        printf(" | #odd runs:"); for (int z = 0; z < 8; z++) printf(" %llu", (unsigned long long)nodd[a][b][z]); putchar('\n');
    }
    return 0;
}
