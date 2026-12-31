/* agEQ_cps2.c (agent EQ): two-sided variant of agEM_cps.c (U split into UL = windows left of the head, UR = right of the head).
 * Original header: agEM_cps.c (agent EM, 2026-12-31): closed factor language for M06 at event times ("CPS at the M06 level").
 * Language: marked words (tape + head marker, state E reading 0 or D); S = U (L-factors without the head) and
 * M[st][i] (L-factors with the head at index i).  Fixpoint: for every marked factor in M, enumerate every local
 * configuration around it whose L-windows are all in S (extending cell by cell, as the M06 rule reads), apply the M06 rule,
 * add every L-window of the result that overlaps the changed range or the head.  Stop when nothing new (CLOSED) or when an
 * enumerated configuration is X06 (FAIL, printed).
 * Usage: agEM_cps L SEEDFILE(or -) MAXLEN
 *   SEEDFILE: agEM_fac output (observed factors at event times, sound seeds since they are reachable); '-' seeds from INIT.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static long DBG; static int L, MAXLEN; static unsigned char *U, *UR, *M; static uint64_t nUR; static uint64_t nU, nM, added;
#define MX 512
typedef struct { unsigned char c[MX]; int p, q, h, st; } Cf;   /* cells c[i] for position i (p..q valid), positions in [0, MX) */
static inline int gU(uint32_t w) { return U[w >> 3] >> (w & 7) & 1; }
static inline int gR(uint32_t w) { return UR[w >> 3] >> (w & 7) & 1; }
static inline size_t mi(int st, int i, uint32_t w) { return (((size_t)st * L + i) << L) | w; }
static inline int gM(int st, int i, uint32_t w) { size_t x = mi(st, i, w); return M[x >> 3] >> (x & 7) & 1; }
static void sU(uint32_t w) { if (!gU(w)) { U[w >> 3] |= 1 << (w & 7); nU++; added++; } }
static void sR(uint32_t w) { if (!gR(w)) { UR[w >> 3] |= 1 << (w & 7); nUR++; added++; } }
static void sM(int st, int i, uint32_t w) { size_t x = mi(st, i, w); if (!(M[x >> 3] >> (x & 7) & 1)) { M[x >> 3] |= 1 << (x & 7); nM++; added++; } }
static inline uint32_t wv(const Cf *f, int s) { uint32_t w = 0; for (int i = 0; i < L; i++) w |= (uint32_t)f->c[s + i] << i; return w; }
static int winok(const Cf *f, int s) { uint32_t w = wv(f, s); if (f->h >= s && f->h < s + L) return gM(f->st, f->h - s, w); return s > f->h ? gR(w) : gU(w); }
/* apply one M06 rule to f (pre) giving g (post).  Returns 0 ok (changed range [*a,*b]), -1 need a cell (*a = position),
 * 2 X_H, 3 X_F, 4 E on 1 (impossible) */
#define RD(y) do { if ((y) < f->p || (y) > f->q) { *a = (y); return -1; } } while (0)
static int apply(const Cf *f, Cf *g, int *a, int *b) {
  *g = *f; const unsigned char *t = f->c; int H = f->h;
  if (f->st == 0) {
    int x = H; RD(x); if (t[x]) return 4; RD(x+1);
    if (t[x+1] == 1) { RD(x+2);
      if (t[x+2] == 0) { RD(x+3);
        if (t[x+3] == 1) { int n = 0; for (;;) { RD(x+4+n); if (!t[x+4+n]) break; n++; }
          g->c[x] = 1; g->c[x+1] = 0; g->c[x+2] = 1; g->c[x+3] = 1; for (int i = 0; i < n; i++) g->c[x+4+i] = 0; g->h = x+4+n; *a = x; *b = x+4+n; return 0; }
        else { g->c[x] = 1; g->c[x+1] = 1; g->c[x+2] = 1; g->h = x+3; *a = x; *b = x+3; return 0; } }
      else { RD(x+3); RD(x+4); RD(x+6); RD(x+5); RD(x-1);
        int ok = t[x+3] == 1 || t[x+4] == 0 || t[x+6] == 1; if (!ok) return 2;
        g->c[x] = 0; g->c[x+1] = 1; g->c[x+2] = 0; g->h = x-1; g->st = 1; *a = x-1; *b = x+2; return 0; } }
    else { RD(x-1);
      if (t[x-1] == 1) { g->c[x-1] = 0; g->c[x] = 0; g->c[x+1] = 1; g->h = x-1; g->st = 1; *a = x-1; *b = x+1; return 0; }
      int n = 0; for (;;) { RD(x-2-2*n); RD(x-1-2*n); if (t[x-2-2*n] == 1 && t[x-1-2*n] == 0) n++; else break; }
      if (n >= 1 && t[x-1-2*n] == 1) { int m = n-1, bb = x-2*m-3; g->c[bb] = 0; g->c[bb+1] = 0; for (int y = bb+2; y <= x+1; y++) g->c[y] = 1;
        g->h = bb; g->st = 1; *a = bb; *b = x+1; return 0; }
      return 3; } }
  else { int y = H; RD(y);
    if (t[y] == 1) { int k = 0; for (;;) { RD(y-k); if (t[y-k] != 1) break; k++; } g->h = y-k; *a = y-k; *b = y; return 0; }
    RD(y-1);
    if (t[y-1] == 1) { g->c[y-1] = 0; g->c[y] = 1; g->h = y-2; *a = y-2; *b = y; return 0; }
    int n = 0; for (;;) { RD(y+1+n); if (!t[y+1+n]) break; n++; }
    g->c[y-1] = 1; g->c[y] = 1; for (int i = 0; i < n; i++) g->c[y+1+i] = 0; g->h = y+1+n; g->st = 0; *a = y-1; *b = y+1+n; return 0; }
}
static Cf *stk; static long sp, SCAP; static long fails, pruned, xf; static int XFDEAD;
static void prt(const Cf *f) { for (int y = f->p; y <= f->q; y++) { if (y == f->h) printf("[%c]", f->st ? 'D' : 'E'); putchar('0' + f->c[y]); } putchar('\n'); }
static void explore(int st, int i, uint32_t w) {
  sp = 0; Cf *f = &stk[sp++]; f->p = MX / 2; f->q = f->p + L - 1; f->h = f->p + i; f->st = st; for (int j = 0; j < L; j++) f->c[f->p + j] = (w >> j) & 1;
  while (sp > 0) {
    Cf cur = stk[--sp]; Cf g; int a, b; int r = apply(&cur, &g, &a, &b); int need = 0;
    if (r == 0) { /* need context [a-L+1, b+L-1] */
      if (a - L + 1 < cur.p) { need = 1; a = cur.p - 1; } else if (b + L - 1 > cur.q) { need = 1; a = cur.q + 1; }
      if (!need && g.st == 0 && g.h + 6 <= g.q && g.c[g.h+1] && g.c[g.h+2] && !g.c[g.h+3] && g.c[g.h+4] && !g.c[g.h+6]) {
        static int np; if (np++ < 12) { printf("PRE-XH: "); prt(&cur); printf("   POST: "); prt(&g); for (int s2 = cur.p; s2 + L - 1 <= cur.q; s2++) if (!winok(&cur, s2)) printf("   BADWIN at %d (h=%d)\n", s2, cur.h); } }
      if (!need) { uint64_t a0 = added; for (int s = a - L + 1; s <= b; s++) { uint32_t ww = wv(&g, s); if (g.h >= s && g.h < s + L) sM(g.st, g.h - s, ww); else if (s > g.h) sR(ww); else sU(ww); }
        if (added > a0 && DBG) { static long nd; if (nd++ < DBG) { printf("NEW %llu: pre ", (unsigned long long)(added - a0)); prt(&cur); printf("        post "); prt(&g); } }
        continue; }
    } else if (r == 3 && XFDEAD) { xf++; if (xf <= 3) { printf("XF-dead: "); prt(&cur); } continue;
    } else if (r == 2 || r == 3 || r == 4) { fails++; if (fails <= 5) { printf("FAIL %s: ", r == 2 ? "X_H" : r == 3 ? "X_F" : "E-on-1"); prt(&cur); } continue; }
    /* extend at position a */
    if (a < 1 || a >= MX - 1 || cur.q - cur.p + 2 > MAXLEN) { pruned++; continue; }
    for (int v = 0; v < 2; v++) { Cf n2 = cur; n2.c[a] = v; int s;
      if (a < n2.p) { n2.p = a; s = a; } else { n2.q = a; s = a - L + 1; }
      if (n2.q - n2.p + 1 >= L && !winok(&n2, s)) continue;
      if (sp >= SCAP) { printf("STACK\n"); exit(2); } stk[sp++] = n2; }
  }
}
int main(int argc, char **argv) {
  L = atoi(argv[1]); MAXLEN = atoi(argv[3]); XFDEAD = argc > 4 ? atoi(argv[4]) : 0; SCAP = 1 << 20; DBG = getenv("DBG") ? atol(getenv("DBG")) : 0; stk = malloc(sizeof(Cf) * SCAP);
  U = calloc(((size_t)1 << L) / 8 + 1, 1); UR = calloc(((size_t)1 << L) / 8 + 1, 1); M = calloc(((size_t)2 * L << L) / 8 + 1, 1);
  if (strcmp(argv[2], "-")) { FILE *fp = fopen(argv[2], "rb"); int l2; if (fread(&l2, 4, 1, fp) != 1 || l2 != L) { printf("L mismatch\n"); return 1; }
    if (fread(U, 1, ((size_t)1 << L) / 8 + 1, fp) == 0 || fread(UR, 1, ((size_t)1 << L) / 8 + 1, fp) == 0 || fread(M, 1, ((size_t)2 * L << L) / 8 + 1, fp) == 0) return 1; fclose(fp);
    for (uint32_t w = 0; w < (1u << L); w++) { nU += gU(w); nUR += gR(w); }
    for (int st = 0; st < 2; st++) for (int i = 0; i < L; i++) for (uint32_t w = 0; w < (1u << L); w++) nM += gM(st, i, w); }
  else { /* INIT's Q: cells -1, 0 = 1 1, E at 1, blank elsewhere */
    Cf f; f.p = 0; f.q = MX - 1; memset(f.c, 0, MX); f.c[MX/2 - 1] = 1; f.c[MX/2] = 1; f.h = MX/2 + 1; f.st = 0;
    for (int s = MX/2 - 60; s <= MX/2 + 60; s++) { uint32_t ww = wv(&f, s); if (f.h >= s && f.h < s + L) sM(0, f.h - s, ww); else if (s > f.h) sR(ww); else sU(ww); } }
  printf("seed U=%llu M=%llu\n", (unsigned long long)nU, (unsigned long long)nM);
  for (int it = 1; ; it++) {
    added = 0;
    for (int st = 0; st < 2; st++) for (int i = 0; i < L; i++) for (uint32_t w = 0; w < (1u << L); w++) if (gM(st, i, w)) explore(st, i, w);
    printf("iter %d UL=%llu UR=%llu M=%llu added=%llu fails=%ld pruned=%ld xf=%ld\n", it, (unsigned long long)nU, (unsigned long long)nUR, (unsigned long long)nM, (unsigned long long)added, fails, pruned, xf); fflush(stdout);
    if (getenv("ONEPASS")) { printf("RESULT ONEPASS fails=%ld\n", fails); break; }
    if (fails && !getenv("NOSTOP")) { printf("RESULT FAIL\n"); break; }
    if (!added && getenv("CMP")) { FILE *fp = fopen(getenv("CMP"), "rb"); int l2; unsigned char *U2 = calloc(((size_t)1 << L) / 8 + 1, 1), *M2 = calloc(((size_t)2 * L << L) / 8 + 1, 1);
      if (fread(&l2, 4, 1, fp) != 1 || fread(U2, 1, ((size_t)1 << L) / 8 + 1, fp) == 0 || fread(M2, 1, ((size_t)2 * L << L) / 8 + 1, fp) == 0) return 1;
      long mu = 0, mm = 0; for (uint32_t w = 0; w < (1u << L); w++) if ((U2[w >> 3] >> (w & 7) & 1) && !gU(w)) mu++;
      for (size_t x = 0; x < ((size_t)2 * L << L); x++) if ((M2[x >> 3] >> (x & 7) & 1) && !(M[x >> 3] >> (x & 7) & 1)) mm++;
      printf("CMP observed-not-in-closure: U %ld M %ld\n", mu, mm); }
    if (!added) { printf("RESULT CLOSED\n"); break; }
  }
  return 0; }
