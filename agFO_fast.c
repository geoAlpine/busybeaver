/* agFO_fast.c (agent FO, 2026-12-31 / 2027-01-01): the same rewriting system M as agEJ_rules.c, about 20x faster.
 *
 * GENERATED from agEJ_rules.c (unchanged rules, unchanged order of rule applications) plus three changes in how the
 * right stack R is stored and how the A-odometer (SKIP, FRAMERUN probes) is evaluated:
 *   1. offset bignum (on_*): the odometer value N lives in one word array with a moving bit offset, so a D3 step
 *      (N -> floor((N+s)/4)) is a shift of the offset, not a copy.
 *   2. digit deque: R = HEAD (run stack, as in agEJ) ++ enc(DQ) ++ TL (run stack).  DQ holds the long middle part of
 *      the digit list packed (2 bits per digit, a bitmap for D_p digits and their p).  Packing happens at I events
 *      when the HEAD is long; a packed digit is moved back into HEAD (mat1) whenever a rule needs its cells.
 *      VZ: when the first packed digit starts with a 0 cell that cell is shared with HEAD's bottom 0-run.
 *   3. chunked odometer: up to 31 D3 digits are advanced by one 2t-bit addition while the carry stays alive.
 * It reads and writes exactly the tape agEJ would.  CHECK: MODE 4 prints a hash of the full tape (L and R as runs)
 * after EVERY rule event; agFO_ref.c is agEJ_rules.c with the same MODE 4.  The two streams are compared by md5sum.
 * Extra modes: MODE 6 = V lines (prefix | nu | val(V) in hex | W runs) at every root return, plus R/P lines;
 * MODE 7 = MODE 6 with V lines only around root calls that have an episode (and every 100th root).
 * Per-event checks (all modes): FOCHK line at the end = faces of D1/RB3C4S/RB4 not = 0 mod 3 or < 6, CUT/RB3SS
 * frames not = 0 mod 3, RA (EXT/CUT/D1) inside an open D1..RB3SS window, root calls with two RA.
 * Checkpoints: env CKOUT=file CKEVERY=k saves the full tape every k roots; CKIN=file resumes from it.
 * Build: gcc -O2 -o _build/agFO_fast agFO_fast.c        (MAXD = 2^20 packed digits, NL = 4096 bignum words)
 */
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
static stk *RS = &R;   /* agFO: the stack the digit reader works on */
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
static ll crem(const cur *c) { ll x = slen(RS, c->d); return x >= INF ? INF : x - c->u; }
static void cnorm(cur *c) { while (c->d < RS->n && c->u >= slen(RS, c->d)) { c->d++; c->u = 0; } }
static int cbit(const cur *c) { return sbit(RS, c->d); }
/* read one digit; 1 on success.  Grammar (AGDU DU-2): D3.0 1110, D3.1 1010, D3.2 11110.tl, D3.3 10110.tl,
 * D_p.1 1^(p+2) 0, D_p.0 1 0 1^p 0 (p = 1 mod 3, p >= 4).  The digit's final 0 may be the blank.                      */
static int rdig(cur *c, int *virt, dig *g) {
    cnorm(c);
    ll a = *virt;
    if (c->d < RS->n && cbit(c) == 1) { a += crem(c); c->d++; c->u = 0; }
    if (a == 0) return 0;
    int atend = (c->d >= RS->n);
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
    if (c->d >= RS->n || cbit(c) != 1) return 0;
    ll a2 = crem(c); c->d++; c->u = 0;
    if (a2 == 1) { g->t = 3; g->s = 1; *virt = 0; }
    else if (a2 == 2) { g->t = 3; g->s = 3; *virt = 1; }
    else if (a2 >= 4 && a2 % 3 == 1) { g->t = 1; g->p = a2; g->s = 0; *virt = 0; }
    else return 0;
    if (c->d < RS->n) c->u++;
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
/* ---------- agFO: the same odometer with an offset big integer (no per-digit big-integer shift) ----------
 * N is held as OA >> OFF (OFF a bit offset); the bits of OA below OFF are ignored.  A D3 step "N += s; s' = N & 3;
 * N >>= 2" becomes "add s at bit OFF; read 2 bits; OFF += 2" and a D_p step's ">> 1, << (j-1)" becomes OFF += 1, then
 * clear the j-1 bits below OFF and OFF -= j-1.  Every comparison of the reference odo() is computed on the same value,
 * so odo_fast() makes the same decisions and the same tape as odo_ref() (CHECK mode compares them at every call).  */
#define OBASEW 1024
#define ONW (NL + 2 * OBASEW + 8)
static ull OA[ONW]; static ll OFF; static ll OHI; static ll ODIRTY = ONW - 1;
static void on_load(void) {
    memset(OA, 0, 8 * (size_t)(ODIRTY + 2 < ONW ? ODIRTY + 2 : ONW));
    for (int i = 0; i < N.n; i++) OA[OBASEW + i] = N.w[i];
    OFF = (ll)OBASEW * 64; OHI = OBASEW + (N.n ? N.n - 1 : 0); ODIRTY = OHI + 1;
}
static inline void on_lower(void) { ll w = OFF >> 6; while (OHI > w && OA[OHI] == 0) OHI--; }
static inline int on_zero(void) { ll w = OFF >> 6; int b = (int)(OFF & 63); on_lower(); if (OHI < w) return 1; if (OHI > w) return 0; return (OA[w] >> b) == 0; }
static inline ull on_lo(void) { ll w = OFF >> 6; int b = (int)(OFF & 63); return b ? (OA[w] >> b) | (OA[w + 1] << (64 - b)) : OA[w]; }
static inline int on_above64(void) { ll w = OFF >> 6; int b = (int)(OFF & 63); on_lower(); if (b == 0) return OHI > w; return OHI > w + 1 || (OHI == w + 1 && (OA[w + 1] >> b) != 0); }
static inline int on_ge(ull k) { return on_above64() || on_lo() >= k; }
static inline void on_add(ull s) {
    if (!s) return;
    ll w = OFF >> 6; int b = (int)(OFF & 63);
    unsigned __int128 t = ((unsigned __int128)s) << b; ull lo = (ull)t, x = (ull)(t >> 64);
    ll i = w; ull o = OA[i]; OA[i] += lo; x += (OA[i] < o); i++;
    while (x) { if (i >= ONW - 1) { printf("ON OVF\n"); exit(4); } o = OA[i]; OA[i] += x; x = (OA[i] < o); i++; }
    if (i - 1 > OHI) OHI = i - 1; if (OHI + 1 > ODIRTY) ODIRTY = OHI + 1;
}
static inline void on_shl(ll k) {           /* value <<= k: clear bits [OFF-k, OFF), OFF -= k */
    if (k <= 0) return;
    if (OFF - k < 64) { printf("ON UNDERFLOW\n"); exit(4); }
    ll a = OFF - k, z = OFF;
    while (a < z) { ll w = a >> 6; int b = (int)(a & 63); ll e = (w + 1) * 64 < z ? (w + 1) * 64 : z; int nb = (int)(e - a);
        ull m = (nb == 64) ? ~0ULL : (((1ULL << nb) - 1) << b); OA[w] &= ~m; a = e; }
    OFF -= k;
}
static inline int on_bits(void) { if (on_zero()) return 0; return (int)(OHI * 64 + 64 - __builtin_clzll(OA[OHI]) - OFF); }
/* ======================= agFO: the deep part of R as a digit deque =======================
 * R (the tape right of the marker) is stored as   HEAD ++ enc(DQ, vin) ++ TL :
 *   HEAD  the run-length stack R of agEJ (top = the cell next to the marker), always >= KH runs while DQ is non-empty;
 *   DQ    a list of whole digits (D3.s / D_p.s) in tape order; vin = 1 iff DQ[0]'s first cell is borrowed by the last
 *         digit of HEAD; the cells of DQ are exactly enc(DQ[0], vin) enc(DQ[1], b(DQ[0])) ...  (b = borrows);
 *   TL    the run-length stack of the cells after DQ's last digit (its final 0 included in enc; TL keeps the rest).
 * Invariants (fixR): HEAD's bottom run is a 0-run and enc(DQ[0], vin) begins with a 1, so the run boundaries of HEAD
 * are those of the whole tape; if DQ is empty, TL is empty.  The tape is NEVER changed by moving cells between the
 * three parts (mat1 = move DQ[0] into HEAD; pack = move whole parsed digits of HEAD into DQ).  Rules act on HEAD only.
 * The odometer walks HEAD by agEJ's run reader, DQ digit by digit (no run parsing, no re-encoding), TL by the reader.*/
#define KH 8
#define PACKH 32
static ll dqlo, dqn; static int vin; static stk Tl;
static int *Rbase_b; static ll *Rbase_l; static ll RHR;
static ull nmat, npack, npackd;
/* packed storage of DQ: digit at absolute index a has its state in bits 2a, 2a+1 of DS; DM bit a = 1 iff it is a D_p
 * (then DP[a] = p).  CS: scratch states of a walk (bit 2i = DQ digit i), copied into DS only on commit. */
static ull *DS, *DM, *CS; static ll *DP;
static inline int dq_s(ll a) { return (int)((DS[a >> 5] >> (2 * (a & 31))) & 3); }
static inline int dq_isp(ll a) { return (int)((DM[a >> 6] >> (a & 63)) & 1); }
static inline dig dq_get(ll a) { dig g; g.s = dq_s(a); if (dq_isp(a)) { g.t = 1; g.p = DP[a]; } else { g.t = 3; g.p = 0; } return g; }
static inline void bits_set(ull *A, ll a, int st) { ll w = a >> 5; int b = (int)(2 * (a & 31)); A[w] = (A[w] & ~(3ULL << b)) | ((ull)st << b); }
static inline void dq_set(ll a, dig g) {
    bits_set(DS, a, g.s);
    if (g.t == 1) { DM[a >> 6] |= 1ULL << (a & 63); DP[a] = g.p; } else DM[a >> 6] &= ~(1ULL << (a & 63));
}
static inline ull win_rd(const ull *A, ll a, int t) {      /* 2t bits (t <= 31) from digit index a */
    ll bit = 2 * a; ll w = bit >> 6; int b = (int)(bit & 63);
    ull x = b ? (A[w] >> b) | (A[w + 1] << (64 - b)) : A[w];
    return t >= 32 ? x : x & ((1ULL << (2 * t)) - 1);
}
static inline void win_wr(ull *A, ll a, int t, ull v) {
    for (int k = 0; k < t; ) {                       /* word-wise masked write */
        ll bit = 2 * (a + k); ll w = bit >> 6; int b = (int)(bit & 63);
        int room = (64 - b) / 2; int c = t - k < room ? t - k : room;
        ull m = (c >= 32) ? ~0ULL : (((1ULL << (2 * c)) - 1) << b);
        A[w] = (A[w] & ~m) | (((v >> (2 * k)) << b) & m);
        k += c;
    }
}
static inline int dq_d3run(ll a, ll lim) {          /* number of consecutive D3 digits from a, at most lim (<= 31) */
    ll w = a >> 6; int b = (int)(a & 63);
    ull x = DM[w] >> b; if (b) x |= DM[w + 1] << (64 - b);
    int r = x ? __builtin_ctzll(x) : 64;
    return r < lim ? r : (int)lim;
}
static int startsZero(const dig *g, int v) { return v && ((g->t == 3 && (g->s == 1 || g->s == 3)) || (g->t == 1 && g->s == 0)); }
static void Rrebase(void) {
    int *nb = Rbase_b + RHR; ll *nl = Rbase_l + RHR;
    memmove(nb, R.b, sizeof(int) * R.n); memmove(nl, R.l, sizeof(ll) * R.n); R.b = nb; R.l = nl;
}
static void hprep(int b, ll k) {                 /* add a run at the BOTTOM of HEAD (the far end), merging */
    if (k <= 0) return;
    if (R.n && R.b[0] == b) { R.l[0] += k; return; }
    if (R.b - Rbase_b < 2) Rrebase();
    R.b--; R.l--; R.b[0] = b; R.l[0] = k; R.n++;
}
static void hdropbottom(int cnt) { R.b += cnt; R.l += cnt; R.n -= cnt; if (R.b - Rbase_b > 2 * RHR) Rrebase(); }
static int encd(const dig *g, int virtin, int *cb, ll *cl) {   /* edig into local arrays */
    int k = 0;
    if (g->t == 3) {
        if (g->s == 0) { cb[0] = 1; cl[0] = 3; cb[1] = 0; cl[1] = 1; k = 2; }
        else if (g->s == 1) { cb[0] = 1; cl[0] = 1; cb[1] = 0; cl[1] = 1; cb[2] = 1; cl[2] = 1; cb[3] = 0; cl[3] = 1; k = 4; }
        else if (g->s == 2) { cb[0] = 1; cl[0] = 4; cb[1] = 0; cl[1] = 1; k = 2; }
        else { cb[0] = 1; cl[0] = 1; cb[1] = 0; cl[1] = 1; cb[2] = 1; cl[2] = 2; cb[3] = 0; cl[3] = 1; k = 4; }
    } else if (g->s == 1) { cb[0] = 1; cl[0] = g->p + 2; cb[1] = 0; cl[1] = 1; k = 2; }
    else { cb[0] = 1; cl[0] = 1; cb[1] = 0; cl[1] = 1; cb[2] = 1; cl[2] = g->p; cb[3] = 0; cl[3] = 1; k = 4; }
    if (virtin) cl[0]--;
    return k;
}
static void dqrebase(void) {
    ll nlo = MAXD / 2; if (nlo == dqlo) return;
    static dig tmp[MAXD]; for (ll i = 0; i < dqn; i++) tmp[i] = dq_get(dqlo + i);
    for (ll i = 0; i < dqn; i++) dq_set(nlo + i, tmp[i]); dqlo = nlo;
}
static int startsZero_a(ll a, int v) { dig g = dq_get(a); return startsZero(&g, v); }
/* VZ: DQ[0]'s encoding begins with its 0 cell (vin = 1 and D3.1 / D3.3 / D_p.0).  That cell then lies in HEAD's bottom
 * 0-run (it is the same tape run as the previous digit's final 0), and DQ's cells start after it. */
static inline int VZ(void) { return dqn > 0 && startsZero_a(dqlo, vin); }
static inline int atbnd(cur cn) {               /* cursor (normalised) is exactly at DQ[0]'s first cell */
    if (dqn == 0) return 0;
    if (VZ()) return R.n >= 1 && R.b[0] == 0 && cn.d == R.n - 1 && cn.u == R.l[0] - 1;
    return cn.d == R.n && cn.u == 0;
}
static void mat1(void) {                        /* move DQ[0] into HEAD */
    int cb[4]; ll cl[4];
    dig g = dq_get(dqlo); int vz = startsZero(&g, vin); dqlo++; dqn--; nmat++;
    int k = encd(&g, vin, cb, cl);
    for (int i = 0; i < k; i++) hprep(cb[i], cl[i] - ((vz && i == 1) ? 1 : 0));
    vin = borrows(&g);
    if (VZ()) hprep(0, 1);
}
static void fixR(void) {
    for (;;) {
        if (dqn == 0) {
            if (Tl.n) { for (int d = 0; d < Tl.n; d++) hprep(Tl.b[Tl.n - 1 - d], Tl.l[Tl.n - 1 - d]); Tl.n = 0; }
            if (R.n && R.b[0] == 0) hdropbottom(1);      /* trailing zeros are blank */
            vin = 0;
            return;
        }
        if (R.n >= KH && R.b[0] == 0) return;
        mat1();
    }
}
/* rdig with a flag: rbey = 1 if the reader looked at or past the bottom of the current stack */
static int rbey;
static int rdigx(cur *c, int *virt, dig *g) {
    rbey = 0;
    cnorm(c);
    if (!(c->d < RS->n)) rbey = 1;
    ll a = *virt;
    if (c->d < RS->n && cbit(c) == 1) { a += crem(c); c->d++; c->u = 0; }
    if (a == 0) return 0;
    int atend = (c->d >= RS->n); if (atend) rbey = 1;
    if (a >= 2) {
        if (a == 3) { g->t = 3; g->s = 0; *virt = 0; }
        else if (a == 4) { g->t = 3; g->s = 2; *virt = 1; }
        else if (a % 3 == 0) { g->t = 1; g->p = a - 2; g->s = 1; *virt = 0; }
        else return 0;
        if (!atend) c->u++;
        return 1;
    }
    if (atend || crem(c) != 1) return 0;
    c->d++; c->u = 0;
    if (c->d >= RS->n) { rbey = 1; return 0; }
    if (cbit(c) != 1) return 0;
    ll a2 = crem(c); c->d++; c->u = 0;
    if (a2 == 1) { g->t = 3; g->s = 1; *virt = 0; }
    else if (a2 == 2) { g->t = 3; g->s = 3; *virt = 1; }
    else if (a2 >= 4 && a2 % 3 == 1) { g->t = 1; g->p = a2; g->s = 0; *virt = 0; }
    else return 0;
    if (c->d < RS->n) c->u++; else rbey = 1;
    return 1;
}
/* pack: at an I event R = 0 1^k 0 Y, parse Y on HEAD; whole digits from depth >= KH runs on are moved into DQ. */
static cur pst[MAXD]; static int pvb[MAXD]; static dig pg[MAXD];
static void pack(int virt0) {
    RS = &R;
    cur c = { 2, 1 }; int virt = virt0, nd = 0, inphase = 0; cur clast = c;
    for (;;) {
        cur cn = c; cnorm(&cn);
        if (atbnd(cn)) { inphase = (virt == vin); break; }
        if (nd >= MAXD - 2) return;
        cur c0 = cn; int v0 = virt; dig g;
        if (!rdigx(&c, &virt, &g)) break;
        if (rbey && dqn > 0) return;                  /* out of phase with DQ: leave as is */
        pst[nd] = c0; pvb[nd] = v0; pg[nd] = g; nd++; clast = c;
    }
    if (dqn > 0 && !inphase) return;
    int a = -1;
    int keep = 0;
    for (int i = 0; i < nd; i++) {
        if (pst[i].d < KH) continue;
        if (!startsZero(&pg[i], pvb[i])) { if (pst[i].u == 0) { a = i; keep = pst[i].d; break; } }
        else if (pst[i].d < R.n && sbit(&R, pst[i].d) == 0 && slen(&R, pst[i].d) - pst[i].u == 1) { a = i; keep = pst[i].d + 1; break; }
    }
    if (a < 0) return;
    int cnt = nd - a; if (cnt < 4) return;
    if (dqn > 0) {
        if (dqlo < cnt + 16) { dqrebase(); if (dqlo < cnt + 16) return; }
        for (int i = nd - 1; i >= a; i--) { dqlo--; dq_set(dqlo, pg[i]); } dqn += cnt;
        vin = pvb[a];
        hdropbottom(R.n - keep);
    } else {
        /* the rest X after the last digit becomes TL */
        cur ce = clast;        /* cursor after the last parsed digit (not normalised) */
        Tl.n = 0;
        for (int d = R.n - 1; d > ce.d; d--) spush(&Tl, sbit(&R, d), slen(&R, d));
        if (ce.d < R.n) { ll rem = slen(&R, ce.d) - ce.u; if (rem > 0) spush(&Tl, sbit(&R, ce.d), rem); }
        dqlo = MAXD / 2; for (int i = a; i < nd; i++) dq_set(dqlo + i - a, pg[i]); dqn = cnt;
        vin = pvb[a];
        hdropbottom(R.n - keep);
    }
    npack++; npackd += cnt;
    fixR();
}
/* the full tape R as one run-length stack (for printing, hashing, X) */
static stk FR;
static void buildFR(void) {
    static int tb[1 << 22]; static ll tl[1 << 22]; ll n = 0;
#define TPUT(bb, kk) do { ll _k = (kk); int _b = (bb); if (_k > 0) { if (n && tb[n - 1] == _b) tl[n - 1] += _k; else { tb[n] = _b; tl[n] = _k; n++; } } } while (0)
    for (int d = 0; d < R.n; d++) TPUT(sbit(&R, d), slen(&R, d));
    int v = vin; int cb[4]; ll cl[4];
    for (ll i = 0; i < dqn; i++) { dig g = dq_get(dqlo + i); int vz = (i == 0) && startsZero(&g, v); int k = encd(&g, v, cb, cl); for (int j = 0; j < k; j++) TPUT(cb[j], cl[j] - ((vz && j == 1) ? 1 : 0)); v = borrows(&g); }
    for (int d = 0; d < Tl.n; d++) TPUT(sbit(&Tl, d), slen(&Tl, d));
    while (n && tb[n - 1] == 0) n--;
    FR.n = 0; for (ll i = n - 1; i >= 0; i--) { FR.b[FR.n] = tb[i]; FR.l[FR.n] = tl[i]; FR.n++; }
#undef TPUT
}
/* ---------- the odometer on HEAD ++ DQ ++ TL (same decisions as agEJ's odo(); dry = 1: decide only) ---------- */
static dig ddT[MAXD]; static dig chg[MAXD];
static inline void stepdig(dig *g, int *need) {      /* agEJ's per-digit transition, on the offset big integer */
    { int b = on_bits(); if (b > maxbits) maxbits = b; }
    *need = 0;
    if (g->t == 3) {
        int s = g->s; ull k0 = (ull)(((1 - s) % 4 + 4) % 4 + 1);
        if (on_ge(k0)) *need = 1;
        on_add((ull)s); g->s = (int)(on_lo() & 3); OFF += 2;
    } else {
        int s = g->s; ll j = (g->p - 1) / 3;
        int ns = (int)((on_lo() + (ull)s) & 1);
        if (s == 0) on_add(1);
        OFF += 1; if (!on_zero()) on_shl(j - 1);
        g->s = ns;
    }
}
/* commit helper: pop the cells of stack S down to cursor c (agEJ's commit), push enc(list) with the v chain from v0,
 * then apply agEJ's final borrow fix against inv / endvirt.  */
static int commit_stack(stk *S, cur c, dig *list, int n, int v0, int inv_virt, int endvirt, int fix) {
    RS = S; cnorm(&c);
    int dpop = c.d; ll upop = c.u;
    for (int i = 0; i < dpop && S->n > 0; i++) S->n--;
    if (S->n > 0 && upop > 0) { S->l[S->n - 1] -= upop; if (S->l[S->n - 1] == 0) S->n--; }
    en = 0; int v = v0;
    for (int i = 0; i < n; i++) { edig(&list[i], v); v = borrows(&list[i]); }
    int inv = (endvirt == 1) ? 0 : inv_virt;
    if (fix && v != inv) {
        if (endvirt == 1 && v == 1) { RS = S; spop(S, 1, 1); }
        else if (v == 0 && inv == 1) eput(1, 1);
        else { printf("SKIP BORROW MISMATCH\n"); exit(5); }
    }
    /* HEAD with DQ below: a 0 pushed on an empty HEAD is not blank (agFO) */
    for (int i = en - 1; i >= 0; i--) {
        if (S == &R && S->n == 0 && (dqn > 0 || Tl.n > 0) && eb[i] == 0) { S->b[0] = 0; S->l[0] = el[i]; S->n = 1; }
        else spush(S, eb[i], el[i]);
    }
    RS = &R;
    return v;
}
static void cs_commit(ll cnt) { for (ll k = 0; k < cnt; k += 31) { int t = cnt - k < 31 ? (int)(cnt - k) : 31; win_wr(DS, dqlo + k, t, win_rd(CS, k, t)); } }
static int odo2(int virt, int dry) {
    on_load();
    RS = &R;
    cur c = { 2, 1 };
    int nd = 0, endvirt = -1, need = 0;
    /* ---- phase H: HEAD ---- */
    for (;;) {
        cur cn = c; cnorm(&cn);
        if (atbnd(cn)) { if (virt == vin) goto phaseD; mat1(); continue; }
        if (nd >= MAXD - 2) { nskipfail++; return 0; }
        dig g; cur c0 = c; int v0 = virt;
        int ok = rdigx(&c, &virt, &g);
        if (rbey && dqn > 0) { c = c0; virt = v0; mat1(); continue; }
        if (!ok) { nskipfail++; return 0; }
        stepdig(&g, &need);
        dd[nd++] = g;
        if (on_zero()) {
            if (need) {
                for (;;) {
                    cur cn2 = c; cnorm(&cn2);
                    if (atbnd(cn2)) {
                        if (virt == vin) {           /* the lookahead digit is DQ[0]: it moves into HEAD unchanged */
                            if (dry) return 1;
                            dig g2 = dq_get(dqlo); dqlo++; dqn--; dd[nd++] = g2; int vafter = borrows(&g2);
                            { cur ch = { R.n, 0 }; commit_stack(&R, ch, dd, nd, 0, vafter, -1, 1); }
                            vin = vafter; if (VZ()) hprep(0, 1); fixR(); return 1;
                        }
                        mat1(); continue;
                    }
                    int v2 = virt; dig g2; cur c2 = c;
                    int ok2 = rdigx(&c2, &v2, &g2);
                    if (rbey && dqn > 0) { mat1(); continue; }
                    if (ok2) { c = c2; virt = v2; dd[nd++] = g2; }
                    else if (FLAGS & 1) {
                        cur c3 = c; cnorm(&c3);
                        if (virt) { nskipfail++; return 0; }
                        if (c3.d >= R.n) {
                            if (dqn > 0) { mat1(); continue; }
                            nskipfail++; return 0;
                        }
                        if (sbit(&R, c3.d) != 1) { nskipfail++; return 0; }
                        endvirt = 1;
                    } else { nskipfail++; return 0; }
                    break;
                }
            }
            if (dry) return 1;
            {   /* agEJ's commit on HEAD; if the walk ends exactly at DQ's front the final fix acts on that boundary */
                cur ce = c; cnorm(&ce);
                (void)ce; commit_stack(&R, c, dd, nd, 0, virt, endvirt, 1);   /* an eput(1) at DQ's front lands at HEAD's bottom; fixR merges */
            }
            fixR(); return 1;
        }
    }
phaseD:;
    /* ---- phase D: the digit deque ---- */
    {
        ll i = 0; int vlast_old = vin;
        for (; i < dqn; ) {
            if (i >= MAXD - 2) { nskipfail++; return 0; }
            /* agFO chunk: t <= 31 consecutive D3 digits whose carry-out is not 0 are one 2t-bit addition
             * (s_i' and the carry are those of the digit-by-digit walk: D3 is base 4).  The max of the size of N over
             * the chunk is at its first digit (N_out <= N_in for D3), so maxbits is unchanged by chunking. */
            int t = dq_d3run(dqlo + i, (dqn - i) < 31 ? (dqn - i) : 31); ull v = t ? win_rd(DS, dqlo + i, t) : 0;
            if (t >= 2) {
                int alive;
                { ll w = OFF >> 6; int b = (int)(OFF & 63); on_lower();
                  ll a2 = OFF + 2 * t; ll w2 = a2 >> 6; int b2 = (int)(a2 & 63);
                  int above = (OHI > w2) || (OHI == w2 && (OA[w2] >> b2) != 0);
                  if (above) alive = 1;
                  else { ull lo = b ? (OA[w] >> b) | (OA[w + 1] << (64 - b)) : OA[w]; ull mask = (1ULL << (2 * t)) - 1; alive = ((lo & mask) + v) >> (2 * t) != 0; } }
                if (alive) {
                    { int bb = on_bits(); if (bb > maxbits) maxbits = bb; }
                    vlast_old = (int)((v >> (2 * (t - 1))) & 3) >= 2;
                    { ll w = OFF >> 6; int b = (int)(OFF & 63);
                      unsigned __int128 tt = ((unsigned __int128)v) << b; ull lo = (ull)tt, x = (ull)(tt >> 64);
                      ll q = w; ull o = OA[q]; OA[q] += lo; ull cy = (OA[q] < o); q++;
                      o = OA[q]; OA[q] += x; ull cy2 = (OA[q] < o); OA[q] += cy; cy2 += (OA[q] < cy); q++;
                      while (cy2) { o = OA[q]; OA[q] += cy2; cy2 = (OA[q] < o); q++; }
                      if (q - 1 > OHI) OHI = q - 1; if (OHI + 1 > ODIRTY) ODIRTY = OHI + 1; }
                    { ull nv = on_lo(); win_wr(CS, i, t, nv & ((1ULL << (2 * t)) - 1)); }
                    OFF += 2 * t; i += t;
                    continue;
                }
            }
            dig g = dq_get(dqlo + i); vlast_old = borrows(&g);
            stepdig(&g, &need);
            bits_set(CS, i, g.s);
            if (on_zero()) break;
            i++;
        }
        if (i < dqn) {
            /* the carry died at DQ digit i */
            int la_tl = 0, endv_tl = -1; cur c2 = { 0, 0 }; int v2 = 0; dig g2;
            if (need && i + 1 >= dqn) {
                RS = &Tl; v2 = vlast_old; c2.d = 0; c2.u = 0;
                if (rdig(&c2, &v2, &g2)) la_tl = 1;
                else if (FLAGS & 1) {
                    cur c3 = { 0, 0 }; cnorm(&c3);
                    if (vlast_old) { RS = &R; nskipfail++; return 0; }
                    if (c3.d >= Tl.n || sbit(&Tl, c3.d) != 1) { RS = &R; nskipfail++; return 0; }
                    endv_tl = 1;
                } else { RS = &R; nskipfail++; return 0; }
                RS = &R;
            }
            if (dry) return 1;
            /* HEAD: all its cells were consumed; push enc(dd) */
            { cur ch = { R.n, 0 }; vin = commit_stack(&R, ch, dd, nd, 0, vin, -1, 0); }   /* agEJ's chain goes on into DQ */
            cs_commit(i + 1); if (VZ()) hprep(0, 1);
            if (i + 1 >= dqn) {
                int vnew = dq_s(dqlo + dqn - 1) >= 2 && !dq_isp(dqlo + dqn - 1);
                if (la_tl) { ddT[0] = g2; commit_stack(&Tl, c2, ddT, 1, vnew, v2, -1, 1); }
                else if (endv_tl == 1) { if (vnew == 1) spop(&Tl, 1, 1); else { printf("SKIP BORROW MISMATCH D\n"); exit(5); } }
                else if (vnew != vlast_old) {
                    if (vnew == 0 && vlast_old == 1) spush(&Tl, 1, 1);
                    else { printf("SKIP BORROW MISMATCH D2\n"); exit(5); }
                }
            }
            fixR(); return 1;
        }
        /* ---- phase T: the carry passed the whole deque ---- */
        {
            RS = &Tl; cur ct = { 0, 0 }; int vt = vlast_old; int ndt = 0;
            for (;;) {
                if (ndt >= MAXD - 2) { RS = &R; nskipfail++; return 0; }
                dig g;
                if (!rdig(&ct, &vt, &g)) { RS = &R; nskipfail++; return 0; }
                stepdig(&g, &need);
                ddT[ndt++] = g;
                if (on_zero()) {
                    if (need) {
                        int vv = vt; dig gg; cur cc = ct;
                        if (rdig(&cc, &vv, &gg)) { ct = cc; vt = vv; ddT[ndt++] = gg; }
                        else if (FLAGS & 1) {
                            cur c3 = ct; cnorm(&c3);
                            if (vt) { RS = &R; nskipfail++; return 0; }
                            if (c3.d >= Tl.n || sbit(&Tl, c3.d) != 1) { RS = &R; nskipfail++; return 0; }
                            endvirt = 1;
                        } else { RS = &R; nskipfail++; return 0; }
                    }
                    break;
                }
            }
            RS = &R;
            if (dry) return 1;
            { cur ch = { R.n, 0 }; vin = commit_stack(&R, ch, dd, nd, 0, vin, -1, 0); }
            cs_commit(dqn); if (VZ()) hprep(0, 1);
            commit_stack(&Tl, ct, ddT, ndt, dq_s(dqlo + dqn - 1) >= 2 && !dq_isp(dqlo + dqn - 1), vt, endvirt, 1);
            fixR(); return 1;
        }
    }
}
static int odo(int virt) { return odo2(virt, 0); }
/* SKIP: R = 0 1^k 0 Y at an I event (DW-G / DU-1 / DU-2): the call is replaced by its return  1^(k+1) | 1 T_k(Y)
 * (k = 2: 1^2 | 1 A(1Y)).                                                                                           */
static int tryskip(void) {
    ll k = slen(&R, 1); int virt;
    if (slen(&R, 2) >= INF) return 0;
    if (k == 2) { virt = 1; bn_set(&N, 1); }
    else if (k >= 4 && k % 3 == 1) { if (slen(&R, 2) != 1 || R.n < 4) return 0; virt = 0; bn_pow2(&N, (k - 4) / 3); }
    else return 0;
    if (R.n > PACKH) pack(virt);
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
    if (R.n > PACKH) pack(virt);
    /* find the largest s in [0, S] whose N reaches no wall; odo() only changes R on success, so test on a copy */
    ll lo = 0, hi = S;
    /* fast path: whole run */
    setN(k, S); if (odo(virt)) { lo = S; goto done; }
    if (S == 1) return 0;
    hi = S - 1;   /* invariant: lo works (0 trivially), every s > hi fails */
    while (lo < hi) {
        ll mid = (lo + hi + 1) / 2;
        setN(k, mid);
        if (odo2(virt, 1)) lo = mid; else hi = mid - 1;     /* agFO: a dry probe instead of save / odo / restore */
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
    buildFR(); RS = &FR;
    cur c = { 2, 1 }; int virt = 0;
    for (;;) {
        dig g; cur c0 = c; int v0 = virt;
        if (!rdig(&c, &virt, &g)) { c = c0; virt = v0; break; }
        if (g.t == 3) printf(" 3.%d", g.s); else printf(" D%lld.%d", g.p, g.s);
    }
    cnorm(&c);
    printf(" |%s", virt ? "b" : "");
    int k = 0; for (int d = c.d; d < RS->n && k < 12; d++, k++) printf(" %c%lld", sbit(RS, d) ? 'a' : '.', slen(RS, d) - (d == c.d ? c.u : 0));
    if (c.d < RS->n && RS->n - c.d > 12) printf(" ...(%d runs)", RS->n - c.d);
    printf(" $\n"); RS = &R;
}
static void dumpR(void) {
    buildFR(); RS = &FR; printf("RET L: | R:"); for (int d = 0; d < RS->n; d++) printf(" %c%lld", sbit(RS, d) ? 'a' : '.', slen(RS, d)); printf(" $\n"); RS = &R; }
static int MODE;
static void Xstop(const char *why) {
    printf("X %s\n  L:", why); for (int d = L.n - 1; d >= 0 && d >= L.n - 40; d--) printf(" %c%lld", L.b[d] ? 'a' : '.', L.l[d]);
    buildFR(); printf(" (top last)\n  R:"); for (int d = 0; d < FR.n && d < 40; d++) printf(" %c%lld", sbit(&FR, d) ? 'a' : '.', slen(&FR, d)); printf("\n");
    fflush(stdout); exit(7);
}
static ull nEXT, nCUT, nD1, nRB4, nRBSS, nRBC4;
static ll evroot; static char evbuf[4096]; static int evlen;
/* agFO per-event checks (computed): Psi_2 = every face read by D1EP / RB4 / RB3C4S is = 0 (mod 3) and >= 6, every CUT /
 * RB3SS frame is = 0 (mod 3) or blank; window order = every D1EP is followed by its RB3SS before any further RA
 * (EXT / CUT / D1EP); one RA per root call. */
static ull ck_badface, ck_badframe, ck_dirty, ck_tworaa, ck_nfaces, ck_nframes; static int ck_open, ck_racall;
static void fo_check(const char *fmt, ll a, ll b2) {
    int isRA = !strncmp(fmt, "EV EXT", 6) || !strncmp(fmt, "EV CUT", 6) || !strncmp(fmt, "EV D1 ", 6);
    if (isRA) { if (ck_open) ck_dirty++; ck_racall++; if (ck_racall >= 2) ck_tworaa++; }
    if (!strncmp(fmt, "EV D1 ", 6)) ck_open = 1;
    if (!strncmp(fmt, "EV RB3SS", 8)) ck_open = 0;
    if (strstr(fmt, "face=")) { ll fc = !strncmp(fmt, "EV RB4", 6) ? a : b2; ck_nfaces++; if (fc % 3 != 0 || fc < 6) ck_badface++; }
    else if (strstr(fmt, " f=")) { ck_nframes++; if (b2 != -1 && b2 % 3 != 0) ck_badframe++; }
}
static void ev(const char *fmt, ll a, ll b2) {
    fo_check(fmt, a, b2); if (MODE == 1) { printf(fmt, a, b2); printf("\n"); } else if (MODE >= 2 && evlen < 3900) evlen += snprintf(evbuf + evlen, 4096 - evlen, fmt, a, b2), evbuf[evlen++] = ';', evbuf[evlen] = 0; }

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

/* MODE 4 (check): one line per rule event with a 64-bit hash of the full tape L | R (agFO_ref.c prints the same) */
static ull tapehash(stk *Rf) {
    ull h = 1469598103934665603ULL;
#define HM(x) do { h ^= (ull)(x); h *= 1099511628211ULL; } while (0)
    for (int i = 0; i < L.n; i++) { HM(L.b[i]); HM(L.l[i]); }
    HM(7777);
    for (int d = 0; d < Rf->n; d++) { HM(sbit(Rf, d)); HM(slen(Rf, d)); }
#undef HM
    return h;
}
/* ---------- agFO: compact root-return line (MODE 6) and checkpoints ---------- */
static dig vd[MAXD];
static FILE *PO;
static void prcompact(ll root, ll n) {
    if (!PO) PO = stdout;
    buildFR(); RS = &FR;
    cur c = { 2, 1 }; int virt = 0, nd = 0;
    for (;;) { dig g; cur c0 = c; int v0 = virt; if (nd >= MAXD - 2 || !rdig(&c, &virt, &g)) { c = c0; virt = v0; break; } vd[nd++] = g; }
    int iv = nd; while (iv > 0 && vd[iv - 1].t == 3) iv--;
    fprintf(PO, "V %lld n=%lld :", root, n);
    for (int i = 0; i < iv; i++) { if (vd[i].t == 3) fprintf(PO, " 3.%d", vd[i].s); else fprintf(PO, " D%lld.%d", vd[i].p, vd[i].s); }
    fprintf(PO, " | nu=%d val=", nd - iv);
    { int first = 1; ll i = nd - 1;            /* hex, most significant first: 2 base-4 digits per hex digit */
      if ((nd - iv) % 2) { fprintf(PO, "%x", vd[i].s); i--; first = 0; }
      for (; i >= iv; i -= 2) { int h = vd[i].s * 4 + vd[i - 1].s; if (first && h == 0) continue; fprintf(PO, "%x", h); first = 0; }
      if (first) fprintf(PO, "0"); }
    cnorm(&c); fprintf(PO, " |%s", virt ? "b" : "");
    int k = 0; for (int d = c.d; d < FR.n && k < 12; d++, k++) fprintf(PO, " %c%lld", sbit(&FR, d) ? 'a' : '.', slen(&FR, d) - (d == c.d ? c.u : 0));
    fprintf(PO, " $\n");
    RS = &R;
}
static void cksave(const char *fn, ll root, ull nev, ll evroot) {
    char tmp[4096]; snprintf(tmp, sizeof tmp, "%s.tmp", fn);
    FILE *f = fopen(tmp, "wb"); if (!f) { printf("CKPT OPEN FAIL\n"); return; }
    buildFR();
    ll hdr[20] = { 0x46304f46LL, root, (ll)nev, evroot, (ll)nskip, (ll)nskipfail, (ll)nfrun, (ll)nfrunsteps, maxbits,
                   (ll)nEXT, (ll)nCUT, (ll)nD1, (ll)nRB4, (ll)nRBSS, (ll)nRBC4, FR.n, L.n, 0, 0, 0 };
    fwrite(hdr, 8, 20, f); fwrite(FR.b, sizeof(int), FR.n, f); fwrite(FR.l, sizeof(ll), FR.n, f);
    fclose(f); rename(tmp, fn);
}
static int ckload(const char *fn, ll *root, ull *nev, ll *evroot) {
    FILE *f = fopen(fn, "rb"); if (!f) return 0;
    ll hdr[20]; if (fread(hdr, 8, 20, f) != 20 || hdr[0] != 0x46304f46LL || hdr[16] != 0) { fclose(f); return 0; }
    *root = hdr[1]; *nev = (ull)hdr[2]; *evroot = hdr[3]; nskip = hdr[4]; nskipfail = hdr[5]; nfrun = hdr[6]; nfrunsteps = hdr[7];
    maxbits = (int)hdr[8]; nEXT = hdr[9]; nCUT = hdr[10]; nD1 = hdr[11]; nRB4 = hdr[12]; nRBSS = hdr[13]; nRBC4 = hdr[14];
    int n = (int)hdr[15]; static int tb[1 << 22]; static ll tl[1 << 22];
    if (fread(tb, sizeof(int), n, f) != (size_t)n || fread(tl, sizeof(ll), n, f) != (size_t)n) { fclose(f); return 0; }
    fclose(f);
    R.n = 0; for (int i = 0; i < n; i++) { R.b[i] = tb[i]; R.l[i] = tl[i]; } R.n = n;
    dqn = 0; Tl.n = 0; vin = 0; L.n = 0;
    return 1;
}
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agFO_fast A|B NROOT MODE [FLAGS]\n"); return 1; }
    int B = argv[1][0] == 'B'; ll nroot = atoll(argv[2]); MODE = atoi(argv[3]); FLAGS = argc > 4 ? atoi(argv[4]) : 0;
    sinit(&L); Rsb = malloc(sizeof(int) * MAXR); Rsl = malloc(sizeof(ll) * MAXR);
    RHR = MAXR; Rbase_b = malloc(sizeof(int) * 3 * MAXR); Rbase_l = malloc(sizeof(ll) * 3 * MAXR);
    R.n = 0; R.b = Rbase_b + RHR; R.l = Rbase_l + RHR;
    sinit(&Tl); sinit(&FR); DS = calloc(MAXD / 16 + 8, 8); CS = calloc(MAXD / 16 + 8, 8); DM = calloc(MAXD / 32 + 8, 8); DP = calloc(MAXD + 8, 8); dqlo = MAXD / 2; dqn = 0; vin = 0;
    { /* parse INIT (left to right), push onto R from the right end */
        const char *p = B ? INIT14 : INIT15; int bb[256]; ll ll_[256]; int k = 0;
        while (*p) { while (*p == ' ') p++; if (!*p) break; bb[k] = p[0] - '0'; p += 2; ll_[k] = strtoll(p, (char **)&p, 10); k++; }
        for (int i = k - 1; i >= 0; i--) spush(&R, bb[i], ll_[i]);
    }
    ll root = B ? 32 : 30;   /* INIT = agEE_fast root return #31 (F15) and #33 (F14) */ ull nev = 0;
    const char *ckin = getenv("CKIN"), *ckout = getenv("CKOUT"); ll ckevery = getenv("CKEVERY") ? atoll(getenv("CKEVERY")) : 100;
    if (ckin) { ll r0; ull e0; ll er; if (!ckload(ckin, &r0, &e0, &er)) { printf("CKPT LOAD FAIL\n"); return 3; } root = r0 - 1; nev = e0 - 1; evroot = er; printf("CKPT LOADED root=%lld nev=%llu\n", r0, e0); }
    for (;;) {
        nev++;
        fixR();
        if (MODE == 4) { buildFR(); printf("H %llu %016llx\n", nev, tapehash(&FR)); }
        if (L.n == 0) {
            root++;
            ll n = (sbit(&R, 0) == 0 && slen(&R, 0) == 1) ? slen(&R, 1) : -1;
            if (MODE == 3) { static ull s0, f0, q0; printf("C %lld n=%lld skips=%llu fails=%llu fseq=%llu %s\n", root - 1, evroot, nskip - s0, nskipfail - f0, nfrun - q0, evbuf); s0 = nskip; f0 = nskipfail; q0 = nfrun; evlen = 0; evbuf[0] = 0; }
            int hadev = evlen != 0;
            if ((MODE == 2 || MODE == 6 || MODE == 7) && evlen) { printf("R %lld n=%lld next=%lld | %s\n", root - 1, evroot, n, evbuf); evlen = 0; evbuf[0] = 0; }
            if (root > nroot) break;
            evroot = n; ck_racall = 0;
            if (MODE == 1) { printf("RET #%lld n=%lld :", root, n); prdigits(); }
            else if (MODE == 0) dumpR();
            else if (MODE == 6) prcompact(root, n);
            else if (MODE == 7) { /* V lines only around calls with events (and every 100th root) */
                static char *pb, *cb; static size_t pz, cz; static int pprinted = 1;
                PO = open_memstream(&cb, &cz); prcompact(root, n); fclose(PO); PO = stdout;
                if (hadev || root % 100 == 0) { if (!pprinted && pb) fputs(pb, stdout); fputs(cb, stdout); pprinted = 1; } else pprinted = 0;
                free(pb); pb = cb; pz = cz; cb = 0; cz = 0;
            }
            if (ckout && root % ckevery == 0) cksave(ckout, root, nev, evroot);
            fflush(stdout);
            if ((MODE == 2 || MODE == 6 || MODE == 7) && root % 250 == 0) { printf("P %lld n=%lld skips=%llu maxbits=%d\n", root, n, nskip, maxbits); fflush(stdout); }
        }
        if (sbit(&R, 0) == 0) {
            if (slen(&R, 0) == 1 && sbit(&R, 1) == 1) {
                ll k = slen(&R, 1);
                if (!(FLAGS & 4)) { if ((FLAGS & 2) && tryrun()) continue; if (tryskip()) continue; }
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
            if ((FLAGS & 4) && L.n > 0) { spush(&L, 1, 3); spush(&L, 0, j + 1); continue; }    /* MAC_II0 in one rule */
            /* (pure mode with L blank: the A0 event inside MAC_II0 is the root return; it is reported, and the next
             *  MAC_I completes MAC_II0 exactly) */
            spush(&R, 0, 1); spush(&R, 1, j + 2); spush(&R, 0, 1); continue;     /* II0H; the next event is I(j+2) */
        }
        doRB();
    }
    fprintf(stderr, "agFO: mat1=%llu packs=%llu packed digits=%llu dq=%lld\n", nmat, npack, npackd, dqn);
    printf("FOCHK faces=%llu badface=%llu frames=%llu badframe=%llu dirtyRA=%llu twoRAcall=%llu\n", ck_nfaces, ck_badface, ck_nframes, ck_badframe, ck_dirty, ck_tworaa);
    printf("END roots=%lld events=%llu frameruns=%llu/%llu skips=%llu skipfail=%llu maxbits=%d EXT=%llu CUT=%llu D1=%llu RB4=%llu RB3SS=%llu RB3C4S=%llu X=0\n",
           root - 1, nev, nfrun, nfrunsteps, nskip, nskipfail, maxbits, nEXT, nCUT, nD1, nRB4, nRBSS, nRBC4);
    return 0;
}
