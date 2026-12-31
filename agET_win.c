/* agET_win.c (agent ET, 2026-12-31): distinct windows of length L (<= 63) newly created on one side of the head.
 * SIDE=R: at every left move from p, window p..p+L-1 after the write (newly strictly right).
 * SIDE=L: at every right move from p, window p-L+1..p after the write (newly strictly left).
 * Unvisited cells are blank = 0.  Output: one window per line in tape order, with its count.
 * Usage: agET_win MACHINE STEPS SIDE L */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 23)
#define HS (1u << 22)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t tape[TAPE];
static uint64_t key[HS], cnt[HS]; static uint8_t used[HS];
int main(int argc, char **argv) {
    if (argc < 5) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int side = argv[3][0] == 'R' ? 1 : -1, L = atoi(argv[4]); long nd = 0;
    int64_t h = TAPE / 2; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r];
        if (mv[q][r] == -side) {
            uint64_t k = 0; int64_t st = side > 0 ? h : h - L + 1;
            for (int j = 0; j < L; j++) k = k << 1 | tape[st + j];
            uint64_t x = (k * 0x9E3779B97F4A7C15ull) >> 42;
            while (used[x] && key[x] != k) x = (x + 1) & (HS - 1);
            if (!used[x]) { used[x] = 1; key[x] = k; if (++nd > HS / 2) { printf("FULL\n"); return 1; } }
            cnt[x]++;
        }
        h += mv[q][r]; q = nx[q][r];
        if (h < 70 || h > TAPE - 70) { printf("OVF\n"); return 0; }
    }
    for (uint64_t x = 0; x < HS; x++) if (used[x]) {
        printf("%llu ", (unsigned long long)cnt[x]);
        for (int j = L - 1; j >= 0; j--) putchar('0' + ((key[x] >> j) & 1));
        putchar('\n');
    }
    return 0;
}
