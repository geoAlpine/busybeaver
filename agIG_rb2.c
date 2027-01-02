/* agIG_rb2.c (agent IG, 2027-01-02): F06, (RB) for the h = 010 eat, the right of z0 with the first block of W explicit.
 *
 * Model (see AGIG_2027-01-02.md §2).  Index 0 = z0-1 (reaching it = a crossing <S of z0), 1 .. N = the explicit cells
 * [z0, o2), index N+1 = o2 with c(o2) = 0, cells > o2 unknown (reading one = FAIL).  The explicit part starts as
 * 0 1 0 | 0 1^r (h = 010 and the first block of W, r odd), so o2 = z0 + 4 + r.
 * The only use of (LW): an E-event (E reading 0) at x with [x, o2) in (0 1^odd)*, x >= XMIN, is a call; the head is
 * next D at x-1 with c(x) = 0, and o2 := x.  MODE 0: XMIN = z0 (calls anywhere right of z0); MODE 1: only x = o2.
 *
 *   ./agIG_rb2 R MODE [v]   for r = 1, 3, ..., R: reachable right states from the bottom call, every entry X in {B,C,E}
 *                           from every reachable state; checks: the first crossing is <D, every entry reads 1 at z0 and is
 *                           answered by <rho(X); no halt, no read beyond o2, no loop.
 *   PLANT=1: rho(C) := D.  PLANT=2: the call is answered by D at x-1 with c(x) = 1 (a wrong (LW)).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int WR[6][2] = {{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2] = {{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2] = {{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static const char *SN = "ABCDEF";
static int plant, MODE;

static int rho(int s) { if (s == 4) return 0; if (s == 2) return plant == 1 ? 3 : 0; if (s == 1) return 3; return -1; }

#define MAXN 80
typedef struct { int n; unsigned char c[MAXN]; } RS;

static int block(const unsigned char *t, int x, int n) {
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

static long ncalls, nsteps, nexp; static int XR;
/* response from (s,h): returns exit state, or -1 with *why */
static int respond(int s, int h, RS *st, const char **why) {
    unsigned char t[MAXN + 2]; memset(t, 0, sizeof t);
    int n = st->n; memcpy(t, st->c, MAXN); t[n + 1] = 0;
    long k = 0;
    for (;;) {
        if (h == 0) break;
        if (s == 4 && t[h] == 0 && h <= n + 1 && (MODE == 0 ? h >= 1 && block(t, h, n) : h == n + 1)) {
            ncalls++;
            n = h - 1; t[h] = plant == 2 ? 1 : 0;
            for (int i = h + 1; i < MAXN + 2; i++) t[i] = 0;
            s = 3; h = h - 1; k++;
            continue;
        }
        if (h > n + 1) { *why = "reads beyond o2"; st->n = -1 - n; return -2; }
        int b = t[h];
        if (s == 5 && b == 0) { *why = "halt"; return -1; }
        t[h] = WR[s][b]; h += MV[s][b]; s = NX[s][b]; k++;
        if (k > 1000000) { *why = "loop"; return -1; }
    }
    nsteps += k;
    st->n = n; memcpy(st->c, t, MAXN); for (int i = n + 1; i < MAXN; i++) st->c[i] = 0;
    st->c[0] = 0;
    return s;
}

#define MAXS 4096
static RS S[MAXS]; static int nS;
static int addS(const RS *r) {
    for (int i = 0; i < nS; i++) if (S[i].n == r->n && !memcmp(S[i].c, r->c, MAXN)) return i;
    if (nS >= MAXS) { fprintf(stderr, "too many states\n"); exit(2); }
    S[nS] = *r; return nS++;
}
static void pst(const RS *r) { for (int i = 1; i <= r->n; i++) putchar('0' + r->c[i]); printf("|o2"); }

int main(int argc, char **argv) {
    const char *e = getenv("PLANT"); plant = e ? atoi(e) : 0;
    int R = argc > 1 ? atoi(argv[1]) : 9; MODE = argc > 2 ? atoi(argv[2]) : 1; XR = argc > 3 ? atoi(argv[3]) : 0; int v = argc > 4;
    int totbad = 0;
    for (int r = 1; r <= R; r += 2) {
        nS = 0; int bad = 0; ncalls = nsteps = nexp = 0;
        RS in; memset(&in, 0, sizeof in);
        int k = 1; in.c[k++] = 0; in.c[k++] = 1; in.c[k++] = 0; in.c[k++] = 0;
        for (int i = 0; i < r; i++) in.c[k++] = 1;
        in.n = k - 1;
        const char *why = "";
        int x = respond(4, 1, &in, &why);
        if (x != 3) { bad++; printf("r=%d INIT: %s\n", r, x < 0 ? why : "first crossing not <D"); }
        else addS(&in);
        if (v) { printf("r=%d INIT -> <D, state 0 = ", r); pst(&in); printf("\n"); }
        long nent = 0;
        for (int i = 0; i < nS; i++)
            for (int X = 1; X <= 4; X++) {
                if (X == 3) continue;
                RS w = S[i];
                int rz = w.c[1];
                int y = respond(X, 1, &w, &why);
                if (y == -2 && XR) {
                    /* the head entered o2 not at an E-event: [o2, hi] = 0 1^r0 0 ... (hypothesis (FB)); branch on r0 */
                    for (int r0 = 1; r0 <= XR; r0 += 2) {
                        RS u = S[i];
                        if (u.n + 2 + r0 >= MAXN - 2) { printf("too long\n"); exit(2); }
                        u.c[u.n + 1] = 0; for (int q = 0; q < r0; q++) u.c[u.n + 2 + q] = 1; u.n += 1 + r0;
                        int ui = addS(&u); (void)ui;
                        nexp++;
                    }
                    if (v) { printf("r=%d state %d ", r, i); pst(&S[i]); printf("  >%c expands o2\n", SN[X]); }
                    continue;
                }
                nent++;
                int ok = y >= 0 && y == rho(X) && rz == 1;
                int j = y >= 0 ? addS(&w) : -1;
                if (!ok) bad++;
                if (v || !ok) {
                    printf("r=%d state %d ", r, i); pst(&S[i]); printf("  >%c reads %d -> ", SN[X], rz);
                    if (y < 0) printf("FAIL (%s)\n", why);
                    else { printf("<%c  -> state %d ", SN[y], j); pst(&w); printf(" %s\n", ok ? "ok" : "BAD"); }
                }
            }
        printf("r=%2d MODE=%d XR=%d: %d right states, %ld entries, %ld oracle calls, %ld expansions, %s (%d bad)\n", r, MODE, XR, nS, nent, ncalls, nexp,
               bad ? "FAIL" : "ok", bad);
        totbad += bad;
    }
    printf("RB2 R=%d MODE=%d: %s\n", R, MODE, totbad ? "FAIL" : "ALL OK");
    return totbad ? 1 : 0;
}
