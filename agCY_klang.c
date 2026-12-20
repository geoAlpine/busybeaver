/* agCY_klang.c (agent CY, 2026-12-20): the k-local tape language seen from the blank tape.
 * Simulate MACHINE for STEPS steps; after every step record every length-K window of the 0-padded tape that
 * contains a cell within distance 1 of the cell just written (so all windows of every tape that occurs are recorded).
 * Output (tape_regex.py format, for cert_search2 TAPE mode): the DFA of { w : every K-window of 0^K w 0^K was seen }.
 * State = last K-1 cells; state 0 = 0^(K-1); one dead state.  This is only a guess: cert_search2 + cert_check decide.
 * Usage: agCY_klang MACHINE STEPS K OUTFILE      (K <= 24)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 20)
static int wr[6][2], mv[6][2], nx[6][2];
int main(int argc, char **argv) {
    if (argc < 5) return 1;
    const char *s = argv[1];
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    uint64_t steps = strtoull(argv[2], 0, 10); int K = atoi(argv[3]);
    if (K < 2 || K > 24) return 1;
    uint8_t *seen = calloc((size_t)1 << K, 1);
    uint8_t *tape = calloc(TAPE, 1);
    int64_t h = TAPE / 2; int q = 0;
    seen[0] = 1;
    for (uint64_t t = 0; t < steps; t++) {
        int r = tape[h];
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); return 1; }
        tape[h] = wr[q][r];
        for (int64_t a = h - K + 1; a <= h; a++) { uint32_t w = 0; for (int i = 0; i < K; i++) w = (w << 1) | tape[a + i]; seen[w] = 1; }
        h += mv[q][r]; q = nx[q][r];
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); return 1; }
    }
    /* states: (K-1)-bit suffixes that occur as prefix of a seen window or suffix */
    uint32_t M = 1u << (K - 1); int *id = malloc(sizeof(int) * M); for (uint32_t i = 0; i < M; i++) id[i] = -1;
    uint32_t *st = malloc(sizeof(uint32_t) * (M + 1)); int n = 0;
    id[0] = n; st[n++] = 0;
    for (int i = 0; i < n; i++) for (int x = 0; x < 2; x++) {
        uint32_t w = (st[i] << 1) | x; if (!seen[w]) continue;
        uint32_t nsx = w & (M - 1); if (id[nsx] < 0) { id[nsx] = n; st[n++] = nsx; }
    }
    int dead = n;
    FILE *O = fopen(argv[4], "w");
    fprintf(O, "%d\n", n + 1);
    for (int i = 0; i < n; i++) {   /* accepting iff padding with K-1 zeros stays inside */
        uint32_t c = st[i]; int ok = 1;
        for (int j = 0; j < K - 1 && ok; j++) { uint32_t w = (c << 1); if (!seen[w]) ok = 0; c = w & (M - 1); }
        if (ok) fprintf(O, "%d ", i);
    }
    fprintf(O, "\n");
    for (int i = 0; i < n; i++) {
        int d[2]; for (int x = 0; x < 2; x++) { uint32_t w = (st[i] << 1) | x; d[x] = seen[w] ? id[w & (M - 1)] : dead; }
        fprintf(O, "%d %d\n", d[0], d[1]);
    }
    fprintf(O, "%d %d\n", dead, dead);
    fclose(O);
    long nw = 0; for (uint32_t w = 0; w < (1u << K); w++) nw += seen[w];
    printf("K=%d windows=%ld states=%d\n", K, nw, n + 1);
    return 0;
}
