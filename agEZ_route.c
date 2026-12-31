/* agEZ_route.c (agent EZ, 2026-12-31): agEW_dirty.c (rules unchanged) + per-run genealogy of L: every 1-run of L carries
 * (index from the bottom) the history of the events that changed the length of the 0-run directly above it (its frame):
 * merges (tag by the new frame: N = 0 mod 3, C = 1, A = 2 mod 3, B = 1 mod 3 and >= 4), chain stops (D, -2), -3, +3,
 * with the number of non-EXT RAs inside open windows (ndRA) since the run's birth.  At every read of a face != 0 (mod 3) or
 * of length 4 the history is censused (route of the read, number of window RAs since birth / since the lineage root).
 * Also an R-census for X2: front patterns 1^a 0^b at II-events and factors 0^a 1^c 0^b (c <= 2, b >= 3 finite) in R.
 * env EZPR=k: print k anomalous reads in full.  */
/* agEW_dirty.c (agent EW, 2026-12-31): agER_track.c (rules unchanged) + a catalogue of DIRTY EPISODES: from an RA inside an
 * open D'1 window (dw) until the stack is quiet again (no open window, no =2 run in L, no H-violation) or the root returns.
 * For each episode: the end events (RA/RB with face/frame), max number of =2 runs in L, max open windows, and outcome
 * flags (X, H* broken at an RA/RB, a chain reading an H-violation, face/frame not = 0, F1w/F2/F3 failures, H1 runs).
 * New perturbation mode 'a' (adversarial): short V (r digits, often all D3.3) behind a prefix with big D_p, so that V
 * overflows during a window at small r.  env EWPJ (max j of D_p prefix), EWR (max r), EWN (n += 3*rnd(EWN)), EWPRINT (episodes printed). */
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
static int *svb; static ll *svl; static int sv_lo;
#define HL 48
static unsigned char *a_lin, *a_anom, *a_kind, *a_rule, *a_ext; static int *a_hn; static char (*a_hist)[HL];
static ull nRAx; static int *a_rx0; static ull ndRA_pre, ep0;
static int *a_dra0, *a_draL; static ull *a_born; static char *a_rt, *a_fres; static int *a_rtd; static ll *a_rtf;   /* agEZ: original (bit, length) of every L index touched in this step */
static void svtouch(int idx) { while (sv_lo > idx) { sv_lo--; svb[sv_lo] = L.b[sv_lo]; svl[sv_lo] = L.l[sv_lo]; } }
static void ezalloc(void);
static void sinit(stk *s) { s->n = 0; s->b = malloc(sizeof(int) * MAXR); s->l = malloc(sizeof(ll) * MAXR); if (s == &L) ezalloc(); }
static void spush(stk *s, int b, ll k) {
    if (k <= 0) return;
    if (s == &L && s->n < Lminn) Lminn = s->n;
    if (s->n == 0 && b == 0) return;                       /* zeros on an empty stack are blank */
    if (s->n && s->b[s->n - 1] == b) { if (s == &L) svtouch(s->n - 1); s->l[s->n - 1] += k; return; }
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
        if (s == &L) svtouch(s->n - 1);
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
/* ===== agEW: dirty-episode catalogue ===== */
static ll n2; static ll nviol; static void sig(char *buf, int nr); static void bprint(int nb); static void cadd(const char *k);
static int dep; static ull deplen, ndep, ndepX; static int dmaxn2, dmaxopen; static unsigned dflags; static int ndirtyin;
static char dfirst[300]; static char dseq[1600]; static int dsl; static ll droot0; static int EWPRINT;
static ull hsev, hsviol;   /* H* at RA/RB events: count of events, violations */
#define F_X 1
#define F_HSTAR 2
#define F_READ 4
#define F_FACE 8
#define F_F3 16
#define F_FRAME 32
#define F_H1 64
#define F_F2 128
#define F_F1W 256
#define F_ROOT 512
#define F_MULTI 1024
#define F_STACK2 2048
#define F_OPEN2 4096
static const char *FN[13]={"X","H*@RARB","READVIOL","FACE!=0","F3fail","FRAME!=0","H1run","F2fail","F1wfail","rootEnd","multiDirty","twoDef","twoOpen"};
static char *lx(ll x) { static char bb[4][16]; static int q; q = (q + 1) & 3; if (x >= INF) snprintf(bb[q], 16, "$"); else if (x <= 12) snprintf(bb[q], 16, "%lld", x); else snprintf(bb[q], 16, "B%lld", x % 3); return bb[q]; }
static void dput(const char *t) { if (dsl < 1500) dsl += snprintf(dseq + dsl, 1600 - dsl, "%s ", t); else if (dsl < 1590) dsl += snprintf(dseq + dsl, 1600 - dsl, "..."); }
static int hstar_ok(void) {   /* H*: depth>=1 1-runs: not =1, and =2 only directly under a 0-run =0 (mod 3), >= 3 */
    for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1) { ll c = slen(&L, d), a = slen(&L, d - 1);
        if (c % 3 == 1) return 0; if (c % 3 == 2 && (a < 3 || (a < INF && a % 3 != 0))) return 0; }
    return 1;
}
static int dmaxchain; static ull chainhist[16];
static int maxchain(void) { int best = 0, cur = 0; for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1) { if (slen(&L, d) % 3) { cur++; if (cur > best) best = cur; } else cur = 0; } return best; }
static int nh1(void) { int k = 0; for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1 && slen(&L, d) % 3 == 1) k++; return k; }
static int ndef(void) { int k = 0; for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1 && slen(&L, d) % 3 == 2) k++; return k; }
static int def2depth(void) { for (int d = 1; d < L.n; d++) if (sbit(&L, d) == 1 && slen(&L, d) % 3 == 2) return d; return -1; }
#define CK 200003
static char *kkey[CK]; static ull kcnt[CK]; static ll kroot[CK]; static ll kt[CK];
static ll TRIAL;
static void kadd(const char *k) {
    ull h = 1469598103934665603ULL; for (const char *p = k; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ULL;
    h %= CK; while (kkey[h] && strcmp(kkey[h], k)) h = (h + 1) % CK;
    if (!kkey[h]) { kkey[h] = strdup(k); kroot[h] = droot0; kt[h] = TRIAL; }
    kcnt[h]++;
}
static void dend(unsigned extra) {
    if (!dep) return;
    dflags |= extra; if (dflags & F_X) ndepX++;
    char fl_[200]; int k = 0; fl_[0] = 0; for (int i = 0; i < 13; i++) if (dflags & (1u << i)) k += snprintf(fl_ + k, 200 - k, "%s,", FN[i]);
    char key[2400];
    chainhist[dmaxchain < 15 ? dmaxchain : 15]++;
    snprintf(key, sizeof key, "FIRST[%s] maxdef=%d maxopen=%d chain=%d flags=%s", dfirst, dmaxn2, dmaxopen, dmaxchain, k ? fl_ : "-");
    kadd(key);
    snprintf(key, sizeof key, "SEQ flags=%s :: %s", k ? fl_ : "-", dseq);
    kadd(key);
    if (EWPRINT > 0 || (dflags & (F_X | F_HSTAR | F_READ | F_FACE | F_FRAME | F_F2 | F_F1W))) { if (EWPRINT > 0) EWPRINT--;
        printf("DEP chain=%d trial=%lld root=%lld len=%llu dirtyRA=%d maxdef=%d maxopen=%d flags=%s first=[%s] seq=%s\n", dmaxchain, TRIAL, droot0, deplen, ndirtyin, dmaxn2, dmaxopen, k ? fl_ : "-", dfirst, dseq); fflush(stdout); }
    dep = 0; ndep++;
}
static ull nface[3], nface4, nfacepr; static ll lastj = -1; static ull lastjev; static ull nev;
static ull nf4short, nf4any;
static void facehook(ll f, const char *rule) { nface[f % 3]++;
    if (f == 4) { nf4any++; printf("FACE4 trial=%lld root=%lld rule=%s below: top0=%lld run=%c%lld dep=%d\n", TRIAL, root, rule, slen(&L, 0), sbit(&L, 1) ? 'a' : '.', slen(&L, 1), dep); if (L.n >= 2 && sbit(&L, 1) == 1 && slen(&L, 1) <= 2) { nf4short++; printf("FACE4-ON-SHORT (X1 precondition)\n"); } } if (f % 3) { char k3[128]; snprintf(k3, sizeof k3, "AFACE f=%s rule=%s lastj=%lld ago=%llu dep=%d", lx(f), rule, lastj, nev - lastjev, dep); cadd(k3); } if (f == 4) nface4++; if (f % 3 && nfacepr++ < 60) { printf("FACE%%3!=0 trial=%lld root=%lld rule=%s face=%lld dep=%d open=%lld\n", TRIAL, root, rule, f, dep, nopen); bprint(16); fflush(stdout); } }
static int CLIPC; static int CLIPON, CLIP, CLIPP = 100, CLIPR = 1; static ull nclip; static ull rnd(void);
static void evhook(const char *desc, int dirtyRA) {
    if (dirtyRA && !dep) { ep0 = ndRA_pre; dep = 1; dmaxchain = 0; deplen = 0; dmaxn2 = n2; dmaxopen = (int)nopen; dflags = 0; ndirtyin = 1; dsl = 0; droot0 = root;
        int d2 = def2depth(); char sg[600]; sig(sg, 7);
        snprintf(dfirst, sizeof dfirst, "%s def=%d d2=%s open=%lld | %s", desc, ndef(), d2 < 0 ? "-" : lx(d2), nopen, sg); }
    else if (dirtyRA && dep) { ndirtyin++; dflags |= F_MULTI; }
    if (dep) dput(desc);
}
static char *lc(ll x);
static void ezalloc(void) { a_lin = calloc(MAXR, 1); a_anom = calloc(MAXR, 1); a_kind = calloc(MAXR, 1); a_rule = calloc(MAXR, 1); a_ext = calloc(MAXR, 1);
    a_hn = calloc(MAXR, sizeof(int)); a_hist = calloc(MAXR, HL); a_dra0 = calloc(MAXR, sizeof(int)); a_draL = calloc(MAXR, sizeof(int)); a_born = calloc(MAXR, sizeof(ull));
    svb = calloc(MAXR, sizeof(int)); svl = calloc(MAXR, sizeof(ll));
    a_rx0 = calloc(MAXR, sizeof(int)); a_rt = calloc(MAXR, 1); a_fres = calloc(MAXR, 1); a_rtd = calloc(MAXR, sizeof(int)); a_rtf = calloc(MAXR, sizeof(ll)); }
/* ===== agEZ: genealogy attributes of the 1-runs of L (index from the bottom) ===== */
static int EZZ0, EZOUT; static int trialmaxopen; static ull nD1in; static ll lastD1s = -1;
static ull ndRA;                 /* non-EXT RAs while a D'1 window is open (per trial) */
static int rd_face = -1, rd_rule; static int EZPR; static ull nUnexpl, nAnomRd, nF4rd, nShortExt, nShortExt2; static int maxShortExt;
static ll EZTR = -1;
static void hput(int i, const char *t) { int n = a_hn[i]; int k = (int)strlen(t);
    if (EZTR >= 0 && root >= EZTR) { printf("HPUT idx=%d len=%lld tag=%s  L:", i, L.l[i], t); for (int q = (L.n > 10 ? L.n - 10 : 0); q < L.n; q++) printf(" %c%lld", L.b[q] ? 'a' : '.', L.l[q]); printf("\n"); }
    while (n + k + 1 >= HL - 1 && n > 0) {   /* drop the oldest token */
        char *sp = strchr(a_hist[i], ' '); if (!sp) { n = 0; a_hist[i][0] = 0; break; }
        int cut = (int)(sp - a_hist[i]) + 1; memmove(a_hist[i], a_hist[i] + cut, n - cut + 1); n -= cut; }
    if (n + k + 1 < HL - 1) { memcpy(a_hist[i] + n, t, k); a_hist[i][n + k] = ' '; a_hist[i][n + k + 1] = 0; n += k + 1; }
    a_hn[i] = n; }
/* the frame residue of run i changed to r by an event of type c (frame before f0) */
static void setres(int i, int r, char c, ll f0) { if (a_fres[i] == 0 && r != 0) { a_rt[i] = c; a_rtd[i] = (int)ndRA - a_dra0[i]; a_rtf[i] = f0; } a_fres[i] = (char)r; }
static void fresh(int i, int kind) { a_rt[i] = 0; a_fres[i] = 0; a_rtd[i] = 0; a_rtf[i] = 0;
    if (kind == 0 && i + 1 < L.n && L.b[i + 1] == 0 && L.l[i + 1] < INF) { a_fres[i] = (char)(L.l[i + 1] % 3); if (a_fres[i]) a_rt[i] = 'P'; }
    a_lin[i] = 0; a_anom[i] = 0; a_kind[i] = kind; a_rule[i] = 0; a_ext[i] = 0; a_hn[i] = 0; a_hist[i][0] = 0;
    a_born[i] = nev; a_dra0[i] = (int)ndRA; a_draL[i] = (int)ndRA; a_rx0[i] = (int)nRAx; }
static const char *RDN[4] = {"-", "D1", "RB4", "RBC4"};
/* the letters of the frame history: route = the residue-changing events A, B, C (merges), D (chain stop) */
static void hletters(int i, char *out) { int k = 0; for (char *p = a_hist[i]; *p; p++) if ((p == a_hist[i] || p[-1] == ' ') && *p != '~') out[k++] = *p; out[k] = 0; }
static void readhook(int fi, ll f, int rule) {
    rd_face = fi; rd_rule = rule;
    if (fi < 0 || fi >= L.n) return;
    if (f % 3 == 0 && f != 4) return;
    char let[HL]; hletters(fi, let);
    /* the frame residue as implied by the history (start 0 at the birth): check against the actual frame */
    char rt = a_rt[fi] ? a_rt[fi] : '0'; int expl = rt == 'A' || rt == 'B' || rt == 'C' || rt == 'D';
    ll zf = (fi + 1 < L.n && L.b[fi + 1] == 0) ? L.l[fi + 1] : -1; if (zf >= 0 && zf % 3 != a_fres[fi]) { char k[64]; snprintf(k, 64, "ZRESMISMATCH f%%3=%lld", f % 3); cadd(k); }
    int dB = (int)ndRA - a_dra0[fi], dL = (int)ndRA - a_draL[fi];
    char key[300];
    snprintf(key, sizeof key, "ZR f=%s rule=%s kind=%d lin=%d anom=%d route=%c@%s(dRA=%d) dRAbirth=%d dRAlin=%d open=%lld", lx(f), RDN[rule], a_kind[fi], a_lin[fi], a_anom[fi], rt, lx(a_rtf[fi]), a_rtd[fi], dB, dL, nopen);
    cadd(key);
    snprintf(key, sizeof key, "ZRS f%%3=%lld anom=%d route=%s dRAbirth=%d", f % 3, a_anom[fi] > 2 ? 3 : a_anom[fi], expl ? (rt == 'A' ? "A" : rt == 'B' ? "B" : rt == 'C' ? "C" : "D") : "none", dB > 3 ? 4 : dB);
    cadd(key);
    if (f % 3) nAnomRd++; if (f == 4) nF4rd++;
    { snprintf(key, sizeof key, "ZDEPTH f=%s route=%c trialMaxOpen=%d nestedD1sofar=%s thisReadIsNestedD1=%s", f == 4 ? "4" : f % 3 == 1 ? "=1" : "=2", rt, trialmaxopen > 3 ? 3 : trialmaxopen, nD1in ? "yes" : "no", (rule == 1 && nopen > 0) ? "yes" : "no"); cadd(key); }
    if (f % 3) { snprintf(key, sizeof key, "ZTRIAL f%%3=%lld trialWindowRA=%s", f % 3, ndRA == 0 ? "0" : ndRA == 1 ? "1" : ">=2"); cadd(key);
        if (!dep && EZOUT > 0) { EZOUT--; printf("ZOUTSIDE trial=%lld root=%lld f=%lld rule=%s route=%c(f0=%lld) trialWindowRA=%llu trialRA=%llu hist=[%s]\n", TRIAL, root, f, RDN[rule], rt, a_rtf[fi], ndRA, nRAx, a_hist[fi]); bprint(40); fflush(stdout); } }
    { int ep = dep ? (int)(ndRA - ep0) : -1; snprintf(key, sizeof key, "ZEP f=%s route=%c anom=%d epRA=%d", f == 4 ? "4" : f % 3 == 1 ? "=1" : "=2", rt, a_anom[fi] > 2 ? 3 : a_anom[fi], ep > 5 ? 6 : ep); cadd(key); }
    { int dx = (int)nRAx - a_rx0[fi]; snprintf(key, sizeof key, "ZRX f%%3=%lld route=%c rule=%s allRAbefore=%d windowRAbefore=%d", f % 3, rt, RDN[rule], dx > 3 ? 4 : dx, dB > 3 ? 4 : dB); cadd(key);
      if (EZZ0 > 0 && f % 3 && dB == 0) { EZZ0--; printf("ZZERO trial=%lld root=%lld f=%lld rule=%s route=%c(f0=%lld) allRA=%d hist=[%s] lin=%d anom=%d dRAlin=%d open=%lld\n", TRIAL, root, f, RDN[rule], rt, a_rtf[fi], dx, a_hist[fi], a_lin[fi], a_anom[fi], dL, nopen); bprint(60); fflush(stdout); } }
    if (!expl && f % 3) { nUnexpl++; if (nUnexpl < 10) { printf("UNEXPLAINED trial=%lld root=%lld f=%lld rule=%s rt=%c hist=[%s]\n", TRIAL, root, f, RDN[rule], rt, a_hist[fi]); bprint(20); } }
    if (EZPR > 0 && (f % 3)) { EZPR--; printf("ZREAD trial=%lld root=%lld f=%lld rule=%s kind=%d lin=%d anom=%d route=%c(f0=%lld,dRA=%d) hist=[%s] dRAbirth=%d dRAlin=%d open=%lld\n", TRIAL, root, f, RDN[rule], a_kind[fi], a_lin[fi], a_anom[fi], rt, a_rtf[fi], a_rtd[fi], a_hist[fi], dB, dL, nopen); }
    if (f == 4 && fi >= 2 && L.b[fi - 2] == 1) { int c = fi - 2;
        snprintf(key, sizeof key, "ZF4 below=%s kind=%d rule=%s ext=%d dRAbirth(face)=%d dRAbirth(below)=%d", lx(L.l[c]), a_kind[c], RDN[a_rule[c]], a_ext[c], dB, (int)ndRA - a_dra0[c]); cadd(key); }
}
/* after every step: attribute bookkeeping (indices < Lminn-1 untouched; Lminn-1 possibly changed; >= Lminn new) */
static void ezpost(void) {
    int m = Lminn - 1;
    if (m >= 0 && m < L.n && sv_lo <= m) {
        int b0 = svb[m]; ll l0 = svl[m]; int b1 = L.b[m]; ll l1 = L.l[m];
        if (b0 == 1 && b1 == 1) {
            if (rd_face == m && l1 == l0 - 4) {                    /* the remainder of a read: a new lineage member */
                unsigned char lin = a_lin[m], an = a_anom[m]; int draL = a_draL[m];
                fresh(m, 1); a_lin[m] = lin + 1; a_anom[m] = an + (l0 % 3 != 0); a_rule[m] = rd_rule; a_draL[m] = draL;
            } else if (l1 > l0 && m + 1 < L.n && L.b[m + 1] == 0) {  /* a merge onto a buried run: the new frame */
                ll fr = L.l[m + 1]; char t[32]; char c = fr % 3 == 0 ? 'N' : fr == 1 ? 'C' : fr % 3 == 2 ? 'A' : 'B';
                snprintf(t, sizeof t, "%c%s/%d", c, lx(fr), (int)ndRA - a_dra0[m]); hput(m, t); setres(m, (int)(fr % 3), c, fr);
            }
        } else if (b0 == 0 && b1 == 0 && m - 1 >= 0 && L.b[m - 1] == 1 && l1 != l0) {   /* the frame of run m-1 changed */
            ll dl = l1 - l0; char c = dl == -2 ? 'D' : (dl % 3 == 0 && dl < 0) ? '-' : dl == 3 ? '+' : '?'; char t[32];
            snprintf(t, sizeof t, "%c%s/%d", c, lx(l1), (int)ndRA - a_dra0[m - 1]);
            if (c == 'D') snprintf(t, sizeof t, "D%s>%s/%d", lx(l0), lx(l1), (int)ndRA - a_dra0[m - 1]);
            hput(m - 1, t); setres(m - 1, (int)(l1 % 3), c == '-' ? 'M' : c, l0);
            if (c == '?') { char k[96]; snprintf(k, sizeof k, "ZFRAME? dl=%lld", dl); cadd(k); }
            if (c == 'D' && L.l[m - 1] % 3) { char k[128]; snprintf(k, sizeof k, "ZD chainstop over c%%3=%lld frame %s->%s dRAbirth=%d", L.l[m - 1] % 3, lx(l0), lx(l1), (int)ndRA - a_dra0[m - 1]); cadd(k); }
            if (dl == 3) { a_ext[m - 1]++; if (L.l[m - 1] <= 2 && a_kind[m - 1] == 1) { nShortExt++; if (a_ext[m - 1] >= 2) nShortExt2++; if (a_ext[m - 1] > maxShortExt) maxShortExt = a_ext[m - 1];
                    printf("ZSHORTEXT trial=%lld root=%lld rho=%lld rule=%s ext=%d frame=%lld dRAbirth=%d\n", TRIAL, root, L.l[m - 1], RDN[a_rule[m - 1]], a_ext[m - 1], l1, (int)ndRA - a_dra0[m - 1]); } }
        }
    }
    for (int i = (Lminn > 0 ? Lminn : 0); i < L.n; i++) if (L.b[i] == 1) fresh(i, 0);
    rd_face = -1;
}
/* ===== agEZ: R census for X2 ===== */
static ull rscan_ev; static ull nQ1, nQ2;
static void rfront(const char *cls) {   /* at a II-event: R = 1^a 0^b ... with b >= 2 */
    if (R.n < 2 || sbit(&R, 0) != 1) return;
    ll a = slen(&R, 0), b = slen(&R, 1);
    if (b < 2) return;
    char k[128]; snprintf(k, sizeof k, "RFRONT %s a=%s b=%s next=%s", cls, lc(a), b >= INF ? "$" : lc(b), R.n > 2 ? lc(slen(&R, 2)) : "$"); cadd(k);
}
static ull nXPRE;
static void xpre(const char *cls) {   /* the X2 precondition of Lemma Z-X: R = 1 0 1 0^b x..., 3 <= b < inf, at a II-event */
    if (R.n >= 5 && sbit(&R, 0) == 1 && slen(&R, 0) == 1 && slen(&R, 1) == 1 && slen(&R, 2) == 1 && slen(&R, 3) >= 3) {
        nXPRE++; char k[96]; snprintf(k, sizeof k, "XPRE %s b=%s", cls, lc(slen(&R, 3))); cadd(k);
        if (nXPRE <= 3) { printf("XPRE trial=%lld root=%lld %s\n", TRIAL, root, cls); bprint(30); } }
}
static void rscan(int full) {   /* factors 0^a 1^c 0^b with c <= 2, b >= 3 finite, in the first 16 runs of R (or all) */
    int lim = full ? R.n : (R.n < 16 ? R.n : 16);
    for (int d = 1; d + 1 < lim; d++) if (sbit(&R, d) == 1 && slen(&R, d) <= 2 && sbit(&R, d - 1) == 0 && sbit(&R, d + 1) == 0 && d + 1 < R.n - 0) {
        ll a = slen(&R, d - 1), b = slen(&R, d + 1);
        if (b >= 3 && d + 2 < R.n) {   /* finite 0-run >= 3 followed by more tape */
            if (slen(&R, d) == 1) nQ1++; else nQ2++;
            char k[128]; snprintf(k, sizeof k, "RFACT %s a=%s c=%lld b=%s pos=%d", full ? "full" : "front", lc(a), slen(&R, d), lc(b), d > 9 ? 9 : d); cadd(k);
        }
    }
    if (full) for (int d = 0; d + 1 < R.n; d++) if (sbit(&R, d) == 0 && slen(&R, d) >= 3 && d >= 1) {
        char k[96]; snprintf(k, sizeof k, "R03 full prev1=%s b=%s", lc(slen(&R, d - 1)), lc(slen(&R, d))); cadd(k); }
}
static void doRA(void) {
    ndRA_pre = ndRA;
    if (HCHK) hcheck("RA");
    if (nopen > 0) { ndirty++; dw = 1; dwroot = root; }          /* an RA while a D'1 window is open (D1EP not yet closed by its RB3SS) */
    if (sbit(&L, 0) == 1) {
        /* EXT: L' 1 0 111 | 0 0 $ */
        if (slen(&L, 0) == 3 && slen(&L, 1) == 1 && sbit(&L, 2) == 1 && R.n == 0) {
            spop(&L, 1, 3); spop(&L, 0, 1); spop(&L, 1, 1);
            spush(&R, 1, 2); spush(&R, 0, 1); spush(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, 3);   /* 1110 1011 */
            evhook("E", nopen > 0);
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
        spop(&R, 0, 2);
        if (nopen > 0) { ndRA++; char k[96]; snprintf(k, 96, "ZDS CUT s=%s r=%s", lx(s), lx(lastD1s)); cadd(k); } nRAx++;
        { ll nb = s + 1; if (CLIPON && CLIPC >= 1 && nb > CLIPC && (int)(rnd() % 100) < CLIPP) { nb = CLIPC + (ll)(rnd() % (ull)(CLIPR)); if (nb > s + 1) nb = s + 1; nclip++; } pushblocks(&R, nb); }
        { char dsc[64]; snprintf(dsc, 64, "C%s", lx(z)); evhook(dsc, nopen > 0); if (dep && z < INF && z % 3) dflags |= F_FRAME; }
        nbadc += (z < INF && z % 3 != 0); nCUT++; ev("EV CUT s=%lld f=%lld", s, z >= INF ? -1 : z); return;
    }
    ll e = slen(&L, d + 1);
    if (z == 1 && e >= 4 && e < INF) {
        /* D1EP: 1^(n+4) 0 (1110)^s | 0 0 W -> 1^n 0 0 0 | (1110)^(s+1) W */
        readhook(L.n - 1 - (d + 1), e, 1);
        if (nopen > 0) { ndRA++; char k[96]; snprintf(k, 96, "ZDS D1 s=%s r=%s", lx(s), lx(lastD1s)); cadd(k); } nRAx++;
        lastD1s = s;
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 1); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 0, 2);
        { ll nb = s + 1; if (CLIPON && CLIP >= 1 && nb > CLIP && (int)(rnd() % 100) < CLIPP) { nb = CLIP + (ll)(rnd() % (ull)(CLIPR)); if (nb > s + 1) nb = s + 1; nclip++; } pushblocks(&R, nb); }
        { int was = nopen > 0; char dsc[64]; snprintf(dsc, 64, "D%s", lx(e)); evhook(dsc, was); if (dep && e % 3) dflags |= F_FACE; facehook(e, "D1"); }
        nbadf += (e % 3 != 0); nD1++; if (nopen > 0) nD1in++; nopen++; if (nopen > trialmaxopen) trialmaxopen = (int)nopen; ev("EV D1 s=%lld face=%lld", s, e); return;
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
        readhook(L.n - 1 - (d + 1), f1, 2);
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 1);
        if (dep) { char dsc[64]; snprintf(dsc, 64, "b%s", lx(f1)); dput(dsc); if (f1 % 3) dflags |= F_FACE; } facehook(f1, "RB4");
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
        if (dep) { char dsc[64]; snprintf(dsc, 64, "S%s", lx(z)); dput(dsc); if (z < INF && z % 3) dflags |= F_FRAME; }
        nopen--; if (nopen <= 0) { nopen = 0; dw = 0; } nRBSS++; ev("EV RB3SS s=%lld f=%lld", s, z >= INF ? -1 : z); return;
    }
    ll ee = slen(&L, e + 1);
    if (z == 1 && ee >= 4 && ee < INF) {
        readhook(L.n - 1 - (e + 1), ee, 3);
        if (m) { spop(&L, 1, m); } spop(&L, 0, 2); spop(&L, 1, 3);
        for (ll i = 0; i < s; i++) { spop(&L, 0, 1); spop(&L, 1, 3); }
        spop(&L, 0, 1); spop(&L, 1, 4); spush(&L, 0, 3);
        spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, m + 2); spush(&R, 0, 2); spush(&R, 1, 3); pushblocks(&R, s);
        if (dep) { char dsc[64]; snprintf(dsc, 64, "c%s", lx(ee)); dput(dsc); if (ee % 3) dflags |= F_FACE; } facehook(ee, "RBC4");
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
static ull evcap; static int PURE;
static ull creat[16];  /* violations created, by rule */
static ull nDirtyRead;
static void step(void) {
    int rr = -1; int isRARB = 0, isRA = 0;
    oldn = L.n; Lminn = L.n; sv_lo = L.n; rd_face = -1; hpos++;
    if ((++rscan_ev & 65535) == 0) rscan(1); else if (sbit(&R, 0) == 0 || slen(&R, 0) <= 2) rscan(0); hsave(); bsave(); bpos++;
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
            ll z = slen(&L, d); if (dep && z >= 2 && z < INF && z != 3 && slen(&L, d + 1) < INF && slen(&L, d + 1) % 3 == 2) dflags |= F_F1W; if (z >= 2 && z < INF) { char k[96]; snprintf(k, sizeof k, "CUTZ dw=%d z=%s c=%s cm=%lld", dw, lc(z), lc(slen(&L, d + 1)), slen(&L, d + 1) >= INF ? -1 : slen(&L, d + 1) % 3); cadd(k); } }
        census2("RA"); hsev++; if (!hstar_ok()) { hsviol++; if (dep) dflags |= F_HSTAR; else if (hsviol < 20) { printf("HSTAR-OUTSIDE trial=%lld root=%lld RA\n", TRIAL, root); bprint(12); } }
        ull a = nEXT, b = nCUT; doRA(); rr = nEXT > a ? 6 : nCUT > b ? 7 : 8; goto post;
    }
    {
        ll j, z; if (sbit(&L, 0) == 1) { j = slen(&L, 0); z = slen(&L, 1); } else { j = 0; z = slen(&L, 0); }
        if (j % 3 == 1 && z != 2) { const char *hd; if (slen(&R,0) >= 3) hd = "11"; else if (slen(&R,0) == 2) hd = (R.n >= 2) ? "10" : "1$"; else hd = "0";
            char k[96]; snprintf(k, sizeof k, "DEF z=%s j=%s head=%s dw=%d", lc(z), lc(j), hd, dw); cadd(k); }
        rfront(z == 1 ? "II1" : z >= 3 ? "II0" : "RB");
        xpre(z == 1 ? "II1" : z >= 3 ? "II0" : "RB");
        if (z == 1) { if (j) spop(&L, 1, j); spop(&L, 0, 1); spop(&L, 1, 1); spop(&R, 1, 1); spush(&R, 0, 1); spush(&R, 1, j + 2); rr = 3; goto post; }
        if (z >= 3) {
            if (z < INF) { int dc = j ? 2 : 1; ll c = slen(&L, dc); if (c < INF && c % 3 == 2) { char k[96]; snprintf(k, sizeof k, "II0 z=%s j=%s c=%s next=%s dw=%d", lc(z), lc(j), lc(c), nextR(), dw); cadd(k); if (dep && z==3 && j==0 && strcmp(nextR(),"R1")) dflags |= F_F3;
                if (z == 3 && j % 3 != 2) { lastj = j; lastjev = nev; if (j > 0) { char k2[128]; snprintf(k2, sizeof k2, "F2F j%%3=%lld j=%s prev=%s c=%s dep=%d", j % 3, lc(j), RNM[HR[(hpos - 1) & 15].rr], lc(c), dep); cadd(k2); } } if (dep && z==3 && j%3==1) dflags |= F_F2; if (z==3 && j==0 && strcmp(nextR(),"R1") && F3PR>0) { F3PR--; printf("F3FAIL root=%lld dw=%d dwroot=%lld\n", root, dw, dwroot); bprint(F3H); fflush(stdout);}  } }
            if (j) spop(&L, 1, j);
            if (z < INF) spop(&L, 0, 3);
            spop(&R, 1, 1);
            if (PURE && L.n > 0) { spush(&L, 1, 3); spush(&L, 0, j + 1); rr = 4; goto post; }   /* MAC_II0 as one rule */
            spush(&R, 0, 1); spush(&R, 1, j + 2); spush(&R, 0, 1); rr = 5; goto post;
        }
        isRARB = 1; rd = readdepth(0); vd = mindepthviol();
        { int d = (sbit(&L, 0) == 1) ? 1 : 0; if (slen(&L, d + 1) == 3) { int e = d + 2; while (sbit(&L, e) == 0 && slen(&L, e) == 1 && e + 1 < L.n && sbit(&L, e + 1) == 1 && slen(&L, e + 1) == 3) e += 2;
            ll z = slen(&L, e); if (dep && z >= 2 && z < INF && z != 3 && slen(&L, e + 1) < INF && slen(&L, e + 1) % 3 == 2) dflags |= F_F1W; if (z >= 2 && z < INF) { char k[96]; snprintf(k, sizeof k, "RBSSZ dw=%d z=%s c=%s cm=%lld", dw, lc(z), lc(slen(&L, e + 1)), slen(&L, e + 1) >= INF ? -1 : slen(&L, e + 1) % 3); cadd(k); } } }
        census2("RB"); hsev++; if (!hstar_ok()) { hsviol++; if (dep) dflags |= F_HSTAR; else if (hsviol < 20) { printf("HSTAR-OUTSIDE trial=%lld root=%lld RB\n", TRIAL, root); bprint(12); } }
        ull a = nRB4, b = nRBSS; doRB(); rr = nRB4 > a ? 9 : nRBSS > b ? 10 : 11;
    }
post:
    ezpost();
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
        if (vd >= 0 && vd <= rd) { nrarb_read++; if (dep) dflags |= F_READ; if (nDirtyRead++ < 20) printf("READ-VIOL root=%lld rule=%s vd=%d rd=%d pre: %s\n", root, RNM[rr], vd, rd, pre); }
    }
    if (dep) { deplen++; if (n2 > dmaxn2) dmaxn2 = (int)n2; if (nopen > dmaxopen) dmaxopen = (int)nopen; if (nopen >= 2) dflags |= F_OPEN2;
        if (nviol && nh1()) dflags |= F_H1; if (n2 >= 2 && ndef() >= 2) dflags |= F_STACK2;
        if (n2 >= 2 || nviol) { int mc = maxchain(); if (mc > dmaxchain) dmaxchain = mc; }
        if (nopen <= 0 && n2 == 0 && nviol == 0) dend(0); }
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
        if (L.n == 0) { if (dep) dend(nopen > 0 ? F_ROOT : 0); nopen = 0; dw = 0; root++; if (root >= target) return 0; }
        step();
    }
}
static int sR0n; static int *sR0b; static ll *sR0l;
static ull rng;
static ull rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static dig W0[MAXD]; static int nW0;
static void resetflags(void) { nviol = 0; n2 = 0; for (int i = 0; i < L.n; i++) { fl[i] = flagof(i); nviol += fl[i]; f2[i] = (L.b[i] == 1 && L.l[i] % 3 == 2); n2 += f2[i]; } ein = 0; }

/* ===== agEW mode C: forced aftermath of a chain stop (CUT / RB3SS) at a frame 0^F directly over a run c =====
 * L = 1^1000 0^3 1^c 0^F (111 0)^s [111 0 0 1^m]   R = 0 0 W (CUT)  or  1 W (RB3SS),  W = 1^5 0 1^7 0 (a sentinel:
 * the run stops as soon as an event would read W).  Pure rules.  Outcome for c: consumed (shortened / removed),
 * merged (c+3), read (face of D1EP/RB4/RB3C4S), or W (undetermined: R reached W first), or X.                  */
static int cutcheck(ll F, ll s, int rbss, ll m, ll c0, char *out, int verbose) {
    L.n = 0; R.n = 0; dep = 0; nopen = 1; PURE = 1; HYB = 0; FLAGS = 3;
    spush(&L, 1, 1000); spush(&L, 0, 3); spush(&L, 1, c0); int ic = L.n - 1; spush(&L, 0, F);
    for (ll i = 0; i < s; i++) { spush(&L, 1, 3); spush(&L, 0, 1); }
    spush(&R, 0, 1); spush(&R, 1, 7); spush(&R, 0, 1); spush(&R, 1, 5); int wN = R.n;
    if (rbss) { spush(&L, 1, 3); spush(&L, 0, 2); spush(&L, 1, m); spush(&R, 1, 1); } else { spush(&R, 0, 2); }
    resetflags();
    int code = setjmp(JB);
    if (code) { sprintf(out, "X(%s)", XWHY); return 4; }
    for (int it = 0; it < 100000; it++) {
        if (it > 0 && R.n <= wN) { int k = sprintf(out, "W@%d Frho=%lld top:", it, ic + 1 < L.n ? L.l[ic + 1] : -1); for (int i = ic + 1; i < L.n && k < 200; i++) k += sprintf(out + k, " %c%lld", L.b[i] ? 'a' : '.', L.l[i]); return 3; }
        if (L.n - 1 < ic || L.b[ic] != 1) { sprintf(out, "consumed@%d", it); return 0; }
        if (L.l[ic] < c0) { sprintf(out, (L.l[ic] == c0 - 4 && ic + 1 < L.n && L.b[ic + 1] == 0) ? "READ@%d" : "consumed@%d", it); return L.l[ic] == c0 - 4 ? 2 : 0; }
        if (L.l[ic] > c0) { sprintf(out, "merged@%d F'=%lld", it, ic + 1 < L.n ? L.l[ic + 1] : -1); return 1; }
        if (L.n - 1 == ic) { sprintf(out, "exposed@%d", it); return 0; }
        if (verbose) { printf("   L:"); for (int d = L.n - 1 - 0; d >= 0 && d >= L.n - 10; d--) ; for (int i = (L.n > 10 ? L.n - 10 : 0); i < L.n; i++) printf(" %c%lld", L.b[i] ? 'a' : '.', L.l[i]); printf(" | R:"); for (int d = 0; d < R.n && d < 10; d++) printf(" %c%lld", sbit(&R, d) ? 'a' : '.', slen(&R, d)); printf("\n"); }
        step();
    }
    sprintf(out, "long"); return 5;
}

/* ===== agEW mode S (var 2: right after a CUT on the frame F over rho, R = (1110)^(s+1) W; var 3: right after an RB3SS there,
 * R = (1110)^s 111 0 0 1^(m+2) 0 W).  After an extension.  L = 1^1000 0^3 1^rho 0^F, R = (1110)^(s+1) W  (variant 0, the D1EP output)
 * or R = 0 1^(m+2) 0 W (variant 1, the RB4 output), W = enc(random digit list) then blank.  Pure rules until rho is
 * consumed / merged / read, or X, or the event cap.                                                               */
static int smain(int argc, char **argv) {
    ll rho = atoll(argv[2]), F = atoll(argv[3]); int var = atoi(argv[4]); ll ntr = atoll(argv[5]); rng = 0x1234567ULL ^ (ull)atoll(argv[6]);
    ull out[8] = {0}; const char *ON[8] = {"consumed", "merged", "read", "X1", "X2", "cap", "exposed", "err"};
    for (ll t = 0; t < ntr; t++) {
        L.n = 0; R.n = 0; dep = 0; nopen = 1; PURE = 1; HYB = 0; FLAGS = 3; CLIPON = 0;
        spush(&L, 1, 1000); spush(&L, 0, 3); spush(&L, 1, rho); int ic = L.n - 1; spush(&L, 0, F);
        int nd = 1 + (int)(rnd() % 12); static dig wd[64]; en = 0;
        for (int i = 0; i < nd; i++) { if (rnd() % 4) { wd[i].t = 3; wd[i].s = (int)(rnd() & 3); } else { wd[i].t = 1; wd[i].p = 4 + 3 * (ll)(rnd() % 6); wd[i].s = (int)(rnd() & 1); } }
        int v = 0; for (int i = 0; i < nd; i++) { edig(&wd[i], v); v = borrows(&wd[i]); }
        for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
        ll sb = (ll)(rnd() % 4), mm = (ll)(rnd() % 6);
        if (var == 0 || var == 2) pushblocks(&R, sb + 1);
        else if (var == 1) { spush(&R, 0, 1); spush(&R, 1, mm + 2); spush(&R, 0, 1); }
        else { spush(&R, 0, 1); spush(&R, 1, mm + 2); spush(&R, 0, 2); spush(&R, 1, 3); pushblocks(&R, sb); }
        if (var >= 2) { spop(&L, 0, 2); }   /* var 2 / 3: the configuration right after a CUT / RB3SS whose chain stopped at the frame F over rho */
        resetflags();
        int code = setjmp(JB); int res = 5;
        if (code) { res = (code == 7) ? (strstr(XWHY, "L ending in 1") ? 4 : 3) : 7; }
        else for (int it = 0; it < 2000000; it++) {
            if (L.n - 1 < ic || L.b[ic] != 1) { res = 0; break; }
            if (L.l[ic] < rho) { res = (L.l[ic] == rho - 4) ? 2 : 0; break; }
            if (L.l[ic] > rho) { res = 1; break; }
            if (L.n - 1 == ic) { res = 6; break; }
            step();
        }
        out[res]++;
        if ((res == 3 || res == 4 || res == 2) && out[res] <= 3) { printf("S rho=%lld F=%lld var=%d t=%lld res=%s why=%s sb=%lld m=%lld word:", rho, F, var, t, ON[res], XWHY, sb, mm); for (int i = 0; i < nd; i++) { if (wd[i].t == 3) printf(" 3.%d", wd[i].s); else printf(" D%lld.%d", wd[i].p, wd[i].s); } printf("\n"); if (res != 2) bprint(30); fflush(stdout); }
    }
    printf("SSUM rho=%lld F=%lld var=%d:", rho, F, var); for (int i = 0; i < 8; i++) printf(" %s=%llu", ON[i], out[i]); printf("\n");
    return 0;
}

/* ===== agEW mode E: exact run from a given configuration.  ew E "<L runs bottom..top>" "<R runs left..right>" NEV
 * runs: a<k> = 1^k, .<k> = 0^k.  Pure rules; every event is printed (top 12 runs of L, first 12 of R).       */
static void parseruns(stk *st, const char *p, int rev) { int bb[4096]; ll kk[4096]; int n = 0;
    while (*p) { while (*p == ' ') p++; if (!*p) break; bb[n] = (*p == 'a'); p++; kk[n] = strtoll(p, (char **)&p, 10); n++; }
    if (!rev) for (int i = 0; i < n; i++) spush(st, bb[i], kk[i]); else for (int i = n - 1; i >= 0; i--) spush(st, bb[i], kk[i]); }
static int emain(int argc, char **argv) {
    L.n = 0; R.n = 0; dep = 0; nopen = 1; PURE = 1; HYB = 0; FLAGS = 3; CLIPON = 0;
    parseruns(&L, argv[2], 0); parseruns(&R, argv[3], 1); resetflags();
    ll nevmax = atoll(argv[4]);
    int code = setjmp(JB);
    if (code) { printf("STOP code=%d %s\n", code, XWHY); bprint(1); return 0; }
    for (ll it = 0; it < nevmax; it++) { step(); bprint(1); }
    printf("CAP\n"); return 0;
}

/* ===== agEW mode Z: exhaustive version of mode S var 2/3 (right after a chain stop at the frame 0^F over rho):
 * every word of <= WL digits over {D3.0..3, D_p.0/1 for p = 4..19}, s = 0..SM blocks, CUT and RB3SS with m = 0..MM. */
static int zone(ll rho, ll F, int var, ll sb, ll mm, dig *wd, int nd) {
    L.n = 0; R.n = 0; dep = 0; nopen = 1; PURE = 1; HYB = 0; FLAGS = 3; CLIPON = 0;
    spush(&L, 1, rho); int ic = L.n - 1; spush(&L, 0, F - 2);
    en = 0; int v = 0; for (int i = 0; i < nd; i++) { edig(&wd[i], v); v = borrows(&wd[i]); }
    for (int i = en - 1; i >= 0; i--) spush(&R, eb[i], el[i]);
    if (var == 2) pushblocks(&R, sb + 1); else { spush(&R, 0, 1); spush(&R, 1, mm + 2); spush(&R, 0, 2); spush(&R, 1, 3); pushblocks(&R, sb); }
    resetflags();
    int code = setjmp(JB);
    if (code) return (code == 7) ? (strstr(XWHY, "L ending in 1") ? 4 : 3) : 7;
    for (int it = 0; it < 200000; it++) {
        if (L.n - 1 < ic || L.b[ic] != 1) return 0;
        if (L.l[ic] < rho) return (L.l[ic] == rho - 4) ? 2 : 0;
        if (L.l[ic] > rho) return 1;
        if (L.n - 1 == ic) return 6;
        step();
    }
    return 5;
}
static int zmain(int argc, char **argv) {
    ll F = atoll(argv[2]); int WL = atoi(argv[3]), SM = atoi(argv[4]), MM = atoi(argv[5]);
    dig al[16]; int na = 0; for (int q = 0; q < 4; q++) { al[na].t = 3; al[na].s = q; na++; }
    for (ll p = 4; p <= 19; p += 3) for (int q = 0; q < 2; q++) { al[na].t = 1; al[na].p = p; al[na].s = q; na++; }
    ull out[8] = {0}; const char *ON[8] = {"consumed", "merged", "read", "X1", "X2", "cap", "exposed", "err"}; int shown = 0;
    for (ll rho = 1; rho <= 2; rho++) for (int nd = 1; nd <= WL; nd++) {
        ll tot = 1; for (int i = 0; i < nd; i++) tot *= na;
        for (ll code = 0; code < tot; code++) { dig wd[8]; ll c = code; for (int i = 0; i < nd; i++) { wd[i] = al[c % na]; c /= na; }
            for (int var = 2; var <= 3; var++) for (ll sb = 0; sb <= SM; sb++) for (ll mm = 0; mm <= (var == 3 ? MM : 0); mm++) {
                int r = zone(rho, F, var, sb, mm, wd, nd); out[r]++;
                if ((r == 3 || r == 4 || r == 7) && shown++ < 12) { printf("Z F=%lld rho=%lld var=%d s=%lld m=%lld res=%s (%s) word:", F, rho, var, sb, mm, ON[r], XWHY); for (int i = 0; i < nd; i++) { if (wd[i].t == 3) printf(" 3.%d", wd[i].s); else printf(" D%lld.%d", wd[i].p, wd[i].s); } printf("\n"); }
            } } }
    printf("ZSUM F=%lld WL=%d SM=%d MM=%d:", F, WL, SM, MM); for (int i = 0; i < 8; i++) printf(" %s=%llu", ON[i], out[i]); printf("\n"); fflush(stdout);
    return 0;
}
static int cutmain(int argc, char **argv) {
    ll Fmax = atoll(argv[2]), smax = atoll(argv[3]), mmax = atoll(argv[4]);
    ll cs[] = {1, 2, 4, 5, 8, 11, 302, 303, 304};
    ull tot[6] = {0};
    for (int rb = 0; rb < 2; rb++) for (ll F = 2; F <= Fmax; F++) for (ll s = 0; s <= smax; s++) for (ll m = 0; m <= (rb ? mmax : 0); m++)
    for (int ci = 0; ci < 9; ci++) {
        char out[256]; int r = cutcheck(F, s, rb, m, cs[ci], out, 0); tot[r]++;
        if (r >= 2 && r != 3) printf("CC %s F=%lld s=%lld m=%lld c=%lld -> %s\n", rb ? "RBSS" : "CUT", F, s, m, cs[ci], out);
        if (r == 3 && getenv("EWCW")) printf("CC %s F=%lld s=%lld m=%lld c=%lld -> %s\n", rb ? "RBSS" : "CUT", F, s, m, cs[ci], out);
    }
    printf("CCSUM consumed=%llu merged=%llu read=%llu W=%llu X=%llu long=%llu\n", tot[0], tot[1], tot[2], tot[3], tot[4], tot[5]);
    return 0;
}
int main(int argc, char **argv) {
    if (argc >= 6 && argv[1][0] == 'Z') { sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR); return zmain(argc, argv); }
    if (argc >= 5 && argv[1][0] == 'E') { sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR); return emain(argc, argv); }
    if (argc >= 7 && argv[1][0] == 'S') { sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR); return smain(argc, argv); }
    if (argc >= 5 && argv[1][0] == 'C') { sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR); return cutmain(argc, argv); }
    if (argc >= 8 && argv[1][0] == 'V') { sinit(&L); sinit(&R); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR); char out[256]; int r = cutcheck(atoll(argv[2]), atoll(argv[3]), atoi(argv[4]), atoll(argv[5]), atoll(argv[6]), out, 1); printf("%d %s\n", r, out); return 0; }

    if (argc < 8) { fprintf(stderr, "usage: agEP_track A|B START MODE LO HI NRUN EVCAP\n"); return 1; }
    int B = argv[1][0] == 'B'; ll start = atoll(argv[2]); char pm = argv[3][0]; ll lo = atoll(argv[4]), hi = atoll(argv[5]);
    ll nrun = atoll(argv[6]); ull cap = strtoull(argv[7], 0, 10);
    signal(SIGTERM, onsig); signal(SIGALRM, onsig); if (getenv("EPALARM")) alarm(atoi(getenv("EPALARM")));
    CLIPC = getenv("EWCLIPC") ? atoi(getenv("EWCLIPC")) : 0; CLIP = getenv("EWCLIP") ? atoi(getenv("EWCLIP")) : 0; CLIPP = getenv("EWCLIPP") ? atoi(getenv("EWCLIPP")) : 100; CLIPR = getenv("EWCLIPR") ? atoi(getenv("EWCLIPR")) : 1;
    EZTR = getenv("EZTR") ? atoll(getenv("EZTR")) : -1;
    EZOUT = getenv("EZOUT") ? atoi(getenv("EZOUT")) : 0;
    EZZ0 = getenv("EZZ0") ? atoi(getenv("EZZ0")) : 0;
    EZPR = getenv("EZPR") ? atoi(getenv("EZPR")) : 0;
    FLAGS = 3; MODE = 9; EWPRINT = getenv("EWPRINT") ? atoi(getenv("EWPRINT")) : 0; VERB = getenv("EPVERB") ? atoi(getenv("EPVERB")) : 0; NHIST = getenv("EPHIST") ? atoi(getenv("EPHIST")) : 0; F3PR = getenv("ERF3")?atoi(getenv("ERF3")):0; F3H = getenv("ERF3H")?atoi(getenv("ERF3H")):60;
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
        } else if (pm == 'a') {
            /* adversarial: prefix (0..3 digits, D_p with big p w.p. 1/2) + V (r D3 digits, all 3.3 w.p. 1/2) + last */
            static int PJ = -1, RM, NM; if (PJ < 0) { PJ = getenv("EWPJ") ? atoi(getenv("EWPJ")) : 20; RM = getenv("EWR") ? atoi(getenv("EWR")) : 6; NM = getenv("EWN") ? atoi(getenv("EWN")) : 1; }
            dig last = W0[nW0 - 1]; int m = 0; int P = (int)(rnd() % 4);
            for (int i = 0; i < P; i++) { if (rnd() & 1) { Wt[m].t = 1; Wt[m].p = 4 + 3 * (ll)(rnd() % (ull)PJ); Wt[m].s = (int)(rnd() & 1); } else { Wt[m].t = 3; Wt[m].s = (int)(rnd() & 3); } m++; }
            int r = 1 + (int)(rnd() % (ull)RM); int full = rnd() & 1;
            for (int i = 0; i < r; i++) { Wt[m].t = 3; Wt[m].s = full ? 3 : (int)(rnd() & 3); m++; }
            Wt[m++] = last; nWt = m;
            n1 = n0 + 3 * (ll)(rnd() % (ull)NM);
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
        root = start; nev = 0; evcap = cap; nD1 = nCUT = nEXT = nbadf = nbadc = ndirty = 0; ndRA = 0; nRAx = 0; trialmaxopen = 0; nD1in = 0; nopen = 0; dw = 0; XWHY[0] = 0; dep = 0; TRIAL = t;
        resetflags(); CLIPON = 1;
        int code = setjmp(JB);
        if (code == 0) {
            int r = go(tgt);
            printf("T %lld n'=%lld RES=%s root=%lld D1=%llu CUT=%llu EXT=%llu dirty=%llu\n", t, n1, r ? "CAP" : "OK", root, nD1, nCUT, nEXT, ndirty);
        } else { printf("T %lld n'=%lld RES=%s root=%lld why=%s indirty=%d\n", t, n1, code == 7 ? "X" : "ERR", root, XWHY, dep);
            if (code == 7) { printf("XHIST trial=%lld\n", t); bprint(getenv("EWXH") ? atoi(getenv("EWXH")) : 60); if (dep) dend(F_X); else { char key[64]; snprintf(key, 64, "X-OUTSIDE-EPISODE"); kadd(key); } }
            else if (dep) dend(0); }
        if (code == 0 && dep) dend(0);
        fflush(stdout);
        if (STOP) break;
    }
    printf("EZXPRE %llu\n", nXPRE);
    printf("EZSUM anomalousReads=%llu unexplained=%llu face4reads=%llu shortRhoExt=%llu shortRhoExt>=2=%llu maxShortExt=%d Q1(0 1 0^>=3)=%llu Q2(0 11 0^>=3)=%llu\n", nAnomRd, nUnexpl, nF4rd, nShortExt, nShortExt2, maxShortExt, nQ1, nQ2);
    printf("EWCLIP clipped=%llu\n", nclip); printf("EWCHAIN"); for (int i = 0; i < 16; i++) printf(" %d:%llu", i, chainhist[i]); printf("\n");
    printf("EWSUM dirty-episodes=%llu withX=%llu HstarEvents=%llu HstarViol=%llu faces0=%llu faces1=%llu faces2=%llu face4=%llu face4onShort=%llu\n", ndep, ndepX, hsev, hsviol, nface[0], nface[1], nface[2], nface4, nf4short);
    for (ull h = 0; h < CK; h++) if (kkey[h]) printf("EWK n=%llu root0=%lld trial0=%lld %s\n", kcnt[h], kroot[h], kt[h], kkey[h]);
    printf("SUM episodes=%llu RA/RB-in-episode=%llu RA/RB-reading-a-violation=%llu maxeplen=%llu\n", nepis, nrarb_in, nrarb_read, maxeplen);
    for (int i = 0; i < 12; i++) printf("RULE %s n=%llu created=%llu\n", RNM[i], rulecnt[i], creat[i]);
    for (ull h = 0; h < CT; h++) if (ckey[h]) printf("CEN n=%llu %s\n", ccnt[h], ckey[h]);
    for (ull h = 0; h < ET; h++) if (ekey[h]) printf("EPK n=%llu root0=%lld %s\n", ecnt[h], eroot[h], ekey[h]);
    return 0;
}
