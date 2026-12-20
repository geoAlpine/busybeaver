/* agDH_rw.c (agent DH, 2026-12-20): creations of a 0/1 pattern P strictly right of the head (all cells visited, i.e. <= hi),
 * or strictly left of the head (SIDE=L, all cells >= lo). Right side: a window starting at y >= h+1 can become counted only when the head
 * moves left from y; left side: a window ending at y <= h-1 only when the head moves right from y. Each such step is checked.
 * Usage: agDH_rw MACHINE STEPS PATTERN SIDE(R|L) MAXPRINT [START]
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
    uint64_t steps = strtoull(argv[2], 0, 10); const char *P = argv[3]; int k = strlen(P); int side = argv[4][0] == 'L';
    long maxp = atol(argv[5]), np = 0, cr = 0; int q = argc > 6 ? argv[6][0] - 'A' : 0;
    uint8_t *c = calloc(TAPE, 1); int64_t h = TAPE / 2, lo = h, hi = h;
    for (uint64_t t = 0; t < steps; t++) {
        int r = c[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        int w = wr[q][r], d = mv[q][r], q0 = q;
        c[h] = w;
        int64_t y0 = -1;
        if (!side && d < 0 && h + k - 1 <= hi) y0 = h;
        if (side && d > 0 && h - k + 1 >= lo) y0 = h - k + 1;
        if (y0 >= 0) {
            int m = 1; for (int i = 0; i < k; i++) if (c[y0 + i] != P[i] - '0') { m = 0; break; }
            if (m) { cr++; if (np < maxp) { np++;
                printf("t=%llu %c%d>%d pos-lo=%lld hi-pos=%lld  ", (unsigned long long)t, 'A' + q0, r, w, (long long)(h - lo), (long long)(hi - h));
                for (int64_t i = h - 14; i <= h + 14; i++) { if (i == h) printf("[%c%d>%d]", 'A' + q0, r, w); else putchar(i < lo || i > hi ? '_' : '0' + c[i]); }
                putchar('\n'); } }
        }
        h += d; q = nx[q0][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("creations %ld\n", cr);
    return 0;
}
