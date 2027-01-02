/* agHN_trace.c (agent HN, 2027-01-02) = agFT_jump.c + hn_birth(): per-ticker ent bookkeeping at every birth (HN-1 checks, B lines; usage: agHN_trace "<V line>" NROOT QUIET BFILE).
 * Original header: agFT_jump.c (agent FT, 2027-01-01): F15/F14 root-return orbit by arithmetic only, from end event to end event.
 *
 * State at a root return: n = 3m+1, the prefix digits (D3.s, D_p.s), V (the last maximal D3 block) as one big
 * integer val with nu base-4 digits, and the end word class W (AGEH EH-4).  No rule of M and no TM step is executed.
 * One root call is one of:
 *   clean     val += 2^e (e = e_V of the prefix walk, EJ-A / FL-1); many clean calls are jumped at once;
 *   EXT       W blank and val + 2^e >= 2*4^(nu-1): AGFO FO-1 (top digit becomes the E_a pseudo-digit);
 *   absorb    W in {11, E_b, E_a} and 4^nu <= val + 2^e < 2*4^nu: AGFO FO-2 / AGEH EH-4;
 *   birth     the RA: FT-1 (CUT), FT-2 (D'1 with its exit at level 0), FT-3 (D'1 with an Omega climb), AGFT §2-§4.
 * Anything else (a failed prefix need, IR, DY-R, an overflow inside a map, two RAs in one call) stops the run with
 * "STOP <reason>"; that is a place where the closed forms do not apply, not a halt of the machine.
 *
 * Output: V lines in the format of agFO_fast MODE 7 (prcompact), printed at the same root returns (around calls with
 * an EXT or a birth, and every 100th root), so that CHECK = a comparison of the V lines with agFO_fast's output.
 * usage: agFT_jump "<V line of agFO_fast to start from>" NROOT [QUIET]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
typedef unsigned long long ull;
typedef long long ll;

/* ---------------- big integers (little-endian 64-bit limbs) ---------------- */
typedef struct { int n, cap; ull *w; } bn;
static void bz(bn *a) { a->n = 0; }
static void bres(bn *a, int n) { if (n > a->cap) { int c = n + n / 2 + 4; a->w = realloc(a->w, 8 * (size_t)c); a->cap = c; } }
static void btrim(bn *a) { while (a->n && !a->w[a->n - 1]) a->n--; }
static bn bnew(void) { bn a = { 0, 0, 0 }; return a; }
static void bset(bn *a, ull v) { bres(a, 1); a->w[0] = v; a->n = v ? 1 : 0; }
static void bcpy(bn *a, const bn *b) { bres(a, b->n); memcpy(a->w, b->w, 8 * (size_t)b->n); a->n = b->n; }
static int biszero(const bn *a) { return a->n == 0; }
static int bbits(const bn *a) { return a->n ? (a->n - 1) * 64 + 64 - __builtin_clzll(a->w[a->n - 1]) : 0; }
static int bbit(const bn *a, ll i) { ll q = i / 64; return q < a->n ? (int)((a->w[q] >> (i % 64)) & 1) : 0; }
static int bncmp(const bn *a, const bn *b) { if (a->n != b->n) return a->n < b->n ? -1 : 1; for (int i = a->n - 1; i >= 0; i--) if (a->w[i] != b->w[i]) return a->w[i] < b->w[i] ? -1 : 1; return 0; }
static void badd(bn *a, const bn *b) { int n = a->n > b->n ? a->n : b->n; bres(a, n + 1); for (int i = a->n; i < n + 1; i++) a->w[i] = 0; ull c = 0;
    for (int i = 0; i < n + 1; i++) { ull x = i < b->n ? b->w[i] : 0; ull s = a->w[i] + x; ull c1 = s < x; ull s2 = s + c; c1 |= s2 < s; a->w[i] = s2; c = c1; } a->n = n + 1; btrim(a); }
static void bsub(bn *a, const bn *b) { /* a >= b */ ull br = 0; for (int i = 0; i < a->n; i++) { ull x = i < b->n ? b->w[i] : 0; ull d = a->w[i] - x; ull b1 = a->w[i] < x; ull d2 = d - br; b1 |= d < br; a->w[i] = d2; br = b1; } btrim(a); }
static void baddu(bn *a, ull v) { bn t = bnew(); bset(&t, v); badd(a, &t); free(t.w); }
static void bsubu(bn *a, ull v) { bn t = bnew(); bset(&t, v); bsub(a, &t); free(t.w); }
static void bpow2(bn *a, ll k) { int n = (int)(k / 64) + 1; bres(a, n); memset(a->w, 0, 8 * (size_t)n); a->w[k / 64] = 1ULL << (k % 64); a->n = n; }
static void bshl(bn *a, ll s) { if (!a->n || s <= 0) return; int q = (int)(s / 64), r = (int)(s % 64); int n = a->n + q + 1; bres(a, n);
    for (int i = n - 1; i >= 0; i--) { ll src = i - q; ull v = 0; if (src >= 0 && src < a->n) v = a->w[src] << r; if (r && src - 1 >= 0 && src - 1 < a->n) v |= a->w[src - 1] >> (64 - r); a->w[i] = v; } a->n = n; btrim(a); }
static void bshr(bn *a, ll s) { if (s <= 0 || !a->n) return; int q = (int)(s / 64), r = (int)(s % 64); if (q >= a->n) { a->n = 0; return; }
    int n = a->n - q; for (int i = 0; i < n; i++) { ull v = a->w[i + q] >> r; if (r && i + q + 1 < a->n) v |= a->w[i + q + 1] << (64 - r); a->w[i] = v; } a->n = n; btrim(a); }
static ull blow(const bn *a, int k) { /* a mod 2^k, k <= 63 */ ull v = a->n ? a->w[0] : 0; return k >= 64 ? v : (v & ((1ULL << k) - 1)); }
static void bmod2k(bn *a, ll k) { /* a mod 2^k */ int q = (int)(k / 64), r = (int)(k % 64); if (q >= a->n) return; if (r) { a->w[q] &= (1ULL << r) - 1; a->n = q + 1; } else a->n = q; btrim(a); }
static void bfree(bn *a) { free(a->w); a->w = 0; a->n = a->cap = 0; }

/* ---------------- digits and words ---------------- */
/* t: 3 = D3.s, 1 = D_p.s, 2 = Delta pair (D3.0b/D3.1b with follower D_u.0, u = p; s = 0 for 0b, 1 for 1b) */
typedef struct { int t; ll p; int s; } dg;
#define MAXS 4096
typedef struct { int ns; dg s[MAXS]; bn tail; ll tlen; } word;   /* small digits (first = least significant), then a D3 tail */
static int jof(ll p) { return (int)((p - 1) / 3); }

/* N A-ticks on one digit (DU-2 arithmetic; Delta by DY-3: absorbs at its (2-s)-th tick into D_(u+3).1 and passes T_u).
   N is replaced by the carry. */
static void tick1(dg *d, bn *N) {
    if (biszero(N)) return;
    if (d->t == 3) { baddu(N, (ull)d->s); d->s = (int)blow(N, 2); bshr(N, 2); return; }
    if (d->t == 1) { int s = d->s; int j = jof(d->p); d->s = (int)((blow(N, 1) + (ull)s) & 1); baddu(N, 1); bsubu(N, (ull)s); bshr(N, 1); bshl(N, j - 1); return; }
    /* Delta */
    { int need = 2 - d->s; bn nd = bnew(); bset(&nd, (ull)need);
      if (bncmp(N, &nd) < 0) { d->s += (int)blow(N, 2); bz(N); bfree(&nd); return; }
      bsub(N, &nd); bfree(&nd);
      ll u = d->p; ll pas_e = (u == 1) ? 0 : (jof(u) - 1);
      ll q = u + 3; int j = jof(q);
      /* N ticks remain on D_q.1 */
      int s2 = (int)((1 + blow(N, 1)) & 1);
      bn c2 = bnew(); bcpy(&c2, N); bshr(&c2, 1); bshl(&c2, j - 1);   /* ((N+1-1)/2) * 2^(j-1) */
      bn ps = bnew(); bpow2(&ps, pas_e); badd(&c2, &ps); bfree(&ps);
      d->t = 1; d->p = q; d->s = s2; bcpy(N, &c2); bfree(&c2); }
}
static int wodo(word *w, bn *N) { /* N ticks on the word; returns 1 if a carry leaves the tail (overflow) */
    for (int i = 0; i < w->ns && !biszero(N); i++) tick1(&w->s[i], N);
    if (biszero(N)) return 0;
    badd(&w->tail, N); bz(N);
    return bbits(&w->tail) > 2 * w->tlen;
}
static void wprepend(word *w, const dg *d, int k) {
    if (w->ns + k > MAXS) { printf("STOP small-list overflow\n"); exit(2); }
    memmove(w->s + k, w->s, sizeof(dg) * (size_t)w->ns); memcpy(w->s, d, sizeof(dg) * (size_t)k); w->ns += k;
}
static dg D3(int s) { dg d = { 3, 0, s }; return d; }
static dg Dp(ll p, int s) { dg d; if (p == 1) { d.t = 3; d.p = 0; d.s = 0; (void)s; } else { d.t = 1; d.p = p; d.s = s; } return d; }
static dg DX(ll u, int s) { dg d = { 2, u, s }; return d; }
static dg newdig(ll K) { return K == 1 ? D3(0) : Dp(3 * K - 2, 1); }

/* ---------------- the state ---------------- */
enum { Wblank, Wone, W11, WEb, WAEb, WEa, WAEa };
static const char *WNAME[] = { "blank", "one", "11", "Eb", "AEb", "Ea", "AEa" };
static ll n_; static int npre; static dg pre[MAXS]; static bn val; static ll nu; static int Wc;
static ll root;

static int walk(ll *ent, ll *eV) {
    ll m = (n_ - 1) / 3, e = m - 1;
    for (int i = 0; i < npre; i++) {
        ent[i] = e;
        if (pre[i].t == 3) { if (e < 2) return 0; e -= 2; }
        else if (pre[i].t == 1) { if (e < 1) return 0; e += jof(pre[i].p) - 2; }
        else return 0;
    }
    *eV = e; return 1;
}
static int topdig(void) { if (nu == 0) return 0; return bbit(&val, 2 * nu - 1) * 2 + bbit(&val, 2 * nu - 2); }

static void printV(FILE *f) {
    fprintf(f, "V %lld n=%lld :", root, n_);
    for (int i = 0; i < npre; i++) { if (pre[i].t == 3) fprintf(f, " 3.%d", pre[i].s); else fprintf(f, " D%lld.%d", pre[i].p, pre[i].s); }
    fprintf(f, " | nu=%lld val=", nu);
    { int first = 1; ll i = nu - 1;
      if (nu % 2) { fprintf(f, "%x", bbit(&val, 2 * i + 1) * 2 + bbit(&val, 2 * i)); i--; first = 0; }
      for (; i >= 1; i -= 2) { int h = (bbit(&val, 2 * i + 1) * 2 + bbit(&val, 2 * i)) * 4 + bbit(&val, 2 * i - 1) * 2 + bbit(&val, 2 * i - 2);
                               if (first && h == 0) continue; fprintf(f, "%x", h); first = 0; }
      if (first) fprintf(f, "0"); }
    int b = topdig() >= 2;
    static const char *Wn[7][2] = { { "| $", "|b ?" }, { "| a1 $", "|b $" }, { "| a2 $", "|b a1 $" }, { "| a2 .1 a2 $", "|b a1 .1 a2 $" },
                                    { "| a1 .2 a2 $", "|b .2 a2 $" }, { "| a2 .1 a1 .1 a2 $", "|b a1 .1 a1 .1 a2 $" }, { "| a1 .2 a1 .1 a2 $", "|b .2 a1 .1 a2 $" } };
    fprintf(f, " %s\n", Wn[Wc][b]);
}

/* the capacity of the RA call: c = Cap - val (EH-4 / AGEI §0) and the W_rule the RA reads */
static int Wrule;   /* 0 blank, 1 "1011", 2 "11" */
static void capc(bn *c) {
    bpow2(c, 2 * nu);
    if (Wc == W11 || Wc == WEb || Wc == WEa) bshl(c, 1);
    bsub(c, &val);
    Wrule = (Wc == WEb || Wc == WAEb) ? 2 : (Wc == WEa || Wc == WAEa) ? 1 : 0;
}
/* the W after the episode (EH-4's second table) */
static int Wafter(int K0) { if (K0) return Wrule == 0 ? Wone : Wrule == 1 ? WEb : Wblank; return Wrule == 0 ? Wblank : Wrule == 1 ? Wone : W11; }

static ll lowrun(const bn *D) { ll L = 0; while (bbit(D, L)) L++; return L; }
/* first run of length >= 2 of D in bits 0..nb-1: returns its b (or -1), L, and the sum of 2^(b'+1) over single runs below it */
static ll firstrun2(const bn *D, ll nb, ll *Lout, bn *climb) {
    /* the first run of length >= 2 inside bits 0..nb-1: lowest i with bits i, i+1 set (i+1 < nb); the climb below it
       is 2 * (D mod 2^b), because every run below b is single */
    bz(climb); ll nbits = bbits(D); if (nb > nbits) nb = nbits;
    ll i = -1;
    for (int q = 0; q < D->n && i < 0; q++) {
        ull a = D->w[q], b1 = (a >> 1) | (q + 1 < D->n ? D->w[q + 1] << 63 : 0);
        ull t = a & b1; if (t) i = (ll)q * 64 + __builtin_ctzll(t);
    }
    if (i < 0 || i + 1 >= nb) return -1;
    ll b = i; while (b > 0 && bbit(D, b - 1)) b--;
    ll L = 0; while (b + L < nb && bbit(D, b + L)) L++;
    *Lout = L; bcpy(climb, D); bmod2k(climb, b); bshl(climb, 1);
    return b;
}
/* the end of an episode at the top of level h (EH-1 deficit 3i, scaled remainder Dhi, then the rest of the root call) */
static int tick_idx[MAXS], H;
static ll ent[MAXS];
static int inwin; static bn Y0v; static ll glen; static ll minhead = 1LL << 60, minhead_root, maxnact = -1, maxnact_root; static ll nwin;
static int g_h; static ll g_i; static int g_kind; static ll g_rho_top; /* instrumentation (agHN) */
static void finish(word *w, int h, const bn *kh, ll i, bn *Dhi, int W2) {
    g_h = h; g_i = i;
    if (inwin) { /* end of the D'1 window: N_act = ticks that reached V' during the window; headroom = 2*len - bits(V') */
        bn na = bnew(); bcpy(&na, &w->tail); bsub(&na, &Y0v); ll nb = bbits(&na); baddu(&na, 1); ll head = 2 * glen - bbits(&na); bsubu(&na, 1);
        if (head < minhead) { minhead = head; minhead_root = root; }
        if (nb > maxnact) { maxnact = nb; maxnact_root = root; }
        nwin++; bfree(&na); inwin = 0; }
    if (wodo(w, Dhi)) { printf("STOP ovf-dhi root %lld\n", root); exit(3); }
    int pidx; ll n2;
    if (h >= H) { n2 = n_ + 3 - 3 * i; pidx = 0; }
    else {
        pidx = tick_idx[h]; dg fd = pre[pidx];
        bn Rf = bnew(); bpow2(&Rf, ent[pidx]); bn tk = bnew(); bcpy(&tk, kh); bshl(&tk, 1); baddu(&tk, (ull)fd.s); bsubu(&tk, 1);
        if (bncmp(&Rf, &tk) < 0) { printf("STOP IR-feeder root %lld\n", root); exit(4); }
        bsub(&Rf, &tk); bfree(&tk);
        ll p2 = fd.p - 3 * i; dg f2 = Dp(p2, 1);
        tick1(&f2, &Rf);
        if (wodo(w, &Rf)) { printf("STOP ovf-feed root %lld\n", root); exit(3); }
        bfree(&Rf);
        wprepend(w, &f2, 1);
        n2 = n_ + 3;
    }
    /* new state: pre[0..pidx-1] + w; trailing D3 digits of the small list join the tail (V = last maximal D3 block) */
    int k = w->ns; while (k > 0 && w->s[k - 1].t == 3) k--;
    bn nv = bnew(); bcpy(&nv, &w->tail); ll nl = w->tlen;
    for (int q = w->ns - 1; q >= k; q--) { bshl(&nv, 2); baddu(&nv, (ull)w->s[q].s); nl++; }
    if (pidx + k > MAXS) { printf("STOP prefix overflow\n"); exit(2); }
    for (int q = 0; q < k; q++) {
        if (w->s[q].t == 2) { printf("STOP Delta left in the prefix root %lld\n", root); exit(3); }
        pre[pidx + q] = w->s[q];
    }
    npre = pidx + k;
    if (k == 0) while (npre > 0 && pre[npre - 1].t == 3) { bshl(&nv, 2); baddu(&nv, (ull)pre[npre - 1].s); nl++; npre--; }
    n_ = n2; bcpy(&val, &nv); nu = nl; Wc = W2; bfree(&nv);
}

static word W, W2s;
static ull cnt[16];
static ll maxEnu = -(1LL<<60), maxEnu_root;
static void birth(ll m, ll eV) {
    { if (eV - 2 * nu > maxEnu) { maxEnu = eV - 2 * nu; maxEnu_root = root; } }
    bn c = bnew(); capc(&c);
    H = 0; for (int i = npre - 1; i >= 0; i--) if (pre[i].t == 1) tick_idx[H++] = i;
    int rootfed = H == 0;
    ll j = rootfed ? m : jof(pre[tick_idx[0]].p);
    /* k = ceil(c/B), D = kB - c, B = 2^(j-1) */
    bn k = bnew(); bcpy(&k, &c); { bn t = bnew(); bpow2(&t, j - 1); badd(&k, &t); bfree(&t); } bsubu(&k, 1); bshr(&k, j - 1);
    bn D = bnew(); bcpy(&D, &k); bshl(&D, j - 1); bsub(&D, &c);
    W.ns = 0; bz(&W.tail);
    if (bbit(&D, 0)) {                         /* ---- FT-1: CUT ---- */
        ll L = lowrun(&D), i = L + 1, K = L - 1, s = nu + 1; int W2 = Wafter(K == 0);
        if (K == 0) { /* D3.3 D3.2^s [D3.0 if W_rule = 11] */
            W.ns = 0; dg d3 = D3(3); wprepend(&W, &d3, 1);
            bz(&W.tail); W.tlen = s + (Wrule == 2);
            { /* positions 0..s-1 of the tail are D3.2: the bit pattern 10 repeated s times */
              int nl = (int)((2 * s + 63) / 64); bres(&W.tail, nl); for (int q = 0; q < nl; q++) W.tail.w[q] = 0xAAAAAAAAAAAAAAAAULL;
              W.tail.n = nl; bmod2k(&W.tail, 2 * s); }
            /* tail = D3.2^s then the extra D3.0: the D3.0 is the most significant, value 0 */
        } else {
            W.ns = 0; W.tlen = s + 1 + (Wrule == 1); bz(&W.tail);
            if (Wrule == 1) { bset(&W.tail, 3); bshl(&W.tail, 2 * (s + 1)); }
            bn t = bnew(); bpow2(&t, K - 1); if (wodo(&W, &t)) { printf("STOP ovf0\n"); exit(3); } bfree(&t);
            dg nd = newdig(K); wprepend(&W, &nd, 1);
        }
        bn Dhi = bnew(); bcpy(&Dhi, &D); bshr(&Dhi, L + 1);
        g_kind = 0; finish(&W, 0, &k, i, &Dhi, W2); bfree(&Dhi); cnt[0]++;
        bfree(&c); bfree(&k); bfree(&D); return;
    }
    /* ---- D'1: V -> D3.1 D3.0^nu [D3.3 if W_rule = 1011] ---- */
    int W2 = Wafter(0);
    W.ns = 0; W.tlen = nu + 1 + (Wrule == 1); bset(&W.tail, 1);
    if (Wrule == 1) { bn t = bnew(); bset(&t, 3); bshl(&t, 2 * (nu + 1)); badd(&W.tail, &t); bfree(&t); }
    bcpy(&Y0v, &W.tail); inwin = 1; glen = nu + 1;
    ll lvl = 0; bn Dl = bnew(); bcpy(&Dl, &D); bn kl = bnew(); bcpy(&kl, &k); ll jl = j;
    bn climb = bnew(); ll L;
    for (;;) {
        ll b = firstrun2(&Dl, jl - 1, &L, &climb);
        if (b >= 0) {   /* exit S0 at run (b, L) of this level: FT-2 */
            bn t = bnew(); bpow2(&t, b - 1); badd(&climb, &t); bfree(&t);
            if (wodo(&W, &climb)) { printf("STOP ovf-climb root %lld (M# fails here)\n", root); exit(4); }
            ll i = L + 1 + b, Kp = L - 2, mu = b + 1;
            if (Kp == 0) { dg two[2] = { D3(3), Dp(3 * mu - 2, 0) }; wprepend(&W, two, 2); }
            else { dg x = DX(3 * mu - 2, 0); wprepend(&W, &x, 1); bn t2 = bnew(); bpow2(&t2, Kp - 1);
                   if (wodo(&W, &t2)) { printf("STOP ovf-c3 root %lld\n", root); exit(4); } bfree(&t2);
                   dg nd = newdig(Kp); wprepend(&W, &nd, 1); }
            bn Dhi = bnew(); bcpy(&Dhi, &Dl); bshr(&Dhi, i);
            g_kind = 1; finish(&W, (int)lvl, &kl, i, &Dhi, W2); bfree(&Dhi); cnt[lvl == 0 ? 1 : 2]++;
            break;
        }
        if (lvl >= H) { printf("STOP DY-R root %lld\n", root); exit(4); }
        /* all runs single: C1 = 2*D_l (the climb reaches the top), then ticker lvl becomes Omega (FT-3) */
        { bn t = bnew(); bcpy(&t, &Dl); bshl(&t, 1); if (wodo(&W, &t)) { printf("STOP ovf-c1 root %lld (M# fails here)\n", root); exit(4); } bfree(&t); }
        int pidx = tick_idx[lvl]; ll p = pre[pidx].p; ll jt = jof(p); int sl = pre[pidx].s;
        bn y = bnew(); bcpy(&y, &kl); bshl(&y, 1); baddu(&y, (ull)sl); bsubu(&y, 1);
        { bn t2 = bnew(); bcpy(&t2, &y); baddu(&t2, 2); bn in = bnew(); bpow2(&in, ent[pidx]);
          if (bncmp(&t2, &in) > 0) { printf("STOP IR-level root %lld\n", root); exit(4); } bfree(&t2); bfree(&in); }
        int up = (int)lvl + 1; int lo = up < H ? tick_idx[up] + 1 : 0;
        ll sig = pidx - lo;
        bn wv = bnew(); for (int q = pidx - 1; q >= lo; q--) { if (pre[q].t != 3) { printf("STOP block\n"); exit(2); } bshl(&wv, 2); baddu(&wv, (ull)pre[q].s); }
        bn x = bnew(); bcpy(&x, &y); bshl(&x, 2 * sig); bsub(&x, &wv); { bn t = bnew(); bpow2(&t, 2 * sig + 1); badd(&x, &t); bfree(&t); }
        ll ju, Bu_e; if (up < H) { ju = jof(pre[tick_idx[up]].p); } else { ju = m; }
        Bu_e = ju - 1;
        if (up >= H) { bn t = bnew(); bpow2(&t, Bu_e); if (bncmp(&x, &t) > 0) { printf("STOP IR root %lld\n", root); exit(4); } bfree(&t); }
        bn ku = bnew(); bcpy(&ku, &x); { bn t = bnew(); bpow2(&t, Bu_e); badd(&ku, &t); bfree(&t); } bsubu(&ku, 1); bshr(&ku, Bu_e);
        bn Du = bnew(); bcpy(&Du, &ku); bshl(&Du, Bu_e); bsub(&Du, &x);
        /* the Omega.0 raw read: DY-0 sends 2^(j-2) ticks into W_l (0 for D4) */
        if (jt >= 2) { bn t = bnew(); bpow2(&t, jt - 2); if (wodo(&W, &t)) { printf("STOP ovf-dy0 root %lld (M# fails here)\n", root); exit(4); } bfree(&t); }
        ll uq = p - 3;
        if (bbit(&Du, 0)) {   /* exit S at x_up (DY-1) */
            ll L0 = lowrun(&Du), i = L0 + 1, K = L0 - 1;
            if (K == 0) {
                dg fol = uq > 1 ? Dp(uq, 0) : D3(3);
                wprepend(&W, &fol, 1);
                for (ll q = 0; q < sig + 1; q++) { dg d2 = D3(2); wprepend(&W, &d2, 1); }
                dg d3 = D3(3); wprepend(&W, &d3, 1);
            } else {
                dg xx = DX(uq, 0); wprepend(&W, &xx, 1);
                for (ll q = 0; q < sig + 1; q++) { dg d0 = D3(0); wprepend(&W, &d0, 1); }
                bn t = bnew(); bpow2(&t, K - 1); if (wodo(&W, &t)) { printf("STOP ovf-dy1 root %lld\n", root); exit(4); } bfree(&t);
                dg nd = newdig(K); wprepend(&W, &nd, 1);
            }
            bn Dhi = bnew(); bcpy(&Dhi, &Du); bshr(&Dhi, i);
            g_kind = 2; finish(&W, up, &ku, i, &Dhi, W2); bfree(&Dhi); cnt[3]++;
            bfree(&y); bfree(&wv); bfree(&x); bfree(&ku); bfree(&Du);
            break;
        }
        /* exit C at x_up (DY-2): block_up . Omega -> D3.1 D3.0^(sig-1) Delta(0b), or Delta(1b) if sig = 0 */
        if (sig >= 1) { dg xx = DX(uq, 0); wprepend(&W, &xx, 1); for (ll q = 0; q < sig - 1; q++) { dg d0 = D3(0); wprepend(&W, &d0, 1); } dg d1 = D3(1); wprepend(&W, &d1, 1); }
        else { dg xx = DX(uq, 1); wprepend(&W, &xx, 1); }
        lvl = up; bcpy(&Dl, &Du); bcpy(&kl, &ku); jl = ju;
        bfree(&y); bfree(&wv); bfree(&x); bfree(&ku); bfree(&Du);
        if (lvl >= H) { /* root level: D_root bits 0..m-2 */ jl = m; }
    }
    bfree(&c); bfree(&k); bfree(&D); bfree(&Dl); bfree(&kl); bfree(&climb);
}


/* ---------------- agHN instrumentation: ticker exponent bookkeeping at every birth ---------------- */
static ll ent2[MAXS]; static ll calls_since = -1; static FILE *BF;
static ll nf_above, nf_top, nf_pass, nf_passabs, nchk_above, nchk_top, nchk_pass, nfront, minrel_front = 1LL<<60, minrel_root = 1LL<<60;
static ll minrel_front_root, minrel_root_root;
static void hn_birth(ll m, ll eV) {
    static ll oidx[MAXS], oent[MAXS], oj[MAXS]; int oH = 0;
    for (int q = npre - 1; q >= 0; q--) if (pre[q].t == 1) { oidx[oH] = q; oent[oH] = ent[q]; oj[oH] = jof(pre[q].p); oH++; }
    ll oldmin = 1LL << 60; for (int l = 0; l < oH; l++) if (oent[l] < oldmin) oldmin = oent[l];
    ll nu0 = nu; int W0 = Wc; ll lam0 = eV - 2 * nu;
    long double sp = 0; for (int l = 0; l < oH; l++) sp += powl(2.0L, (long double)(oldmin - oent[l]));
    double lphi = oH ? (double)(-oldmin) + (double)log2l(sp) : -1e9;
    birth(m, eV);
    int h = g_h; ll i = g_i; int rootexit = h >= oH;
    ll eV2; if (!walk(ent2, &eV2)) { printf("STOP walk2 root %lld\n", root); exit(4); }
    static ll nidx[MAXS], nent[MAXS], nj[MAXS]; int nH = 0;
    for (int q = npre - 1; q >= 0; q--) if (pre[q].t == 1) { nidx[nH] = q; nent[nH] = ent2[q]; nj[nH] = jof(pre[q].p); nH++; }
    /* above the top: same index, +1 */
    for (int l = h + 1; l < oH; l++) { nchk_above++; if (pre[oidx[l]].t != 1 || ent2[oidx[l]] != oent[l] + 1) nf_above++; }
    int toppres = 0;
    if (!rootexit) { int pidx = oidx[h]; if (oj[h] - i >= 1) { if (!(pidx < npre && pre[pidx].t == 1 && jof(pre[pidx].p) == oj[h] - i)) nf_top++; else { toppres = 1; nchk_top++; if (ent2[pidx] != oent[h] + 1) { nf_top++; if (getenv("DBG") && nf_top < 8) { printf("TOPFAIL root %lld kind %d h %d oH %d i %lld oj %lld nj %d oent %lld nent %lld\n", root, g_kind, h, oH, i, oj[h], jof(pre[pidx].p), oent[h], ent2[pidx]); for (int l=0;l<oH;l++) printf(" o(%lld,%lld)", oj[l], oent[l]); printf("\n"); for (int l=0;l<nH;l++) printf(" n(%lld,%lld)", nj[l], nent[l]); printf("\n"); } } } } }
    int above = rootexit ? 0 : oH - h - 1;
    int hp = rootexit ? oH : h;   /* number of passed tickers */
    int absent = (g_kind == 2 && i == 2 && hp >= 1 && oj[hp - 1] == 1);
    int npres = hp - absent;
    for (int l = 0; l < npres; l++) { nchk_pass++; if (l >= nH || nent[l] != oent[l] - 6 + ((g_kind == 2 && i == 2 && l == hp - 1) ? 1 : 0)) { nf_pass++; if (getenv("DBG") && nf_pass < 8) { printf("PASSFAIL root %lld kind %d h %d oH %d i %lld l %d\n", root, g_kind, h, oH, i, l); for (int q=0;q<oH;q++) printf(" o(%lld,%lld)", oj[q], oent[q]); printf("\n"); for (int q=0;q<nH;q++) printf(" n(%lld,%lld)", nj[q], nent[q]); printf("\n"); } } }
    if (absent) nf_passabs++;
    int nfr = nH - above - toppres - npres; ll frmin = 1LL << 60;
    ll ref = rootexit ? (m - i) : oent[h];
    for (int l = npres; l < npres + nfr; l++) { ll r = nent[l] - ref; nfront++; if (nent[l] < frmin) frmin = nent[l];
        if (rootexit) { if (r < minrel_root) { minrel_root = r; minrel_root_root = root; } } else { if (r < minrel_front) { minrel_front = r; minrel_front_root = root; } } }
    ll newmin = 1LL << 60; long double sg = 0; for (int l = 0; l < nH; l++) if (nent[l] < newmin) newmin = nent[l];
    for (int l = 0; l < nH; l++) sg += powl(2.0L, (long double)(newmin - nent[l]));
    double lsig = nH ? (double)(2 - newmin) + (double)log2l(sg) : -1e9;
    ll rho = rootexit ? eV - (m - i) : -999999;
    if (BF) fprintf(BF, "B %lld W%d L%lld lp%.9f k%d h%d H%d i%lld rx%d Np%lld eV%lld nu%lld om%lld nm%lld fr%lld nfr%d rho%lld ls%.9f nH%d\n", root, W0, lam0, lphi, g_kind, h, oH, i, rootexit, calls_since, eV, nu0, oldmin, newmin, nfr ? frmin : -1, nfr, rho, lsig, nH);
    calls_since = 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: agFT_jump \"<V line>\" NROOT [QUIET]\n"); return 1; }
    ll nroot = atoll(argv[2]); int quiet = argc > 3 ? atoi(argv[3]) : 0; if (argc > 4) BF = fopen(argv[4], "w");
    { /* parse the start line */
        const char *s = argv[1]; char tk[64]; int off;
        if (sscanf(s, "V %lld n=%lld :%n", &root, &n_, &off) != 2) { printf("bad start line\n"); return 1; }
        s += off; npre = 0;
        while (sscanf(s, " %63s%n", tk, &off) == 1 && tk[0] != '|') {
            if (tk[0] == '3') pre[npre++] = D3(tk[2] - '0');
            else if (tk[0] == 'D') { ll p; int st; sscanf(tk, "D%lld.%d", &p, &st); pre[npre++] = Dp(p, st); }
            s += off;
        }
        s += off; char hex[1 << 16]; const char *vp = strstr(s, "nu="); if (!vp) return 1;
        sscanf(vp, "nu=%lld val=%65535s%n", &nu, hex, &off); vp += off;
        bz(&val); for (char *h = hex; *h; h++) { bshl(&val, 4); int d = *h <= '9' ? *h - '0' : *h - 'a' + 10; baddu(&val, (ull)d); }
        while (*vp == ' ') vp++;
        static const char *Wn[7][2] = { { "| $", "|b ?" }, { "| a1 $", "|b $" }, { "| a2 $", "|b a1 $" }, { "| a2 .1 a2 $", "|b a1 .1 a2 $" },
                                        { "| a1 .2 a2 $", "|b .2 a2 $" }, { "| a2 .1 a1 .1 a2 $", "|b a1 .1 a1 .1 a2 $" }, { "| a1 .2 a1 .1 a2 $", "|b .2 a1 .1 a2 $" } };
        Wc = -1; for (int a = 0; a < 7; a++) for (int b = 0; b < 2; b++) if (!strncmp(vp, Wn[a][b], strlen(Wn[a][b]))) Wc = a;
        if (Wc < 0) { printf("bad W\n"); return 1; }
    }
    /* bn globals start zeroed */
    printV(stdout);
    bn t = bnew(), g = bnew(), q = bnew(), th = bnew();
    int prevprinted = 1; ll nbirth = 0;
    char *pbuf = 0; size_t pz = 0;
    while (root < nroot) {
        ll m = (n_ - 1) / 3, eV;
        if (!walk(ent, &eV)) { printf("STOP walk root %lld\n", root); return 4; }
        /* threshold of the next special call */
        if (Wc == Wblank) { bpow2(&th, 2 * nu - 1); } else bpow2(&th, 2 * nu);
        /* largest jump t of clean calls: smallest t >= 0 with val + 2^e (2^(t+1) - 1) >= th; cap at the next multiple of 100 */
        bcpy(&g, &th); bsub(&g, &val);   /* val < th always */
        bcpy(&q, &g); { bn o = bnew(); bpow2(&o, eV); bsubu(&o, 1); badd(&q, &o); bfree(&o); } bshr(&q, eV);  /* ceil(g / 2^e) */
        ll tj = bbits(&q) - 1; if (tj < 0) tj = 0;
        ll lim = (root / 100 + 1) * 100 - root - 1; if (lim <= 0) lim = 1; if (tj > lim) tj = lim;
        if ((root + 1) % 100 == 0 && !prevprinted && !quiet) { printV(stdout); prevprinted = 1; }
        if (root + tj > nroot) tj = nroot - root;
        if (tj > 0) {
            bpow2(&t, eV + tj); { bn o = bnew(); bpow2(&o, eV); bsub(&t, &o); bfree(&o); } badd(&val, &t);
            n_ += 3 * tj; root += tj; if (calls_since >= 0) calls_since += tj;
            if (quiet && root % 100000 == 0) { printf("P %lld n=%lld nu=%lld births=%lld minmargin=%lld maxNact=%lld\n", root, n_, nu, nbirth, minhead, maxnact); fflush(stdout); }
            if (root % 100 == 0 && !quiet) { printV(stdout); prevprinted = 1; }
            else if ((root + 1) % 100 == 0 && !quiet) { printV(stdout); prevprinted = 1; }
            else prevprinted = 0;
            continue;
        }
        /* the special call itself */
        bpow2(&t, eV); bcpy(&g, &val); badd(&g, &t);   /* val + 2^e */
        { int isabs = 0; if (Wc == W11 || Wc == WEb || Wc == WEa) { bn c8 = bnew(); bpow2(&c8, 2 * nu + 1); isabs = bncmp(&g, &c8) < 0; bfree(&c8); }
          if (!quiet && !prevprinted && !isabs) printV(stdout); }
        int had = 1;
        if (Wc == Wblank) {
            bn cap4 = bnew(); bpow2(&cap4, 2 * nu);
            if (bncmp(&g, &cap4) >= 0) { printf("STOP EXT+RA root %lld\n", root); return 4; }
            bfree(&cap4);
            /* EXT (FO-1): the top digit 1 -> 2 borrow from the blank; it becomes the E_a pseudo-digit (2 or 3) */
            int top = bbit(&g, 2 * nu - 1) * 2 + bbit(&g, 2 * nu - 2);
            bmod2k(&g, 2 * (nu - 1)); bcpy(&val, &g); nu--; Wc = top == 2 ? WEa : WAEa; n_ += 3; cnt[5]++; if (calls_since >= 0) calls_since++;
        } else {
            bn cap4 = bnew(); bpow2(&cap4, 2 * nu);
            if (bncmp(&g, &cap4) < 0) { printf("STOP threshold root %lld\n", root); return 4; }
            bn cap8 = bnew(); bpow2(&cap8, 2 * nu + 1);
            if ((Wc == W11 || Wc == WEb || Wc == WEa) && bncmp(&g, &cap8) < 0) {   /* absorption (FO-2 / EH-4) */
                bsub(&g, &cap4); bcpy(&val, &g); Wc = Wc == W11 ? Wone : Wc == WEb ? WAEb : WAEa; n_ += 3; cnt[6]++; had = 0; if (calls_since >= 0) calls_since++;
            } else { hn_birth(m, eV); nbirth++; }
            bfree(&cap4); bfree(&cap8);
        }
        root++;
        if (!quiet && (had || root % 100 == 0)) { printV(stdout); prevprinted = 1; } else prevprinted = 0;
        if (quiet && root % 100000 == 0) { printf("P %lld n=%lld nu=%lld births=%lld minmargin=%lld maxNact=%lld\n", root, n_, nu, nbirth, minhead, maxnact); fflush(stdout); }
    }
    (void)pbuf; (void)pz;
    printf("HN above %lld/%lld fail, top %lld/%lld fail, passed %lld/%lld fail (absent D4 %lld), front %lld: min(front-ent_top) %lld (root %lld), min(rootfront-(m-i)) %lld (root %lld)\n",
           nf_above, nchk_above, nf_top, nchk_top, nf_pass, nchk_pass, nf_passabs, nfront, minrel_front, minrel_front_root, minrel_root, minrel_root_root);
    printf("WINDOWS %lld  min over windows of log2(4^(nu+1)) - bits(N_act+1): %lld bits (root %lld)  max bits(N_act) %lld (root %lld)\n", nwin, minhead, minhead_root, maxnact, maxnact_root);
    printf("ENU max over births of e_V - 2 nu = %lld (root %lld)\n", maxEnu, maxEnu_root);
    printf("END root=%lld n=%lld nu=%lld births=%lld CUT=%llu D1_S0_level0=%llu D1_S0_up=%llu D1_S_up=%llu EXT=%llu absorb=%llu\n",
           root, n_, nu, nbirth, cnt[0], cnt[1], cnt[2], cnt[3], cnt[5], cnt[6]);
    return 0;
}
