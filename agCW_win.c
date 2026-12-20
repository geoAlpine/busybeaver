/* agCW_win.c (agent CW, 2026-12-20): simulate a 6-state 2-symbol TM from the blank tape (state A)
 * and count, for every (state, read symbol), the local windows of radius RAD around the head.
 * Usage: agCW_win MACHINE STEPS OUTFILE
 * Output (text): header lines, then "W q r ctx count" for every nonzero count.
 * ctx bit i (i = 0..2*RAD-1): offsets -RAD..-1 then +1..+RAD (bit 0 = offset -RAD).
 * Prints "HALT t" if the machine halts, "OVF" if the tape array overflows.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define RAD 6
#define NCTX (1u << (2 * RAD))
#define TAPE (1u << 25)

static int wr[6][2], mv[6][2], nx[6][2]; /* nx = -1 halt */

static int parse(const char *s) {
    if (strlen(s) != 41) return -1;
    for (int q = 0; q < 6; q++)
        for (int r = 0; r < 2; r++) {
            const char *p = s + q * 7 + r * 3;
            if (p[0] == '-') { nx[q][r] = -1; wr[q][r] = 1; mv[q][r] = 1; continue; }
            wr[q][r] = p[0] - '0';
            mv[q][r] = (p[1] == 'R') ? 1 : -1;
            nx[q][r] = p[2] - 'A';
        }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage\n"); return 1; }
    if (parse(argv[1])) { fprintf(stderr, "bad machine\n"); return 1; }
    uint64_t steps = strtoull(argv[2], 0, 10);
    uint8_t *tape = calloc(TAPE, 1);
    uint64_t (*cnt)[2][NCTX] = calloc(6, sizeof(*cnt));
    if (!tape || !cnt) return 1;
    int64_t h = TAPE / 2, lo = h, hi = h;
    int q = 0;
    uint64_t t;
    int halted = 0, ovf = 0;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        uint32_t c = 0;
        for (int i = 0; i < RAD; i++) c |= (uint32_t)tape[h - RAD + i] << i;
        for (int i = 0; i < RAD; i++) c |= (uint32_t)tape[h + 1 + i] << (RAD + i);
        cnt[q][r][c]++;
        if (nx[q][r] < 0) { halted = 1; break; }
        tape[h] = wr[q][r];
        h += mv[q][r];
        q = nx[q][r];
        if (h < lo) lo = h;
        if (h > hi) hi = h;
        if (h < RAD + 2 || h > TAPE - RAD - 3) { ovf = 1; break; }
    }
    FILE *f = fopen(argv[3], "w");
    if (!f) return 1;
    fprintf(f, "M %s\nSTEPS %llu\nWIDTH %lld\n", argv[1], (unsigned long long)t, (long long)(hi - lo + 1));
    if (halted) fprintf(f, "HALT %llu\n", (unsigned long long)t);
    if (ovf) fprintf(f, "OVF\n");
    for (int a = 0; a < 6; a++)
        for (int r = 0; r < 2; r++)
            for (uint32_t c = 0; c < NCTX; c++)
                if (cnt[a][r][c]) fprintf(f, "W %d %d %u %llu\n", a, r, c, (unsigned long long)cnt[a][r][c]);
    fclose(f);
    printf("%s steps=%llu width=%lld%s%s\n", argv[1], (unsigned long long)t, (long long)(hi - lo + 1),
           halted ? " HALT" : "", ovf ? " OVF" : "");
    return 0;
}
