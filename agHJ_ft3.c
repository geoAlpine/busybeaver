/* agHJ_ft3.c (agent HJ, 2027-01-02): plain-TM test of WHOLE FT-3 births (D'1 with an Omega climb through one or
 * more ticker levels), independent of agFT_jump.c / agFT_bmap.py.  No digit calculus: every "A^N(Z)" is N runs of
 * the TM call T_4 on the cell word Z alone (HF's Atm), and the predicted words are assembled at CELL level from the
 * cell statements of the [PROVEN] lemmas:
 *   level-0 word  Y0 = 1010 (1110)^nu W_rule                          (DW-1 / D1 rule)
 *   level-0 climb A^(2 D_0)                                           (EC-1 = DW-3 per single run of D_0)
 *   Omega.0 tick  U = 1^(3j-2) 0 A^(2^(j-2))(W_l)   (j >= 2),   110 tl W_l   (j = 1)        (DY-0 = HH-DY0)
 *   exit S        R = (1110)^(sigma+1) 1110 0 U;  word = 10 tl R (K = 0),  1^(3K) 0 A^(2^(K-1))(R)  (DY-1 = HH-DY1)
 *   exit C        word = 1010 (1110)^sigma 0 U                                               (DY-2, rule RB3C4R)
 *   then at the new level EG-1 on D: S0 exit (FT-2 cell words) or all-single -> A^(2D) and the next level
 *   positions     y = 2k-1+s,  x = (y+2) 4^sigma - w,  k' = ceil(x/B'),  D' = k'B' - x      (AGEI section 0)
 *   FT-S          floor(D'/2^i) more A-ticks;  top: EH-1 (ticker -> 1^(p-3i+2) 0, R_f more ticks) or root n+3-3i
 * and compared cell by cell with the TM's next root return.
 * The TM table, call runner, encoder and A-iteration are copied verbatim from agHH_walk.c (agent HH), which copied
 * them from agHF_test.c (agent HF).
 *
 *   agHJ_ft3 4 SEED TRIALS      random root words  [block_H t_(H-1) ... block_1 t_0] V W  with an Omega-climb birth
 *   agHJ_ft3 6 u                print the A0 events of the T_4 call on  1010 0 1^u 0 1110  (for the DY-3 rules)
 *   env: MMAX (default 14), HMAX (tickers, default 3), SMAX (block length, default 2), MAXNU (default 14),
 *        PBIG=1: tickers D4 ... D19 (default D4 x3, D7, D10, D13);  DUMP=1: print root returns holding an Omega;
 *        PLANT=1: one extra FT-S tick;  PLANT=2: sigma instead of sigma+1 blocks in the exit-S word;
 *        PLANT=3: x = (y+1)4^sigma - w.   Each must give DIFFER > 0.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
/* left-to-right G+ parse of a cell word (the last 8 cells, the end segment, are not parsed): counts Delta pairs
 * (D3.0b / D3.1b: the digit is followed by a 0 cell, i.e. it borrows) and Omega digits (run q+2 or 1 0 1^q 0, q = 0 mod 3) */
static int countdelta(const word *w, int *nom) {
  int i = 0, d = 0, restored = 0; *nom = 0;
  while (i < w->len - 8) {
    int r = 1; if (!restored && w->c[i] != 1) return -1;
    int k = restored ? i : i + 1; restored = 0;
    while (k < w->len && w->c[k] == 1) { r++; k++; }
    if (k >= w->len) break;
    k++;                                          /* the 0 after the run */
    if (r == 1) {
      int p = 0; while (k < w->len && w->c[k] == 1) { p++; k++; }
      k++;
      if (p == 1) { if (k < w->len && w->c[k] == 0) { d++; restored = 1; } }
      else if (p == 2) restored = 1;
      else if (p % 3 == 0) (*nom)++;
    } else if (r == 3) { if (k < w->len && w->c[k] == 0) { d++; restored = 1; } }
    else if (r == 4) restored = 1;
    else if (r >= 5 && (r - 2) % 3 == 0) (*nom)++;
    i = k;
  }
  return d;
}
static int PLANT4 = 0;
/* the new level word after the Omega.0 tick into ticker t (j = jt) with W_l = Wl */
static int mkU(int jt, const word *Wl, word *U) {
  U->len = 0;
  if (jt >= 2) { static word t; if (!Apow(Wl, 1LL << (jt - 2), &t)) return 0; rep(U, 1, 3 * jt - 2); app(U, 0); appw(U, &t, 0); }
  else { apps(U, "110"); appw(U, Wl, 1); }
  return 1;
}
/* S0 exit word at a level: D with first long run (b, L); NW is the level word before the climb */
static int s0word(const word *NW, int b, int L, unsigned long long c1, word *out) {
  static word Y, T, Y2;
  long long pre = (long long)c1 + (1LL << (b - 1));
  if (!Apow(NW, pre, &Y)) return 0;
  int K = L - 2, u = 3 * b + 1; out->len = 0;
  if (K == 0) { apps(out, "101100"); rep(out, 1, u); app(out, 0); appw(out, &Y, 0); }
  else {
    T.len = 0; apps(&T, "11100"); rep(&T, 1, u); app(&T, 0); appw(&T, &Y, 0);
    if (!Apow(&T, 1LL << (K - 1), &Y2)) return 0;
    rep(out, 1, 3 * K); app(out, 0); appw(out, &Y2, 0);
  }
  return 1;
}

int main(int argc, char **argv) {
  parse();
  if (getenv("PLANT")) PLANT4 = atoi(getenv("PLANT"));
  int mode = argc > 1 ? atoi(argv[1]) : 4;
  if (mode == 6) {   /* trace: A0 events of T_4 on 1010 0 1^u 0 1110 at blank base */
    int u = argc > 2 ? atoi(argv[2]) : 4;
    static word R0, L0; L0.len = 0; R0.len = 0; app(&R0, 0); rep(&R0, 1, 4); app(&R0, 0);
    apps(&R0, "10100"); rep(&R0, 1, u); apps(&R0, "01110");
    P0 = TS / 2; memset(tp, 0, sizeof tp);
    for (int i = 0; i < R0.len; i++) tp[P0 + 2 + i] = R0.c[i];
    int h = P0, s = 0; long long st = 0;
    for (;;) {
      int r = tp[h], ns = TN[s][r]; if (ns < 0) break;
      tp[h] = (unsigned char)TW[s][r]; h += TM_[s][r]; s = ns; st++;
      if (s == 0 && tp[h] == 0 && tp[h + 1] == 0) {
        printf("t=%lld h-P0=%d  L:", st, h - P0);
        for (int i = P0 - 12; i < h; i++) putchar('0' + tp[i]);
        printf(" | R:"); for (int i = h + 2; i < h + 40; i++) putchar('0' + tp[i]); printf("\n");
        if (tp[h + 2] == 0 && tp[h + 3] == 1) { int bl = 1; for (int i = P0 - 30; i < h; i++) if (tp[i]) bl = 0; if (bl) break; }
      }
      if (st > 100000) break;
    }
    return 0;
  }
  rs = argc > 2 ? strtoull(argv[2], 0, 10) * 0x9E3779B97F4A7C15ULL + 1 : 1;
  long trials = argc > 3 ? atol(argv[3]) : 1000;
  int MMAX = getenv("MMAX") ? atoi(getenv("MMAX")) : 14, HMAX = getenv("HMAX") ? atoi(getenv("HMAX")) : 3;
  int SMAX = getenv("SMAX") ? atoi(getenv("SMAX")) : 2, MAXNU = getenv("MAXNU") ? atoi(getenv("MAXNU")) : 14;
  static const char *WC[4] = {"", "1", "10011", "1001011"}, *WR[4] = {"", "", "11", "1011"};
  static const int PS0[] = {4, 4, 4, 7, 10, 13}, PS1[] = {4, 7, 10, 13, 16, 19};
  const int *PS = getenv("PBIG") ? PS1 : PS0;
  long eq = 0, df = 0, unc = 0, fail = 0, sk[8] = {0}, withdelta = 0, withomega = 0, kpos = 0, withra = 0;
  long kind[2][6][2] = {{{0}}};   /* [S=0 / S0=1][exit level][top: 0 root, 1 feeder] equal counts */
  long dkind[2][6][2] = {{{0}}};
  static word X, Rc, Lc, R, Wl, U, NW, word_, Y, T, full, X2;
  for (long t = 0; t < trials; t++) {
    int m = 3 + rr(MMAX - 2), H = 1 + rr(HMAX), wc = rr(4); RAFLAG = 0;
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
      else { int j = (pre[i].p - 1) / 3; if (e < 1) { okw = 0; break; } e += j - 2; }
    }
    if (!okw || e > 40) { sk[0]++; continue; }
    int j0 = (pre[tix[0]].p - 1) / 3, s0 = pre[tix[0]].s; unsigned long long B0 = 1ULL << (j0 - 1), D0 = 0;
    if (ent[tix[0]] > 40) { sk[0]++; continue; }
    for (int q = 1; q + 1 < j0; q++) if (rr(2) && !((D0 >> (q - 1)) & 1)) D0 |= 1ULL << q;   /* even, sparse */
    long long N0 = 1LL << ent[tix[0]], kmax = (N0 - 1 - s0) / 2;
    if (kmax < 1) { sk[1]++; continue; }
    unsigned long long k0 = 1 + rnd() % (unsigned long long)(kmax < 12 ? kmax : (rr(2) ? 12 : kmax));
    unsigned long long c = k0 * B0 - D0;
    int nu = 1; while (nu < 40 && (1ULL << (2 * nu)) < c) nu++;
    nu += rr(2);
    unsigned long long cap = 1ULL << (2 * nu);
    if (wc == 0 && cap - c < (cap >> 1)) { nu++; cap <<= 2; }
    if (nu > MAXNU) { sk[2]++; continue; }
    unsigned long long val = cap - c;
    dig all[128]; int na = 0;
    for (int i = 0; i < np; i++) all[na++] = pre[i];
    for (int q = 0; q < nu; q++) { all[na].p = 3; all[na].s = (int)((val >> (2 * q)) & 3); na++; }
    static word Z; mkw(&Z, WC[wc]);
    if (!enc(all, na, &Z, &X)) { sk[3]++; continue; }
    /* ---- prediction ---- */
    Y.len = 0; apps(&Y, "1010"); for (int q = 0; q < nu; q++) apps(&Y, "1110"); apps(&Y, WR[wc]);
    if (!Apow(&Y, 2LL * (long long)D0, &Wl)) { unc++; continue; }
    int lvl = 0, done = 0, exitlvl = -1, exkind = -1, ii = 0, hasK = 0; unsigned long long k = k0, Dhi = 0, kh = 0;
    while (!done) {
      int pt = pre[tix[lvl]].p, jt = (pt - 1) / 3, st_ = pre[tix[lvl]].s;
      long long y = 2LL * (long long)k - 1 + st_;
      if (y + 2 > (1LL << ent[tix[lvl]])) { done = 2; break; }           /* IR at a level */
      int up = lvl + 1, sg = sig[up];
      unsigned long long x = (unsigned long long)(y + (PLANT4 == 3 ? 1 : 2)) * (1ULL << (2 * sg)) - w[up], Bu; int nb;
      if (up < H) { int ju = (pre[tix[up]].p - 1) / 3; Bu = 1ULL << (ju - 1); nb = ju - 1; }
      else { Bu = 1ULL << (m - 1); nb = m - 1; if (x > Bu) { done = 3; break; } }
      unsigned long long ku = (x + Bu - 1) / Bu, Du = ku * Bu - x;
      if (!mkU(jt, &Wl, &U)) { done = 4; break; }
      if (Du & 1) {                                                        /* exit S at x_up (DY-1) */
        int L0 = lowrun1(Du), K = L0 - 1; ii = L0 + 1;
        T.len = 0; for (int q = 0; q < sg + (PLANT4 == 2 ? 0 : 1); q++) apps(&T, "1110"); apps(&T, "11100"); appw(&T, &U, 0);
        word_.len = 0;
        if (K == 0) { apps(&word_, "10"); appw(&word_, &T, 1); }
        else { static word t2; if (!Apow(&T, 1LL << (K - 1), &t2)) { done = 4; break; } rep(&word_, 1, 3 * K); app(&word_, 0); appw(&word_, &t2, 0); hasK = 1; }
        exitlvl = up; exkind = 0; Dhi = Du >> ii; kh = ku; done = 1; break;
      }
      NW.len = 0; apps(&NW, "1010"); for (int q = 0; q < sg; q++) apps(&NW, "1110"); app(&NW, 0); appw(&NW, &U, 0);   /* exit C (DY-2) */
      int L; unsigned long long c1; int b = firstlong(Du, nb, &L, &c1);
      if (b >= 0) {
        if (!s0word(&NW, b, L, c1, &word_)) { done = 4; break; }
        ii = L + 1 + b; if (L > 2) hasK = 1;
        exitlvl = up; exkind = 1; Dhi = Du >> ii; kh = ku; done = 1; break;
      }
      if (up >= H) { done = 5; break; }                                     /* DY-R */
      if (!Apow(&NW, 2LL * (long long)Du, &Wl)) { done = 4; break; }
      lvl = up; k = ku;
    }
    if (done != 1) { if (done == 4) unc++; else sk[done == 5 ? 6 : done + 2]++; continue; }
    if (!Apow(&word_, (long long)Dhi + (PLANT4 == 1 ? 1 : 0), &Y)) { unc++; continue; }
    int npred, top = exitlvl < H;
    if (top) {
      int pidx = tix[exitlvl], pn = pre[pidx].p - 3 * ii; if (pn < 1) { sk[7]++; continue; }
      long long yk = 2LL * (long long)kh - 1 + pre[pidx].s, Rf = (1LL << ent[pidx]) - yk;
      if (Rf < 0) { sk[7]++; continue; }
      T.len = 0; rep(&T, 1, pn + 2); app(&T, 0); appw(&T, &Y, 0);
      if (!Apow(&T, Rf, &word_)) { unc++; continue; }
      if (!enc(pre, pidx, &word_, &full)) { sk[3]++; continue; }
      npred = 3 * m + 1 + 3;
    } else { full = Y; npred = 3 * m + 1 + 3 - 3 * ii; }
    trim(&full);
    /* ---- TM ---- */
    Rc.len = 0; app(&Rc, 0); rep(&Rc, 1, 3 * m + 1); app(&Rc, 0); appw(&Rc, &X, 0);
    Lc.len = 0; int h, mh;
    int r = runto(&Lc, &Rc, proot, 0, &h, &mh, STEPLIM);
    if (r) { fail++; if (r == -1) printf("HALT\n"); continue; }
    readR(h, &R); int n2 = 0, q = 1; while (q < R.len && R.c[q] == 1) { n2++; q++; }
    X2.len = 0; for (int z = q + 1; z < R.len; z++) app(&X2, R.c[z]); trim(&X2);
    int ex = exitlvl > 5 ? 5 : exitlvl;
    if (n2 == npred && weq(&X2, &full)) {
      eq++; kind[exkind][ex][top]++; if (hasK) kpos++; if (RAFLAG) withra++;
      int nom, nd = countdelta(&X2, &nom); if (nd > 0) withdelta++; if (nom > 0) { withomega++; if (getenv("DUMP") && withomega <= 3) wprint("OMEGA?", &X2); }
    } else {
      df++; dkind[exkind][ex][top]++;
      if (df <= 3) { printf("DIFF m=%d H=%d exit=%s@%d top=%d i=%d n2=%d npred=%d\n", m, H, exkind ? "S0" : "S", exitlvl, top, ii, n2, npred); wprint("X ", &X); wprint("TM", &X2); wprint("PR", &full); }
    }
  }
  printf("FT-3 births (Omega climbs): equal %ld DIFFER %ld uncovered %ld TMfail %ld\n", eq, df, unc, fail);
  printf("  skipped: need %ld  kmax %ld  nu %ld  enc %ld  IR-level %ld  IR-root %ld  DY-R %ld  top %ld\n", sk[0], sk[1], sk[2], sk[3], sk[4], sk[5], sk[6], sk[7]);
  for (int a = 0; a < 2; a++) for (int l = 1; l < 6; l++) for (int tt = 0; tt < 2; tt++)
    if (kind[a][l][tt] || dkind[a][l][tt]) printf("  exit %-2s at level %d%s, top %s: equal %ld differ %ld\n", a ? "S0" : "S", l, l == 5 ? "+" : "", tt ? "feeder" : "root", kind[a][l][tt], dkind[a][l][tt]);
  printf("  equal with K>=1 (DY-1 frame steps or K'>=1): %ld; TM root return still holding a Delta pair: %ld, an Omega digit: %ld; with an RA/RB inside some predicted A-step (EXT, or a second birth): %ld\n", kpos, withdelta, withomega, withra);
  printf("TM steps %lld\n", TOTST);
  return 0;
}
