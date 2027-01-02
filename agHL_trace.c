/* agHL_trace.c (agent HL, 2027-01-02): agFY_trace.c plus, at every birth, the FY-1 error bound of AGHL §2
 * (CUT: |E_Y| <= 1.07*2^(K-1) + 2;  D'1: |E_Y - 1| <= 0.6*2^rho + 2.01*2^e_V*Sigma_h, Sigma_h <= 4*npass*2^-ment_pass;
 * merges add < 4^mu, i.e. < 1 in units of 4^nu_Y) compared with the exact E of the E line.  Arithmetic unchanged.
 * agFY_trace.c (agent FY, 2027-01-01): agFW_climb.c plus one T line per birth (W, Lambda = e_V - 2nu, branch,
 * phi = c/2^e_V and the next root return's W', Lambda', v' = val/4^nu), to test the transfer law FY-1 of AGFY.
 * The arithmetic is unchanged.  Original header follows.
 * agFW_climb.c (agent FW, 2027-01-01): agFT_jump.c with one record line per D'1 birth (REC ...), for the
 * (M#)/(IR)/(R0) analysis of AGFW.  The arithmetic is agFT_jump.c unchanged; only bookkeeping and output are added.
 * Original header of agFT_jump.c:
 * agFT_jump.c (agent FT, 2027-01-01): F15/F14 root-return orbit by arithmetic only, from end event to end event.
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
static char r_pre[512]; static ll r_fsum, r_fmax, r_top4, nviol; static ll r_nu0, r_sigH, r_wsp, r_g2; static int r_W0; static ll r_top, r_cf, r_irrb, r_nb, r_head, r_irmin, r_irroot, r_irrb, r_dyr, r_lv, r_star, r_bD; static char r_lev[4096]; static int r_on;
static void finish(word *w, int h, const bn *kh, ll i, bn *Dhi, int W2) {
    if (inwin) { /* end of the D'1 window: N_act = ticks that reached V' during the window; headroom = 2*len - bits(V') */
        bn na = bnew(); bcpy(&na, &w->tail); bsub(&na, &Y0v); ll nb = bbits(&na); baddu(&na, 1); ll head = 2 * glen - bbits(&na); bsubu(&na, 1);
        r_nb = nb; r_head = head;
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
    if (Wc == Wblank && topdig() >= 2) { printf("STOP EXT-top after a birth, root %lld\n", root); exit(3); }   /* agFW: domain check */
}

static ull topfrac(const bn *x, ll e) { /* floor(x * 2^62 / 2^e) as a 64-bit value (x < 2^(e+2)) */
    bn t = bnew(); bcpy(&t, x); if (e >= 62) bshr(&t, e - 62); else bshl(&t, 62 - e); ull r = t.n ? t.w[0] : 0; if (t.n > 1) r = ~0ULL; bfree(&t); return r; }
static FILE *tout;
static long hl_n[4], hl_viol[4]; static double hl_max[4] = {-1e300, -1e300, -1e300, -1e300}, hl_maxlbe[4] = {-1e300, -1e300, -1e300, -1e300}; static ll hl_maxroot[4], hl_maxlbe_root[4];
static word W, W2s; static FILE *recout;
static ll hl_rho, hl_mentp, hl_npass, hl_K; static int hl_type;
static int g_br, g_wr, g_rootx; static ll g_b, g_L, g_lv, g_j, g_bD; static bn g_c;
static ull cnt[16]; static ll g_maxfsum, g_maxfsum_root;
static ll maxEnu = -(1LL<<60), maxEnu_root;
static void birth(ll m, ll eV) {
    r_on = 0;
    { if (eV - 2 * nu > maxEnu) { maxEnu = eV - 2 * nu; maxEnu_root = root; } }
    bn c = bnew(); capc(&c);
    r_nu0 = nu; r_W0 = Wc;
    { bn t = bnew(); bcpy(&t, &val); if (2 * nu >= 48) bshr(&t, 2 * nu - 48); else bshl(&t, 48 - 2 * nu); r_top = biszero(&t) ? 0 : (ll)blow(&t, 62); bfree(&t); }
    { int q = 0; r_pre[0] = 0; for (int i = 0; i < npre && q < 400; i++) q += snprintf(r_pre + q, 512 - q, pre[i].t == 3 ? "3.%d," : "D%lld.%d,", pre[i].t == 3 ? (ll)pre[i].s : pre[i].p, pre[i].s); }
    { bn t = bnew(); bcpy(&t, &c); bshl(&t, 48); bshr(&t, eV); r_cf = biszero(&t) ? 0 : (ll)blow(&t, 62); bfree(&t); }
    H = 0; for (int i = npre - 1; i >= 0; i--) if (pre[i].t == 1) tick_idx[H++] = i;
    int rootfed = H == 0;
    ll j = rootfed ? m : jof(pre[tick_idx[0]].p);
    g_j = j; bcpy(&g_c, &c);
    /* k = ceil(c/B), D = kB - c, B = 2^(j-1) */
    bn k = bnew(); bcpy(&k, &c); { bn t = bnew(); bpow2(&t, j - 1); badd(&k, &t); bfree(&t); } bsubu(&k, 1); bshr(&k, j - 1);
    bn D = bnew(); bcpy(&D, &k); bshl(&D, j - 1); bsub(&D, &c);
    g_bD = bbits(&D);
    W.ns = 0; bz(&W.tail);
    if (bbit(&D, 0)) {                         /* ---- FT-1: CUT ---- */
        ll L = lowrun(&D), i = L + 1, K = L - 1, s = nu + 1; int W2 = Wafter(K == 0);
        g_br = K == 0 ? 0 : 1; g_wr = Wrule; g_rootx = rootfed; g_b = -1; g_L = L; g_lv = 0; hl_type = 0; hl_K = K; hl_rho = L; hl_npass = 0;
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
        finish(&W, 0, &k, i, &Dhi, W2); bfree(&Dhi); cnt[0]++;
        bfree(&c); bfree(&k); bfree(&D); return;
    }
    /* ---- D'1: V -> D3.1 D3.0^nu [D3.3 if W_rule = 1011] ---- */
    int W2 = Wafter(0); g_br = 2; g_wr = Wrule; g_rootx = 0; g_b = -1; g_L = -1; g_lv = -1; hl_npass = 0; hl_mentp = 1LL << 60;
    W.ns = 0; W.tlen = nu + 1 + (Wrule == 1); bset(&W.tail, 1);
    if (Wrule == 1) { bn t = bnew(); bset(&t, 3); bshl(&t, 2 * (nu + 1)); badd(&W.tail, &t); bfree(&t); }
    bcpy(&Y0v, &W.tail); inwin = 1; glen = nu + 1;
    r_on = 1; r_fsum = 0; r_fmax = -1; r_top4 = -1; r_sigH = -1; r_wsp = -1; r_g2 = -1; r_irmin = -(1LL << 40); r_irroot = -1; r_irrb = -1; r_dyr = -1; r_star = 0; r_lev[0] = 0; r_bD = bbits(&D);
    ll lvl = 0; bn Dl = bnew(); bcpy(&Dl, &D); bn kl = bnew(); bcpy(&kl, &k); ll jl = j;
    bn climb = bnew(); ll L;
    for (;;) {
        ll b = firstrun2(&Dl, jl - 1, &L, &climb);
        if (b >= 0) {   /* exit S0 at run (b, L) of this level: FT-2 */
            bn t = bnew(); bpow2(&t, b - 1); badd(&climb, &t); bfree(&t);
            if (wodo(&W, &climb)) { printf("STOP ovf-climb root %lld (M# fails here)\n", root); exit(4); }
            ll i = L + 1 + b, Kp = L - 2, mu = b + 1;
            { ll Eh = lvl == 0 ? eV : (lvl >= H ? m - 1 : ent[tick_idx[lvl]] + jl - 2); hl_type = 1; hl_K = Kp; hl_rho = b + L + eV - Eh; }
            r_lv = lvl; if (lvl >= H) r_dyr = (jl - 2) - (b + 1);
            g_lv = lvl; if (lvl >= H) { g_rootx = 1; g_b = b; g_L = L; }
            { char t[64]; snprintf(t, 64, " S0:%lld,%lld,bD%d/%lld", b, L, bbits(&Dl), jl - 1); strncat(r_lev, t, 4000 - strlen(r_lev)); }
            if (Kp == 0) { dg two[2] = { D3(3), Dp(3 * mu - 2, 0) }; wprepend(&W, two, 2); }
            else { dg x = DX(3 * mu - 2, 0); wprepend(&W, &x, 1); bn t2 = bnew(); bpow2(&t2, Kp - 1);
                   if (wodo(&W, &t2)) { printf("STOP ovf-c3 root %lld\n", root); exit(4); } bfree(&t2);
                   dg nd = newdig(Kp); wprepend(&W, &nd, 1); }
            bn Dhi = bnew(); bcpy(&Dhi, &Dl); bshr(&Dhi, i);
            finish(&W, (int)lvl, &kl, i, &Dhi, W2); bfree(&Dhi); cnt[lvl == 0 ? 1 : 2]++;
            break;
        }
        if (lvl >= H) { printf("STOP DY-R root %lld\n", root); exit(4); }
        { int pidx0 = tick_idx[lvl]; ll jt0 = jof(pre[pidx0].p); if (jt0 >= 2 && bbit(&Dl, jt0 - 2)) r_star++;
          char t[64]; snprintf(t, 64, " P:j%lld,bD%d", jt0, bbits(&Dl)); strncat(r_lev, t, 4000 - strlen(r_lev)); }
        /* all runs single: C1 = 2*D_l (the climb reaches the top), then ticker lvl becomes Omega (FT-3) */
        { bn t = bnew(); bcpy(&t, &Dl); bshl(&t, 1); if (wodo(&W, &t)) { printf("STOP ovf-c1 root %lld (M# fails here)\n", root); exit(4); } bfree(&t); }
        int pidx = tick_idx[lvl]; ll p = pre[pidx].p; ll jt = jof(p); int sl = pre[pidx].s;
        bn y = bnew(); bcpy(&y, &kl); bshl(&y, 1); baddu(&y, (ull)sl); bsubu(&y, 1);
        { bn t2 = bnew(); bcpy(&t2, &y); baddu(&t2, 2); bn in = bnew(); bpow2(&in, ent[pidx]);
          if (bncmp(&t2, &in) > 0) { printf("STOP IR-level root %lld\n", root); exit(4); }
          { /* agFW Lemma FW-IR check: f = (y+2)/2^ent <= c/2^eV + sum_{levels so far} 4/2^ent   (units 2^-48, rounded up) */
            bn f = bnew(); bcpy(&f, &t2); bshl(&f, 48); bshr(&f, ent[pidx]); ll f48 = bbits(&f) > 62 ? (1LL << 62) : (ll)blow(&f, 62); bfree(&f);
            ll e = ent[pidx]; r_fsum += e >= 46 ? 1 : (4LL << (48 - e)); if (f48 > r_fmax) r_fmax = f48; hl_npass++; if (e < hl_mentp) hl_mentp = e;
            if (f48 > r_cf + r_fsum + 1) { printf("VIOL FW-IR root %lld level %lld f48 %lld cf48 %lld sum %lld\n", root, lvl, f48, r_cf, r_fsum); nviol++; }
            if (lvl + 1 >= H) { /* the top ticker: (R0) by FW-R0 if y+2 < 2^(ent-2) or w_H dense */
              bn q = bnew(); bpow2(&q, ent[pidx] - 2); r_top4 = bncmp(&t2, &q) < 0; bfree(&q); } }
          { bn g = bnew(); bcpy(&g, &in); bsub(&g, &t2); ll sl = biszero(&g) ? 1LL<<20 : ent[pidx] - bbits(&g); if (sl > r_irmin) r_irmin = sl; bfree(&g); } bfree(&t2); bfree(&in); }
        int up = (int)lvl + 1; int lo = up < H ? tick_idx[up] + 1 : 0;
        ll sig = pidx - lo;
        bn wv = bnew(); for (int q = pidx - 1; q >= lo; q--) { if (pre[q].t != 3) { printf("STOP block\n"); exit(2); } bshl(&wv, 2); baddu(&wv, (ull)pre[q].s); }
        bn x = bnew(); bcpy(&x, &y); bshl(&x, 2 * sig); bsub(&x, &wv); { bn t = bnew(); bpow2(&t, 2 * sig + 1); badd(&x, &t); bfree(&t); }
        ll ju, Bu_e; if (up < H) { ju = jof(pre[tick_idx[up]].p); } else { ju = m; }
        Bu_e = ju - 1;
        if (up >= H) { bn t = bnew(); bpow2(&t, Bu_e); if (bncmp(&x, &t) > 0) { printf("STOP IR root %lld\n", root); exit(4); } { bn g = bnew(); bcpy(&g, &t); bsub(&g, &x); r_irroot = biszero(&g) ? 1LL<<20 : Bu_e - bbits(&g); r_irrb = bbits(&g); bfree(&g); } bfree(&t); }
        { char t[64]; snprintf(t, 64, " s%lld", sig); strncat(r_lev, t, 4000 - strlen(r_lev)); }
        if (up >= H) { r_sigH = sig; r_wsp = 1; for (ll q = 0; q + 1 < 2 * sig; q++) if (bbit(&wv, q) && bbit(&wv, q + 1)) { r_wsp = 0; break; } }
        bn ku = bnew(); bcpy(&ku, &x); { bn t = bnew(); bpow2(&t, Bu_e); badd(&ku, &t); bfree(&t); } bsubu(&ku, 1); bshr(&ku, Bu_e);
        bn Du = bnew(); bcpy(&Du, &ku); bshl(&Du, Bu_e); bsub(&Du, &x);
        if (up >= H) r_g2 = bbit(&Du, Bu_e - 1) * 2 + bbit(&Du, Bu_e - 2);
        /* the Omega.0 raw read: DY-0 sends 2^(j-2) ticks into W_l (0 for D4) */
        if (jt >= 2) { bn t = bnew(); bpow2(&t, jt - 2); if (wodo(&W, &t)) { printf("STOP ovf-dy0 root %lld (M# fails here)\n", root); exit(4); } bfree(&t); }
        ll uq = p - 3;
        if (bbit(&Du, 0)) {   /* exit S at x_up (DY-1) */
            ll L0 = lowrun(&Du), i = L0 + 1, K = L0 - 1;
            { ll Eh = up >= H ? m - 1 : ent[tick_idx[up]] + jof(pre[tick_idx[up]].p) - 2; hl_type = 2; hl_K = K; hl_rho = L0 + eV - Eh; }
            g_lv = up; if (up >= H) { g_rootx = 2; g_b = -1; g_L = L0; }
            r_lv = up; { char t[64]; snprintf(t, 64, " S:%lld,bD%d/%lld", L0, bbits(&Du), Bu_e); strncat(r_lev, t, 4000 - strlen(r_lev)); }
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
    if (r_fsum > g_maxfsum) { g_maxfsum = r_fsum; g_maxfsum_root = root; }
    bfree(&c); bfree(&k); bfree(&D); bfree(&Dl); bfree(&kl); bfree(&climb);
    if (r_on && recout) fprintf(recout, "REC %lld nu=%lld nu1=%lld m=%lld eV=%lld H=%d lv=%lld nb=%lld head=%lld ir=%lld irr=%lld irrb=%lld dyr=%lld star=%lld bD0=%lld/%lld cf=%lld top=%llx W=%s pre=%s sigH=%lld wsp=%lld g2=%lld fmax=%lld top4=%lld |%s\n",
        root, r_nu0, nu, m, eV, H, r_lv, r_nb, r_head, r_irmin, r_irroot, r_irrb, r_dyr, r_star, r_bD, j - 1, r_cf, r_top, WNAME[r_W0], r_pre, r_sigH, r_wsp, r_g2, r_fmax, r_top4, r_lev);
    r_on = 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: agFT_jump \"<V line>\" NROOT [QUIET]\n"); return 1; }
    ll nroot = atoll(argv[2]); int quiet = argc > 3 ? atoi(argv[3]) : 0;
    if (argc > 4 && strcmp(argv[4], "-")) recout = fopen(argv[4], "w");
    if (argc > 5) tout = fopen(argv[5], "w");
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
        if (bncmp(&val, &th) >= 0) { printf("STOP val >= threshold at root %lld\n", root); return 4; }   /* agFW: domain check */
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
            } else {
                int W0 = Wc; ll lam = eV - 2 * nu; ull ph;
                { bn cc = bnew(); bpow2(&cc, 2 * nu); if (Wc == W11 || Wc == WEb || Wc == WEa) bshl(&cc, 1); bsub(&cc, &val); ph = topfrac(&cc, eV); bfree(&cc); }
                birth(m, eV); nbirth++;
                if (tout) { ll en2[1]; (void)en2; ll eV2; static ll ent2[MAXS];
                    ll m2 = (n_ - 1) / 3, e = m2 - 1; int ok = 1;
                    for (int ii = 0; ii < npre; ii++) { ent2[ii] = e; if (pre[ii].t == 3) { if (e < 2) ok = 0; e -= 2; } else { if (e < 1) ok = 0; e += jof(pre[ii].p) - 2; } }
                    eV2 = e; ull v62 = topfrac(&val, 2 * nu);
                    /* FY-1 error in V'-ticks: E = val' - vinit*4^nu' - R*2^(eV2-1-eV), R = 2^eV - c; print sign and log2|E| (x 2^-sh) */
                    { ll sh = eV - eV2 + 1, sa = sh > 0 ? sh : 0, sb = sh < 0 ? -sh : 0; bn A = bnew(), B = bnew(); bcpy(&A, &val); bshl(&A, sa);
                      bn vi = bnew(); bpow2(&vi, 2 * nu);
                      if (g_br == 0) { if (g_wr == 2) { bshr(&vi, 2); }   /* 1/6 = (1/4)(2/3) */
                                       { bn t3 = bnew(); bcpy(&t3, &vi); bshl(&t3, 1); bz(&vi); /* floor(t3/3) */
                                         ull r = 0; for (int q = t3.n - 1; q >= 0; q--) { unsigned __int128 cur = ((unsigned __int128)r << 64) | t3.w[q]; t3.w[q] = (ull)(cur / 3); r = (ull)(cur % 3); } btrim(&t3); bcpy(&vi, &t3); bfree(&t3); } }
                      else if (g_wr == 1) { bn t3 = bnew(); bcpy(&t3, &vi); bshr(&t3, 2); bz(&vi); badd(&vi, &t3); badd(&vi, &t3); badd(&vi, &t3); bfree(&t3); }
                      else bz(&vi);
                      bshl(&vi, sa); bpow2(&B, eV); bsub(&B, &g_c); bshl(&B, sb); badd(&B, &vi);   /* B = R*2^sb + vinit*2^sa */
                      int sg = bncmp(&A, &B); ll eb;
                      if (sg >= 0) { bsub(&A, &B); eb = bbits(&A) - sa; } else { bsub(&B, &A); eb = bbits(&B) - sa; }
                      ll sj = 0, mine = 1LL << 60; for (int ii = 0; ii < npre; ii++) if (pre[ii].t == 1) { sj += jof(pre[ii].p); if (ent2[ii] < mine) mine = ent2[ii]; }
                      fprintf(tout, "E %lld %d %lld %lld %lld %lld %lld %lld %lld %d %lld %lld %lld\n", root, sg, eb, 2 * nu, g_j, g_L, g_bD, g_br == 2 ? r_nb : -1, sh, g_rootx, sj, mine, eV2);
                      { /* agent HL: the AGHL §2 bound, in log2 of epsilon = E / 4^nu' */
                        int wr = g_wr; ll nuY = hl_type == 0 ? r_nu0 + 2 + (hl_K == 0 ? (wr == 2) : (wr == 1)) : r_nu0 + 1 + (wr == 1);
                        double lb;
                        if (hl_type == 0) lb = log2(1.07 * ldexp(1.0, (int)hl_K - 1) + 3.0);
                        else { double t1 = log2(0.6) + (double)hl_rho, t3 = log2(3.0), mx = t1 > t3 ? t1 : t3, t2 = -1e300;
                               if (hl_npass > 0) { t2 = (double)lam + 2.0 * (double)r_nu0 + log2(2.01 * 4.0 * (double)hl_npass) - (double)hl_mentp; if (t2 > mx) mx = t2; }
                               lb = mx + log2(exp2(t1 - mx) + exp2(t3 - mx) + (hl_npass > 0 ? exp2(t2 - mx) : 0.0)); }
                        double lbe = lb - 2.0 * (double)nuY, le = (double)eb - 1.0 - 2.0 * (double)nu;   /* |E| >= 2^(eb-1) */
                        int ty = hl_type == 0 ? 0 : (g_rootx ? 3 : (g_lv == 0 ? 1 : 2));
                        hl_n[ty]++; if (le - lbe > hl_max[ty]) { hl_max[ty] = le - lbe; hl_maxroot[ty] = root; }
                        if (le > lbe + 1e-9) { hl_viol[ty]++; if (hl_viol[ty] <= 3) printf("HLVIOL root %lld type %d rho %lld K %lld eb %lld 2nu' %lld lbe %.2f\n", root, ty, hl_rho, hl_K, eb, 2 * nu, lbe); }
                        if (root >= 1000 && lbe > hl_maxlbe[ty]) { hl_maxlbe[ty] = lbe; hl_maxlbe_root[ty] = root; } }
                      bfree(&A); bfree(&B); bfree(&vi); }
                    fprintf(tout, "T %lld %d %lld %d %d %d %llx %d %lld %llx %d %lld %lld %lld %d %d\n", root, W0, lam, g_br, g_wr, g_rootx, ph, Wc, eV2 - 2 * nu, v62, ok, g_b, g_L, g_lv, H, npre);
                }
            }
            bfree(&cap4); bfree(&cap8);
        }
        root++;
        if (!quiet && (had || root % 100 == 0)) { printV(stdout); prevprinted = 1; } else prevprinted = 0;
        if (quiet && root % 100000 == 0) { printf("P %lld n=%lld nu=%lld births=%lld minmargin=%lld maxNact=%lld\n", root, n_, nu, nbirth, minhead, maxnact); fflush(stdout); }
    }
    (void)pbuf; (void)pz;
    printf("WINDOWS %lld  min over windows of log2(4^(nu+1)) - bits(N_act+1): %lld bits (root %lld)  max bits(N_act) %lld (root %lld)\n", nwin, minhead, minhead_root, maxnact, maxnact_root);
    printf("FW-IR violations %lld\n", nviol);
    { static const char *tn[4] = {"CUT", "D'1 exit level 0", "D'1 exit mid level", "D'1 exit root level"};
      for (int q = 0; q < 4; q++) printf("HL %-20s births %ld  bound violations %ld  max(log2|eps| - log2 bound) %.2f (root %lld)  max log2 bound after root 1000 %.1f (root %lld)\n",
                                          tn[q], hl_n[q], hl_viol[q], hl_max[q], hl_maxroot[q], hl_maxlbe[q], hl_maxlbe_root[q]); }
    printf("FY max over D'1 climbs of sum 4*2^-ent (units 2^-48) = %lld (= %.3e) root %lld\n", g_maxfsum, (double)g_maxfsum / 281474976710656.0, g_maxfsum_root);
    printf("ENU max over births of e_V - 2 nu = %lld (root %lld)\n", maxEnu, maxEnu_root);
    printf("END root=%lld n=%lld nu=%lld births=%lld CUT=%llu D1_S0_level0=%llu D1_S0_up=%llu D1_S_up=%llu EXT=%llu absorb=%llu\n",
           root, n_, nu, nbirth, cnt[0], cnt[1], cnt[2], cnt[3], cnt[5], cnt[6]);
    return 0;
}
