/* agHH_walk.c (agent HH, 2027-01-02): plain-TM tests of the GENERAL forms of the frame-walk lemma HH-W
 * (EA-1 for every K, DY-1 for every K, DY-0 for every m) and of the birth maps FT-1 (CUT) and FT-2 (level-0 D'1)
 * for root-fed and one-ticker feeder-fed words, with large K / i.  No calculus: every "A^N(Z)" is N runs of the TM
 * call T_4 on Z alone (HF's Atm).  The TM table, call runner, digit encoder and A-iteration are copied from
 * agHF_test.c (agent HF); the modes below are new.
 *
 *   agHH_walk 1 SEED TRIALS   residue-1 walk:  Lam 1^c 0^(3K+1) | 1X'  ->  first A0 event with L = Lam 1^(c-1), R = 1...
 *                             predicted R = 1^(3K+1) 0 A^(2^(K-1))(X)  (K >= 1),  1 1 0 tl X  (K = 0)       [EA-1, DY-1]
 *   agHH_walk 2 SEED TRIALS   residue-2 walk:  Gam | 0 1^(3m) 0 Y  ->  first A0 event with L = Gam 111 0 0 1^j, R = 1...
 *                             predicted j = 3m-4, R = 1 A^(2^(m-2))(Y)  (m >= 2);  j = 0, R = Y (m = 1)         [DY-0]
 *   agHH_walk 3 SEED TRIALS   births: root call | 0 1^(3m+1) 0 [D_p.s0] V W  ->  next root return, vs FT-1/FT-2 built
 *                             from the cell-level EA-1 / D1 words, FT-S (floor(D/2^i) more A-ticks) and EH-1 (top).
 *   env: KMAX (mode 1, default 9), MMAX (mode 2/3, default 10/13), MAXN (random list length, default 8),
 *        PLANT=1: predict 2^(K-1)+1 ticks (mode 1) / 2^(m-2)+1 (mode 2) / D_hi+1 (mode 3).  Must give DIFFER > 0.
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
static int Apow(const word *Z, long long c, word *out) {
  static word a, b; a = *Z; int fl = 1;
  for (long long i = 0; i < c; i++) { int r = Atm(&a, &b); if (!r) return 0; if (r == 2) fl = 2; a = b; }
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

static int lowrun(unsigned long long D, int *start) { int b = 0; while (!((D >> b) & 1)) b++; int L = 0; while ((D >> (b + L)) & 1) L++; *start = b; return L; }

int main(int argc, char **argv) {
  parse();
  if (getenv("PLANT")) PLANT = atoi(getenv("PLANT"));
  if (getenv("MAXN")) MAXN = atoi(getenv("MAXN"));
  int mode = argc > 1 ? atoi(argv[1]) : 1;
  rs = argc > 2 ? strtoull(argv[2], 0, 10) * 0x9E3779B97F4A7C15ULL + 1 : 1;
  long trials = argc > 3 ? atol(argv[3]) : 1000;
  static word X, Lc, Rc, R, pr, A1;
  if (mode == 1) {
    int KMAX = getenv("KMAX") ? atoi(getenv("KMAX")) : 9;
    long eq = 0, df = 0, unc = 0, fail = 0, readbelow = 0, withra = 0, perK[40] = {0};
    for (long t = 0; t < trials; t++) {
      randX(&X);
      int K = rr(KMAX + 1), c = 1 + rr(9), gl = rr(7);
      Lc.len = 0; for (int i = 0; i < gl; i++) app(&Lc, rr(2));
      for (int i = 0; i < c; i++) app(&Lc, 1);
      for (int i = 0; i < 3 * K + 1; i++) app(&Lc, 0);
      /* prediction */
      pr.len = 0; int ar = 1;
      if (K == 0) { apps(&pr, "110"); appw(&pr, &X, 1); }
      else {
        long long N = (1LL << (K - 1)) + (PLANT == 1 ? 1 : 0);
        ar = Apow(&X, N, &A1); if (!ar) { unc++; continue; }
        for (int i = 0; i < 3 * K + 1; i++) app(&pr, 1);
        app(&pr, 0); appw(&pr, &A1, 0);
      }
      trim(&pr);
      int tgt = TS / 2 - (3 * K + 1) - 1, h, mh;
      int r = runto(&Lc, &X, p1, &tgt, &h, &mh, STEPLIM);
      if (r) { fail++; printf("FAIL code %d K=%d\n", r, K); wprint("X", &X); continue; }
      if (mh < tgt) readbelow++;
      /* Lam 1^(c-1) intact */
      int bad = 0; for (int i = 0; i < gl + c - 1; i++) if (tp[TS / 2 - (3 * K + 1) - c - gl + i] != Lc.c[i]) bad = 1;
      if (bad) readbelow++;
      readR(h, &R); trim(&R);
      if (weq(&R, &pr)) { eq++; perK[K]++; if (ar == 2) withra++; }
      else { df++; if (df <= 3) { printf("DIFF K=%d c=%d\n", K, c); wprint("X", &X); wprint("TM", &R); wprint("PR", &pr); } }
    }
    printf("HH-W residue 1 (EA-1/DY-1, K<=%d): equal %ld DIFFER %ld uncovered %ld fail %ld read-below/ctx-changed %ld; equal with RA inside an A-step %ld\n",
           KMAX, eq, df, unc, fail, readbelow, withra);
    printf("  per K:"); for (int k = 0; k <= KMAX; k++) printf(" %d:%ld", k, perK[k]); printf("\n");
  } else if (mode == 2) {
    int MMAX = getenv("MMAX") ? atoi(getenv("MMAX")) : 10;
    long eq = 0, df = 0, unc = 0, fail = 0, readbelow = 0, withra = 0, perM[40] = {0};
    for (long t = 0; t < trials; t++) {
      randX(&X);
      int m = 1 + rr(MMAX), gl = rr(8);
      Lc.len = 0; for (int i = 0; i < gl; i++) app(&Lc, rr(2));
      Rc.len = 0; app(&Rc, 0); for (int i = 0; i < 3 * m; i++) app(&Rc, 1); app(&Rc, 0); appw(&Rc, &X, 0);
      pr.len = 0; int ar = 1, jpred;
      if (m == 1) { jpred = 0; appw(&pr, &X, 0); }
      else {
        long long N = (1LL << (m - 2)) + (PLANT == 1 ? 1 : 0);
        ar = Apow(&X, N, &A1); if (!ar) { unc++; continue; }
        jpred = 3 * m - 4; app(&pr, 1); appw(&pr, &A1, 0);
      }
      trim(&pr);
      int g = TS / 2, h, mh;
      int r = runto(&Lc, &Rc, p2, &g, &h, &mh, STEPLIM);
      if (r) { fail++; printf("FAIL code %d m=%d\n", r, m); wprint("Y", &X); continue; }
      if (mh < g) readbelow++;
      for (int i = 0; i < gl; i++) if (tp[g - gl + i] != Lc.c[i]) { readbelow++; break; }
      readR(h, &R); trim(&R);
      int j = h - (g + 5);
      if (j == jpred && weq(&R, &pr)) { eq++; perM[m]++; if (ar == 2) withra++; }
      else { df++; if (df <= 3) { printf("DIFF m=%d j=%d jpred=%d\n", m, j, jpred); wprint("Y", &X); wprint("TM", &R); wprint("PR", &pr); } }
    }
    printf("HH-W residue 2 (DY-0, m<=%d): equal %ld DIFFER %ld uncovered %ld fail %ld read-below/ctx-changed %ld; equal with RA inside an A-step %ld\n",
           MMAX, eq, df, unc, fail, readbelow, withra);
    printf("  per m:"); for (int k = 1; k <= MMAX; k++) printf(" %d:%ld", k, perM[k]); printf("\n");
  } else if (mode == 5) {   /* single residue-2 case: agHH_walk 5 M WORD [LIMIT] */
    int m = atoi(argv[2]); mkw(&X, argv[3]); long long lim = argc > 4 ? atoll(argv[4]) : STEPLIM;
    long long s0 = TOTST; int ar = Apow(&X, 1LL << (m - 2), &A1);
    printf("Apow %d steps %lld\n", ar, TOTST - s0);
    Lc.len = 0; Rc.len = 0; app(&Rc, 0); for (int i = 0; i < 3 * m; i++) app(&Rc, 1); app(&Rc, 0); appw(&Rc, &X, 0);
    int g = TS / 2, h, mh; s0 = TOTST;
    int r = runto(&Lc, &Rc, p2, &g, &h, &mh, lim);
    printf("run %d steps %lld\n", r, TOTST - s0);
    if (!r) { readR(h, &R); trim(&R); pr.len = 0; app(&pr, 1); appw(&pr, &A1, 0); trim(&pr); printf("j=%d equal=%d\n", h - g - 5, weq(&R, &pr)); }
  } else if (mode == 3) {
    int MMAX = getenv("MMAX") ? atoi(getenv("MMAX")) : 13;
    static const char *WC[4] = {"", "1", "10011", "1001011"}, *WR[4] = {"", "", "11", "1011"};
    long eq[2][2] = {{0}}, df[2][2] = {{0}}, unc = 0, fail = 0, skip = 0, withra = 0, maxK = 0, maxi = 0;
    long perK[2][40] = {{0}};
    for (long t = 0; t < trials; t++) {
      int m = 3 + rr(MMAX - 2), fed = rr(2), wc = rr(4);          /* fed 0 = root-fed, 1 = one ticker D_p.s0 */
      int jt = 0, s0 = 0; unsigned long long B, D, c, k0 = 1;
      if (fed) { jt = 2 + rr(m - 1 < 12 ? m - 1 : 11); if (jt > 12) jt = 12; s0 = rr(2); B = 1ULL << (jt - 1); }
      else B = 1ULL << (m - 1);
      int want = rr(2);                                            /* 0: CUT (D odd), 1: level-0 D'1 */
      int lb = 0; while ((1ULL << (lb + 1)) <= B) lb++;           /* B = 2^lb */
      if (lb < 1) { skip++; continue; }
      if (want == 0) {
        int L = 1 + rr(lb); if (L > lb) L = lb;
        D = (1ULL << L) - 1;
        if (L + 1 < lb) D |= ((unsigned long long)rnd() << (L + 1)) & (B - 1);
      } else {
        if (lb < 3) { skip++; continue; }
        int b = 1 + rr(lb - 2), L = 2 + rr(lb - b - 1 > 0 ? lb - b - 1 : 1); if (b + L > lb) L = lb - b; if (L < 2) { skip++; continue; }
        D = ((1ULL << L) - 1) << b;
        /* bits below b: single runs only (random sparse), bit b-1 must be 0 */
        for (int q = 0; q + 1 < b; q++) if (rr(2) && !(q > 0 && ((D >> (q - 1)) & 1))) D |= 1ULL << q;
        if (b + L + 1 < lb) D |= ((unsigned long long)rnd() << (b + L + 1)) & (B - 1);
      }
      if (D >= B) { skip++; continue; }
      if (fed) {
        unsigned long long npass = ((1ULL << (m - 1)) + 1 - s0) / 2;
        if (npass < 1) { skip++; continue; }
        k0 = 1 + rnd() % (npass < 6 ? npass : 6);
        c = k0 * B - D;
      } else c = B - D;
      if (c < 1) { skip++; continue; }
      int nu = 1; while (nu < 30 && (1ULL << (2 * nu)) < c) nu++;
      nu += rr(2); if (nu > 30) { skip++; continue; }
      unsigned long long cap = 1ULL << (2 * nu), val = cap - c;
      if (wc == 0 && val < (cap >> 1)) { skip++; continue; }       /* blank W: EXT would share the call */
      if (2 * nu > 60) { skip++; continue; }
      dig l[64]; int nl = 0;
      if (fed) { l[nl].p = 3 * jt + 1; l[nl].s = s0; nl++; }
      for (int q = 0; q < nu; q++) { l[nl].p = 3; l[nl].s = (int)((val >> (2 * q)) & 3); nl++; }
      static word Z, Xw; mkw(&Z, WC[wc]);
      if (!enc(l, nl, &Z, &Xw)) { skip++; continue; }
      /* ---- prediction ---- */
      int st, L = lowrun(D == 0 ? 1 : D, &st), i, K, typ;
      static word OW, Y, T, full;
      OW.len = 0;
      if (D & 1) {                       /* FT-1: CUT on 0^(3L), i = L+1, K = L-1 */
        typ = 0; i = L + 1; K = L - 1;
        if (K == 0) { apps(&OW, "10110"); for (int q = 0; q < nu + 1; q++) apps(&OW, "1110"); apps(&OW, WR[wc]); }
        else {
          T.len = 0; for (int q = 0; q < nu + 2; q++) apps(&T, "1110"); apps(&T, WR[wc]);
          if (!Apow(&T, 1LL << (K - 1), &Y)) { unc++; continue; }
          for (int q = 0; q < 3 * K; q++) app(&OW, 1); app(&OW, 0); appw(&OW, &Y, 0);
        }
      } else {                            /* FT-2: first run of length >= 2 at (b, L) */
        typ = 1;
        int b = 0, LL = 0; unsigned long long d = D;
        { int pos = 0; b = -1;
          while (pos < 63) { while (pos < 63 && !((d >> pos) & 1)) pos++; if (pos >= 63) break; int l2 = 0; while (((d >> (pos + l2)) & 1)) l2++; if (l2 >= 2) { b = pos; LL = l2; break; } pos += l2; } }
        if (b < 0) { skip++; continue; }
        i = LL + 1 + b; K = LL - 2; int mu = b + 1, u = 3 * mu - 2;
        T.len = 0; apps(&T, "1010"); for (int q = 0; q < nu; q++) apps(&T, "1110"); apps(&T, WR[wc]);
        long long pre = 2LL * (long long)(D & ((1ULL << b) - 1)) + (1LL << (b - 1));
        if (!Apow(&T, pre, &Y)) { unc++; continue; }
        if (K == 0) { apps(&OW, "101100"); for (int q = 0; q < u; q++) app(&OW, 1); app(&OW, 0); appw(&OW, &Y, 0); }
        else {
          T.len = 0; apps(&T, "11100"); for (int q = 0; q < u; q++) app(&T, 1); app(&T, 0); appw(&T, &Y, 0);
          static word Y2; if (!Apow(&T, 1LL << (K - 1), &Y2)) { unc++; continue; }
          for (int q = 0; q < 3 * K; q++) app(&OW, 1); app(&OW, 0); appw(&OW, &Y2, 0);
        }
      }
      long long Dhi = (long long)(D >> i) + (PLANT == 1 ? 1 : 0);
      if (!Apow(&OW, Dhi, &Y)) { unc++; continue; }
      int npred;
      full.len = 0;
      if (fed) {
        int pn = 3 * jt + 1 - 3 * i; if (pn < 1) { skip++; continue; }
        T.len = 0; for (int q = 0; q < pn + 2; q++) app(&T, 1); app(&T, 0); appw(&T, &Y, 0);
        long long y = 2LL * (long long)k0 - 1 + s0, Rf = (1LL << (m - 1)) - y;
        if (Rf < 0) { skip++; continue; }
        int ar = Apow(&T, Rf, &full); if (!ar) { unc++; continue; } if (ar == 2) withra++;
        npred = 3 * m + 1 + 3;
      } else { full = Y; npred = 3 * m + 1 + 3 - 3 * i; }
      trim(&full);
      /* ---- TM ---- */
      Rc.len = 0; app(&Rc, 0); for (int q = 0; q < 3 * m + 1; q++) app(&Rc, 1); app(&Rc, 0); appw(&Rc, &Xw, 0);
      Lc.len = 0; int h, mh;
      int r = runto(&Lc, &Rc, proot, 0, &h, &mh, STEPLIM);
      if (r) { fail++; if (r == -1) printf("HALT\n"); continue; }
      readR(h, &R); int n2 = 0, q = 1; while (q < R.len && R.c[q] == 1) { n2++; q++; }
      static word X2; X2.len = 0; for (int z = q + 1; z < R.len; z++) app(&X2, R.c[z]); trim(&X2);
      if (n2 == npred && weq(&X2, &full)) { eq[typ][fed]++; if (K > maxK) maxK = K; if (i > maxi) maxi = i; if (K >= 0 && K < 40) perK[typ][K]++; }
      else { df[typ][fed]++; if (df[typ][fed] <= 2) { printf("DIFF typ=%d fed=%d m=%d jt=%d s0=%d nu=%d W=%s D=%llu c=%llu k0=%llu i=%d K=%d n2=%d npred=%d\n", typ, fed, m, jt, s0, nu, WC[wc], D, c, k0, i, K, n2, npred); wprint("X ", &Xw); wprint("TM", &X2); wprint("PR", &full); } }
    }
    printf("births FT-1 (CUT):        root-fed equal %ld DIFFER %ld | feeder-fed equal %ld DIFFER %ld\n", eq[0][0], df[0][0], eq[0][1], df[0][1]);
    printf("births FT-2 (D'1 lvl 0):  root-fed equal %ld DIFFER %ld | feeder-fed equal %ld DIFFER %ld\n", eq[1][0], df[1][0], eq[1][1], df[1][1]);
    printf("uncovered %ld fail %ld skipped %ld; top tail with RA inside %ld; max K %ld, max i %ld\n", unc, fail, skip, withra, maxK, maxi);
    printf("  CUT equal per K:"); for (int k = 0; k < 20; k++) printf(" %d:%ld", k, perK[0][k]); printf("\n");
    printf("  D'1 equal per K':"); for (int k = 0; k < 20; k++) printf(" %d:%ld", k, perK[1][k]); printf("\n");
  }
  printf("TM steps %lld\n", TOTST);
  return 0;
}
