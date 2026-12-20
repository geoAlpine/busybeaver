/* agCZ_snap.c (agent CZ, 2026-12-20): F06-oriented tape snapshots from blank.
 * Usage: agCZ_snap MACHINE STEPS MODE
 *  MODE 0: print the tape (visited part) each time the head reaches a new left or right record.
 *  MODE 1: print the tape at each step where state==ARG4 and read==ARG5 (e.g. E 0).
 *  MODE 2: as MODE 1, but only if the cells right of the head start with the word ARG6; prints time, distances to both
 *          ends and 16 cells on each side (not the whole tape).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 22)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t tape[TAPE];
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int mode = atoi(argv[3]);
    int Q = argc > 4 ? argv[4][0] - 'A' : 0, R = argc > 5 ? atoi(argv[5]) : 0;
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        int pr = 0;
        if (mode == 1 && q == Q && r == R) pr = 1;
        if (mode == 0 && (h < lo || h > hi)) pr = 1;
        if (mode == 2 && q == Q && r == R) {
            const char *w = argv[6]; int ok = 1;
            for (int i = 0; w[i] && ok; i++) if (tape[h + 1 + i] != w[i] - '0') ok = 0;
            if (ok) {
                printf("t=%llu pos-lo=%lld hi-pos=%lld ", (unsigned long long)t, (long long)(h - lo), (long long)(hi - h));
                for (int64_t i = h - 16; i <= h + 16; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar(i < lo || i > hi ? '_' : '0' + tape[i]); }
                putchar('\n');
            }
        }
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (pr) {
            printf("t=%llu %c%d pos=%lld w=%lld ", (unsigned long long)t, 'A' + q, r, (long long)(h - lo), (long long)(hi - lo + 1));
            for (int64_t i = lo; i <= hi; i++) { if (i == h) printf("[%c]", 'A' + q); putchar('0' + tape[i]); }
            putchar('\n');
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 0; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < 2 || h > TAPE - 2) { printf("OVF\n"); return 0; }
    }
    return 0;
}
