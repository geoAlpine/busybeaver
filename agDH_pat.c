/* agDH_pat.c (agent DH, 2026-12-20): count steps where state Q reads R and the cells to the right of the head start with PATTERN
 * (blank cells count as 0; '.' in PATTERN = any). Prints the first MAXPRINT with a window and position from both ends.
 * Usage: agDH_pat MACHINE STEPS Q R PATTERN MAXPRINT [LEFTPATTERN]   (LEFTPATTERN: cells h-1, h-2, ... outward)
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
    uint64_t steps = strtoull(argv[2], 0, 10); int Q = argv[3][0] - 'A', RR = atoi(argv[4]); const char *P = argv[5]; int k = strlen(P);
    long maxp = atol(argv[6]), np = 0, cnt = 0; const char *LP = argc > 7 ? argv[7] : ""; int kl = strlen(LP);
    uint8_t *c = calloc(TAPE, 1); int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = c[h];
        if (q == Q && r == RR) {
            int m = 1;
            for (int i = 0; i < k && m; i++) if (P[i] != '.' && c[h + 1 + i] != P[i] - '0') m = 0;
            for (int i = 0; i < kl && m; i++) if (LP[i] != '.' && c[h - 1 - i] != LP[i] - '0') m = 0;
            if (m) { cnt++; if (np < maxp) { np++;
                printf("t=%llu pos-lo=%lld hi-pos=%lld  ", (unsigned long long)t, (long long)(h - lo), (long long)(hi - h));
                for (int64_t i = h - 16; i <= h + 16; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar(i < lo || i > hi ? '_' : '0' + c[i]); }
                putchar('\n'); } }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        c[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        if (h < lo) lo = h; if (h > hi) hi = h;
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    printf("count %ld\n", cnt);
    return 0;
}
