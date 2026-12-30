/* agDW_sim.c (agent DW, 2026-12-31): F15 on an explicit finite tape, printing A0 events.
 * usage: agDW_sim LWORD RWORD NEV [MAXSTEPS]
 *   The head is in state A on the first cell of RWORD.  Words are over 0/1 with run-length tokens allowed:
 *   e.g. "a6.3a2" = 1^6 0^3 1^2 (aK = K ones, .K = K zeros); "-" = empty.  The tape is blank beyond both words.
 *   Prints every A0 event (state A reading 0), up to NEV of them, as  "EV k t  L | R"  where L is the tape left of
 *   the head (from the first nonblank cell) and R the tape from head+2 to the last nonblank cell; the two cells at
 *   the head (the marker; by Fact 1 both 0 after t >= 1) are printed as '|'.  Also prints G1/G2/HALT/A1 lines:
 *   "A1 t leftrun", "G1 t L", "G2 t L" (AGDD definitions), "HALT t". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *M = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int wr[6][2], mv[6][2], nx[6][2];
#define NC (1 << 22)
static unsigned char tp[NC];
static void rl(long a, long b) {
    long i = a;
    while (i < b) { long j = i; while (j < b && tp[j] == tp[i]) j++; printf(" %c%ld", tp[i] ? 'a' : '.', j - i); i = j; }
}
static long parse(const char *w, long x) {
    if (!strcmp(w, "-")) return x;
    const char *p = w;
    while (*p) {
        if (*p == 'a' || *p == '.') { int b = *p == 'a'; p++; long k = strtol(p, (char **)&p, 10); while (k--) tp[x++] = b; }
        else if (*p == '0' || *p == '1') { tp[x++] = *p - '0'; p++; }
        else p++;
    }
    return x;
}
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agDW_sim LWORD RWORD NEV [MAXSTEPS]\n"); return 1; }
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M + 7 * q + 3 * r;
        if (p[2] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    long base = NC / 2;
    long h = parse(argv[1], base);
    parse(argv[2], h);
    long nev = atol(argv[3]); long maxs = argc > 4 ? atol(argv[4]) : 100000000L;
    int q = 0; long t = 0, k = 0;
    long lo = base, hi = h + (long)strlen(argv[2]) * 8 + 8;
    while (t < maxs) {
        int r = tp[h];
        if (q == 0 && r == 0 && t > 0) {
            k++;
            long a = lo; while (a < h && !tp[a]) a++;
            long b = hi; while (b > h + 2 && !tp[b - 1]) b--;
            printf("EV %ld t=%ld L:", k, t); rl(a, h); printf(" |%s R:", tp[h + 1] ? "!" : ""); rl(h + 2, b); printf("\n");
            if (k >= nev) break;
        }
        if (nx[q][r] < 0) { printf("HALT t=%ld\n", t); return 0; }
        if (q == 5 && r == 0 && tp[h - 1] == 0) { long L = 0; while (tp[h - 2 - L]) L++; if (L % 3 == 2) printf("G1 t=%ld L=%ld\n", t, L); }
        if (q == 0 && r == 1) {
            long L0 = 0; while (tp[h - 1 - L0]) L0++;
            printf("A1 t=%ld leftrun=%ld\n", t, L0);
            if (L0 == 2 && tp[h - 3] == 0) { long L = 0; while (tp[h - 4 - L]) L++; if (L % 3 == 2) printf("G2 t=%ld L=%ld\n", t, L); }
        }
        tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; t++;
        if (h < lo) lo = h; if (h + 2 > hi) hi = h + 2;
        if (h < 16 || h > NC - 16) { printf("OVF\n"); return 2; }
    }
    return 0;
}
