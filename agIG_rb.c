/* agIG_rb.c (agent IG, 2027-01-02): F06, the right end (RB) of an h = 010 eat as a finite system.
 *
 * Tape index: 0 = z0-1 (the last pair's c1, value a, never read: reaching it is a crossing of z0),
 *             1 .. o-1 = the concrete cells [z0, o),  o = first cell of the L-word region, c(o) = 0 (from (LW) / NG).
 * Cells > o are never read: reaching one is a FAIL.
 * A segment starts at an ENTRY (head X at index 1, moved in from index 0) or a RETURN (D at x-1, c(x) = 0, o := x,
 * given by (LW)), and ends at an EXIT (head on index 0: crossing <S) or a CALL (E reading 0 at x >= 1 with [x,o) in
 * (0 1^odd)*: an E-event into an L-word region, answered by (LW)).
 *
 *   ./agIG_rb enum          the reachable right states, every entry X in {B,C,E} from each, checks (RB)
 *   ./agIG_rb rules         the segments as rc3 DIRECT rules (both values of a)
 *   ./agIG_rb enum P0        P0 = 0: the 3 cells right of z0 alone; P0 = 2: the last pair + the right (calls only at x >= z0)
 *   PLANT=1: rho(C) := D.  First attempt of agent IG: it shows that the 3-cell picture fails at (1|o) + >C; the complete model
 *   is agIG_rb2.c (the first run of the L-word explicit, hypothesis (FB)).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* F06: A0 1RB, A1 0LD, B0 1LC, B1 1RE, C0 1LF, C1 0RA, D0 1LA, D1 1LD, E0 1RC, E1 0RE, F0 halt, F1 1LC */
static const int WR[6][2] = {{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2] = {{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2] = {{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static const char *SN = "ABCDEF";
static int plant;

static int rho(int s) { if (s == 4) return 0; if (s == 2) return plant == 1 ? 3 : 0; if (s == 1) return 3; return -1; }

typedef struct { int n; char c[8]; } RS;   /* n = o-1 concrete cells at indices 1..n; c[1..n] */

/* is [x, o) in (0 1^odd)* ?  cells x..n */
static int block(const int *t, int x, int n) {
    int i = x;
    while (i <= n) {
        if (t[i] != 0) return 0;
        int j = i + 1, r = 0;
        while (j <= n && t[j] == 1) { r++; j++; }
        if (r % 2 == 0) return 0;
        i = j;
    }
    return 1;
}

typedef struct {
    int kind;          /* 0 exit, 1 call, -1 fail */
    int st, pos;       /* exit state / call position */
    long steps;
    int t0[10], n0, h0, s0;   /* start */
    int t1[10];               /* end tape (indices 0..n0+1) */
    const char *why;
} SEG;

static int P0;   /* number of pair cells inside the window (0: the right of z0 alone; 2: the last pair + the right) */

static char XL[4096]; static int xl;
static void xlog(const char *d, int s, int c) { if (xl < 4000) xl += sprintf(XL + xl, "%s%c%d ", d, SN[s], c); }

/* run from (s,h) on t[0..n+1] (t[n+1] = 0 = c(o)) */
static void run(int s, int h, int *t, int n, SEG *g) {
    g->n0 = n; g->h0 = h; g->s0 = s; memcpy(g->t0, t, sizeof(int) * 10);
    long k = 0;
    for (;;) {
        if (h == 0) { g->kind = 0; g->st = s; break; }
        if (s == 4 && t[h] == 0 && h >= P0 + 1 && h <= n + 1 && block(t, h, n)) { g->kind = 1; g->pos = h; break; }
        if (h > n + 1) { g->kind = -1; g->why = "reads beyond o"; break; }
        int b = t[h];
        if (s == 5 && b == 0) { g->kind = -1; g->why = "halt"; break; }
        int w = WR[s][b], m = MV[s][b], q = NX[s][b];
        t[h] = w; h += m; s = q; k++;
        if (P0 && m == 1 && h == P0 + 1) xlog(">", s, t[h]);
        if (P0 && m == -1 && h == P0) xlog("<", s, t[h]);
        if (k > 100000) { g->kind = -1; g->why = "loop"; break; }
    }
    g->steps = k; memcpy(g->t1, t, sizeof(int) * 10);
}

static void prt(FILE *f, int s, const int *t, int lo, int hd, int hi) {
    /* window cells lo..hi, head at hd */
    fprintf(f, "%c", SN[s]);
    for (int i = lo; i < hd; i++) fprintf(f, " %d", t[i]);
    fprintf(f, " |");
    for (int i = hd; i <= hi; i++) fprintf(f, " %d", t[i]);
    fprintf(f, "\n");
}

static int nrules;
static void emit(const char *name, SEG *g, int endn) {
    /* window = indices 0 .. max(n0+1) ; end window same cells */
    int hi = g->n0 + 1;
    int t1[10]; memcpy(t1, g->t1, sizeof t1);
    if (plant == 3 && nrules == 5) t1[1] ^= 1;
    printf("RULE %s DIRECT\nP ", name);
    prt(stdout, g->s0, g->t0, 0, g->h0, hi);
    printf("Q ");
    if (g->kind == 0) prt(stdout, g->st, t1, 0, 0, hi);
    else prt(stdout, 4, t1, 0, g->pos, hi);
    printf("STEP %ld\nEND\n", g->steps);
    nrules++;
    (void)endn;
}

#define MAXR 64
static RS R[MAXR]; static int nR;
static int findR(RS *r) { for (int i = 0; i < nR; i++) if (R[i].n == r->n && !memcmp(R[i].c, r->c, 8)) return i; return -1; }
static int addR(RS *r) { int i = findR(r); if (i >= 0) return i; R[nR] = *r; return nR++; }

/* full response from a start: chain segments through calls until exit. returns exit state or -1; fills r (new right state) */
static int respond(int s, int h, RS *in, RS *out, int mode, const char *tag, int a, int *nseg, int *readz) {
    int t[10] = {0}; int n = in->n;
    t[0] = a; for (int i = 1; i <= n; i++) t[i] = in->c[i]; t[n + 1] = 0;
    if (readz) *readz = t[1];
    int seg = 0;
    for (;;) {
        SEG g; run(s, h, t, n, &g);
        if (mode) { char nm[64]; snprintf(nm, sizeof nm, "%s_%d_a%d", tag, seg, a); emit(nm, &g, n); }
        seg++;
        if (g.kind < 0) { fprintf(stderr, "FAIL %s: %s\n", tag, g.why); return -1; }
        memcpy(t, g.t1, sizeof t);
        if (g.kind == 0) { out->n = n; memset(out->c, 0, 8); for (int i = 1; i <= n; i++) out->c[i] = t[i]; *nseg = seg; return g.st; }
        /* call at x = g.pos: (LW) -> D at x-1, c(x) = 0, o := x */
        n = g.pos - 1; t[n + 1] = 0; for (int i = n + 2; i < 10; i++) t[i] = 0;
        s = 3; h = n;   /* D at x-1 (index n); if n == 0 this is the exit <D */
        if (h == 0) { out->n = 0; memset(out->c, 0, 8); *nseg = seg; return 3; }
        if (seg > 50) { fprintf(stderr, "FAIL %s: too many calls\n", tag); return -1; }
    }
}

int main(int argc, char **argv) {
    const char *e = getenv("PLANT"); plant = e ? atoi(e) : 0;
    int mode = argc > 1 && !strcmp(argv[1], "rules");
    P0 = argc > 2 ? atoi(argv[2]) : 0;
    int bad = 0;
    /* initial: bottom call, E at z0 on 0 1 0, o = z0+3; with P0 = 2 the last pair bb precedes it */
    for (int b = 0; b < (P0 ? 2 : 1); b++)
        for (int a = 0; a < 2; a++) {
            RS init; memset(&init, 0, sizeof init);
            int k = 1;
            for (int i = 0; i < P0; i++) init.c[k++] = b;
            init.c[k++] = 0; init.c[k++] = 1; init.c[k++] = 0; init.n = k - 1;
            RS out; int ns, rz; char tag[16]; snprintf(tag, sizeof tag, "RBI%d", b);
            xl = 0; XL[0] = 0;
            int x = respond(4, P0 + 1, &init, &out, mode, tag, a, &ns, &rz);
            if (x != 3) bad++;
            int j = x < 0 ? -1 : addR(&out);
            if (!mode && a == 0) {
                printf("INIT b=%d: first crossing <%c, %d segments, -> state %d", b, x < 0 ? '?' : SN[x], ns, j);
                if (P0) printf("   z0 record: %s", XL);
                printf("\n");
            }
        }
    for (int i = 0; i < nR; i++) {
        for (int X = 1; X <= 4; X++) {
            if (X == 3) continue;
            for (int a = 0; a < 2; a++) {
                RS out; int ns, rz; char tag[32];
                snprintf(tag, sizeof tag, "RB%d%c", i, SN[X]);
                xl = 0; XL[0] = 0;
                int y = respond(X, 1, &R[i], &out, mode, tag, a, &ns, &rz);
                int ok = (y == rho(X)) && rz == 1;
                if (!ok) bad++;
                int j = y < 0 ? -1 : addR(&out);
                if (!mode && a == 0) {
                    printf("state %d (", i);
                    for (int q = 1; q <= R[i].n; q++) printf("%d", R[i].c[q]);
                    printf(" |o)  >%c reads %d  ->  <%c  %d segs  -> state %d %s", SN[X], rz, y < 0 ? '?' : SN[y], ns, j, ok ? "ok" : "BAD");
                    if (P0) printf("   z0 record: %s", XL);
                    printf("\n");
                }
            }
        }
    }
    if (!mode) printf("RB P0=%d: %d states, %s (%d bad)\n", P0, nR, bad ? "FAIL" : "ALL OK", bad);
    else fprintf(stderr, "%d rules, %d bad\n", nrules, bad);
    return bad ? 1 : 0;
}
