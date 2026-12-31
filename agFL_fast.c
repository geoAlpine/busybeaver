/* agEJ_rules.c (agent EJ, 2026-12-31): F15 / F14 as a TM-free rewriting system.
 *
 * The state is a tape  L | R  at an A0 event (state A on the first of the two marker cells, AGDF), stored as two
 * run-length stacks.  NO Turing-machine step is ever executed.  Every move is one of these rules, each of them a
 * rule_check-certified TM segment (files in brackets) or, for SKIP, a hand lemma:
 *   I      L | 0 1^k 0 R'                 -> L 111 0^(k-1) | R'                          [agDF_macro MAC_I]
 *   II1    L' 1 0 1^j | 1 R''              -> L' | 1^(j+2) 0 R''                          [agDF_macro MAC_II1]
 *   II0H   L' 0^z 1^j | 1 R'' (z >= 3)     -> L' 0^(z-3) | 0 1^(j+2) 0 R''   (II0H then I = MAC_II0) [agDF_macro]
 *   EXT    L' 1 0 111 | 0 0 $              -> L' | 1110 1011 $                (tail of rule EXT after MAC_I) [agDU_end]
 *   CUT    S 0 0 (1110)^s | 0 0 W          -> S | (1110)^(s+1) W                           [agDU_end CUT]
 *   D1EP   1^(n+4) 0 (1110)^s | 0 0 W      -> 1^n 0 0 0 | (1110)^(s+1) W                   [agDW_ep D1EP]
 *   RB4    1^(n+4) 0 0 1^m | 1 R'          -> 1^n 0 0 0 | 0 1^(m+2) 0 R'                   [agDW_ep RB4]
 *   RB3SS  0 0 (1110)^s 111 0 0 1^m | 1 R' -> | (1110)^s 111 0 0 1^(m+2) 0 R'             [agDY_ep RB3SS]
 *   RB3C4S 1^(n+4) 0 (1110)^s 111 0 0 1^m | 1 R' -> 1^n 0 0 0 | (1110)^s 111 0 0 1^(m+2) 0 R'  [agDY_ep RB3C4S]
 *   SKIP   at an I event with k = 2, or k = 3m+1 and R' starting with 1: the A-odometer on the digit list
 *          (AGDU DU-2; DW-G, DU-1, DQ-1), if no carry reaches a non-digit cell.            [hand lemmas]
 * If no rule applies, the run stops with "X" and prints the configuration.  X is the only way the run can end.
 *
 * Start: the INIT configurations certified by agEA_init.rule (F15: root return #31, F14: #26).
 * usage: agEJ_rules A|B NROOT MODE [FLAGS]
 *   MODE 1: RET lines "RET #k n=N : <digit list> |[b] <end runs> $" in the format of agEE_fast MODE 1, and EV lines
 *   MODE 0: RET lines "RET L: | R: <runs> $" in the format of agEE_fast MODE 0 (full tape at every root return)
 *   MODE 2: summary only (far runs): one line per root call with an episode, progress lines, and the END line
 *   MODE 3: one line per root call with skip counts
 *   FLAGS bit 1: borrow relaxation (a D3 1->2 borrow from a non-digit cell is allowed if that cell is 1; DU-2a/DQ-D)
 *   FLAGS bit 2: FRAMERUN (a run of frame steps on one frame at once, bisection on the run length; DQ-A, DW-G)
 *   FLAGS bit 4: no acceleration at all (the pure 9 rules; MAC_II0 as one rule except on a blank L, see below)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
typedef unsigned long long ull;
#define INF ((ll)1 << 60)
#define MAXR (1 << 21)

/* ---------- run-length stacks: index n-1 is the top (the cell next to the marker) ---------- */
typedef struct { int n; int *b; ll *l; } stk;
static stk L, R;
static void sinit(stk *s) { s->n = 0; s->b = malloc(sizeof(int) * MAXR); s->l = malloc(sizeof(ll) * MAXR); }
static void spush(stk *s, int b, ll k) {
    if (k <= 0) return;
    if (s->n == 0 && b == 0) return;                       /* zeros on an empty stack are blank */
    if (s->n && s->b[s->n - 1] == b) { s->l[s->n - 1] += k; return; }
    if (s->n >= MAXR) { printf("STACK OVF\n"); exit(2); }
    s->b[s->n] = b; s->l[s->n] = k; s->n++;
}
static int sbit(const stk *s, int d) { return d < s->n ? s->b[s->n - 1 - d] : 0; }
static ll slen(const stk *s, int d) { return d < s->n ? s->l[s->n - 1 - d] : INF; }
/* remove k cells of bit b from the top; blank supplies zeros */
static void spop(stk *s, int b, ll k) {
    while (k > 0) {
        if (s->n == 0) { if (b != 0) { printf("POP FAIL\n"); exit(2); } return; }
        if (s->b[s->n - 1] != b) { printf("POP MISMATCH want %d\n", b); exit(2); }
        ll t = s->l[s->n - 1] < k ? s->l[s->n - 1] : k;
        s->l[s->n - 1] -= t; k -= t; if (s->l[s->n - 1] == 0) s->n--;
    }
}
static void pushblocks(stk *s, ll cnt) { for (ll i = 0; i < cnt; i++) { spush(s, 0, 1); spush(s, 1, 3); } } /* R: (1110)^cnt in front */

/* ---------- big integers ---------- */
#define NL 4096
typedef struct { int n; ull w[NL]; } bn;
static void bn_set(bn *a, ull v) { a->n = v ? 1 : 0; a->w[0] = v; }
static void bn_trim(bn *a) { while (a->n > 0 && a->w[a->n - 1] == 0) a->n--; }
static void bn_pow2(bn *a, ll k) { if (k / 64 >= NL - 2) { printf("BN OVF\n"); exit(4); } a->n = (int)(k / 64) + 1; memset(a->w, 0, 8 * a->n); a->w[k / 64] = 1ULL << (k % 64); }
static void bn_add(bn *a, ull v) { int i = 0; while (v) { if (i >= a->n) { if (i >= NL) { printf("BN OVF\n"); exit(4); } a->w[i] = 0; a->n = i + 1; } ull o = a->w[i]; a->w[i] += v; v = a->w[i] < o; i++; } }
static void bn_shr(bn *a, int s) { if (!s) return; for (int i = 0; i < a->n; i++) { a->w[i] >>= s; if (i + 1 < a->n) a->w[i] |= a->w[i + 1] << (64 - s); } bn_trim(a); }
static int bn_bits(const bn *a) { return a->n ? (a->n - 1) * 64 + 64 - __builtin_clzll(a->w[a->n - 1]) : 0; }
static void bn_shl(bn *a, ll s) {
    if (s <= 0 || a->n == 0) return;
    if (bn_bits(a) + s > (ll)(NL - 2) * 64) { printf("BN OVF\n"); exit(4); }
    ll q = s / 64; int r = (int)(s % 64); int nn = a->n + (int)q + 1;
    for (int i = nn - 1; i >= 0; i--) { ull v = 0; ll src = i - q; if (src >= 0 && src < a->n) v = a->w[src] << r; if (r && src - 1 >= 0 && src - 1 < a->n) v |= a->w[src - 1] >> (64 - r); a->w[i] = v; }
    a->n = nn; bn_trim(a);
}
static int bn_ge(const bn *a, ull v) { return a->n > 1 || (a->n == 1 && a->w[0] >= v); }
static ull bn_lo(const bn *a) { return a->n ? a->w[0] : 0; }

/* ---------- digit reader on R ----------
 * A cursor (d, u): run index d counted from the top, u cells of it already consumed.  "virt": the next digit's first cell
 * (always a 1) was borrowed by the previous digit and is not on the tape.                                              */
typedef struct { int d; ll u; } cur;
typedef struct { int t; ll p; int s; } dig;               /* t = 3: D3 in state s;  t = 1: D_p in state s */
static ll crem(const cur *c) { ll x = slen(&R, c->d); return x >= INF ? INF : x - c->u; }
static void cnorm(cur *c) { while (c->d < R.n && c->u >= slen(&R, c->d)) { c->d++; c->u = 0; } }
static int cbit(const cur *c) { return sbit(&R, c->d); }
/* read one digit; 1 on success.  Grammar (AGDU DU-2): D3.0 1110, D3.1 1010, D3.2 11110.tl, D3.3 10110.tl,
 * D_p.1 1^(p+2) 0, D_p.0 1 0 1^p 0 (p = 1 mod 3, p >= 4).  The digit's final 0 may be the blank.                      */
static int rdig(cur *c, int *virt, dig *g) {
    cnorm(c);
    ll a = *virt;
    if (c->d < R.n && cbit(c) == 1) { a += crem(c); c->d++; c->u = 0; }
    if (a == 0) return 0;
    int atend = (c->d >= R.n);
    if (a >= 2) {
        if (a == 3) { g->t = 3; g->s = 0; *virt = 0; }
        else if (a == 4) { g->t = 3; g->s = 2; *virt = 1; }
        else if (a % 3 == 0) { g->t = 1; g->p = a - 2; g->s = 1; *virt = 0; }
        else return 0;
        if (!atend) c->u++;
        return 1;
    }
    /* a == 1: need exactly one 0, then a 1-run */
    if (atend || crem(c) != 1) return 0;
    c->d++; c->u = 0;
    if (c->d >= R.n || cbit(c) != 1) return 0;
    ll a2 = crem(c); c->d++; c->u = 0;
    if (a2 == 1) { g->t = 3; g->s = 1; *virt = 0; }
    else if (a2 == 2) { g->t = 3; g->s = 3; *virt = 1; }
    else if (a2 >= 4 && a2 % 3 == 1) { g->t = 1; g->p = a2; g->s = 0; *virt = 0; }
    else return 0;
    if (c->d < R.n) c->u++;
    return 1;
}
/* encode digits into a run list (left to right) */
static int eb[1 << 22]; static ll el[1 << 22]; static int en;
static void eput(int b, ll k) { if (k <= 0) return; if (en && eb[en - 1] == b) el[en - 1] += k; else { eb[en] = b; el[en] = k; en++; } }
static void edig(const dig *g, int virtin) {
    int cb[4]; ll cl[4]; int k = 0;
    if (g->t == 3) {
        if (g->s == 0) { cb[0] = 1; cl[0] = 3; cb[1] = 0; cl[1] = 1; k = 2; }
        else if (g->s == 1) { cb[0] = 1; cl[0] = 1; cb[1] = 0; cl[1] = 1; cb[2] = 1; cl[2] = 1; cb[3] = 0; cl[3] = 1; k = 4; }
        else if (g->s == 2) { cb[0] = 1; cl[0] = 4; cb[1] = 0; cl[1] = 1; k = 2; }
        else { cb[0] = 1; cl[0] = 1; cb[1] = 0; cl[1] = 1; cb[2] = 1; cl[2] = 2; cb[3] = 0; cl[3] = 1; k = 4; }
    } else if (g->s == 1) { cb[0] = 1; cl[0] = g->p + 2; cb[1] = 0; cl[1] = 1; k = 2; }
    else { cb[0] = 1; cl[0] = 1; cb[1] = 0; cl[1] = 1; cb[2] = 1; cl[2] = g->p; cb[3] = 0; cl[3] = 1; k = 4; }
    if (virtin) cl[0]--;
    for (int i = 0; i < k; i++) eput(cb[i], cl[i]);
}
static int borrows(const dig *g) { return g->t == 3 && g->s >= 2; }

/* ---------- the odometer skip ---------- */
static int FLAGS;
static ull nskip, nskipfail;
static int maxbits;
#define MAXD (1 << 20)
static dig dd[MAXD];
/* The A-odometer: N ticks (destroyed) applied to the word that starts at R cursor {2,1} (just after "0 1^k 0"),
 * the first digit's first cell being virtual iff virt = 1.  On success the cells "0 1^k 0" and the touched digits are
 * replaced by the new encoding and 1 is returned; on a wall nothing changes and 0 is returned.                       */
static bn N;
static int odo(int virt) {
    cur c = { 2, 1 };
    int nd = 0, endvirt = -1;   /* endvirt: borrow relaxation used at the end (the borrowed cell is the first cell of a non-digit) */
    for (;;) {
        if (nd >= MAXD - 2) { nskipfail++; return 0; }
        dig g; cur c0 = c; int v0 = virt;
        if (!rdig(&c, &virt, &g)) {
            (void)c0; (void)v0;
            nskipfail++; return 0;   /* a carry (N > 0) reaches a non-digit cell: wall */
        }
        { int b = bn_bits(&N); if (b > maxbits) maxbits = b; }
        int need = 0;
        if (g.t == 3) {
            int s = g.s; ull k0 = (ull)(((1 - s) % 4 + 4) % 4 + 1);
            if (bn_ge(&N, k0)) need = 1;                    /* the 1 -> 2 transition happens: the next cell is borrowed */
            bn_add(&N, (ull)s); g.s = (int)(bn_lo(&N) & 3); bn_shr(&N, 2);
        } else {
            int s = g.s; ll j = (g.p - 1) / 3;
            int ns = (int)((bn_lo(&N) + (ull)s) & 1);
            if (s == 0) bn_add(&N, 1);
            bn_shr(&N, 1); bn_shl(&N, j - 1);
            g.s = ns;
        }
        dd[nd++] = g;
        if (N.n == 0) {
            if (need) {
                int v2 = virt; dig g2; cur c2 = c;
                if (rdig(&c2, &v2, &g2)) { c = c2; virt = v2; dd[nd++] = g2; }
                else if (FLAGS & 1) {
                    /* relaxation: the borrowed cell is the first cell of a non-digit; it must be a 1 (DQ-D) */
                    cur c3 = c; cnorm(&c3);
                    if (virt) { nskipfail++; return 0; }          /* cannot happen: the digit borrowed already */
                    if (c3.d >= R.n || sbit(&R, c3.d) != 1) { nskipfail++; return 0; }
                    endvirt = 1;
                } else { nskipfail++; return 0; }
            }
            break;
        }
    }
    /* commit: remove the consumed cells, re-encode */
    cnorm(&c);
    int dpop = c.d; ll upop = c.u;
    for (int i = 0; i < dpop && R.n > 0; i++) R.n--;
    if (R.n > 0 && upop > 0) { R.l[R.n - 1] -= upop; if (R.l[R.n - 1] == 0) R.n--; }
    en = 0; int v = 0;
    for (int i = 0; i < nd; i++) { edig(&dd[i], v); v = borrows(&dd[i]); }
    /* virt = 1 means the cell after the parsed digits was already borrowed in the input (it is not on the tape) */
    int inv = (endvirt == 1) ? 0 : virt;
    if (v != inv) {
        if (endvirt == 1 && v == 1) { /* the last digit now borrows the next (non-digit) cell, which is a 1 */ spop(&R, 1, 1); }
        else if (v == 0 && inv == 1) { eput(1, 1); }
        else { printf("SKIP BORROW MISMATCH\n"); exit(5); }
    }
    for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
    return 1;
}
/* SKIP: R = 0 1^k 0 Y at an I event (DW-G / DU-1 / DU-2): the call is replaced by its return  1^(k+1) | 1 T_k(Y)
 * (k = 2: 1^2 | 1 A(1Y)).                                                                                           */
static int tryskip(void) {
    ll k = slen(&R, 1); int virt;
    if (slen(&R, 2) >= INF) return 0;
    if (k == 2) { virt = 1; bn_set(&N, 1); }
    else if (k >= 4 && k % 3 == 1) { if (slen(&R, 2) != 1 || R.n < 4) return 0; virt = 0; bn_pow2(&N, (k - 4) / 3); }
    else return 0;
    if (!odo(virt)) return 0;
    spush(&R, 1, 1);
    spush(&L, 1, k == 2 ? 2 : k + 1);
    nskip++;
    return 1;
}
/* FRAMERUN (FLAGS & 2).  At an I event  L = L' 0^f | 0 1^k 0 Y  with f >= 3 (the whole top 0-run of L) and k = 2, or
 * k = 3a+1 >= 4 with Y starting with 1: the next s <= f/3 frame steps T_k, T_(k+3), ... (k = 2: T_2, T_4, T_7, ...)
 * on the frames f, f-3, ..., each followed by II0H (DQ-A, z >= 3), act as the law says (DW-G, base 0) if their
 * ticks reach no wall.  s steps give  L' 0^(f-3s) | 0 1^(k') 0 A^N(Y~)  with k' = 3s+1 (k = 2) or k+3s, and
 * N = 2^(s-1) (k = 2, Y~ = 1Y) or 2^(a-1) (2^s - 1) (Y~ = Y).  The largest such s is found by bisection (the wall
 * test is monotone in N).  If s = 0 nothing is done and the normal I event / SKIP follows.                     */
static ull nfrun, nfrunsteps;
static void setN(ll k, ll sst) {
    if (k == 2) { bn_pow2(&N, sst - 1); return; }
    ll a = (k - 1) / 3; ll lo = a - 1, hi = a - 1 + sst;   /* bits lo .. hi-1 set */
    if (hi / 64 >= NL - 2) { printf("BN OVF\n"); exit(4); }
    N.n = (int)((hi - 1) / 64) + 1; memset(N.w, 0, 8 * N.n);
    for (ll b = lo; b < hi; b++) N.w[b / 64] |= 1ULL << (b % 64);
}
/* save / restore R around trial runs of odo() */
static int Rsn; static int *Rsb; static ll *Rsl;
static void Rsave(void) { Rsn = R.n; memcpy(Rsb, R.b, sizeof(int) * R.n); memcpy(Rsl, R.l, sizeof(ll) * R.n); }
static void Rrest(void) { R.n = Rsn; memcpy(R.b, Rsb, sizeof(int) * Rsn); memcpy(R.l, Rsl, sizeof(ll) * Rsn); }
static int tryrun(void) {
    ll k = slen(&R, 1);
    if (slen(&R, 2) >= INF) return 0;
    if (!(k == 2 || (k >= 4 && k % 3 == 1 && slen(&R, 2) == 1 && R.n >= 4))) return 0;
    if (sbit(&L, 0) != 0) return 0;
    ll f = slen(&L, 0);
    if (f >= INF || f < 3) return 0;
    ll S = f / 3; int virt = (k == 2);
    /* find the largest s in [0, S] whose N reaches no wall; odo() only changes R on success, so test on a copy */
    ll lo = 0, hi = S;
    /* fast path: whole run */
    setN(k, S); if (odo(virt)) { lo = S; goto done; }
    if (S == 1) return 0;
    hi = S - 1;   /* invariant: lo works (0 trivially), every s > hi fails */
    while (lo < hi) {
        ll mid = (lo + hi + 1) / 2;
        Rsave(); setN(k, mid);
        if (odo(virt)) { Rrest(); lo = mid; } else hi = mid - 1;
    }
    if (lo == 0) return 0;
    setN(k, lo); if (!odo(virt)) { printf("FRAMERUN INCONSISTENT\n"); exit(6); }
done:
    { ll kp = (k == 2) ? 3 * lo + 1 : k + 3 * lo;
      spush(&R, 0, 1); spush(&R, 1, kp); spush(&R, 0, 1);
      spop(&L, 0, 3 * lo); }
    nfrun++; nfrunsteps += lo;
    return 1;
}
/* ---------- printing ---------- */
static void prdigits(void) {
    cur c = { 2, 1 }; int virt = 0;
    for (;;) {
        dig g; cur c0 = c; int v0 = virt;
        if (!rdig(&c, &virt, &g)) { c = c0; virt = v0; break; }
        if (g.t == 3) printf(" 3.%d", g.s); else printf(" D%lld.%d", g.p, g.s);
    }
    cnorm(&c);
    printf(" |%s", virt ? "b" : "");
    int k = 0; for (int d = c.d; d < R.n && k < 12; d++, k++) printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d) - (d == c.d ? c.u : 0));
    if (c.d < R.n && R.n - c.d > 12) printf(" ...(%d runs)", R.n - c.d);
    printf(" $\n");
}
static void dumpR(void) { printf("RET L: | R:"); for (int d = 0; d < R.n; d++) printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d)); printf(" $\n"); }
static int MODE;
static void Xstop(const char *why) {
    printf("X %s\n  L:", why); for (int d = L.n - 1; d >= 0 && d >= L.n - 40; d--) printf(" %c%lld", L.b[d] ? 'a' : '.', L.l[d]);
    printf(" (top last)\n  R:"); for (int d = 0; d < R.n && d < 40; d++) printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d)); printf("\n");
    fflush(stdout); exit(7);
}
static ull nEXT, nCUT, nD1, nRB4, nRBSS, nRBC4;
static ll evroot; static char evbuf[4096]; static int evlen;
static void ev(const char *fmt, ll a, ll b2) { if (MODE == 1) { printf(fmt, a, b2); printf("\n"); } else if (MODE >= 2 && evlen < 3900) evlen += snprintf(evbuf + evlen, 4096 - evlen, fmt, a, b2), evbuf[evlen++] = ';', evbuf[evlen] = 0; }

/* ---------- RA: R starts with 0 0 ---------- */
static void doRA(void) {
    if (sbit(&L, 0) == 1) {
        /* EXT: L' 1 0 111 | 0 0 $ */
        if (slen(&L, 0) == 3 && slen(&L, 1) == 1 && sbit(&L, 2) == 1 && R.n == 0) {
            spop(&L, 1, 3); spop(&L, 0, 1); spop(&L, 1, 1);
            spush(&R, 1, 2); spush(&R, 0, 1); spush(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, 3);   /* 1110 1011 */
            nEXT++; ev("EV EXT", 0, 0); return;
        }
        Xstop("RA with L ending in 1, not the EXT shape");
    }
    /* count blocks 1110 at the top of L: runs (0,1),(1,3) */
    int d = 0; ll s = 0;
    while (sbit(&L, d) == 0 && slen(&L, d) == 1 && d + 1 < L.n && sbit(&L, d + 1) == 1 && slen(&L, d + 1) == 3) { s++; d += 2; }
    ll z = slen(&L, d);                     /* the 0-run under the blocks (INF = blank) */
    if (z >= 2) {
        /* CUT: S 0 0 (1110)^s | 0 0 W -> S | (1110)^(s+1) W */
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 2);
        spop(&R, 0, 2); pushblocks(&R, s + 1);
        nCUT++; ev("EV CUT s=%lld f=%lld", s, z >= INF ? -1 : z); return;
    }
    ll e = slen(&L, d + 1);
    if (z == 1 && e >= 4 && e < INF) {
        /* D1EP: 1^(n+4) 0 (1110)^s | 0 0 W -> 1^n 0 0 0 | (1110)^(s+1) W */
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 1); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 0, 2); pushblocks(&R, s + 1);
        nD1++; ev("EV D1 s=%lld face=%lld", s, e); return;
    }
    Xstop("RA: no rule (face run below the blocks is 1 or 2)");
}
/* ---------- RB: R starts with 1, L = ... 0 0 1^m ---------- */
static void doRB(void) {
    int d = 0; ll m = 0;
    if (sbit(&L, 0) == 1) { m = slen(&L, 0); d = 1; }
    /* d: the 0-run of length 2 */
    ll f1 = slen(&L, d + 1);
    if (f1 >= INF) Xstop("RB: nothing below the 0 0");
    if (f1 >= 4) {
        /* RB4: 1^(n+4) 0 0 1^m | 1 R' -> 1^n 0 0 0 | 0 1^(m+2) 0 R' */
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 1);
        nRB4++; ev("EV RB4 face=%lld m=%lld", f1, m); return;
    }
    if (f1 != 3) Xstop("RB: face run 1 or 2");
    /* faces 3: the 111 of the call, then blocks */
    int e = d + 2; ll s = 0;
    while (sbit(&L, e) == 0 && slen(&L, e) == 1 && e + 1 < L.n && sbit(&L, e + 1) == 1 && slen(&L, e + 1) == 3) { s++; e += 2; }
    ll z = slen(&L, e);
    /* the new R: (1110)^s 111 0 0 1^(m+2) 0 R' */
    if (z >= 2) {
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 3);
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 2);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 2); spush(&R, 1, 3); pushblocks(&R, s);
        nRBSS++; ev("EV RB3SS s=%lld f=%lld", s, z >= INF ? -1 : z); return;
    }
    ll ee = slen(&L, e + 1);
    if (z == 1 && ee >= 4 && ee < INF) {
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 3);
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 1); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 2); spush(&R, 1, 3); pushblocks(&R, s);
        nRBC4++; ev("EV RB3C4S s=%lld face=%lld", s, ee); return;
    }
    Xstop("RB: no rule (face run under the blocks is 1 or 2)");
}

/* INIT configurations (agEA_init.rule, Q lines; R after the marker) */
static const char *INIT15 = "0^1 1^4 0^1 1^15 0^1 1^18 0^1 1^1 0^1 1^22 0^1 1^1 0^1 1^1 0^1 1^4 0^1 1^2 0^1 1^1 0^1 1^2 0^1 1^2 0^1 1^3 0^1 1^1 0^1 1^1 0^1 1^3 0^1 1^3 0^1 1^3";
static const char *INIT14 = "0^1 1^40 0^1 1^3 0^1 1^1 0^1 1^13 0^1 1^1 0^1 1^1 0^1 1^1 0^1 1^2 0^1 1^3 0^1 1^2 0^1 1^3 0^1 1^3 0^1 1^3 0^2 1^2 0^2 1^1 0^1 1^3 0^1 1^3 0^1 1^3 0^1 1^3";

/* ======================================================================================================================
 * agFL_fast.c (agent FL, 2026-12-31): agEJ_rules.c (above, unchanged except this header block) plus an EVENT SKIPPER.
 *
 * Closing-time picture (AGFL §1).  At a root return  | 0 1^n 0 enc(X),  n = 3m+1, the root call gives 2^(m-1) ticks to
 * the digit list.  Walk the exponent over the prefix (the digits before V = the last maximal D3 block): e -= 2 at a D3,
 * e += j-2 at a D_p (p = 3j+1).  If every prefix D3 gets e >= 2 and every prefix D_p gets e >= 1, the prefix is unchanged
 * (Lemma EJ-A) and V gets 2^e ticks, e = e_V.  The CHARGE  Q := val(V) - 2^(e_V)  is then invariant: val += 2^e, e += 1.
 * JUMP: let r = val mod 4^(nu-1) (V without its top digit).  The next t calls all keep the top digit of V iff
 * 2^e (2^t - 1) < 4^(nu-1) - r.  For the largest such t >= 1 the t root calls are replaced by
 *      n -> n + 3t,   val(V) -> val(V) + 2^e (2^t - 1),   prefix and W unchanged.
 * Each replaced call is exactly one successful SKIP of agEJ_rules (the A-odometer of the root call T_n reaches no
 * wall: every carry ends strictly below V's top digit, so every borrow is taken from a digit), followed by MAC_II0 on
 * the blank L, i.e. the return  | 0 1^(n+3) 0 enc(X').  Calls that touch V's top digit (EXT, W absorptions, the end
 * events RA, and everything inside them) are run by agEJ's rules unchanged.
 * CHECK = 1: at every jump the t calls are ALSO run by agEJ's rules from the same state and the full tape is compared.
 *
 * usage: agFL_fast A|B NROOT MODE FLAGS JUMP CHECK
 *   MODE 1: RET lines (agEJ MODE 1 format) at every visited root return, J lines "J #k t=T" at every jump
 *   MODE 2: agEJ MODE 2 (episode calls) + P lines;  MODE 5: one 'B' line per RA call (closing-time data, see below)
 *   JUMP 0: plain agEJ_rules;  JUMP 1: jumps on
 * ==================================================================================================================== */
static ll root; static ull nev;
static ull nEVall;  /* number of EV-type rule applications so far */
static void onestep(void) {
    nev++;
    if (sbit(&R, 0) == 0) {
        if (slen(&R, 0) == 1 && sbit(&R, 1) == 1) {
            ll k = slen(&R, 1);
            if (!(FLAGS & 4)) { if ((FLAGS & 2) && tryrun()) return; if (tryskip()) return; }
            spop(&R, 0, 1); spop(&R, 1, k); if (R.n) spop(&R, 0, 1);
            spush(&L, 1, 3); spush(&L, 0, k - 1);
            return;
        }
        nEVall++; doRA(); return;
    }
    ll j, z; if (sbit(&L, 0) == 1) { j = slen(&L, 0); z = slen(&L, 1); } else { j = 0; z = slen(&L, 0); }
    if (z == 1) { if (j) spop(&L, 1, j); spop(&L, 0, 1); spop(&L, 1, 1); spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, j + 2); return; }
    if (z >= 3) {
        if (j) spop(&L, 1, j);
        if (z < INF) spop(&L, 0, 3);
        spop(&R, 1, 1);
        if ((FLAGS & 4) && L.n > 0) { spush(&L, 1, 3); spush(&L, 0, j + 1); return; }
        spush(&R, 0, 1); spush(&R, 1, j + 2); spush(&R, 0, 1); return;
    }
    nEVall++; doRB();
}
/* ---------- the jump ---------- */
static dig jd[MAXD];
static unsigned char vb[2 * MAXD + 8];          /* bits of val(V) */
static int Jsn; static int *Jsb; static ll *Jsl;  /* jumped R (check mode) */
static ull njump, njumpcalls, nchk, nchkbad;
/* parse the root word; returns nd, sets the end cursor and virt; -1 if the header is not a root header */
static int parseroot(cur *cend, int *vend) {
    if (!(sbit(&R, 0) == 0 && slen(&R, 0) == 1 && sbit(&R, 1) == 1 && R.n >= 4 && sbit(&R, 2) == 0 && slen(&R, 2) == 1)) return -1;
    cur c = { 2, 1 }; int virt = 0, nd = 0;
    for (;;) {
        dig g; cur c0 = c; int v0 = virt;
        if (nd >= MAXD - 2) return -1;
        if (!rdig(&c, &virt, &g)) { c = c0; virt = v0; break; }
        jd[nd++] = g;
    }
    *cend = c; *vend = virt; return nd;
}
/* compute the jump length t (0 = no jump); on t >= 1 fills vb, nu, iv, e */
static int JIV, JNU; static ll JE;
static ll jumplen(int nd) {
    ll n = slen(&R, 1); if (n < 4 || n % 3 != 1) return 0;
    ll m = (n - 1) / 3;
    int iv = nd; while (iv > 0 && jd[iv - 1].t == 3) iv--;
    int nu = nd - iv; if (nu < 2) return 0;
    ll e = m - 1;
    for (int i = 0; i < iv; i++) {
        if (jd[i].t == 3) { if (e < 2) return 0; e -= 2; }
        else { if (e < 1) return 0; e += (jd[i].p - 1) / 3 - 2; }
    }
    if (e < 0) return 0;
    ll B = 2 * (ll)(nu - 1);                 /* bits of V below the top digit */
    if (e >= B) return 0;
    for (int i = 0; i < nu; i++) { vb[2 * i] = jd[iv + i].s & 1; vb[2 * i + 1] = (jd[iv + i].s >> 1) & 1; }
    /* y = bits e..B-1 of ~r ; t = bitlen(y+1) - 1 */
    ll p = -1; for (ll i = B - 1; i >= e; i--) if (vb[i] == 0) { p = i; break; }   /* highest zero bit of r = highest one of ~r */
    if (p < 0) return 0;                       /* y = 0 */
    ll bl = p - e + 1; int allones = 1;
    for (ll i = e; i <= p; i++) if (vb[i] != 0) { allones = 0; break; }
    ll t = bl - 1 + allones;
    JIV = iv; JNU = nu; JE = e;
    return t;
}
static void applyjump(int nd, cur cend, int vend, ll t) {
    /* val += 2^e (2^t - 1): add ones at bits e .. e+t-1 */
    int carry = 0; ll B = 2 * (ll)(JNU - 1);
    for (ll i = JE; i < B; i++) { int a = (i < JE + t); int s = vb[i] + a + carry; vb[i] = s & 1; carry = s >> 1; if (i >= JE + t && !carry) break; }
    if (carry) { printf("JUMP OVERFLOW\n"); exit(9); }
    for (int i = 0; i < JNU - 1; i++) jd[JIV + i].s = vb[2 * i] | (vb[2 * i + 1] << 1);
    ll n = slen(&R, 1);
    /* commit as in odo(): remove the header and the digits, re-encode, re-attach the rest */
    cur c = cend; cnorm(&c);
    int dpop = c.d; ll upop = c.u;
    for (int i = 0; i < dpop && R.n > 0; i++) R.n--;
    if (R.n > 0 && upop > 0) { R.l[R.n - 1] -= upop; if (R.l[R.n - 1] == 0) R.n--; }
    en = 0; int v = 0;
    for (int i = 0; i < nd; i++) { edig(&jd[i], v); v = borrows(&jd[i]); }
    if (v != vend) { printf("JUMP BORROW MISMATCH\n"); exit(9); }
    for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
    spush(&R, 0, 1); spush(&R, 1, n + 3 * t); spush(&R, 0, 1);
}
static int MODEJ, CHECK;
static ll tryjump(void) {
    cur cend; int vend; int nd = parseroot(&cend, &vend);
    if (nd < 0) return 0;
    ll t = jumplen(nd); if (t < 1) return 0;
    if (!CHECK) { applyjump(nd, cend, vend, t); njump++; njumpcalls += t; return t; }
    /* check: jumped tape into Js, then plain run of t root calls, compare */
    Rsave();                                   /* original */
    applyjump(nd, cend, vend, t);
    Jsn = R.n; memcpy(Jsb, R.b, sizeof(int) * R.n); memcpy(Jsl, R.l, sizeof(ll) * R.n);
    Rrest();
    ull ev0 = nEVall; ll done = 0;
    do { onestep(); if (L.n == 0) done++; } while (done < t);
    int same = (nEVall == ev0) && R.n == Jsn && !memcmp(R.b, Jsb, sizeof(int) * Jsn) && !memcmp(R.l, Jsl, sizeof(ll) * Jsn);
    nchk++; if (!same) { nchkbad++; printf("CHECK MISMATCH at root %lld t=%lld\n", root, t); fflush(stdout); }
    njump++; njumpcalls += t;
    return t;
}
/* MODE 5: at the root return before an RA call print the closing data (low 64 bits of Q etc.) -- done in Python from MODE 1 */

int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage: agFL_fast A|B NROOT MODE FLAGS JUMP CHECK\n"); return 1; }
    int B = argv[1][0] == 'B'; ll nroot = atoll(argv[2]); MODE = atoi(argv[3]); FLAGS = atoi(argv[4]); MODEJ = atoi(argv[5]); CHECK = atoi(argv[6]);
    sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR); Jsb = malloc(sizeof(int) * MAXR); Jsl = malloc(sizeof(ll) * MAXR);
    {
        const char *p = B ? INIT14 : INIT15; int bb[256]; ll ll_[256]; int k = 0;
        while (*p) { while (*p == ' ') p++; if (!*p) break; bb[k] = p[0] - '0'; p += 2; ll_[k] = strtoll(p, (char **)&p, 10); k++; }
        for (int i = k - 1; i >= 0; i--) spush(&R, bb[i], ll_[i]);
    }
    root = B ? 32 : 30;
    for (;;) {
        if (L.n == 0) {
            root++;
            ll n = (sbit(&R, 0) == 0 && slen(&R, 0) == 1) ? slen(&R, 1) : -1;
            if (MODE == 2 && evlen) { printf("R %lld n=%lld next=%lld | %s\n", root - 1, evroot, n, evbuf); evlen = 0; evbuf[0] = 0; }
            if (root > nroot) break;
            evroot = n;
            if (MODE == 1) { printf("RET #%lld n=%lld :", root, n); prdigits(); }
            if (MODE == 2 && root % 250 == 0) { printf("P %lld n=%lld skips=%llu jumps=%llu/%llu maxbits=%d\n", root, n, nskip, njump, njumpcalls, maxbits); fflush(stdout); }
            if (MODEJ) {
                ll t = tryjump();
                if (t > 0) {
                    if (root + t > nroot) { /* do not jump past the end: fall back */ }
                    if (MODE == 1) printf("J #%lld t=%lld\n", root, t);
                    root += t - 1;     /* the loop top adds 1 for the return reached by the jump */
                    if (CHECK) { root++; root--; }
                    continue;
                }
            }
        }
        onestep();
    }
    printf("END roots=%lld events=%llu frameruns=%llu/%llu skips=%llu skipfail=%llu maxbits=%d EXT=%llu CUT=%llu D1=%llu RB4=%llu RB3SS=%llu RB3C4S=%llu X=0 jumps=%llu jumpcalls=%llu checked=%llu mismatches=%llu\n",
           root - 1, nev, nfrun, nfrunsteps, nskip, nskipfail, maxbits, nEXT, nCUT, nD1, nRB4, nRBSS, nRBC4, njump, njumpcalls, nchk, nchkbad);
    return 0;
}
