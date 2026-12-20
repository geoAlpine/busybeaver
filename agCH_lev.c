/* agCH_lev.c (agent CH, 2026-12-20): exact hierarchical ("level-memo") accelerated simulator with GMP counts.
 *
 * Tape: two stacks of tokens (left L, right R), each ordered outward from the head.  A token is a literal cell or a
 * run w^n (word w of len <= 128 cells, bit 0 nearest the head; count n an arbitrary-precision integer).  The head sits
 * between the stacks and faces one of them: dir = R means it reads the top cell of R (this is the cell at HP).
 *
 * Exact moves:
 *   - plain step: pop one cell from the faced stack (a run gives up one copy), write, push to the side behind the move;
 *   - chain (as in agZ_hyb): the head faces a run w^n (n >= 8); the machine is run on a scratch tape from offset 0
 *     until it stands in the same state at offset P = j*len (j <= 4) with the visited window [P-c, P+d) equal to the
 *     start window [-c, d); then k = floor((n*len - d)/P) iterations are applied at once;
 *   - recompression: literal stretches that are periodic (period <= 128, >= 4 copies, >= 30 cells) become runs, and
 *     literal copies of a neighbouring run's word are absorbed into it (identity of strings, independent of counts).
 *
 * Level memo.  G(a,b) = "run until the head is about to read L[a] (facing left) or R[b] (facing right)"; its region
 * is L[a+1..] and R[b+1..] (a or b = -1: that side is open, i.e. it includes the blank tape beyond).  Inside, G calls
 * G(a,rb) for the deepest run rb of R in the region (or G(ra,b) for the deepest run of L when the left part is much
 * longer, env LSPLIT) whenever the head is strictly inside that smaller region.  Each fresh evaluation is SYMBOLIC:
 * every run count of the region is a variable x_k, every count created later is an affine form in the x_k (rational
 * coefficients, exact), every decision that depends on a count is recorded as a guard (form >= 0, form == 0, or
 * form integral).  The memo entry (key = skeleton of the region: cells, words, open/bounded sides, state, direction;
 * guards; output skeleton with affine counts; steps and head shift as polynomials) is valid for EVERY count vector
 * that satisfies the guards, because the same sequence of exact moves then happens.  Entries are reused only after
 * their guards are evaluated on the current counts.  No observation step: the simulation is exact.
 *
 * Loop acceleration (exact).  When the region key of a fresh frame recurs after a sub-frame returns, the next pass
 * of the loop body is evaluated symbolically with fresh variables y.  If it maps y -> y + d (identity linear part)
 * and returns to the same key, it is repeated k times, k = 1 + min over its guards of floor(g(y)/slope) (affine in y
 * via a recorded residue); counts become y + k d, steps sum_{i<k} A(y + i d) (Faulhaber polynomial).
 *
 *   ./_build/agCH_lev SPEC MAXSTEPS [CHECK_UPTO]       (MAXSTEPS: integer string, or 1e300 style)
 *   env: CHKSTOPS=K  compare the full tape with the plain simulator at K exact step counts spread up to CHECK_UPTO;
 *        CHKEVERY=n  (with CHECK_UPTO) also compare at every n-th event and after each checkpoint 1.002^i;
 *        PROG=1      print the tape at the first event after T >= 10^(i/4);   EVR=r  print the tape when a frame
 *                    bounded by one of the r deepest runs of R exits;  REC=1 print plain-step tape-end records;
 *        INIT=file   start tape (one line: tokens in tape order, head as [Sc] (state S reads cell c) or as [S]/<S>
 *                    (between cells, facing right/left), the format printed by TAPE);
 *        TOPTRACK=1  the top level is a symbolic frame too; at the end print its guards, steps and tape forms
 *                    (run counts of the start tape are x0, x1, ...);  NOSUB=1 no sub-frames;  NOMEMO=1 no memo;
 *        LSPLIT=n (default 2000), LOOPMIN=n (16), NOLOOP=1, MEMCAP=bytes, STSEC=s (status to stderr; SIGUSR1 dumps).
 * Build: gcc -O2 -o _build/agCH_lev agCH_lev.c -I/home/linuxbrew/.linuxbrew/include /home/linuxbrew/.linuxbrew/lib/libgmp.a -lm
 * Run with `ulimit -s unlimited` (deep recursion of frames).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <gmp.h>
#include <math.h>
#include <time.h>
#include <signal.h>
typedef uint64_t u64;
typedef unsigned __int128 WD;   /* a run word of up to 128 cells */

/* ---------------- affine forms with rational coefficients: (sum a_i x_{v_i} + c) / d, d > 0 ---------------- */
typedef struct { int n, cap; int *v; mpz_t *a; mpz_t c, d; } Form;
static long nforms;
static Form *fnew(void) { Form *f = calloc(1, sizeof(Form)); mpz_init(f->c); mpz_init_set_ui(f->d, 1); nforms++; return f; }
static void fgrow(Form *f, int need) {
  if (need <= f->cap) return; int nc = f->cap ? 2 * f->cap : 4; while (nc < need) nc *= 2;
  f->v = realloc(f->v, nc * sizeof(int)); f->a = realloc(f->a, nc * sizeof(mpz_t));
  for (int i = f->cap; i < nc; i++) mpz_init(f->a[i]); f->cap = nc;
}
static void ffree(Form *f) { if (!f) return; for (int i = 0; i < f->cap; i++) mpz_clear(f->a[i]); free(f->v); free(f->a); mpz_clear(f->c); mpz_clear(f->d); free(f); nforms--; }
static Form *fconst_si(long c) { Form *f = fnew(); mpz_set_si(f->c, c); return f; }
static Form *fvar(int k) { Form *f = fnew(); fgrow(f, 1); f->n = 1; f->v[0] = k; mpz_set_ui(f->a[0], 1); return f; }
static Form *fcopy(const Form *g) { Form *f = fnew(); fgrow(f, g->n); f->n = g->n; for (int i = 0; i < g->n; i++) { f->v[i] = g->v[i]; mpz_set(f->a[i], g->a[i]); } mpz_set(f->c, g->c); mpz_set(f->d, g->d); return f; }
static void fnorm(Form *f) {
  int m = 0; for (int i = 0; i < f->n; i++) if (mpz_sgn(f->a[i])) { if (m != i) { f->v[m] = f->v[i]; mpz_swap(f->a[m], f->a[i]); } m++; } f->n = m;
  if (mpz_cmp_ui(f->d, 1)) { mpz_t g; mpz_init_set(g, f->d); mpz_gcd(g, g, f->c); for (int i = 0; i < f->n && mpz_cmp_ui(g, 1); i++) mpz_gcd(g, g, f->a[i]);
    if (mpz_cmp_ui(g, 1)) { mpz_divexact(f->d, f->d, g); mpz_divexact(f->c, f->c, g); for (int i = 0; i < f->n; i++) mpz_divexact(f->a[i], f->a[i], g); } mpz_clear(g); }
}
static int fisconst(const Form *f) { return f->n == 0; }
static void faddc_si(Form *f, long c) { if (c >= 0) mpz_addmul_ui(f->c, f->d, (unsigned long)c); else mpz_submul_ui(f->c, f->d, (unsigned long)(-c)); }
static void fmul_si(Form *f, long s) { for (int i = 0; i < f->n; i++) mpz_mul_si(f->a[i], f->a[i], s); mpz_mul_si(f->c, f->c, s); if (s == 0) f->n = 0; else fnorm(f); }
static void fdiv_ui(Form *f, unsigned long j) { mpz_mul_ui(f->d, f->d, j); fnorm(f); }
/* f += g * s */
static void fadd_mul(Form *f, const Form *g, const mpz_t s) {
  if (!mpz_sgn(s)) return;
  mpz_t L, mf, mg, t; mpz_inits(L, mf, mg, t, NULL);
  mpz_lcm(L, f->d, g->d); mpz_divexact(mf, L, f->d); mpz_divexact(mg, L, g->d); mpz_mul(mg, mg, s);
  if (mpz_cmp_ui(mf, 1)) { for (int i = 0; i < f->n; i++) mpz_mul(f->a[i], f->a[i], mf); mpz_mul(f->c, f->c, mf); }
  mpz_set(f->d, L);
  /* merge sorted var lists */
  int n1 = f->n, n2 = g->n; fgrow(f, n1 + n2);
  int *nv = malloc((n1 + n2 + 1) * sizeof(int)); mpz_t *na = malloc((n1 + n2 + 1) * sizeof(mpz_t)); int i = 0, j = 0, m = 0;
  while (i < n1 || j < n2) {
    if (j >= n2 || (i < n1 && f->v[i] < g->v[j])) { nv[m] = f->v[i]; mpz_init_set(na[m], f->a[i]); i++; }
    else if (i >= n1 || g->v[j] < f->v[i]) { nv[m] = g->v[j]; mpz_init(na[m]); mpz_mul(na[m], g->a[j], mg); j++; }
    else { nv[m] = f->v[i]; mpz_init(na[m]); mpz_mul(na[m], g->a[j], mg); mpz_add(na[m], na[m], f->a[i]); i++; j++; }
    m++;
  }
  for (int q = 0; q < m; q++) { f->v[q] = nv[q]; mpz_set(f->a[q], na[q]); mpz_clear(na[q]); } f->n = m; free(nv); free(na);
  mpz_addmul(f->c, g->c, mg);
  mpz_clears(L, mf, mg, t, NULL); fnorm(f);
}
static void fadd(Form *f, const Form *g) { mpz_t one; mpz_init_set_ui(one, 1); fadd_mul(f, g, one); mpz_clear(one); }
static void fadd_si(Form *f, const Form *g, long s) { mpz_t z; mpz_init_set_si(z, s); fadd_mul(f, g, z); mpz_clear(z); }
static int feval_num(mpz_t out, const Form *f, mpz_t *vals) { mpz_set(out, f->c); for (int i = 0; i < f->n; i++) mpz_addmul(out, f->a[i], vals[f->v[i]]); return 0; }
static void feval(mpz_t out, const Form *f, mpz_t *vals) {
  feval_num(out, f, vals);
  if (mpz_cmp_ui(f->d, 1)) { if (!mpz_divisible_p(out, f->d)) { fprintf(stderr, "feval: not integral\n"); abort(); } mpz_divexact(out, out, f->d); }
}
/* substitute x_k -> outer[k] */
static Form *fsubst(const Form *f, Form **outer) {
  Form *r = fnew(); mpz_set(r->c, f->c);
  for (int i = 0; i < f->n; i++) { if (!outer[f->v[i]]) { fprintf(stderr, "fsubst: NULL outer form\n"); abort(); } fadd_mul(r, outer[f->v[i]], f->a[i]); }
  mpz_mul(r->d, r->d, f->d); fnorm(r); return r;
}
static int fsamelin(const Form *f, const Form *g) {
  if (f->n != g->n || mpz_cmp(f->d, g->d)) return 0;
  for (int i = 0; i < f->n; i++) if (f->v[i] != g->v[i] || mpz_cmp(f->a[i], g->a[i])) return 0; return 1;
}
static void fprint(FILE *o, const Form *f) {
  if (mpz_cmp_ui(f->d, 1)) fprintf(o, "(");
  int any = 0; for (int i = 0; i < f->n; i++) { if (any && mpz_sgn(f->a[i]) > 0) fprintf(o, "+"); if (mpz_cmp_ui(f->a[i], 1)) { mpz_out_str(o, 10, f->a[i]); fprintf(o, "*"); } fprintf(o, "x%d", f->v[i]); any = 1; }
  if (mpz_sgn(f->c) || !any) { if (any && mpz_sgn(f->c) > 0) fprintf(o, "+"); mpz_out_str(o, 10, f->c); }
  if (mpz_cmp_ui(f->d, 1)) { fprintf(o, ")/"); mpz_out_str(o, 10, f->d); }
}


/* ---------------- polynomials with rational coefficients (for step counts and head shifts only) ----------------
 * Counts stay affine.  Steps become polynomial once a loop is accelerated (sum of an affine step count over k
 * iterations, k affine in the counts).  A monomial is a sorted list of variable indices (with repetition). */
typedef struct { int deg; int *vs; mpq_t c; } Term;
typedef struct { int n, cap; Term *t; } Poly;
static Poly *pnew(void) { return calloc(1, sizeof(Poly)); }
static void pfree(Poly *P) { if (!P) return; for (int i = 0; i < P->n; i++) { free(P->t[i].vs); mpq_clear(P->t[i].c); } free(P->t); free(P); }
static void pterm(Poly *P, int deg, const int *vs, const mpq_t c) {
  if (!mpq_sgn(c)) return;
  if (P->n == P->cap) { P->cap = P->cap ? 2 * P->cap : 8; P->t = realloc(P->t, P->cap * sizeof(Term)); }
  Term *t = &P->t[P->n++]; t->deg = deg; t->vs = malloc((deg + 1) * sizeof(int)); memcpy(t->vs, vs, deg * sizeof(int)); mpq_init(t->c); mpq_set(t->c, c);
}
static int tcmp(const void *x, const void *y) { const Term *a = x, *b = y; if (a->deg != b->deg) return a->deg - b->deg; for (int i = 0; i < a->deg; i++) if (a->vs[i] != b->vs[i]) return a->vs[i] - b->vs[i]; return 0; }
static void pnorm(Poly *P) {
  if (P->n < 2) { if (P->n == 1 && !mpq_sgn(P->t[0].c)) { free(P->t[0].vs); mpq_clear(P->t[0].c); P->n = 0; } return; }
  qsort(P->t, P->n, sizeof(Term), tcmp); int m = 0;
  for (int i = 0; i < P->n; i++) {
    if (m && !tcmp(&P->t[m - 1], &P->t[i])) { mpq_add(P->t[m - 1].c, P->t[m - 1].c, P->t[i].c); free(P->t[i].vs); mpq_clear(P->t[i].c); continue; }
    if (m != i) P->t[m] = P->t[i]; m++;
  }
  int k = 0; for (int i = 0; i < m; i++) { if (!mpq_sgn(P->t[i].c)) { free(P->t[i].vs); mpq_clear(P->t[i].c); continue; } if (k != i) P->t[k] = P->t[i]; k++; }
  P->n = k;
}
static Poly *pcopy(const Poly *A) { Poly *P = pnew(); for (int i = 0; i < A->n; i++) pterm(P, A->t[i].deg, A->t[i].vs, A->t[i].c); return P; }
static void padd(Poly *P, const Poly *A, const mpq_t s) { mpq_t c; mpq_init(c); for (int i = 0; i < A->n; i++) { mpq_mul(c, A->t[i].c, s); pterm(P, A->t[i].deg, A->t[i].vs, c); } mpq_clear(c); pnorm(P); }
static void padd_form(Poly *P, const Form *f, const mpq_t s) {   /* P += s*f */
  mpq_t c; mpq_init(c);
  for (int i = 0; i < f->n; i++) { mpq_set_num(c, f->a[i]); mpq_set_den(c, f->d); mpq_canonicalize(c); mpq_mul(c, c, s); pterm(P, 1, &f->v[i], c); }
  mpq_set_num(c, f->c); mpq_set_den(c, f->d); mpq_canonicalize(c); mpq_mul(c, c, s); pterm(P, 0, NULL, c);
  mpq_clear(c); pnorm(P);
}
static void padd_form_si(Poly *P, const Form *f, long s) { mpq_t q; mpq_init(q); mpq_set_si(q, s, 1); padd_form(P, f, q); mpq_clear(q); }
static void paddc_si(Poly *P, long long c) { if (!c) return; mpq_t q; mpq_init(q); mpz_set_si(mpq_numref(q), (long)c); pterm(P, 0, NULL, q); mpq_clear(q); pnorm(P); }
static Poly *pmul(const Poly *A, const Poly *B) {
  Poly *P = pnew(); mpq_t c; mpq_init(c); int buf[512];
  for (int i = 0; i < A->n; i++) for (int j = 0; j < B->n; j++) {
    int da = A->t[i].deg, db = B->t[j].deg, x = 0, y = 0, m = 0;
    if (da + db > 512) { fprintf(stderr, "pmul degree\n"); abort(); }
    while (x < da || y < db) { if (y >= db || (x < da && A->t[i].vs[x] <= B->t[j].vs[y])) buf[m++] = A->t[i].vs[x++]; else buf[m++] = B->t[j].vs[y++]; }
    mpq_mul(c, A->t[i].c, B->t[j].c); pterm(P, m, buf, c);
  }
  mpq_clear(c); pnorm(P); return P;
}
static Poly *pfromform(const Form *f) { Poly *P = pnew(); mpq_t one; mpq_init(one); mpq_set_ui(one, 1, 1); padd_form(P, f, one); mpq_clear(one); return P; }
/* substitute variable v -> outer[v] (affine forms) */
static Poly *psubst(const Poly *A, Form **outer) {
  Poly *R = pnew(); mpq_t one; mpq_init(one); mpq_set_ui(one, 1, 1);
  for (int i = 0; i < A->n; i++) {
    Poly *T0 = pnew(); pterm(T0, 0, NULL, A->t[i].c);
    for (int q = 0; q < A->t[i].deg; q++) { Form *f = outer[A->t[i].vs[q]]; if (!f) { fprintf(stderr, "psubst: NULL outer\n"); abort(); } Poly *F = pfromform(f); Poly *N = pmul(T0, F); pfree(T0); pfree(F); T0 = N; }
    padd(R, T0, one); pfree(T0);
  }
  mpq_clear(one); return R;
}
static void peval(mpz_t out, const Poly *P, mpz_t *vals) {
  mpq_t acc, t; mpq_inits(acc, t, NULL);
  for (int i = 0; i < P->n; i++) { mpq_set(t, P->t[i].c); for (int q = 0; q < P->t[i].deg; q++) { mpz_mul(mpq_numref(t), mpq_numref(t), vals[P->t[i].vs[q]]); } mpq_canonicalize(t); mpq_add(acc, acc, t); }
  if (mpz_cmp_ui(mpq_denref(acc), 1)) { fprintf(stderr, "peval: not integral\n"); abort(); }
  mpz_set(out, mpq_numref(acc)); mpq_clears(acc, t, NULL);
}
static void pprint(FILE *o, const Poly *P) {
  if (!P->n) { fprintf(o, "0"); return; }
  for (int i = 0; i < P->n; i++) { if (i) fprintf(o, " + "); mpq_out_str(o, 10, P->t[i].c); for (int q = 0; q < P->t[i].deg; q++) fprintf(o, "*x%d", P->t[i].vs[q]); }
}

/* ---------------- machine ---------------- */
static int W[6][2], D[6][2], S[6][2], H[6][2];

/* ---------------- tokens and stacks ---------------- */
typedef struct { WD w; int len; int lit; mpz_t val; Form *f; } Tok;
typedef struct { Tok *t; long n, cap; long toplit, lastleft; } Stk;
static Stk ST[2];   /* 0 = L, 1 = R */
static int Q, DIR; static long long HP; static mpz_t T, MAXT, HPZ;   /* head position = HPZ + HP */
static int TRACK; static int STOPPING; static int TOPTRACK;   /* forms are maintained (depth > 0) */
static long CUR[2] = {-1, -1};   /* current frame boundaries: tokens of stack sd with index <= CUR[sd] are outside the region */

static void sgrow(Stk *s) { if (s->n < s->cap) return; long nc = s->cap ? 2 * s->cap : 1024; s->t = realloc(s->t, nc * sizeof(Tok)); for (long i = s->cap; i < nc; i++) { mpz_init(s->t[i].val); s->t[i].f = NULL; } s->cap = nc; }
static void pushlit(Stk *s, int b) { sgrow(s); s->toplit++; Tok *t = &s->t[s->n++]; t->lit = 1; t->w = (WD)b; t->len = 1; if (t->f) { ffree(t->f); t->f = NULL; } }
static void fixtop(Stk *s);
static int canmerge(int side) { return ST[side].n - 1 > CUR[side]; }
/* push a run; takes ownership of f */
static void pushrun(int side, WD w, int len, const mpz_t val, Form *f) {
  Stk *s = &ST[side];
  if (!mpz_sgn(val)) { ffree(f); return; }
  { long lo = CUR[side] + 1; long m = 0;   /* absorb literal copies of w just outward of the new run */
    for (;;) { if (s->n - len < lo || s->toplit < len) break; int ok = 1;
      for (int q = 0; q < len && ok; q++) { Tok *u = &s->t[s->n - 1 - q]; if (!u->lit || u->w != ((w >> q) & 1)) ok = 0; }
      if (!ok) break; s->n -= len; s->toplit -= len; m++; }
    if (m) { if (s->toplit == 0) fixtop(s); mpz_t vv; mpz_init(vv); mpz_add_ui(vv, val, (unsigned long)m); if (f) faddc_si(f, m);
      pushrun(side, w, len, vv, f); mpz_clear(vv); return; } }
  if (s->n && canmerge(side) && !s->t[s->n - 1].lit && s->t[s->n - 1].len == len && s->t[s->n - 1].w == w) {
    Tok *t = &s->t[s->n - 1]; mpz_add(t->val, t->val, val);
    if (!TRACK) { if (t->f) { ffree(t->f); t->f = NULL; } ffree(f); f = NULL; }
    if (t->f && f) { fadd(t->f, f); ffree(f); } else if (t->f || f) { fprintf(stderr, "pushrun: form mismatch\n"); abort(); }
    s->toplit = 0; return;
  }
  s->toplit = 0; sgrow(s); Tok *t = &s->t[s->n++]; t->lit = 0; t->w = w; t->len = len; mpz_set(t->val, val); if (t->f) ffree(t->f); t->f = f;
}
static void fixtop(Stk *s) { long k = 0; while (k < s->n && s->t[s->n - 1 - k].lit) k++; s->toplit = k; }
static void poptok(Stk *s) { Tok *t = &s->t[--s->n]; if (t->f) { ffree(t->f); t->f = NULL; } fixtop(s); }

/* ---------------- frames, guards ---------------- */
typedef struct { int type; Form *f; } Guard;   /* type 0: f >= 0; 1: f == 0; 2: f integral */
typedef struct {
  long ix; int nv; Form **outer; mpz_t *vals; Poly *steps, *hp; long long cst, chp;
  Guard *g; int ng, gcap; unsigned char *key; long keylen; u64 hash;
} Frame;
#define MAXDEPTH 100000
static Frame *FR[MAXDEPTH]; static int DEPTH;
static long long nguard;
static void addguard_own(int type, Form *f) {   /* takes ownership; only when tracking */
  if (!TRACK || fisconst(f)) { ffree(f); return; }
  Frame *F = FR[DEPTH];
  for (int i = 0; i < F->ng; i++) if (F->g[i].type == type && fsamelin(F->g[i].f, f)) {
    if (type == 0) { if (mpz_cmp(f->c, F->g[i].f->c) < 0) mpz_set(F->g[i].f->c, f->c); ffree(f); return; }
    if (!mpz_cmp(f->c, F->g[i].f->c)) { ffree(f); return; }
  }
  if (F->ng == F->gcap) { F->gcap = F->gcap ? 2 * F->gcap : 16; F->g = realloc(F->g, F->gcap * sizeof(Guard)); }
  F->g[F->ng].type = type; F->g[F->ng].f = f; F->ng++; nguard++;
}
static void guard_ge(const Form *f, long c) { if (!TRACK || fisconst(f)) return; Form *g = fcopy(f); faddc_si(g, -c); addguard_own(0, g); }   /* f >= c */
static void guard_le(const Form *f, long c) { if (!TRACK || fisconst(f)) return; Form *g = fcopy(f); fmul_si(g, -1); faddc_si(g, c); addguard_own(0, g); }   /* f <= c */
static void guard_eq(const Form *f, const mpz_t c) { if (!TRACK || fisconst(f)) return; Form *g = fcopy(f); mpz_submul(g->c, g->d, c); addguard_own(1, g); }

/* step and head-shift accounting */
static u64 PEND;   /* plain steps not yet added to T */
static void flushT(void) { if (PEND) { mpz_add_ui(T, T, PEND); PEND = 0; } }
static void addsteps_form(const Form *k, long s, const mpz_t kval) {   /* T += k*s */
  flushT(); mpz_addmul_ui(T, kval, (unsigned long)s);
  if (TRACK) padd_form_si(FR[DEPTH]->steps, k, s);
}
static void mpz_addmul_si_(mpz_t r, const mpz_t a, long s) { if (s >= 0) mpz_addmul_ui(r, a, (unsigned long)s); else mpz_submul_ui(r, a, (unsigned long)(-s)); }
static void addhp_form(const Form *k, long s, const mpz_t kval) {
  mpz_addmul_si_(HPZ, kval, s);
  if (TRACK) padd_form_si(FR[DEPTH]->hp, k, s);
}

/* ---------------- cell access ---------------- */
static int popcell(int side) {
  Stk *s = &ST[side];
  if (!s->n) return 0;
  Tok *t = &s->t[s->n - 1];
  if (t->lit) { int b = (int)t->w; s->n--; if (s->toplit > 0) s->toplit--; else fixtop(s); return b; }
  WD w = t->w; int len = t->len;
  mpz_sub_ui(t->val, t->val, 1);
  if (t->f) faddc_si(t->f, -1);
  if (!mpz_sgn(t->val)) { if (t->f) guard_eq(t->f, t->val); poptok(s); }
  else if (t->f) guard_ge(t->f, 1);
  for (int i = len - 1; i >= 1; i--) pushlit(s, (int)((w >> i) & 1));
  return (int)(w & 1);
}

/* ---------------- plain checker ---------------- */
static unsigned char *pt; static long PSPAN, pp; static int pst; static u64 pT; static long plo, phi; static double CHK;
static long long nchk, nmis;
static int plain_to(u64 target) {
  while (pT < target) {
    int x = pt[pp]; if (H[pst][x]) return 1;
    pt[pp] = W[pst][x]; pp += D[pst][x]; pst = S[pst][x]; pT++;
    if (pp < plo) plo = pp; if (pp > phi) phi = pp;
    if (pp < 1 || pp >= 2 * PSPAN - 1) return 2;
  }
  return 0;
}
static double CHKFROM = 0; static char LASTEV[256]; static char TAPEBEFORE[1<<20];
static void ptape(FILE *o);
static void compare(void) {
  nchk++; int bad = 0;
  long long HPv = mpz_get_si(HPZ) + HP;
  if (pst != Q || pp - PSPAN != HPv) bad = 1;
  for (int sd = 0; sd < 2 && !bad; sd++) {
    long long c; int dirc = sd ? 1 : -1;
    /* position of the top cell of stack sd */
    if (DIR == 1) c = sd ? HPv : HPv - 1; else c = sd ? HPv + 1 : HPv;
    Stk *s = &ST[sd];
    for (long i = s->n - 1; i >= 0 && !bad; i--) {
      Tok *t = &s->t[i]; u64 n = t->lit ? 1 : mpz_get_ui(t->val);
      for (u64 k = 0; k < n && !bad; k++) for (int b = 0; b < t->len; b++) {
        long a = (long)c + PSPAN; int pv = (a >= 0 && a < 2 * PSPAN) ? pt[a] : 0;
        if (pv != (int)((t->w >> b) & 1)) { bad = 2 + sd; break; } c += dirc; }
    }
    long lim = sd ? phi : plo;
    while (!bad && (sd ? c <= lim - PSPAN : c >= lim - PSPAN)) { if (pt[c + PSPAN]) bad = 4 + sd; c += dirc; }
  }
  if (bad) { nmis++; if (nmis < 10) { printf("MISMATCH kind %d T=", bad); mpz_out_str(stdout, 10, T); printf(" last event: %s\n", LASTEV); fflush(stdout); if (CHKFROM > 0) { printf("BEFORE %s\nAFTER ", TAPEBEFORE); ptape(stdout); exit(3); } } }
}
static double nextc = 1e3; static long long nev, CHKEVERY = 1000;
static void event(void) {
  nev++;
  if (CHK <= 0) return;
  flushT();
  if (mpz_cmp_d(T, CHK) > 0) { CHK = 0; return; }
  double tt = mpz_get_d(T);
  if (tt >= nextc || nev % CHKEVERY == 0 || tt < 1e5 || (CHKFROM > 0 && tt >= CHKFROM)) {
    while (nextc <= tt) nextc *= 1.002;
    int r = plain_to(mpz_get_ui(T)); if (r) { printf("plain stopped %d\n", r); CHK = 0; return; }
    compare();
  }
}

/* ---------------- printing ---------------- */
static void ptape(FILE *o) {
  for (long i = 0; i < ST[0].n; i++) { Tok *t = &ST[0].t[i]; fprintf(o, " "); for (int b = t->len - 1; b >= 0; b--) fputc('0' + (int)((t->w >> b) & 1), o); if (!t->lit && mpz_cmp_ui(t->val, 1)) { fprintf(o, "^"); mpz_out_str(o, 10, t->val); } }
  fprintf(o, " %c%c", DIR ? '[' : '<', 'A' + Q); fprintf(o, "%c", DIR ? ']' : '>');
  for (long i = ST[1].n - 1; i >= 0; i--) { Tok *t = &ST[1].t[i]; fprintf(o, " "); for (int b = 0; b < t->len; b++) fputc('0' + (int)((t->w >> b) & 1), o); if (!t->lit && mpz_cmp_ui(t->val, 1)) { fprintf(o, "^"); mpz_out_str(o, 10, t->val); } }
  fprintf(o, "\n");
}
static int PROG; static double nextp = 1e3; static int EV = 0, EVR = 0;
static void mpz_add_si_(mpz_t r, const mpz_t a, long long s) { if (s >= 0) mpz_add_ui(r, a, (unsigned long)s); else mpz_sub_ui(r, a, (unsigned long)(-s)); }
static void progress(const char *tag) {
  flushT(); fprintf(stdout, "%s T=", tag); mpz_out_str(stdout, 10, T); { mpz_t h; mpz_init(h); mpz_add_si_(h, HPZ, HP); fprintf(stdout, " HP "); mpz_out_str(stdout, 10, h); mpz_clear(h); } fprintf(stdout, " depth %d L %ld R %ld |", DEPTH, ST[0].n, ST[1].n); ptape(stdout); fflush(stdout);
}

/* ---------------- chain ---------------- */
#define CMAX 512
#define JMAX 4
#define NC 6
#define NCHK 8
static unsigned char scr0[CMAX + 128 * (NC + 2)], scr[CMAX + 128 * (NC + 2)];
static long long nchain, nchainfail;
/* lazy reader of the stack behind the head */
typedef struct { int side; long i; mpz_t used; long b; int fresh; long got; int blocked; } BR;
static void status(void);
static int try_chain(void) {
  if ((nchain & 1023) == 0) status();
  int ahead = DIR, behind = !DIR; Stk *A = &ST[ahead], *B = &ST[behind];
  Tok *r = &A->t[A->n - 1]; int p = r->len;
  if (mpz_cmp_ui(r->val, NCHK) < 0) { if (r->f) guard_le(r->f, NCHK - 1); return 0; }
  if (r->f) guard_ge(r->f, NCHK);
  int dirsign = ahead ? 1 : -1;
  int E = NC * p;
  for (int x = 0; x < E; x++) scr0[CMAX + x] = (unsigned char)((r->w >> (x % p)) & 1);
  /* behind cells: lazily from B.  Reading cells of B runs needs their counts: guard count >= copies used. */
  long bi = B->n - 1; u64 bused = 0; int bbit = 0; int avail = 0; int blocked = 0;
  long lowR = CUR[behind];   /* B tokens with index <= lowR may not be read */
  /* per-token copies used, for guards: we record at the end */
  static long gtok[CMAX + 1]; static u64 gcnt[CMAX + 1]; static int gfull[CMAX + 1]; int ngt = 0;
#define NEEDBEHIND(x) while (avail < (x)) { int cell = 0; \
    if (bi > lowR && bi >= 0) { Tok *bt = &B->t[bi]; cell = (int)((bt->w >> bbit) & 1); \
      if (!bt->lit && (ngt == 0 || gtok[ngt - 1] != bi)) { gtok[ngt] = bi; gcnt[ngt] = 0; gfull[ngt] = 0; ngt++; } \
      if (bbit == 0 && !bt->lit) gcnt[ngt - 1]++; \
      if (++bbit == bt->len) { bbit = 0; bused++; if (bt->lit || mpz_cmp_ui(bt->val, bused) == 0) { if (!bt->lit) gfull[ngt - 1] = 1; bused = 0; bi--; } } } \
    else if (bi >= 0 && bi <= lowR) { blocked = 1; break; } \
    scr0[CMAX - 1 - avail] = (unsigned char)cell; scr[CMAX - 1 - avail] = (unsigned char)cell; avail++; }
  memcpy(scr + CMAX, scr0 + CMAX, E);
  int pos = 0, st = Q, mn = 0, mx = 0; u64 s = 0; u64 lim = 2000 + 200ull * p;
  int done[JMAX + 1] = {0};
  for (;;) {
    if (pos >= E) { nchainfail++; return 0; }
    if (pos < 0) { if (-pos > CMAX) { nchainfail++; return 0; } NEEDBEHIND(-pos); if (blocked) { nchainfail++; return 0; } }
    int x = scr[CMAX + pos];
    if (H[st][x]) { nchainfail++; return 0; }
    scr[CMAX + pos] = (unsigned char)W[st][x]; pos += D[st][x] * dirsign; st = S[st][x]; s++;
    if (pos < mn) mn = pos; if (pos > mx) mx = pos;
    if (s > lim) { nchainfail++; return 0; }
    if (st == Q && pos > 0 && pos % p == 0 && pos / p <= JMAX && !done[pos / p]) {
      int j = pos / p, P = pos; done[j] = 1;
      int c = -mn; int d = mx >= P ? mx - P + 1 : 0;
      if (d > p) continue;
      if (P + d > E) continue;
      if (P > 128) continue;
      int ok = 1;
      for (int y = -c; y < d && ok; y++) if (scr[CMAX + P + y] != scr0[CMAX + y]) ok = 0;
      if (!ok) continue;
      /* guards for the behind tokens read */
      if (r->f || TRACK) for (int q = 0; q < ngt; q++) { Tok *bt = &B->t[gtok[q]]; if (!bt->f) continue;
          if (gfull[q]) guard_eq(bt->f, bt->val); else guard_ge(bt->f, (long)gcnt[q]); }
      /* k = floor((n p - d)/P) = floor(m/j), m = n - (d > 0) */
      mpz_t m, kv, rem; mpz_inits(m, kv, rem, NULL);
      mpz_sub_ui(m, r->val, d > 0 ? 1 : 0);
      Form *kf = NULL;
      if (r->f) { kf = fcopy(r->f); faddc_si(kf, d > 0 ? -1 : 0); }
      unsigned long rr = mpz_fdiv_q_ui(kv, m, (unsigned long)j);
      if (kf && j > 1) { faddc_si(kf, -(long)rr); fdiv_ui(kf, (unsigned long)j); Form *g = fcopy(kf); addguard_own(2, g); }
      /* budget: partial chain if it would pass MAXT */
      flushT();
      { mpz_t lim2; mpz_init(lim2); mpz_sub(lim2, MAXT, T); mpz_fdiv_q_ui(lim2, lim2, s);
        if (!TOPTRACK && mpz_cmp(kv, lim2) > 0) { mpz_set(kv, lim2); if (kf) { ffree(kf); kf = NULL; } TRACK = 0; STOPPING = 1; }   /* stopping: forms no longer needed */
        mpz_clear(lim2); }
      if (!mpz_sgn(kv)) { mpz_clears(m, kv, rem, NULL); if (kf) ffree(kf); return 0; }
      unsigned char ctx[CMAX]; for (int y = 1; y <= c; y++) ctx[y - 1] = (unsigned char)popcell(behind);
      WD o = 0; for (int q = 0; q < P; q++) o |= (WD)scr[CMAX + P - c - 1 - q] << q;
      pushrun(behind, o, P, kv, kf ? fcopy(kf) : NULL);
      for (int y = c; y >= 1; y--) pushlit(&ST[behind], ctx[y - 1]);
      r = &A->t[A->n - 1];
      mpz_submul_ui(r->val, kv, (unsigned long)j);
      if (r->f) { if (kf) fadd_si(r->f, kf, -(long)j); }
      if (!mpz_sgn(r->val)) { if (r->f) guard_eq(r->f, r->val); poptok(A); }
      else if (r->f) guard_ge(r->f, 1);
      Form *kk = kf ? kf : fconst_si(0);
      addsteps_form(kk, (long)s, kv);
      addhp_form(kk, (long)dirsign * P, kv);
      ffree(kk);
      mpz_clears(m, kv, rem, NULL);
      nchain++;
      return 1;
    }
  }
#undef NEEDBEHIND
}


/* ---------------- recompression of the literal stretch at the top of a stack ----------------
 * Exact (identity of strings).  It depends only on the cells, never on counts.  1) whole copies of the word of the run
 * just below the stretch are absorbed into it (count + 1 each); 2) the rest is cut greedily (far to near) into
 * periodic pieces of period p <= 32 holding >= RCK copies and >= RCC cells; other cells stay literal. */
#define RCK 4
#define RCC 30
static long long nrecomp;
static void recompress(int side) {
  Stk *s = &ST[side]; long lo = CUR[side] + 1;
  long a = s->n; while (a > lo && s->t[a - 1].lit) a--;
  long L = s->n - a; if (L < RCC) { s->lastleft = L; return; }
  nrecomp++;
  static unsigned char *buf; static long bcap; if (L + 8 > bcap) { bcap = 2 * (L + 8); buf = realloc(buf, bcap); }
  for (long i = 0; i < L; i++) buf[i] = (unsigned char)s->t[a + i].w;   /* stack order: far .. near */
  s->n = a; fixtop(s);
  long t = 0;
  /* 1) absorb into the run below */
  if (a > lo && !s->t[a - 1].lit) {
    Tok *r = &s->t[a - 1]; int len = r->len; long m = 0;
    for (;;) { if (t + len > L) break; int ok = 1; for (int q = 0; q < len && ok; q++) if (buf[t + q] != ((r->w >> (len - 1 - q)) & 1)) ok = 0; if (!ok) break; t += len; m++; }
    if (m) { mpz_add_ui(r->val, r->val, (unsigned long)m); if (r->f) faddc_si(r->f, m); }
  }
  long lastlit = 0;
  while (t < L) {
    int bestp = 0; long bestk = 0;
    for (int p = 1; p <= 128 && t + RCK * p <= L; p++) {
      long k = 1; while (t + (k + 1) * p <= L && !memcmp(buf + t, buf + t + k * p, p)) k++;
      if (k >= RCK && k * p >= RCC && k * p > bestk * bestp) { bestp = p; bestk = k; }
    }
    if (bestp) {
      WD w = 0; for (int q = 0; q < bestp; q++) w |= (WD)buf[t + bestp - 1 - q] << q;
      mpz_t z; mpz_init_set_ui(z, (unsigned long)bestk); pushrun(side, w, bestp, z, TRACK ? fconst_si(bestk) : NULL); mpz_clear(z);
      t += bestk * bestp; lastlit = 0;
    } else { pushlit(s, buf[t]); t++; lastlit++; }
  }
  s->lastleft = s->toplit;
}
static void maybe_recompress(void) {
  for (int sd = 0; sd < 2; sd++) { Stk *s = &ST[sd]; long lim = s->n - 1 - CUR[sd]; long tl = s->toplit < lim ? s->toplit : lim;
    if (tl < s->lastleft) s->lastleft = tl;
    if (tl >= s->lastleft + 64) recompress(sd); }
}

/* ---------------- plain step ---------------- */
static long long nabsorb; static time_t lastst; static int STSEC;
static void status(void);
static long long nrec[2]; static int wasempty[2];
static void progress(const char *tag);
static int plain_step(void) {   /* 1 = halted */
  int emp = ST[DIR].n == 0;
  if (emp && !wasempty[DIR]) { nrec[DIR]++; if (getenv("REC")) progress(DIR ? "RREC" : "LREC"); }
  wasempty[DIR] = emp; wasempty[!DIR] = ST[!DIR].n == 0;
  int x = popcell(DIR);
  if (H[Q][x]) { /* undo the pop is not needed: we report */ pushlit(&ST[DIR], x); return 1; }
  int y = W[Q][x], dd = D[Q][x] > 0 ? 1 : 0;
  pushlit(&ST[!dd], y); DIR = dd;
  { Stk *s = &ST[!dd]; long tl = s->toplit; long idx = s->n - 1 - tl; long lo = CUR[!dd] + 1;
    if (idx >= lo && idx >= 0 && tl >= 1 && !s->t[idx].lit && s->t[idx].len == tl) {
      Tok *r = &s->t[idx]; int len = r->len, ok = 1;
      for (int q = 0; q < len && ok; q++) if (s->t[idx + 1 + q].w != ((r->w >> (len - 1 - q)) & 1)) ok = 0;
      if (ok) { s->n -= len; s->toplit = 0; mpz_add_ui(r->val, r->val, 1); if (r->f) faddc_si(r->f, 1); nabsorb++; } } } Q = S[Q][x]; HP += dd ? 1 : -1;
  PEND++;
  if ((PEND & 0xFFFF) == 0) status();
  if (TRACK) { FR[DEPTH]->cst++; FR[DEPTH]->chp += dd ? 1 : -1; }
  return 0;
}

/* ---------------- memo ---------------- */
typedef struct Var { int ng; Guard *g; unsigned char *out; long outlen; int nout; Form **of; Poly *steps, *hp; int q, dir; struct Var *next; long long uses; } Var;
typedef struct Ent { u64 hash; unsigned char *key; long keylen; Var *vars; int nvar; struct Ent *next; } Ent;
#define MHS (1 << 20)
static Ent **MT; static long long nhit, nmiss, nfresh, nent, nvarstot, ngfail;
static int NOMEMO;
#define SEENN (1 << 22)
static u64 *SEEN; static long long MEMUSED, MEMCAP = 4000000000LL, nflush;
static void freevar(Var *v) { for (int i = 0; i < v->ng; i++) ffree(v->g[i].f); free(v->g); for (int i = 0; i < v->nout; i++) ffree(v->of[i]); free(v->of); free(v->out); pfree(v->steps); pfree(v->hp); free(v); }
static void flushmemo(void) { for (long i = 0; i < MHS; i++) { Ent *e = MT[i]; while (e) { Ent *n = e->next; Var *v = e->vars; while (v) { Var *vn = v->next; freevar(v); v = vn; } free(e->key); free(e); e = n; } MT[i] = NULL; } MEMUSED = 0; nflush++; }
static unsigned char *kbuf; static long kcap;
static void kput(long *n, unsigned char c) { if (*n >= kcap) { kcap = kcap ? 2 * kcap : 1 << 16; kbuf = realloc(kbuf, kcap); } kbuf[(*n)++] = c; }
static void kputtok(long *n, Tok *t) { if (t->lit) kput(n, (unsigned char)('0' + t->w)); else { kput(n, 0xFF); kput(n, (unsigned char)t->len); for (int b = 0; b < 16; b++) kput(n, (unsigned char)(t->w >> (8 * b))); } }
/* key of the region of G(a,b) = L[a+1..] and R[b+1..]; collects pointers to region runs in order */
static Tok **rr; static long rrcap;
static long buildkey(long a, long b, int *nv) {
  long n = 0; int m = 0;
  kput(&n, (unsigned char)Q); kput(&n, (unsigned char)DIR); kput(&n, (unsigned char)((a < 0) + 2 * (b < 0)));   /* open (blank) or bounded sides */
  long need = ST[0].n + ST[1].n + 4; if (need > rrcap) { rrcap = 2 * need; rr = realloc(rr, rrcap * sizeof(Tok *)); }
  for (long i = a + 1; i < ST[0].n; i++) { Tok *t = &ST[0].t[i]; kputtok(&n, t); if (!t->lit) rr[m++] = t; }
  kput(&n, 0xFE);
  for (long i = b + 1; i < ST[1].n; i++) { Tok *t = &ST[1].t[i]; kputtok(&n, t); if (!t->lit) rr[m++] = t; }
  *nv = m; return n;
}
static u64 hbytes(const unsigned char *b, long n) { u64 h = 1469598103934665603ull; for (long i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; } return h; }

static int run_frame(long a, long b);
static volatile sig_atomic_t DUMPREQ;
static void onusr1(int sig) { (void)sig; DUMPREQ = 1; }
static void status(void) { if (DUMPREQ) { DUMPREQ = 0; flushT(); fprintf(stderr, "DUMP T=%.6e depth %d a=%ld b=%ld |", mpz_get_d(T), DEPTH, CUR[0], CUR[1]); ptape(stderr); fflush(stderr); } if (!STSEC) return; time_t now = time(NULL); if (now - lastst < STSEC) return; lastst = now; flushT(); fprintf(stderr, "ST T=%.4e depth %d L %ld R %ld fresh %lld hits %lld chains %lld chainfail %lld guards %lld forms %ld recomp %lld absorb %lld\n", mpz_get_d(T), DEPTH, ST[0].n, ST[1].n, nfresh, nhit, nchain, nchainfail, nguard, nforms, nrecomp, nabsorb); }
static int guards_ok(Var *v, mpz_t *vals) {
  mpz_t z; mpz_init(z); int ok = 1;
  for (int i = 0; i < v->ng && ok; i++) { Guard *g = &v->g[i]; feval_num(z, g->f, vals);
    if (g->type == 0) ok = mpz_sgn(z) >= 0; else if (g->type == 1) ok = mpz_sgn(z) == 0; else ok = mpz_divisible_p(z, g->f->d); }
  mpz_clear(z); return ok;
}
/* serialize the region of both stacks (output of a frame) */
static long serreg(long a, long b, int *m) {
  long n = 0; *m = 0;
  for (long i = a + 1; i < ST[0].n; i++) { kputtok(&n, &ST[0].t[i]); if (!ST[0].t[i].lit) (*m)++; }
  kput(&n, 0xFE);
  for (long i = b + 1; i < ST[1].n; i++) { kputtok(&n, &ST[1].t[i]); if (!ST[1].t[i].lit) (*m)++; }
  return n;
}
/* rebuild the region from an output skeleton; forms in the frame's variables */
static void apply_var(Var *v, long a, long b, mpz_t *vals, Form **outer, mpz_t steps) {
  while (ST[1].n - 1 > b) poptok(&ST[1]);
  while (ST[0].n - 1 > a) poptok(&ST[0]);
  long pos = 0; int ri = 0, sd = 0; mpz_t z; mpz_init(z);
  while (pos < v->outlen) {
    unsigned char c = v->out[pos++];
    if (c == 0xFE) { sd = 1; continue; }
    if (c != 0xFF) { pushlit(&ST[sd], c - '0'); continue; }
    int len = v->out[pos++]; WD w = 0; for (int q = 0; q < 16; q++) w |= (WD)v->out[pos++] << (8 * q);
    feval(z, v->of[ri], vals);
    Form *f = TRACK ? fsubst(v->of[ri], outer) : NULL;
    sgrow(&ST[sd]); Tok *t = &ST[sd].t[ST[sd].n++]; t->lit = 0; t->w = w; t->len = len; mpz_set(t->val, z); if (t->f) ffree(t->f); t->f = f;
    ri++;
  }
  fixtop(&ST[0]); fixtop(&ST[1]);
  Q = v->q; DIR = v->dir;
  flushT(); mpz_add(T, T, steps);
  peval(z, v->hp, vals); mpz_add(HPZ, HPZ, z);
  if (TRACK) { Frame *F = FR[DEPTH]; mpq_t one; mpq_init(one); mpq_set_ui(one, 1, 1); Poly *x = psubst(v->steps, outer); padd(F->steps, x, one); pfree(x); x = psubst(v->hp, outer); padd(F->hp, x, one); pfree(x); mpq_clear(one);
    for (int i = 0; i < v->ng; i++) { Form *g = fsubst(v->g[i].f, outer); addguard_own(v->g[i].type, g); } }
  mpz_clear(z);
}
/* choose a sub-frame inside the region (a,b): drop the outermost run of the side that reaches further (in tokens).
   Returns 1 and sets *na,*nb, or 0 (zone step). */
static long LSPLIT = 2000;
static int subframe(long a, long b, long *na, long *nb) {
  long ra = -1, rb = -1;
  for (long i = a + 1; i < ST[0].n; i++) if (!ST[0].t[i].lit) { ra = i; break; }
  for (long i = b + 1; i < ST[1].n; i++) if (!ST[1].t[i].lit) { rb = i; break; }
  int okL = 0; if (getenv("NOLB")) ra = -1;
  if (ra >= 0) { for (long i = ra + 1; i < ST[0].n; i++) if (!ST[0].t[i].lit) { okL = 1; break; } }   /* the L run nearest the head stays inside */
  int okR = rb >= 0 && !(DIR == 1 && ST[1].n - 1 == rb);
  if (!okL && !okR) return 0;
  long dL = okL ? ST[0].n - 1 - ra : -1, dR = okR ? ST[1].n - 1 - rb : -1;
  if (okL && dL < LSPLIT + 4 * (dR > 0 ? dR : 0)) okL = 0;   /* split on the left only when the left part is much longer */
  if (!okL && !okR) return 0;
  if (okR && (!okL || dR >= dL)) { *na = a; *nb = rb; } else { *na = ra; *nb = b; }
  return 1;
}
static int NOLOOP, NOSUB;
static void dumpframe(Frame *F) {
  printf("TOPTRACK: %d input variables (run counts at the start, in tape order)\n", F->nv);
  for (int k = 0; k < F->nv; k++) { printf(" x%d=", k); mpz_out_str(stdout, 10, F->vals[k]); } printf("\n");
  printf("TOPTRACK guards (%d):\n", F->ng);
  for (int i = 0; i < F->ng; i++) { printf("  %s ", F->g[i].type == 0 ? "GE0" : F->g[i].type == 1 ? "EQ0" : "INT"); fprint(stdout, F->g[i].f); printf("\n"); }
  paddc_si(F->steps, F->cst); F->cst = 0;
  printf("TOPTRACK steps = "); pprint(stdout, F->steps); printf("\n");
  printf("TOPTRACK tape forms:");
  for (long i = 0; i < ST[0].n; i++) { Tok *t = &ST[0].t[i]; if (t->lit) printf(" %d", (int)t->w); else { printf(" "); for (int q = t->len - 1; q >= 0; q--) putchar('0' + (int)((t->w >> q) & 1)); printf("^{"); if (t->f) fprint(stdout, t->f); else printf("?"); printf("}"); } }
  printf(" %c%c%c", DIR ? '[' : '<', 'A' + Q, DIR ? ']' : '>');
  for (long i = ST[1].n - 1; i >= 0; i--) { Tok *t = &ST[1].t[i]; if (t->lit) printf(" %d", (int)t->w); else { printf(" "); for (int q = 0; q < t->len; q++) putchar('0' + (int)((t->w >> q) & 1)); printf("^{"); if (t->f) fprint(stdout, t->f); else printf("?"); printf("}"); } }
  printf("\n"); fflush(stdout);
}


/* ---------------- loop acceleration (exact) ----------------
 * Inside a fresh frame, when the region skeleton (key) recurs after a sub-frame returns, one more pass of the loop
 * body is evaluated symbolically with fresh variables y (the region counts at its start).  If the body maps
 * y -> y + d (identity linear part, constant shift d) and comes back to the same key, then by the same argument as
 * for memo entries the body can be repeated as long as its guards hold.  Guards are affine, so along y + i d they are
 * affine in i: the number k of valid repetitions is 1 + min over guards with negative slope of floor(g(y)/slope).
 * k is made affine in y by recording the residue (an INT guard) and the other bounds as guards.  Counts become
 * y + k d; steps become sum_{i<k} A(y + i d), a polynomial (Faulhaber).  Exact. */
static long long nloopjump, nloopmeas; static int LOOPMIN = 16;
static int frame_loop(long a, long b, const unsigned char *stopkey, long stopkl);
/* S_e(K) = sum_{I<K} I^e as coefficient arrays */
static mpq_t *faul(int e) {
  static mpq_t *tab[64]; static int done = 0;
  if (e >= 63) { fprintf(stderr, "faul degree\n"); abort(); }
  while (done <= e) {
    int E = done; mpq_t *c = malloc((E + 2) * sizeof(mpq_t)); for (int i = 0; i <= E + 1; i++) mpq_init(c[i]);
    mpq_set_ui(c[E + 1], 1, 1);   /* K^{E+1} */
    mpz_t bin; mpz_init(bin); mpq_t t; mpq_init(t);
    for (int j = 0; j < E; j++) { mpz_bin_uiui(bin, E + 1, j); for (int q = 0; q <= j + 1; q++) { mpq_set_z(t, bin); mpq_mul(t, t, tab[j][q]); mpq_sub(c[q], c[q], t); } }
    mpq_set_ui(t, 1, E + 1); for (int q = 0; q <= E + 1; q++) mpq_mul(c[q], c[q], t);
    mpz_clear(bin); mpq_clear(t); tab[E] = c; done++;
  }
  return tab[e];
}
/* P(y,K) = sum_{I=0}^{K-1} A(y + I d); variables: y = 0..nv-1, I = nv, K = nv+1 */
static Poly *loopsum(const Poly *A, int nv, mpz_t *d) {
  Form **o = malloc((nv + 2) * sizeof(Form *));
  for (int v = 0; v < nv; v++) { o[v] = fvar(v); if (mpz_sgn(d[v])) { Form *iv = fvar(nv); fadd_mul(o[v], iv, d[v]); ffree(iv); } }
  o[nv] = fvar(nv); o[nv + 1] = fvar(nv + 1);
  Poly *Ash = psubst(A, o);
  for (int v = 0; v < nv + 2; v++) ffree(o[v]); free(o);
  Poly *R = pnew(); mpq_t one; mpq_init(one); mpq_set_ui(one, 1, 1); int buf[512];
  for (int i = 0; i < Ash->n; i++) {
    Term *t = &Ash->t[i]; int e = 0, m = 0; for (int q = 0; q < t->deg; q++) { if (t->vs[q] == nv) e++; else buf[m++] = t->vs[q]; }
    Poly *M = pnew(); pterm(M, m, buf, t->c);
    mpq_t *c = faul(e); Poly *S = pnew(); int kv[64];
    for (int q = 0; q <= e + 1; q++) { for (int r = 0; r < q; r++) kv[r] = nv + 1; pterm(S, q, kv, c[q]); }
    Poly *MS = pmul(M, S); padd(R, MS, one); pfree(M); pfree(S); pfree(MS);
  }
  pfree(Ash); mpq_clear(one); return R;
}
static int measure_loop(long a, long b) {
  int nv; long kl = buildkey(a, b, &nv);
  unsigned char *key = malloc(kl); memcpy(key, kbuf, kl);
  mpz_t *vals = malloc((nv + 1) * sizeof(mpz_t)); Form **outer = malloc((nv + 1) * sizeof(Form *)); Tok **tk = malloc((nv + 1) * sizeof(Tok *));
  for (int k = 0; k < nv; k++) { mpz_init_set(vals[k], rr[k]->val); outer[k] = rr[k]->f; rr[k]->f = fvar(k); }
  Frame *F = calloc(1, sizeof(Frame)); F->ix = b; F->nv = nv; F->outer = outer; F->vals = vals; F->steps = pnew(); F->hp = pnew();
  int savetrack = TRACK;
  FR[++DEPTH] = F; TRACK = 1; nloopmeas++;
  mpz_t T0, H0; mpz_init(T0); mpz_init(H0); flushT(); mpz_set(T0, T); mpz_set(H0, HPZ); long long HPl0 = HP;
  int res = frame_loop(a, b, key, kl);
  if (getenv("LOOPLOG") && res != 3) fprintf(stderr, "LOOPMEAS res=%d\n", res);
  if (res == 1 || res == 2 || STOPPING) { DEPTH--; TRACK = STOPPING ? 0 : savetrack; free(key); free(tk); mpz_clear(T0); mpz_clear(H0); return res == 3 ? 0 : res; }   /* abandoned */
  paddc_si(F->steps, F->cst); F->cst = 0; paddc_si(F->hp, F->chp); F->chp = 0;
  if (res == 3) {
    /* translation check */
    int nv2; buildkey(a, b, &nv2); int ok = nv2 == nv;
    mpz_t *dd = malloc((nv + 1) * sizeof(mpz_t)); for (int k = 0; k < nv; k++) mpz_init(dd[k]);
    for (int k = 0; k < nv && ok; k++) { tk[k] = rr[k]; Form *f = rr[k]->f; if (!f) { ok = 0; break; }
      if (mpz_cmp_ui(f->d, 1) || !(f->n == 0 || (f->n == 1 && f->v[0] == k && !mpz_cmp_ui(f->a[0], 1)))) ok = 0;
      else if (f->n == 0) ok = 0; else mpz_set(dd[k], f->c); }
    int anyd = 0; for (int k = 0; k < nv && ok; k++) if (mpz_sgn(dd[k])) anyd = 1;
    /* slopes of the guards */
    int bind = -1; mpz_t best, N, S, z; mpz_inits(best, N, S, z, NULL);
    for (int i = 0; i < F->ng && ok; i++) { Guard *g = &F->g[i]; mpz_set_ui(S, 0);
      for (int q = 0; q < g->f->n; q++) mpz_addmul(S, g->f->a[q], dd[g->f->v[q]]);
      if (g->type == 1 && mpz_sgn(S)) ok = 0;
      if (g->type == 2 && !mpz_divisible_p(S, g->f->d)) ok = 0;
      if (g->type == 0 && mpz_sgn(S) < 0) { feval_num(N, g->f, vals); mpz_neg(S, S); mpz_fdiv_q(z, N, S); if (bind < 0 || mpz_cmp(z, best) < 0) { bind = i; mpz_set(best, z); } } }
    if (getenv("LOOPLOG") && !(ok && anyd)) { fprintf(stderr, "LOOPFAIL ok=%d anyd=%d nv=%d ng=%d forms:", ok, anyd, nv, F->ng); for (int k = 0; k < nv && k < 40; k++) { fprintf(stderr, " ["); if (rr[k]->f) fprint(stderr, rr[k]->f); fprintf(stderr, "]"); } fprintf(stderr, "\n"); }
    if (ok && anyd) {
      /* k = 1 + best (concrete) and as a form */
      mpz_t kc; mpz_init(kc); Form *kf = NULL;
      if (bind >= 0) {
        Guard *g = &F->g[bind]; mpz_set_ui(S, 0); for (int q = 0; q < g->f->n; q++) mpz_addmul(S, g->f->a[q], dd[g->f->v[q]]); mpz_neg(S, S);   /* M = -S > 0 */
        feval_num(N, g->f, vals); mpz_t r; mpz_init(r); mpz_fdiv_r(r, N, S);
        kf = fcopy(g->f); mpz_set_ui(kf->d, 1); mpz_sub(kf->c, kf->c, r); mpz_mul(kf->d, kf->d, S); fnorm(kf);
        addguard_own(2, fcopy(kf)); faddc_si(kf, 1); mpz_add_ui(kc, best, 1); mpz_clear(r);
      } else { mpz_set_str(kc, "1000000000000000000000000000000000000000000000000000000000000", 10); for (int q = 0; q < 40; q++) mpz_mul_ui(kc, kc, 1000000000UL); }
      /* budget: largest m = kc - 1 extra repetitions with T0 + P(y, m+1) <= MAXT */
      Poly *P = loopsum(F->steps, nv, dd);
      mpz_t *v2 = malloc((nv + 2) * sizeof(mpz_t)); for (int k = 0; k < nv; k++) mpz_init_set(v2[k], vals[k]); mpz_init(v2[nv]); mpz_init(v2[nv + 1]);
      mpz_t tt; mpz_init(tt); mpz_set(v2[nv + 1], kc); peval(tt, P, v2); mpz_add(tt, tt, T0);
      int stop = 0;
      if (!TOPTRACK && mpz_cmp(tt, MAXT) > 0) {   /* binary search for the largest K with T0 + P(K) <= MAXT */
        mpz_t lo, hi, mid; mpz_init_set_ui(lo, 1); mpz_init_set(hi, kc); mpz_init(mid);
        while (mpz_cmp(lo, hi) < 0) { mpz_add(mid, lo, hi); mpz_add_ui(mid, mid, 1); mpz_fdiv_q_2exp(mid, mid, 1); mpz_set(v2[nv + 1], mid); peval(tt, P, v2); mpz_add(tt, tt, T0); if (mpz_cmp(tt, MAXT) <= 0) mpz_set(lo, mid); else mpz_sub_ui(hi, mid, 1); }
        mpz_set(kc, lo); stop = 1; mpz_clears(lo, hi, mid, NULL);
      }
      if (mpz_cmp_ui(kc, 1) > 0) {
        if (stop) { STOPPING = 1; TRACK = 0; ffree(kf); kf = NULL; }
        else if (bind < 0) { fprintf(stderr, "loop without bound and without budget stop\n"); abort(); }
        /* other bounds as guards: g(y) + (k-1) s_g >= 0 */
        if (kf) { int ng0 = F->ng; for (int i = 0; i < ng0; i++) { if (i == bind) continue; Guard *g = &F->g[i]; if (g->type) continue; mpz_set_ui(S, 0);
            for (int q = 0; q < g->f->n; q++) mpz_addmul(S, g->f->a[q], dd[g->f->v[q]]);
            if (mpz_sgn(S) >= 0) continue;
            Form *h = fcopy(g->f); Form *km = fcopy(kf); faddc_si(km, -1); fdiv_ui(km, 1); Form *hm = fcopy(km); mpz_mul(hm->d, hm->d, g->f->d); fnorm(hm); fadd_mul(h, hm, S); ffree(km); ffree(hm); addguard_own(0, h); } }
        /* apply: counts, T, HP, forms */
        mpz_set(v2[nv + 1], kc); peval(tt, P, v2); mpz_add(tt, tt, T0); flushT(); mpz_set(T, tt);
        Poly *PH = loopsum(F->hp, nv, dd); peval(tt, PH, v2); mpz_add(HPZ, H0, tt); HP = HPl0;
        for (int k = 0; k < nv; k++) { mpz_set(tk[k]->val, vals[k]); mpz_addmul(tk[k]->val, kc, dd[k]);
          if (kf) { ffree(tk[k]->f); tk[k]->f = fvar(k); if (mpz_sgn(dd[k])) fadd_mul(tk[k]->f, kf, dd[k]); } }
        if (kf) { Form **o = malloc((nv + 2) * sizeof(Form *)); for (int v = 0; v < nv; v++) o[v] = fvar(v); o[nv] = fconst_si(0); o[nv + 1] = kf;
          Poly *Pk = psubst(P, o); pfree(F->steps); F->steps = Pk; Pk = psubst(PH, o); pfree(F->hp); F->hp = Pk;
          for (int v = 0; v <= nv; v++) ffree(o[v]); free(o); }
        pfree(PH); nloopjump++;
        if (getenv("LOOPLOG")) { fprintf(stderr, "LOOPJUMP T=%.4e k=", mpz_get_d(T)); mpz_out_str(stderr, 10, kc); fprintf(stderr, " nv %d depth %d\n", nv, DEPTH); }
      }
      for (int k = 0; k < nv + 2; k++) mpz_clear(v2[k]); free(v2); pfree(P); mpz_clear(tt); mpz_clear(kc); if (kf) ffree(kf);
    }
    for (int k = 0; k < nv; k++) mpz_clear(dd[k]); free(dd); mpz_clears(best, N, S, z, NULL);
  }
  /* convert the pseudo-frame to the enclosing frame (no memo entry) */
  DEPTH--; TRACK = STOPPING ? 0 : savetrack;
  { int nv3; buildkey(a, b, &nv3);
    for (int k = 0; k < nv3; k++) { Tok *t = rr[k]; Form *nf = (TRACK && t->f) ? fsubst(t->f, outer) : NULL; ffree(t->f); t->f = nf; } }
  if (TRACK) { Frame *G = FR[DEPTH]; mpq_t one; mpq_init(one); mpq_set_ui(one, 1, 1); Poly *x = psubst(F->steps, outer); padd(G->steps, x, one); pfree(x); x = psubst(F->hp, outer); padd(G->hp, x, one); pfree(x); mpq_clear(one);
    for (int i = 0; i < F->ng; i++) { Form *g = fsubst(F->g[i].f, outer); addguard_own(F->g[i].type, g); } }
  for (int k = 0; k < nv; k++) { ffree(outer[k]); mpz_clear(vals[k]); } free(outer); free(vals); free(key); free(tk);
  for (int i = 0; i < F->ng; i++) ffree(F->g[i].f); free(F->g); pfree(F->steps); pfree(F->hp); free(F);
  mpz_clear(T0); mpz_clear(H0);
  return 0;
}
/* the loop of a frame; stopkey != NULL: a loop-measurement pseudo-frame that stops (returns 3) when the region key
   equals stopkey after a sub-frame returns */
static int frame_loop(long a, long b, const unsigned char *stopkey, long stopkl) {
  int res = 0; long long subcalls = 0; u64 hist[512]; memset(hist, 0, sizeof hist); int nh = 0;
  for (;;) {
    flushT();
    if (mpz_cmp(T, MAXT) >= 0 && !(TOPTRACK && DEPTH > 1)) { res = 2; break; }
    if (DIR == 1 && b >= 0 && ST[1].n - 1 == b) { res = 0; break; }
    if (DIR == 0 && a >= 0 && ST[0].n - 1 == a) { res = 0; break; }
    long na, nb;
    if (!NOSUB && subframe(a, b, &na, &nb)) {
      int r = run_frame(na, nb); CUR[0] = a; CUR[1] = b; TRACK = !STOPPING;
      if (r) { res = r; break; }
      subcalls++;
      if (STOPPING) continue;
      if (stopkey) {
        if (subcalls > 200000) { res = 4; break; }
        int nv; long kl = buildkey(a, b, &nv); if (kl == stopkl && !memcmp(kbuf, stopkey, kl)) { res = 3; break; }
      } else if (subcalls >= LOOPMIN && !NOLOOP) {
        int nv; long kl = buildkey(a, b, &nv); u64 h = hbytes(kbuf, kl) | 1; int sl = (int)(h & 511), found = 0;
        while (hist[sl]) { if (hist[sl] == h) { found = 1; break; } sl = (sl + 1) & 511; }
        if (found) {
          int r2 = measure_loop(a, b); CUR[0] = a; CUR[1] = b; TRACK = !STOPPING;
          memset(hist, 0, sizeof hist); nh = 0;
          if (r2 == 1 || r2 == 2) { res = r2; break; }
        } else { hist[sl] = h; if (++nh > 400) { memset(hist, 0, sizeof hist); nh = 0; } }
      }
      continue;
    }
    Stk *A = &ST[DIR];
    if (A->n && !A->t[A->n - 1].lit && try_chain()) { event(); continue; }
    if (plain_step()) { res = 1; break; }
    maybe_recompress();
    if (CHK > 0) event();
  }
  return res;
}

static int run_frame(long a, long b) {
  status();
  int top = (a < 0 && b < 0);
  if (MEMUSED > MEMCAP && !DEPTH) flushmemo();
  int nv; long kl = buildkey(a, b, &nv);
  mpz_t *vals = malloc((nv + 1) * sizeof(mpz_t)); Form **outer = malloc((nv + 1) * sizeof(Form *));
  for (int k = 0; k < nv; k++) { mpz_init_set(vals[k], rr[k]->val); outer[k] = rr[k]->f; }
  u64 h = hbytes(kbuf, kl);
  Ent *e = NULL;
  if (!NOMEMO && !top) {
    for (e = MT[h & (MHS - 1)]; e; e = e->next) if (e->hash == h && e->keylen == kl && !memcmp(e->key, kbuf, kl)) break;
    if (e) for (Var *v = e->vars; v; v = v->next) if (guards_ok(v, vals)) {
      mpz_t st; mpz_init(st); peval(st, v->steps, vals); flushT();
      mpz_t t2; mpz_init(t2); mpz_add(t2, T, st);
      if (TOPTRACK || mpz_cmp(t2, MAXT) <= 0) {
        Form **oc = malloc((nv + 1) * sizeof(Form *)); for (int k = 0; k < nv; k++) oc[k] = outer[k] ? fcopy(outer[k]) : NULL;
        if (CHKFROM > 0 && mpz_get_d(T) >= CHKFROM * 0.999) { FILE *m = fmemopen(TAPEBEFORE, sizeof TAPEBEFORE, "w"); ptape(m); fclose(m); snprintf(LASTEV, sizeof LASTEV, "hit a=%ld b=%ld L=%ld R=%ld depth %d", a, b, ST[0].n, ST[1].n, DEPTH); }
        apply_var(v, a, b, vals, oc, st); v->uses++; nhit++;
        for (int k = 0; k < nv; k++) { ffree(oc[k]); mpz_clear(vals[k]); } free(oc); free(vals); free(outer); mpz_clear(st); mpz_clear(t2);
        event();
        if (EV && DEPTH < EV) progress("EVH");
        if (PROG && mpz_get_d(T) >= nextp) { while (mpz_get_d(T) >= nextp) nextp *= 1.7782794100389228; progress("PROG"); }
        return 0;
      }
      mpz_clear(st); mpz_clear(t2);
    } else ngfail++;
  }
  nmiss++;
  unsigned char *key = malloc(kl); memcpy(key, kbuf, kl);
  if (DEPTH + 1 >= MAXDEPTH) { fprintf(stderr, "depth\n"); abort(); }
  Frame *F = calloc(1, sizeof(Frame)); F->ix = b; F->nv = nv; F->outer = outer; F->vals = vals; F->steps = pnew(); F->hp = pnew();
  F->key = key; F->keylen = kl; F->hash = h;
  for (int k = 0; k < nv; k++) rr[k]->f = fvar(k);
  int savetrack = TRACK; long sa = CUR[0], sb = CUR[1];
  FR[++DEPTH] = F; TRACK = 1; CUR[0] = a; CUR[1] = b; nfresh++;
  int res = frame_loop(a, b, NULL, 0);
  if (res && top && TOPTRACK && !STOPPING) dumpframe(F);
  if (res) { DEPTH--; TRACK = savetrack; CUR[0] = sa; CUR[1] = sb; return res; }   /* abandoned (halt or budget): not stored */
  if (STOPPING) { DEPTH--; TRACK = 0; CUR[0] = sa; CUR[1] = sb; for (int k = 0; k < nv; k++) { ffree(outer[k]); mpz_clear(vals[k]); } free(outer); free(vals); free(key); free(F); return 0; }
  paddc_si(F->steps, F->cst); paddc_si(F->hp, F->chp);
  Var *v = calloc(1, sizeof(Var)); v->ng = F->ng; v->g = F->g; v->q = Q; v->dir = DIR; v->steps = F->steps; v->hp = F->hp;
  { int m; long n = serreg(a, b, &m);
    v->out = malloc(n); memcpy(v->out, kbuf, n); v->outlen = n; v->nout = m; v->of = malloc((m + 1) * sizeof(Form *));
    m = 0; for (int sd = 0; sd < 2; sd++) for (long i = (sd ? b : a) + 1; i < ST[sd].n; i++) if (!ST[sd].t[i].lit) v->of[m++] = fcopy(ST[sd].t[i].f); }
  int store = !NOMEMO;
  if (store) { for (e = MT[h & (MHS - 1)]; e; e = e->next) if (e->hash == h && e->keylen == kl && !memcmp(e->key, key, kl)) break; }
  if (store && !e) { u64 sl = h & (SEENN - 1); if (SEEN[sl] != h) { SEEN[sl] = h; store = 0; } }
  if (store) {
    MEMUSED += kl + v->outlen + 64 * (v->ng + v->nout + 2) + 200; for (int i = 0; i < v->ng; i++) MEMUSED += 24 * v->g[i].f->n; for (int i = 0; i < v->nout; i++) MEMUSED += 24 * v->of[i]->n; MEMUSED += 64 * (v->steps->n + v->hp->n);
    if (!e) { e = calloc(1, sizeof(Ent)); e->hash = h; e->key = key; e->keylen = kl; e->next = MT[h & (MHS - 1)]; MT[h & (MHS - 1)] = e; nent++; key = NULL; }
    v->next = e->vars; e->vars = v; e->nvar++; nvarstot++;
  }
  if (CHKFROM > 0) snprintf(LASTEV, sizeof LASTEV, "fresh exit a=%ld b=%ld depth %d", a, b, DEPTH);
  DEPTH--; TRACK = savetrack; CUR[0] = sa; CUR[1] = sb;
  for (int sd = 0; sd < 2; sd++) for (long i = (sd ? b : a) + 1; i < ST[sd].n; i++) { Tok *t = &ST[sd].t[i]; if (t->lit) continue; Form *nf = TRACK ? fsubst(t->f, outer) : NULL; ffree(t->f); t->f = nf; }
  if (TRACK) { Frame *G = FR[DEPTH]; mpq_t one; mpq_init(one); mpq_set_ui(one, 1, 1); Poly *x = psubst(v->steps, outer); padd(G->steps, x, one); pfree(x); x = psubst(v->hp, outer); padd(G->hp, x, one); pfree(x); mpq_clear(one);
    for (int i = 0; i < v->ng; i++) { Form *g = fsubst(v->g[i].f, outer); addguard_own(v->g[i].type, g); } }
  for (int k = 0; k < nv; k++) { ffree(outer[k]); mpz_clear(vals[k]); } free(outer); free(vals); free(key);
  if (!store) freevar(v);
  free(F);
  event();
  if (EV && DEPTH < EV) progress("EVF");
  if (EVR) { int rk = 0; for (long i = 0; i <= b && i < ST[1].n; i++) if (!ST[1].t[i].lit) rk++; if (b >= 0 && rk <= EVR) progress("EVR"); }
  if (PROG && mpz_get_d(T) >= nextp) { while (mpz_get_d(T) >= nextp) nextp *= 1.7782794100389228; progress("PROG"); }
  return 0;
}

int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "usage: SPEC MAXSTEPS [CHECK_UPTO]\n"); return 1; }
  const char *spec = argv[1];
  for (int st = 0; st < 6; st++) for (int k = 0; k < 2; k++) { const char *f = spec + st * 7 + 3 * k; H[st][k] = f[0] == '-';
    W[st][k] = H[st][k] ? 0 : f[0] - '0'; D[st][k] = f[1] == 'R' ? 1 : -1; S[st][k] = H[st][k] ? 0 : f[2] - 'A'; }
  mpz_inits(T, MAXT, HPZ, NULL);
  if (strchr(argv[2], 'e') || strchr(argv[2], '.')) { mpf_t x; mpf_init2(x, 2048); mpf_set_str(x, argv[2], 10); mpz_set_f(MAXT, x); mpf_clear(x); }
  else mpz_set_str(MAXT, argv[2], 10);
  CHK = argc > 3 ? atof(argv[3]) : 0;
  if (getenv("EV")) EV = atoi(getenv("EV"));
  if (getenv("PROG")) PROG = 1;
  if (getenv("NOLOOP")) NOLOOP = 1;
  if (getenv("NOSUB")) NOSUB = 1;
  if (getenv("LOOPMIN")) LOOPMIN = atoi(getenv("LOOPMIN"));
  if (getenv("LSPLIT")) LSPLIT = atol(getenv("LSPLIT"));
  if (getenv("CHKFROM")) CHKFROM = atof(getenv("CHKFROM"));
  if (getenv("TOPTRACK")) TOPTRACK = 1;
  if (getenv("STSEC")) STSEC = atoi(getenv("STSEC"));
  if (getenv("EVR")) EVR = atoi(getenv("EVR"));
  if (getenv("NOMEMO")) NOMEMO = 1;
  if (getenv("CHKEVERY")) CHKEVERY = atoll(getenv("CHKEVERY"));
  signal(SIGUSR1, onusr1);
  MT = calloc(MHS, sizeof(Ent *)); SEEN = calloc(SEENN, sizeof(u64));
  if (getenv("MEMCAP")) MEMCAP = atoll(getenv("MEMCAP"));
  if (CHK > 0) { PSPAN = 1L << 27; pt = calloc(2 * PSPAN, 1); pp = plo = phi = PSPAN; pst = 0; pT = 0; }
  Q = 0; DIR = 1; HP = 0;
  if (getenv("INIT")) {
    FILE *f = fopen(getenv("INIT"), "r"); static char line[1 << 22]; if (!f || !fgets(line, sizeof line, f)) { printf("bad INIT\n"); return 1; }
    static char *tok[1 << 18]; int nt = 0; for (char *t = strtok(line, " \n"); t && nt < (1 << 18); t = strtok(NULL, " \n")) tok[nt++] = t;
    int hpos = -1; for (int i = 0; i < nt; i++) if (tok[i][0] == '[' || tok[i][0] == '<') hpos = i;
    if (hpos < 0) { printf("INIT: no head\n"); return 1; }
    Q = tok[hpos][1] - 'A'; int between = tok[hpos][2] == ']' || tok[hpos][2] == '>'; int hc = between ? 0 : tok[hpos][2] - '0'; int dl = tok[hpos][0] == '<';
    for (int i = 0; i < hpos; i++) { char *c = strchr(tok[i], '^'); int len = c ? (int)(c - tok[i]) : (int)strlen(tok[i]); WD w = 0; for (int b = 0; b < len; b++) w |= (WD)(tok[i][len - 1 - b] - '0') << b;
      mpz_t z; mpz_init_set_ui(z, 1); if (c) mpz_set_str(z, c + 1, 10);
      if (len == 1 && !mpz_cmp_ui(z, 1)) pushlit(&ST[0], (int)w); else pushrun(0, w, len, z, NULL); mpz_clear(z); }
    for (int i = nt - 1; i > hpos; i--) { char *c = strchr(tok[i], '^'); int len = c ? (int)(c - tok[i]) : (int)strlen(tok[i]); WD w = 0; for (int b = 0; b < len; b++) w |= (WD)(tok[i][b] - '0') << b;
      mpz_t z; mpz_init_set_ui(z, 1); if (c) mpz_set_str(z, c + 1, 10);
      if (len == 1 && !mpz_cmp_ui(z, 1)) pushlit(&ST[1], (int)w); else pushrun(1, w, len, z, NULL); mpz_clear(z); }
    if (!between) { pushlit(&ST[1], hc); DIR = 1; } else DIR = dl ? 0 : 1;
    if (CHK > 0) { printf("CHECK disabled with INIT\n"); CHK = 0; }
  }
  int res = 0;
  /* exact stops: CHKSTOPS=K compares the full tape with the plain simulator at K exact step counts up to CHECK_UPTO */
  int K = getenv("CHKSTOPS") ? atoi(getenv("CHKSTOPS")) : 0; int si = 0; mpz_t FINAL; mpz_init_set(FINAL, MAXT); u64 lcg = 12345;
  long long nstopchk = 0, nstopmis = 0; double CHK0 = CHK;
  if (K > 0 && CHK0 > 1e4) { si = 1; lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
    mpz_set_d(MAXT, pow(10.0, 4.0 + (log10(CHK0) - 4.0) * si / K) * (0.9 + 0.2 * (double)(lcg >> 11) / 9007199254740992.0)); }
  /* top level: frame with ix = -1, never exits */
  for (;;) {
    flushT();
    if (mpz_cmp(T, MAXT) >= 0) {
      if (si > 0 && si <= K) {
        /* clear forms left by abandoned frames */
        for (int sd = 0; sd < 2; sd++) for (long i = 0; i < ST[sd].n; i++) if (ST[sd].t[i].f) { ffree(ST[sd].t[i].f); ST[sd].t[i].f = NULL; }
        STOPPING = 0; TRACK = 0; CUR[0] = CUR[1] = -1; DEPTH = 0;
        int r = plain_to(mpz_get_ui(T)); if (r) { printf("plain stopped %d\n", r); si = K + 1; }
        else { long long m0 = nmis; compare(); nstopchk++; if (nmis > m0) nstopmis++; }
        si++;
        if (si <= K) { lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
          double tg = pow(10.0, 4.0 + (log10(CHK0) - 4.0) * si / K) * (0.9 + 0.2 * (double)(lcg >> 11) / 9007199254740992.0);
          mpz_set_d(MAXT, tg); if (mpz_cmp(MAXT, T) <= 0) mpz_add_ui(MAXT, T, 1); }
        else mpz_set(MAXT, FINAL);
        if (mpz_cmp(MAXT, FINAL) > 0) mpz_set(MAXT, FINAL);
        if (mpz_cmp(T, MAXT) < 0) continue;
      }
      res = 2; break;
    }
    if (TOPTRACK) { int r = run_frame(-1, -1); if (r == 1) { res = r; break; } continue; }
    { long na, nb; if (subframe(-1, -1, &na, &nb)) { int r = run_frame(na, nb); CUR[0] = CUR[1] = -1; if (r == 1) { res = r; break; } continue; } }
    Stk *A = &ST[DIR];
    if (A->n && !A->t[A->n - 1].lit && try_chain()) { event(); continue; }
    if (plain_step()) { res = 1; break; }
    maybe_recompress();
    if (CHK > 0) event();
  }
  flushT();
  if (K > 0) printf("STOPCHECKS %lld exact stops compared, %lld with a mismatch\n", nstopchk, nstopmis);
  printf("END %s T=", res == 1 ? "HALT" : "MAXSTEPS"); mpz_out_str(stdout, 10, T);
  { mpz_t h; mpz_init(h); mpz_add_si_(h, HPZ, HP); printf(" HP "); mpz_out_str(stdout, 10, h); mpz_clear(h); }
  printf(" state %c HP_low %lld chains %lld chainfail %lld frames_fresh %lld hits %lld misses %lld guardfail %lld entries %lld variants %lld guards %lld forms %ld checks %lld mismatches %lld recomp %lld absorb %lld flushes %lld memused %lld loopmeas %lld loopjumps %lld\n",
         'A' + Q, HP, nchain, nchainfail, nfresh, nhit, nmiss, ngfail, nent, nvarstot, nguard, nforms, nchk, nmis, nrecomp, nabsorb, nflush, MEMUSED, nloopmeas, nloopjump);
  { long long nv0 = 0, nint = 0, neq = 0, gge = 0, gin = 0, geq = 0;
    for (long i = 0; i < MHS; i++) for (Ent *e = MT[i]; e; e = e->next) for (Var *v = e->vars; v; v = v->next) { nv0++; int hi = 0, he = 0;
      for (int q = 0; q < v->ng; q++) { if (v->g[q].type == 0) gge++; else if (v->g[q].type == 1) { geq++; he = 1; } else { gin++; hi = 1; } }
      nint += hi; neq += he; }
    printf("MEMOGUARDS entries %lld with_INT %lld with_EQ %lld guards GE %lld EQ %lld INT %lld\n", nv0, nint, neq, gge, geq, gin); }
  printf("RECORDS left %lld right %lld\n", nrec[0], nrec[1]);
  printf("TAPE"); ptape(stdout);
  return 0;
}
