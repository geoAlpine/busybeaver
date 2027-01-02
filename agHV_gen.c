/* agHV_gen.c (agent HV, 2027-01-02): agHP_sofic.c plus a GEN mode that emits a long fossil-legal digit string below
 * the real top T digits of an orbit string: usage agHV_gen SETFILE QR TAU GEN <file with one R line> T N
 * (env GMODE=ADV: greedy, always take a successor whose longest pattern-avoiding future is largest, so the pattern of
 * DFA=RUN2 / PAT=11 is completed as rarely as the greedy finds; GMODE=RND: uniform random core edge; GMODE=OPT: exact minimum number of completions per chunk of CH digits by a
 * backward DP over (generator state x DFA state); SEED).  The digits
 * are read top-down after a subset simulation of the real top T digits from the string's own cell, so the whole
 * string (top T + N generated) is a factor of the fossil language.  Output: "GEN <digits>" and the pattern count.
 * Everything else is agHP_sofic verbatim.
 *
 * original header: agHP_sofic.c (agent HP, 2027-01-02): agGD_sofic.c with the final section replaced by a pattern-avoidance
 * search: longest factor of the fossil language with fewer than NOCC (env, default 1) pairwise disjoint occurrences
 * of the pattern PAT (env, default 0110).  Node = (generator state, phase = occurrences found so far, KMP state);
 * after an occurrence the KMP state restarts at 0 (greedy leftmost = maximum number of disjoint occurrences).
 * Longest path over core states, cycle = unbounded.  WIT=1 prints a witness.  Everything above is agGD_sofic verbatim.
 *
 * original header: agGD_sofic.c (agent GD, 2027-01-01): the sofic ("fossil") generator of the binary digits of x = 1 - phi for F15,
 * built from AGFY's closed cell set (G = 40) and the exact birth-to-birth affine maps of the automaton (AGGD §2).
 *
 * 1. Maps.  For every cell (W, Lambda, k) and branch (K0, K>=1/D'1) the v'-interval of FY-1 (with +-2^-EPSB, as in
 *    agFY_check) is cut, by bisection, into pieces on which the segment to the next birth takes one event sequence
 *    (segment() is agFY_check's verbatim).  On a piece the map is affine: x_b = a + 2^-s x (x = 1 - phi at the old
 *    birth, x_b at the new one), with a computed symbolically from the event sequence (exact, units 1/(3*2^100)).
 *    A piece's image cells are the cells of its two end points (monotone map).
 * 2. Generator.  Digits of z = sum_k 2^-S_k a_k (the exact IFS point along a backward path of cells) are produced
 *    top-down.  State (c, g, r): the unexpanded remainder is 2^-g y with y in I(c) (cell interval, widened by
 *    2^-TAU), r = the exact carried fraction (units 1/(3*2^QR)).  A digit d is allowed iff some y in I(c) keeps
 *    u = 2r - d + 2^-(g-1) y in [0, 1]; at g = 0 the remainder y is expanded as a_m + 2^-s_m y' over every piece m
 *    whose image contains c (y' in the cell of m's source).  Every true digit string of z is a path (sound).
 * 3. Core: states with an infinite future (all others are pruned; z's digit string is infinite).
 * 4. Longest 11-free factor over all core paths (cycle = unbounded), optionally after a +-1 carry at the bottom end
 *    of the factor (MODE carry, §2.4), and the list of witness strings.
 * 5. VALIDATE mode: read "R root eV W lam phi62 hexbits" lines (agGD_trace) and run the NFA (subset simulation) on
 *    R's bits from the top; report how deep each orbit string is accepted.
 * usage: agGD_sofic SETFILE QR TAU [VALIDATE file] ; env WIT=1 prints a witness of the longest 11-free factor
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 Z;
typedef long long ll;
typedef unsigned long long ull;
#define Q 100
static int G = 40, EPSB = 44;
static Z P2(int k) { return (Z)3 << (Q + k); }

typedef struct { int W, lam; ll k; } st;
static st *S; static int nS;
static int cmpst(const void *a, const void *b) { const st *x = a, *y = b;
    if (x->W != y->W) return x->W - y->W; if (x->lam != y->lam) return x->lam - y->lam; return x->k < y->k ? -1 : x->k > y->k; }
static int idx(int W, int lam, ll k) { st key = { W, lam, k }; st *p = bsearch(&key, S, nS, sizeof(st), cmpst); return p ? (int)(p - S) : -1; }

enum { F_OK, F_TH, F_EXTRA, F_LAM, F_W11, F_LONG };
static int segment(int W, int lam, Z v, char *buf, int *len, int *Wb, int *lb, Z *vb) {   /* agFY_check.c verbatim */
    int n = 0;
    for (;;) {
        if (n > 900) return F_LONG;
        if (lam > 40 || lam < -60) return F_LAM;
        Z th = W == 0 ? P2(-1) : P2(0);
        if (v >= th) return F_TH;
        Z g = v + P2(lam);
        if (W == 0) {
            if (g < P2(-1)) { v = g; lam++; buf[n++] = 'c'; continue; }
            if (g >= P2(0)) return F_EXTRA;
            int top = g >= 3 * P2(-2) ? 3 : 2;
            v = 4 * g - top * P2(0); W = top == 2 ? 5 : 6; lam += 3; buf[n++] = top == 2 ? 'x' : 'y'; continue;
        }
        if (g < P2(0)) { v = g; lam++; buf[n++] = 'c'; continue; }
        if ((W == 2 || W == 3 || W == 5) && g < P2(1)) { v = g - P2(0); W = W == 2 ? 1 : W == 3 ? 4 : 6; lam++; buf[n++] = 'a'; continue; }
        if (W == 2) return F_W11;
        buf[n++] = 'b'; *len = n; *Wb = W; *lb = lam; *vb = v; return F_OK;
    }
}
static ll cellof(int W, int lam, Z v) {
    Z cap = (W == 2 || W == 3 || W == 5) ? P2(1) : P2(0);
    Z num = cap - v; if (num < 0) { fprintf(stderr, "negative phi\n"); exit(2); }
    int sh = Q + lam - G; Z den = (Z)3 << sh; ll k = (ll)(num / den); ll km = ((ll)1 << G) - 1; if (k > km) k = km; return k;
}
static void law(int W, int K0, int *W2, int *d, Z *vi) {   /* agFY_check.c */
    int wr = (W == 3 || W == 4) ? 2 : (W == 5 || W == 6) ? 1 : 0;
    if (K0) { *W2 = wr == 0 ? 1 : wr == 1 ? 3 : 0; *d = wr == 2 ? -7 : -5; *vi = wr == 2 ? P2(-1) / 3 * 1 : 2 * P2(0) / 3; }
    else    { *W2 = wr == 0 ? 0 : wr == 1 ? 1 : 2; *d = wr == 1 ? -10 : -8; *vi = wr == 1 ? 3 * P2(-2) : 0; }
}

/* ---- maps ---- */
typedef struct { int src, dst_lo, dst_hi, s, br; Z a; char ev[64]; } mp;
static mp *M; static int nM, capM;
static int curc, curbr, l2g, W2g; static Z vig; static ll nbad;
static void addpiece(const char *ev, int n, int Wb, int lb, Z vlo, Z vhi) {
    /* symbolic: v = alpha + x 2^be */
    Z al = vig; int be = l2g - 1, lam = l2g, W = W2g;
    for (int i = 0; i < n; i++) {
        char e = ev[i];
        if (e == 'c') { al += P2(lam); lam++; }
        else if (e == 'x' || e == 'y') { al = 4 * (al + P2(lam)) - (e == 'x' ? 2 : 3) * P2(0); be += 2; lam += 3; W = e == 'x' ? 5 : 6; }
        else if (e == 'a') { al = al + P2(lam) - P2(0); lam++; }
        else if (e == 'b') break;
    }
    (void)W;
    if (lam != lb) { fprintf(stderr, "lam mismatch\n"); exit(2); }
    Z cap = (Wb == 2 || Wb == 3 || Wb == 5) ? P2(1) : P2(0);
    Z num = P2(lb) - cap + al;         /* a = num / 2^lb */
    Z a;
    if (lb >= 0) { if (num % ((Z)1 << lb)) { fprintf(stderr, "a not exact\n"); exit(2); } a = num >> lb; } else a = num << (-lb);
    int s = lb - be;
    if (s < 1) { fprintf(stderr, "s<1\n"); exit(2); }
    ll k1 = cellof(Wb, lb, vhi), k2 = cellof(Wb, lb, vlo);
    int i1 = idx(Wb, lb, k1), i2 = idx(Wb, lb, k2);
    if (i1 < 0 || i2 < 0) { if (nbad < 3) fprintf(stderr, "bad piece src %d br %d Wb %d lb %d k %lld..%lld\n", curc, curbr, Wb, lb, k1, k2); nbad++; return; }
    for (ll k = k1; k <= k2; k++) if (idx(Wb, lb, k) < 0) { nbad++; return; }
    /* merge with the previous piece if identical map */
    if (nM && M[nM - 1].src == curc && M[nM - 1].br == curbr && M[nM - 1].a == a && M[nM - 1].s == s && M[nM - 1].dst_hi + 1 >= i1 && M[nM - 1].dst_lo <= i2 + 1) {
        if (i1 < M[nM - 1].dst_lo) M[nM - 1].dst_lo = i1; if (i2 > M[nM - 1].dst_hi) M[nM - 1].dst_hi = i2; return; }
    if (nM >= capM) { capM = capM ? 2 * capM : 1024; M = realloc(M, sizeof(mp) * capM); }
    mp *m = &M[nM++]; m->src = curc; m->br = curbr; m->a = a; m->s = s; m->dst_lo = i1; m->dst_hi = i2;
    int q = n < 63 ? n : 63; memcpy(m->ev, ev, q); m->ev[q] = 0;
}
static void pieces(int W, int lam, Z lo, Z hi, int depth) {
    char b1[1000], b2[1000]; int n1 = 0, n2 = 0, W1, Wb2, l1, lb2; Z v1, v2;
    int r1 = segment(W, lam, lo, b1, &n1, &W1, &l1, &v1), r2 = segment(W, lam, hi, b2, &n2, &Wb2, &lb2, &v2);
    if (r1 || r2) { fprintf(stderr, "segment failure %d %d\n", r1, r2); nbad++; return; }
    if (n1 == n2 && !memcmp(b1, b2, n1) && W1 == Wb2 && l1 == lb2) { addpiece(b1, n1, W1, l1, v1, v2); return; }
    if (depth > 100) { fprintf(stderr, "bisection depth\n"); exit(2); }
    Z mid = lo + (hi - lo) / 2;
    pieces(W, lam, lo, mid, depth + 1); pieces(W, lam, mid + 1, hi, depth + 1);
}

/* ---- generator ---- */
static int QR, TAU;
static ll R1;                   /* 1 in r-units = 3 * 2^QR */
static ll *Ar;                  /* a of map m in r-units */
static Z *xlo, *xhi;            /* cell intervals in units 1/(3*2^Q), widened */
static int **pred, *npred;      /* maps whose image contains cell c */
static int feas(int c, int g, ll r) {   /* exists y in I(c): 0 <= r + 2^-g y <= 1 */
    Z rq = ((Z)r) << (Q - QR);             /* r in Q units */
    Z lhs_hi = (rq << g) + xhi[c], lhs_lo = (rq << g) + xlo[c];
    return lhs_hi >= 0 && lhs_lo <= ((Z)3 << (Q + g));
}
/* state table */
typedef struct { ll r; int c, g; } key;
static key *K; static ll nK, capK; static ll *hsh; static ll hcap;
static ull hk(int c, int g, ll r) { ull h = (ull)r * 0x9E3779B97F4A7C15ULL ^ ((ull)c << 20) ^ ((ull)g << 50); h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ULL; h ^= h >> 32; return h; }
static ll getst(int c, int g, ll r, int *isnew) {
    ull h = hk(c, g, r) & (hcap - 1);
    while (hsh[h] >= 0) { key *k = &K[hsh[h]]; if (k->c == c && k->g == g && k->r == r) { *isnew = 0; return hsh[h]; } h = (h + 1) & (hcap - 1); }
    if (nK >= capK) { capK *= 2; K = realloc(K, sizeof(key) * capK); }
    if (nK * 2 >= hcap) { fprintf(stderr, "hash full (%lld states)\n", nK); exit(3); }
    K[nK].c = c; K[nK].g = g; K[nK].r = r; hsh[h] = nK; *isnew = 1; return nK++;
}
/* successors of a state on digit d: written to out[], returns count */
static int succ(ll sid, int d, ll *out, int *isn, int mk) {
    int c = K[sid].c, g = K[sid].g; ll r = 2 * K[sid].r - (ll)d * R1; int n = 0, nw;
    if (g - 1 >= 1) { if (feas(c, g - 1, r)) { ll t = mk ? getst(c, g - 1, r, &nw) : 0; if (mk) { out[n] = t; isn[n] = nw; } n++; } return n; }
    if (!feas(c, 0, r)) return 0;
    for (int q = 0; q < npred[c]; q++) { int m = pred[c][q]; ll r2 = r + Ar[m]; int c2 = M[m].src, s = M[m].s;
        if (!feas(c2, s, r2)) continue;
        ll t = mk ? getst(c2, s, r2, &nw) : 0; if (mk) { out[n] = t; isn[n] = nw; } n++; }
    return n;
}
/* adjacency (CSR) */
static ll *eoff[2], *edst[2];

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agGD_sofic SETFILE QR TAU [VALIDATE file]\n"); return 1; }
    QR = atoi(argv[2]); TAU = atoi(argv[3]);
    FILE *f = fopen(argv[1], "r"); if (!f) { perror("set"); return 1; }
    int cap = 1024; S = malloc(sizeof(st) * cap); int W, lam; ll k;
    while (fscanf(f, "%d %d %lld", &W, &lam, &k) == 3) { if (nS >= cap) { cap *= 2; S = realloc(S, sizeof(st) * cap); } S[nS].W = W; S[nS].lam = lam; S[nS].k = k; nS++; }
    fclose(f); qsort(S, nS, sizeof(st), cmpst);
    Z eps = P2(-EPSB);
    for (int i = 0; i < nS; i++) for (int br = 0; br < 2; br++) {
        int d; law(S[i].W, br == 0, &W2g, &d, &vig); l2g = S[i].lam + d; curc = i; curbr = br;
        Z a = vig + (Z)3 * (((Z)1 << G) - (S[i].k + 1)) * ((Z)1 << (Q - G + l2g - 1)) - eps;
        Z b = vig + (Z)3 * (((Z)1 << G) - S[i].k) * ((Z)1 << (Q - G + l2g - 1)) + eps;
        if (a < 0) a = 0;
        pieces(W2g, l2g, a, b, 0);
    }
    printf("cells %d, maps (pieces) %d, pieces with image outside the set %lld\n", nS, nM, nbad);
    if (nbad) return 2;
    int smax = 0, smin = 99, qneed = 0;
    for (int m = 0; m < nM; m++) { if (M[m].s > smax) smax = M[m].s; if (M[m].s < smin) smin = M[m].s;
        Z a = M[m].a; int q = 0; while (q < Q && (a % ((Z)1 << (Q - q)))) q++; if (q > qneed) qneed = q; }
    printf("s in [%d, %d]; a needs QR >= %d (dyadic depth of a, over the common factor 3)\n", smin, smax, qneed);
    if (getenv("MAPS")) for (int m = 0; m < nM; m++) printf("MAP %d src %d (W%d lam%d k%lld) br %d s %d a=%.12f dst %d..%d ev %s\n", m, M[m].src, S[M[m].src].W, S[M[m].src].lam, S[M[m].src].k, M[m].br, M[m].s, (double)M[m].a / (double)P2(0), M[m].dst_lo, M[m].dst_hi, M[m].ev);
    if (QR < qneed || QR > 56) { printf("QR must be in [%d, 56]\n", qneed); return 2; }
    R1 = 3LL << QR;
    Ar = malloc(sizeof(ll) * nM); for (int m = 0; m < nM; m++) Ar[m] = (ll)(M[m].a >> (Q - QR));
    xlo = malloc(sizeof(Z) * nS); xhi = malloc(sizeof(Z) * nS);
    Z tau = TAU > 0 ? P2(-TAU) : 0;
    for (int i = 0; i < nS; i++) { xlo[i] = (Z)3 * (((Z)1 << G) - S[i].k - 1) * ((Z)1 << (Q - G)) - tau; xhi[i] = (Z)3 * (((Z)1 << G) - S[i].k) * ((Z)1 << (Q - G)) + tau; }
    npred = calloc(nS, sizeof(int)); pred = malloc(sizeof(int *) * nS);
    for (int m = 0; m < nM; m++) for (int c = M[m].dst_lo; c <= M[m].dst_hi; c++) npred[c]++;
    for (int c = 0; c < nS; c++) { pred[c] = malloc(sizeof(int) * (npred[c] + 1)); npred[c] = 0; }
    for (int m = 0; m < nM; m++) for (int c = M[m].dst_lo; c <= M[m].dst_hi; c++) pred[c][npred[c]++] = m;
    int mxp = 0; for (int c = 0; c < nS; c++) if (npred[c] > mxp) mxp = npred[c];
    int nopred = 0; for (int c = 0; c < nS; c++) if (!npred[c]) nopred++;
    printf("max predecessors of a cell %d, cells without predecessor %d\n", mxp, nopred);

    /* BFS */
    capK = 1 << 20; K = malloc(sizeof(key) * capK); hcap = 1LL << 24; hsh = malloc(sizeof(ll) * hcap); memset(hsh, -1, sizeof(ll) * hcap);
    ll *buf = malloc(sizeof(ll) * (mxp + 4)); int *isn = malloc(sizeof(int) * (mxp + 4)); int nw;
    ll nstart = 0;
    for (int c = 0; c < nS; c++) for (int q = 0; q < npred[c]; q++) { int m = pred[c][q];
        if (feas(M[m].src, M[m].s, Ar[m])) { getst(M[m].src, M[m].s, Ar[m], &nw); nstart++; } }
    ll nst0 = nK;
    /* edges built in two passes per digit: count, then fill; states discovered in BFS order (K array is the queue) */
    ll ecap = 1 << 22, ne = 0; ll *es = malloc(sizeof(ll) * ecap), *ed = malloc(sizeof(ll) * ecap); char *el = malloc(ecap);
    for (ll sid = 0; sid < nK; sid++) {
        for (int d = 0; d < 2; d++) { int n = succ(sid, d, buf, isn, 1);
            for (int q = 0; q < n; q++) { if (ne >= ecap) { ecap *= 2; es = realloc(es, sizeof(ll) * ecap); ed = realloc(ed, sizeof(ll) * ecap); el = realloc(el, ecap); }
                es[ne] = sid; ed[ne] = buf[q]; el[ne] = (char)d; ne++; } }
        if (nK > 8000000) { printf("too many states\n"); return 3; }
    }
    printf("start states %lld (distinct %lld), states %lld, edges %lld\n", nstart, nst0, nK, ne);
    /* CSR per digit */
    for (int d = 0; d < 2; d++) { eoff[d] = calloc(nK + 1, sizeof(ll)); }
    for (ll e = 0; e < ne; e++) eoff[(int)el[e]][es[e] + 1]++;
    for (int d = 0; d < 2; d++) { for (ll i = 0; i < nK; i++) eoff[d][i + 1] += eoff[d][i]; edst[d] = malloc(sizeof(ll) * (eoff[d][nK] + 1)); }
    { ll *fill[2]; for (int d = 0; d < 2; d++) { fill[d] = malloc(sizeof(ll) * nK); memcpy(fill[d], eoff[d], sizeof(ll) * nK); }
      for (ll e = 0; e < ne; e++) { int d = el[e]; edst[d][fill[d][es[e]]++] = ed[e]; } free(fill[0]); free(fill[1]); }
    free(es); free(ed); free(el);
    /* core: iteratively remove states without a successor in the core */
    char *alive = malloc(nK); memset(alive, 1, nK);
    { ll *outd = calloc(nK, sizeof(ll)); for (ll i = 0; i < nK; i++) outd[i] = (eoff[0][i + 1] - eoff[0][i]) + (eoff[1][i + 1] - eoff[1][i]);
      /* reverse adjacency */
      ll *roff = calloc(nK + 1, sizeof(ll)); for (int d = 0; d < 2; d++) for (ll i = 0; i < nK; i++) for (ll e = eoff[d][i]; e < eoff[d][i + 1]; e++) roff[edst[d][e] + 1]++;
      for (ll i = 0; i < nK; i++) roff[i + 1] += roff[i];
      ll *rsrc = malloc(sizeof(ll) * (roff[nK] + 1)); ll *fl = malloc(sizeof(ll) * nK); memcpy(fl, roff, sizeof(ll) * nK);
      for (int d = 0; d < 2; d++) for (ll i = 0; i < nK; i++) for (ll e = eoff[d][i]; e < eoff[d][i + 1]; e++) rsrc[fl[edst[d][e]]++] = i;
      ll *stk = malloc(sizeof(ll) * nK), sp = 0, ndead = 0;
      for (ll i = 0; i < nK; i++) if (!outd[i]) { alive[i] = 0; stk[sp++] = i; }
      while (sp) { ll v = stk[--sp]; ndead++; for (ll e = roff[v]; e < roff[v + 1]; e++) { ll u = rsrc[e]; if (alive[u] && --outd[u] == 0) { alive[u] = 0; stk[sp++] = u; } } }
      printf("core states %lld (pruned %lld with finite future)\n", nK - ndead, ndead);
      free(outd); free(roff); free(rsrc); free(fl); free(stk); }

    if (argc > 5 && !strcmp(argv[4], "VALIDATE")) {
        /* subset simulation on orbit strings: R's bits from the top (depth 1 = bit eV-1) */
        FILE *vf = fopen(argv[5], "r"); if (!vf) { perror("val"); return 1; }
        static char line[1 << 22]; ll nstr = 0, worst = 1LL << 60, worstroot = -1; ll hist[8] = { 0 };
        char *cur = calloc(nK, 1), *nxt = calloc(nK, 1); ll *lst = malloc(sizeof(ll) * nK), *lst2 = malloc(sizeof(ll) * nK);
        while (fgets(line, sizeof line, vf)) {
            ll rt, eV; int Wv, lv; char hex[8]; int off;
            if (sscanf(line, "R %lld %lld %d %d %7s %n", &rt, &eV, &Wv, &lv, hex, &off) < 5) continue;
            char *h = line + off; int nh = (int)strlen(h); while (nh && (h[nh - 1] == '\n' || h[nh - 1] == ' ')) nh--;
            /* hex string of R, most significant first, exactly ceil(eV/4) digits (leading zeros kept) */
            ll nb = (ll)nh * 4, lead = nb - eV;   /* bits to skip at the front */
            /* start cell: phi62 given in hex field */
            ull ph = strtoull(hex, 0, 16); (void)ph;
            ull ph62; sscanf(line, "R %*s %*s %*s %*s %llx", &ph62);
            int c0 = idx(Wv, lv, (ll)(ph62 >> (62 - G)));
            if (c0 < 0) { printf("orbit state not in set root %lld\n", rt); continue; }
            ll nl = 0;
            ll bstart = lead; ll WIN = getenv("WIN") ? atoll(getenv("WIN")) : 0;
            if (WIN > 0 && WIN < eV) {   /* factor mode: start at depth eV - WIN with every core state */
                bstart = lead + eV - WIN; for (ll q = 0; q < nK; q++) if (alive[q]) { cur[q] = 1; lst[nl++] = q; } }
            else for (int q = 0; q < npred[c0]; q++) { int m = pred[c0][q]; if (!feas(M[m].src, M[m].s, Ar[m])) continue;
                ll t = getst(M[m].src, M[m].s, Ar[m], &nw); if (nw) { printf("new start state?\n"); return 3; } if (!cur[t]) { cur[t] = 1; lst[nl++] = t; } }
            ll acc = 0, alivemiss = 0;
            for (ll bi = bstart; bi < nb && nl; bi++) {
                int hd = h[bi / 4]; hd = hd <= '9' ? hd - '0' : hd - 'a' + 10; int d = (hd >> (3 - bi % 4)) & 1;
                ll nl2 = 0;
                for (ll q = 0; q < nl; q++) { ll s = lst[q]; cur[s] = 0; for (ll e = eoff[d][s]; e < eoff[d][s + 1]; e++) { ll t = edst[d][e]; if (!nxt[t]) { nxt[t] = 1; lst2[nl2++] = t; } } }
                { char *tc = cur; cur = nxt; nxt = tc; ll *tl = lst; lst = lst2; lst2 = tl; nl = nl2; }
                if (nl) acc++;
                { int anyal = 0; for (ll q = 0; q < nl && !anyal; q++) if (alive[lst[q]]) anyal = 1; if (!anyal && nl) alivemiss++; }
            }
            for (ll q = 0; q < nl; q++) cur[lst[q]] = 0;
            ll deficit = nb - bstart - acc; nstr++;
            /* bit at height hgt of R (hgt = eV - depth); lowest 11, 11-free factors inside the accepted part and overall */
            #define RB(hgt) ({ ll _bi = lead + (eV - 1 - (hgt)); int _hd = h[_bi / 4]; _hd = _hd <= '9' ? _hd - '0' : _hd - 'a' + 10; (_hd >> (3 - _bi % 4)) & 1; })
            ll low11 = -1, run = 0, mfa = 0, mfall = 0, mfall_h = -1, topcut = 45; int prev = 0;
            for (ll hg = 0; hg < eV; hg++) { int bt = RB(hg); if (bt && prev && low11 < 0) low11 = hg - 1;
                if (bt && prev) run = 1; else run++;
                if (hg < eV - topcut) { if (run > mfall) { mfall = run; mfall_h = hg - run + 1; } if (hg >= deficit && run > mfa && hg - run + 1 >= deficit) mfa = run; }
                prev = bt; }
            if (mfa > 38) printf("ACCEPTED PART HAS A LONG 11-FREE FACTOR root %lld len %lld\n", rt, mfa);
            printf("D %lld eV %lld deficit %lld low11 %lld maxfree_all %lld at %lld maxfree_accepted %lld\n", rt, eV, deficit, low11, mfall, mfall_h, mfa);
            int hb = deficit <= 0 ? 0 : deficit <= 50 ? 1 : deficit <= 100 ? 2 : deficit <= 200 ? 3 : deficit <= 400 ? 4 : 5; hist[hb]++;
            if (acc < worst) { worst = acc; worstroot = rt; }
            if (getenv("VSHOW")) printf("V %lld eV %lld accepted %lld deficit %lld\n", rt, eV, acc, deficit);
        }
        printf("VALIDATE strings %lld; accepted-depth deficit (eV - accepted digits): 0:%lld 1-50:%lld 51-100:%lld 101-200:%lld 201-400:%lld >400:%lld; smallest accepted depth %lld (root %lld)\n",
               nstr, hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], worst, worstroot);
        return 0;
    }

    /* longest runs of one digit (d = 0, 1) on core paths: longest path in the subgraph of d-edges (DFS, cycle = unbounded) */
    for (int d = 0; d < 2; d++) {
        int *bl = malloc(sizeof(int) * nK); char *cl = calloc(nK, 1); ll *sk = malloc(sizeof(ll) * nK), *ik = malloc(sizeof(ll) * nK); int cy = 0, mxr = 0;
        for (ll r0 = 0; r0 < nK && !cy; r0++) { if (!alive[r0] || cl[r0]) continue; ll sp2 = 0; sk[sp2] = r0; ik[sp2] = eoff[d][r0]; cl[r0] = 1; bl[r0] = 0; sp2++;
            while (sp2 && !cy) { ll v = sk[sp2 - 1];
                if (ik[sp2 - 1] < eoff[d][v + 1]) { ll t = edst[d][ik[sp2 - 1]++]; if (!alive[t]) continue;
                    if (cl[t] == 1) { cy = 1; break; } if (cl[t] == 0) { cl[t] = 1; bl[t] = 0; sk[sp2] = t; ik[sp2] = eoff[d][t]; sp2++; } else if (bl[t] + 1 > bl[v]) bl[v] = bl[t] + 1; }
                else { cl[v] = 2; sp2--; if (sp2) { ll u = sk[sp2 - 1]; if (bl[v] + 1 > bl[u]) bl[u] = bl[v] + 1; } } } }
        for (ll v = 0; v < nK; v++) if (alive[v] && bl[v] > mxr) mxr = bl[v];
        if (cy) printf("longest run of %d: unbounded (cycle)\n", d); else printf("longest run of digit %d in the fossil language: %d\n", d, mxr);
        free(bl); free(cl); free(sk); free(ik); }
    /* pattern avoidance: a DFA read on the digits top-down (the order the generator emits them); tr[q][d] = -1 = pattern seen.
     * PAT=<bits> (default 0110) with NOCC: fewer than NOCC disjoint occurrences (KMP, restart after each occurrence).
     * DFA=RUN2: the pattern of AGHP (W2''), top-down: a 0, then a run of >= 2 ones, then a 0, then (anywhere lower) a 1. */
    const char *PAT = getenv("PAT") ? getenv("PAT") : "0110"; int PL = (int)strlen(PAT);
    int NOCC = getenv("NOCC") ? atoi(getenv("NOCC")) : 1;
    int tr[256][2], NQ; const char *dfa = getenv("DFA"); char pname[64];
    if (dfa && !strcmp(dfa, "RUN2")) { NQ = 5; snprintf(pname, sizeof pname, "RUN2 (0 1^k 0 .* 1 top-down, k>=2)");
        int t[5][2] = { { 1, 0 }, { 1, 2 }, { 1, 3 }, { 4, 3 }, { 4, -1 } }; memcpy(tr, t, sizeof t); }
    else { int dl[64][2]; int fail[64]; fail[0] = -1; for (int k = 1; k <= PL; k++) { int f = fail[k - 1]; while (f >= 0 && PAT[f] != PAT[k - 1]) f = fail[f]; fail[k] = f + 1; }
        for (int k = 0; k < PL; k++) for (int d = 0; d < 2; d++) { int q = k; while (q >= 0 && PAT[q] - '0' != d) q = fail[q]; dl[k][d] = q + 1; }
        NQ = NOCC * PL; for (int p = 0; p < NOCC; p++) for (int k = 0; k < PL; k++) for (int d = 0; d < 2; d++) { int nk = dl[k][d];
            tr[p * PL + k][d] = nk == PL ? (p + 1 >= NOCC ? -1 : (p + 1) * PL) : p * PL + nk; }
        snprintf(pname, sizeof pname, "%s NOCC %d", PAT, NOCC); }

    if (argc > 7 && !strcmp(argv[4], "GEN")) {
        FILE *gf = fopen(argv[5], "r"); if (!gf) { perror("gen"); return 1; } static char line[1 << 22]; if (!fgets(line, sizeof line, gf)) return 1; fclose(gf);
        ll T = atoll(argv[6]), N = atoll(argv[7]); const char *gm = getenv("GMODE") ? getenv("GMODE") : "ADV"; srand(getenv("SEED") ? atoi(getenv("SEED")) : 7);
        ll rt, eV; int Wv, lv; char hx[24]; int off; if (sscanf(line, "R %lld %lld %d %d %23s %n", &rt, &eV, &Wv, &lv, hx, &off) < 5) { printf("bad R line\n"); return 1; }
        char *h = line + off; int nh = (int)strlen(h); while (nh && (h[nh - 1] == '\n' || h[nh - 1] == ' ')) nh--; ll lead = (ll)nh * 4 - eV;
        ull ph62 = strtoull(hx, 0, 16); int c0 = idx(Wv, lv, (ll)(ph62 >> (62 - G))); if (c0 < 0) { printf("cell not in set\n"); return 1; }
        char *cur = calloc(nK, 1), *nxt = calloc(nK, 1); ll *lst = malloc(sizeof(ll) * nK), *lst2 = malloc(sizeof(ll) * nK); ll nl = 0; int nw2;
        for (int q = 0; q < npred[c0]; q++) { int m = pred[c0][q]; if (!feas(M[m].src, M[m].s, Ar[m])) continue; ll t = getst(M[m].src, M[m].s, Ar[m], &nw2); if (!cur[t]) { cur[t] = 1; lst[nl++] = t; } }
        for (ll bi = lead; bi < lead + T && nl; bi++) { int hd = h[bi / 4]; hd = hd <= '9' ? hd - '0' : hd - 'a' + 10; int d = (hd >> (3 - bi % 4)) & 1; ll nl2 = 0;
            for (ll q = 0; q < nl; q++) { ll s2 = lst[q]; cur[s2] = 0; for (ll e = eoff[d][s2]; e < eoff[d][s2 + 1]; e++) { ll t = edst[d][e]; if (alive[t] && !nxt[t]) { nxt[t] = 1; lst2[nl2++] = t; } } }
            { char *tc = cur; cur = nxt; nxt = tc; ll *tl = lst; lst = lst2; lst2 = tl; nl = nl2; } }
        if (!nl) { printf("top %lld digits not accepted\n", T); return 1; }
        /* best[(s,q)] = longest pattern-avoiding future, over all nodes (memo DFS; a cycle aborts) */
        ll NN2 = nK * NQ; int *bst = malloc(sizeof(int) * NN2); char *cl = calloc(NN2, 1); ll *sk = malloc(sizeof(ll) * NN2), *ik = malloc(sizeof(ll) * NN2);
        #define NX2(v, d, t) (tr[(v) % NQ][d] < 0 ? -1 : (t) * NQ + tr[(v) % NQ][d])
        for (ll r0 = 0; r0 < NN2; r0++) { if (!alive[r0 / NQ] || cl[r0]) continue; ll sp2 = 0; cl[r0] = 1; bst[r0] = 0; sk[sp2] = r0; ik[sp2] = 0; sp2++;
            while (sp2) { ll v = sk[sp2 - 1], s2 = v / NQ; ll n0 = eoff[0][s2 + 1] - eoff[0][s2], n1 = eoff[1][s2 + 1] - eoff[1][s2], i = ik[sp2 - 1];
                if (i < n0 + n1) { ik[sp2 - 1]++; int dd = i < n0 ? 0 : 1; ll t = dd ? edst[1][eoff[1][s2] + i - n0] : edst[0][eoff[0][s2] + i]; if (!alive[t]) continue; ll w = NX2(v, dd, t); if (w < 0) continue;
                    if (cl[w] == 1) { printf("cycle: pattern unbounded, GEN ADV needs a bounded pattern\n"); return 1; }
                    if (cl[w] == 0) { cl[w] = 1; bst[w] = 0; sk[sp2] = w; ik[sp2] = 0; sp2++; } else if (bst[w] + 1 > bst[v]) bst[v] = bst[w] + 1; }
                else { cl[v] = 2; sp2--; if (sp2) { ll u = sk[sp2 - 1]; if (bst[v] + 1 > bst[u]) bst[u] = bst[v] + 1; } } } }
        ll v = -1; int bb = -1; for (ll q = 0; q < nl; q++) { ll w = lst[q] * NQ; if (bst[w] > bb || (bst[w] == bb && rand() % 2)) { bb = bst[w]; v = w; } }
        if (!strcmp(gm, "OPT")) {   /* exact: minimum number of pattern completions, chunk by chunk (CH digits, backward DP over the product graph) */
            ll CH = getenv("CH") ? atoll(getenv("CH")) : 1500; int *cost = malloc(sizeof(int) * NN2), *cst2 = malloc(sizeof(int) * NN2); ll k = 0, npat = 0, gap = 0, maxgap = 0;
            unsigned char *ch = malloc((size_t)CH * NN2); char *out = malloc(N + 1);
            while (k < N) { ll L = N - k < CH ? N - k : CH;
                for (ll w = 0; w < NN2; w++) cost[w] = 0;
                for (ll l = L - 1; l >= 0; l--) { for (ll w = 0; w < NN2; w++) { cst2[w] = 1 << 29; ll s2 = w / NQ; if (!alive[s2]) continue; int ei = 0;
                        for (int d = 0; d < 2; d++) for (ll e = eoff[d][s2]; e < eoff[d][s2 + 1]; e++, ei++) { ll t = edst[d][e]; if (!alive[t]) continue; ll x = NX2(w, d, t); int c1 = x < 0 ? 1 + cost[t * NQ] : cost[x];
                            if (c1 < cst2[w] || (c1 == cst2[w] && rand() % 2)) { cst2[w] = c1; ch[(size_t)l * NN2 + w] = (unsigned char)ei; } } }
                    int *tp = cost; cost = cst2; cst2 = tp; }
                for (ll l = 0; l < L; l++) { ll s2 = v / NQ; int ei = ch[(size_t)l * NN2 + v], j = 0; int dd = -1; ll t = -1;
                    for (int d = 0; d < 2 && dd < 0; d++) for (ll e = eoff[d][s2]; e < eoff[d][s2 + 1]; e++, j++) if (j == ei) { dd = d; t = edst[d][e]; break; }
                    ll x = NX2(v, dd, t); if (x < 0) { npat++; if (gap > maxgap) maxgap = gap; gap = 0; v = t * NQ; } else { gap++; v = x; } out[k + l] = '0' + dd; }
                k += L; }
            out[N] = 0; printf("GEN %s\n", out); printf("GENSTAT mode OPT(CH=%lld) pattern %s digits %lld completions %lld max gap %lld\n", CH, pname, N, npat, maxgap); return 0; }
        int rndm = !strcmp(gm, "RND"); ll npat = 0, maxgap = 0, gap = 0; char *out = malloc(N + 1);
        ll cand[4096]; int cd[4096];
        for (ll k = 0; k < N; k++) { ll s2 = v / NQ; int nc = 0, bmax = -1;
            for (int d = 0; d < 2; d++) for (ll e = eoff[d][s2]; e < eoff[d][s2 + 1] && nc < 4096; e++) { ll t = edst[d][e]; if (!alive[t]) continue; ll w = NX2(v, d, t);
                int val2 = rndm ? 0 : (w < 0 ? -1 : bst[w]); if (val2 > bmax) { bmax = val2; nc = 0; } if (val2 == bmax) { cand[nc] = w < 0 ? t * NQ : w; cd[nc] = d; nc++; } }
            if (!nc) { printf("dead end\n"); return 1; }
            int pick = rand() % nc; ll w = cand[pick]; int d = cd[pick]; ll wt = NX2(v, d, w / NQ); if (wt < 0) { npat++; if (gap > maxgap) maxgap = gap; gap = 0; } else gap++;
            out[k] = '0' + d; v = w; }
        out[N] = 0; printf("GEN %s\n", out); printf("GENSTAT mode %s pattern %s digits %lld completions %lld max gap %lld start best %d\n", gm, pname, N, npat, maxgap, bb); return 0; }
    if (getenv("ALG") && !strcmp(getenv("ALG"), "BFS")) {   /* second search: forward frontier from every (core state, DFA start) */
        ll NB = nK * NQ; char *fr = calloc(NB, 1), *nf = calloc(NB, 1); ll nfr = 0, step = 0;
        for (ll s0 = 0; s0 < nK; s0++) if (alive[s0]) { fr[s0 * NQ] = 1; nfr++; }
        while (nfr && step <= NB) { memset(nf, 0, NB); nfr = 0;
            for (ll v = 0; v < NB; v++) if (fr[v]) { ll s = v / NQ; for (int d = 0; d < 2; d++) { int q2 = tr[v % NQ][d]; if (q2 < 0) continue;
                for (ll e = eoff[d][s]; e < eoff[d][s + 1]; e++) { ll t = edst[d][e]; if (!alive[t]) continue; ll w = t * NQ + q2; if (!nf[w]) { nf[w] = 1; nfr++; } } } }
            char *tmp = fr; fr = nf; nf = tmp; if (nfr) step++; }
        if (nfr) printf("BFS PATTERN %s: frontier never empties (unbounded)\n", pname);
        else printf("BFS PATTERN %s: longest avoiding factor %lld digits\n", pname, step);
        return 0; }
    ll NN = nK * NQ; int *best = malloc(sizeof(int) * NN); char *col = calloc(NN, 1); char *dig = calloc(NN, 1);
    ll *stk = malloc(sizeof(ll) * NN), *it = malloc(sizeof(ll) * NN); ll sp = 0; ll ncyc = 0, cycnode = -1; int cycd = -1;
    #define NXT(v, d, t) (tr[(v) % NQ][d] < 0 ? -1 : (t) * NQ + tr[(v) % NQ][d])
    for (ll s0 = 0; s0 < nK && !ncyc; s0++) { ll root = s0 * NQ; if (!alive[s0] || col[root]) continue;
        sp = 0; stk[sp] = root; it[sp] = 0; col[root] = 1; best[root] = 0; sp++;
        while (sp) { ll v = stk[sp - 1]; ll s = v / NQ; ll n0 = eoff[0][s + 1] - eoff[0][s], n1 = eoff[1][s + 1] - eoff[1][s]; ll i = it[sp - 1];
            if (i < n0 + n1) { it[sp - 1]++; int dd = i < n0 ? 0 : 1; ll t = dd ? edst[1][eoff[1][s] + i - n0] : edst[0][eoff[0][s] + i];
                if (!alive[t]) continue; ll w = NXT(v, dd, t); if (w < 0) continue;
                if (col[w] == 1) { ncyc++; cycnode = w; cycd = dd; break; }
                if (col[w] == 0) { col[w] = 1; best[w] = 0; dig[w] = (char)dd; stk[sp] = w; it[sp] = 0; sp++; }
                else if (best[w] + 1 > best[v]) best[v] = best[w] + 1; }
            else { col[v] = 2; sp--; if (sp) { ll u = stk[sp - 1]; if (best[v] + 1 > best[u]) best[u] = best[v] + 1; } } } }
    if (ncyc) { ll q0 = 0; while (q0 < sp && stk[q0] != cycnode) q0++;
        printf("PATTERN %s: CYCLE (unbounded avoiding factors); cycle length %lld, digits top-down: ", pname, sp - q0);
        for (ll q = q0 + 1; q < sp; q++) printf("%d", dig[stk[q]]); printf("%d\n", cycd);
        printf("cycle state c=%d W%d lam%d g=%d\n", K[cycnode / NQ].c, S[K[cycnode / NQ].c].W, S[K[cycnode / NQ].c].lam, K[cycnode / NQ].g); return 1; }
    int mx = 0; ll arg = -1; for (ll s0 = 0; s0 < nK; s0++) { ll v = s0 * NQ; if (alive[s0] && col[v] == 2 && best[v] > mx) { mx = best[v]; arg = v; } }
    printf("PATTERN %s: longest factor of the fossil language avoiding it: %d digits\n", pname, mx);
    if (getenv("WIT") && arg >= 0) { ll v = arg; printf("witness (state c=%d W%d lam%d g=%d), digits top-down: ", K[v / NQ].c, S[K[v / NQ].c].W, S[K[v / NQ].c].lam, K[v / NQ].g);
        while (best[v] > 0) { ll s = v / NQ, nx = -1; int dg2 = -1;
            for (int d = 0; d < 2 && nx < 0; d++) for (ll e = eoff[d][s]; e < eoff[d][s + 1]; e++) { ll t = edst[d][e]; if (!alive[t]) continue; ll w = NXT(v, d, t); if (w >= 0 && col[w] == 2 && best[w] == best[v] - 1) { nx = w; dg2 = d; break; } }
            if (nx < 0) break; printf("%d", dg2); v = nx; }
        printf("\n"); }
    return 0;
}
