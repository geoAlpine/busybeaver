/* agDM_count.c (agent DM): run F06-type machine from blank for N steps; count creations of family members
 * (same syntax as agDM_find: R/L, pre(blk)*suf, '.' wildcard). R: after a left move, members starting at h+1.
 * L: after a right move, members ending at h-1. Prints count, first time, and up to P example contexts per family. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u<<20)
static int W[6][2], MV[6][2], NX[6][2], HL[6][2]; static uint8_t tp[TAPE];
static int nf, side[64]; static char pre[64][40], blk[64][40], suf[64][40]; static int lp[64], lb[64], ls[64];
static int matchat(int64_t y, int f, int k) { int64_t p = y;
    for (int i = 0; i < lp[f]; i++, p++) if (pre[f][i] != '.' && tp[p] != pre[f][i] - '0') return 0;
    for (int j = 0; j < k; j++) for (int i = 0; i < lb[f]; i++, p++) if (blk[f][i] != '.' && tp[p] != blk[f][i] - '0') return 0;
    for (int i = 0; i < ls[f]; i++, p++) if (suf[f][i] != '.' && tp[p] != suf[f][i] - '0') return 0;
    return 1; }
static void parse(const char *s, int f) { const char *a = strchr(s, '('), *b = strchr(s, ')');
    if (!a) { strcpy(pre[f], s); blk[f][0] = 0; suf[f][0] = 0; }
    else { memcpy(pre[f], s, a - s); pre[f][a - s] = 0; memcpy(blk[f], a + 1, b - a - 1); blk[f][b - a - 1] = 0; strcpy(suf[f], b + 2); }
    lp[f] = strlen(pre[f]); lb[f] = strlen(blk[f]); ls[f] = strlen(suf[f]); }
int main(int argc, char **argv) {
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { HL[q][r] = 1; continue; } W[q][r] = p[0] - '0'; MV[q][r] = p[1] == 'R' ? 1 : -1; NX[q][r] = p[2] - 'A'; }
    uint64_t N = strtoull(argv[2], 0, 10); FILE *fp = fopen(argv[3], "r"); int P = argc > 4 ? atoi(argv[4]) : 3;
    char sd[8], w[64]; while (fscanf(fp, "%7s %63s", sd, w) == 2) { side[nf] = (sd[0] == 'R' || sd[0] == 'r') ? 1 : -1; parse(w, nf); nf++; }
    static long cnt[64]; static uint64_t first[64]; int64_t h = TAPE / 2, lo = h, hi = h; int q = 0;
    for (uint64_t t = 0; t < N; t++) { int r = tp[h]; if (HL[q][r]) { printf("halt at %llu\n", (unsigned long long)t); break; }
        int d = MV[q][r]; tp[h] = W[q][r]; h += d; q = NX[q][r]; if (h < lo) lo = h; if (h > hi) hi = h;
        for (int f = 0; f < nf; f++) { if ((side[f] > 0) != (d < 0)) continue;
            for (int k = 0; k < 40; k++) { int L = lp[f] + k * lb[f] + ls[f]; int64_t y = side[f] > 0 ? h + 1 : h - L;
                if (matchat(y, f, k)) { if (!cnt[f]) first[f] = t + 1; cnt[f]++;
                    if (cnt[f] <= P) { printf("  %c %s(%s)*%s k=%d t=%llu state %c hi-h=%lld h-lo=%lld: ", side[f] > 0 ? 'R' : 'L', pre[f], blk[f], suf[f], k, (unsigned long long)(t + 1), 'A' + q, (long long)(hi - h), (long long)(h - lo));
                        for (int64_t i = h - 24; i <= h + 24; i++) { if (i == h) putchar('['); putchar(i < lo || i > hi ? '_' : '0' + tp[i]); if (i == h) putchar(']'); } putchar('\n'); } }
                if (!lb[f]) break; } } }
    for (int f = 0; f < nf; f++) printf("%c %s(%s)*%s : %ld creations, first t=%llu\n", side[f] > 0 ? 'R' : 'L', pre[f], blk[f], suf[f], cnt[f], (unsigned long long)first[f]);
    return 0; }
