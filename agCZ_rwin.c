/* agCZ_rwin.c (agent CZ, 2026-12-20): windows that become "counted" on one side of the head.
 * SIDE=R: at every left move from p, the window p..p+L-1 (after the write) is newly strictly right of the head.
 * SIDE=L: at every right move from p, the window p-L+1..p (after the write) is newly strictly left of the head.
 * These are the only ways a window strictly on that side is created (besides the blank start).
 * Output: count, the step type (state+read), the window ('_' = never visited, i.e. blank).
 * Usage: agCZ_rwin MACHINE STEPS SIDE L
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TAPE (1u << 22)
#define HS (1u << 22)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t tape[TAPE];
static uint64_t key[HS], cnt[HS];
int main(int argc, char **argv) {
    if (argc < 5) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int side = argv[3][0] == 'R' ? 1 : -1, L = atoi(argv[4]);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r];
        if (mv[q][r] == -side) {
            uint64_t k = 1;
            for (int j = 0; j < L; j++) { int64_t i = h + side * j; int v = (i < lo || i > hi) ? 2 : tape[i]; k = k * 3 + v; }
            k = k * 16 + q * 2 + r;
            uint64_t x = (k * 0x9E3779B97F4A7C15ull) >> 42;
            while (key[x] && key[x] != k) x = (x + 1) & (HS - 1);
            key[x] = k; cnt[x]++;
        }
        h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 2 || h > TAPE - 2) { printf("OVF\n"); return 0; }
    }
    char buf[128];
    for (uint64_t x = 0; x < HS; x++) if (key[x]) {
        uint64_t k = key[x]; int qr = k % 16; k /= 16;
        for (int j = L - 1; j >= 0; j--) { buf[j] = "01_"[k % 3]; k /= 3; }
        buf[L] = 0;
        /* print in tape order (left to right) */
        printf("%llu %c%d ", (unsigned long long)cnt[x], 'A' + qr / 2, qr % 2);
        if (side == 1) printf("%s\n", buf); else { for (int j = L - 1; j >= 0; j--) putchar(buf[j]); putchar('\n'); }
    }
    return 0;
}
