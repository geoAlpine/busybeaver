/* agCZ_ctx.c (agent CZ, 2026-12-20): histogram of the context of one event (state Q reads R) from blank.
 * Context = L cells left, the event, RR cells right; cells outside the visited part print as '_'.
 * Usage: agCZ_ctx MACHINE STEPS Q R L RR   -> lines "count  context"
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define TAPE (1u << 22)
#define HS (1u << 22)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t tape[TAPE];
static uint64_t key[HS], cnt[HS];
int main(int argc, char **argv) {
    if (argc < 7) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int Q = argv[3][0] - 'A', R = atoi(argv[4]), L = atoi(argv[5]), RR = atoi(argv[6]);
    int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (q == Q && r == R) {
            uint64_t k = 1; /* base-3 code with leading 1 */
            for (int64_t i = h - L; i <= h + RR; i++) { if (i == h) continue; int v = (i < lo || i > hi) ? 2 : tape[i]; k = k * 3 + v; }
            uint64_t x = (k * 0x9E3779B97F4A7C15ull) >> 42;
            while (key[x] && key[x] != k) x = (x + 1) & (HS - 1);
            key[x] = k; cnt[x]++;
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 2 || h > TAPE - 2) { printf("OVF\n"); return 0; }
    }
    int n = L + RR; char buf[256];
    for (uint64_t x = 0; x < HS; x++) if (key[x]) {
        uint64_t k = key[x];
        for (int i = n - 1; i >= 0; i--) { int v = k % 3; k /= 3; buf[i] = "01_"[v]; }
        printf("%llu ", (unsigned long long)cnt[x]);
        for (int i = 0; i < L; i++) putchar(buf[i]);
        printf("[%c%d]", 'A' + Q, R);
        for (int i = L; i < n; i++) putchar(buf[i]);
        putchar('\n');
    }
    return 0;
}
