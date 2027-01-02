/* agHV_trace.c (agent HV, 2027-01-02): agHP_trace.c plus, with env RFILE, one U line and one R line (agGD_trace's
 * format "R root eV W lam phi62 hex(R)", R = 2^eV - (Cap - val), val before the birth) at every root-level exit, so that
 * agGD_sofic VALIDATE can measure the bottom deficit Delta at each exit.  U: seq root birth# eV nu A kappa H t g mprime,
 * t = top of the lowest RUN2 run above the lowest 1 g >= A + kappa (agHP (W2'')), -1 if none.
 * env R0ONLY=1: print the R line of the start state (eV from the prefix walk) and exit; env RFIRST=1: print the R line
 * at the first birth after the start and exit (the fill below height eV - 64 is frozen until then, AGGA TR-0).  Arithmetic unchanged.
 * original header follows */
/* agHP_trace.c (agent HP, 2027-01-02): agHO_trace.c plus S lines (env SFILE): at every birth the bulk action on val,
 * Z = (val' - floor(val / 2^sh)) mod 2^(2 nu'), sh = e_V - e_V' + 1, its longest period-2 interval and class, and the
 * 0110 statistics of val' and of val on that interval (shifted by sh).  Arithmetic unchanged.
 * original header follows */
/* agHO_trace.c (agent HO, 2027-01-02) = agFT_jump.c + X/B lines at births (root-level exit structure). Original: agFT_jump.c (agent FT, 2027-01-01): F15/F14 root-return orbit by arithmetic only, from end event to end event.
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
static ll g_lvl, g_i, g_H;
static void finish(word *w, int h, const bn *kh, ll i, bn *Dhi, int W2) { g_lvl = h; g_i = i; g_H = H;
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


static FILE *xf; static ll g_sig = -1;
static void prpre(FILE *f){ for (int i = 0; i < npre; i++) { if (pre[i].t == 3) fprintf(f, " 3.%d", pre[i].s); else fprintf(f, " D%lld.%d", pre[i].p, pre[i].s); } }
static void prlow(FILE *f, const bn *a, int nb){ /* bits nb-1..0 as a binary string */ for (int q = nb - 1; q >= 0; q--) fputc('0' + bbit(a, q), f); }
static ll lowest11(const bn *a){ ll nb = bbits(a); for (ll q = 0; q + 1 < nb; q++) if (bbit(a,q) && bbit(a,q+1)) return q; return -1; }
static ll lowest0(const bn *a){ ll q=0; while (bbit(a,q)) q++; return q; }

/* HO-1: composition of the climb windows Z -> 2^b floor(Z/2^a) + c  (a = j_l - 1, b = 2 sigma_(l+1) + 1) */
static ll hpG = -1, hv_mp = -1; static FILE *rf;
static ll hpT = -1, hp_n, hp_fail, hp_minmarg = 1LL<<60, hp_minmarg_root, hp_minpred = 1LL<<60, hp_nomatch;
static ll hoE, hoA, hoH2, hoH1, hoH; static ll ho_n, ho_bad, ho_maxd = -1, ho_minmarg = 1LL<<60, ho_minmarg_root, ho_w2fail;
static void ho_pre(ll m, ll eV) {
    int Hh = 0, ti[MAXS]; for (int i = npre - 1; i >= 0; i--) if (pre[i].t == 1) ti[Hh++] = i;
    ll E = 0, A = 0;
    for (int l = 0; l < Hh; l++) {
        ll a = jof(pre[ti[l]].p) - 1; int lo = l + 1 < Hh ? ti[l + 1] + 1 : 0; ll sig = ti[l] - lo; ll b = 2 * sig + 1;
        if (a >= E) { A += a - E; E = b; } else { E = b + E - a; }
    }
    hoE = E; hoA = A; hoH = Hh;
    { /* AGHP (W2''): lowest 1 at g >= A + kappa (kappa = bit length of H), then the first maximal run of 1s [b, t] with b >= g + 2, t >= b + 1 */
      ll kap = 0; while ((1LL << kap) <= Hh) kap++; ll top = 2 * nu; ll g = A + kap; while (g < top && !bbit(&val, g)) g++; hpG = g;
      hpT = -1; ll h = g + 2; while (h + 1 < top) { if (bbit(&val, h) && !bbit(&val, h - 1)) { ll t = h; while (t + 1 < top && bbit(&val, t + 1)) t++; if (t > h) { hpT = t; break; } h = t + 1; } else h++; } }
    /* two disjoint 0110 (upward: heights h..h+3 = 0,1,1,0) at h >= A + H + 2 */
    ll h = A + Hh + 2, found = 0; hoH1 = hoH2 = -1; ll top = 2 * nu;
    while (h + 3 < top && found < 2) {
        if (!bbit(&val, h) && bbit(&val, h + 1) && bbit(&val, h + 2) && !bbit(&val, h + 3)) { if (found == 0) hoH1 = h; else hoH2 = h; found++; h += 4; }
        else h++;
    }
}
/* at a root-level exit: check D_root >> E == floor((val - Cap)/2^A) - delta (mod 2^len) with small delta >= 0 */
static void ho_check(const bn *Droot, ll m, ll eV, ll iexit) {
    ll len = m - 1 - hoE; if (len <= 0) return;
    bn Z = bnew(); bpow2(&Z, 2 * nu + 8 + hoA + len); badd(&Z, &val);
    bn cap = bnew(); bpow2(&cap, 2 * nu); if (Wc == W11 || Wc == WEb || Wc == WEa) bshl(&cap, 1); bsub(&Z, &cap); bfree(&cap);
    bshr(&Z, hoA); bmod2k(&Z, len);
    bn Y = bnew(); bcpy(&Y, Droot); bshr(&Y, hoE); bmod2k(&Y, len);
    /* delta = (Z - Y) mod 2^len */
    bn d = bnew(); bpow2(&d, len); badd(&d, &Z); bsub(&d, &Y); bmod2k(&d, len);
    ll db = bbits(&d); ho_n++; if (db > ho_maxd) ho_maxd = db; if (db > 62 || (ll)blow(&d, 62) > hoH) ho_bad++;  /* HO-1: 0 <= q <= H */
    ll mprime = m + 1 - iexit; hv_mp = mprime;
    if (hoH2 >= 0) { ll marg = eV - 59 - hoH2; if (marg < ho_minmarg) { ho_minmarg = marg; ho_minmarg_root = root; }
        /* predicted m' >= eV - h2 - 2 */
        if (mprime < eV - hoH2 - 2) ho_w2fail++; }
    else ho_w2fail += 1000000;
    hp_n++; if (hpT < 0) hp_nomatch++; else { if (mprime < eV - hpT) hp_fail++; if (eV - 57 - hpT < hp_minmarg) { hp_minmarg = eV - 57 - hpT; hp_minmarg_root = root; } if (eV - hpT < hp_minpred) hp_minpred = eV - hpT; }
    if (xf) fprintf(xf, "P2 %lld mprime=%lld predpp=%lld eV=%lld A=%lld H=%lld\n", root, mprime, hpT >= 0 ? eV - hpT : -1, eV, hoA, hoH);
    if (xf) fprintf(xf, "Q %lld H=%lld E=%lld A=%lld off=%lld dbits=%lld h1=%lld h2=%lld mprime=%lld pred=%lld\n", root, hoH, hoE, hoA, eV - m + 1, db, hoH1, hoH2, mprime, hoH2 >= 0 ? eV - hoH2 - 2 : -1);
    bfree(&Z); bfree(&Y); bfree(&d);
}
static word W, W2s;
static ull cnt[16];
static ll maxEnu = -(1LL<<60), maxEnu_root;
static void birth_inner(ll m, ll eV) {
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
        if (rootfed) ho_check(&D, m, eV, i); if (xf && rootfed) { fprintf(xf, "X %lld RC m=%lld eV=%lld nu=%lld L=%lld l11=%lld D=", root, m, eV, nu, L, lowest11(&D)); prlow(xf, &D, 96); fprintf(xf, " pre:"); prpre(xf); fprintf(xf, "\n"); }
        bn Dhi = bnew(); bcpy(&Dhi, &D); bshr(&Dhi, L + 1);
        finish(&W, 0, &k, i, &Dhi, W2); bfree(&Dhi); cnt[0]++;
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
            if (lvl >= H) ho_check(&Dl, m, eV, L + 1 + b); if (xf && lvl >= H) { fprintf(xf, "X %lld %s m=%lld eV=%lld nu=%lld H=%d b=%lld L=%lld sigH=%lld D=", root, H==0?"RS0":"OS0", m, eV, nu, H, b, L, g_sig); prlow(xf, &Dl, 96); fprintf(xf, " pre:"); prpre(xf); fprintf(xf, "\n"); }
            bn Dhi = bnew(); bcpy(&Dhi, &Dl); bshr(&Dhi, i);
            finish(&W, (int)lvl, &kl, i, &Dhi, W2); bfree(&Dhi); cnt[lvl == 0 ? 1 : 2]++;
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
        ll sig = pidx - lo; g_sig = sig;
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
            if (up >= H) ho_check(&Du, m, eV, L0 + 1); if (xf && up >= H) { fprintf(xf, "X %lld OS m=%lld eV=%lld nu=%lld H=%d L0=%lld sigH=%lld D=", root, m, eV, nu, H, L0, sig); prlow(xf, &Du, 96); fprintf(xf, " pre:"); prpre(xf); fprintf(xf, "\n"); }
            bn Dhi = bnew(); bcpy(&Dhi, &Du); bshr(&Dhi, i);
            finish(&W, up, &ku, i, &Dhi, W2); bfree(&Dhi); cnt[3]++;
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


static FILE *bf;
static void birth0(ll m, ll eV) {
    ull c0[4]; for (int q = 0; q < 4; q++) c0[q] = cnt[q];
    int Hh = 0, tj[8]; ll tp = -1; int ts = 0; for (int i = npre - 1; i >= 0 && Hh < 8; i--) if (pre[i].t == 1) { tj[Hh++] = jof(pre[i].p); if (tp < 0) { tp = pre[i].p; ts = pre[i].s; } }
    int nd3below = 0; /* D3 digits between the lowest ticker and V: none by construction */
    ll l11 = lowest11(&val); ll l0 = lowest0(&val);
    char buf[512]; int o = 0;
    if (bf) { o += sprintf(buf + o, "B %lld m=%lld eV=%lld nu=%lld W=%d npre=%d H=%d j0=%d s0=%d l11=%lld v=", root, m, eV, nu, Wc, npre, Hh, Hh ? tj[0] : -1, ts, l11);
      for (int q = 127; q >= 0; q--) buf[o++] = '0' + bbit(&val, q); buf[o] = 0; }
    ho_pre(m, eV);
    birth_inner(m, eV);
    if (bf) { int k = -1; for (int q = 0; q < 4; q++) if (cnt[q] != c0[q]) k = q; fprintf(bf, "%s k=%d h=%lld i=%lld\n", buf, k, g_lvl >= g_H ? 99LL : g_lvl, g_i); }
}

static FILE *sf;
static int p2cls(const bn *Z, ll lo) { return bbit(Z, lo + 1) * 2 + bbit(Z, lo); }
/* 0110 stats of a on heights [lo, hi] (pattern bits h..h+3 inside): count, longest 0110-free stretch (in bits) */
static void st0110(const bn *a, ll off, ll lo, ll hi, ll *cnt, ll *mxfree, ll *mxat) {
    *cnt = 0; *mxfree = 0; *mxat = -1; if (hi - lo < 3) { *mxfree = hi - lo + 1 > 0 ? hi - lo + 1 : 0; *mxat = lo; return; }
    ll start = lo;  /* current stretch starts at start; an occurrence at h ends stretches: free stretch = [start, h+2] */
    for (ll h = lo; h + 3 <= hi; h++) {
        if (!bbit(a, h + off) && bbit(a, h + 1 + off) && bbit(a, h + 2 + off) && !bbit(a, h + 3 + off)) {
            (*cnt)++; ll len = h + 2 - start + 1; if (len > *mxfree) { *mxfree = len; *mxat = start; } start = h + 1; } }
    ll len = hi - start + 1; if (len > *mxfree) { *mxfree = len; *mxat = start; }
}
static void hp_after(const bn *vb, ll nub, ll eVb, int kind, ll iexit, ll lvl) {
    ll entx[MAXS], eVp; if (!walk(entx, &eVp)) return;
    ll sh = eVb - eVp + 1; ll NB = 2 * nu;
    bn s = bnew(); bcpy(&s, vb); if (sh >= 0) bshr(&s, sh); else bshl(&s, -sh);
    bn Z = bnew(); bpow2(&Z, NB + 8); badd(&Z, &val); bmod2k(&s, NB + 8); bsub(&Z, &s); bmod2k(&Z, NB);
    /* longest period-2 interval of Z within [0, NB) */
    ll blo = 0, bhi = -1, cur = 0, nbad = 0;
    for (ll h = 0; h + 2 < NB; h++) { if (bbit(&Z, h) == bbit(&Z, h + 2)) { if (h - cur + 2 > bhi - blo) { blo = cur; bhi = h + 2; } } else { cur = h + 1; nbad++; } }
    int cls = bhi > blo ? p2cls(&Z, blo) : -1;   /* bits (blo+1, blo): 0=pi_0, 1=01 (pi_a at even start), 2=10, 3=pi_1 */
    if (cls == 1 || cls == 2) cls = ((blo & 1) ? 3 - cls : cls);  /* normalise to phase of height 0: 1 = ...0101 (pi_a), 2 = ...1010 (pi_b) */
    ll lo = blo + 4, hi = bhi - 4; if (hi > eVp - 56) hi = eVp - 56;
    ll ca, fa, fat, cb, fb, fbt; st0110(&val, 0, lo, hi, &ca, &fa, &fat);
    ll lob = lo + sh, hib = hi + sh; if (lob < 0) lob = 0; ll cb2; (void)cb2;
    st0110(vb, 0, lob, hib, &cb, &fb, &fbt);
    ll cg, fg, fgt; st0110(&val, 0, 64, eVp - 56, &cg, &fg, &fgt);
    fprintf(sf, "S %lld kind=%d i=%lld lvl=%lld sh=%lld eV=%lld eVp=%lld nu=%lld p2=[%lld,%lld] cls=%d nonp2=%lld after:cnt=%lld free=%lld@%lld before:cnt=%lld free=%lld@%lld glob:cnt=%lld free=%lld@%lld\n",
        root, kind, iexit, lvl, sh, eVb, eVp, nu, blo, bhi, cls, nbad, ca, fa, fat, cb, fb, fbt, cg, fg, fgt);
    bfree(&s); bfree(&Z);
}
static ull topfrac(const bn *x, ll e) { /* floor(x * 2^62 / 2^e) as a 64-bit value (x < 2^(e+2)); agGD_trace verbatim */
    bn t = bnew(); bcpy(&t, x); if (e >= 62) bshr(&t, e - 62); else bshl(&t, 62 - e); ull r = t.n ? t.w[0] : 0; if (t.n > 1) r = ~0ULL; bfree(&t); return r; }
static ll hv_nb, hv_seq;
static void hv_rline(FILE *f, ll eV) {
    bn c = bnew(); capc(&c); bn R = bnew(); bpow2(&R, eV); bsub(&R, &c); ull ph = topfrac(&c, eV);
    fprintf(f, "R %lld %lld %d %lld %llx ", root, eV, Wc, eV - 2 * nu, ph);
    ll nd = (eV + 3) / 4; for (ll q = nd - 1; q >= 0; q--) { int h = bbit(&R, 4 * q) | bbit(&R, 4 * q + 1) << 1 | bbit(&R, 4 * q + 2) << 2 | bbit(&R, 4 * q + 3) << 3; fputc("0123456789abcdef"[h], f); }
    fputc('\n', f); bfree(&R); bfree(&c); }
static void birth(ll m, ll eV) {
    char *rb = 0; size_t rz = 0; FILE *mf = 0; if (rf) { mf = open_memstream(&rb, &rz); hv_rline(mf, eV); fclose(mf); }
    if (getenv("RFIRST")) { hv_rline(stdout, eV); exit(0); }
    ll n0 = hp_n; hv_nb++;
    bn vb = bnew(); bcpy(&vb, &val); ll nub = nu; ull c1[4]; for (int q = 0; q < 4; q++) c1[q] = cnt[q];
    birth0(m, eV);
    if (sf) { int k = -1; for (int q = 0; q < 4; q++) if (cnt[q] != c1[q]) k = q; hp_after(&vb, nub, eV, k, g_i, g_lvl >= g_H ? 99LL : g_lvl); }
    bfree(&vb);
    if (rf && hp_n > n0) { ll kap = 0; while ((1LL << kap) <= hoH) kap++;
        fprintf(rf, "U %lld %lld %lld %lld %lld %lld %lld %lld %lld %lld %lld\n", hv_seq++, root, hv_nb, eV, nu, hoA, kap, hoH, hpT, hpG, hv_mp); fputs(rb, rf); }
    free(rb);
}
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: agFT_jump \"<V line>\" NROOT [QUIET]\n"); return 1; }
    ll nroot = atoll(argv[2]); int quiet = argc > 3 ? atoi(argv[3]) : 0; if (argc > 4) xf = fopen(argv[4], "w"); if (argc > 5) bf = fopen(argv[5], "w"); if (getenv("SFILE")) sf = fopen(getenv("SFILE"), "w"); if (getenv("RFILE")) rf = fopen(getenv("RFILE"), "w");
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
    if (getenv("R0ONLY")) { ll ent0[MAXS], e0; if (!walk(ent0, &e0)) { printf("walk fails\n"); return 1; } hv_rline(stdout, e0); return 0; }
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
            n_ += 3 * tj; root += tj;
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
            bmod2k(&g, 2 * (nu - 1)); bcpy(&val, &g); nu--; Wc = top == 2 ? WEa : WAEa; n_ += 3; cnt[5]++;
        } else {
            bn cap4 = bnew(); bpow2(&cap4, 2 * nu);
            if (bncmp(&g, &cap4) < 0) { printf("STOP threshold root %lld\n", root); return 4; }
            bn cap8 = bnew(); bpow2(&cap8, 2 * nu + 1);
            if ((Wc == W11 || Wc == WEb || Wc == WEa) && bncmp(&g, &cap8) < 0) {   /* absorption (FO-2 / EH-4) */
                bsub(&g, &cap4); bcpy(&val, &g); Wc = Wc == W11 ? Wone : Wc == WEb ? WAEb : WAEa; n_ += 3; cnt[6]++; had = 0;
            } else { birth(m, eV); nbirth++; }
            bfree(&cap4); bfree(&cap8);
        }
        root++;
        if (!quiet && (had || root % 100 == 0)) { printV(stdout); prevprinted = 1; } else prevprinted = 0;
        if (quiet && root % 100000 == 0) { printf("P %lld n=%lld nu=%lld births=%lld minmargin=%lld maxNact=%lld\n", root, n_, nu, nbirth, minhead, maxnact); fflush(stdout); }
    }
    (void)pbuf; (void)pz;
    printf("WINDOWS %lld  min over windows of log2(4^(nu+1)) - bits(N_act+1): %lld bits (root %lld)  max bits(N_act) %lld (root %lld)\n", nwin, minhead, minhead_root, maxnact, maxnact_root);
    printf("HO1 rootexits=%lld delta_bits_max=%lld q_gt_H=%lld W2_pred_fail=%lld min_margin(eV-59-h2)=%lld at root %lld\n", ho_n, ho_maxd, ho_bad, ho_w2fail, ho_minmarg, ho_minmarg_root);
    printf("HP2 rootexits=%lld no_pattern=%lld mprime_below_pred=%lld min_pred_mprime(eV-t)=%lld min_margin(eV-57-t)=%lld at root %lld\n", hp_n, hp_nomatch, hp_fail, hp_minpred, hp_minmarg, hp_minmarg_root);
    printf("ENU max over births of e_V - 2 nu = %lld (root %lld)\n", maxEnu, maxEnu_root);
    printf("END root=%lld n=%lld nu=%lld births=%lld CUT=%llu D1_S0_level0=%llu D1_S0_up=%llu D1_S_up=%llu EXT=%llu absorb=%llu\n",
           root, n_, nu, nbirth, cnt[0], cnt[1], cnt[2], cnt[3], cnt[5], cnt[6]);
    return 0;
}
