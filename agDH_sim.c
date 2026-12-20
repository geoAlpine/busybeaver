/* agDH_sim.c (agent DH, 2026-12-20): small blank-tape simulator for F05 / Skelet-1-like #13.
 * Modes:
 *  agDH_sim ev MACHINE STEPS Q R RADW MAXPRINT [START]   every occurrence of (Q reads R): step, pos from ends, window
 *  agDH_sim ends MACHINE STEPS [START]                   record events: print (step, side, width, state) at each new left/right record (summary)
 *  agDH_sim sig MACHINE STEPS [START]                    at every new tape-extension: 64-bit hash of (state, trimmed tape, head offset), one per line
 *  agDH_sim tape MACHINE STEPS [START]                   print the full trimmed tape at step STEPS
 * START = start state letter (default A). Tape 2^25 cells, overflow reported.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TAPE (1u << 25)
static int wr[6][2], mv[6][2], nx[6][2];
static uint8_t *tape; static int64_t h, lo, hi; static int q;
static void parse(const char *s) {
    for (int a = 0; a < 6; a++) for (int r = 0; r < 2; r++) {
        const char *p = s + a * 7 + r * 3;
        if (p[0] == '-') { nx[a][r] = -1; continue; }
        wr[a][r] = p[0] - '0'; mv[a][r] = p[1] == 'R' ? 1 : -1; nx[a][r] = p[2] - 'A';
    }
}
static uint64_t sig(void) {
    int64_t a = lo, b = hi;
    while (a <= b && tape[a] == 0 && a != h) a++;
    while (b >= a && tape[b] == 0 && b != h) b--;
    if (h < a) a = h; if (h > b) b = h;
    uint64_t x = 1469598103934665603ull ^ (uint64_t)q ^ ((uint64_t)(h - a) << 8);
    for (int64_t i = a; i <= b; i++) { x ^= tape[i] + 2; x *= 1099511628211ull; }
    return x;
}
int main(int argc, char **argv) {
    if (argc < 4) return 1;
    const char *mode = argv[1]; parse(argv[2]);
    uint64_t steps = strtoull(argv[3], 0, 10);
    tape = calloc(TAPE, 1); h = TAPE / 2; lo = hi = h; q = 0;
    int Q = -1, RR = 0, rad = 0; long maxp = 0, np = 0, tot = 0;
    if (!strcmp(mode, "ev")) { Q = argv[4][0] - 'A'; RR = atoi(argv[5]); rad = atoi(argv[6]); maxp = atol(argv[7]); if (argc > 8) q = argv[8][0] - 'A'; }
    else if (argc > 4) q = argv[4][0] - 'A';
    int sigm = !strcmp(mode, "sig"), endsm = !strcmp(mode, "ends");
    uint64_t t;
    for (t = 0; t < steps; t++) {
        int r = tape[h];
        if (q == Q && r == RR) {
            tot++;
            if (np < maxp) {
                np++;
                printf("t=%llu pos-lo=%lld hi-pos=%lld  ", (unsigned long long)t, (long long)(h - lo), (long long)(hi - h));
                for (int64_t i = h - rad; i <= h + rad; i++) { if (i == h) printf("[%c%d]", 'A' + q, r); else putchar(i < lo || i > hi ? '_' : '0' + tape[i]); }
                putchar('\n');
            }
        }
        if (nx[q][r] < 0) { printf("HALT %llu\n", (unsigned long long)t); break; }
        tape[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r];
        int ext = 0;
        if (h < lo) { lo = h; ext = 1; } if (h > hi) { hi = h; ext = 2; }
        if (ext && sigm) printf("%llu %016llx\n", (unsigned long long)(t + 1), (unsigned long long)sig());
        if (ext && endsm) printf("%llu %c %lld %c\n", (unsigned long long)(t + 1), ext == 1 ? 'L' : 'R', (long long)(hi - lo + 1), 'A' + q);
        if (h < 64 || h > TAPE - 64) { printf("OVF\n"); break; }
    }
    if (!strcmp(mode, "tape")) {
        printf("t=%llu state %c head %lld:\n", (unsigned long long)t, 'A' + q, (long long)(h - lo));
        for (int64_t i = lo; i <= hi; i++) { if (i == h) putchar('['); putchar('0' + tape[i]); if (i == h) putchar(']'); }
        putchar('\n');
    }
    if (Q >= 0) printf("total %ld\n", tot);
    return 0;
}
