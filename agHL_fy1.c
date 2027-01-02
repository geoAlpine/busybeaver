/* agHL_fy1.c (agent HL, 2027-01-02): plain-TM test of the transfer law FY-1 at ALL birth kinds (CUT K=0/1/>=2,
 * level-0 D'1 = FT-2, Omega-climb D'1 = FT-3 with S / S0 exits at levels 1..4, feeder top or root top, root-fed),
 * independent of agFT_jump.c / agFY_*.c.  For a random root word with a birth, the TM runs the root call to its next
 * root return; the return is parsed as a G+ word (prefix digits, V' = last maximal D3 block, W').  From it:
 *   Y    = the top nu_Y digits of V' (the D3 digits created by the birth), mu = nu' - nu_Y merged low digits,
 *   e_Y  = entering exponent of Y's lowest digit in the new word (new root),
 *   E_Y  = val(Y) - v_init 4^nu_Y - R 2^(e~_Y - e_V),  R = 2^e_V - c,  e~_Y = e_Y - 1 (old root).
 * Checked against AGHL §2 (hand derivation):
 *   (X1) e_Y = e_V - 1 (CUT K=0), e_V - 4 (CUT K>=1), e_V - 6 (D'1), i.e. Lambda' - Lambda = delta of AGFY;
 *   (X2) |E_Y - E_det| <= B_beta, with E_det the exact injection/transfer sum of AGHL §2.3 computed from the level
 *        arithmetic (AGEI §0 positions, EG-1 read-off, FT-S, EH-1 top) and B_beta = sum over the chain digits between
 *        the new top and Y of c_d 2^(e_Y - e_d) (c = 3 for D3, 2 for D_p), e_d read off the TM's return;
 *   (X3) the headline bound  |E_Y - 1| <= 0.6 2^rho + 2.01 2^e_V Sigma_h  (D'1),  rho = run top + e_V - E_h.
 * The TM table, call runner, encoder and A-iteration are copied verbatim from agHJ_ft3.c (agent HJ), which copied
 * them from agHH_walk.c / agHF_test.c.  No A-iteration is used for the prediction: only integer arithmetic.
 *
 *   agHL_fy1 SEED TRIALS     env: MMAX (14), HMAX (3), SMAX (2), MAXNU (14), PBIG=1, ROOTP (root-fed share, 4 = 1/4)
 *                                 PLANT=1: e~_Y one lower;  PLANT=2: drop the pass-through injections 2D_l + d_l;
 *                                 PLANT=3: T_h + 1.   Each must give failures.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static const char *MS = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int TW[6][2], TM_[6][2], TN[6][2];
static void parse(void) {
  for (int s = 0; s < 6; s++)
    for (int r = 0; r < 2; r++) {
      const char *t = MS + s * 7 + r * 3;
      if (t[0] == '-') { TN[s][r] = -1; continue; }
      TW[s][r] = t[0] - '0'; TM_[s][r] = t[1] == 'R' ? 1 : -1; TN[s][r] = t[2] - 'A';
    }
}
#define TS (1 << 19)
static unsigned char tp[TS];
static long long STEPLIM = 2000000000LL, TOTST = 0;
#define WL 16384
typedef struct { int len; unsigned char c[WL]; } word;
static unsigned long long rs;
static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); }
static int rr(int n) { return (int)(rnd() % (unsigned)n); }
static void trim(word *w) { while (w->len > 0 && w->c[w->len - 1] == 0) w->len--; }
static int weq(const word *a, const word *b) { return a->len == b->len && memcmp(a->c, b->c, a->len) == 0; }
static void wprint(const char *tag, const word *w) {
  printf("%s ", tag);
  for (int i = 0; i < w->len && i < 240; i++) putchar('0' + w->c[i]);
  if (w->len == 0) printf("$");
  putchar('\n');
}
static void app(word *w, int bit) { if (w->len < WL) w->c[w->len++] = (unsigned char)bit; }
static void apps(word *w, const char *s) { for (; *s; s++) app(w, *s - '0'); }
static void appw(word *w, const word *x, int off) { for (int i = off; i < x->len; i++) app(w, x->c[i]); }
static void mkw(word *w, const char *s) { w->len = 0; apps(w, s); }

/* HF's call runner (copied): the call G 0^z 1^b | 0 1^k 0 X, z = -1: blank below the base. */
static int call(const word *G, int z, int b, int k, const word *X, word *out, int *ra, int *rb) {
  int P0 = TS / 2;
  int glen = (z < 0) ? 0 : G->len, zz = (z < 0) ? 0 : z;
  int lo = P0 - b - zz - glen - 2, hi = P0 + 2 + k + 2 + X->len + 2;
  if (lo < 100 || hi > TS - 100) return -4;
  memset(tp + lo - 50, 0, (size_t)(hi - lo + 100));
  for (int i = 0; i < glen; i++) tp[P0 - b - zz - glen + i] = G->c[i];
  for (int i = 0; i < b; i++) tp[P0 - b + i] = 1;
  int p = P0 + 2; tp[p++] = 0;
  for (int i = 0; i < k; i++) tp[p++] = 1;
  tp[p++] = 0;
  for (int i = 0; i < X->len; i++) tp[p++] = X->c[i];
  int mn = lo, mx = p + 2, gz = P0 - b, h = P0, s = 0; long long st = 0;
  *ra = *rb = 0;
  for (;;) {
    int r = tp[h], ns = TN[s][r];
    if (ns < 0) return -1;
    tp[h] = (unsigned char)TW[s][r]; h += TM_[s][r]; s = ns; st++; TOTST++;
    if (h < 60 || h > TS - 60) return -4;
    if (h < mn) mn = h;
    if (h > mx) mx = h;
    if (st > STEPLIM) return -2;
    if (s == 0 && tp[h] == 0 && tp[h + 1] == 0) {
      if (z >= 0) {
        for (int i = 0; i < glen; i++) if (tp[P0 - b - zz - glen + i] != G->c[i]) return -3;
        for (int i = 0; i < zz; i++) if (tp[P0 - b - zz + i] != 0) return -3;
        if (h < gz) return -3;
      }
      if (tp[h + 2] == 0 && tp[h + 3] == 0) { (*ra)++; continue; }
      if (tp[h + 2] == 0) continue;
      int ok = 1, j;
      if (z >= 0) { for (int i = gz; i < h; i++) if (tp[i] != 1) { ok = 0; break; } j = h - gz; }
      else { j = 0; int q = h - 1; while (tp[q] == 1) { j++; q--; } for (int i = mn - 2; i <= q; i++) if (tp[i]) { ok = 0; break; } }
      if (ok) {
        out->len = 0;
        for (int i = h + 3; i <= mx + 2; i++) { if (out->len >= WL - 2) return -4; out->c[out->len++] = tp[i]; }
        trim(out);
        return j + 2;
      }
      { int q = h - 1; while (tp[q] == 1) q--; if (tp[q - 1] == 0 && tp[q - 2] == 1) (*rb)++; }
    }
  }
}
static const word EMPTY = {0, {0}};
/* A := TM T_4 at blank base.  1 clean, 2 value 7 with RA/RB inside, 0 otherwise */
static int Atm(const word *Z, word *out) {
  int ra, rb; static word t;
  if (Z->len == 0 || Z->c[0] != 1) return 0;
  int v = call(&EMPTY, -1, 0, 4, Z, &t, &ra, &rb);
  if (v != 7) return 0;
  *out = t;
  return (ra || rb) ? 2 : 1;
}
static int RAFLAG = 0;   /* agent HJ: set when an A-step of a prediction had an RA/RB inside (EXT or a second birth) */
static int Apow(const word *Z, long long c, word *out) {
  static word a, b; a = *Z; int fl = 1;
  for (long long i = 0; i < c; i++) { int r = Atm(&a, &b); if (!r) return 0; if (r == 2) { fl = 2; RAFLAG = 1; } a = b; }
  *out = a; return fl;
}
/* digits (HF's encoder, copied) */
typedef struct { int p, s; } dig;
static int enc(const dig *l, int n, const word *Z, word *out) {
  static word y, t; y = *Z; trim(&y);
  for (int i = n - 1; i >= 0; i--) {
    t.len = 0;
    int p = l[i].p, s = l[i].s, off = 0;
    if (p == 3) {
      const char *pat = s == 0 ? "1110" : s == 1 ? "1010" : s == 2 ? "11110" : "10110";
      apps(&t, pat);
      if (s >= 2) { if (y.len == 0) off = 0; else if (y.c[0] != 1) return 0; else off = 1; }
    } else {
      if (s == 1) { for (int k = 0; k < p + 2; k++) app(&t, 1); app(&t, 0); }
      else { app(&t, 1); app(&t, 0); for (int k = 0; k < p; k++) app(&t, 1); app(&t, 0); }
    }
    if (t.len + y.len - off > WL - 100) return 0;
    memcpy(t.c + t.len, y.c + off, (size_t)(y.len - off)); t.len += y.len - off;
    y = t;
  }
  trim(&y); *out = y; return 1;
}
static const char *ZPOOL[] = {"", "1", "11", "1011", "1110", "1010", "1101011", "1001011", "11011", "10011",
                              "110", "1110111", "101", "11101110", "1001", "10110", "1111011", "10010111"};
#define NZ ((int)(sizeof ZPOOL / sizeof *ZPOOL))
static int MAXN = 8, PLANT = 0;
static int randlist(dig *l, int maxn) {
  int n = 1 + rr(maxn);
  static const int PS[] = {4, 7, 10, 13, 16, 22};
  for (int i = 0; i < n; i++) {
    if (rr(3) == 0) { l[i].p = PS[rr(6)]; l[i].s = rr(2); }
    else { l[i].p = 3; l[i].s = rr(4); }
  }
  return n;
}
static void randZ(word *Z) {
  if (rr(4) == 0) { Z->len = 0; int L = 1 + rr(8); app(Z, 1); for (int i = 1; i < L; i++) app(Z, rr(2)); }
  else mkw(Z, ZPOOL[rr(NZ)]);
}
static void randX(word *X) {   /* a random word starting with 1: enc(list).Z, or random bits */
  for (;;) {
    if (rr(4) == 0) { X->len = 0; int L = 2 + rr(40); app(X, 1); for (int i = 1; i < L; i++) app(X, rr(4) ? 1 : 0); trim(X); return; }
    dig l[40]; static word Z; int n = randlist(l, MAXN); randZ(&Z);
    if (enc(l, n, &Z, X) && X->len > 0) return;
  }
}

/* ---- generic runner: start tape = Lcells [h: 0 0] Rcells, state A at h.  Stop at the first A0 event where
 * pred(h) holds.  Tracks the minimum head position.  Returns 0 ok, <0 failure. */
static int P0;
static int runto(const word *Lc, const word *Rc, int (*pred)(int h, void *), void *arg, int *hout, int *minh, long long lim) {
  P0 = TS / 2;
  memset(tp, 0, sizeof tp);
  int lo = P0 - Lc->len;
  if (lo < 1000) return -4;
  for (int i = 0; i < Lc->len; i++) tp[lo + i] = Lc->c[i];
  for (int i = 0; i < Rc->len; i++) tp[P0 + 2 + i] = Rc->c[i];
  int h = P0, s = 0; long long st = 0; *minh = h;
  for (;;) {
    int r = tp[h], ns = TN[s][r];
    if (ns < 0) return -1;
    tp[h] = (unsigned char)TW[s][r]; h += TM_[s][r]; s = ns; st++; TOTST++;
    if (h < 500 || h > TS - 500) return -4;
    if (h < *minh) *minh = h;
    if (st > lim) return -2;
    if (s == 0 && tp[h] == 0 && tp[h + 1] == 0 && pred(h, arg)) { *hout = h; return 0; }
  }
}
static void readR(int h, word *R) {   /* cells from h+2 to the last nonzero cell */
  int last = TS - 600; while (last > h + 1 && tp[last] == 0) last--;
  R->len = 0; for (int i = h + 2; i <= last; i++) app(R, tp[i]);
}
/* mode 1 predicate: head at the position of the last base cell, R starts with 1 */
static int p1(int h, void *a) { int tgt = *(int *)a; return h == tgt && tp[h + 2] == 1; }
/* mode 2 predicate: L = Gam 1110 0 1^j (Gam ends at g), R starts with 1 */
static int p2(int h, void *a) {
  int g = *(int *)a;   /* first cell after Gam */
  if (tp[h + 2] != 1) return 0;
  if (h < g + 5) return 0;
  if (!(tp[g] == 1 && tp[g + 1] == 1 && tp[g + 2] == 1 && tp[g + 3] == 0 && tp[g + 4] == 0)) return 0;
  for (int i = g + 5; i < h; i++) if (tp[i] != 1) return 0;
  return 1;
}
/* root return: all cells left of h blank, R = 0 1 ... */
static int proot(int h, void *a) {
  (void)a;
  if (!(tp[h + 2] == 0 && tp[h + 3] == 1)) return 0;
  for (int i = h - 1; i > h - 400000 && i > 600; i--) if (tp[i]) return 0;
  return 1;
}

static void rep(word *w, int bit, int n) { for (int i = 0; i < n; i++) app(w, bit); }
static int lowrun1(unsigned long long D) { int L = 0; while ((D >> L) & 1) L++; return L; }
/* first run of length >= 2 in bits 0..nb-1; returns b or -1; *Lout its length; *c1 = sum 2^(bb+1) over single runs below */
static int firstlong(unsigned long long D, int nb, int *Lout, unsigned long long *c1) {
  int pos = 0; *c1 = 0;
  while (pos < nb) {
    if (!((D >> pos) & 1)) { pos++; continue; }
    int l = 0; while (pos + l < nb && ((D >> (pos + l)) & 1)) l++;
    if (l >= 2) { *Lout = l; return pos; }
    *c1 += 2ULL << pos; pos += l;
  }
  return -1;
}

/* ---------------- agent HL: G+ parse of the TM's root return ---------------- */
typedef struct { int t, p, s; } pdg;          /* t = 3: D3.s;  t = 1: D_p.s */
static int cell(const word *w, int i) { return i < w->len ? w->c[i] : 0; }
static int remis(const word *w, int i, const char *s) { int n = (int)strlen(s); if (w->len - i != n) return 0; for (int q = 0; q < n; q++) if (w->c[i + q] != s[q] - '0') return 0; return 1; }
/* W-end codes: 0 blank, 1 `1`, 2 `11`, 3 A(E_b), 4 A(E_a), 5 E_b, 6 E_a.  Returns the number of digits, or
   -1 bad cell pattern, -2 Delta pair, -3 Omega digit */
static int gparse(const word *w, pdg *d, int *wend) {
  static const char *E0[] = {"", "1", "11", "10011", "1001011", "11011", "1101011"};
  static const char *E1[] = {"", "", "1", "0011", "001011", "1011", "101011"};   /* after a borrowing digit */
  int i = 0, bf = 0, n = 0;
  for (;;) {
    if (i >= w->len) { *wend = bf ? 1 : 0; return n; }
    for (int q = 0; q < 7; q++) { if (bf && q == 0) continue; if (remis(w, i, bf ? E1[q] : E0[q])) { *wend = q; return n; } }
    int k = i, r = 1;
    if (!bf) { if (cell(w, k) != 1) return -1; k++; }
    while (cell(w, k) == 1) { r++; k++; }
    k++;                                             /* the 0 after the run */
    int nb = 0;
    if (r == 1) {
      int p = 0; while (cell(w, k) == 1) { p++; k++; } k++;
      if (p == 1) { d[n].t = 3; d[n].s = 1; if (k < w->len && cell(w, k) == 0) return -2; }
      else if (p == 2) { d[n].t = 3; d[n].s = 3; nb = 1; }
      else if (p >= 4 && p % 3 == 1) { d[n].t = 1; d[n].p = p; d[n].s = 0; }
      else if (p >= 3 && p % 3 == 0) return -3;
      else return -1;
    } else if (r == 3) { d[n].t = 3; d[n].s = 0; if (k < w->len && cell(w, k) == 0) return -2; }
    else if (r == 4) { d[n].t = 3; d[n].s = 2; nb = 1; }
    else if (r >= 5 && (r - 2) % 3 == 1) { d[n].t = 1; d[n].p = r - 2; d[n].s = 1; }
    else if (r >= 5 && (r - 2) % 3 == 0) return -3;
    else return -1;
    n++; if (n > 250) return -1;
    bf = nb; i = k;
  }
}
static int jof(int p) { return (p - 1) / 3; }
static long double P2(int e) { return ldexpl(1.0L, e); }

int main(int argc, char **argv) {
  parse();
  int PLANT = getenv("PLANT") ? atoi(getenv("PLANT")) : 0;
  rs = argc > 1 ? strtoull(argv[1], 0, 10) * 0x9E3779B97F4A7C15ULL + 1 : 1;
  long trials = argc > 2 ? atol(argv[2]) : 1000;
  int MMAX = getenv("MMAX") ? atoi(getenv("MMAX")) : 14, HMAX = getenv("HMAX") ? atoi(getenv("HMAX")) : 3;
  int SMAX = getenv("SMAX") ? atoi(getenv("SMAX")) : 2, MAXNU = getenv("MAXNU") ? atoi(getenv("MAXNU")) : 14;
  int ROOTP = getenv("ROOTP") ? atoi(getenv("ROOTP")) : 4;
  static const char *WC[4] = {"", "1", "10011", "1001011"};
  static const int PS0[] = {4, 4, 4, 7, 10, 13}, PS1[] = {4, 7, 10, 13, 16, 19};
  const int *PS = getenv("PBIG") ? PS1 : PS0;
  /* classes: 0 CUT K=0, 1 CUT K=1, 2 CUT K>=2, 3 D'1 S0 level 0 (FT-2), 4 D'1 S at level>=1, 5 D'1 S0 at level>=1 */
  static const char *CN[6] = {"CUT K=0", "CUT K=1", "CUT K>=2", "D'1 S0 @0 (FT-2)", "D'1 S @>=1 (FT-3)", "D'1 S0 @>=1 (FT-3)"};
  long ok[6][2] = {{0}}, bx1[6] = {0}, bx2[6] = {0}, bx3[6] = {0}, nmerge[6] = {0}, agfy_viol = 0, agfy_n = 0, lamviol = 0;
  long sk_cov = 0, sk_gen = 0, sk_ir = 0, sk_dyr = 0, sk_tm = 0, sk_delta = 0, sk_omega = 0, sk_bad = 0, sk_short = 0, sk_e0 = 0, sk_n = 0;
  long double maxr2[6] = {0}, maxr3[6] = {0}, eymin[6], eymax[6]; int hmax[6] = {0};
  for (int a = 0; a < 6; a++) { eymin[a] = 1e30L; eymax[a] = -1e30L; }
  long wend_tab[6][7] = {{0}};
  static word X, Rc, Lc, R, X2;
  for (long t = 0; t < trials; t++) {
    int m = 3 + rr(MMAX - 2), wc = rr(4), rootfed = rr(ROOTP) == 0;
    int H = rootfed ? 0 : 1 + rr(HMAX);
    dig pre[64]; int np = 0, tix[8], sig[8]; unsigned long long w[8];
    for (int l = H; l >= 1; l--) {
      sig[l] = rr(SMAX + 1); w[l] = 0;
      for (int q = 0; q < sig[l]; q++) { pre[np].p = 3; pre[np].s = rr(4); w[l] += (unsigned long long)pre[np].s << (2 * q); np++; }
      tix[l - 1] = np; pre[np].p = PS[rr(6)]; pre[np].s = rr(2); np++;
    }
    int ent[64], e = m - 1, okw = 1;
    for (int i = 0; i < np; i++) {
      ent[i] = e;
      if (pre[i].p == 3) { if (e < 2) { okw = 0; break; } e -= 2; }
      else { if (e < 1) { okw = 0; break; } e += jof(pre[i].p) - 2; }
    }
    int eV = e;
    if (!okw || eV > 40 || eV < 1) { sk_gen++; continue; }
    int kind = rr(3); if (rootfed && kind == 2) kind = 1;
    int j0 = rootfed ? m : jof(pre[tix[0]].p), s0 = rootfed ? 0 : pre[tix[0]].s;
    unsigned long long B0 = 1ULL << (j0 - 1), D0 = 0, k0 = 1;
    int nb0 = j0 - 1;
    if (kind == 0) { if (B0 < 2) { sk_gen++; continue; } D0 = (rnd() % B0) | 1ULL; if (rr(2)) D0 = (D0 & 15ULL) | 1ULL; }
    else if (kind == 1) {
      int got = 0; if (nb0 < 3) { sk_gen++; continue; }
      for (int tr = 0; tr < 40 && !got; tr++) { D0 = (rnd() % B0) & ~1ULL; if (rr(2)) D0 &= 255ULL; int L_; unsigned long long c1_; if (firstlong(D0, nb0, &L_, &c1_) >= 0) got = 1; }
      if (!got) { sk_gen++; continue; }
    } else { for (int q = 1; q + 1 < j0; q++) if (rr(2) && !((D0 >> (q - 1)) & 1)) D0 |= 1ULL << q; }
    if (!rootfed) {
      long long N0 = 1LL << ent[tix[0]], kmax = kind == 2 ? (N0 - 1 - s0) / 2 : N0 / 2;
      if (kmax < 1) { sk_gen++; continue; }
      k0 = 1 + rnd() % (unsigned long long)(kmax < 12 ? kmax : (rr(2) ? 12 : kmax));
    }
    unsigned long long c = k0 * B0 - D0;
    if (c < 1 || c > (1ULL << eV)) { sk_gen++; continue; }
    int nu = 1; while (nu < 40 && (1ULL << (2 * nu)) < c) nu++;
    nu += rr(2);
    unsigned long long cap = 1ULL << (2 * nu);
    if (wc == 0 && cap - c < (cap >> 1)) { nu++; cap <<= 2; }
    if (nu > MAXNU) { sk_gen++; continue; }
    unsigned long long val = cap - c;
    dig all[128]; int na = 0;
    for (int i = 0; i < np; i++) all[na++] = pre[i];
    for (int q = 0; q < nu; q++) { all[na].p = 3; all[na].s = (int)((val >> (2 * q)) & 3); na++; }
    static word Z; mkw(&Z, WC[wc]);
    if (!enc(all, na, &Z, &X)) { sk_gen++; continue; }
    /* ---- level arithmetic (AGEI §0, EG-1, FT-S, EH-1) and the FY-1 prediction terms (AGHL §2.3) ---- */
    int Elev[8], ent_t[8]; for (int l = 0; l < H; l++) ent_t[l] = ent[tix[l]];
    Elev[0] = eV;
    int type = -1, h = 0, ii = 0, K = 0, b = -1, L = 0, L0 = 0; unsigned long long Dh = 0, kh = 0, c1 = 0;
    long double inj = 0, Sigh = 0; int bad = 0;
    if (D0 & 1) { type = 0; h = 0; L = lowrun1(D0); K = L - 1; ii = L + 1; Dh = D0; kh = k0; }
    else {
      int lvl = 0; unsigned long long Dl = D0, kl = k0;
      for (;;) {
        int nb = lvl < H ? jof(pre[tix[lvl]].p) - 1 : m - 1;
        int L_; unsigned long long c1_;
        int bb = firstlong(Dl, nb, &L_, &c1_);
        if (bb >= 0) { type = 1; h = lvl; b = bb; L = L_; c1 = c1_; ii = L + 1 + b; K = L - 2; Dh = Dl; kh = kl; break; }
        if (lvl >= H) { bad = 1; break; }                              /* DY-R */
        int jt = jof(pre[tix[lvl]].p), st = pre[tix[lvl]].s;
        unsigned long long dl = jt >= 2 ? 1ULL << (jt - 2) : 0;
        if (PLANT != 2) inj += (long double)(2 * Dl + dl) * P2(eV - Elev[lvl]);
        Sigh += 4.0L * P2(-ent_t[lvl]);
        long long y = 2LL * (long long)kl - 1 + st;
        if (y + 2 > (1LL << ent_t[lvl])) { bad = 2; break; }
        int up = lvl + 1; unsigned long long x = (unsigned long long)(y + 2) * (1ULL << (2 * sig[up])) - w[up], Bu;
        if (up < H) { int ju = jof(pre[tix[up]].p); Bu = 1ULL << (ju - 1); Elev[up] = ent_t[up] + ju - 2; }
        else { Bu = 1ULL << (m - 1); Elev[up] = m - 1; if (x > Bu) { bad = 2; break; } }
        unsigned long long ku = (x + Bu - 1) / Bu, Du = ku * Bu - x;
        if (Du & 1) { type = 2; h = up; L0 = lowrun1(Du); K = L0 - 1; ii = L0 + 1; Dh = Du; kh = ku; break; }
        lvl = up; Dl = Du; kl = ku;
      }
    }
    if (bad) { if (bad == 1) sk_dyr++; else sk_ir++; continue; }
    int cls = type == 0 ? (K == 0 ? 0 : K == 1 ? 1 : 2) : type == 1 ? (h == 0 ? 3 : 5) : 4;
    int pidx = -1; unsigned long long T;
    if (h < H) {
      pidx = tix[h]; int p = pre[pidx].p; long long yh = 2LL * (long long)kh - 1 + pre[pidx].s, Rf = (1LL << ent_t[h]) - yh;
      int p2 = p - 3 * ii; if (Rf < 0 || p2 < 1) { sk_ir++; continue; }
      unsigned long long pass = p2 == 1 ? (unsigned long long)Rf / 4 : ((unsigned long long)Rf / 2) << (jof(p2) - 1);
      T = (Dh >> ii) + pass;
    } else T = Dh >> ii;
    if (PLANT == 3) T++;
    int Eh = Elev[h];
    int etY = type == 0 ? (K == 0 ? eV - 2 : eV - 5) : eV - 7; if (PLANT == 1) etY--;
    int nuY = type == 0 ? nu + 2 + (K == 0 ? (wc == 2) : (wc == 3)) : nu + 1 + (wc == 3);
    long double vin4 = 0, init = 0;
    if (type == 0) { if (K == 0) { vin4 = (2.0L / 3.0L) * P2(2 * (nu + 2)); init = 1.0L / 3.0L; } else if (wc == 3) vin4 = 3.0L * P2(2 * (nu + 2)); }
    else { init = 1; if (wc == 3) vin4 = 3.0L * P2(2 * (nu + 1)); }
    long double Xh = 0;
    if (type == 0) { if (K >= 1) Xh = P2(K - 1); }
    else if (type == 2) { if (K >= 1) Xh = P2(K - 1) * P2(eV - Eh - 2); }
    else { Xh = ((long double)c1 + P2(b - 1)) * P2(eV - Eh); if (K >= 1) Xh += P2(K - 1) * P2(b - 1) * P2(eV - Eh); }
    long double Rr = P2(eV) - (long double)c;
    long double Edet = init + inj + Xh + (long double)T * P2(etY - (Eh - ii)) - Rr * P2(etY - eV);
    /* domain (cov): the calculus value of val(Y) must stay below Y's capacity (else a second RA), and below 2*4^(nuY-1)
       if W' is blank (else an EXT / E_a top).  Bpred: the a-priori floor-error bound of §2.5 (+ slack). */
    { long double uh = P2(etY - (Eh - ii)), Bpred = 0.75L * P2(eV) * Sigh + 11.0L * uh + 4.0L;
      long double vcalc = vin4 + Rr * P2(etY - eV) + Edet;
      int wblank = type == 0 ? (K == 0 ? wc == 2 : wc <= 1) : wc <= 1;
      long double capY = wblank ? 2.0L * P2(2 * (nuY - 1)) : P2(2 * nuY);
      if (vcalc + Bpred >= capY) { sk_cov++; continue; } }
    /* ---- TM ---- */
    Rc.len = 0; app(&Rc, 0); rep(&Rc, 1, 3 * m + 1); app(&Rc, 0); appw(&Rc, &X, 0);
    Lc.len = 0; int hh, mh;
    int r = runto(&Lc, &Rc, proot, 0, &hh, &mh, STEPLIM);
    if (r) { sk_tm++; if (r == -1) printf("HALT\n"); continue; }
    readR(hh, &R); int n2 = 0, q = 1; while (q < R.len && R.c[q] == 1) { n2++; q++; }
    X2.len = 0; for (int z = q + 1; z < R.len; z++) app(&X2, R.c[z]); trim(&X2);
    static pdg dd[256]; int wend, N = gparse(&X2, dd, &wend);
    if (N == -2) { sk_delta++; continue; }
    if (N == -3) { sk_omega++; continue; }
    if (N < 0 || n2 % 3 != 1) { sk_bad++; if (sk_bad <= 3) { printf("BADPARSE cls=%d wc=%d n2=%d ", cls, wc, n2); wprint("TM", &X2); } continue; }
    int vstart = N; while (vstart > 0 && dd[vstart - 1].t == 3) vstart--;
    int nu2 = N - vstart, mu = nu2 - nuY;
    if (mu < 0) { sk_short++; continue; }
    int m2 = (n2 - 1) / 3, ed[256], ee = m2 - 1, e0ok = 1;
    for (int i = 0; i < vstart; i++) { ed[i] = ee; if (dd[i].t == 3) { if (ee < 2) e0ok = 0; ee -= 2; } else { if (ee < 1) e0ok = 0; ee += jof(dd[i].p) - 2; } }
    int eV2 = ee; for (int qq = 0; qq < nu2; qq++) ed[vstart + qq] = eV2 - 2 * qq;
    if (!e0ok) sk_e0++;
    int eY = eV2 - 2 * mu;
    wend_tab[cls][wend]++;
    /* (X1) */
    int x1 = (eY == etY + 1);
    { int lam = eV - 2 * nu, lam2 = eV2 - 2 * nu2, del = type == 0 ? (K == 0 ? (wc == 2 ? -7 : -5) : (wc == 3 ? -10 : -8)) : (wc == 3 ? -10 : -8);
      if (lam2 - lam != del) lamviol++; }
    unsigned long long valY = 0; for (int qq = nu2 - 1; qq >= mu; qq--) valY = valY * 4 + (unsigned long long)dd[vstart + qq].s;
    long double EY = (long double)valY - vin4 - Rr * P2(eY - 1 - eV);
    int start = h < H ? pidx + 1 : 0; long double Bb = 0;
    for (int d = start; d < vstart + mu; d++) Bb += (dd[d].t == 3 ? 3.0L : 2.0L) * P2(eY - ed[d]);
    long double dev = fabsl(EY - Edet);
    int x2 = x1 && dev <= Bb + 1e-9L * (1 + fabsl(EY));
    int x3 = 1; long double r3 = 0;
    if (type != 0) {
      int rho = (type == 2 ? L0 : b + L) + eV - Eh;
      long double bd = 0.6L * P2(rho) + 2.01L * P2(eV) * Sigh;
      r3 = fabsl(EY - 1) / bd; x3 = fabsl(EY - 1) <= bd * (1 + 1e-12L);
    }
    if (type == 0) { /* AGFY §1.2's stated bound on the total E (mu counted without newdig(1)) */
      long double Etot = 0; unsigned long long v2 = 0; for (int qq = nu2 - 1; qq >= 0; qq--) v2 = v2 * 4 + (unsigned long long)dd[vstart + qq].s;
      long double vi2 = vin4 * P2(2 * mu);
      Etot = (long double)v2 - vi2 - Rr * P2(eV2 - 1 - eV);
      int muA = mu - (K == 1); agfy_n++;
      if (!(fabsl(Etot) < P2(K + 1) + P2(2 * muA))) { agfy_viol++; if (agfy_viol <= 3) printf("AGFY-bound exceeded: K=%d mu=%d |E|=%.3Lf bound=%.3Lf E_Y=%.4Lf\n", K, mu, fabsl(Etot), P2(K + 1) + P2(2 * muA), EY); }
    }
    if (mu > 0) nmerge[cls]++;
    if (!x1) bx1[cls]++;
    if (!x2) { bx2[cls]++; if (bx2[cls] <= 2 && !PLANT) printf("X2 FAIL %s h=%d i=%d K=%d b=%d L=%d mu=%d E_Y=%.4Lf E_det=%.4Lf B=%.4Lf\n", CN[cls], h, ii, K, b, L, mu, EY, Edet, Bb); }
    if (!x3) { bx3[cls]++; if (bx3[cls] <= 2 && !PLANT) printf("X3 FAIL %s h=%d E_Y=%.4Lf ratio %.3Lf\n", CN[cls], h, EY, r3); }
    if (x1 && x2 && x3) { ok[cls][h < H]++; if (Bb > 0 && dev / Bb > maxr2[cls]) maxr2[cls] = dev / Bb; if (r3 > maxr3[cls]) maxr3[cls] = r3;
                          long double en = type == 0 && K >= 2 ? EY / P2(K - 1) : EY; if (en < eymin[cls]) eymin[cls] = en; if (en > eymax[cls]) eymax[cls] = en; if (h > hmax[cls]) hmax[cls] = h; sk_n++; }
  }
  printf("FY-1 plain-TM test (AGHL): tested %ld  [X1 e_Y fails, X2 |E_Y-E_det|>B fails, X3 headline fails per class below]\n", sk_n);
  for (int a = 0; a < 6; a++) {
    printf("  %-20s pass root-top %6ld feeder-top %6ld | X1 %ld X2 %ld X3 %ld | merged %ld | max |E_Y-E_det|/B %.3Lf | max X3 ratio %.3Lf | E_Y range [%.4Lf, %.4Lf]%s | max h %d\n",
           CN[a], ok[a][0], ok[a][1], bx1[a], bx2[a], bx3[a], nmerge[a], maxr2[a], maxr3[a], eymin[a], eymax[a], a == 2 ? " (/2^(K-1))" : "", hmax[a]);
    printf("      W' codes:"); for (int q = 0; q < 7; q++) printf(" %ld", wend_tab[a][q]); printf("\n");
  }
  printf("  Lambda'-Lambda != delta: %ld;  AGFY CUT bound |E| < 2^(K+1)+4^mu exceeded: %ld of %ld\n", lamviol, agfy_viol, agfy_n);
  printf("  skipped (outside the maps' domain: calculus count reaches Y's capacity or the EXT threshold, i.e. a second RA/EXT): %ld\n", sk_cov);
  printf("  skipped: gen %ld IR %ld DY-R %ld TMfail %ld Delta-at-return %ld Omega-at-return %ld badparse %ld shortV %ld ; (E0) fails in the return %ld\n",
         sk_gen, sk_ir, sk_dyr, sk_tm, sk_delta, sk_omega, sk_bad, sk_short, sk_e0);
  printf("TM steps %lld\n", TOTST);
  return 0;
}
