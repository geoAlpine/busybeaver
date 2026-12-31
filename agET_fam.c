/* agET_fam.c (agent ET, 2026-12-31): orbit check of regular word families u (10)^n v, n >= 0 (any n).
 * R family: counts creations strictly right of the head (window starting at the cell just written by a left move).
 * L family: counts creations strictly left (window ending at the cell just written by a right move).
 * Cells outside the visited span are blank 0.  Usage: agET_fam MACHINE STEPS SIDE:u:v ...  (prints first hits) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 23)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t tape[TAPE];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); int nf = argc - 3;
    char side[64], u[64][64], v[64][64]; long hits[64] = {0}, maxn[64]; static long hist[64][64]; int lu[64], lv[64];
    for (int i = 0; i < nf; i++) { char *a = argv[3 + i]; side[i] = a[0]; char *c1 = strchr(a, ':'), *c2 = strchr(c1 + 1, ':');
        memcpy(u[i], c1 + 1, c2 - c1 - 1); u[i][c2 - c1 - 1] = 0; strcpy(v[i], c2 + 1); lu[i] = strlen(u[i]); lv[i] = strlen(v[i]); maxn[i] = -1; }
    int64_t h = TAPE / 2; int q = 0;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r];
        for (int i = 0; i < nf; i++) {
            if (side[i] == 'R' && mv[q][r] < 0) {          /* window starts at h */
                int ok = 1; for (int j = 0; j < lu[i] && ok; j++) if (tape[h + j] != u[i][j] - '0') ok = 0;
                if (!ok) continue;
                int64_t x = h + lu[i]; long n = 0;
                for (;;) {   /* try v at x, else consume one (10) */
                    int okv = 1; for (int j = 0; j < lv[i] && okv; j++) if (tape[x + j] != v[i][j] - '0') okv = 0;
                    if (okv) { if (hits[i]++ < 0) printf("HIT R %s(10)^%ld%s at t=%llu\n", u[i], n, v[i], (unsigned long long)t + 1); if (n > maxn[i]) maxn[i] = n; if (n < 64) hist[i][n]++; break; }
                    if (tape[x] == 1 && tape[x + 1] == 0) { x += 2; n++; } else break;
                }
            }
            if (side[i] == 'L' && mv[q][r] > 0) {          /* window ends at h */
                int ok = 1; for (int j = 0; j < lv[i] && ok; j++) if (tape[h - lv[i] + 1 + j] != v[i][j] - '0') ok = 0;
                if (!ok) continue;
                int64_t x = h - lv[i]; long n = 0;            /* x = last cell before v */
                for (;;) {
                    int oku = 1; for (int j = 0; j < lu[i] && oku; j++) if (tape[x - lu[i] + 1 + j] != u[i][j] - '0') oku = 0;
                    if (oku) { if (hits[i]++ < 0) printf("HIT L %s(10)^%ld%s at t=%llu\n", u[i], n, v[i], (unsigned long long)t + 1); if (n > maxn[i]) maxn[i] = n; if (n < 64) hist[i][n]++; break; }
                    if (tape[x] == 0 && tape[x - 1] == 1) { x -= 2; n++; } else break;
                }
            }
        }
        h += mv[q][r]; q = nx[q][r];
        if (h < 100 || h > TAPE - 100) { printf("OVF\n"); break; }
    }
    for (int i = 0; i < nf; i++) { printf("family %c %s(10)^n%s: %ld creations, max n %ld; n<64 seen:", side[i], u[i], v[i], hits[i], maxn[i]);
        for (int n = 0; n < 64; n++) if (hist[i][n]) printf(" %d", n); printf("\n"); }
    return 0;
}
