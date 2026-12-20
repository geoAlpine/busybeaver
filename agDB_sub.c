/* agDB_sub.c (agent DB, 2026-12-20): at every step where (state Q reads R), record which length-L words occur in the
 * tape strictly left of the head (inside the visited region [lo,h-1], blank cells beyond lo count as 0 for 2 cells),
 * split by the distance d of the word's right end from the head: d<=D0 "near" or d>D0 "far".  Prints the words never seen
 * in each class (and counts).  Usage: agDB_sub MACHINE STEPS START Q R L D0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    uint64_t steps = strtoull(argv[2], 0, 10);
    int q = argv[3][0] - 'A', Q = argv[4][0] - 'A', RR = atoi(argv[5]), L = atoi(argv[6]), D0 = atoi(argv[7]);
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2, lo = h, hi = h;
    static uint64_t nearc[1 << 12], farc[1 << 12];
    uint64_t t, nev = 0;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (q == Q && r == RR) {
            nev++;
            /* scan words ending at e = h-1 down to lo-2+L-1 */
            unsigned w = 0; int64_t start = lo - 2;
            for (int64_t i = start; i <= h - 1; i++) {
                w = ((w << 1) | tape[i]) & ((1u << L) - 1);
                if (i - start + 1 >= L) { int64_t d = h - i; if (d <= D0) nearc[w]++; else farc[w]++; }
            }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("events %llu\n", (unsigned long long)nev);
    for (unsigned w = 0; w < (1u << L); w++) {
        char b[16]; for (int k = 0; k < L; k++) b[k] = '0' + ((w >> (L - 1 - k)) & 1); b[L] = 0;
        printf("%s near %llu far %llu\n", b, (unsigned long long)nearc[w], (unsigned long long)farc[w]);
    }
    return 0;
}
