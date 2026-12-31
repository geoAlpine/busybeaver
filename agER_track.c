/* agER_track.c (agent ER, 2026-12-31): agEP_track.c + censuses: F3 failures with history (ERF3, ERF3H), the dirty-window flag dw,
 * defect-return word heads (DEF), MAC_I k=1 tokens (I1, for Delta-phase), ERWIN=1: in hybrid mode also pure inside open D1 windows. */
/* agEP_track.c (agent EP): agEK_pert.c core lines 1-377 (agEJ_rules.c rules) + an H-violation tracker. Was: agEK_pert.c (agent EK): the core of agEJ_rules.c (unchanged rules; exit -> longjmp) plus perturbation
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
static int Lminn = 1 << 30;   /* agEP: smallest size of L during the current rule (instrumentation only) */
static void sinit(stk *s) { s->n = 0; s->b = malloc(sizeof(int) * MAXR); s->l = malloc(sizeof(ll) * MAXR); }
static void spush(stk *s, int b, ll k) {
    if (k <= 0) return;
    if (s == &L && s->n < Lminn) Lminn = s->n;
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
        if (s == &L && s->n < Lminn) Lminn = s->n;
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
static int dw; static ll dwroot;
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
    if (nopen > 0) { ndirty++; dw = 1; dwroot = root; }          /* an RA while a D'1 window is open (D1EP not yet closed by its RB3SS) */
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
        nopen--; if (nopen <= 0) dw = 0; nRBSS++; ev("EV RB3SS s=%lld f=%lld", s, z >= INF ? -1 : z); return;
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


/* ================= agEP additions: H-violation tracker =================
 * usage: agEP_track A|B START MODE LO HI NRUN EVCAP   (perturbation modes as agEK_pert: 0 n m p v w W R)
 * env: EPPURE=1  the pure 9 rules after START (no SKIP / FRAMERUN; MAC_II0 as ONE rule, as M of AGEJ 1.1)
 *      EPVERB=k  print the first k episodes in full
 * At every event the set of runs of L at depth >= 1 violating H (H1: 1-run = 1 mod 3; H2: 1-run = 2 mod 3 directly
 * under a 0-run of length < 3) is maintained incrementally.  An "episode" is a maximal interval of events with at
 * least one violation.  For every episode the rule sequence is recorded, and every RA/RB event inside it is checked
 * for whether the runs its chain reads include a violating run.                                                   */
static int fl[MAXR]; static ll nviol; static int f2[MAXR]; static ll n2; static int HYB, PUREBASE;
static int flagof(int i) {      /* i = index from the bottom of L */
    if (i > L.n - 2 || L.b[i] != 1) return 0;
    ll c = L.l[i], a = L.l[i + 1];
    return c % 3 == 1 || (c % 3 == 2 && a < 3);
}
static int oldn;
static void reflag(void) {
    int lo = Lminn - 2; if (lo < 0) lo = 0;
    int hi = oldn > L.n ? oldn : L.n;
    for (int i = lo; i < hi; i++) { nviol -= fl[i]; fl[i] = 0; n2 -= f2[i]; f2[i] = 0; }
    for (int i = lo; i < L.n; i++) { fl[i] = flagof(i); nviol += fl[i]; f2[i] = (L.b[i] == 1 && L.l[i] % 3 == 2); n2 += f2[i]; }
}
static int mindepthviol(void) { for (int i = L.n - 2; i >= 0; i--) if (fl[i]) return L.n - 1 - i; return -1; }
static void shp(char *buf, int nr) {   /* top nr runs of L, top last, lengths exact (blank = $) */
    int k = 0; buf[0] = 0;
    int from = L.n - nr; if (from < 0) { k += sprintf(buf + k, "$ "); from = 0; }
    for (int i = from; i < L.n; i++) {
        ll x = L.l[i];
        if (x > 30) k += sprintf(buf + k, "%c%s%lld ", L.b[i] ? 'a' : '.', "~", x % 3 + 30);
        else k += sprintf(buf + k, "%c%lld%s ", L.b[i] ? 'a' : '.', x, fl[i] ? "!" : "");
    }
}
/* episode tables */
#define ET 200003
static char *ekey[ET]; static ull ecnt[ET]; static ll eroot[ET];
static void eadd(const char *k, ll rt) {
    ull h = 1469598103934665603ULL; for (const char *p = k; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ULL;
    h %= ET; while (ekey[h] && strcmp(ekey[h], k)) h = (h + 1) % ET;
    if (!ekey[h]) { ekey[h] = strdup(k); eroot[h] = rt; }
    ecnt[h]++;
}
static char eseq[8192]; static int eslen; static char elast[16]; static int erep; static char estart[512]; static ll eroot0; static int ein;
static ull nepis, nrarb_in, nrarb_read, maxeplen; static ull eplen;
static int VERB;
static void esym(const char *s) {   /* append a rule name, run-length compressed */
    eplen++;
    if (!strcmp(s, elast)) { erep++; return; }
    if (elast[0] && eslen < 7000) eslen += sprintf(eseq + eslen, erep > 1 ? "%s*%d " : "%s ", elast, erep);
    strcpy(elast, s); erep = 1;
}
static void eflush(void) { if (elast[0] && eslen < 7000) eslen += sprintf(eseq + eslen, erep > 1 ? "%s*%d " : "%s ", elast, erep); elast[0] = 0; erep = 0; }
/* the read depth of an RA / RB chain: the deepest run whose length decides the rule */
static int readdepth(int isRA) {
    if (isRA) {
        if (sbit(&L, 0) == 1) return 2;
        int d = 0; while (sbit(&L, d) == 0 && slen(&L, d) == 1 && d + 1 < L.n && sbit(&L, d + 1) == 1 && slen(&L, d + 1) == 3) d += 2;
        ll z = slen(&L, d); return z >= 2 ? d : d + 1;
    }
    int d = (sbit(&L, 0) == 1) ? 1 : 0; ll f1 = slen(&L, d + 1);
    if (f1 != 3) return d + 1;
    int e = d + 2; while (sbit(&L, e) == 0 && slen(&L, e) == 1 && e + 1 < L.n && sbit(&L, e + 1) == 1 && slen(&L, e + 1) == 3) e += 2;
    return slen(&L, e) >= 2 ? e : e + 1;
}

static ull rulecnt[16]; static const char *RNM[16] = {"I","SKIP","FR","II1","II0","II0H","EXT","CUT","D1","RB4","RBSS","RBC4"};
/* history ring of the last 16 events (pre-state tops) */
typedef struct { int rr; int lb[7]; ll ll_[7]; int rb[7]; ll rl[7]; ll lnn; } hent;
static hent HR[16]; static int hpos;
#define BH 256
typedef struct { int rr; int ln; int lb[12]; ll ll_[12]; int rb[12]; ll rl[12]; ll root; } bent; static bent BHR[BH]; static ull bpos; static int F3PR, F3H;
static void bsave(void){ bent*h=&BHR[bpos%BH]; h->ln=L.n; h->root=root; for(int d=0;d<12;d++){h->lb[d]=d<L.n?sbit(&L,d):-1;h->ll_[d]=slen(&L,d);h->rb[d]=d<R.n?sbit(&R,d):-1;h->rl[d]=slen(&R,d);} }
static void bprint(int nb){ for(int q=nb;q>=1;q--){ if(bpos<(ull)q) continue; bent*h=&BHR[(bpos-q)%BH]; printf("  %-5s Ln=%-4d L:", h->rr>=0?RNM[h->rr]:"?", h->ln); for(int d=11;d>=0;d--){ if(h->lb[d]<0) printf("   $"); else printf(" %c%lld", h->lb[d]?'a':'.', h->ll_[d]>9999?9999:h->ll_[d]); } printf(" | R:"); for(int d=0;d<12;d++){ if(h->rb[d]<0){printf(" $");break;} printf(" %c%lld", h->rb[d]?'a':'.', h->rl[d]>9999?9999:h->rl[d]); } printf("\n"); } }
static void hsave(void) { hent *h = &HR[hpos & 15]; for (int d = 0; d < 7; d++) { h->lb[d] = d < L.n ? sbit(&L, d) : -1; h->ll_[d] = slen(&L, d); h->rb[d] = d < R.n ? sbit(&R, d) : -1; h->rl[d] = slen(&R, d); } h->lnn = L.n; }
static void hprint(void) {
    for (int q = 15; q >= 0; q--) { hent *h = &HR[(hpos - q) & 15]; if (h->lnn == 0 && h->lb[0] == 0 && h->rr == 0 && q > 0) {}
        printf("   %-5s L:", RNM[h->rr]);
        for (int d = 6; d >= 0; d--) { if (h->lb[d] < 0) printf("    $"); else printf(" %c%-3lld", h->lb[d] ? 'a' : '.', h->ll_[d] > 999 ? 999 : h->ll_[d]); }
        printf(" | R:"); for (int d = 0; d < 7; d++) { if (h->rb[d] < 0) { printf(" $"); break; } printf(" %c%lld", h->rb[d] ? 'a' : '.', h->rl[d]); }
        printf("\n"); }
    printf("   now   L:"); for (int d = 6; d >= 0; d--) { if (d >= L.n) printf("    $"); else printf(" %c%-3lld", sbit(&L, d) ? 'a' : '.', slen(&L, d) > 999 ? 999 : slen(&L, d)); }
    printf(" | R:"); for (int d = 0; d < 7; d++) { if (d >= R.n) { printf(" $"); break; } printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d)); } printf("\n");
}
static char *sseen[ET]; static int NHIST;
static int sigseen(const char *k) {
    ull h = 1469598103934665603ULL; for (const char *p = k; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ULL;
    h %= ET; while (sseen[h] && strcmp(sseen[h], k)) h = (h + 1) % ET;
    if (sseen[h]) return 1; sseen[h] = strdup(k); return 0;
}
static void sig(char *buf, int nr) {   /* abstract top: lengths <= 9 exact, else 9+residue mark */
    int k = 0; buf[0] = 0; int from = L.n - nr; if (from < 0) { k += sprintf(buf + k, "$ "); from = 0; }
    for (int i = from; i < L.n; i++) { ll x = L.l[i]; if (x <= 9) k += sprintf(buf + k, "%c%lld%s ", L.b[i] ? 'a' : '.', x, fl[i] ? "!" : ""); else k += sprintf(buf + k, "%cB%lld%s ", L.b[i] ? 'a' : '.', x % 3, fl[i] ? "!" : ""); }
}

/* census (agEP): keyed counters printed at the end */
#define CT 100003
static char *ckey[CT]; static ull ccnt[CT]; static ll croot[CT];
static void cadd(const char *k) {
    ull h = 1469598103934665603ULL; for (const char *p = k; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ULL;
    h %= CT; while (ckey[h] && strcmp(ckey[h], k)) h = (h + 1) % CT;
    if (!ckey[h]) { ckey[h] = strdup(k); croot[h] = 0; }
    ccnt[h]++;
}
static ll ROOTNOW;
static const char *nextR(void) {   /* the M-level next event type after removing one 1 from R (R starts with 1) */
    static char b[64];
    if (slen(&R, 0) >= 2) return "R1";
    if (R.n <= 1) return "R00$";
    if (slen(&R, 1) >= 2) return "R00";
    snprintf(b, sizeof b, "RI%lld", slen(&R, 2) >= INF ? -1 : (slen(&R, 2) > 9 ? 9 : slen(&R, 2))); return b;
}
static char *lc(ll x) { static char bb[4][16]; static int q; q = (q + 1) & 3; if (x >= INF) snprintf(bb[q], 16, "$"); else if (x <= 9) snprintf(bb[q], 16, "%lld", x); else snprintf(bb[q], 16, "B%lld", x % 3); return bb[q]; }
/* every 2-mod-3 1-run at depth >= 1 within the top 12 runs: its above 0-run and the 1-run above that */
static ull CENSN;
static void census2(const char *tag) {
    for (int d = 1; d < L.n && d < 12; d++) if (sbit(&L, d) == 1 && slen(&L, d) % 3 == 2) {
        char k[128]; snprintf(k, sizeof k, "C2 %s a=%s b=%s c=%s", tag, lc(slen(&L, d - 1)), d >= 2 ? lc(slen(&L, d - 2)) : "top", lc(slen(&L, d)));
        cadd(k);
    }
}
static ull nev, evcap; static int PURE;
static ull creat[16];  /* violations created, by rule */
static ull nDirtyRead;
static void step(void) {
    int rr = -1; int isRARB = 0, isRA = 0;
    oldn = L.n; Lminn = L.n; hpos++; hsave(); bsave(); bpos++;
    if (HYB) PURE = PUREBASE || n2 > 0 || nviol > 0 || (getenv("ERWIN") && nopen > 0);
    ll vbefore = nviol; int rd = -1, vd = -1;
    char pre[512]; if (vbefore) shp(pre, 8);
    if (sbit(&R, 0) == 0) {
        if (slen(&R, 0) == 1 && sbit(&R, 1) == 1) {
            ll k = slen(&R, 1);
            if (k == 1) { ll a = slen(&R, 2); char kk[96]; ll nx = (a < INF && a == 2) ? slen(&R, 3) : -1;
                snprintf(kk, sizeof kk, "I1 a=%s nx=%s Ltop=%c%s dw=%d", lc(a), nx < 0 ? "-" : lc(nx), sbit(&L,0)?'a':'.', lc(slen(&L,0)), dw); cadd(kk); }
            if (!PURE) { if ((FLAGS & 2) && tryrun()) { rr = 2; goto post; } if (tryskip()) { rr = 1; goto post; } }
            spop(&R, 0, 1); spop(&R, 1, k); if (R.n) spop(&R, 0, 1);
            spush(&L, 1, 3); spush(&L, 0, k - 1); rr = 0; goto post;
        }
        isRARB = isRA = 1; rd = readdepth(1); vd = mindepthviol();
        if (sbit(&L, 0) == 0) { int d = 0; while (sbit(&L, d) == 0 && slen(&L, d) == 1 && d + 1 < L.n && sbit(&L, d + 1) == 1 && slen(&L, d + 1) == 3) d += 2;
            ll z = slen(&L, d); if (z >= 2 && z < INF) { char k[96]; snprintf(k, sizeof k, "CUTZ dw=%d z=%s c=%s cm=%lld", dw, lc(z), lc(slen(&L, d + 1)), slen(&L, d + 1) >= INF ? -1 : slen(&L, d + 1) % 3); cadd(k); } }
        census2("RA");
        ull a = nEXT, b = nCUT; doRA(); rr = nEXT > a ? 6 : nCUT > b ? 7 : 8; goto post;
    }
    {
        ll j, z; if (sbit(&L, 0) == 1) { j = slen(&L, 0); z = slen(&L, 1); } else { j = 0; z = slen(&L, 0); }
        if (j % 3 == 1 && z != 2) { const char *hd; if (slen(&R,0) >= 3) hd = "11"; else if (slen(&R,0) == 2) hd = (R.n >= 2) ? "10" : "1$"; else hd = "0";
            char k[96]; snprintf(k, sizeof k, "DEF z=%s j=%s head=%s dw=%d", lc(z), lc(j), hd, dw); cadd(k); }
        if (z == 1) { if (j) spop(&L, 1, j); spop(&L, 0, 1); spop(&L, 1, 1); spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, j + 2); rr = 3; goto post; }
        if (z >= 3) {
            if (z < INF) { int dc = j ? 2 : 1; ll c = slen(&L, dc); if (c < INF && c % 3 == 2) { char k[96]; snprintf(k, sizeof k, "II0 z=%s j=%s c=%s next=%s dw=%d", lc(z), lc(j), lc(c), nextR(), dw); cadd(k); if (z==3 && j==0 && strcmp(nextR(),"R1") && F3PR>0) { F3PR--; printf("F3FAIL root=%lld dw=%d dwroot=%lld\n", root, dw, dwroot); bprint(F3H); fflush(stdout);}  } }
            if (j) spop(&L, 1, j);
            if (z < INF) spop(&L, 0, 3);
            spop(&R, 1, 1);
            if (PURE && L.n > 0) { spush(&L, 1, 3); spush(&L, 0, j + 1); rr = 4; goto post; }   /* MAC_II0 as one rule */
            spush(&R, 0, 1); spush(&R, 1, j + 2); spush(&R, 0, 1); rr = 5; goto post;
        }
        isRARB = 1; rd = readdepth(0); vd = mindepthviol();
        { int d = (sbit(&L, 0) == 1) ? 1 : 0; if (slen(&L, d + 1) == 3) { int e = d + 2; while (sbit(&L, e) == 0 && slen(&L, e) == 1 && e + 1 < L.n && sbit(&L, e + 1) == 1 && slen(&L, e + 1) == 3) e += 2;
            ll z = slen(&L, e); if (z >= 2 && z < INF) { char k[96]; snprintf(k, sizeof k, "RBSSZ dw=%d z=%s c=%s cm=%lld", dw, lc(z), lc(slen(&L, e + 1)), slen(&L, e + 1) >= INF ? -1 : slen(&L, e + 1) % 3); cadd(k); } } }
        census2("RB");
        ull a = nRB4, b = nRBSS; doRB(); rr = nRB4 > a ? 9 : nRBSS > b ? 10 : 11;
    }
post:
    if ((++CENSN & 1023) == 0) census2("ANY");
    HR[hpos & 15].rr = rr; BHR[(bpos-1)%BH].rr = rr;
    rulecnt[rr]++;
    {   /* count newly created violations: compare flags in the touched region */
        int lo = Lminn - 2; if (lo < 0) lo = 0;
        int hi = oldn > L.n ? oldn : L.n;
        ll before = 0; for (int i = lo; i < hi; i++) before += fl[i];
        reflag();
        ll after = 0; for (int i = lo; i < L.n; i++) after += fl[i];
        if (after > before) { creat[rr] += after - before;
            char sg[600]; sig(sg, 7); char key[700]; snprintf(key, sizeof key, "%s %s", RNM[rr], sg);
            if (!sigseen(key) && NHIST-- > 0) { printf("CREATE root=%lld %s\n", root, key); hprint(); fflush(stdout); }
        }
    }
    if (isRARB && vbefore) {
        nrarb_in++;
        if (vd >= 0 && vd <= rd) { nrarb_read++; if (nDirtyRead++ < 20) printf("READ-VIOL root=%lld rule=%s vd=%d rd=%d pre: %s\n", root, RNM[rr], vd, rd, pre); }
    }
    if (!vbefore && nviol) {      /* episode starts */
        ein = 1; eslen = 0; elast[0] = 0; erep = 0; eplen = 0; eroot0 = root;
        char post_[400]; shp(post_, 8);
        snprintf(estart, sizeof estart, "[%s] -> %s", RNM[rr], post_);
        nepis++;
        return;
    }
    if (ein) {
        char sym[16]; snprintf(sym, sizeof sym, "%s%s", RNM[rr], isRARB ? "@" : "");
        esym(sym);
        if (!nviol) {    /* episode ends */
            eflush(); ein = 0;
            if (eplen > maxeplen) maxeplen = eplen;
            char key[9000]; snprintf(key, sizeof key, "%s || %s", estart, eslen < 7000 ? eseq : "(long)");
            eadd(key, eroot0);
            if (VERB > 0) { VERB--; printf("EP root=%lld len=%llu %s\n", eroot0, eplen, key); fflush(stdout); }
        }
    }
}
#include <signal.h>
#include <unistd.h>
static volatile sig_atomic_t STOP;
static void onsig(int x) { (void)x; STOP = 1; }
static int go(ll target) {
    for (;;) {
        if (++nev > evcap || STOP) return 1;
        if (L.n == 0) { root++; if (root >= target) return 0; }
        step();
    }
}
static int sR0n; static int *sR0b; static ll *sR0l;
static ull rng;
static ull rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static dig W0[MAXD]; static int nW0;
static void resetflags(void) { nviol = 0; n2 = 0; for (int i = 0; i < L.n; i++) { fl[i] = flagof(i); nviol += fl[i]; f2[i] = (L.b[i] == 1 && L.l[i] % 3 == 2); n2 += f2[i]; } ein = 0; }
int main(int argc, char **argv) {
    if (argc < 8) { fprintf(stderr, "usage: agEP_track A|B START MODE LO HI NRUN EVCAP\n"); return 1; }
    int B = argv[1][0] == 'B'; ll start = atoll(argv[2]); char pm = argv[3][0]; ll lo = atoll(argv[4]), hi = atoll(argv[5]);
    ll nrun = atoll(argv[6]); ull cap = strtoull(argv[7], 0, 10);
    signal(SIGTERM, onsig); signal(SIGALRM, onsig); if (getenv("EPALARM")) alarm(atoi(getenv("EPALARM")));
    FLAGS = 3; MODE = 9; VERB = getenv("EPVERB") ? atoi(getenv("EPVERB")) : 0; NHIST = getenv("EPHIST") ? atoi(getenv("EPHIST")) : 0; F3PR = getenv("ERF3")?atoi(getenv("ERF3")):0; F3H = getenv("ERF3H")?atoi(getenv("ERF3H")):60;
    sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR);
    sR0b = malloc(sizeof(int) * MAXR); sR0l = malloc(sizeof(ll) * MAXR);
    {   const char *p = B ? INIT14 : INIT15; int bb[256]; ll ll_[256]; int k = 0;
        while (*p) { while (*p == ' ') p++; if (!*p) break; bb[k] = p[0] - '0'; p += 2; ll_[k] = strtoll(p, (char **)&p, 10); k++; }
        for (int i = k - 1; i >= 0; i--) spush(&R, bb[i], ll_[i]);
    }
    root = B ? 32 : 30; evcap = ~0ULL;
    int c0 = setjmp(JB);
    if (c0) { printf("PRE-RUN FAILED code %d %s\n", c0, XWHY); return 3; }
    PURE = getenv("EPPURE0") != 0;   /* pure also before START */
    if (go(start)) return 3;
    PURE = getenv("EPPURE") != 0 || PURE; PUREBASE = PURE; HYB = getenv("EPHYB") != 0;
    memset(rulecnt, 0, sizeof rulecnt); memset(creat, 0, sizeof creat); nepis = nrarb_in = nrarb_read = maxeplen = nDirtyRead = 0;
    for (ull h = 0; h < ET; h++) if (ekey[h]) { free(ekey[h]); ekey[h] = 0; ecnt[h] = 0; }
    for (ull h = 0; h < CT; h++) if (ckey[h]) { free(ckey[h]); ckey[h] = 0; ccnt[h] = 0; }
    if (L.n != 0) { printf("not at a root return\n"); return 3; }
    sR0n = R.n; memcpy(sR0b, R.b, sizeof(int) * R.n); memcpy(sR0l, R.l, sizeof(ll) * R.n);
    ll n0 = slen(&R, 1), l0 = slen(&R, 0);
    cur c = { 2, 1 }; int virt = 0; nW0 = 0;
    for (;;) { dig g; cur cc = c; int v0 = virt; if (!rdig(&c, &virt, &g)) { c = cc; virt = v0; break; } W0[nW0++] = g; }
    cnorm(&c);
    int nV = 0; for (int i = nW0 - 1; i >= 0 && W0[i].t == 3; i--) nV++;
    printf("START #%lld n=%lld digits=%d V=%d endvirt=%d pure=%d\n", root, n0, nW0, nV, virt, PURE); fflush(stdout);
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
        } else if (pm == 'w' || pm == 'W') {
            dig last = W0[nW0 - 1]; int m = 2 + (int)(t % 40); if (m >= MAXD - 2) m = MAXD - 2;
            for (int i = 0; i < m - 1; i++) {
                if (pm == 'W' || rnd() % 4) { Wt[i].t = 3; Wt[i].s = (int)(rnd() & 3); }
                else { Wt[i].t = 1; Wt[i].p = 4 + 3 * (ll)(rnd() % 7); Wt[i].s = (int)(rnd() & 1); }
            }
            Wt[m - 1] = last; nWt = m;
        } else if (pm == 'v') {
            for (int i = nW0 - nV; i < nW0 - 1; i++) Wt[i].s = (int)(rnd() & 3);
        }
        if (pm == 'R') {
            ll nn = 1 + (ll)(rnd() % 40); int m = 1 + (int)(t % 30);
            en = 0; eput(0, 1); eput(1, nn); eput(0, 1);
            for (int i = 0; i < m; i++) { eput(1, 1 + (ll)(rnd() % 6)); eput(0, 1); }
            R.n = 0; L.n = 0; for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
            n1 = nn; goto runit;
        }
        if (n1 < 1) continue;
        en = 0; eput(0, l0); eput(1, n1); eput(0, 1);
        int v = 0; for (int i = 0; i < nWt; i++) { edig(&Wt[i], v); v = borrows(&Wt[i]); }
        if (v != virt) { printf("T %lld borrow mismatch\n", t); continue; }
        for (int d = c.d; d < sR0n; d++) { int b = sR0b[sR0n - 1 - d]; ll len = sR0l[sR0n - 1 - d] - (d == c.d ? c.u : 0); eput(b, len); }
        R.n = 0; L.n = 0; for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
    runit:
        root = start; nev = 0; evcap = cap; nD1 = nCUT = nEXT = nbadf = nbadc = ndirty = 0; nopen = 0; dw = 0; XWHY[0] = 0;
        resetflags();
        int code = setjmp(JB);
        if (code == 0) {
            int r = go(tgt);
            printf("T %lld n'=%lld RES=%s root=%lld D1=%llu CUT=%llu EXT=%llu dirty=%llu\n", t, n1, r ? "CAP" : "OK", root, nD1, nCUT, nEXT, ndirty);
        } else printf("T %lld n'=%lld RES=%s root=%lld why=%s\n", t, n1, code == 7 ? "X" : "ERR", root, XWHY);
        fflush(stdout);
        if (STOP) break;
    }
    printf("SUM episodes=%llu RA/RB-in-episode=%llu RA/RB-reading-a-violation=%llu maxeplen=%llu\n", nepis, nrarb_in, nrarb_read, maxeplen);
    for (int i = 0; i < 12; i++) printf("RULE %s n=%llu created=%llu\n", RNM[i], rulecnt[i], creat[i]);
    for (ull h = 0; h < CT; h++) if (ckey[h]) printf("CEN n=%llu %s\n", ccnt[h], ckey[h]);
    for (ull h = 0; h < ET; h++) if (ekey[h]) printf("EPK n=%llu root0=%lld %s\n", ecnt[h], eroot[h], ekey[h]);
    return 0;
}
