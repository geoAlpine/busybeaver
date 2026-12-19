/* agAU_hunt.c (agent AU, 2026-12-19): real-machine orbit hunter for machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Independent of agAT_model7/agAU_model8 machine() and of agAD_words: own tape (growable byte array, both sides),
 * own transition table (written out below, not parsed), own HOME recogniser (scans the tape from the left end).
 * stdin lines "a r k1 .. km" = HOME(a, k, r):  tape  1 (001)^a 01 [(001)^ki 0001]_i (0001)^r, head two cells right of
 * the last 1 (one blank between), state D.  Runs the machine; every time the head reaches a new rightmost cell in state D
 * and the tape is again of the HOME form with the head two right of the last 1, that is the next HOME.
 * env: TR = HOME transitions per line (default 1), MAXST = step cap per transition (default 4e9), INV = 3 (I''', default)
 * or 2 (I'').  Output: "EXIT <line#> <transition> <steps> from HOME(..) to HOME(..)" for each HOME outside INV reached from a
 * HOME inside INV (the starting HOME is checked too: a start outside INV is reported as BADSTART and skipped),
 * HALT / CAP / BIG lines, and "NEXT a r k.." for every HOME when PRINT=1.  Summary at the end. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* state A..F = 0..5; for (state, read): write, move (+1 R, -1 L), next; next = -1 halt */
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char *tape; static long cap, off;   /* cell x is tape[x + off] */
static void ensure(long x) {
    while (x + off < 1 || x + off >= cap - 1) {
        long nc = cap * 2; unsigned char *nt = calloc(nc, 1); long noff = off + cap / 2;
        memcpy(nt + cap / 2, tape, cap); free(tape); tape = nt; cap = nc; off = noff; }
}
static long K[1 << 22]; static long nk, ha, hr;
/* recognise HOME with the head at h: cells left of h: last 1 at h-2. */
static int home(long lo, long h) {
    if (tape[h - 2 + off] != 1 || tape[h - 1 + off] != 0) return 0;
    long x = lo; while (x < h && !tape[x + off]) x++;
    if (x >= h) return 0;
    /* read gaps: sequence of (number of 0s before next 1) */
    long a = 0; nk = 0; long run = 0; int phase = 0; long y = x;
    for (;;) {
        long z = y + 1; while (z < h && !tape[z + off]) z++;
        if (z >= h) break;
        long g = z - y - 1; y = z;
        if (phase == 0) { if (g == 2) a++; else if (g == 1) phase = 1; else return 0; }
        else { if (g == 2) run++; else if (g == 3) { if (nk >= (1 << 22)) return 0; K[nk++] = run; run = 0; } else return 0; }
    }
    if (phase != 1 || run != 0 || nk == 0) return 0;
    hr = 0; while (nk > 1 && K[nk - 1] == 0) { nk--; hr++; }
    ha = a; return 1;
}
static int inv;
static int inside(long a, long *k, long n) {
    if (n < 1 || k[0] < (inv == 2 ? 2 : 1)) return 0;
    int od = 0; for (long i = 0; i < n; i++) if (k[i] % 2) od++;
    if (od > 1) return 0; if (k[0] % 2 && a < 2) return 0; return 1;
}
static void pr(FILE *f, long a, long *k, long n, long r) { fprintf(f, "HOME(%ld,[", a); for (long i = 0; i < n; i++) fprintf(f, i ? ",%ld" : "%ld", k[i]); fprintf(f, "],%ld)", r); }
int main(void) {
    cap = 1 << 20; tape = calloc(cap, 1); off = cap / 2;
    long TR = getenv("TR") ? atol(getenv("TR")) : 1; long long MAXST = getenv("MAXST") ? atoll(getenv("MAXST")) : 4000000000LL;
    inv = getenv("INV") ? atoi(getenv("INV")) : 3; int prt = getenv("PRINT") != 0;
    static char buf[1 << 22]; static long in[1 << 20], cur[1 << 20]; long line = 0, nexit = 0, ntr = 0, nhalt = 0, ncap = 0, nbad = 0;
    while (fgets(buf, sizeof buf, stdin)) {
        line++; char *s = buf, *e; long v[3]; int nv = 0; long n = 0;
        long a = strtol(s, &e, 10); if (e == s) continue; s = e; long r = strtol(s, &e, 10); if (e == s) continue; s = e;
        for (;;) { long t = strtol(s, &e, 10); if (e == s) break; in[n++] = t; s = e; } (void)v; (void)nv;
        if (!inside(a, in, n)) { nbad++; printf("BADSTART %ld\n", line); continue; }
        long ca = a, cr = r, cn = n; memcpy(cur, in, n * sizeof(long));
        for (long it = 0; it < TR; it++) {
            memset(tape, 0, cap); long x = 0; ensure(x); tape[x + off] = 1; x++;
            for (long u = 0; u < ca; u++) { ensure(x + 3); x += 2; tape[x + off] = 1; x++; }
            ensure(x + 2); x += 1; tape[x + off] = 1; x++;
            for (long i = 0; i < cn; i++) { for (long u = 0; u < cur[i]; u++) { ensure(x + 3); x += 2; tape[x + off] = 1; x++; } ensure(x + 4); x += 3; tape[x + off] = 1; x++; }
            for (long i = 0; i < cr; i++) { ensure(x + 4); x += 3; tape[x + off] = 1; x++; }
            long h = x + 1, lo = 0, hi = h; int st = 3; long long t; int found = 0;
            for (t = 1; t <= MAXST; t++) {
                ensure(h); int b = tape[h + off]; int nx = NX[st][b];
                if (nx < 0) { printf("HALT %ld it %ld\n", line, it); nhalt++; found = -1; break; }
                tape[h + off] = WR[st][b]; h += MV[st][b]; st = nx;
                if (h < lo) lo = h;
                if (h > hi) { hi = h; if (st == 3) { ensure(h); if (home(lo, h)) { found = 1; break; } } }
            }
            if (found < 0) break;
            if (!found) { printf("CAP %ld it %ld\n", line, it); ncap++; break; }
            ntr++;
            if (prt) { printf("NEXT %ld %ld", ha, hr); for (long i = 0; i < nk; i++) printf(" %ld", K[i]); printf("\n"); }
            if (!inside(ha, K, nk)) { nexit++; printf("EXIT line %ld transition %ld steps %lld from ", line, it, t); pr(stdout, ca, cur, cn, cr); printf(" to "); pr(stdout, ha, K, nk, hr); printf("\n"); break; }
            if (nk > (1 << 19)) { printf("BIG %ld\n", line); break; }
            ca = ha; cr = hr; cn = nk; memcpy(cur, K, nk * sizeof(long));
        }
        fflush(stdout);
    }
    printf("HUNT lines %ld transitions %ld exits %ld halts %ld caps %ld badstart %ld (INV %d)\n", line, ntr, nexit, nhalt, ncap, nbad, inv);
}
