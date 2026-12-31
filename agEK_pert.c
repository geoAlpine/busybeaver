/* agEK_pert.c (agent EK): the core of agEJ_rules.c (unchanged rules; exit -> longjmp) plus perturbation
 * experiments, main at the end.  Original header of agEJ_rules.c follows.
 * agEJ_rules.c (agent EJ, 2026-12-31): F15 / F14 as a TM-free rewriting system.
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
#include <setjmp.h>
static jmp_buf JB; static char XWHY[256];
static void bail(int c) { longjmp(JB, c); }

/* ---------- run-length stacks: index n-1 is the top (the cell next to the marker) ---------- */
typedef struct { int n; int *b; ll *l; } stk;
static stk L, R;
static void sinit(stk *s) { s->n = 0; s->b = malloc(sizeof(int) * MAXR); s->l = malloc(sizeof(ll) * MAXR); }
static void spush(stk *s, int b, ll k) {
    if (k <= 0) return;
    if (s->n == 0 && b == 0) return;                       /* zeros on an empty stack are blank */
    if (s->n && s->b[s->n - 1] == b) { s->l[s->n - 1] += k; return; }
    if (s->n >= MAXR) { printf("STACK OVF\n"); bail(2); }
    s->b[s->n] = b; s->l[s->n] = k; s->n++;
}
static int sbit(const stk *s, int d) { return d < s->n ? s->b[s->n - 1 - d] : 0; }
static ll slen(const stk *s, int d) { return d < s->n ? s->l[s->n - 1 - d] : INF; }
/* remove k cells of bit b from the top; blank supplies zeros */
static void spop(stk *s, int b, ll k) {
    while (k > 0) {
        if (s->n == 0) { if (b != 0) { printf("POP FAIL\n"); bail(2); } return; }
        if (s->b[s->n - 1] != b) { printf("POP MISMATCH want %d\n", b); bail(2); }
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
static void bn_pow2(bn *a, ll k) { if (k / 64 >= NL - 2) { printf("BN OVF\n"); bail(4); } a->n = (int)(k / 64) + 1; memset(a->w, 0, 8 * a->n); a->w[k / 64] = 1ULL << (k % 64); }
static void bn_add(bn *a, ull v) { int i = 0; while (v) { if (i >= a->n) { if (i >= NL) { printf("BN OVF\n"); bail(4); } a->w[i] = 0; a->n = i + 1; } ull o = a->w[i]; a->w[i] += v; v = a->w[i] < o; i++; } }
static void bn_shr(bn *a, int s) { if (!s) return; for (int i = 0; i < a->n; i++) { a->w[i] >>= s; if (i + 1 < a->n) a->w[i] |= a->w[i + 1] << (64 - s); } bn_trim(a); }
static int bn_bits(const bn *a) { return a->n ? (a->n - 1) * 64 + 64 - __builtin_clzll(a->w[a->n - 1]) : 0; }
static void bn_shl(bn *a, ll s) {
    if (s <= 0 || a->n == 0) return;
    if (bn_bits(a) + s > (ll)(NL - 2) * 64) { printf("BN OVF\n"); bail(4); }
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
        else { printf("SKIP BORROW MISMATCH\n"); bail(5); }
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
    if (hi / 64 >= NL - 2) { printf("BN OVF\n"); bail(4); }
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
    setN(k, lo); if (!odo(virt)) { printf("FRAMERUN INCONSISTENT\n"); bail(6); }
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
    snprintf(XWHY, sizeof XWHY, "%s", why);
    printf("X %s\n  L:", why); for (int d = L.n - 1; d >= 0 && d >= L.n - 40; d--) printf(" %c%lld", L.b[d] ? 'a' : '.', L.l[d]);
    printf(" (top last)\n  R:"); for (int d = 0; d < R.n && d < 40; d++) printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d)); printf("\n");
    fflush(stdout); bail(7);
}
static ll root;
static ull nEXT, nCUT, nD1, nRB4, nRBSS, nRBC4, nbadf, nbadc, ndirty; static ll nopen;
static ll evroot; static char evbuf[4096]; static int evlen;
static void ev(const char *fmt, ll a, ll b2) { if (MODE == 1) { printf(fmt, a, b2); printf("\n"); } else if (MODE >= 2 && evlen < 3900) evlen += snprintf(evbuf + evlen, 4096 - evlen, fmt, a, b2), evbuf[evlen++] = ';', evbuf[evlen] = 0; }

/* ---------- RA: R starts with 0 0 ---------- */
/* EKH: check the L-local property H at every RA / RB event (all runs of L at depth >= 1):
 *  H1: no 1-run has length = 1 (mod 3);  H2: a 1-run of length = 2 (mod 3) lies directly below a 0-run of length >= 3. */
static int HCHK; static ull hev, hviol1, hviol2;
static void hcheck(const char *tag) {
    hev++;
    for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1) {
        ll c = slen(&L, d), a = slen(&L, d - 1);
        if (c % 3 == 1) { if (hviol1++ < 5) printf("HVIOL1 %s depth=%d len=%lld above=%lld root=%lld\n", tag, d, c, a, root); }
        else if (c % 3 == 2 && a < 3) { if (hviol2++ < 5) printf("HVIOL2 %s depth=%d len=%lld above=%lld root=%lld\n", tag, d, c, a, root); }
    }
}
static void doRA(void) {
    if (HCHK) hcheck("RA");
    if (nopen > 0) ndirty++;          /* an RA while a D'1 window is open (D1EP not yet closed by its RB3SS) */
    if (sbit(&L, 0) == 1) {
        /* EXT: L' 1 0 111 | 0 0 $ */
        if (slen(&L, 0) == 3 && slen(&L, 1) == 1 && sbit(&L, 2) == 1 && R.n == 0) {
            spop(&L, 1, 3); spop(&L, 0, 1); spop(&L, 1, 1);
            spush(&R, 1, 2); spush(&R, 0, 1); spush(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, 3);   /* 1110 1011 */
            if (nopen > 0) printf("DIRTY EXT root=%lld open=%lld\n", root, nopen);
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
        if (nopen > 0) printf("DIRTY CUT s=%lld f=%lld root=%lld open=%lld\n", s, z >= INF ? -1 : z, root, nopen);
        nbadc += (z < INF && z % 3 != 0); nCUT++; ev("EV CUT s=%lld f=%lld", s, z >= INF ? -1 : z); return;
    }
    ll e = slen(&L, d + 1);
    if (z == 1 && e >= 4 && e < INF) {
        /* D1EP: 1^(n+4) 0 (1110)^s | 0 0 W -> 1^n 0 0 0 | (1110)^(s+1) W */
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 1); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 0, 2); pushblocks(&R, s + 1);
        if (nopen > 0) printf("DIRTY D1 s=%lld face=%lld root=%lld open=%lld\n", s, e, root, nopen);
        nbadf += (e % 3 != 0); nD1++; nopen++; ev("EV D1 s=%lld face=%lld", s, e); return;
    }
    Xstop("RA: no rule (face run below the blocks is 1 or 2)");
}
/* ---------- RB: R starts with 1, L = ... 0 0 1^m ---------- */
static void doRB(void) {
    if (HCHK) hcheck("RB");
    int d = 0; ll m = 0;
    if (sbit(&L, 0) == 1) { m = slen(&L, 0); d = 1; }
    /* d: the 0-run of length 2 */
    ll f1 = slen(&L, d + 1);
    if (f1 >= INF) Xstop("RB: nothing below the 0 0");
    if (f1 >= 4) {
        /* RB4: 1^(n+4) 0 0 1^m | 1 R' -> 1^n 0 0 0 | 0 1^(m+2) 0 R' */
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 1);
        nbadf += (f1 % 3 != 0); nRB4++; ev("EV RB4 face=%lld m=%lld", f1, m); return;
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
        nopen--; nRBSS++; ev("EV RB3SS s=%lld f=%lld", s, z >= INF ? -1 : z); return;
    }
    ll ee = slen(&L, e + 1);
    if (z == 1 && ee >= 4 && ee < INF) {
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 3);
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 1); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 2); spush(&R, 1, 3); pushblocks(&R, s);
        nbadf += (ee % 3 != 0); nRBC4++; ev("EV RB3C4S s=%lld face=%lld", s, ee); return;
    }
    Xstop("RB: no rule (face run under the blocks is 1 or 2)");
}

/* INIT configurations (agEA_init.rule, Q lines; R after the marker) */
static const char *INIT15 = "0^1 1^4 0^1 1^15 0^1 1^18 0^1 1^1 0^1 1^22 0^1 1^1 0^1 1^1 0^1 1^4 0^1 1^2 0^1 1^1 0^1 1^2 0^1 1^2 0^1 1^3 0^1 1^1 0^1 1^1 0^1 1^3 0^1 1^3 0^1 1^3";
static const char *INIT14 = "0^1 1^40 0^1 1^3 0^1 1^1 0^1 1^13 0^1 1^1 0^1 1^1 0^1 1^1 0^1 1^2 0^1 1^3 0^1 1^2 0^1 1^3 0^1 1^3 0^1 1^3 0^2 1^2 0^2 1^1 0^1 1^3 0^1 1^3 0^1 1^3 0^1 1^3";


/* ================= agEK additions: perturbation experiments on M =================
 * usage: agEK_pert A|B START MODE LO HI NRUN EVCAP
 *   runs M (SKIP + relaxation + FRAMERUN, as agEJ_rules FLAGS 3) to root return #START, snapshots it, then for each
 *   trial t in [LO, HI] perturbs the root word and runs M for NRUN more root returns (or EVCAP rule events):
 *   MODE n : n' = n + 3t                      (the root 1-run changed by a multiple of 3; digits unchanged)
 *   MODE p : the states of all D3 digits except the last digit are permuted at random (seed t) (Parikh-preserving)
 *   MODE v : the states of the D3 digits of the last D3 block (V) except the last digit are random (seed t)
 *   MODE m : n' = n + t (any residue)
 *   MODE w : a random digit list of length 2 + t%40 (D3 with prob 3/4, else D_p, p in 4..22), the last digit kept
 *   MODE W : the same with D3 digits only
 *   MODE R : L blank, R = 0 1^n 0 (random 1-run 1..6, 0^1)^m, n in 1..40, m = 1 + t%30 (not a root word)
 *   MODE Q : the same with 0-runs of length 1..3
 *   MODE 0 : no change (control)
 * output per trial: "T t n'=.. RES=OK|X|CAP|ERRc root=.. D1=.. CUT=.. EXT=.. badface=.. badcut=.. dirty=.. [why=..]"
 *   badface / badcut: faces (D1EP, RB4, RB3C4S) / CUT frames not = 0 mod 3; dirty: RAs while a D'1 window is open
 *   (a D1EP not yet closed by its RB3SS); a line "DIRTY ..." is printed for each.
 * environment switches (diagnostics only): EKPURE=1 no SKIP/FRAMERUN after START; EKH=1 check the L-local property H
 *   (AGEK section 4) at every RA/RB event; EKSTAT / EKSHAPE / EKZPOS censuses of run contexts (AGEK section 5). */
static ull nev, evcap;
/* EKSTAT: histogram of the context of every 1-run of length 1 or 2 of L that is not the top run:
 * key (len, 0-run above (toward the top), 0-run below), lengths capped at 9 (blank = 99).                    */
static int STAT; static ull hist[3][100][100]; static int PURE;
/* EKSHAPE: census of R-side 0-runs of length >= 2 below the top (context), and of the L top at RA events */
static int SHAPE, ZPOS; static ull zhist[64][64];
static void zpos(void) {   /* R 0-runs of length >= 2: (depth from the top, depth from the bottom), capped at 63 */
    for (int d = 0; d < R.n; d++) if (sbit(&R, d) == 0 && slen(&R, d) >= 2) {
        int a = d > 63 ? 63 : d, b = R.n - 1 - d > 63 ? 63 : R.n - 1 - d; zhist[a][b]++;
        static ull zs; if (a == 63 && b == 63 && (zs++ % 3000000) == 0) {
            printf("ZS depth=%d of %d: R context:", d, R.n); for (int e = d - 8; e <= d + 8; e++) printf(" %s%c%lld", e == d ? "*" : "", sbit(&R, e) ? 'a' : '.', slen(&R, e));
            printf("\n   R top:"); for (int e = 0; e < 14; e++) printf(" %c%lld", sbit(&R, e) ? 'a' : '.', slen(&R, e));
            printf("\n   L top:"); for (int e = 13; e >= 0; e--) printf(" %c%lld", sbit(&L, e) ? 'a' : '.', slen(&L, e)); printf(" (top last; L has %d runs)\n", L.n);
        }
    }
}
#define HS 1000003
static ull hkey[HS]; static ull hcnt[HS]; static char htag[HS];
static ull cap7(ll x) { return x >= INF ? 15 : (x > 12 ? 12 + (ull)(x % 3) : (ull)x); }   /* 13,14,12 for >= 12 by residue... */
static void hadd(char tag, ull key) {
    ull h = (key * 0x9E3779B97F4A7C15ULL ^ (ull)tag) % HS;
    while (hcnt[h] && (hkey[h] != key || htag[h] != tag)) h = (h + 1) % HS;
    hkey[h] = key; htag[h] = tag; hcnt[h]++;
}
static ull shapecnt;
static void shape(void) {
    int lim = (++shapecnt % 1000 == 0) ? (1 << 30) : 14;   /* full scan every 1000th event, else the top 14 runs */
    /* R: every 0-run of length >= 2 at depth >= 1 (key: len, run above, run below, run below-below) */
    for (int d = 1; d < R.n && d < lim; d++) if (sbit(&R, d) == 0 && slen(&R, d) >= 2) {
        ull k = cap7(slen(&R, d)) | cap7(slen(&R, d - 1)) << 4 | cap7(slen(&R, d + 1)) << 8 | cap7(slen(&R, d + 2)) << 12 | (ull)(d > 6 ? 7 : d) << 16;
        hadd('r', k);
    }
    /* L: every 0-run at depth >= 1 (key: len, 1-run above, 1-run below) */
    for (int d = 1; d < L.n && d < lim; d++) if (sbit(&L, d) == 0) {
        ull k = cap7(slen(&L, d)) | cap7(slen(&L, d - 1)) << 4 | cap7(slen(&L, d + 1)) << 8;
        hadd('l', k);
    }
    for (int d = 1; d < L.n && d < lim; d++) if (sbit(&L, d) == 1) {
        ull k = cap7(slen(&L, d)) | cap7(slen(&L, d - 1)) << 4 | cap7(slen(&L, d + 1)) << 8;
        hadd('m', k);
    }
    /* the joint top: L top 3 runs (bit, len) and R top 3 runs */
    ull k = 0; for (int d = 0; d < 3; d++) k |= ((ull)sbit(&L, d) << 4 | cap7(slen(&L, d))) << (5 * d);
    for (int d = 0; d < 3; d++) k |= ((ull)sbit(&R, d) << 4 | cap7(slen(&R, d))) << (15 + 5 * d);
    hadd('t', k);
}
static void shapeprint(void) {
    for (ull h = 0; h < HS; h++) if (hcnt[h]) {
        ull k = hkey[h];
        if (htag[h] == 'r') printf("SR len=%llu above=%llu below=%llu below2=%llu depth=%llu n=%llu\n", k & 15, k >> 4 & 15, k >> 8 & 15, k >> 12 & 15, k >> 16 & 7, hcnt[h]);
        else if (htag[h] == 'l') printf("SL0 len=%llu above=%llu below=%llu n=%llu\n", k & 15, k >> 4 & 15, k >> 8 & 15, hcnt[h]);
        else if (htag[h] == 'm') printf("SL1 len=%llu above=%llu below=%llu n=%llu\n", k & 15, k >> 4 & 15, k >> 8 & 15, hcnt[h]);
        else { printf("ST L:"); for (int d = 0; d < 3; d++) printf(" %c%llu", (k >> (5 * d + 4) & 1) ? 'a' : '.', k >> (5 * d) & 15);
               printf(" | R:"); for (int d = 0; d < 3; d++) printf(" %c%llu", (k >> (15 + 5 * d + 4) & 1) ? 'a' : '.', k >> (15 + 5 * d) & 15); printf(" n=%llu\n", hcnt[h]); }
    }
}
static void stat(void) {
    for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1 && slen(&L, d) <= 2) {
        ll a = slen(&L, d - 1), b = slen(&L, d + 1); if (a > 9) a = 9; if (b >= INF) b = 99; else if (b > 9) b = 9;
        hist[slen(&L, d)][a][b]++;
    }
}
static int go(ll target) {        /* run until the root return #target (state left there) */
    for (;;) {
        if (++nev > evcap) return 1;
        if (STAT) stat();
        if (SHAPE) shape();
        if (ZPOS) zpos();
        if (L.n == 0) { root++; if (root >= target) return 0; }
        if (sbit(&R, 0) == 0) {
            if (slen(&R, 0) == 1 && sbit(&R, 1) == 1) {
                ll k = slen(&R, 1);
                if (!PURE) { if ((FLAGS & 2) && tryrun()) continue; if (tryskip()) continue; }
                spop(&R, 0, 1); spop(&R, 1, k); if (R.n) spop(&R, 0, 1);
                spush(&L, 1, 3); spush(&L, 0, k - 1);
                continue;
            }
            doRA(); continue;
        }
        ll j, z; if (sbit(&L, 0) == 1) { j = slen(&L, 0); z = slen(&L, 1); } else { j = 0; z = slen(&L, 0); }
        if (z == 1) { if (j) spop(&L, 1, j); spop(&L, 0, 1); spop(&L, 1, 1); spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, j + 2); continue; }
        if (z >= 3) {
            if (j) spop(&L, 1, j);
            if (z < INF) spop(&L, 0, 3);
            spop(&R, 1, 1);
            spush(&R, 0, 1); spush(&R, 1, j + 2); spush(&R, 0, 1); continue;
        }
        doRB();
    }
}
static int sR0n; static int *sR0b; static ll *sR0l;
static ull rng;
static ull rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static dig W0[MAXD]; static int nW0;
int main(int argc, char **argv) {
    if (argc < 8) { fprintf(stderr, "usage: agEK_pert A|B START MODE LO HI NRUN EVCAP\n"); return 1; }
    int B = argv[1][0] == 'B'; ll start = atoll(argv[2]); char pm = argv[3][0]; ll lo = atoll(argv[4]), hi = atoll(argv[5]);
    ll nrun = atoll(argv[6]); ull cap = strtoull(argv[7], 0, 10);
    FLAGS = 3; MODE = 9; STAT = getenv("EKSTAT") != 0; SHAPE = getenv("EKSHAPE") != 0; ZPOS = getenv("EKZPOS") != 0; HCHK = getenv("EKH") != 0;
    sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR);
    sR0b = malloc(sizeof(int) * MAXR); sR0l = malloc(sizeof(ll) * MAXR);
    {   const char *p = B ? INIT14 : INIT15; int bb[256]; ll ll_[256]; int k = 0;
        while (*p) { while (*p == ' ') p++; if (!*p) break; bb[k] = p[0] - '0'; p += 2; ll_[k] = strtoll(p, (char **)&p, 10); k++; }
        for (int i = k - 1; i >= 0; i--) spush(&R, bb[i], ll_[i]);
    }
    root = B ? 32 : 30; evcap = ~0ULL;
    int c0 = setjmp(JB);
    if (c0) { printf("PRE-RUN FAILED code %d %s\n", c0, XWHY); return 3; }
    if (go(start)) return 3;
    PURE = getenv("EKPURE") != 0;
    if (L.n != 0) { printf("not at a root return\n"); return 3; }
    sR0n = R.n; memcpy(sR0b, R.b, sizeof(int) * R.n); memcpy(sR0l, R.l, sizeof(ll) * R.n);
    ll n0 = slen(&R, 1), l0 = slen(&R, 0);
    /* parse the word */
    cur c = { 2, 1 }; int virt = 0; nW0 = 0;
    for (;;) { dig g; cur cc = c; int v0 = virt; if (!rdig(&c, &virt, &g)) { c = cc; virt = v0; break; } W0[nW0++] = g; }
    cnorm(&c);
    int nV = 0; for (int i = nW0 - 1; i >= 0 && W0[i].t == 3; i--) nV++;
    printf("START #%lld n=%lld digits=%d V=%d endvirt=%d\n", root, n0, nW0, nV, virt); fflush(stdout);
    static dig Wt[MAXD]; int nWt;
    ll tgt = start + nrun;
    for (ll t = lo; t <= hi; t++) {
        memcpy(Wt, W0, sizeof(dig) * nW0); nWt = nW0;
        ll n1 = n0;
        rng = 0x9E3779B97F4A7C15ULL ^ (ull)(t * 2654435761ULL + 12345); for (int i = 0; i < 10; i++) rnd();
        if (pm == 'n') n1 = n0 + 3 * t;
        else if (pm == 'm') n1 = n0 + t;
        else if (pm == 'p') {
            int idx[MAXD / 4]; int m = 0;
            for (int i = 0; i < nW0 - 1; i++) if (Wt[i].t == 3) idx[m++] = i;
            for (int i = m - 1; i > 0; i--) { int j = (int)(rnd() % (ull)(i + 1)); int a = Wt[idx[i]].s; Wt[idx[i]].s = Wt[idx[j]].s; Wt[idx[j]].s = a; }
        } else if (pm == 'w' || pm == 'W') {     /* a random digit list (length 2 + t % 40), last digit kept */
            dig last = W0[nW0 - 1]; int m = 2 + (int)(t % 40); if (m >= MAXD - 2) m = MAXD - 2;
            for (int i = 0; i < m - 1; i++) {
                if (pm == 'W' || rnd() % 4) { Wt[i].t = 3; Wt[i].s = (int)(rnd() & 3); }
                else { Wt[i].t = 1; Wt[i].p = 4 + 3 * (ll)(rnd() % 7); Wt[i].s = (int)(rnd() & 1); }
            }
            Wt[m - 1] = last; nWt = m;
        } else if (pm == 'v') {
            for (int i = nW0 - nV; i < nW0 - 1; i++) Wt[i].s = (int)(rnd() & 3);
        }
        if (pm == 'R' || pm == 'Q') {   /* L blank, R = 0 1^n 0 then random runs (1-runs 1..6, 0-runs 1..(R: 1, Q: 1..3)) */
            ll nn = 1 + (ll)(rnd() % 40); int m = 1 + (int)(t % 30);
            en = 0; eput(0, 1); eput(1, nn); eput(0, 1);
            for (int i = 0; i < m; i++) { eput(1, 1 + (ll)(rnd() % 6)); eput(0, pm == 'R' ? 1 : 1 + (ll)(rnd() % 3)); }
            R.n = 0; L.n = 0; for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
            n1 = nn; goto runit;
        }
        if (n1 < 1) continue;
        /* rebuild R */
        en = 0; eput(0, l0); eput(1, n1); eput(0, 1);
        int v = 0; for (int i = 0; i < nWt; i++) { edig(&Wt[i], v); v = borrows(&Wt[i]); }
        if (v != virt) { printf("T %lld borrow mismatch\n", t); continue; }
        for (int d = c.d; d < sR0n; d++) { int b = sR0b[sR0n - 1 - d]; ll len = sR0l[sR0n - 1 - d] - (d == c.d ? c.u : 0); eput(b, len); }
        R.n = 0; L.n = 0; for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
        if (pm == '0' || (pm == 'n' && t == 0)) {   /* identity check */
            int same = R.n == sR0n && !memcmp(R.b, sR0b, sizeof(int) * R.n) && !memcmp(R.l, sR0l, sizeof(ll) * R.n);
            printf("IDENTITY %s\n", same ? "OK" : "FAIL");
        }
    runit:
        root = start; nev = 0; evcap = cap; nD1 = nCUT = nEXT = nbadf = nbadc = ndirty = 0; nopen = 0; XWHY[0] = 0;
        int code = setjmp(JB);
        if (code == 0) {
            int r = go(tgt);
            printf("T %lld n'=%lld RES=%s root=%lld D1=%llu CUT=%llu EXT=%llu badface=%llu badcut=%llu dirty=%llu open=%lld\n", t, n1, r ? "CAP" : "OK", root, nD1, nCUT, nEXT, nbadf, nbadc, ndirty, nopen);
        } else if (code == 7) {
            printf("T %lld n'=%lld RES=X root=%lld D1=%llu CUT=%llu EXT=%llu badface=%llu badcut=%llu dirty=%llu why=%s\n", t, n1, root, nD1, nCUT, nEXT, nbadf, nbadc, ndirty, XWHY);
        } else printf("T %lld n'=%lld RES=ERR%d root=%lld\n", t, n1, code, root);
        fflush(stdout);
    }
    if (HCHK) printf("H: %llu RA/RB events checked, H1 violations %llu, H2 violations %llu\n", hev, hviol1, hviol2);
    if (SHAPE) shapeprint();
    if (ZPOS) for (int a = 0; a < 64; a++) for (int b = 0; b < 64; b++) if (zhist[a][b]) printf("Z top=%d bottom=%d n=%llu\n", a, b, zhist[a][b]);
    if (STAT) for (int l = 1; l <= 2; l++) for (int a = 0; a < 100; a++) for (int b = 0; b < 100; b++) if (hist[l][a][b]) printf("H len=%d above=%d below=%d count=%llu\n", l, a, b, hist[l][a][b]);
    return 0;
}
