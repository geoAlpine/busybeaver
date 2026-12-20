/* agDB_words.c (agent DB, 2026-12-20): which length-L words (L<=12) ever occur anywhere on the tape (blank = 0), over STEPS
 * steps from blank in state START.  A word can only appear when a cell inside it is written, so after every step
 * the L windows containing the written cell are recorded.  Prints the minimal never-occurring words (no proper
 * factor is itself absent) with the head excluded: the tape is read as plain cells.
 * Usage: agDB_words MACHINE STEPS START L */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 24)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t seen[13][1 << 12];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int q = argv[3][0] - 'A', L = atoi(argv[4]);
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2;
    for (int l = 1; l <= L; l++) seen[l][0] = 1;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        int64_t x = h;
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        {
            for (int l = 1; l <= L; l++) for (int64_t st = x - l + 1; st <= x; st++) {
                unsigned w = 0; for (int k = 0; k < l; k++) w = (w << 1) | tape[st + k];
                seen[l][w] = 1;
            }
        }
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    for (int l = 1; l <= L; l++) for (unsigned w = 0; w < (1u << l); w++) {
        if (seen[l][w]) continue;
        if (l > 1 && (!seen[l - 1][w >> 1] || !seen[l - 1][w & ((1u << (l - 1)) - 1)])) continue;
        for (int k = 0; k < l; k++) putchar('0' + ((w >> (l - 1 - k)) & 1));
        putchar('\n');
    }
    return 0;
}
