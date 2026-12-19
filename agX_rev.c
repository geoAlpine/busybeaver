/* agX_rev.c (reviewer X, 2026-12-19): independent checks of agents Q and V on candidate 3
 *   1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB
 * Written from scratch (agQ_dm.c / agV_ov.c are not used or included).  The macro map is my own transliteration of
 * the definitions trimB, splitLeadingFalse, incB_grow, addNatB, wTailInc, resolveP13Empty, resolveP13, resolveP4Top,
 * resolveOverflow, stepMacro, encLDataL, decLDataL, encRDataR, decRDataR, evalCfg in google-deepmind/cryptids
 * (Apache-2.0) commit b4d84c3, BusyBeaver/BB6/Accelerations/WordRunReduction/M_1RB1LC_0RC0RB_1LD0LA_1LEHHH_1LF0LA_1LA0LB.lean
 * (read only; nothing of theirs is built or run).  The real machine is simulated cell by cell.
 *
 * Bit lists are LSB first (index 0 = Lean list head).  Frame stacks: index 0 = Lean list head (top).
 * Build: gcc -O2 -o _build/agX_rev agX_rev.c
 * Modes: see main().  All runs: nice -n 19, one core each.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef unsigned char u8;
typedef unsigned long long u64;

/* ------------------------------------------------------------------ arena */
static u8 *AR; static size_t AP, ACAP;
static void *aal(size_t n) { n = (n + 15) & ~(size_t)15; if (AP + n > ACAP) { fprintf(stderr, "arena full\n"); exit(2); } void *p = AR + AP; AP += n; return p; }

/* ------------------------------------------------------------------ bit lists */
typedef struct { int n; const u8 *b; } BL;
static BL bl_alloc(int n, u8 **w) { u8 *p = aal(n + 1); memset(p, 0, n + 1); *w = p; BL r = { n, p }; return r; }
static BL bl_empty(void) { BL r = { 0, NULL }; return r; }
static BL bl_tail(BL z) { BL r = { z.n - 1, z.b + 1 }; return r; }
static BL bl_trim(BL z) { int n = z.n; while (n > 0 && !z.b[n - 1]) n--; BL r = { n, z.b }; return r; }
static BL bl_rep(int k, int bit, BL rest) {      /* replicate k bit ++ rest */
    u8 *w; BL r = bl_alloc(k + rest.n, &w); memset(w, bit, k); if (rest.n) memcpy(w + k, rest.b, rest.n); return r; }
static BL bl_cons(int bit, BL rest) { return bl_rep(1, bit, rest); }
static BL bl_incgrow(BL z) {                     /* incB_grow */
    u8 *w; BL r = bl_alloc(z.n + 1, &w); if (z.n) memcpy(w, z.b, z.n);
    int i = 0; while (i < z.n && w[i]) { w[i] = 0; i++; }
    if (i < z.n) { w[i] = 1; r.n = z.n; } else { w[z.n] = 1; r.n = z.n + 1; }
    return r; }
/* addNatB n w = (w + n) mod 2^|w|, with n = 2^e (minus1 = 0) or 2^e - 1 (minus1 = 1) */
static BL bl_addpow(BL wv, int e, int minus1) {
    u8 *w; BL r = bl_alloc(wv.n, &w); if (wv.n) memcpy(w, wv.b, wv.n);
    int carry = 0;
    for (int i = 0; i < wv.n; i++) {
        int nb = minus1 ? (i < e) : (i == e);
        int s = w[i] + nb + carry; w[i] = s & 1; carry = s >> 1;
        if (!carry && i >= e) break;
    }
    return r; }
static BL wTailInc(int e, int minus1, BL w) {     /* wTailInc (2^e or 2^e-1) w */
    if (w.n == 0) return w;
    BL t = bl_addpow(bl_tail(w), e, minus1);
    return bl_cons(w.b[0], t); }
typedef struct { int a; BL rest; } SPL;
static SPL splitLF(BL z) { SPL s; int i = 0; while (i < z.n && !z.b[i]) i++;
    if (i == z.n) { s.a = z.n; s.rest = bl_empty(); } else { s.a = i; s.rest.n = z.n - i - 1; s.rest.b = z.b + i + 1; } return s; }

typedef struct { BL x; BL w; } RES;
static RES mkres(BL x, BL w) { RES r = { x, w }; return r; }
static BL one(void) { u8 *w; BL r = bl_alloc(1, &w); w[0] = 1; return r; }

static RES P13Empty(int pad, int k, BL w) {
    int q = k / 2;
    if (k % 2 == 0) return mkres(one(), bl_rep(5 * q + pad, 0, bl_cons(1, w)));
    return mkres(one(), bl_cons(1, bl_rep(5 * q + 2 + pad, 0, bl_cons(1, w))));
}
static RES P13(int fuel, int pad, int k, BL z, BL w);
static RES P4(int fuel, int k4, BL z4, BL w4) {   /* resolveP4Top, = the p4 lambda with the decremented fuel */
    BL wn = wTailInc(k4 + 1, 0, w4);
    BL t = bl_trim(z4);
    if (t.n == 0) return P13Empty(1, k4 + 1, wn);
    int kp = k4 + 1, qp = kp / 2;
    BL ztt = bl_tail(t);
    if (!t.b[0]) {
        if (kp % 2 == 0) return mkres(bl_incgrow(ztt), bl_rep(5 * qp + 1, 0, bl_cons(1, wn)));
        return P13(fuel, 0, 0, ztt, bl_rep(5 * qp + 3, 0, bl_cons(1, wn)));
    } else {
        BL zi = bl_incgrow(ztt);
        if (kp % 2 == 0) return mkres(zi, bl_rep(5 * qp + 1, 1, bl_cons(0, wn)));
        BL wr = bl_rep(5 * qp + 3, 0, bl_cons(1, wn));
        SPL ps = splitLF(zi);
        BL wr2 = wTailInc(ps.a + 1, 1, wr);
        return P13(fuel, 0, ps.a + 1, ps.rest, wr2);
    }
}
static RES P13(int fuel, int pad, int k, BL z, BL w) {
    if (fuel == 0) return P13Empty(pad, k, w);
    BL zt = bl_trim(z);
    if (zt.n == 0) return P13Empty(pad, k, w);
    int b = zt.b[0]; BL rest = bl_tail(zt); int q = k / 2;
    if (k % 2 == 0) {
        BL wmid = bl_rep(5 * q + pad, 0, bl_cons(1, w));
        if (b) return P4(fuel - 1, 0, rest, wmid);
        BL z2 = bl_trim(rest);
        if (z2.n == 0) return mkres(one(), wmid);
        SPL ps = splitLF(z2);
        BL wnx = wTailInc(ps.a + 1, 1, wmid);
        return P4(fuel - 1, ps.a + 1, ps.rest, wnx);
    } else {
        BL wmid = bl_cons(1, bl_rep(5 * q + 2 + pad, 0, bl_cons(1, w)));
        if (b) return P13(fuel - 1, 1, 0, rest, wmid);
        BL z2 = bl_trim(rest);
        if (z2.n == 0) return mkres(one(), wmid);
        SPL ps = splitLF(z2);
        BL wnx = wTailInc(ps.a + 1, 1, wmid);
        return P13(fuel - 1, 1, ps.a + 1, ps.rest, wnx);
    }
}

/* ------------------------------------------------------------------ frame stacks and Sys */
enum { L0, L1, L01 }; enum { R0, R1, R5 };
typedef struct { int t; long d; } FR;
typedef struct { int n; const FR *f; } FS;          /* f[0] = top */
enum { MB0, MCL, MFL, MHALTED };
typedef struct { int mode; FS L, R; } SYS;
static FS fs_empty(void) { FS r = { 0, NULL }; return r; }
static FS fs_drop(FS s, int k) { FS r = { s.n - k, s.f + k }; return r; }
static FS fs_push(FS s, int t, long d) { FR *f = aal(sizeof(FR) * (s.n + 1)); f[0].t = t; f[0].d = d; if (s.n) memcpy(f + 1, s.f, sizeof(FR) * s.n); FS r = { s.n + 1, f }; return r; }
static FS pushRun(int t, long k, FS xs) {
    if (xs.n == 0) return fs_push(xs, t, k);
    if (xs.f[0].t == t) { FS r = fs_push(fs_drop(xs, 1), t, xs.f[0].d + k + 1); return r; }
    return fs_push(xs, t, k); }
static FS encL(BL z) { FS r = fs_empty(); for (int i = z.n - 1; i >= 0; i--) { if (!z.b[i]) { if (r.n) r = fs_push(r, L0, 0); } else r = pushRun(L1, 0, r); } return r; }
static FS encR(BL w) { FS r = fs_empty(); for (int i = w.n - 1; i >= 0; i--) r = pushRun(w.b[i] ? R1 : R0, 0, r); return r; }
static BL decL(FS L) { long n = 0; for (int i = 0; i < L.n; i++) n += L.f[i].t == L0 ? 1 : L.f[i].t == L1 ? L.f[i].d + 1 : 0;
    u8 *w; BL r = bl_alloc((int)n, &w); long p = 0;
    for (int i = 0; i < L.n; i++) { if (L.f[i].t == L0) w[p++] = 0; else if (L.f[i].t == L1) for (long j = 0; j <= L.f[i].d; j++) w[p++] = 1; }
    return r; }
static BL decR(FS R) { long n = 0; for (int i = 0; i < R.n; i++) if (R.f[i].t != R5) n += R.f[i].d + 1;
    u8 *w; BL r = bl_alloc((int)n, &w); long p = 0;
    for (int i = 0; i < R.n; i++) if (R.f[i].t != R5) for (long j = 0; j <= R.f[i].d; j++) w[p++] = R.f[i].t == R1;
    return r; }
static SYS mksys(int m, FS L, FS R) { SYS s = { m, L, R }; return s; }

static SYS resolveOverflow(BL z, int w0, int N) {
    BL zt = bl_trim(z); SPL ps = splitLF(zt); int a = ps.a; BL zr = ps.rest;
    FS l1 = fs_push(fs_empty(), L1, 0);
    if (w0) {
        if (a + 1 == N) {
            BL w2;
            if (N % 2 == 1) { int q = N / 2; w2 = bl_rep(5 * q + 1, 0, bl_rep(2 * q + 2, 1, bl_cons(0, bl_empty()))); }
            else { int q = N / 2 - 1; w2 = bl_cons(1, bl_rep(5 * q + 3, 0, bl_rep(2 * q + 3, 1, bl_cons(0, bl_empty())))); }
            return mksys(MB0, l1, encR(bl_cons(0, w2)));
        }
        BL wn = wTailInc(a + 1, 1, bl_rep(N, 0, bl_empty()));
        RES r = P13(zr.n + 1, 0, a + 1, zr, wn);
        return mksys(MB0, encL(r.x), encR(bl_cons(0, r.w)));
    } else {
        if (a + 1 == N) {
            int q = N / 2;
            if (N % 2 == 0) {
                BL wh = bl_rep(5 * q + 1, 0, bl_cons(1, bl_cons(0, bl_rep(2 * q, 1, bl_empty()))));
                return mksys(MCL, fs_push(fs_empty(), L01, 0), encR(wh));
            }
            BL w2 = bl_cons(1, bl_cons(1, bl_rep(5 * q + 2, 0, bl_cons(1, bl_cons(0, bl_rep(2 * q + 1, 1, bl_empty()))))));
            return mksys(MB0, l1, encR(bl_cons(0, w2)));
        }
        RES r;
        if (a >= 1) r = P4(zr.n + 1, a, zr, wTailInc(a, 1, bl_cons(1, bl_rep(N, 0, bl_empty()))));
        else r = P4(zr.n + 1, 0, zr, bl_cons(1, bl_rep(N, 0, bl_empty())));
        return mksys(MB0, encL(r.x), encR(bl_cons(0, r.w)));
    }
}
static int remB_pos(BL w) { for (int i = 0; i < w.n; i++) if (!w.b[i]) return 1; return 0; }
/* addNatB rem (replicate a false): rem = remB(w_hi) given as the complement of w_hi */
static int g_lastov;   /* set to 1 when stepMacro used resolveOverflow */
static int stepMacro(SYS s, SYS *out) {      /* 0 = none */
    g_lastov = 0;
    if (s.mode == MB0) {
        if (s.R.n && s.R.f[0].t == R5) {
            FS L = s.L; for (long i = 0; i <= s.R.f[0].d; i++) L = fs_push(L, L0, 0);
            *out = mksys(MB0, L, fs_drop(s.R, 1)); return 1; }
        BL d = decR(s.R);
        if (d.n < 2 || d.b[0]) return 0;
        int w0 = d.b[1]; BL whi = { d.n - 2, d.b + 2 };
        if (remB_pos(whi)) {
            int a = 0; while (a < s.L.n && s.L.f[a].t == L0) a++;
            if (a >= 1) {
                /* steps = 2^a - 1 <= rem ?  rem = 2^|whi| - 1 - valB whi */
                /* compare: steps <= rem  <=>  valB whi + 2^a <= 2^|whi|  */
                int le;
                if (a > whi.n) le = 0;
                else { /* valB whi + 2^a <= 2^n  <=> whi >> a  < 2^(n-a) - 1, or (== and low part 0)... do exact add */
                    BL t = bl_addpow(whi, a, 0); /* (whi + 2^a) mod 2^n ; overflowed iff result < whi or carry out */
                    /* compute carry out: adding 2^a to whi overflows iff bits a..n-1 of whi are all 1 */
                    int allone = 1; for (int i = a; i < whi.n; i++) if (!whi.b[i]) { allone = 0; break; }
                    int lowzero = 1; for (int i = 0; i < a && i < whi.n; i++) if (whi.b[i]) { lowzero = 0; break; }
                    /* whi + 2^a <= 2^n  <=> not overflow, or overflow with result exactly 0 (low bits zero) */
                    le = !allone || lowzero; (void)t;
                }
                if (le) {
                    BL nw = bl_addpow(whi, a, 1);
                    *out = mksys(MB0, pushRun(L1, a - 1, fs_drop(s.L, a)), encR(bl_cons(0, bl_cons(w0, nw))));
                } else {
                    BL z = decL(s.L);
                    /* rem = complement of whi as a number; addNatB rem (replicate a false) = rem mod 2^a */
                    u8 *w; BL zn = bl_alloc(z.n > a ? z.n : a, &w);
                    for (int i = 0; i < a; i++) w[i] = i < whi.n ? !whi.b[i] : 0;
                    /* rem has |whi| bits; if rem >= 2^a the addNatB truncates: keep low a bits (Lean semantics) */
                    for (int i = a; i < z.n; i++) w[i] = z.b[i];
                    zn.n = z.n > a ? z.n : a;
                    *out = mksys(MB0, encL(zn), encR(bl_cons(0, bl_cons(w0, bl_rep(whi.n, 1, bl_empty())))));
                }
            } else {
                BL inc = bl_addpow(whi, 0, 0);   /* incB */
                *out = mksys(MCL, s.L, encR(bl_cons(0, bl_cons(w0, inc))));
            }
            return 1;
        }
        g_lastov = 1;
        *out = resolveOverflow(decL(s.L), w0, whi.n + 1); return 1;
    }
    if (s.mode == MCL) {
        if (s.L.n == 0) { *out = mksys(MB0, fs_push(fs_empty(), L1, 0), s.R); return 1; }
        FR t = s.L.f[0];
        if (t.t == L01) return 0;
        if (t.t == L1 && t.d == 0) { *out = mksys(MFL, fs_push(fs_drop(s.L, 1), L01, 0), s.R); return 1; }
        if (t.t == L1) { *out = mksys(MCL, fs_drop(s.L, 1), pushRun(R5, t.d, s.R)); return 1; }
        *out = mksys(MB0, pushRun(L1, 0, fs_drop(s.L, 1)), s.R); return 1;
    }
    if (s.mode == MFL) {
        if (s.L.n && s.L.f[0].t == L01 && s.L.f[0].d == 0) { *out = mksys(MCL, fs_drop(s.L, 1), pushRun(R5, 0, s.R)); return 1; }
        return 0;
    }
    return 0;
}

/* ------------------------------------------------------------------ the real machine */
/* states A..F = 0..5; tr[q][s] = (write, dir(+1 R / -1 L), next) ; next -1 = halt */
static const int TW[6][2] = { {1,1},{0,0},{1,0},{1,-1},{1,0},{1,0} };
static const int TD[6][2] = { {1,-1},{1,1},{-1,-1},{-1,0},{-1,-1},{-1,-1} };
static const int TN[6][2] = { {1,2},{2,1},{3,0},{4,-1},{5,0},{0,1} };
typedef struct { u8 *t; long size, h, lo, hi; int q; } TM;   /* lo..hi: cells ever touched / written */
static void tm_init(TM *m, long size) { m->t = calloc(size, 1); m->size = size; m->h = size / 2; m->lo = m->hi = m->h; m->q = 0; }
static void tm_free(TM *m) { free(m->t); }
/* run up to maxsteps; returns steps done; sets *halted.  stopfn (if any) is called after each step with state */
static int tm_step(TM *m) {   /* 1 = ok, 0 = halted (transition undefined), -1 = off tape */
    int s = m->t[m->h], q = m->q;
    if (TN[q][s] < 0) return 0;
    m->t[m->h] = TW[q][s]; m->h += TD[q][s]; m->q = TN[q][s];
    if (m->h < 1 || m->h >= m->size - 1) return -1;
    if (m->h < m->lo) m->lo = m->h; if (m->h > m->hi) m->hi = m->h;
    return 1; }

/* evalCfg as (state, left list nearest first, right list from head) ; head cell = right[0] for B0, = left[0] for CL/FL */
typedef struct { int q; int nl, nr; u8 *l, *r; } CFG;   /* cell[h - 1 - i] = l[i], cell[h + i] = r[i] */
static int encHalfL(FS L, u8 *out) { int p = 0;
    for (int i = 0; i < L.n; i++) { long reps = L.f[i].t == L1 ? L.f[i].d + 1 : 1;
        static const u8 w0[5] = {0,0,0,0,0}, w1[5] = {0,0,0,0,1}, w01[2] = {0,1};
        const u8 *wd = L.f[i].t == L0 ? w0 : L.f[i].t == L1 ? w1 : w01; int wl = L.f[i].t == L01 ? 2 : 5;
        for (long j = 0; j < reps; j++) for (int c = 0; c < wl; c++) out[p++] = wd[c]; }
    return p; }
static int encHalfR(FS R, u8 *out) { int p = 0;
    for (int i = 0; i < R.n; i++) { static const u8 r0[2] = {0,1}, r1[2] = {1,1}, r5[5] = {1,1,1,1,1};
        const u8 *wd = R.f[i].t == R0 ? r0 : R.f[i].t == R1 ? r1 : r5; int wl = R.f[i].t == R5 ? 5 : 2;
        for (long j = 0; j <= R.f[i].d; j++) for (int c = 0; c < wl; c++) out[p++] = wd[c]; }
    out[p++] = 1; return p; }
static long halfLenL(FS L) { long p = 0; for (int i = 0; i < L.n; i++) p += (L.f[i].t == L1 ? L.f[i].d + 1 : 1) * (L.f[i].t == L01 ? 2 : 5); return p; }
static long halfLenR(FS R) { long p = 1; for (int i = 0; i < R.n; i++) p += (R.f[i].d + 1) * (R.f[i].t == R5 ? 5 : 2); return p; }
static CFG evalCfg(SYS s) {
    CFG c; long nl = halfLenL(s.L) + 4, nr = halfLenR(s.R) + 8;
    u8 *eL = aal(nl + 8), *eR = aal(nr + 8); int pl = encHalfL(s.L, eL), pr = encHalfR(s.R, eR);
    c.l = aal(nl + 8); c.r = aal(nr + 8);
    if (s.mode == MB0) { c.q = 1; c.l[0] = 0; memcpy(c.l + 1, eL, pl); c.nl = pl + 1; memcpy(c.r, eR, pr); c.nr = pr; }
    else { /* head on left.head */
        c.q = s.mode == MCL ? 2 : 5;
        const u8 *pre = s.mode == MCL ? (const u8 *)"\1" : (const u8 *)"\1\1\1\1"; int np = s.mode == MCL ? 1 : 4;
        /* head cell = eL[0] (or 0 if empty), left = eL[1..], right = pre ++ eR */
        c.r[0] = pl ? eL[0] : 0; memcpy(c.r + 1, pre, np); memcpy(c.r + 1 + np, eR, pr); c.nr = 1 + np + pr;
        if (pl > 1) memcpy(c.l, eL + 1, pl - 1); c.nl = pl > 1 ? pl - 1 : 0;
    }
    return c; }
static void tm_load(TM *m, CFG c) {
    memset(m->t, 0, m->size); m->h = m->size / 2; m->q = c.q;
    for (int i = 0; i < c.nl; i++) m->t[m->h - 1 - i] = c.l[i];
    for (int i = 0; i < c.nr; i++) m->t[m->h + i] = c.r[i];
    m->lo = m->h - c.nl - 1; m->hi = m->h + c.nr + 1; }
static int tm_match(TM *m, CFG c) {
    if (m->q != c.q) return 0;
    if (m->t[m->h] != c.r[0]) return 0;
    long a = m->h - c.nl, b = m->h + c.nr - 1;
    long lo = m->lo < a ? m->lo : a, hi = m->hi > b ? m->hi : b;
    for (long x = lo; x <= hi; x++) {
        u8 e = 0;
        if (x < m->h) { long i = m->h - 1 - x; if (i < c.nl) e = c.l[i]; }
        else { long i = x - m->h; if (i < c.nr) e = c.r[i]; }
        if (m->t[x] != e) return 0; }
    return 1; }

/* ------------------------------------------------------------------ helpers */
static u64 rng = 88172645463325252ULL;
static u64 xr(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static BL bl_from_u64(u64 v, int n) { u8 *w; BL r = bl_alloc(n, &w); for (int i = 0; i < n; i++) w[i] = (v >> i) & 1; return r; }
static u64 val64(BL z) { u64 v = 0; for (int i = z.n - 1; i >= 0; i--) v = v * 2 + z.b[i]; return v; }
static int bl_eq(BL a, BL b) { a = bl_trim(a); b = bl_trim(b); if (a.n != b.n) return 0; return a.n == 0 || !memcmp(a.b, b.b, a.n); }

/* my own automaton from the Lean definitions (for V1).  returns k (bits consumed incl. the extra bit) or -1 = exhausted,
 * -2 = the w0 = 0, a+1 = N halting branch. */
static int automaton(BL z, int w0, int N) {
    BL t = bl_trim(z); int n = t.n; int i = 0;
    while (i < n && !t.b[i]) i++;
    int a = i; i++;            /* consumed 0^a 1 */
    if (a + 1 == N && !w0 && N % 2 == 0) return -2;
    enum { E, O, P, STOP } st;
    if (!w0) st = (a % 2) ? STOP : P; else st = (a % 2) ? E : O;
    while (1) {
        if (st == STOP) { if (i < n) return i + 1; return -1; }
        if (i >= n) return -1;
        if (st == E) {
            if (t.b[i]) { i++; st = P; continue; }
            int r = 0; while (i < n && !t.b[i]) { r++; i++; } if (i >= n) return -1; i++;
            st = (r % 2) ? STOP : P;
        } else if (st == O) {
            if (t.b[i]) { i++; st = E; continue; }
            int r = 0; while (i < n && !t.b[i]) { r++; i++; } if (i >= n) return -1; i++;
            st = (r % 2) ? O : E;
        } else { /* P */
            if (!t.b[i]) { i++; st = E; continue; }
            int j = 0; while (i < n && t.b[i]) { j++; i++; } if (i >= n) return -1; i++;
            st = (j % 2) ? O : E;
        }
    }
}

int main(int argc, char **argv) {
    ACAP = (size_t)1 << 30; AR = malloc(ACAP);
    if (argc < 2) { fprintf(stderr, "modes: ovreal N1 N2 | cons K S NMAX | v123 N1 N2 | wlong K T | v5 K N | home T NMAX | trail S\n"); return 1; }
    const char *mode = argv[1];

    if (!strcmp(mode, "ovreal")) {
        /* T1: every overflow input (z, w0, N), N1 <= N <= N2: the real machine from evalCfg(B0, z, w=w0::1^(N-1)) must reach
         * evalCfg(resolveOverflow) (or, on the halting branch, reach it and then halt within 32 steps). */
        int N1 = atoi(argv[2]), N2 = atoi(argv[3]); long maxsteps = argc > 4 ? atol(argv[4]) : 200000000L;
        TM m; tm_init(&m, 1 << 22);
        for (int N = N1; N <= N2; N++) for (int w0 = 0; w0 < 2; w0++) {
            long cnt = 0, bad = 0, halts = 0, maxst = 0;
            for (u64 zv = 1; zv < (1ULL << N); zv++) {
                AP = 0;
                BL z = bl_trim(bl_from_u64(zv, N));
                SYS s = mksys(MB0, encL(z), encR(bl_cons(0, bl_cons(w0, bl_rep(N - 1, 1, bl_empty())))));
                SYS o; if (!stepMacro(s, &o) || !g_lastov) { printf("BUG not overflow\n"); return 1; }
                CFG c0 = evalCfg(s), c1 = evalCfg(o);
                tm_load(&m, c0);
                long st = 0; int ok = 0, hl = 0;
                while (st < maxsteps) {
                    int r = tm_step(&m); if (r == -1) { printf("off tape\n"); return 1; }
                    if (r == 0) { hl = 1; break; }
                    st++;
                    if (!ok && tm_match(&m, c1)) { ok = 1; if (o.mode != MCL || o.L.n == 0 || o.L.f[0].t != L01) break; }
                    if (ok && st > 0) { /* halting branch: count steps to halt */ }
                }
                int predhalt = (o.mode == MCL && o.L.n && o.L.f[0].t == L01);
                cnt++; if (st > maxst) maxst = st;
                if (predhalt) { halts++; if (!(ok && hl)) { bad++; if (bad < 5) printf("  MISMATCH halt-branch N=%d w0=%d z=%llu ok=%d hl=%d\n", N, w0, zv, ok, hl); } }
                else if (!ok || hl) { bad++; if (bad < 5) printf("  MISMATCH N=%d w0=%d z=%llu ok=%d hl=%d st=%ld\n", N, w0, zv, ok, hl, st); }
            }
            printf("ovreal N=%d w0=%d inputs=%ld halting-branch=%ld mismatches=%ld max-steps=%ld\n", N, w0, cnt, halts, bad, maxst);
            fflush(stdout);
        }
        return 0;
    }

    if (!strcmp(mode, "cons")) {
        /* T2 (Q1, Q2): K random valid B0 states (non-R5), NMAX >= N; run stepMacro S macro steps; at every B0 non-R5 state
         * c = valB X - valB w_hi must equal the value at the last overflow output; at each overflow check
         * halting-branch <=> (c = 1, w0 = 0, N even), and none only right after the halting branch.
         * REAL=1: also run the real machine between macro states and compare tapes (needs small N). */
        int K = atoi(argv[2]), S = atoi(argv[3]), NMAX = atoi(argv[4]); int REAL = getenv("REAL") ? atoi(getenv("REAL")) : 0;
        TM m; if (REAL) tm_init(&m, 1 << 24);
        long nov = 0, bad = 0, nhalt = 0, nb0 = 0, realcmp = 0; int maxN = 0;
        for (int it = 0; it < K; it++) {
            AP = 0;
            int N = 2 + xr() % (NMAX - 1);
            int w0 = xr() & 1;
            /* w_hi random of N-1 bits, z random with valB z + remB w_hi < 2^N */
            u64 mask = (N - 1 >= 64) ? ~0ULL : ((1ULL << (N - 1)) - 1);
            u64 wh = xr() & mask; u64 rem = mask - wh;
            u64 lim = (1ULL << N) - rem;     /* z < lim */
            if (lim <= 1) continue;
            u64 zv = 1 + xr() % (lim - 1);
            SYS s = mksys(MB0, encL(bl_trim(bl_from_u64(zv, N))), encR(bl_cons(0, bl_cons(w0, bl_from_u64(wh, N - 1)))));
            __int128 c = (__int128)zv - (__int128)wh; int haveC = 1;
            int prevhaltbranch = 0;
            if (REAL) tm_load(&m, evalCfg(s));
            for (int t = 0; t < S; t++) {
                SYS o; int r = stepMacro(s, &o);
                if (!r) { if (!prevhaltbranch) { bad++; printf("  none without halting branch it=%d t=%d\n", it, t); } else nhalt++; break; }
                if (prevhaltbranch) { bad++; printf("  halting branch did not give none\n"); }
                if (g_lastov) {
                    BL d = decR(s.R); int ww0 = d.b[1]; int NN = d.n - 1;
                    BL z = decL(s.L);
                    if (NN > maxN) maxN = NN;
                    int hb = (o.mode == MCL && o.L.n && o.L.f[0].t == L01);
                    if (NN <= 120) {
                        __int128 zz = 0; for (int i = z.n - 1; i >= 0; i--) zz = zz * 2 + z.b[i];
                        __int128 cc = zz - (((__int128)1 << (NN - 1)) - 1);
                        if (haveC && cc != c) { bad++; printf("  c at overflow %lld != %lld\n", (long long)cc, (long long)c); }
                        int pred = (cc == 1 && !ww0 && NN % 2 == 0);
                        if (pred != hb) { bad++; printf("  halt-branch mismatch\n"); }
                        /* ValidState: z < 2^N */
                        if (z.n > NN) { bad++; printf("  z >= 2^N at overflow\n"); }
                    }
                    nov++; prevhaltbranch = hb; haveC = 0;
                    if (o.mode == MB0) {
                        BL dd = decR(o.R); int N2 = dd.n - 1;
                        if (N2 <= 120) { BL x = decL(o.L); BL wh2 = { dd.n - 2, dd.b + 2 };
                            __int128 xx = 0, ww = 0; for (int i = x.n - 1; i >= 0; i--) xx = xx * 2 + x.b[i];
                            for (int i = wh2.n - 1; i >= 0; i--) ww = ww * 2 + wh2.b[i];
                            c = xx - ww; haveC = 1; }
                    }
                } else if (o.mode == MB0 && !(o.R.n && o.R.f[0].t == R5)) {
                    BL dd = decR(o.R); int N2 = dd.n - 1;
                    if (N2 <= 120 && haveC) { BL x = decL(o.L); BL wh2 = { dd.n - 2, dd.b + 2 };
                        __int128 xx = 0, ww = 0; for (int i = x.n - 1; i >= 0; i--) xx = xx * 2 + x.b[i];
                        for (int i = wh2.n - 1; i >= 0; i--) ww = ww * 2 + wh2.b[i];
                        nb0++; if (xx - ww != c) { bad++; if (bad < 10) printf("  c changed it=%d t=%d\n", it, t); } }
                }
                if (REAL) {
                    CFG c1 = evalCfg(o); long st = 0; int ok = 0;
                    while (st < 400000000L) { int rr = tm_step(&m); if (rr == -1) { printf("off tape\n"); return 1; }
                        if (rr == 0) break; st++; if (tm_match(&m, c1)) { ok = 1; break; } }
                    if (!ok) { bad++; printf("  REAL mismatch it=%d t=%d\n", it, t); break; }
                    realcmp++;
                }
                s = o;
                if (AP > ACAP / 2) break;
                if (REAL && o.mode == MB0) { BL dd = decR(o.R); if (dd.n - 1 > REAL) break; }   /* REAL = largest N followed */
            }
        }
        printf("cons: overflows=%ld B0-checks=%ld halts=%ld real-compared-macro-steps=%ld maxN=%d failures=%ld\n", nov, nb0, nhalt, realcmp, maxN, bad);
        return 0;
    }

    if (!strcmp(mode, "v123")) {
        /* T3 (V1, V2, V3): every (z, w0, N) with N1 <= N <= N2, 0 < z < 2^N.  Check the automaton against resolveOverflow,
         * k odd, X' = (z >> k) + 1, W and dN functions of (w0, prefix), dN = (5k+1)/2, |W| <= (7k-1)/2,
         * c'' = R + 1 - W, exhausted => X' = 1 and W >= 1, rem(w_hi') > 0 (at least one lap). */
        int N1 = atoi(argv[2]), N2 = atoi(argv[3]);
        /* table keyed by (w0, k, prefix) -> (W, dN, w0'') ; k <= 2*N2+2, prefix < 2^k : use hash */
        size_t HS = 1 << 24; u64 *hk = calloc(HS, 8); u64 *hv = calloc(HS, 8); u8 *hu = calloc(HS, 1);
        long tot = 0, stop = 0, exh = 0, hb = 0, bad = 0, zerorem = 0; int maxW = 0;
        long v4n = 0, v4m = 0; long badk = 0, badx = 0, badW = 0, badd = 0, badlen = 0, badex = 0, bado = 0;
        for (int N = N1; N <= N2; N++) for (int w0 = 0; w0 < 2; w0++) for (u64 zv = 1; zv < (1ULL << N); zv++) {
            AP = 0; tot++;
            BL z = bl_trim(bl_from_u64(zv, N));
            SYS o = resolveOverflow(z, w0, N);
            int k = automaton(z, w0, N);
            if (k == -2) { hb++; if (!(o.mode == MCL)) { bad++; } continue; }
            BL x = decL(o.L); BL d = decR(o.R); BL res2 = { d.n - 1, d.b + 1 }; BL whp = { res2.n - 1, res2.b + 1 };
            int N2p = res2.n; int dN = N2p - N; u64 W = val64(whp); int lw = bl_trim(whp).n;
            if (!remB_pos(whp)) zerorem++;
            if (k == -1) {
                exh++; if (!(x.n == 1 && x.b[0] == 1)) { badex++; }
                if (W < 1) { badex++; printf("  exhausted with W=0: N=%d w0=%d z=%llu\n", N, w0, zv); }
                continue; }
            stop++;
            if (k % 2 == 0) badk++;
            u64 R = zv >> k;
            if (val64(x) != R + 1 || bl_trim(x).n != bl_trim(bl_from_u64(R + 1, 64)).n) badx++;
            if (dN != (5 * k + 1) / 2) badd++;
            if (lw > (7 * k - 1) / 2 || lw < (5 * k + 3) / 2) { badlen++; if (badlen < 5) printf("  |W|=%d k=%d\n", lw, k); }
            if (lw > maxW) maxW = lw;
            /* key */
            u64 P = zv & ((k >= 64) ? ~0ULL : ((1ULL << k) - 1));
            u64 key = (P << 8) ^ ((u64)k << 1) ^ (u64)w0; key = key * 0x9E3779B97F4A7C15ULL + 1;
            u64 val = W * 1000003ULL + (u64)dN * 7 + res2.b[0];
            size_t hpos = key & (HS - 1);
            while (hu[hpos] && hk[hpos] != key) hpos = (hpos + 1) & (HS - 1);
            if (!hu[hpos]) { hu[hpos] = 1; hk[hpos] = key; hv[hpos] = val; }
            else if (hv[hpos] != val) { badW++; if (badW < 5) printf("  W/dN/w0'' not a function of prefix: N=%d w0=%d z=%llu\n", N, w0, zv); }
            /* V3: c'' = X' - W_val ; next overflow halts iff c''=1, w0''=0, N'' even  <=> R = W ... */
            /* V4: c >= 1 (z >= 2^(N-1)) and k <= (2N-1)/9  =>  c'' = R + 1 - W >= 2 ; also with |W| <= N-k-1 */
            if (zv >= (1ULL << (N - 1))) {
                long long c2 = (long long)R + 1 - (long long)W;
                if (9 * k <= 2 * N - 1) { v4n++; if (c2 < 2) { bado++; printf("  V4 counterexample N=%d w0=%d z=%llu\n", N, w0, zv); } }
                if (lw <= N - k - 1) { v4m++; if (c2 < 2) { bado++; printf("  V4' counterexample\n"); } }
            }
        }
        printf("v123 N=%d..%d: inputs=%ld halting-branch=%ld stopped=%ld exhausted=%ld | k even:%ld X'!=R+1:%ld W/dN/w0'' not function of prefix:%ld dN!=(5k+1)/2:%ld |W| out of [(5k+3)/2,(7k-1)/2]:%ld exhausted-bad:%ld | outputs with rem(w_hi')=0: %ld | max|W|=%d other=%ld | V4: k<=(2N-1)/9 cases %ld, |W|<=N-k-1 cases %ld, counterexamples %ld\n",
               N1, N2, tot, hb, stop, exh, badk, badx, badW, badd, badlen, badex, zerorem, maxW, bad, v4n, v4m, bado);
        return 0;
    }

    if (!strcmp(mode, "wlong")) {
        /* long stopping prefixes from a random walk through the automaton's non-stopping moves, then a stop.
         * For each: W, dN computed at two different N and two different R; check they agree, dN=(5k+1)/2,
         * (5k+3)/2 <= |W| <= (7k-1)/2, X'=R+1.  K samples, target length about T. */
        int K = atoi(argv[2]), T = atoi(argv[3]); long bad = 0, badlen = 0, done = 0; int maxk = 0; double maxratio = 0; int eqhi = 0;
        u8 *pb = malloc(1 << 20);
        for (int it = 0; it < K; it++) {
            AP = 0;
            int w0 = xr() & 1; int n = 0; int st; /* build bits */
            int style = xr() % 4;   /* 0: short runs, 1: long runs, 2: mixed, 3: alternation-heavy */
            #define RUNLEN() (style == 0 ? (int)(xr() % 3) : style == 1 ? (int)(xr() % 40) : style == 2 ? ((xr() & 1) ? (int)(xr() % 3) : (int)(xr() % 200)) : (int)(xr() % 2))
            int a = RUNLEN();
            if (!w0) { if (a % 2) a++; }   /* w0 = 0: a even -> P */
            for (int i = 0; i < a; i++) pb[n++] = 0; pb[n++] = 1;
            st = !w0 ? 2 : (a % 2 ? 0 : 1);   /* 0 E, 1 O, 2 P */
            int target = 1 + xr() % T;
            while (n < target) {
                int r = RUNLEN();
                if (st == 0) { if (xr() & 1) { pb[n++] = 1; st = 2; } else { if (r == 0) r = 2; if (r % 2) r++; for (int i = 0; i < r; i++) pb[n++] = 0; pb[n++] = 1; st = 2; } }
                else if (st == 1) { if (xr() & 1) { pb[n++] = 1; st = 0; } else { if (r == 0) r = 1; for (int i = 0; i < r; i++) pb[n++] = 0; pb[n++] = 1; st = (r % 2) ? 1 : 0; } }
                else { if (xr() & 1) { pb[n++] = 0; st = 0; } else { if (r == 0) r = 1; for (int i = 0; i < r; i++) pb[n++] = 1; pb[n++] = 0; st = (r % 2) ? 1 : 0; } }
            }
            /* now stop: from E: 0^r 1 with r odd, then extra bit; from O: go to E with 1; from P: go to E with 0 */
            if (st == 1) { pb[n++] = 1; st = 0; } else if (st == 2) { pb[n++] = 0; st = 0; }
            { int r = RUNLEN(); if (r % 2 == 0) r++; for (int i = 0; i < r; i++) pb[n++] = 0; pb[n++] = 1; }
            pb[n++] = xr() & 1;  /* the extra bit */
            int k = n;
            /* two choices of (R, N) */
            BL Wv[2]; int dNv[2], w0v[2]; int okall = 1;
            for (int v = 0; v < 2; v++) {
                int Rbits = v == 0 ? 3 + (int)(xr() % 5) : 4 * k + 10 + (int)(xr() % 50);
                int N = k + Rbits + (v == 0 ? 0 : (int)(xr() % 7));
                u8 *w; BL z = bl_alloc(N, &w); memcpy(w, pb, k);
                for (int i = k; i < k + Rbits; i++) w[i] = xr() & 1; w[k + Rbits - 1] = 1;
                z = bl_trim(z);
                int kk = automaton(z, w0, N);
                if (kk != k) { okall = 0; bad++; if (bad < 5) printf("  generator: automaton k=%d expected %d\n", kk, k); break; }
                SYS o = resolveOverflow(z, w0, N);
                BL x = decL(o.L), d = decR(o.R); BL res2 = { d.n - 1, d.b + 1 }; BL whp = { res2.n - 1, res2.b + 1 };
                BL Rz = { z.n - k, z.b + k };
                if (!bl_eq(x, bl_incgrow(Rz))) { bad++; printf("  X' != R+1 (k=%d)\n", k); }
                Wv[v] = bl_trim(whp); dNv[v] = res2.n - N; w0v[v] = res2.b[0];
            }
            if (!okall) continue;
            done++;
            if (!bl_eq(Wv[0], Wv[1]) || dNv[0] != dNv[1] || w0v[0] != w0v[1]) { bad++; if (bad < 5) printf("  W depends on N/R (k=%d)\n", k); }
            if (dNv[0] != (5 * k + 1) / 2) { bad++; printf("  dN=%d k=%d\n", dNv[0], k); }
            int lw = Wv[0].n;
            if (lw > (7 * k - 1) / 2 || lw < (5 * k + 3) / 2) { badlen++; if (badlen < 10) printf("  |W|=%d outside [(5k+3)/2,(7k-1)/2] for k=%d w0=%d\n", lw, k, w0); }
            if (lw == (7 * k - 1) / 2) eqhi++;
            if (k > maxk) maxk = k; if ((double)lw / k > maxratio) maxratio = (double)lw / k;
        }
        printf("wlong: samples=%ld max k=%d  failures=%ld  |W|-bound violations=%ld  |W|=(7k-1)/2 attained %d times  max |W|/k=%.4f\n", done, maxk, bad, badlen, eqhi, maxratio);
        return 0;
    }

    if (!strcmp(mode, "v5")) {
        /* V5: for K random stopping prefixes P (k <= 25 by brute search over z), N, w0: build z = P + 2^k (W + D),
         * D = 1(01)^m of length N - k, and check c >= 2, next overflow input z'' = 2^(N''-1) + D, the next cascade
         * exhausts and c''' = 1 - W'' <= 0.  Uses the overflow map composed with c-conservation. */
        int K = atoi(argv[2]), Nfix = atoi(argv[3]); long bad = 0, done = 0, posc = 0;
        for (int it = 0; it < K; it++) {
            AP = 0;
            int w0 = xr() & 1;
            /* find a stopping prefix: random z of 30 bits until automaton stops with k <= 25 */
            u64 zv; int k; int tries = 0;
            do { zv = (xr() & ((1ULL << 30) - 1)) | (1ULL << 29); k = automaton(bl_trim(bl_from_u64(zv, 30)), w0, 31); tries++; } while ((k < 0 || k > 25) && tries < 1000);
            if (k < 0 || k > 25) continue;
            BL P = bl_from_u64(zv & ((1ULL << k) - 1), k);
            /* W(P, w0): run once with a big R */
            int N0 = 3 * k + 40; u8 *w; BL z0 = bl_alloc(N0, &w); memcpy(w, P.b, k); w[N0 - 1] = 1; w[k + 1] = 1;
            SYS o0 = resolveOverflow(bl_trim(z0), w0, N0); BL d0 = decR(o0.R); BL Wb = { d0.n - 2, d0.b + 2 }; Wb = bl_trim(Wb);
            int N = Nfix > 0 ? Nfix : k + Wb.n + 2 + (int)(xr() % 60);
            if (N < k + Wb.n + 2) N = k + Wb.n + 2;
            int L = N - k; if (L % 2 == 0) { N++; L++; }  /* D = 1(01)^m has odd length */
            /* R = W + D */
            u8 *rw; (void)bl_alloc(L + 1, &rw);
            { int carry = 0; for (int i = 0; i <= L; i++) { int dbit = (i < L) ? ((i == 0) ? 1 : (i % 2 == 0)) : 0; int wbit = i < Wb.n ? Wb.b[i] : 0; int s2 = dbit + wbit + carry; rw[i] = s2 & 1; carry = s2 >> 1; } }
            if (rw[L]) { continue; }  /* does not fit */
            u8 *zw; BL z = bl_alloc(N, &zw); memcpy(zw, P.b, k); memcpy(zw + k, rw, L); z = bl_trim(z);
            if (z.n != N) { bad++; printf("  top bit not set\n"); continue; }
            /* c >= 2 : z > 2^(N-1) */
            int cge2 = 0; for (int i = 0; i < N - 1; i++) if (z.b[i]) cge2 = 1;
            if (!cge2) { bad++; continue; }
            if (automaton(z, w0, N) != k) { bad++; printf("  prefix not stopping at k\n"); continue; }
            SYS o = resolveOverflow(z, w0, N);
            BL x = decL(o.L), d = decR(o.R); BL res2 = { d.n - 1, d.b + 1 }; BL whp = { res2.n - 1, res2.b + 1 };
            int N2 = res2.n, w02 = res2.b[0];
            /* next overflow input: z'' = X' + rem(w_hi') ... = X' - W - 1 + 2^(N2-1) */
            /* compute z2 = x + (2^(N2-1) - 1 - whp) as bits of length N2 */
            u8 *z2w; BL z2 = bl_alloc(N2 + 1, &z2w);
            { int carry = 0; for (int i = 0; i <= N2; i++) { int xb = i < x.n ? x.b[i] : 0; int rb = i < whp.n ? !whp.b[i] : 0; int s2 = xb + rb + carry; z2w[i] = s2 & 1; carry = s2 >> 1; } }
            z2 = bl_trim(z2);
            /* expect z2 = 2^(N2-1) + D */
            int okD = (z2.n == N2); for (int i = 0; i < N2 - 1 && okD; i++) { int e = (i < L) ? ((i == 0) ? 1 : (i % 2 == 0)) : 0; if (z2.b[i] != e) okD = 0; }
            if (!okD) { bad++; printf("  z'' != 2^(N''-1) + D (k=%d)\n", k); continue; }
            if (automaton(z2, w02, N2) != -1) { bad++; printf("  second cascade does not exhaust\n"); continue; }
            SYS o2 = resolveOverflow(z2, w02, N2);
            if (o2.mode != MB0) { bad++; printf("  second overflow halts!\n"); continue; }
            BL x3 = decL(o2.L), d3 = decR(o2.R); BL wh3 = { d3.n - 2, d3.b + 2 };
            if (!(bl_trim(x3).n == 1)) { bad++; printf("  X''' != 1\n"); }
            if (bl_trim(wh3).n == 0) { posc++; printf("  W''=0 -> c'''=1\n"); }
            done++;
        }
        printf("v5: constructions=%ld failures=%ld cases with c'''>0: %ld\n", done, bad, posc);
        return 0;
    }

    if (!strcmp(mode, "home")) {
        /* Q2 in our words, both directions on the real machine.
         * (a) DM B0 states (w0 = 0 or 1, rem >= 1): run until the first configuration of the form
         *     [X words v0000] [A:1] 0101 [Y pairs v1] 1 (blank elsewhere) and compare with c, N.
         * (b) clean F0 home tapes with random X, Y, W: run until the first B0 state that decodes; compare. */
        int T = atoi(argv[2]), NMAX = atoi(argv[3]);
        TM m; tm_init(&m, 1 << 22); long bad = 0, a_ok = 0, a_none = 0, b_ok = 0, a_w1home = 0;
        for (int it = 0; it < T; it++) {
            AP = 0;
            int N = 3 + xr() % (NMAX - 2); int w0 = xr() & 1;
            u64 mask = (1ULL << (N - 1)) - 1; u64 wh = xr() & mask; if (wh == mask) wh--; u64 rem = mask - wh;
            u64 lim = (1ULL << N) - rem; if (lim <= 1) continue; u64 zv = 1 + xr() % (lim - 1);
            SYS s = mksys(MB0, encL(bl_trim(bl_from_u64(zv, N))), encR(bl_cons(0, bl_cons(w0, bl_from_u64(wh, N - 1)))));
            tm_load(&m, evalCfg(s));
            long long c = (long long)zv - (long long)wh;
            /* run until home or until rem laps are surely over: bound steps */
            long st = 0; int found = 0;
            long lim2 = 200000 + (long)(rem + 2) * (60L + 20L * N);
            while (st < lim2) {
                int r = tm_step(&m); if (r != 1) break; st++;
                if (m.q == 0 && m.t[m.h] == 1 && m.t[m.h + 1] == 0 && m.t[m.h + 2] == 1 && m.t[m.h + 3] == 0 && m.t[m.h + 4] == 1) {
                    /* parse right */
                    long p = m.h + 5; u64 Y = 0; int W = 0; int okp = 1;
                    while (m.t[p + 1] == 1 && W < 62) { Y |= (u64)m.t[p] << W; W++; p += 2; }
                    if (m.t[p] != 1) okp = 0; for (long x = p + 1; x <= m.hi + 1 && okp; x++) if (m.t[x]) okp = 0;
                    /* parse left: words v0000, cell h-5(i+1) = bit i */
                    u64 X = 0; long q = m.h - 1; int i = 0;
                    if (okp) { while (q - 4 >= m.lo - 6) { if (m.t[q] || m.t[q - 1] || m.t[q - 2] || m.t[q - 3]) { okp = 0; break; }
                            if (i < 63) X |= (u64)m.t[q - 4] << i; i++; q -= 5; } }
                    if (okp) {
                        found = 1;
                        if (w0) { a_w1home++; if (W + 1 == N) { bad++; printf("  F0 home in a w0=1 epoch with the same N=%d\n", N); } }
                        else if ((long long)X - (long long)Y + 1 != c || W + 1 != N) { bad++; printf("  home mismatch: c=%lld X-Y+1=%lld W+1=%d N=%d\n", c, (long long)X - (long long)Y + 1, W + 1, N); }
                        else a_ok++;
                        break;
                    }
                }
            }
            if (!found && !w0) { a_none++; }
            /* (b) clean F0 tape */
            AP = 0;
            {
                int W = 2 + xr() % (NMAX - 2); u64 Ym = (1ULL << W) - 1; u64 Y = xr() % Ym; /* Y not all ones */
                int nx = 1 + xr() % (W + 3); u64 X = xr() & ((1ULL << nx) - 1);
                memset(m.t, 0, m.size); m.h = m.size / 2; m.q = 0; m.t[m.h] = 1; m.t[m.h + 2] = 1; m.t[m.h + 4] = 1;
                long p = m.h + 5; for (int j = 0; j < W; j++) { m.t[p] = (Y >> j) & 1; m.t[p + 1] = 1; p += 2; } m.t[p] = 1;
                for (int j = 0; j < nx; j++) m.t[m.h - 5 * (j + 1)] = (X >> j) & 1;
                m.lo = m.h - 5 * nx - 6; m.hi = p + 2;
                long st = 0; int got = 0;
                while (st < 5000000) {
                    int r = tm_step(&m); if (r != 1) break; st++;
                    if (m.q == 1 && m.t[m.h - 1] == 0 && m.t[m.h] == 0 && m.t[m.h + 1] == 1) {
                        /* decode B0: right pairs, first pair is the false bit */
                        long pp = m.h; u64 wv = 0; int wn = 0; int okp = 1;
                        while (m.t[pp + 1] == 1 && wn < 64) { wv |= (u64)m.t[pp] << wn; wn++; pp += 2; }
                        if (m.t[pp] != 1) okp = 0; for (long x = pp + 1; x <= m.hi + 1 && okp; x++) if (m.t[x]) okp = 0;
                        /* left: cell h-1 = 0, then words [0,0,0,0,b] nearest first: cells h-2..h-5 zero, h-6 = bit */
                        u64 Xd = 0; long q = m.h - 2; int i = 0;
                        if (okp) { while (q - 4 >= m.lo - 6) { if (m.t[q] || m.t[q - 1] || m.t[q - 2] || m.t[q - 3]) { okp = 0; break; }
                                if (i < 63) Xd |= (u64)m.t[q - 4] << i; i++; q -= 5; } }
                        if (okp && wn >= 2) {
                            int ww0 = (wv >> 1) & 1; u64 whd = wv >> 2; int NN = wn - 1;
                            long long cd = (long long)Xd - (long long)whd;
                            got = 1;
                            if (ww0 != 0 || NN != W + 1 || cd != (long long)X - (long long)Y + 1) { bad++; printf("  (b) mismatch W=%d X=%llu Y=%llu: w0=%d N=%d c=%lld\n", W, X, Y, ww0, NN, cd); }
                            else b_ok++;
                            break;
                        }
                    }
                }
                if (!got) { bad++; printf("  (b) no B0 state found W=%d X=%llu Y=%llu\n", W, X, Y); }
            }
        }
        printf("home: (a) w0=0 states matched=%ld, w0=0 states with no F0 home before limit=%ld, w0=1 states whose first F0 home came later (W+1 != N, after the overflow)=%ld; (b) F0 tapes matched=%ld; failures=%ld\n", a_ok, a_none, a_w1home, b_ok, bad);
        return 0;
    }

    if (!strcmp(mode, "trail")) {
        /* the real trajectory from s0 = B0 [(L1,0)] [(R0,0),(R1,0)]: run stepMacro S steps with the real machine alongside
         * (until steps get too large), check c conservation at every B0 non-R5 state, record (N, w0, c) at overflows. */
        int S = atoi(argv[2]); long maxreal = argc > 3 ? atol(argv[3]) : 100000000L;
        FR f1[1] = { { L1, 0 } }; FR f2[2] = { { R0, 0 }, { R1, 0 } };
        FS L = { 1, f1 }, R = { 2, f2 }; SYS s = mksys(MB0, L, R);
        TM m; tm_init(&m, 1 << 24); tm_load(&m, evalCfg(s)); int real = 1; long realsteps = 0, realok = 0, bad = 0, nov = 0;
        /* the arena is not reset here: keep S modest */
        __int128 c = 0; int haveC = 0;
        for (int t = 0; t < S; t++) {
            SYS o; int r = stepMacro(s, &o);
            if (!r) { printf("none at macro step %d\n", t); break; }
            if (g_lastov) {
                BL d = decR(s.R); int NN = d.n - 1; BL z = decL(s.L);
                __int128 zz = 0; for (int i = z.n - 1; i >= 0; i--) zz = zz * 2 + z.b[i];
                if (NN < 120) { __int128 cc = zz - (((__int128)1 << (NN - 1)) - 1);
                    if (haveC && cc != c) { bad++; printf("  c mismatch at overflow\n"); }
                    printf("overflow %ld at macro %d: N=%d w0=%d c=%lld\n", ++nov, t, NN, d.b[1], (long long)cc); }
                else printf("overflow %ld at macro %d: N=%d w0=%d (c not printed)\n", ++nov, t, NN, d.b[1]);
                haveC = 0;
            }
            if (o.mode == MB0 && !(o.R.n && o.R.f[0].t == R5)) {
                BL dd = decR(o.R); BL x = decL(o.L); BL wh2 = { dd.n - 2, dd.b + 2 };
                if (dd.n < 120) { __int128 xx = 0, ww = 0; for (int i = x.n - 1; i >= 0; i--) xx = xx * 2 + x.b[i];
                    for (int i = wh2.n - 1; i >= 0; i--) ww = ww * 2 + wh2.b[i];
                    if (haveC && xx - ww != c && !g_lastov) { bad++; printf("  c changed at macro %d\n", t); }
                    c = xx - ww; haveC = 1; }
            }
            if (real) {
                CFG c1 = evalCfg(o); long st = 0; int ok = 0;
                while (realsteps + st < maxreal) { int rr = tm_step(&m); if (rr != 1) break; st++; if (tm_match(&m, c1)) { ok = 1; break; } }
                if (!ok) { if (realsteps + st >= maxreal) { real = 0; printf("real machine stopped following at macro step %d (step %ld)\n", t, realsteps); } else { bad++; printf("  REAL mismatch at macro %d\n", t); real = 0; } }
                else { realsteps += st; realok++; }
            }
            s = o;
        }
        printf("trail: macro steps compared with the real machine=%ld (real steps %ld) failures=%ld\n", realok, realsteps, bad);
        return 0;
    }
    if (!strcmp(mode, "f0halt")) {
        /* clean F0 tapes with W pairs, all Y < 2^W - 1 and X = Y + delta (delta in -2..2), W <= WMAX: run the real machine
         * until it halts or until the first home whose pair count is not W (the overflow is over).  Halts iff W odd, delta = 0? */
        int WMAX = atoi(argv[2]); TM m; tm_init(&m, 1 << 22); long bad = 0, tot = 0, nh = 0;
        for (int W = 1; W <= WMAX; W++) for (u64 Y = 0; Y + 1 < (1ULL << W); Y++) for (int de = -2; de <= 2; de++) {
            if (getenv("NODONE") && !(de == 0 && W % 2 == 1)) continue;
            long long Xs = (long long)Y + de; if (Xs < 0) continue; u64 X = Xs;
            int nx = 0; while ((X >> nx) && nx < 63) nx++;
            memset(m.t, 0, m.size); m.h = m.size / 2; m.q = 0; m.t[m.h] = 1; m.t[m.h + 2] = 1; m.t[m.h + 4] = 1;
            long p = m.h + 5; for (int j = 0; j < W; j++) { m.t[p] = (Y >> j) & 1; m.t[p + 1] = 1; p += 2; } m.t[p] = 1;
            for (int j = 0; j < nx; j++) m.t[m.h - 5 * (j + 1)] = (X >> j) & 1;
            m.lo = m.h - 5 * nx - 6; m.hi = p + 2;
            long st = 0; int halted = 0, done = 0;
            while (st < 2000000000L) {
                int r = tm_step(&m); if (r == 0) { halted = 1; break; } if (r < 0) break; st++;
                if (m.q == 0 && m.t[m.h] == 1 && m.t[m.h + 1] == 0 && m.t[m.h + 2] == 1 && m.t[m.h + 3] == 0 && m.t[m.h + 4] == 1) {
                }
                if (m.q == 1 && m.t[m.h - 1] == 0 && m.t[m.h] == 0 && m.t[m.h + 1] == 1) {
                    /* a clean B0 tape (evalCfg form) whose N differs from W+1: the overflow has been resolved */
                    long pp = m.h; int wn = 0, okp = 1;
                    while (m.t[pp + 1] == 1) { wn++; pp += 2; }
                    if (m.t[pp] != 1) okp = 0; for (long x = pp + 1; x <= m.hi + 1 && okp; x++) if (m.t[x]) okp = 0;
                    long q = m.h - 2; if (okp) { while (q - 4 >= m.lo - 6) { if (m.t[q] || m.t[q - 1] || m.t[q - 2] || m.t[q - 3]) { okp = 0; break; } q -= 5; } }
                    if (okp && wn - 1 != W + 1 && !getenv("NODONE")) { done = 1; break; }
                }
            }
            tot++; nh += halted;
            int pred = (W % 2 == 1 && de == 0);
            if (pred != halted || (!halted && !done)) { bad++; if (bad < 10) printf("  W=%d Y=%llu d=%d halted=%d done=%d st=%ld\n", W, Y, de, halted, done, st); }
        }
        printf("f0halt W<=%d: tapes=%ld halted=%ld failures=%ld\n", WMAX, tot, nh, bad);
        return 0;
    }
    fprintf(stderr, "unknown mode\n"); return 1;
}
