/* agET_pert.c (agent ET, 2026-12-31): run #13-type machine from a given configuration and report
 *  - the first time a newly created window of length L (R: at left moves, L: at right moves) is NOT in the
 *    orbit-seen sets (files from agCZ_rwin, '_' = 0), and that window;
 *  - the first time each word in a target list is newly strictly right of the head (prefix of the created window);
 *  - halting.
 * Initial windows (all windows strictly right / left of the head at t = 0 inside the band) are checked too.
 * Usage: agET_pert MACHINE STEPS L RSEEN LSEEN CONFIGFILE TARGET...   CONFIGFILE: "STATE HEADINDEX TAPESTRING" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 22)
#define HS (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t tape[TAPE];
static uint64_t key[2][HS]; static uint8_t used[2][HS];
static uint64_t hsh(uint64_t k) { return (k * 0x9E3779B97F4A7C15ull) >> 44; }
static void add(int s, uint64_t k) { uint64_t x = hsh(k); while (used[s][x] && key[s][x] != k) x = (x + 1) & (HS - 1); used[s][x] = 1; key[s][x] = k; }
static int has(int s, uint64_t k) { if (!k) return 1; uint64_t x = hsh(k); while (used[s][x]) { if (key[s][x] == k) return 1; x = (x + 1) & (HS - 1); } return 0; }
static void load(int s, const char *fn, int L) {
    FILE *f = fopen(fn, "r"); char a[64], b[64], w[128];
    while (fscanf(f, "%63s %63s %127s", a, b, w) == 3) { if ((int)strlen(w) != L) continue; uint64_t k = 0; for (int i = 0; i < L; i++) k = k << 1 | (w[i] == '1'); add(s, k); }
    fclose(f);
}
static char buf[1 << 22];
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); int L = atoi(argv[3]);
    load(0, argv[4], L); load(1, argv[5], L);
    FILE *f = fopen(argv[6], "r"); char st[8]; long hi0; if (fscanf(f, "%7s %ld %s", st, &hi0, buf) != 3) return 1; fclose(f);
    int nt = argc - 7; char **tg = argv + 7; int64_t tfirst[16]; for (int i = 0; i < nt; i++) tfirst[i] = -1;
    long n = strlen(buf); int64_t base = TAPE / 2 - n / 2; for (long i = 0; i < n; i++) tape[base + i] = buf[i] - '0';
    int64_t h = base + hi0; int q = st[0] - 'A';
    int64_t unseen = -1; char uw[80] = "";
    /* initial windows */
    for (int64_t y = base - L; y <= base + n; y++) {
        uint64_t k = 0; for (int j = 0; j < L; j++) k = k << 1 | tape[y + j];
        if (y >= h + 1 && !has(0, k)) { unseen = 0; for (int j = 0; j < L; j++) uw[j] = '0' + tape[y + j]; uw[L] = 0; printf("initial unseen R window at %ld: %s\n", (long)(y - h), uw); break; }
        if (y + L - 1 <= h - 1 && !has(1, k)) { unseen = 0; for (int j = 0; j < L; j++) uw[j] = '0' + tape[y + j]; uw[L] = 0; printf("initial unseen L window at %ld: %s\n", (long)(y - h), uw); break; }
    }
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT at t=%llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r];
        if (mv[q][r] < 0) {   /* new R window starts at h */
            uint64_t k = 0; for (int j = 0; j < L; j++) k = k << 1 | tape[h + j];
            if (unseen < 0 && !has(0, k)) { unseen = t + 1; for (int j = 0; j < L; j++) uw[j] = '0' + tape[h + j]; uw[L] = 0;
                printf("first unseen R window at t=%llu (state %c%d): %s\n", (unsigned long long)t + 1, 'A' + q, r, uw); }
            for (int i = 0; i < nt; i++) if (tfirst[i] < 0) { int ok = 1; for (int j = 0; tg[i][j] && ok; j++) if (tape[h + j] != tg[i][j] - '0') ok = 0;
                if (ok) { tfirst[i] = t + 1; printf("target %s strictly right at t=%llu\n", tg[i], (unsigned long long)t + 1); } }
        } else {
            uint64_t k = 0; for (int j = 0; j < L; j++) k = k << 1 | tape[h - L + 1 + j];
            if (unseen < 0 && !has(1, k)) { unseen = t + 1; for (int j = 0; j < L; j++) uw[j] = '0' + tape[h - L + 1 + j]; uw[L] = 0;
                printf("first unseen L window at t=%llu (state %c%d): %s\n", (unsigned long long)t + 1, 'A' + q, r, uw); }
        }
        h += mv[q][r]; q = nx[q][r];
        if (h < 100 || h > TAPE - 100) { printf("OVF\n"); break; }
    }
    printf("done\n");
    return 0;
}
