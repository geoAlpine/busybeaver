/* agQ_dm.c (agent Q, 2026-12-19): candidate 3, our own C re-implementation of the macro map `stepMacro` (with
 * resolveOverflow / resolveP13 / resolveP4Top) of google-deepmind/cryptids, commit b4d84c3,
 *   BusyBeaver/BB6/Accelerations/WordRunReduction/M_1RB1LC_0RC0RB_1LD0LA_1LEHHH_1LF0LA_1LA0LB.lean
 * (Apache-2.0).  Written from reading the Lean definitions; their code is not run.
 *
 * State: mode (B0, CL, FL) and two token-run stacks L, R (index 0 = next to the head), token (t, d) = word^(d+1)
 * for stride-1 tokens (L1, R0, R1, R5) and word^1 for L0, L01.  Bool lists are LSB first (list head = index 0).
 * evalCfg (tape): B0 = state B, head on the first cell of eR(R), left (outward) = 0 then eL(L);
 *                 CL = state C, head on the first cell of eL(L), right = 1 then eR(R);
 *                 FL = state F, head on the first cell of eL(L), right = 1111 then eR(R).   eR ends with the base 1.
 *
 *   ./agQ_dm selftest                 iterate from s0 and compare with the checkpoints s32..s109 (proved by rfl there)
 *   ./agQ_dm run MACROS [CHECKCAP]    iterate; print every resolveOverflow; with CHECKCAP > 0, check every macro step
 *                                     whose machine run is <= CHECKCAP steps against the real machine (tape equality)
 *   ./agQ_dm tape MACRO               print the evalCfg tape after MACRO macro steps (for agQ_chain FILE input) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned char *b; long n; } BL;            /* bool list, b[0] = head */
static BL bl_new(long n) { BL x; x.n = n; x.b = calloc(n + 1, 1); return x; }
static BL bl_copy(BL a) { BL x = bl_new(a.n); memcpy(x.b, a.b, a.n); return x; }
static BL bl_rep(long n, int v) { BL x = bl_new(n); memset(x.b, v, n); return x; }
static BL bl_cat(BL a, BL b) { BL x = bl_new(a.n + b.n); memcpy(x.b, a.b, a.n); memcpy(x.b + a.n, b.b, b.n); return x; }
static BL bl_cons(int v, BL a) { BL x = bl_new(a.n + 1); x.b[0] = v; memcpy(x.b + 1, a.b, a.n); return x; }
static BL bl_drop(BL a, long k) { if (k > a.n) k = a.n; BL x = bl_new(a.n - k); memcpy(x.b, a.b + k, a.n - k); return x; }
static void bl_free(BL *a) { free(a->b); a->b = 0; a->n = 0; }
static BL trimB(BL a) { long n = a.n; while (n > 0 && !a.b[n - 1]) n--; BL x = bl_new(n); memcpy(x.b, a.b, n); return x; }
/* splitLeadingFalse: (number of leading false, the list after the first true) */
static BL splitLF(BL a, long *cnt) { long i = 0; while (i < a.n && !a.b[i]) i++; *cnt = i; if (i == a.n) return bl_new(0); return bl_drop(a, i + 1); }
static BL incB(BL a) { BL x = bl_copy(a); long i = 0; while (i < x.n && x.b[i]) x.b[i++] = 0; if (i < x.n) x.b[i] = 1; return x; }
static BL incB_grow(BL a) { BL x = bl_new(a.n + 1); memcpy(x.b, a.b, a.n); long i = 0; while (i < a.n && x.b[i]) x.b[i++] = 0;
    if (i < a.n) { x.b[i] = 1; x.n = a.n; } else { x.b[a.n] = 1; x.n = a.n + 1; } return x; }
/* a natural number as a bit vector (LSB first) */
static BL pow2m1(long k) { return bl_rep(k, 1); }                    /* 2^k - 1 */
static BL pow2(long k) { BL x = bl_new(k + 1); x.b[k] = 1; return x; } /* 2^k */
/* addNatB n w = (val w + n) mod 2^len(w) */
static BL addNatB(BL nn, BL w) { BL x = bl_copy(w); int c = 0; for (long i = 0; i < x.n; i++) { int s = x.b[i] + (i < nn.n ? nn.b[i] : 0) + c; x.b[i] = s & 1; c = s >> 1; } return x; }
static BL wTailInc(BL steps, BL w) { if (w.n == 0) return bl_new(0); BL hi = bl_drop(w, 1), a = addNatB(steps, hi); BL x = bl_cons(w.b[0], a); bl_free(&hi); bl_free(&a); return x; }
static BL remB(BL w) { BL x = bl_copy(w); for (long i = 0; i < x.n; i++) x.b[i] ^= 1; return x; }  /* 2^len - 1 - val */
static int nat_cmp(BL a, BL b) { long n = a.n > b.n ? a.n : b.n; for (long i = n - 1; i >= 0; i--) { int x = i < a.n ? a.b[i] : 0, y = i < b.n ? b.b[i] : 0; if (x != y) return x < y ? -1 : 1; } return 0; }
static int nat_pos(BL a) { for (long i = 0; i < a.n; i++) if (a.b[i]) return 1; return 0; }

enum { L0, L1, L01 }; enum { R0, R1, R5 }; enum { B0, CL, FL };
typedef struct { int *t; long *d; long n, cap; } TL;                 /* token runs, index 0 = head side */
static TL tl_new(void) { TL x = {0}; return x; }
static void tl_push_back(TL *x, int t, long d) { if (x->n == x->cap) { x->cap = x->cap ? 2 * x->cap : 16; x->t = realloc(x->t, x->cap * sizeof(int)); x->d = realloc(x->d, x->cap * sizeof(long)); } x->t[x->n] = t; x->d[x->n] = d; x->n++; }
static TL tl_copy(TL a) { TL x = tl_new(); for (long i = 0; i < a.n; i++) tl_push_back(&x, a.t[i], a.d[i]); return x; }
static TL tl_drop(TL a, long k) { TL x = tl_new(); for (long i = k; i < a.n; i++) tl_push_back(&x, a.t[i], a.d[i]); return x; }
static void tl_free(TL *a) { free(a->t); free(a->d); memset(a, 0, sizeof *a); }
static TL pushRun(int t, long k, TL xs) {   /* new list */
    TL x = tl_new();
    if (xs.n > 0 && xs.t[0] == t) { tl_push_back(&x, t, xs.d[0] + k + 1); for (long i = 1; i < xs.n; i++) tl_push_back(&x, xs.t[i], xs.d[i]); }
    else { tl_push_back(&x, t, k); for (long i = 0; i < xs.n; i++) tl_push_back(&x, xs.t[i], xs.d[i]); }
    return x;
}
static TL encLDataL(BL z) {   /* = the recursive definition: high zeros dropped, each 0 -> (L0,0), each run of 1s -> (L1, len-1) */
    TL r = tl_new(); long n = z.n; while (n > 0 && !z.b[n - 1]) n--;
    for (long i = 0; i < n;) { if (!z.b[i]) { tl_push_back(&r, L0, 0); i++; } else { long j = i; while (j < n && z.b[j]) j++; tl_push_back(&r, L1, j - i - 1); i = j; } }
    return r;
}
static BL decLDataL(TL L) { BL x = bl_new(0); for (long i = 0; i < L.n; i++) { BL p; if (L.t[i] == L0) p = bl_rep(1, 0); else if (L.t[i] == L1) p = bl_rep(L.d[i] + 1, 1); else continue; BL y = bl_cat(x, p); bl_free(&x); bl_free(&p); x = y; } return x; }
static TL encRDataR(BL w) { TL r = tl_new(); for (long i = 0; i < w.n;) { long j = i; while (j < w.n && w.b[j] == w.b[i]) j++; tl_push_back(&r, w.b[i] ? R1 : R0, j - i - 1); i = j; } return r; }
static BL decRDataR(TL R) { BL x = bl_new(0); for (long i = 0; i < R.n; i++) { if (R.t[i] == R5) continue; BL p = bl_rep(R.d[i] + 1, R.t[i] == R1); BL y = bl_cat(x, p); bl_free(&x); bl_free(&p); x = y; } return x; }
static long countLeadingL0(TL L) { long i = 0; while (i < L.n && L.t[i] == L0) i++; return i; }

typedef struct { int mode; TL L, R; } Sys;
static Sys mk(int m, TL L, TL R) { Sys s; s.mode = m; s.L = L; s.R = R; return s; }
static TL tl1(int t, long d) { TL x = tl_new(); tl_push_back(&x, t, d); return x; }

/* ---------------- resolvers (closed-form seam) ---------------- */
typedef struct { BL a, b; } Pair;
static Pair resolveP13(long fuel, long pad, long k, BL z, BL w);
static BL rep_false_true_w(long n, BL w) { BL f = bl_rep(n, 0), t = bl_cons(1, w), x = bl_cat(f, t); bl_free(&f); bl_free(&t); return x; }
static Pair resolveP13Empty(long pad, long k, BL w) {
    long q = k / 2; Pair r; r.a = bl_rep(1, 1);
    if (k % 2 == 0) r.b = rep_false_true_w(5 * q + pad, w);
    else { BL m = rep_false_true_w(5 * q + 2 + pad, w); r.b = bl_cons(1, m); bl_free(&m); }
    return r;
}
static Pair p4body(long fuel, long k4, BL z4, BL w4) {   /* the shared body of p4 and resolveP4Top */
    BL st = pow2(k4 + 1); BL w_n = wTailInc(st, w4); bl_free(&st);
    BL tz = trimB(z4); Pair r;
    if (tz.n == 0) { r = resolveP13Empty(1, k4 + 1, w_n); }
    else if (!tz.b[0]) {
        BL ztt = bl_drop(tz, 1); long k1 = k4 + 1, q1 = k1 / 2;
        if (k1 % 2 == 0) { r.a = incB_grow(ztt); r.b = rep_false_true_w(5 * q1 + 1, w_n); }
        else { BL ww = rep_false_true_w(5 * q1 + 3, w_n); r = resolveP13(fuel, 0, 0, ztt, ww); bl_free(&ww); }
        bl_free(&ztt);
    } else {
        BL ztt = bl_drop(tz, 1); long k1 = k4 + 1, q1 = k1 / 2; BL zi = incB_grow(ztt);
        if (k1 % 2 == 0) { r.a = zi; BL o = bl_rep(5 * q1 + 1, 1), f = bl_cons(0, w_n); r.b = bl_cat(o, f); bl_free(&o); bl_free(&f); }
        else { BL w_r = rep_false_true_w(5 * q1 + 3, w_n); long c; BL rest = splitLF(zi, &c); BL s2 = pow2m1(c + 1); BL w_r2 = wTailInc(s2, w_r);
               r = resolveP13(fuel, 0, c + 1, rest, w_r2); bl_free(&w_r); bl_free(&rest); bl_free(&s2); bl_free(&w_r2); bl_free(&zi); }
        bl_free(&ztt);
    }
    bl_free(&tz); bl_free(&w_n); return r;
}
static Pair resolveP13(long fuel, long pad, long k, BL z, BL w) {
    if (fuel == 0) return resolveP13Empty(pad, k, w);
    long f1 = fuel - 1; BL tz = trimB(z); Pair r;
    if (tz.n == 0) { bl_free(&tz); return resolveP13Empty(pad, k, w); }
    int b = tz.b[0]; BL zt = bl_drop(tz, 1); long q = k / 2;
    if (k % 2 == 0) {
        BL w_mid = rep_false_true_w(5 * q + pad, w);
        if (b) r = p4body(f1, 0, zt, w_mid);
        else { BL t2 = trimB(zt);
            if (t2.n == 0) { r.a = bl_rep(1, 1); r.b = bl_copy(w_mid); }
            else { long c; BL rest = splitLF(t2, &c); BL s = pow2m1(c + 1); BL wn = wTailInc(s, w_mid); r = p4body(f1, c + 1, rest, wn); bl_free(&rest); bl_free(&s); bl_free(&wn); }
            bl_free(&t2); }
        bl_free(&w_mid);
    } else {
        BL m = rep_false_true_w(5 * q + 2 + pad, w); BL w_mid = bl_cons(1, m); bl_free(&m);
        if (b) r = resolveP13(f1, 1, 0, zt, w_mid);
        else { BL t2 = trimB(zt);
            if (t2.n == 0) { r.a = bl_rep(1, 1); r.b = bl_copy(w_mid); }
            else { long c; BL rest = splitLF(t2, &c); BL s = pow2m1(c + 1); BL wn = wTailInc(s, w_mid); r = resolveP13(f1, 1, c + 1, rest, wn); bl_free(&rest); bl_free(&s); bl_free(&wn); }
            bl_free(&t2); }
        bl_free(&w_mid);
    }
    bl_free(&zt); bl_free(&tz); return r;
}
static long ov_count = 0; static int ov_print = 1; static int last_halt_branch = 0;
static Sys resolveOverflow(BL z, int w0, long N) {
    BL zt = trimB(z); long a; BL z_rest = splitLF(zt, &a); Sys s; last_halt_branch = 0;
    ov_count++;
    if (ov_print) printf("OVERFLOW %ld: N=%ld w0=%d a=%ld |z|=%ld branch=", ov_count, N, w0, a, zt.n);
    if (w0) {
        if (a + 1 == N) {
            BL w2;
            if (N % 2 == 1) { long q = N / 2; BL f = bl_rep(5 * q + 1, 0), o = bl_rep(2 * q + 2, 1), e = bl_rep(1, 0), t = bl_cat(f, o); w2 = bl_cat(t, e); bl_free(&f); bl_free(&o); bl_free(&e); bl_free(&t); }
            else { long q = N / 2 - 1; BL f = bl_rep(5 * q + 3, 0), o = bl_rep(2 * q + 3, 1), e = bl_rep(1, 0), t = bl_cat(f, o), t2 = bl_cat(t, e); w2 = bl_cons(1, t2); bl_free(&f); bl_free(&o); bl_free(&e); bl_free(&t); bl_free(&t2); }
            BL fw = bl_cons(0, w2); s = mk(B0, tl1(L1, 0), encRDataR(fw)); bl_free(&fw); bl_free(&w2);
            if (ov_print) printf("w0=1,a+1=N\n");
        } else {
            BL zN = bl_rep(N, 0), st = pow2m1(a + 1), wn = wTailInc(st, zN);
            Pair r = resolveP13(z_rest.n + 1, 0, a + 1, z_rest, wn);
            BL fw = bl_cons(0, r.b); s = mk(B0, encLDataL(r.a), encRDataR(fw));
            bl_free(&zN); bl_free(&st); bl_free(&wn); bl_free(&r.a); bl_free(&r.b); bl_free(&fw);
            if (ov_print) printf("w0=1,P13\n");
        }
    } else {
        if (a + 1 == N) {
            if (N % 2 == 0) {
                long q = N / 2; BL f = bl_rep(5 * q + 1, 0), m = bl_new(2), o = bl_rep(2 * q, 1); m.b[0] = 1; m.b[1] = 0;
                BL t = bl_cat(f, m), wh = bl_cat(t, o); s = mk(CL, tl1(L01, 0), encRDataR(wh));
                bl_free(&f); bl_free(&m); bl_free(&o); bl_free(&t); bl_free(&wh); last_halt_branch = 1;
                if (ov_print) printf("w0=0,a+1=N,N even (HALTING BRANCH)\n");
            } else {
                long q = N / 2; BL h = bl_rep(2, 1), f = bl_rep(5 * q + 2, 0), m = bl_new(2), o = bl_rep(2 * q + 1, 1); m.b[0] = 1; m.b[1] = 0;
                BL t1 = bl_cat(h, f), t2 = bl_cat(t1, m), w2 = bl_cat(t2, o), fw = bl_cons(0, w2);
                s = mk(B0, tl1(L1, 0), encRDataR(fw));
                bl_free(&h); bl_free(&f); bl_free(&m); bl_free(&o); bl_free(&t1); bl_free(&t2); bl_free(&w2); bl_free(&fw);
                if (ov_print) printf("w0=0,a+1=N,N odd\n");
            }
        } else {
            BL zN = bl_rep(N, 0), tN = bl_cons(1, zN), wn; Pair r;
            if (a >= 1) { BL st = pow2m1(a); wn = wTailInc(st, tN); bl_free(&st); r = p4body(z_rest.n + 1, a, z_rest, wn); }
            else { wn = bl_copy(tN); r = p4body(z_rest.n + 1, 0, z_rest, wn); }
            BL fw = bl_cons(0, r.b); s = mk(B0, encLDataL(r.a), encRDataR(fw));
            bl_free(&zN); bl_free(&tN); bl_free(&wn); bl_free(&r.a); bl_free(&r.b); bl_free(&fw);
            if (ov_print) printf("w0=0,P4Top(a=%ld)\n", a);
        }
    }
    bl_free(&zt); bl_free(&z_rest); return s;
}
/* stepMacro: returns 0 for none (= the machine halts within 1..32 steps), 1 otherwise; *kind tells the branch */
static int stepMacro(Sys *s, Sys *o, int *kind) {
    *kind = 0;
    if (s->mode == B0) {
        if (s->R.n && s->R.t[0] == R5) { long d = s->R.d[0]; TL L = tl_new(); for (long i = 0; i <= d; i++) tl_push_back(&L, L0, 0); for (long i = 0; i < s->L.n; i++) tl_push_back(&L, s->L.t[i], s->L.d[i]); *o = mk(B0, L, tl_drop(s->R, 1)); *kind = 1; return 1; }
        BL w = decRDataR(s->R);
        if (w.n < 2 || w.b[0]) { bl_free(&w); return 0; }
        int w0 = w.b[1]; BL whi = bl_drop(w, 2); BL rem = remB(whi);
        if (nat_pos(rem)) {
            long a = countLeadingL0(s->L);
            if (a >= 1) {
                BL st = pow2m1(a);
                if (nat_cmp(st, rem) <= 0) {
                    TL dr = tl_drop(s->L, a); TL L = pushRun(L1, a - 1, dr); tl_free(&dr);
                    BL nh = addNatB(st, whi), t1 = bl_cons(w0, nh), t2 = bl_cons(0, t1);
                    *o = mk(B0, L, encRDataR(t2)); bl_free(&nh); bl_free(&t1); bl_free(&t2); *kind = 2;
                } else {
                    BL z = decLDataL(s->L), za = bl_rep(a, 0), lo = addNatB(rem, za), zd = bl_drop(z, a), zn = bl_cat(lo, zd);
                    BL ones = bl_rep(whi.n, 1), t1 = bl_cons(w0, ones), t2 = bl_cons(0, t1);
                    *o = mk(B0, encLDataL(zn), encRDataR(t2)); *kind = 3;
                    bl_free(&z); bl_free(&za); bl_free(&lo); bl_free(&zd); bl_free(&zn); bl_free(&ones); bl_free(&t1); bl_free(&t2);
                }
                bl_free(&st);
            } else {
                BL ih = incB(whi), t1 = bl_cons(w0, ih), t2 = bl_cons(0, t1);
                *o = mk(CL, tl_copy(s->L), encRDataR(t2)); bl_free(&ih); bl_free(&t1); bl_free(&t2); *kind = 4;
            }
        } else { BL z = decLDataL(s->L); *o = resolveOverflow(z, w0, whi.n + 1); bl_free(&z); *kind = 5; }
        bl_free(&w); bl_free(&whi); bl_free(&rem); return 1;
    }
    if (s->mode == CL) {
        if (s->L.n == 0) { *o = mk(B0, tl1(L1, 0), tl_copy(s->R)); *kind = 6; return 1; }
        int t = s->L.t[0]; long d = s->L.d[0]; TL lr = tl_drop(s->L, 1);
        if (t == L01) { tl_free(&lr); return 0; }
        if (t == L1 && d == 0) { TL L = tl_new(); tl_push_back(&L, L01, 0); for (long i = 0; i < lr.n; i++) tl_push_back(&L, lr.t[i], lr.d[i]); *o = mk(FL, L, tl_copy(s->R)); tl_free(&lr); *kind = 7; return 1; }
        if (t == L1) { *o = mk(CL, lr, pushRun(R5, d, s->R)); *kind = 8; return 1; }
        *o = mk(B0, pushRun(L1, 0, lr), tl_copy(s->R)); tl_free(&lr); *kind = 9; return 1;
    }
    /* FL */
    if (s->L.n && s->L.t[0] == L01 && s->L.d[0] == 0) { *o = mk(CL, tl_drop(s->L, 1), pushRun(R5, 0, s->R)); *kind = 10; return 1; }
    return 0;
}
static void sys_free(Sys *s) { tl_free(&s->L); tl_free(&s->R); }
static void sys_print(const char *tag, Sys *s) {
    const char *mn[] = {"B0", "CL", "FL"}, *ln[] = {"L0", "L1", "L01"}, *rn[] = {"R0", "R1", "R5"};
    printf("%s %s L=[", tag, mn[s->mode]); for (long i = 0; i < s->L.n; i++) printf("%s(%s,%ld)", i ? "," : "", ln[s->L.t[i]], s->L.d[i]);
    printf("] R=["); for (long i = 0; i < s->R.n; i++) printf("%s(%s,%ld)", i ? "," : "", rn[s->R.t[i]], s->R.d[i]); printf("]\n");
}
static int sys_eq(Sys *a, Sys *b) {
    if (a->mode != b->mode || a->L.n != b->L.n || a->R.n != b->R.n) return 0;
    for (long i = 0; i < a->L.n; i++) if (a->L.t[i] != b->L.t[i] || a->L.d[i] != b->L.d[i]) return 0;
    for (long i = 0; i < a->R.n; i++) if (a->R.t[i] != b->R.t[i] || a->R.d[i] != b->R.d[i]) return 0;
    return 1;
}
static Sys parse(const char *m, const char *Ls, const char *Rs) {   /* "L1:0,L0:0"  "R0:0,R1:0" */
    Sys s; s.mode = !strcmp(m, "B0") ? B0 : !strcmp(m, "CL") ? CL : FL; s.L = tl_new(); s.R = tl_new();
    for (int side = 0; side < 2; side++) { char *q = strdup(side ? Rs : Ls); for (char *tok = strtok(q, ","); tok; tok = strtok(0, ",")) {
        char nm[8]; long d; sscanf(tok, "%7[^:]:%ld", nm, &d); int t;
        if (!side) t = !strcmp(nm, "L0") ? L0 : !strcmp(nm, "L1") ? L1 : L01; else t = !strcmp(nm, "R0") ? R0 : !strcmp(nm, "R1") ? R1 : R5;
        tl_push_back(side ? &s.R : &s.L, t, d); } free(q); }
    return s;
}
/* evalCfg to a concrete tape: returns cells in buf (index = position), *head, *state */
static const int wl[3] = {5, 5, 2}; static const char *lw[3] = {"00000", "00001", "01"};
static const char *rw[3] = {"01", "11", "11111"};
static long eval_tape(Sys *s, unsigned char *buf, long span, long *head, int *state, long *lo, long *hi) {
    long h = span / 2; memset(buf, 0, span);
    /* left, outward from the head */
    long p;
    if (s->mode == B0) { *state = 1; p = h - 1; buf[p--] = 0; }      /* the view [0] */
    else { *state = s->mode == CL ? 2 : 5; p = h; }                     /* head on the first cell of eL */
    for (long i = 0; i < s->L.n; i++) { int t = s->L.t[i]; long rep = (t == L1) ? s->L.d[i] + 1 : 1; for (long r = 0; r < rep; r++) for (int j = 0; j < wl[t]; j++) buf[p--] = lw[t][j] - '0'; }
    *lo = p + 1;
    long q = (s->mode == B0) ? h : h + 1;
    if (s->mode == CL) buf[q++] = 1; if (s->mode == FL) { for (int j = 0; j < 4; j++) buf[q++] = 1; }
    for (long i = 0; i < s->R.n; i++) { int t = s->R.t[i]; long rep = s->R.d[i] + 1; for (long r = 0; r < rep; r++) for (const char *c = rw[t]; *c; c++) buf[q++] = *c - '0'; }
    buf[q++] = 1;   /* base */
    *hi = q - 1; *head = h; return 0;
}

/* c = valB(X) - valB(w_hi) at a B0 state whose R is encRDataR(false :: w0 :: w_hi) (no R5 on top).
 * Returns 0 if the state is not of that form.  *sign = -1/0/1, *blen = bit length of |c|, *w0, *N = |w| = 1 + |w_hi|. */
static int cval(Sys *s, int *sign, long *blen, int *w0, long *N, BL *cabs) {
    if (s->mode != B0 || (s->R.n && s->R.t[0] == R5)) return 0;
    BL w = decRDataR(s->R); if (w.n < 2 || w.b[0]) { bl_free(&w); return 0; }
    *w0 = w.b[1]; *N = w.n - 1; BL wh = bl_drop(w, 2); BL x = decLDataL(s->L);
    long n = (x.n > wh.n ? x.n : wh.n) + 1; int cmp = nat_cmp(x, wh);
    BL big = cmp >= 0 ? x : wh, sml = cmp >= 0 ? wh : x; BL d = bl_new(n); int br = 0;
    for (long i = 0; i < n; i++) { int v = (i < big.n ? big.b[i] : 0) - (i < sml.n ? sml.b[i] : 0) - br; br = v < 0; d.b[i] = v & 1; }
    long bl = n; while (bl > 0 && !d.b[bl - 1]) bl--; *blen = bl; *sign = cmp == 0 ? 0 : cmp;
    if (cabs) { d.n = bl; *cabs = d; } else bl_free(&d);
    bl_free(&w); bl_free(&wh); bl_free(&x); return 1;
}
static const char *SPEC = "1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB";
static int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
/* run the machine from evalCfg(a) until it equals evalCfg(b); return steps, -1 halt, -2 cap */
static long long check_step(Sys *a, Sys *b, long long cap, long span) {
    static unsigned char *t = 0, *u = 0; if (!t) { t = malloc(span); u = malloc(span); }
    long h, lo, hi, h2, lo2, hi2; int st, st2;
    eval_tape(a, t, span, &h, &st, &lo, &hi); eval_tape(b, u, span, &h2, &st2, &lo2, &hi2);
    /* align: compare windows relative to the head */
    long p = h;
    for (long long i = 0; i <= cap; i++) {
        if (i > 0 && st == st2 && t[p] == u[h2]) {
            /* compare all nonblank cells */
            long off = p - h2; int ok = 1; long A = lo < lo2 + off ? lo : lo2 + off, Bm = hi > hi2 + off ? hi : hi2 + off;
            for (long z = A; z <= Bm && ok; z++) { long zz = z - off; int x = (z >= 0 && z < span) ? t[z] : 0, y = (zz >= 0 && zz < span) ? u[zz] : 0; if (x != y) ok = 0; }
            if (ok) return i;
        }
        int x = t[p]; if (Hl[st][x]) return -1;
        t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (p < 2 || p > span - 3) return -3;
    }
    return -2;
}
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = SPEC + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    Sys s = parse("B0", "L1:0", "R0:0,R1:0");   /* s0 */
    if (argc > 1 && !strcmp(argv[1], "selftest")) {
        ov_print = 0;
        struct { int k; const char *m, *L, *R; } cp[] = {
            {32, "B0", "L1:0", "R5:3,R0:0,R1:3,R0:1,R1:1,R0:0,R1:1,R0:0,R1:0,R0:1"},
            {64, "B0", "L1:10", "R0:0,R1:0,R0:0,R1:1,R0:0,R1:0,R0:0,R1:0,R0:0,R1:1,R0:1,R1:0,R0:0"},
            {65, "CL", "L1:10", "R0:0,R1:3,R0:0,R1:0,R0:0,R1:0,R0:0,R1:1,R0:1,R1:0,R0:0"},
            {67, "B0", "L1:0", "R5:10,R0:0,R1:3,R0:0,R1:0,R0:0,R1:0,R0:0,R1:1,R0:1,R1:0,R0:0"},
            {70, "CL", "L1:11", "R0:0,R1:3,R0:0,R1:0,R0:0,R1:0,R0:0,R1:1,R0:0,R1:1,R0:0"},
            {90, "B0", "L0:0,L0:0,L0:0,L0:0,L1:2", "R0:2,R1:1,R0:1,R1:0,R0:0,R1:0,R0:0,R1:0,R0:5,R1:0,R0:0,R1:3,R0:9"},
            {109, "B0", "L1:0", "R5:9,R0:2,R1:1,R0:0,R1:1,R0:2,R1:1,R0:4,R1:0,R0:0,R1:3,R0:9"} };
        int k = 0, bad = 0;
        for (int c = 0; c < 7; c++) {
            while (k < cp[c].k) { Sys o; int kind; if (!stepMacro(&s, &o, &kind)) { printf("none at %d\n", k); return 1; } sys_free(&s); s = o; k++; }
            Sys e = parse(cp[c].m, cp[c].L, cp[c].R); int ok = sys_eq(&s, &e); printf("s%d %s\n", cp[c].k, ok ? "equal" : "DIFFERENT"); if (!ok) { sys_print(" ours", &s); sys_print(" theirs", &e); bad++; } sys_free(&e);
        }
        printf("selftest: %d mismatches\n", bad); return bad != 0;
    }
    if (argc > 1 && !strcmp(argv[1], "run")) {
        long long M = atoll(argv[2]); long long cap = argc > 3 ? atoll(argv[3]) : 0; long span = 1L << 22;
        long long checked = 0, skipped = 0, bad = 0, cnt[12] = {0};
        for (long long k = 0; k < M; k++) {
            Sys o; int kind;
            if (!stepMacro(&s, &o, &kind)) { printf("NONE (halting) at macro step %lld\n", k); sys_print(" state", &s); return 1; }
            cnt[kind]++;
            { static int have = 0; static BL c0; static int sg0; int sg, w0; long bl, N; BL ca;
              if (cval(&o, &sg, &bl, &w0, &N, &ca)) {
                  if (kind == 5) { if (have) bl_free(&c0); c0 = ca; sg0 = sg; have = 1;
                      if (getenv("CVAL") && bl < 64) { unsigned long long v = 0; for (long i = 0; i < bl; i++) v |= (unsigned long long)ca.b[i] << i; printf("  POSTC %c%llu\n", sg < 0 ? '-' : '+', v); }
                      printf("  POST c=%s2^%ld-ish (bitlen %ld)%s w0=%d N=%ld%s\n", sg < 0 ? "-" : "+", bl ? bl - 1 : 0, bl, (sg > 0 && bl == 1) ? " c=1!" : "", w0, N,
                             (sg > 0 && bl == 1 && !w0 && N % 2 == 0) ? "  => NEXT OVERFLOW HALTS" : ""); }
                  else if (have) { if (sg != sg0 || nat_cmp(ca, c0) != 0) { printf("  c CHANGED at macro %lld kind %d\n", k, kind); bl_free(&c0); c0 = ca; sg0 = sg; } else bl_free(&ca); }
                  else bl_free(&ca);
              } }
            if (kind == 5) { long nl = 0; for (long i = 0; i < o.L.n; i++) nl += o.L.t[i] == L1 ? o.L.d[i] + 1 : 1; long nr = 0; for (long i = 0; i < o.R.n; i++) nr += o.R.d[i] + 1;
                printf("  -> macro %lld: mode %d, %ld left digits, %ld right digits\n", k, o.mode, nl, nr); fflush(stdout); }
            if (cap > 0) {
                long long r = check_step(&s, &o, cap, span);
                if (r >= 1) checked++; else if (r == -2 || r == -3) skipped++; else { bad++; printf("MISMATCH at macro %lld (kind %d): %lld\n", k, kind, r); sys_print(" from", &s); sys_print(" to", &o); }
            }
            sys_free(&s); s = o;
        }
        printf("done %lld macros; overflows %ld; kinds:", M, ov_count); for (int i = 1; i <= 10; i++) printf(" %d:%lld", i, cnt[i]);
        if (cap > 0) printf("; real-machine checks: %lld equal, %lld too long, %lld mismatches", checked, skipped, bad);
        printf("\n"); sys_print("final", &s); return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "tape")) {
        ov_print = 0; long long M = atoll(argv[2]);
        for (long long k = 0; k < M; k++) { Sys o; int kind; if (!stepMacro(&s, &o, &kind)) return 1; sys_free(&s); s = o; }
        long span = 1L << 22; unsigned char *t = malloc(span); long h, lo, hi; int st; eval_tape(&s, t, span, &h, &st, &lo, &hi);
        printf("%c %ld ", 'A' + st, h - lo); for (long z = lo; z <= hi; z++) putchar('0' + t[z]); printf("\n"); return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "ovtapes")) {   /* write the evalCfg tape right after each of the first K overflows */
        ov_print = 0; long K = atol(argv[2]); const char *dir = argv[3]; long done = 0; long span = 1L << 23; unsigned char *t = malloc(span);
        while (done < K) { Sys o; int kind; if (!stepMacro(&s, &o, &kind)) { printf("none\n"); return 1; } sys_free(&s); s = o;
            if (kind == 5) { done++; char fn[512]; snprintf(fn, sizeof fn, "%s/ov%ld.tape", dir, done); FILE *f = fopen(fn, "w");
                long h, lo, hi; int st; eval_tape(&s, t, span, &h, &st, &lo, &hi); fprintf(f, "%c %ld ", 'A' + st, h - lo); for (long z = lo; z <= hi; z++) fputc('0' + t[z], f); fprintf(f, "\n"); fclose(f);
                printf("overflow %ld written (%s)%s\n", done, fn, last_halt_branch ? " HALTING BRANCH" : ""); fflush(stdout); } }
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "ovmap")) {   /* the overflow-to-overflow map M(z, w0, N) -> (z'', w0', N'), z'' = X' + remB(w_hi'),
                                                       iterated from the first overflow of s0's orbit; K overflows */
        ov_print = 0; long K = atol(argv[2]); int verbose = argc > 3;
        /* reach the first overflow input by stepMacro */
        BL z; int w0; long N;
        for (;;) { Sys o; int kind; BL w = decRDataR(s.R);
            if (s.mode == B0 && !(s.R.n && s.R.t[0] == R5) && w.n >= 2 && !w.b[0]) { BL wh = bl_drop(w, 2); int full = !nat_pos(remB(wh)); if (full) { z = decLDataL(s.L); w0 = w.b[1]; N = wh.n + 1; bl_free(&wh); bl_free(&w); break; } bl_free(&wh); }
            bl_free(&w); if (!stepMacro(&s, &o, &kind)) return 1; sys_free(&s); s = o; }
        for (long k = 1; k <= K; k++) {
            BL zt = trimB(z); long a = 0; while (a < zt.n && !zt.b[a]) a++;
            if (verbose || k % 1000 == 0) { printf("ov %ld: N=%ld w0=%d a=%ld |z|=%ld\n", k, N, w0, a, zt.n); fflush(stdout); }
            bl_free(&zt);
            Sys o = resolveOverflow(z, w0, N);
            if (last_halt_branch) { printf("HALTING BRANCH at overflow %ld (N=%ld)\n", k, N); return 1; }
            BL w = decRDataR(o.R); if (o.mode != B0 || (o.R.n && o.R.t[0] == R5) || w.n < 2 || w.b[0]) { printf("unexpected output form at %ld\n", k); return 2; }
            BL wh = bl_drop(w, 2), x = decLDataL(o.L), rm = remB(wh);
            if (getenv("STATS")) {   /* post-overflow c' = X' - w_hi': sign, bit length; |X'|, |w_hi'| (bit lengths) */
                int sg, w0p; long bl, Np; cval(&o, &sg, &bl, &w0p, &Np, 0);
                long bx = x.n; while (bx > 0 && !x.b[bx - 1]) bx--; long bw = wh.n; while (bw > 0 && !wh.b[bw - 1]) bw--;
                printf("STAT %ld N=%ld |z|=%ld a=%ld w0=%d -> N'=%ld w0'=%d c'%c bitlen=%ld |X'|=%ld |whi'|=%ld\n", k, N, (long)0, 0L, w0, Np, w0p, sg < 0 ? '-' : sg > 0 ? '+' : '0', bl, bx, bw);
            }
            /* z'' = x + rm (as a number); length N'' = |w| - 1 */
            long Nn = w.n - 1; BL zn = bl_new(Nn + 2); int cy = 0; for (long i = 0; i < Nn + 2; i++) { int v = (i < x.n ? x.b[i] : 0) + (i < rm.n ? rm.b[i] : 0) + cy; zn.b[i] = v & 1; cy = v >> 1; }
            long top = Nn + 2; while (top > 0 && !zn.b[top - 1]) top--; if (top > Nn) { printf("z'' >= 2^N'' at %ld (ValidState would be broken)\n", k); return 3; }
            zn.n = Nn; bl_free(&z); z = zn; w0 = w.b[1]; N = Nn;
            bl_free(&w); bl_free(&wh); bl_free(&x); bl_free(&rm); sys_free(&o);
        }
        printf("no halting branch in %ld overflows; last N=%ld\n", K, N); return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "pretape")) {   /* the pre-overflow B0 state for (z decimal, w0, N), as a tape */
        unsigned long long zv = strtoull(argv[2], 0, 10); int w0 = atoi(argv[3]); long N = atol(argv[4]);
        BL z = bl_new(N); for (long i = 0; i < N && i < 64; i++) z.b[i] = (zv >> i) & 1;
        BL w = bl_new(N + 1); w.b[0] = 0; w.b[1] = w0; for (long i = 2; i < N + 1; i++) w.b[i] = 1;
        Sys t0 = mk(B0, encLDataL(z), encRDataR(w));
        long span = 1L << 22; unsigned char *t = malloc(span); long h, lo, hi; int st; eval_tape(&t0, t, span, &h, &st, &lo, &hi);
        printf("%c %ld ", 'A' + st, h - lo); for (long q = lo; q <= hi; q++) putchar('0' + t[q]); printf("\n");
        ov_print = 1; Sys o = resolveOverflow(z, w0, N); int sg, w0p; long bl, Np; if (cval(&o, &sg, &bl, &w0p, &Np, 0)) fprintf(stderr, "post: c'%c bitlen %ld w0'=%d N'=%ld\n", sg < 0 ? '-' : '+', bl, w0p, Np);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "brute")) {   /* all inputs (z, w0, N) of resolveOverflow with 0 < z < 2^N: is the output ever c=1, w0=0, N even? */
        ov_print = 0; long N1 = atol(argv[2]), N2 = atol(argv[3]);
        for (long N = N1; N <= N2; N++) { long long hits = 0, tot = 0, c1 = 0;
            for (int w0 = 0; w0 < 2; w0++) for (unsigned long long zv = 1; zv < (1ULL << N); zv++) {
                BL z = bl_new(N); for (long i = 0; i < N; i++) z.b[i] = (zv >> i) & 1;
                Sys o = resolveOverflow(z, w0, N); bl_free(&z); tot++;
                if (last_halt_branch) { sys_free(&o); continue; }
                int sg, w0p; long bl, Np;
                if (!cval(&o, &sg, &bl, &w0p, &Np, 0)) { printf("N=%ld z=%llu w0=%d: output not a plain B0\n", N, zv, w0); sys_free(&o); continue; }
                if (sg > 0 && bl == 1) { c1++; if (getenv("LIST")) { printf("  c'=1: N=%ld w0=%d z=", N, w0); for (long i = N - 1; i >= 0; i--) putchar('0' + ((zv >> i) & 1)); printf(" -> w0'=%d N'=%ld\n", w0p, Np); } if (!w0p && Np % 2 == 0) { hits++; if (hits <= 5) printf("  HIT N=%ld w0=%d z=%llu -> N'=%ld\n", N, w0, zv, Np); } }
                sys_free(&o); }
            printf("N=%ld: %lld inputs, c'=1 in %lld, c'=1 & w0'=0 & N' even in %lld\n", N, tot, c1, hits); fflush(stdout); }
        return 0;
    }
    fprintf(stderr, "usage\n"); return 2;
}
