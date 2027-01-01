/* agGD_check.c (agent GD, 2027-01-01): independent second checker of agGD_sofic's bound on 11-free factors of the
 * fossil language (AGGD §2.3).  Written separately; differences in method:
 *   - maps: no symbolic event application.  For every cell and branch the FY-1 v'-interval (+-2^-EPSB) is cut by
 *     bisection into pieces with one event sequence (segment() = the engine rule of agFY_check), and on each piece
 *     the affine map x_b = a + 2^-s x is obtained from the two end points: slope = (x_b2 - x_b1)/(x2 - x1) must be a
 *     power of two, a = x_b1 - slope x1; a is then re-verified at the piece midpoint;
 *   - generator: block form with guessed carries.  A node is (c, q, kappa): the not yet emitted value is q + y with
 *     y in I(c) (cell interval widened by 2^-TAU), and kappa = floor(q + y) in {0, 1} has already been added to the
 *     block above.  Expanding y = a_m + 2^-s y' emits the s-digit block floor(2^s (q + a - kappa)) + kappa' and moves to
 *     (src(m), frac(2^s (q + a - kappa)), kappa');  feasibility of a node: q + y in [kappa, kappa + 1] for some y in I(c);
 *   - longest 11-free factor by memoized DFS over (node, last digit) with whole blocks as edges, plus the partial
 *     blocks at both ends; a cycle of 11-free blocks is reported as "unbounded".
 * usage: agGD_check SETFILE TAU
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 Z;
typedef long long ll;
typedef unsigned long long ull;
#define Q 100
static const int G = 40, EPSB = 44;
static Z P2(int k) { return (Z)3 << (Q + k); }
typedef struct { int W, lam; ll k; } cellt;
static cellt *C; static int nC;
static int cmpc(const void *a, const void *b) { const cellt *x = a, *y = b;
    if (x->W != y->W) return x->W < y->W ? -1 : 1; if (x->lam != y->lam) return x->lam < y->lam ? -1 : 1; return x->k < y->k ? -1 : x->k > y->k; }
static int findc(int W, int lam, ll k) { cellt key = { W, lam, k }; cellt *p = bsearch(&key, C, nC, sizeof(cellt), cmpc); return p ? (int)(p - C) : -1; }
/* engine rule of one segment (FL-1 clean, FO-1 EXT, FO-2 absorption) as in agFY_check.c */
static int seg(int W, int lam, Z v, char *ev, int *n_, int *Wb, int *lb, Z *vb) {
    int n = 0;
    for (;;) {
        if (n > 900 || lam > 40 || lam < -60) return 1;
        if (v >= (W == 0 ? P2(-1) : P2(0))) return 1;
        Z g = v + P2(lam);
        if (W == 0) {
            if (g < P2(-1)) { v = g; lam++; ev[n++] = 'c'; continue; }
            if (g >= P2(0)) return 1;
            int top = g >= 3 * P2(-2) ? 3 : 2; v = 4 * g - top * P2(0); W = top == 2 ? 5 : 6; lam += 3; ev[n++] = top == 2 ? 'x' : 'y'; continue;
        }
        if (g < P2(0)) { v = g; lam++; ev[n++] = 'c'; continue; }
        if ((W == 2 || W == 3 || W == 5) && g < P2(1)) { v = g - P2(0); W = W == 2 ? 1 : W == 3 ? 4 : 6; lam++; ev[n++] = 'a'; continue; }
        if (W == 2) return 1;
        *n_ = n; *Wb = W; *lb = lam; *vb = v; return 0;
    }
}
static Z capof(int W) { return (W == 2 || W == 3 || W == 5) ? P2(1) : P2(0); }
/* x_b = 1 - (Cap - v_b)/2^lb, exact when divisible (units 1/(3 2^Q)) */
static Z xb_of(int W, int lb, Z vb) { Z num = capof(W) - vb; Z r = lb >= 0 ? num >> lb : num << (-lb); if (lb >= 0 && (num & (((Z)1 << lb) - 1))) { fprintf(stderr, "xb not exact\n"); exit(2); } return P2(0) - r; }
typedef struct { int src, d0, d1, s; Z a; } mapt;
static mapt *Mp; static int nMp, capMp; static ll nfail;
static int cc_, l2_, W2_; static Z vi_;
static void piece(Z lo, Z hi, int depth) {
    char e1[1000], e2[1000]; int n1, n2, Wa, Wb, la, lb; Z va, vb;
    if (seg(W2_, l2_, lo, e1, &n1, &Wa, &la, &va) || seg(W2_, l2_, hi, e2, &n2, &Wb, &lb, &vb)) { nfail++; return; }
    if (!(n1 == n2 && !memcmp(e1, e2, n1) && Wa == Wb && la == lb)) {
        if (depth > 110) { fprintf(stderr, "depth\n"); exit(2); }
        Z mid = lo + (hi - lo) / 2; piece(lo, mid, depth + 1); piece(mid + 1, hi, depth + 1); return; }
    /* x of the old birth from v': v' = vi + x 2^(l2-1) (the eps shift is not part of the map) */
    if (hi == lo) { fprintf(stderr, "degenerate piece\n"); exit(2); }
    Z xa = xb_of(Wa, la, va), xbv = xb_of(Wb, lb, vb);
    Z dv = hi - lo, dx = xbv - xa;   /* dx_b / dx_old with dx_old = dv / 2^(l2-1) */
    /* slope = dx * 2^(l2-1) / dv = 2^-s */
    int s = -1; for (int t = 0; t < 40; t++) { Z lhs = dx, rhs = dv; int e = l2_ - 1 + t; /* dx*2^(l2-1) * 2^t == dv ? */
        if (e >= 0) lhs = lhs << e; else rhs = rhs << (-e);
        if (lhs == rhs) { s = t; break; } }
    if (s < 0) { fprintf(stderr, "slope is not a power of two (cell %d)\n", cc_); exit(2); }
    /* a = x_b - 2^-s x_old, x_old = (v' - vi) / 2^(l2-1) */
    Z xo = l2_ - 1 >= 0 ? (lo - vi_) >> (l2_ - 1) : (lo - vi_) << (1 - l2_);
    Z a = xa - (xo >> s);
    if ((xo & (((Z)1 << s) - 1))) { /* exactness of 2^-s x_old */ fprintf(stderr, "inexact\n"); exit(2); }
    { /* re-verify at the midpoint */ Z mid = lo + (hi - lo) / 2; mid -= mid % ((Z)3 << 20); char e3[1000]; int n3, W3, l3; Z v3;
      if (mid > lo && mid < hi && !seg(W2_, l2_, mid, e3, &n3, &W3, &l3, &v3)) { Z x3 = l2_ - 1 >= 0 ? (mid - vi_) >> (l2_ - 1) : (mid - vi_) << (1 - l2_);
          if (xb_of(W3, l3, v3) != a + (x3 >> s)) { fprintf(stderr, "midpoint check fails cell %d\n", cc_); exit(2); } } }
    ll k1 = 0, k2 = 0; /* image cells: phi = 1 - x_b */
    { Z ph1 = P2(0) - xbv, ph2 = P2(0) - xa; Z w = (Z)3 << (Q - G); k1 = (ll)(ph1 / w); k2 = (ll)(ph2 / w); ll km = ((ll)1 << G) - 1; if (k1 > km) k1 = km; if (k2 > km) k2 = km; }
    int i1 = findc(Wa, la, k1), i2 = findc(Wa, la, k2);
    if (i1 < 0 || i2 < 0 || i2 - i1 != k2 - k1) { nfail++; return; }
    if (nMp >= capMp) { capMp = capMp ? capMp * 2 : 1024; Mp = realloc(Mp, sizeof(mapt) * capMp); }
    Mp[nMp].src = cc_; Mp[nMp].d0 = i1; Mp[nMp].d1 = i2; Mp[nMp].s = s; Mp[nMp].a = a; nMp++;
}
/* ---- nodes ---- */
static Z *ylo, *yhi;
typedef struct { Z q; int c, kap; } node;
static node *N; static ll nN, capN; static ll *H; static ll hmask;
static ull hh(Z q, int c, int k) { ull x = (ull)q ^ (ull)(q >> 64) * 0x9E3779B97F4A7C15ULL ^ ((ull)c * 0xC2B2AE3D27D4EB4FULL) ^ (ull)k; x ^= x >> 31; x *= 0xBF58476D1CE4E5B9ULL; x ^= x >> 29; return x; }
static ll nid(Z q, int c, int k) {
    ull h = hh(q, c, k) & hmask;
    while (H[h] >= 0) { node *p = &N[H[h]]; if (p->q == q && p->c == c && p->kap == k) return H[h]; h = (h + 1) & hmask; }
    if (nN >= capN) { capN *= 2; N = realloc(N, sizeof(node) * capN); }
    if (2 * nN > (ll)hmask) { fprintf(stderr, "hash full\n"); exit(3); }
    N[nN].q = q; N[nN].c = c; N[nN].kap = k; H[h] = nN; return nN++;
}
static int feasible(Z q, int c, int k) { /* q + y in [k, k+1] for some y in [ylo, yhi] */ return q + yhi[c] >= P2(0) * k && q + ylo[c] <= P2(0) * (k + 1); }
typedef struct { ll to; int s; ull B; } edge;
static edge *E; static ll nE, capE; static ll *eo;
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: agGD_check SETFILE TAU\n"); return 1; }
    int TAU = atoi(argv[2]);
    FILE *f = fopen(argv[1], "r"); if (!f) return 1; int cap = 512; C = malloc(sizeof(cellt) * cap); int W, lam; ll k;
    while (fscanf(f, "%d %d %lld", &W, &lam, &k) == 3) { if (nC == cap) { cap *= 2; C = realloc(C, sizeof(cellt) * cap); } C[nC].W = W; C[nC].lam = lam; C[nC].k = k; nC++; }
    fclose(f); qsort(C, nC, sizeof(cellt), cmpc);
    for (int i = 0; i < nC; i++) for (int br = 0; br < 2; br++) {
        int wr = (C[i].W == 3 || C[i].W == 4) ? 2 : (C[i].W == 5 || C[i].W == 6) ? 1 : 0, d;
        if (br == 0) { W2_ = wr == 0 ? 1 : wr == 1 ? 3 : 0; d = wr == 2 ? -7 : -5; vi_ = wr == 2 ? P2(-1) / 3 : 2 * P2(0) / 3; }
        else { W2_ = wr == 0 ? 0 : wr == 1 ? 1 : 2; d = wr == 1 ? -10 : -8; vi_ = wr == 1 ? 3 * P2(-2) : 0; }
        l2_ = C[i].lam + d; cc_ = i;
        Z x0 = (Z)3 * (((Z)1 << G) - C[i].k - 1) << (Q - G), x1 = (Z)3 * (((Z)1 << G) - C[i].k) << (Q - G);
        Z lo = vi_ + (l2_ - 1 >= 0 ? x0 << (l2_ - 1) : x0 >> (1 - l2_)) - P2(-EPSB), hi = vi_ + (l2_ - 1 >= 0 ? x1 << (l2_ - 1) : x1 >> (1 - l2_)) + P2(-EPSB);
        if (lo < 0) lo = 0;
        piece(lo, hi, 0);
    }
    printf("cells %d, map pieces %d, failures %lld\n", nC, nMp, nfail); if (nfail) return 2;
    ylo = malloc(sizeof(Z) * nC); yhi = malloc(sizeof(Z) * nC);
    for (int i = 0; i < nC; i++) { ylo[i] = ((Z)3 * (((Z)1 << G) - C[i].k - 1) << (Q - G)) - P2(-TAU); yhi[i] = ((Z)3 * (((Z)1 << G) - C[i].k) << (Q - G)) + P2(-TAU); }
    /* predecessor lists */
    int *np = calloc(nC, sizeof(int)); int **pl = malloc(sizeof(int *) * nC);
    for (int m = 0; m < nMp; m++) for (int c = Mp[m].d0; c <= Mp[m].d1; c++) np[c]++;
    for (int c = 0; c < nC; c++) { pl[c] = malloc(sizeof(int) * (np[c] + 1)); np[c] = 0; }
    for (int m = 0; m < nMp; m++) for (int c = Mp[m].d0; c <= Mp[m].d1; c++) pl[c][np[c]++] = m;
    capN = 1 << 16; N = malloc(sizeof(node) * capN); hmask = (1LL << 23) - 1; H = malloc(sizeof(ll) * (hmask + 1)); memset(H, -1, sizeof(ll) * (hmask + 1));
    for (int c = 0; c < nC; c++) nid(0, c, 0);      /* the top of x (value y = x in I(c), kappa = 0) */
    ll ntop = nN;
    capE = 1 << 16; E = malloc(sizeof(edge) * capE); eo = malloc(sizeof(ll) * 2); ll eocap = 2; eo[0] = 0;
    for (ll v = 0; v < nN; v++) {
        if (v + 2 > eocap) { eocap *= 2; eo = realloc(eo, sizeof(ll) * eocap); }
        Z q = N[v].q; int c = N[v].c, kap = N[v].kap;
        for (int t = 0; t < np[c]; t++) { int m = pl[c][t]; int s = Mp[m].s; int c2 = Mp[m].src;
            Z w = (q + Mp[m].a - P2(0) * kap) << s;      /* 2^s (q + a - kappa), units 1/(3 2^Q) */
            Z fl = w >= 0 ? w / P2(0) : -((-w + P2(0) - 1) / P2(0));
            Z q2 = w - fl * P2(0);
            for (int k2 = 0; k2 < 2; k2++) { Z B = fl + k2; if (B < 0 || B >= ((Z)1 << s)) continue; if (!feasible(q2, c2, k2)) continue;
                ll to = nid(q2, c2, k2); if (nE >= capE) { capE *= 2; E = realloc(E, sizeof(edge) * capE); }
                E[nE].to = to; E[nE].s = s; E[nE].B = (ull)B; nE++; } }
        eo[v + 1] = nE;
        if (nN > 4000000) { printf("too many nodes\n"); return 3; }
    }
    printf("top nodes %lld, nodes %lld, block edges %lld\n", ntop, nN, nE);
    /* core */
    char *al = malloc(nN); memset(al, 1, nN); int ch = 1; ll rounds = 0;
    while (ch) { ch = 0; rounds++; for (ll v = 0; v < nN; v++) if (al[v]) { int any = 0; for (ll e = eo[v]; e < eo[v + 1] && !any; e++) if (al[E[e].to]) any = 1; if (!any) { al[v] = 0; ch = 1; } } }
    ll ncore = 0; for (ll v = 0; v < nN; v++) ncore += al[v]; printf("core nodes %lld\n", ncore);
    /* block helpers: digits MSB first */
    #define DIG(B, s, i) ((int)(((B) >> ((s) - 1 - (i))) & 1))
    /* L[v][lb] = longest 11-free continuation after node v given last digit lb */
    int *L = malloc(sizeof(int) * 2 * nN); char *col = calloc(2 * nN, 1); ll *st = malloc(sizeof(ll) * 2 * nN), *ix = malloc(sizeof(ll) * 2 * nN);
    ll cyc = 0;
    for (ll r0 = 0; r0 < 2 * nN && !cyc; r0++) { if (!al[r0 >> 1] || col[r0]) continue;
        ll sp = 0; st[sp] = r0; ix[sp] = eo[r0 >> 1]; col[r0] = 1; L[r0] = 0; sp++;
        while (sp && !cyc) { ll u = st[sp - 1]; ll v = u >> 1; int lb = (int)(u & 1);
            if (ix[sp - 1] < eo[v + 1]) { ll e = ix[sp - 1]++; if (!al[E[e].to]) continue;
                int s = E[e].s; ull B = E[e].B; int prev = lb, p = 0, whole = 1;
                for (int i = 0; i < s; i++) { int d = DIG(B, s, i); if (prev && d) { whole = 0; break; } prev = d; p++; }
                if (p > L[u]) L[u] = p;
                if (!whole) continue;
                ll w = 2 * E[e].to + DIG(B, s, s - 1);
                if (col[w] == 1) { cyc = 1; break; }
                if (col[w] == 0) { col[w] = 1; L[w] = 0; st[sp] = w; ix[sp] = eo[w >> 1]; sp++; continue; }
                if (s + L[w] > L[u]) L[u] = s + L[w];
            } else { col[u] = 2; sp--; if (sp) { ll par = st[sp - 1]; /* the edge just finished was whole; add its length */
                    ll e = ix[sp - 1] - 1; int s = E[e].s; if (s + L[u] > L[par]) L[par] = s + L[u]; } }
        } }
    if (cyc) { printf("11-free cycle: unbounded\n"); return 1; }
    /* factors: start inside a block (a suffix from position i that is 11-free) then continue; or inside one block */
    int best = 0;
    for (ll v = 0; v < nN; v++) if (al[v]) for (ll e = eo[v]; e < eo[v + 1]; e++) { if (!al[E[e].to]) continue; int s = E[e].s; ull B = E[e].B;
        for (int i = 0; i < s; i++) { int len = 0, prev = 0, ok = 1; for (int j = i; j < s; j++) { int d = DIG(B, s, j); if (prev && d) { ok = 0; break; } prev = d; len++; }
            int tot = ok ? len + L[2 * E[e].to + DIG(B, s, s - 1)] : len; if (tot > best) best = tot; } }
    /* also factors that start at the very top (before the first block) */
    for (ll v = 0; v < ntop; v++) if (al[v] && L[2 * v] > best) best = L[2 * v];
    printf("longest 11-free factor of the fossil language: %d digits\n", best);
    return 0;
}
