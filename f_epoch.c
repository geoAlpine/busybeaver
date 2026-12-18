/* f_epoch.c (2026-12-18, bear): one epoch of F = 1RB0LE_1RC0RF_0RD0RB_1RE0RC_1LA0LA_1RA--- on a detached tape.
 * The C core of f_word.py (same rule as f_word.run, checked equal by `f_word.py --check-c`).
 *
 * stdin : lines, each a gap word "g1 g2 ... gk" (the 0-run lengths between consecutive 1s)
 * start : state A, head at cell 0, cells 0..2 blank, a 1 at cell 3, then the gap word
 * stop  : the first new left record in state A with cells lo+1, lo+2 blank, lo+3 = 1 and the right end = 1
 * stdout: per input line, "OK <steps> g1' g2' ..." or "HALT <steps>" or "CAP"
 *
 * cc -O2 -o f_epoch f_epoch.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* F: write, move (+1 R / -1 L), next state; next = -1 halts */
static const int W[6][2] = {{1,0},{1,0},{0,0},{1,0},{1,0},{1,0}};
static const int M[6][2] = {{1,-1},{1,1},{1,1},{1,1},{-1,-1},{1,0}};
static const int N[6][2] = {{1,4},{2,5},{3,1},{4,2},{0,0},{0,-1}};

static unsigned char *tape;
static long cap_cells;

static void grow(long *off, long *lo, long *hi, long *pos) {
    long ext = cap_cells;
    unsigned char *t = calloc(3 * ext, 1);
    if (!t) { fprintf(stderr, "out of memory\n"); exit(2); }
    memcpy(t + ext, tape, cap_cells);
    free(tape); tape = t; cap_cells = 3 * ext;
    *off += ext; *lo += ext; *hi += ext; *pos += ext;
}

int main(void) {
    static char line[1 << 24];
    long long stepcap = 2000000000000LL;
    char *e = getenv("F_CAP"); if (e) stepcap = atoll(e);
    while (fgets(line, sizeof line, stdin)) {
        long n = 0, cnt = 0; char *p = line;
        long *g = malloc(sizeof(long) * (strlen(line) / 2 + 2));
        while (1) {
            char *q; long v = strtol(p, &q, 10);
            if (q == p) break;
            g[cnt++] = v; n += v + 1; p = q;
        }
        cap_cells = 64 + 16 * n;
        tape = calloc(cap_cells, 1);
        long off = cap_cells / 4, pos = off, lo = off, hi, c = off + 3;
        tape[c] = 1;
        for (long i = 0; i < cnt; i++) { c += g[i] + 1; tape[c] = 1; }
        hi = c;
        int st = 0; long long t; int done = 0;
        for (t = 1; t < stepcap; t++) {
            int s = tape[pos];
            int nx = N[st][s];
            if (nx < 0) { printf("HALT %lld\n", t); done = 1; break; }
            tape[pos] = W[st][s]; pos += M[st][s]; st = nx;
            if (pos >= cap_cells - 4 || pos < 4) grow(&off, &lo, &hi, &pos);
            if (pos > hi) hi = pos;
            if (pos < lo) {
                lo = pos;
                if (st == 0 && !tape[lo+1] && !tape[lo+2] && tape[lo+3] && tape[hi]) {
                    printf("OK %lld", t);
                    long prev = -1;
                    for (long i = lo; i <= hi; i++)
                        if (tape[i]) { if (prev >= 0) printf(" %ld", i - prev - 1); prev = i; }
                    printf("\n"); done = 1; break;
                }
            }
        }
        if (!done) printf("CAP\n");
        fflush(stdout);
        free(tape); free(g);
    }
    return 0;
}
