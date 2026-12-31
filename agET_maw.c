/* agET_maw.c (agent ET): minimal absent words (length 2..LMAX) of the factor set of a list of windows
 * (input lines "count window", window over {0,1}, all of the same length n >= LMAX). No machine steps.
 * A word w is a minimal absent word iff w is not a factor, but w minus its first letter and w minus its last are.
 * Usage: agET_maw FILE LMAX  -> prints the words */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define HS (1u << 25)
static uint64_t *key; static uint8_t *used;
static uint64_t hf(uint64_t k) { return (k * 0x9E3779B97F4A7C15ull) >> 39; }
static void add(uint64_t k) { uint64_t x = hf(k); while (used[x] && key[x] != k) x = (x + 1) & (HS - 1); used[x] = 1; key[x] = k; }
static int has(uint64_t k) { uint64_t x = hf(k); while (used[x]) { if (key[x] == k) return 1; x = (x + 1) & (HS - 1); } return 0; }
static char win[1 << 16][70]; static int nwin;
int main(int argc, char **argv) {
    key = malloc(sizeof(uint64_t) * HS); used = calloc(HS, 1);
    FILE *f = fopen(argv[1], "r"); int LMAX = atoi(argv[2]); char a[64], w[128];
    char line[512]; (void)a;
    while (nwin < (1 << 16) && fgets(line, sizeof line, f)) {
        char *p = strrchr(line, ' '); if (!p) continue; p++; int L = 0;
        while (p[L] == '0' || p[L] == '1' || p[L] == '_') { w[L] = p[L] == '1' ? '1' : '0'; L++; } w[L] = 0;
        if (L < 2) continue; strcpy(win[nwin++], w); }
    int n = strlen(win[0]); if (LMAX > n) LMAX = n;
    /* factor keys: marker bit at position len */
    for (int i = 0; i < nwin; i++) for (int s = 0; s < n; s++) { uint64_t b = 1; for (int L = 1; L <= LMAX && s + L <= n; L++) { b = b << 1 | (win[i][s + L - 1] - '0'); add(b); } }
    fprintf(stderr, "%d windows of length %d\n", nwin, n);
    for (int a1 = 0; a1 < 2; a1++) if (!has(2 | a1)) printf("%d\n", a1);
    /* enumerate u+b for every factor u of length L-1: iterate over table */
    for (uint64_t x = 0; x < HS; x++) if (used[x]) {
        uint64_t u = key[x]; int L1 = 63 - __builtin_clzll(u); if (L1 + 1 > LMAX) continue;
        for (int b = 0; b < 2; b++) {
            uint64_t w = u << 1 | b; int L = L1 + 1;
            if (has(w)) continue;
            uint64_t suf = (w & ((1ull << (L - 1)) - 1)) | (1ull << (L - 1));   /* drop first letter */
            if (!has(suf)) continue;
            { for (int j = L - 1; j >= 0; j--) putchar('0' + ((w >> j) & 1)); putchar('\n'); }
        }
    }
    return 0;
}
