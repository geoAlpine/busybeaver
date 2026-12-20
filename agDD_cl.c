/* agDD_cl.c (agent DD, 2026-12-20): closed 1-runs strictly left of the head (bounded by 0s at cells < h), numbered
 * k = 1, 2, ... from the head leftwards.  For every step (or every EVERY-th) record, per (state,read), the histogram of
 * (k, residue mod 3) for residues != 0 among k <= 6, and the number of steps where some run with k >= 3 has residue != 0.
 * Also prints the first NPRINT steps where a closed run with k >= KMIN has residue != 0.
 * Usage: agDD_cl MACHINE STEPS START EVERY KMIN NPRINT */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static uint64_t H[6][2][8][3], tot[6][2];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10), every = strtoull(argv[4], 0, 10), t, nextchk = 0, np = 0;
    int kmin = atoi(argv[5]); uint64_t nprint = strtoull(argv[6], 0, 10);
    int q = argv[3][0] - 'A';
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (t == nextchk) {
            nextchk += every; tot[q][r]++;
            int64_t i = h - 1; int k = 0, flag = 0;
            while (i >= lo && tape[i]) i--;            /* skip the open run ending at h-1 */
            while (i >= lo) {                          /* i is a 0 cell; the run ending at i-1 is closed */
                i--; int L = 0; while (i >= lo && tape[i]) { L++; i--; }
                if (i < lo) break;                     /* reached the blank end; run (if any) is closed by blank 0s */
                if (L) { k++; if (L % 3) { H[q][r][k > 7 ? 7 : k][L % 3]++; if (k >= kmin) flag = 1; } }
            }
            if (flag && np < nprint) {
                np++; printf("t=%llu %c%d h=%lld ", (unsigned long long)t, 'A' + q, r, (long long)(h - lo));
                for (int64_t j = lo; j <= hi; j++) { if (j == h) putchar('['); putchar('0' + tape[j]); if (j == h) putchar(']'); }
                putchar('\n');
            }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("end t=%llu\n", (unsigned long long)t);
    for (int a = 0; a < 6; a++) for (int b = 0; b < 2; b++) if (tot[a][b]) {
        printf("%c%d steps=%llu nonzero-residue closed runs by k:", 'A' + a, b, (unsigned long long)tot[a][b]);
        for (int k = 1; k < 8; k++) if (H[a][b][k][1] + H[a][b][k][2]) printf(" k%d:r1=%llu,r2=%llu", k, (unsigned long long)H[a][b][k][1], (unsigned long long)H[a][b][k][2]);
        putchar('\n');
    }
    return 0;
}
