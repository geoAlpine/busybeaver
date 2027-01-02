/* agHF_test.c (agent HF, 2027-01-02): independent plain-TM tests of DU-1 (T_{3m+1} = A^(2^(m-1))), DU-2 (digit
 * odometer, with an arbitrary tail Z and the borrow relaxation), Lemma EJ-A (power-of-2 walk, closed form) and the
 * EXT leaf values A(1010$) = 1101011, A(1101011) = 1001011 used by FO-1/FO-2.  Written from scratch: own TM table
 * (parsed from the machine string), own call runner with the return test L = G 0^z 1^j & R starts with 1, own digit
 * encoder, own per-tick odometer, own closed-form EJ-A walk.  No calculus is used: every prediction of the form
 * "A^c(Z)" is computed by running the TM call T_4 on Z alone c times (A := T_4, DU-1 with m = 1, certified T4 rules).
 *
 *   agHF_test 1 SEED TRIALS     DU-1 on random words:  TM T_{3m+1}(Z)  vs  (TM T_4)^(2^(m-1))(Z),  m = 1..4
 *   agHF_test 2 SEED TRIALS     DU-2 odometer:  (TM T_4)^N (enc(l) Z)  vs  enc(l + N) . (TM T_4)^cz (Z)
 *   agHF_test 3 SEED TRIALS     EJ-A:  TM T_{3a+1}(enc(l) Z) with base b and random G 0^z  vs  closed-form walk
 *   agHF_test 4                 EXT leaf and end-word values; DU-4 index check of S_m (m <= 22)
 *   env: MAXN (list length, default 8), AMAX (a <= AMAX in mode 3, default 7), BIGP=1 (also D16, D22).
 *   PLANT=1 (mode 3): wrong closed form (D_p carry exponent e+j-1); PLANT=2 (mode 2): D3 carry on 2->3.  Must be caught.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *MS = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int TW[6][2], TM_[6][2], TN[6][2]; /* write, move (+1/-1), next (-1 halt) */

static void parse(void) {
  for (int s = 0; s < 6; s++)
    for (int r = 0; r < 2; r++) {
      const char *t = MS + s * 7 + r * 3;
      if (t[0] == '-') { TN[s][r] = -1; continue; }
      TW[s][r] = t[0] - '0'; TM_[s][r] = t[1] == 'R' ? 1 : -1; TN[s][r] = t[2] - 'A';
    }
}

#define TS (1 << 18)
static unsigned char tp[TS];
static long long STEPLIM = 400000000LL, TOTST = 0;

typedef struct { int len; unsigned char c[8192]; } word;

static unsigned long long rs;
static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); }
static int rr(int n) { return (int)(rnd() % (unsigned)n); }

static void trim(word *w) { while (w->len > 0 && w->c[w->len - 1] == 0) w->len--; }
static int weq(const word *a, const word *b) {
  return a->len == b->len && memcmp(a->c, b->c, a->len) == 0;
}
static void wprint(const char *tag, const word *w) {
  printf("%s ", tag);
  for (int i = 0; i < w->len && i < 200; i++) putchar('0' + w->c[i]);
  if (w->len == 0) printf("$");
  putchar('\n');
}

/* Run the call  G 0^z 1^b | 0 1^k 0 X  (z = -1: blank below the base, G ignored).
 * Returns the value j+2 at the first later A0 event with L = G 0^z 1^j and R starting with 1; *out = W (R = 1 W).
 * -1 halt, -2 step limit, -3 G 0^z was touched, -4 tape.  *ra, *rb count RA / RB events seen before the return. */
static int call(const word *G, int z, int b, int k, const word *X, word *out, int *ra, int *rb) {
  int P0 = TS / 2;
  int glen = (z < 0) ? 0 : G->len, zz = (z < 0) ? 0 : z;
  int lo = P0 - b - zz - glen - 2, hi = P0 + 2 + k + 2 + X->len + 2;
  if (lo < 100) return -4;
  memset(tp + lo - 50, 0, (size_t)(hi - lo + 100));
  for (int i = 0; i < glen; i++) tp[P0 - b - zz - glen + i] = G->c[i];
  for (int i = 0; i < b; i++) tp[P0 - b + i] = 1;
  int p = P0 + 2; tp[p++] = 0;
  for (int i = 0; i < k; i++) tp[p++] = 1;
  tp[p++] = 0;
  for (int i = 0; i < X->len; i++) tp[p++] = X->c[i];
  int mn = lo, mx = p + 2;
  int gz = P0 - b;           /* first cell above G 0^z */
  int h = P0, s = 0; long long st = 0;
  *ra = *rb = 0;
  (void)hi;
  for (;;) {
    int r = tp[h], ns = TN[s][r];
    if (ns < 0) return -1;
    int mv = TM_[s][r];
    tp[h] = (unsigned char)TW[s][r]; h += mv; s = ns; st++; TOTST++;
    if (h < 60 || h > TS - 60) return -4;
    if (h < mn) mn = h;
    if (h > mx) mx = h;
    if (st > STEPLIM) return -2;
    if (s == 0 && tp[h] == 0 && tp[h + 1] == 0) {   /* A0 event */
      /* G 0^z intact? */
      if (z >= 0) {
        for (int i = 0; i < glen; i++) if (tp[P0 - b - zz - glen + i] != G->c[i]) return -3;
        for (int i = 0; i < zz; i++) if (tp[P0 - b - zz + i] != 0) return -3;
        if (h < gz) return -3;
      }
      if (tp[h + 2] == 0 && tp[h + 3] == 0) { (*ra)++; continue; }
      if (tp[h + 2] == 0) continue;               /* I event */
      /* R starts with 1: return test */
      int ok = 1, j;
      if (z >= 0) {
        for (int i = gz; i < h; i++) if (tp[i] != 1) { ok = 0; break; }
        j = h - gz;
      } else {
        j = 0; int q = h - 1;
        while (tp[q] == 1) { j++; q--; }
        for (int i = mn - 2; i <= q; i++) if (tp[i]) { ok = 0; break; }
      }
      if (ok) {
        out->len = 0;
        for (int i = h + 3; i <= mx + 2; i++) { if (out->len >= 8190) return -4; out->c[out->len++] = tp[i]; }
        trim(out);
        return j + 2;
      }
      /* not a return: RB? top of L = 1^jj then 0 0 then 1 */
      { int q = h - 1; while (tp[q] == 1) q--; if (tp[q - 1] == 0 && tp[q - 2] == 1) (*rb)++; }
    }
  }
}

static const word EMPTY = {0, {0}};
/* A := TM T_4 at blank base 0.  Returns 1 if clean (value 7, no RA/RB), 2 if value 7 but RA/RB occurred, 0 else */
static int Atm(const word *Z, word *out) {
  int ra, rb; word t;
  if (Z->len == 0 || Z->c[0] != 1) return 0;
  int v = call(&EMPTY, -1, 0, 4, Z, &t, &ra, &rb);
  if (v != 7) return 0;
  *out = t;
  return (ra || rb) ? 2 : 1;
}

/* ---- digits ---- */
typedef struct { int p, s; } dig; /* p = 3 for D3, else p = 3j+1 >= 4 */
static void app(word *w, int bit) { w->c[w->len++] = (unsigned char)bit; }
/* enc(l) . Z ; returns 0 if a borrow needs a 1 that is not there (Z nonblank starting with 0) */
static int enc(const dig *l, int n, const word *Z, word *out) {
  word y = *Z; trim(&y);
  for (int i = n - 1; i >= 0; i--) {
    word t; t.len = 0;
    int p = l[i].p, s = l[i].s, off = 0;
    if (p == 3) {
      const char *pat = s == 0 ? "1110" : s == 1 ? "1010" : s == 2 ? "11110" : "10110";
      for (const char *c = pat; *c; c++) app(&t, *c - '0');
      if (s >= 2) { if (y.len == 0) off = 0; else if (y.c[0] != 1) return 0; else off = 1; }
    } else {
      if (s == 1) { for (int k = 0; k < p + 2; k++) app(&t, 1); app(&t, 0); }
      else { app(&t, 1); app(&t, 0); for (int k = 0; k < p; k++) app(&t, 1); app(&t, 0); }
    }
    if (t.len + y.len - off > 8000) return 0;
    memcpy(t.c + t.len, y.c + off, (size_t)(y.len - off)); t.len += y.len - off;
    y = t;
  }
  trim(&y); *out = y; return 1;
}

/* per-tick odometer: apply N ticks to l (n digits); ticks into Z are counted in *cz.
 * returns 1 ok, 0 uncovered (borrow from blank Z or Z starting with 0) */
static int PLANT = 0, BIGP = 0, MAXN = 8, AMAX = 7;
static int odo_tick(dig *l, int n, int i, long long cnt, long long *cz, const word *Z) {
  while (cnt > 0) {
    if (i >= n) { *cz += cnt; return 1; }
    dig *d = &l[i];
    if (d->p == 3) {
      /* process up to the next carry */
      long long tocarry = 4 - d->s;           /* ticks until 3 -> 0 */
      if (cnt < tocarry) {
        int ns = d->s + (int)cnt;
        if (d->s <= 1 && ns >= 2 && i == n - 1 && (Z->len == 0 || Z->c[0] != 1)) return 0;
        if (PLANT == 2 && d->s <= 1 && ns >= 3) { if (!odo_tick(l, n, i + 1, 1, cz, Z)) return 0; }
        d->s = ns; return 1;
      }
      if (d->s <= 1 && i == n - 1 && (Z->len == 0 || Z->c[0] != 1)) return 0; /* passes 1 -> 2 */
      cnt -= tocarry; d->s = 0;
      if (!odo_tick(l, n, i + 1, 1, cz, Z)) return 0;
      /* now full cycles of 4 */
      long long full = cnt / 4;
      if (full) {
        if (i == n - 1 && (Z->len == 0 || Z->c[0] != 1)) return 0;
        if (!odo_tick(l, n, i + 1, full, cz, Z)) return 0;
        cnt -= 4 * full;
      }
      continue;   /* remainder < 4 handled by the branch above */
    } else {
      int j = (d->p - 1) / 3;
      long long c01 = (cnt + 1 - d->s) / 2;   /* number of 0 -> 1 transitions */
      d->s = (int)((d->s + cnt) % 2);
      long long pass = c01 << (j - 1);
      cnt = 0;
      if (pass) { if (!odo_tick(l, n, i + 1, pass, cz, Z)) return 0; }
      return 1;
    }
  }
  return 1;
}

/* closed-form EJ-A walk for N = 2^e0 ticks.  Returns 1 ok, 0 uncovered.  *cz = ticks into Z (0 or power of 2). */
static int ejwalk(dig *l, int n, int e0, long long *cz, const word *Z) {
  long long c = 1LL << e0; int e = e0;   /* carry c = 2^e, or 0 */
  int zok = (Z->len > 0 && Z->c[0] == 1);
  *cz = 0;
  for (int i = 0; i < n && c; i++) {
    dig *d = &l[i]; int last = (i == n - 1);
    if (d->p == 3) {
      if (e >= 2) { if (last && !zok) return 0; e -= 2; c = 1LL << e; }
      else {
        int ns = d->s + (1 << e);
        if (d->s <= 1 && ns >= 2 && last && !zok) return 0;
        if (ns >= 4) { d->s = ns - 4; e = 0; c = 1; } else { d->s = ns; c = 0; }
      }
    } else {
      int j = (d->p - 1) / 3;
      if (e >= 1) { e = e + j - 2 + (PLANT == 1 ? 1 : 0); c = 1LL << e; }
      else { if (d->s == 0) { d->s = 1; e = j - 1; c = 1LL << e; } else { d->s = 0; c = 0; } }
    }
  }
  *cz = c;
  return 1;
}

static const char *ZPOOL[] = {"", "1", "11", "1011", "1110", "1010", "1101011", "1001011", "11011", "10011",
                              "110", "1110111", "101", "11101110", "1001", "10110", "1111011", "10010111"};
#define NZ ((int)(sizeof ZPOOL / sizeof *ZPOOL))
static void mkw(word *w, const char *s) { w->len = 0; for (; *s; s++) app(w, *s - '0'); }

static int randlist(dig *l, int maxn) {
  int n = 1 + rr(maxn);
  static const int PS[] = {4, 7, 10, 13, 16, 22};
  for (int i = 0; i < n; i++) {
    if (rr(3) == 0) { l[i].p = PS[rr(BIGP ? 6 : 4)]; l[i].s = rr(2); }
    else { l[i].p = 3; l[i].s = rr(4); }
  }
  return n;
}
static void randZ(word *Z) {
  if (rr(4) == 0) { Z->len = 0; int L = 1 + rr(8); app(Z, 1); for (int i = 1; i < L; i++) app(Z, rr(2)); }
  else mkw(Z, ZPOOL[rr(NZ)]);
}
/* A^c(Z) by TM; returns 1 ok (all clean), 2 ok with RA/RB in some step, 0 fail */
static int Apow(const word *Z, long long c, word *out) {
  word a = *Z, b; int fl = 1;
  for (long long i = 0; i < c; i++) { int r = Atm(&a, &b); if (!r) return 0; if (r == 2) fl = 2; a = b; }
  *out = a; return fl;
}

int main(int argc, char **argv) {
  parse();
  if (getenv("PLANT")) PLANT = atoi(getenv("PLANT"));
  if (getenv("BIGP")) BIGP = atoi(getenv("BIGP"));
  if (getenv("MAXN")) MAXN = atoi(getenv("MAXN"));
  if (getenv("AMAX")) AMAX = atoi(getenv("AMAX"));
  int mode = argc > 1 ? atoi(argv[1]) : 4;
  rs = argc > 2 ? strtoull(argv[2], 0, 10) * 0x9E3779B97F4A7C15ULL + 1 : 1;
  long trials = argc > 3 ? atol(argv[3]) : 1000;
  word Z, X, r1, r2, pr;
  if (mode == 1) {
    long eq = 0, df = 0, c1d2 = 0, d1c2 = 0, bothd = 0, lawf = 0;
    for (long t = 0; t < trials; t++) {
      /* random word starting with 1: either random bits or enc(list).Z */
      if (rr(2)) { X.len = 0; int L = 2 + rr(30); app(&X, 1); for (int i = 1; i < L; i++) app(&X, rr(4) ? 1 : 0); trim(&X); }
      else { dig l[32]; int n = randlist(l, MAXN); randZ(&Z); if (!enc(l, n, &Z, &X)) continue; }
      int m = 1 + rr(AMAX < 8 ? AMAX : 8), ra, rb;
      int v = call(&EMPTY, -1, 0, 3 * m + 1, &X, &r1, &ra, &rb);
      int c1 = (v == 3 * m + 4 && !ra && !rb);
      if (v > 0 && v != 3 * m + 4 && !ra && !rb) lawf++;
      int c2 = Apow(&X, 1LL << (m - 1), &r2) == 1;
      if (c1 && c2) { if (weq(&r1, &r2)) eq++; else { df++; if (df < 5) { wprint("X", &X); wprint("T", &r1); wprint("A", &r2); } } }
      else if (c1) c1d2++; else if (c2) d1c2++; else bothd++;
    }
    printf("DU-1 (TM T_{3m+1} vs (TM T_4)^(2^(m-1))): equal %ld, DIFFER %ld, T clean/A-iter dirty %ld, T dirty/A-iter clean %ld, both dirty %ld, clean-but-law-fails %ld\n",
           eq, df, c1d2, d1c2, bothd, lawf);
  } else if (mode == 2) {
    long eq = 0, df = 0, unc = 0, dirty = 0, withz = 0, ext = 0;
    for (long t = 0; t < trials; t++) {
      dig l[32], l2[32]; int n = randlist(l, MAXN); randZ(&Z);
      if (!enc(l, n, &Z, &X)) continue;
      int N = 1 + rr(24);
      memcpy(l2, l, sizeof l);
      long long cz = 0;
      if (!odo_tick(l2, n, 0, N, &cz, &Z)) { unc++; continue; }
      if (cz > 1024) { unc++; continue; }
      word Zc; int zr = Apow(&Z, cz, &Zc);
      if (!zr) { unc++; continue; }
      if (!enc(l2, n, &Zc, &pr)) { unc++; continue; }
      int ar = Apow(&X, N, &r1);
      if (ar != 1) { dirty++; if (zr == 1) { /* TM had RA/RB or failed although prediction clean */ } }
      if (!ar) continue;
      if (cz) withz++;
      if (zr == 2) ext++;
      if (weq(&r1, &pr)) eq++;
      else { df++; if (df < 5) { wprint("X", &X); printf("N %d cz %lld\n", N, cz); wprint("TM", &r1); wprint("PR", &pr); } }
    }
    printf("DU-2 odometer ((TM T_4)^N vs enc(l+N).A^cz(Z)): equal %ld (with ticks into Z %ld, Z-steps with RA/EXT %ld), DIFFER %ld, uncovered %ld, TM iteration not clean %ld\n",
           eq, withz, ext, df, unc, dirty);
  } else if (mode == 3) {
    long eq = 0, df = 0, unc = 0, vbad = 0, it_eq = 0, it_df = 0, lnd = 0, gtouch = 0, raz = 0, tz = 0;
    for (long t = 0; t < trials; t++) {
      dig l[32], l2[32], l3[32]; int n = randlist(l, MAXN); randZ(&Z);
      if (!enc(l, n, &Z, &X)) continue;
      int a = 1 + rr(AMAX), e0 = a - 1, b = rr(6);
      word G; G.len = 0; int z;
      int zc = rr(8);
      if (zc == 0) z = -1; else { z = zc; int gl = 1 + rr(4); for (int i = 0; i < gl - 1; i++) app(&G, rr(2)); app(&G, 1); }
      memcpy(l2, l, sizeof l); memcpy(l3, l, sizeof l);
      long long cz;
      if (!ejwalk(l2, n, e0, &cz, &Z)) { unc++; continue; }
      if (cz > 1024) { unc++; continue; }
      word Zc; int zr = Apow(&Z, cz, &Zc);
      if (!zr) { unc++; continue; }
      if (zr == 2) raz++;
      if (!enc(l2, n, &Zc, &pr)) { unc++; continue; }
      { int ch = 0; for (int i = 0; i < n; i++) if (l2[i].s != l[i].s) ch = 1; if (ch) lnd++; }
      int ra, rb;
      int v = call(&G, z, b, 3 * a + 1, &X, &r1, &ra, &rb);
      if (v == -3) { gtouch++; continue; }
      if (v != b + 3 * a + 4) { vbad++; if (vbad < 5) { wprint("X", &X); printf("a %d b %d z %d v %d ra %d rb %d\n", a, b, z, v, ra, rb); } continue; }
      if (cz) tz++;
      if (weq(&r1, &pr)) eq++;
      else { df++; if (df < 5) { wprint("X", &X); printf("a %d b %d z %d cz %lld\n", a, b, z, cz); wprint("TM", &r1); wprint("EJ", &pr); } }
      /* per-tick odometer agrees with the closed form */
      long long cz3 = 0;
      if (odo_tick(l3, n, 0, 1LL << e0, &cz3, &Z) && cz3 == cz && !memcmp(l3, l2, sizeof(dig) * n)) it_eq++; else it_df++;
    }
    printf("EJ-A (TM T_{3a+1}, base b, G 0^z  vs  closed-form walk): equal %ld (landing changed a digit %ld; ticks reached Z %ld; Z-steps with RA/EXT %ld), DIFFER %ld, value != b+3a+4 %ld, G touched %ld, uncovered %ld; closed form = per-tick odometer %ld, differ %ld\n",
           eq, lnd, tz, raz, df, vbad, gtouch, unc, it_eq, it_df);
  } else {
    struct { const char *in, *out; } T[] = {{"1010", "1101011"}, {"1110", "101"}, {"1101011", "1001011"},
                                            {"11011", "10011"}, {"11", "1"}};
    for (unsigned i = 0; i < sizeof T / sizeof *T; i++) {
      word a, o; o.len = 0; mkw(&a, T[i].in); int r = Atm(&a, &o);
      printf("A(%s$) = ", T[i].in); for (int q = 0; q < o.len; q++) putchar('0' + o.c[q]);
      printf("$  expected %s  %s  (%s)\n", T[i].out, (r && o.len == (int)strlen(T[i].out) && ({ word e; mkw(&e, T[i].out); weq(&e, &o); })) ? "OK" : "MISMATCH",
             r == 1 ? "clean" : r == 2 ? "RA/RB inside" : "no return");
    }
    /* DU-4: S_m = prod_{i=m..2} ([a_{3i-3}] S_1 ... S_{i-2}) [b];  type code: 0 = b, f = a_f.  Block i has length 2^(i-2). */
    long bad = 0;
    for (int m = 3; m <= 22; m++)
      for (long x = 1; x <= (1L << (m - 1)); x++) {
        int mm = m; long xx = x; int ty = -1;
        while (ty < 0) {
          if (mm == 1) { ty = 0; break; }
          long off = 0; int found = 0;
          for (int i = mm; i >= 2; i--) {
            long bl = 1L << (i - 2);
            if (xx <= off + bl) {
              long y = xx - off;
              if (y == 1) { ty = 3 * i - 3; found = 1; break; }
              y -= 1; long o2 = 0;
              for (int k = 1; k <= i - 2; k++) { long lk = 1L << (k - 1); if (y <= o2 + lk) { mm = k; xx = y - o2; break; } o2 += lk; }
              found = 2; break;
            }
            off += bl;
          }
          if (!found) { ty = 0; }   /* the final [b] at position 2^(mm-1) */
        }
        int pred = (x % 2 == 0) ? 0 : (x % 4 == 3) ? 3 : 6;
        if ((pred == 0 && ty != 0) || (pred == 3 && ty != 3) || (pred == 6 && ty < 6)) bad++;
      }
    printf("DU-4: the x mod 4 rule for m = 3..22: violations %ld\n", bad);
  }
  printf("total TM steps %lld\n", TOTST);
  return 0;
}
