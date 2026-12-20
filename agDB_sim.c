/* agDB_sim.c (agent DB, 2026-12-20): simulator for the F12-F15 family.
 * Usage: agDB_sim MACHINE STEPS START MODE [args]
 *   START: start state letter (A for F13/F15 as given; the family variants use other starts)
 *   MODE ev Q R HIST : every occurrence of (Q reads R): step, pos from left/right end, the full tape,
 *                      and the last HIST transitions (state+read) before it.
 *   MODE snap EVERY  : print full tape (with head marker) every time the head creates a new cell (left or right), up to STEPS.
 *   MODE cnt         : counts of each (state, read) over STEPS.
 * Tape grows both ways; cells outside [lo,hi] are 0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 24)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t *tape; static int64_t lo, hi;
static void ptape(int64_t h, int q) {
    for (int64_t i = lo; i <= hi; i++) { if (i == h) printf("[%c%d]", 'A' + q, tape[i]); else putchar('0' + tape[i]); }
}
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage\n"); return 1; }
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10);
    int q = argv[3][0] - 'A';
    const char *mode = argv[4];
    int Q = -1, RR = -1, hist = 0;
    if (!strcmp(mode, "ev")) { Q = argv[5][0] - 'A'; RR = atoi(argv[6]); hist = atoi(argv[7]); }
    tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2; lo = hi = h;
    uint64_t cnt[6][2] = {{0}}; long tot = 0;
    unsigned char hq[256]; unsigned char hr[256]; uint64_t t;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        cnt[q][r]++;
        if (q == Q && r == RR) {
            tot++;
            printf("t=%llu pl=%lld pr=%lld  ", (unsigned long long)t, (long long)(h - lo), (long long)(hi - h));
            ptape(h, q);
            printf("  hist=");
            for (int k = hist; k >= 1; k--) if (t >= (uint64_t)k) printf("%c%d", 'A' + hq[(t - k) & 255], hr[(t - k) & 255]);
            putchar('\n');
        }
        hq[t & 255] = q; hr[t & 255] = r;
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        int newc = 0;
        if (h < lo) { lo = h; newc = 1; } if (h > hi) { hi = h; newc = 1; }
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
        if (newc && !strcmp(mode, "snap")) { printf("t=%llu w=%lld ", (unsigned long long)t + 1, (long long)(hi - lo + 1)); ptape(h, q); putchar('\n'); }
    }
    if (!strcmp(mode, "cnt")) for (int a = 0; a < 6; a++) for (int b = 0; b < 2; b++) printf("%c%d %llu\n", 'A' + a, b, (unsigned long long)cnt[a][b]);
    printf("end t=%llu total %ld width %lld\n", (unsigned long long)t, tot, (long long)(hi - lo + 1));
    return 0;
}
