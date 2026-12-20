/* agDH_l00.c (agent DH, 2026-12-20): for a machine from blank, maintain the number of visited 00 pairs strictly left of the head
 * (cells i, i+1 with lo <= i and i+1 <= h-1). A pair becomes counted only by a right move from h writing 0 with c(h-1) = 0
 * (also checked by a full recount every 1000003 steps). Prints every such creation (step, state/symbol of the step, window), and totals.
 * Usage: agDH_l00 MACHINE STEPS MAXPRINT [RADW]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 25)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int a = 0; a < 6; a++) for (int r = 0; r < 2; r++) {
        const char *p = s + a * 7 + r * 3;
        if (p[0] == '-') { nx[a][r] = -1; continue; }
        wr[a][r] = p[0] - '0'; mv[a][r] = p[1] == 'R' ? 1 : -1; nx[a][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); long maxp = atol(argv[3]), np = 0; int rad = argc > 4 ? atoi(argv[4]) : 12;
    uint8_t *c = calloc(TAPE, 1); int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    long cnt = 0, created = 0, stepspos = 0, mism = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = c[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        int w = wr[q][r], d = mv[q][r], q0 = q;
        c[h] = w;
        if (d > 0) {
            if (h - 1 >= lo && c[h - 1] == 0 && w == 0) {
                cnt++; created++;
                if (np < maxp) { np++;
                    printf("t=%llu %c%d pos-lo=%lld hi-pos=%lld  ", (unsigned long long)t, 'A' + q0, r, (long long)(h - lo), (long long)(hi - h));
                    for (int64_t i = h - rad; i <= h + rad; i++) { if (i == h) printf("[%c%d>%d]", 'A' + q0, r, w); else putchar(i < lo || i > hi ? '_' : '0' + c[i]); }
                    putchar('\n'); }
            }
        } else {
            if (h - 2 >= lo && c[h - 2] == 0 && c[h - 1] == 0) cnt--;
        }
        h += d; q = nx[q0][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (cnt > 0) stepspos++;
        if (t % 1000003 == 0) { long k = 0; for (int64_t i = lo; i + 1 <= h - 1; i++) if (!c[i] && !c[i + 1]) k++; if (k != cnt) { mism++; cnt = k; } }
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("created %ld steps-with-left00 %ld recount-mismatch %ld\n", created, stepspos, mism);
    return 0;
}
