/* agFB_test.c (agent FB, 2026-12-31): independent random tests of the F15 hand lemmas against a cell-level TM.
 * Written from scratch: own TM table, own A0-event classifier, own recursive word calculus (DQ-B/C/D + DW-G + DU fix),
 * own A-form (DU-1), own digit odometer (DU-2 / EJ-A, with arbitrary unparsed tail and the borrow relaxation),
 * own FRAMERUN formula.  usage: agFB_test MODE NTRIAL SEED   (mode d LCELLS RCELLS NEV: event trace)
 *   MODE q : DQ-1/DW-G   Phi^b(n,X) on G 0^z 1^b, calculus vs TM (value, word, event types, G untouched, DQ-A next event)
 *   MODE a : DU-1        T_{3m+1}(Z) (DQ-C recursion) vs A^(2^(m-1))(Z)  (calculus only, both directions of BAD)
 *   MODE o : DU-2/SKIP   digit list + tail Z, odometer with N ticks vs TM call Phi^b(k, .) (k = 2 or 3a+1)
 *   MODE f : FRAMERUN    Lam 0^f | 0 1^k 0 Y, s frame steps, formula vs TM
 *   MODE w : DW-3        Phi^b(3m, X), b >= 2: value b+3m+3, word A^(2^m) X, exactly one RB (face b+3)
 *   MODE y : DY-1/DY-2/DY-R/DY-3/DY-Z1 owner returns vs TM
 *   MODE t : DU-4        type of the end-carry tick (x mod 4) vs the RA seen on the TM
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long ull;
static ull rng = 88172645463325252ULL;
static ull rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static int rr(int n) { return (int)(rnd() % (ull)n); }

/* ---------------- TM ---------------- */
/* F15 = 1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF.  states A..F = 0..5 */
static const int WR[6][2] = {{1,1},{1,1},{1,0},{0,0},{9,1},{0,1}};
static const int MV[6][2] = {{+1,-1},{+1,-1},{+1,-1},{-1,+1},{0,-1},{-1,-1}};
static const int NX[6][2] = {{1,4},{2,3},{3,5},{0,3},{-1,1},{3,5}};
#define TN (1 << 18)
static unsigned char tp[TN];
static int hd, st; static long long steps; static int dlo = 0, dhi = TN - 1;
static void tclear(void) { if (dlo < 0) dlo = 0; if (dhi > TN - 1) dhi = TN - 1; memset(tp + dlo, 0, (size_t)(dhi - dlo + 1)); dlo = TN; dhi = 0; }
static void tmark(int p) { if (p < dlo) dlo = p; if (p > dhi) dhi = p; }
/* run until the next A0 event (state A reading 0) or halt/limit; returns 1 at A0 event, 0 halt, -1 limit.
 * counts A1 steps. */
static long long nA1, lim;
static int minhd;
static int to_a0(void) {
    for (;;) {
        if (steps >= lim) return -1;
        int c = tp[hd];
        if (st == 0 && c == 0 && steps > 0) return 1;
        if (st == 0 && c == 1) nA1++;
        int ns = NX[st][c]; if (ns < 0) return 0;
        tp[hd] = WR[st][c]; hd += MV[st][c]; st = ns; steps++;
        if (hd < minhd) minhd = hd; tmark(hd);
        if (hd <= 2 || hd >= TN - 2) return -1;
    }
}
static int first_ev;   /* the starting configuration is itself an A0 event: step out of it */
static int next_a0(void) {
    if (first_ev) { first_ev = 0; /* execute at least one step */
        int c = tp[hd]; int ns = NX[st][c]; tp[hd] = WR[st][c]; hd += MV[st][c]; st = ns; steps++; if (hd < minhd) minhd = hd; tmark(hd); }
    else { int c = tp[hd]; int ns = NX[st][c]; if (ns < 0) return 0; tp[hd] = WR[st][c]; hd += MV[st][c]; st = ns; steps++; if (hd < minhd) minhd = hd; tmark(hd); }
    return to_a0();
}
/* event class at A0 event y=hd: 0 I, 1 RA, 2 II1, 3 II0, 4 RB.  lo = lowest meaningful cell (below: blank) */
static int evcls(int y) {
    if (tp[y + 1] != 0) return -9;  /* Fact 1 violated */
    if (tp[y + 2] == 0) return tp[y + 3] ? 0 : 1;
    int x = y - 1; while (x > 0 && tp[x]) x--;
    if (x <= 1) return 3;
    if (tp[x - 1] == 1) return 2;
    if (tp[x - 2] == 1) return 4;
    return 3;
}

/* ---------------- words ---------------- */
#define MW 6000
typedef struct { int n; unsigned char c[MW]; } word;
static int wc(const word *w, int i) { return i < w->n ? w->c[i] : 0; }
static void wtrim(word *w) { while (w->n > 0 && w->c[w->n - 1] == 0) w->n--; }
static int wovf;
static void wpush(word *w, int b) { if (w->n >= MW) { wovf = 1; return; } w->c[w->n++] = (unsigned char)b; }
static void wsuffix(word *o, const word *x, int k) { o->n = 0; for (int i = k; i < x->n; i++) wpush(o, x->c[i]); wtrim(o); }
static int weq(const word *a, const word *b) { word x = *a, y = *b; wtrim(&x); wtrim(&y); if (x.n != y.n) return 0; return memcmp(x.c, y.c, x.n) == 0; }

/* calculus: base-0 value, -1 = BAD.  lawfail flags impossible cases */
static long long lawfail, calls;
static int psi(const word *X, word *out);
static int phi(int n, const word *X, word *out) {
    calls++; if (calls > 3000000 || wovf) return -2;
    if (n == 1) {
        if (wc(X, 0) == 1) { wsuffix(out, X, 1); return 5; }
        if (wc(X, 1) == 0) return -1;
        int r = 0; while (wc(X, 1 + r) == 1) r++;
        word V; wsuffix(&V, X, 1 + r + 1);
        int v = phi(r, &V, out); if (v < 0) return v; return v + 3;
    }
    if (n == 2) { int v = psi(X, out); if (v < 0) return v; return 4; }
    if (n >= 4 && n % 3 == 1) {
        int m = (n - 1) / 3;
        if (wc(X, 0) != 1) return -1;
        word Y, Y2; wsuffix(&Y, X, 1);
        for (int i = m; i >= 2; i--) {
            int v = psi(&Y, &Y2); if (v < 0) return v; Y = Y2;
            for (int k = 1; k <= i - 2; k++) { v = phi(3 * k + 1, &Y, &Y2); if (v < 0) return v; if (v != 3 * k + 4) lawfail++; Y = Y2; }
            if (wc(&Y, 0) != 1) lawfail++;
            wsuffix(&Y2, &Y, 1); Y = Y2;
        }
        int v = psi(&Y, out); if (v < 0) return v;
        return 3 * m + 4;
    }
    return -1;   /* n >= 3, n != 1 mod 3 (DU fix) */
}
static int psi(const word *X, word *out) {
    if (wc(X, 0) == 1) { word t; t.n = 0; wpush(&t, 1); wpush(&t, 0); for (int i = 1; i < X->n; i++) wpush(&t, X->c[i]); *out = t; wtrim(out); return 1; }
    if (wc(X, 1) == 0) return -1;
    int p = 0; while (wc(X, 1 + p) == 1) p++;
    word V, V2; wsuffix(&V, X, 1 + p + 1);
    int v = phi(p, &V, &V2); if (v < 0) return v;
    word t; t.n = 0; for (int i = 0; i < v - 1; i++) wpush(&t, 1); wpush(&t, 0); for (int i = 0; i < V2.n; i++) wpush(&t, V2.c[i]);
    *out = t; wtrim(out); return 1;
}
static int Aop(word *Z) { if (wc(Z, 0) != 1) return -3; word t, o; wsuffix(&t, Z, 1); int v = psi(&t, &o); if (v < 0) return v; *Z = o; return 1; }

/* ---------------- digits ---------------- */
typedef struct { int t, p, s; } dig;   /* t=3: D3 state s; t=1: D_p state s */
static int enc(const dig *d, int nd, const word *Z, word *out) {  /* returns 0 if a borrow finds no 1 */
    word rest = *Z; wtrim(&rest);
    for (int i = nd - 1; i >= 0; i--) {
        word e; e.n = 0;
        if (d[i].t == 3) {
            static const char *E[4] = {"1110", "1010", "11110", "10110"};
            for (const char *q = E[d[i].s]; *q; q++) wpush(&e, *q - '0');
            if (d[i].s >= 2) { if (wc(&rest, 0) != 1) return 0; word t; wsuffix(&t, &rest, 1); rest = t; }
        } else if (d[i].s == 1) { for (int k = 0; k < d[i].p + 2; k++) wpush(&e, 1); wpush(&e, 0); }
        else { wpush(&e, 1); wpush(&e, 0); for (int k = 0; k < d[i].p; k++) wpush(&e, 1); wpush(&e, 0); }
        for (int k = 0; k < rest.n; k++) wpush(&e, rest.c[k]);
        rest = e;
    }
    *out = rest; wtrim(out); return 1;
}
/* odometer with N ticks (EJ-A closed form).  wall if a carry reaches Z, or a borrow reaches Z with Z not starting 1
 * (relax=1) / at all (relax=0).  returns 1 ok, 0 wall. */
static int relaxused;
static int odo(dig *d, int nd, const word *Z, unsigned long long N, int relax) {
    for (int i = 0; i < nd && N; i++) {
        if (d[i].t == 3) {
            int s = d[i].s; int k0 = ((1 - s) % 4 + 4) % 4 + 1;
            if (i == nd - 1 && N >= (ull)k0) { if (!relax || wc(Z, 0) != 1) return 0; relaxused = 1; }
            ull t = N + (ull)s; d[i].s = (int)(t & 3); N = t >> 2;
        } else {
            int s = d[i].s, j = (d[i].p - 1) / 3;
            ull c = (N + 1 - (ull)s) / 2; d[i].s = (int)((N + (ull)s) & 1);
            if (j - 1 > 40) return 0; N = c << (j - 1);
        }
    }
    return N == 0;
}
static void rdigs(dig *d, int nd, int pmax) {
    for (int i = 0; i < nd; i++) {
        int r = rr(10);
        if (r < 6) { d[i].t = 3; d[i].s = rr(4); d[i].p = 3; }
        else { d[i].t = 1; d[i].p = 4 + 3 * rr(pmax); d[i].s = rr(2); }
    }
}
static void rword(word *w, int len) { w->n = 0; for (int i = 0; i < len; i++) wpush(w, (int)(rnd() & 1)); wtrim(w); }

/* ---------------- TM call runner ----------------
 * layout: G at [64, gend), 0^z, base 1^b at [p0, p0+b), marker at y0 = p0+b, R from y0+2. z = -1 means G blank (z = inf).
 * runs until the return test L = G 0^z 1^j, R starts 1 (not at the start).  Returns value j+2 (>=2) or -1 dirty / -2 limit.
 * out: R after the leading 1.  Also counts events. */
static int pG0;  /* p0 */
static long long ev[5]; static int lastface; static int dbgz;
static int Gn; static unsigned char Gc[64];
static void lay(int z, int b, int n, const word *X, int *p0out) {
    tclear(); tmark(100000 - 400);
    int pos = 100000;
    int gstart = pos - 200;
    if (z >= 0) { for (int i = 0; i < Gn; i++) tp[gstart + i] = Gc[i]; pos = gstart + Gn + z; }
    *p0out = pos;
    for (int i = 0; i < b; i++) tp[pos++] = 1;
    hd = pos; pos += 2;            /* marker */
    tp[pos++] = 0; for (int i = 0; i < n; i++) tp[pos++] = 1; tp[pos++] = 0;
    for (int i = 0; i < X->n; i++) tp[pos++] = X->c[i];
    tmark(pos);
    st = 0; steps = 0; nA1 = 0; first_ev = 1; minhd = hd;
}
static int gintact(int z) {
    if (z < 0) return 1;
    int gstart = 100000 - 200;
    for (int i = 0; i < Gn; i++) if (tp[gstart + i] != Gc[i]) return 0;
    for (int i = 0; i < z; i++) if (tp[gstart + Gn + i]) return 0;
    return 1;
}
static void readR(int y, word *out) { out->n = 0; int e = dhi + 2; while (e > y && tp[e] == 0) e--; for (int i = y; i <= e; i++) wpush(out, tp[i]); wtrim(out); }
/* run call from current layout; p0 base start. allowRB: max RB events allowed; returns value or negative */
static int run_call(int p0, word *out, int allowdirty) {
    memset(ev, 0, sizeof ev);
    for (;;) {
        int r = next_a0(); if (r <= 0) return r == 0 ? -5 : -2;
        int y = hd; int ok = 1;
        for (int i = p0; i < y; i++) if (!tp[i]) { ok = 0; break; }
        if (y < p0) ok = 0;
        if (ok && tp[y + 2] == 1) { readR(y + 3, out); return y - p0 + 2; }
        int c = evcls(y); if (c < 0) return -9;
        ev[c]++;
        if (c == 4) { int x = y - 1; while (tp[x]) x--; x -= 2; int f = 0; while (tp[x - f]) f++; lastface = f; }
        if (!allowdirty && (c == 1 || c == 4 || nA1)) return -1;
    }
}
static void randG(void) { Gn = 1 + rr(8); for (int i = 0; i < Gn; i++) Gc[i] = (unsigned char)(rnd() & 1); Gc[Gn - 1] = 1; }

/* random input word: mix of digit encodings, random bits, long runs */
static void rinput(word *X, int lead1) {
    int kind = rr(3);
    if (kind == 0) { rword(X, 1 + rr(40)); }
    else { dig d[40]; int nd = 1 + rr(kind == 1 ? 10 : 30); rdigs(d, nd, 4); word Z; if (rr(2)) rword(&Z, rr(12)); else Z.n = 0; if (!enc(d, nd, &Z, X)) rword(X, 1 + rr(30)); }
    if (lead1 && wc(X, 0) != 1) { word t; t.n = 0; wpush(&t, 1); for (int i = 0; i < X->n; i++) wpush(&t, X->c[i]); *X = t; }
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agFB_test MODE NTRIAL SEED   (mode d LCELLS RCELLS NEV: event trace)\n"); return 1; }
    char mode = argv[1][0]; long nt = atol(argv[2]); rng ^= (ull)atol(argv[3]) * 0x9E3779B97F4A7C15ULL; for (int i = 0; i < 20; i++) rnd();
    lim = 20000000;
    long long cnt[16] = {0}; static long long byn[64];
    word X, out, cw, tw;
    if (mode == 'd') {   /* trace: fb_test d LCELLS RCELLS NEV  (L written far end first; marker inserted) */
        tclear(); int pos = 100000; const char *Ls = argv[2], *Rs = argv[3]; int nev = atoi(argv[4]);
        for (const char *q = Ls; *q; q++) tp[pos++] = *q - '0';
        hd = pos; pos += 2; for (const char *q = Rs; *q; q++) tp[pos++] = *q - '0'; tmark(99000); tmark(pos + 10);
        st = 0; steps = 0; nA1 = 0; first_ev = 1; minhd = hd;
        for (int e = 0; e < nev; e++) {
            int y = hd; printf("EV %d t=%lld cls=%d A1=%lld  L=", e, steps, evcls(y), nA1);
            int lo = y - 1; while (lo > 99900 && !(tp[lo] == 0 && tp[lo-1] == 0 && tp[lo-2] == 0 && tp[lo-3]==0 && lo < 100000)) lo--;
            int x = 99990; while (x < y && tp[x] == 0) x++;
            for (int i = x; i < y; ) { int b = tp[i], k = 0; while (i < y && tp[i] == b) { i++; k++; } printf("%c%d ", b ? 'a' : '.', k); }
            printf("| ");
            int e2 = dhi; while (e2 > y && !tp[e2]) e2--;
            for (int i = y + 2; i <= e2 && i < y + 80; ) { int b = tp[i], k = 0; while (i <= e2 && tp[i] == b) { i++; k++; } printf("%c%d ", b ? 'a' : '.', k); }
            printf("\n");
            if (next_a0() != 1) { printf("STOP\n"); break; }
        }
        return 0;
    }
    if (mode == 'q') {
        /* cnt: 0 calc clean & TM equal, 1 MISMATCH, 2 calc clean but TM dirty (counterexample), 3 calc BAD & TM dirty,
         *      4 calc BAD & TM clean (uncovered), 5 limit, 6 G touched/minhd below p0, 7 DQ-A next-event mismatch, 8 nonmacro event in clean */
        static const int ns[] = {1, 2, 4, 7, 10, 13, 16, 19, 3, 5, 6, 22};
        static const int zs[] = {1, 2, 3, 4, 5, 6, 9, -1};
        for (long t = 0; t < nt; t++) {
            int n = ns[rr(12)], z = zs[rr(8)], b = rr(13); randG();
            rinput(&X, 0);
            calls = 0; wovf = 0; int cv = phi(n, &X, &cw);
            if (cv == -2 || wovf) { cnt[5]++; continue; }
            int p0; lay(z, b, n, &X, &p0);
            int tv = run_call(p0, &tw, 1);
            if (tv == -2) { cnt[5]++; continue; }
            int dirty = (tv < 0) || ev[1] || ev[4] || nA1;
            if (cv >= 0) {
                if (dirty) { cnt[2]++; if (cnt[2] < 5) printf("CEX q n=%d z=%d b=%d tv=%d\n", n, z, b, tv); continue; }
                if (tv != cv + b || !weq(&tw, &cw)) { cnt[1]++; if (cnt[1] < 5) printf("MISMATCH q n=%d z=%d b=%d tv=%d cv=%d\n", n, z, b, tv, cv + b); continue; }
                if (!gintact(z) || minhd < p0) cnt[6]++;
                /* DQ-A: next event after the return */
                int y = hd; int c = evcls(y);
                int exp = (z == 1) ? 2 : (z == 2 ? 4 : 3);
                if (c != exp) { cnt[7]++; if (cnt[7] < 5) printf("DQA z=%d got %d y=%d\n", z, c, y); }
                cnt[0]++; byn[n]++;
            } else { if (dirty) cnt[3]++; else cnt[4]++; }
        }
        printf("q: equal by n:"); for (int i = 0; i < 32; i++) if (byn[i]) printf(" n=%d:%lld", i, byn[i]); printf("\n");
        printf("q: equal %lld MISMATCH %lld CEX(calc clean, TM dirty) %lld badboth %lld uncovered %lld limit %lld Gtouched %lld DQAbad %lld lawfail %lld\n",
               cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5], cnt[6], cnt[7], lawfail);
    } else if (mode == 'a') {
        for (long t = 0; t < nt; t++) {
            int m = 1 + rr(7); rinput(&X, 1);
            calls = 0; wovf = 0; int cv = phi(3 * m + 1, &X, &cw);
            word Z = X; int bad = 0; long long T = 1LL << (m - 1);
            for (long long i = 0; i < T; i++) { calls = 0; int r = Aop(&Z); if (r < 0) { bad = r; break; } }
            if (cv == -2 || bad == -2 || wovf) { cnt[5]++; continue; }
            if (cv >= 0 && !bad) { if (weq(&Z, &cw)) cnt[0]++; else cnt[1]++; }
            else if (cv < 0 && bad) cnt[3]++;
            else { cnt[2]++; printf("DU1 BADONE m=%d cv=%d bad=%d\n", m, cv, bad); }
        }
        printf("a: equal %lld MISMATCH %lld bad-in-one %lld bad-both %lld limit %lld lawfail %lld\n", cnt[0], cnt[1], cnt[2], cnt[3], cnt[5], lawfail);
    } else if (mode == 'o') {
        /* digit list ell + tail Z; k = 2 (N=1, Ytilde = 1Y) or k = 3a+1 (N = 2^(a-1)); SKIP prediction vs TM */
        for (long t = 0; t < nt; t++) {
            dig d[60]; int nd = 1 + rr(25); rdigs(d, nd, 4);
            word Z; int zk = rr(4); if (zk == 0) Z.n = 0; else rword(&Z, 1 + rr(15));
            int relax = 1;
            word Yt; if (!enc(d, nd, &Z, &Yt)) continue;
            int k; ull N; word Y;
            if (rr(3) == 0) { k = 2; N = 1; if (wc(&Yt, 0) != 1) continue; wsuffix(&Y, &Yt, 1); }
            else { int a = 1 + rr(6); k = 3 * a + 1; N = 1ULL << (a - 1); Y = Yt; }
            dig d2[60]; memcpy(d2, d, sizeof d);
            relaxused = 0; int ok = odo(d2, nd, &Z, N, relax);
            /* expected output word */
            word E; int encok = 0;
            if (ok) encok = enc(d2, nd, &Z, &E);
            if (ok && !encok) { cnt[9]++; continue; }
            int b = rr(10), z = (rr(4) == 0) ? -1 : 1 + rr(6); randG();
            int p0; lay(z, b, k, &Y, &p0);
            int tv = run_call(p0, &tw, 1);
            if (tv == -2) { cnt[5]++; continue; }
            int dirty = (tv < 0) || ev[1] || ev[4] || nA1;
            int expv = b + (k == 2 ? 4 : k + 3);
            if (ok) {
                if (dirty) { cnt[2]++; if (cnt[2] < 6) printf("CEX o k=%d nd=%d\n", k, nd); }
                else if (tv != expv || !weq(&tw, &E)) { cnt[1]++; if (cnt[1] < 6) printf("MISMATCH o k=%d tv=%d exp=%d\n", k, tv, expv); }
                else { cnt[0]++; if (relaxused) cnt[10]++; }
            } else { if (dirty) cnt[3]++; else cnt[4]++; }
        }
        printf("o: relaxation-used-and-equal %lld\n", cnt[10]);
        printf("o: equal %lld MISMATCH %lld CEX(odo ok, TM dirty) %lld wall&dirty %lld wall&clean(conservative) %lld limit %lld encfail %lld\n",
               cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5], cnt[9]);
    } else if (mode == 'f') {
        for (long t = 0; t < nt; t++) {
            dig d[60]; int nd = 1 + rr(25); rdigs(d, nd, 4);
            word Z; if (rr(3) == 0) Z.n = 0; else rword(&Z, 1 + rr(15));
            word Yt; if (!enc(d, nd, &Z, &Yt)) continue;
            int k, a = 0; word Y;
            if (rr(2)) { k = 2; if (wc(&Yt, 0) != 1) continue; wsuffix(&Y, &Yt, 1); } else { a = 1 + rr(4); k = 3 * a + 1; Y = Yt; }
            int f = 3 + rr(16); int S = f / 3; int s = 1 + rr(S);
            ull N = (k == 2) ? (1ULL << (s - 1)) : ((1ULL << (a - 1)) * ((1ULL << s) - 1));
            dig d2[60]; memcpy(d2, d, sizeof d);
            int ok = odo(d2, nd, &Z, N, 1); word E; if (ok && !enc(d2, nd, &Z, &E)) { cnt[9]++; continue; }
            int kp = (k == 2) ? 3 * s + 1 : k + 3 * s;
            /* layout: Lam = G (ends in 1) then 0^f, base 0 */
            randG(); int p0; lay(f, 0, k, &Y, &p0);
            int target = p0 - 3 * s;   /* marker position after s frame steps: L = Lam 0^(f-3s) */
            int lamend = p0 - f;
            int got = 0, dirty = 0; memset(ev, 0, sizeof ev);
            for (;;) {
                int r = next_a0(); if (r <= 0) { dirty = 2; break; }
                int y = hd; int c = evcls(y);
                if (y == target) { int allz = 1; for (int i = lamend; i < y; i++) if (tp[i]) { allz = 0; break; } if (allz) { got = 1; break; } }
                if (c == 1 || c == 4 || nA1) { dirty = 1; break; }
                if (y < target) { dirty = 3; break; }
            }
            if (dirty == 2) { cnt[5]++; continue; }
            if (ok) {
                if (dirty || !got) { cnt[2]++; if (cnt[2] < 6) printf("CEX f k=%d f=%d s=%d dirty=%d\n", k, f, s, dirty); continue; }
                /* R must be 0 1^kp 0 E */
                word Rw; readR(hd + 2, &Rw); word P; P.n = 0; wpush(&P, 0); for (int i = 0; i < kp; i++) wpush(&P, 1); wpush(&P, 0); for (int i = 0; i < E.n; i++) wpush(&P, E.c[i]);
                if (!weq(&Rw, &P) || !gintact(-1)) { cnt[1]++; if (cnt[1] < 6) printf("MISMATCH f k=%d f=%d s=%d\n", k, f, s); } else cnt[0]++;
            } else { if (dirty) cnt[3]++; else cnt[4]++; }
        }
        printf("f: equal %lld MISMATCH %lld CEX %lld wall&dirty %lld wall&clean %lld limit %lld\n", cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5]);
    } else if (mode == 'w') {
        for (long t = 0; t < nt; t++) {
            int m = 1 + rr(5), b = 1 + rr(12); rinput(&X, 1);
            int z = (rr(4) == 0) ? -1 : 1 + rr(6); randG();
            word Z = X; int bad = 0; long long T = 1LL << m;
            for (long long i = 0; i < T; i++) { calls = 0; wovf = 0; int r = Aop(&Z); if (r < 0) { bad = r; break; } }
            if (bad == -2) { cnt[5]++; continue; }
            int p0; lay(z, b, 3 * m, &X, &p0);
            int tv = run_call(p0, &tw, 1);
            if (tv == -2) { cnt[5]++; continue; }
            if (bad) { cnt[3]++; continue; }
            int okrb = (ev[4] == 1 && ev[1] == 0 && lastface == b + 3);
            int good = (tv == b + 3 * m + 3) && weq(&tw, &Z) && okrb && nA1 > 0;
            if (b == 1) { if (good) cnt[6]++; else cnt[7]++; continue; }
            if (good) cnt[0]++; else { cnt[1]++; if (cnt[1] < 6) printf("DW3 FAIL m=%d b=%d tv=%d RB=%lld RA=%lld\n", m, b, tv, ev[4], ev[1]); }
        }
        printf("w: b>=2 ok %lld FAIL %lld | b=1 ok %lld fail %lld | calc BAD %lld limit %lld\n", cnt[0], cnt[1], cnt[6], cnt[7], cnt[3], cnt[5]);
    } else if (mode == 't') {
        /* DU-4: root-like call Phi^0(3m+1, Z) on G 0^z (z >= 3 frame or blank) with Z = D3 list (r digits) + blank;
         * first BAD tick x by the odometer: carry out of the list (borrow events excluded by choosing a list whose
         * last digit never borrows before the carry: we just compute the first event of either kind). */
        for (long t = 0; t < nt; t++) {
            int m = 3 + rr(5); int r = 1 + rr(4); dig d[8];
            for (int i = 0; i < r; i++) { d[i].t = 3; d[i].s = rr(4); d[i].p = 3; }
            word Zb; Zb.n = 0; wpush(&Zb, 1);   /* tail Z = "1": a borrow from it is clean, a carry into it is an RA */
            word Z; enc(d, r, &Zb, &Z);
            /* tick by tick: find the first tick x whose action is BAD (borrow of last digit, or carry out) */
            long long T = 1LL << (m - 1); long long x = 0; int kind = 0; dig dd[8]; memcpy(dd, d, sizeof d);
            for (long long i = 1; i <= T; i++) {
                /* one tick */
                int j = 0;
                for (;;) {
                    if (j == r) { kind = 2; break; }           /* carry out of the list */
                    dd[j].s = (dd[j].s + 1) & 3; if (dd[j].s != 0) break; j++;
                }
                if (kind) { x = i; break; }
            }
            if (!kind) continue;
            int pred = (kind == 1) ? 0 : ((x % 2 == 0) ? 3 : (x % 4 == 3 ? 1 : 2));   /* 0 EXT, 1 CUT f=3, 2 CUT f>=6, 3 D'1 */
            int z = (rr(3) == 0) ? -1 : 3 * (1 + rr(3)); randG();
            int p0; lay(z, 0, 3 * m + 1, &Z, &p0);
            memset(ev, 0, sizeof ev); int obs = -1;
            for (;;) {
                int rr2 = next_a0(); if (rr2 <= 0) break;
                int y = hd; int c = evcls(y);
                if (c == 1) {
                    /* classify the RA: L top */
                    if (tp[y - 1] == 1) { obs = 0; break; }  /* EXT shape: L ends in 1 */
                    int q = y - 1; int blocks = 0;
                    while (tp[q] == 0 && tp[q - 1] == 1 && tp[q - 2] == 1 && tp[q - 3] == 1 && tp[q - 4] == 0) { q -= 4; blocks++; }
                    /* now tp[q] == 0 is the 0 below the last block (or top) */
                    int zr = 0; int q2 = q; while (q2 > 1 && tp[q2] == 0 && zr < 1000) { q2--; zr++; }
                    if (zr >= 2) obs = (zr == 3 || (zr == 4 && 0)) ? 1 : 2;
                    else { int e = 0; while (tp[q2 - e] == 1) e++; obs = (e >= 4) ? 3 : 9; }
                    if (zr >= 2 && zr != 3) { obs = (zr >= 6) ? 2 : 8; if (zr >= 900) obs = 7; }
                    break;
                }
            }
            if (obs == 7 && pred == 2) obs = 2;  /* root blank frame: CUT on the blank counts as f >= 6 */
            cnt[pred * 4 + 0]++;
            if (obs == pred) cnt[pred * 4 + 1]++; else { cnt[pred * 4 + 2]++; if (cnt[pred * 4 + 2] < 6) printf("DU4 pred=%d obs=%d m=%d r=%d x=%lld z=%d\n", pred, obs, m, r, x, z); }
        }
        printf("t: EXT %lld/%lld  CUT3 %lld/%lld  CUT>=6 %lld/%lld  D'1 %lld/%lld (pred count / agree)\n",
               cnt[0], cnt[1], cnt[4], cnt[5], cnt[8], cnt[9], cnt[12], cnt[13]);
        printf("t: disagreements EXT %lld CUT3 %lld CUT6 %lld D1 %lld\n", cnt[2], cnt[6], cnt[10], cnt[14]);
    } else if (mode == 'y') {
        /* DY-1: Gam = H 1^c 0^f (1110)^sig, call Phi^0(3m, Y); owner Q's return test is H 1^j.  pred (c+1, W_out)
         * DY-2: Gam = G 0^z 1^e 0 (1110)^sig; owner return test G 0^z 1^j; pred (e, 1010 (1110)^sig 0 U)
         * DY-R: Gam blank (1110)^sig: next blank-L event | 0 11 0 tl(R_sig)  (checked as "root" return: value 2 at L blank)
         * DY-3: D3.0b / D3.1b words: A on them = Delta transitions (calculus) and then TM via Phi^b(4, .) */
        for (long t = 0; t < nt; t++) {
            int kindy = rr(3);
            int m = 1 + rr(4), sig = rr(4); word Y; rinput(&Y, 1);
            /* U */
            word U; U.n = 0;
            if (m == 1) { wpush(&U, 1); wpush(&U, 1); wpush(&U, 0); for (int i = 1; i < Y.n; i++) wpush(&U, Y.c[i]); }
            else { word V = Y; int bad = 0; long long T = 1LL << (m - 2); for (long long i = 0; i < T; i++) { calls = 0; wovf = 0; if (Aop(&V) < 0) { bad = 1; break; } } if (bad) { cnt[10]++; continue; }
                for (int i = 0; i < 3 * m - 2; i++) wpush(&U, 1); wpush(&U, 0); for (int i = 0; i < V.n; i++) wpush(&U, V.c[i]); }
            word Rs; Rs.n = 0; for (int i = 0; i < sig; i++) { wpush(&Rs, 1); wpush(&Rs, 1); wpush(&Rs, 1); wpush(&Rs, 0); }
            wpush(&Rs, 1); wpush(&Rs, 1); wpush(&Rs, 1); wpush(&Rs, 0); wpush(&Rs, 0); for (int i = 0; i < U.n; i++) wpush(&Rs, U.c[i]);
            tclear(); tmark(100000 - 400); tmark(100000 + 30000);
            int pos = 100000 - 300, ownp0 = -1; randG();
            for (int i = 0; i < Gn; i++) tp[pos++] = Gc[i];
            int predv = -1; word predw; predw.n = 0; int c = 0, f = 0, e = 0;
            if (kindy == 0) {           /* DY-1 */
                c = 3 * (1 + rr(4)); f = 3 * (1 + rr(4)); int z = 1 + rr(5);
                pos += z; ownp0 = pos; for (int i = 0; i < c; i++) tp[pos++] = 1; pos += f;
                int K = (f - 3) / 3; predv = c + 1;
                if (K == 0) { wpush(&predw, 1); wpush(&predw, 0); for (int i = 1; i < Rs.n; i++) wpush(&predw, Rs.c[i]); }
                else { word V = Rs; int bad = 0; long long T = 1LL << (K - 1); for (long long i = 0; i < T; i++) { calls = 0; wovf = 0; if (Aop(&V) < 0) { bad = 1; break; } } if (bad) { cnt[10]++; continue; }
                    for (int i = 0; i < 3 * K; i++) wpush(&predw, 1); wpush(&predw, 0); for (int i = 0; i < V.n; i++) wpush(&predw, V.c[i]); }
            } else if (kindy == 1) {    /* DY-2 */
                e = 3 * (2 + rr(4)); int z = 1 + rr(5); dbgz = z;
                pos += z; ownp0 = pos; for (int i = 0; i < e; i++) tp[pos++] = 1; pos += 1;
                predv = e; wpush(&predw, 1); wpush(&predw, 0); wpush(&predw, 1); wpush(&predw, 0);
                for (int i = 0; i < sig; i++) { wpush(&predw, 1); wpush(&predw, 1); wpush(&predw, 1); wpush(&predw, 0); }
                wpush(&predw, 0); for (int i = 0; i < U.n; i++) wpush(&predw, U.c[i]);
            } else {                    /* DY-R: blank below */
                for (int i = 100000 - 400; i < pos; i++) tp[i] = 0; pos = 100000 - 300; ownp0 = pos;
                predv = 2; for (int i = 1; i < Rs.n; i++) wpush(&predw, Rs.c[i]);   /* the event | 0 11 0 tl R_sig : value "2", word tl R_sig */
            }
            for (int i = 0; i < sig; i++) { tp[pos++] = 1; tp[pos++] = 1; tp[pos++] = 1; tp[pos++] = 0; }
            hd = pos; pos += 2; tp[pos++] = 0; for (int i = 0; i < 3 * m; i++) tp[pos++] = 1; tp[pos++] = 0;
            for (int i = 0; i < Y.n; i++) tp[pos++] = Y.c[i];
            tmark(pos); st = 0; steps = 0; nA1 = 0; first_ev = 1; minhd = hd; memset(ev, 0, sizeof ev);
            int tv = -1; word tw2; if (getenv("FBDBG2") && kindy == 1) printf("TRIAL\n");
            for (;;) {
                int r = next_a0(); if (r <= 0) { tv = -2; break; }
                int y = hd;
                if (kindy == 2) { int blank = 1; for (int i = 50; i < y; i++) if (tp[i]) { blank = 0; break; }
                    if (blank && tp[y + 2] == 1) { int cl0 = evcls(y); if (cl0 >= 0) ev[cl0]++; continue; }
                    if (blank) { if (tp[y + 2] == 0 && tp[y + 3] == 1) { int k = 0; while (tp[y + 3 + k]) k++; tv = k; readR(y + 3 + k + 1, &tw2); } else tv = -3; break; } }
                else { int ok = (y >= ownp0); for (int i = ownp0; ok && i < y; i++) if (!tp[i]) ok = 0;
                    if (ok && tp[y + 2] == 1) { tv = y - ownp0 + 2; readR(y + 3, &tw2); break; } }
                int cl = evcls(y); if (cl >= 0) ev[cl]++;
                if (getenv("FBDBG2") && kindy == 1) printf("  ev y-own=%d cl=%d R0=%d\n", y - ownp0, cl, tp[y+2]);
                if (ev[1]) { tv = -4; break; }
            }
            if (tv == -2) { cnt[11]++; continue; }
            if (getenv("FBDBG") && kindy == 1 && tv != predv) { printf("Y="); for (int i = 0; i < Y.n; i++) printf("%d", Y.c[i]); printf(" G="); for (int i = 0; i < Gn; i++) printf("%d", Gc[i]); printf(" m=%d sig=%d e=%d z=%d\n", m, sig, e, dbgz); }
            int good = (tv == predv) && weq(&tw2, &predw) && ev[4] == 1 && ev[1] == 0;
            if (good) cnt[kindy * 2]++; else { cnt[kindy * 2 + 1]++; if (cnt[kindy * 2 + 1] < 6) printf("DY%d FAIL m=%d sig=%d c=%d f=%d e=%d tv=%d pred=%d RB=%lld\n", kindy, m, sig, c, f, e, tv, predv, ev[4]); }
        }
        /* DY-3 (calculus vs DQ-D/DW-G formula) and its TM check through Phi^b(4, Z) = (b+7, A(Z)) */
        long long d3ok = 0, d3bad = 0;
        for (long t = 0; t < nt; t++) {
            int u = 4 + 3 * rr(4); int follower = rr(2);   /* 0: D_u.0, 1: D3.3 */
            dig d[30]; int nd = 1 + rr(12); rdigs(d, nd, 4); word Zb; Zb.n = 0; word rest; if (!enc(d, nd, &Zb, &rest)) continue;
            /* enc(follower . r') */
            word fr; fr.n = 0;
            if (follower == 0) { wpush(&fr, 1); wpush(&fr, 0); for (int i = 0; i < u; i++) wpush(&fr, 1); wpush(&fr, 0); for (int i = 0; i < rest.n; i++) wpush(&fr, rest.c[i]); }
            else { wpush(&fr, 1); wpush(&fr, 0); wpush(&fr, 1); wpush(&fr, 1); wpush(&fr, 0); for (int i = 1; i < rest.n; i++) wpush(&fr, rest.c[i]); }
            /* D3.1b . fr = 1010 tl(fr) */
            word Zw; Zw.n = 0; wpush(&Zw, 1); wpush(&Zw, 0); wpush(&Zw, 1); wpush(&Zw, 0); for (int i = 1; i < fr.n; i++) wpush(&Zw, fr.c[i]);
            /* prediction */
            word P; P.n = 0; int bad = 0;
            if (follower == 0) { word V = rest; long long T = 1LL << ((u - 4) / 3); for (long long i = 0; i < T; i++) { calls = 0; if (Aop(&V) < 0) { bad = 1; break; } }
                for (int i = 0; i < u + 5; i++) wpush(&P, 1); wpush(&P, 0); for (int i = 0; i < V.n; i++) wpush(&P, V.c[i]); }
            else { word V = rest; calls = 0; if (Aop(&V) < 0) bad = 1; for (int i = 0; i < 6; i++) wpush(&P, 1); wpush(&P, 0); for (int i = 0; i < V.n; i++) wpush(&P, V.c[i]); }
            if (bad) continue;
            /* D3.0b . fr = 1110 tl(fr): A gives D3.1b . fr */
            word Z0; Z0.n = 0; wpush(&Z0, 1); wpush(&Z0, 1); wpush(&Z0, 1); wpush(&Z0, 0); for (int i = 1; i < fr.n; i++) wpush(&Z0, fr.c[i]);
            int b = rr(8), z = 1 + rr(5); randG(); int p0;
            lay(z, b, 4, &Z0, &p0); int tv = run_call(p0, &tw, 0);
            int g1 = (tv == b + 7) && weq(&tw, &Zw);
            lay(z, b, 4, &Zw, &p0); tv = run_call(p0, &tw, 0);
            int g2 = (tv == b + 7) && weq(&tw, &P);
            if (g1 && g2) d3ok++; else { d3bad++; if (d3bad < 6) printf("DY3 FAIL u=%d fol=%d g1=%d g2=%d\n", u, follower, g1, g2); }
        }
        printf("y: DY-1 ok %lld fail %lld | DY-2 ok %lld fail %lld | DY-R ok %lld fail %lld | calcBAD %lld limit %lld | DY-3 ok %lld fail %lld\n",
               cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5], cnt[10], cnt[11], d3ok, d3bad);
    }
    return 0;
}
