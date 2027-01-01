/* agGA_check.c (agent GA, 2027-01-01): agFY_check.c with the cell-dependent error of AGGA §3:
 *   for a cell, T = min over g in [1 - phi_hi - tau, 1 - phi_lo + tau] (tau = 2^-Z) of the deepest t in 0..42 with
 *   fraction bits t+1..t+3 of g = 0 1 1, computed here by a DFS over the binary tree of g-prefixes (not by enumerating
 *   45-bit integers as agGA_auto does); eps(K=0) = 2^(-Z+C2), eps(K>=1/D'1) = 2^(Lambda - T + C1) + 2^(-Z+C2).
 * It also prints min T over the set and the (M#) margin bound min over cells of T + 1 - Lambda (AGGA §3.3).
 * usage: agGA_check G Z C1 C2 SETFILE STARTFILE
 * Original header:
 * agFY_check.c (agent FY, 2027-01-01): independent checker of the closed cell set written by agFY_auto (AGFY §4).
 *
 * Written separately from agFY_auto.c, from the transfer law FY-1 and the segment rules (FL-1 / FO-1 / FO-2) as stated
 * in AGFY §2.  Differences in method:
 *   - exact rational arithmetic: every value is an integer numerator over the fixed denominator 3 * 2^Q (Q = 100), so
 *     2/3, 1/6, 3/4 and all dyadic quantities are exact; only the final cell index is a floor (sound: a point on a cell
 *     edge lies in the closed cell);
 *   - no splitting of intervals at thresholds: the image of an interval is computed by bisection until both end points
 *     follow the same sequence of root-call events (clean / EXT2 / EXT3 / absorb / birth); since every event map is
 *     increasing and affine and every decision is a threshold on an increasing function, all points in between follow
 *     the same sequence, and the image is the interval between the images of the end points.
 * It checks: (1) every image cell of every state and every branch (CUT K=0, CUT K>=1 / D'1) is in the set; (2) no image
 * leaves the domain (EXT+RA in one call, V' overflow in the birth call, a blank W' with V' >= 1/2, val >= threshold at a
 * call start, a birth from W = 11, |Lambda| too large); (3) the start cells are in the set; (4) max phi; (5) the (R0)
 * pattern: for every cell, every g in [1 - phi_hi - tau, 1 - phi_lo + tau] has two adjacent 1 bits among its first KB
 * binary fraction digits (tau = 2^-TAU).
 * usage: agFY_check G EPSB SETFILE STARTFILE TAU KB
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 Z;
typedef long long ll;
#define Q 100
static Z DEN;                 /* 3 * 2^Q */
static int G, EPSB, ZZ, C1, C2;
/* W codes as in the set file: 0 blank 1 one 2 11 3 Eb 4 AEb 5 Ea 6 AEa */
static Z P2(int k) { return (Z)3 << (Q + k); }          /* 2^k as a numerator, k >= -Q */

/* ---- the set ---- */
typedef struct { int W, lam; ll k; } st;
static st *S; static ll nS;
static int cmpst(const void *a, const void *b) { const st *x = a, *y = b;
    if (x->W != y->W) return x->W - y->W; if (x->lam != y->lam) return x->lam - y->lam; return x->k < y->k ? -1 : x->k > y->k; }
static int inset(int W, int lam, ll k) { st key = { W, lam, k }; return bsearch(&key, S, nS, sizeof(st), cmpst) != 0; }

/* ---- one segment from a root return to the next birth; returns 0 ok, or a failure code; path written to buf ---- */
enum { F_OK, F_TH, F_EXTRA, F_LAM, F_W11, F_LONG };
static const char *FN[] = { "ok", "val>=threshold", "EXT+RA", "Lambda range", "birth from W=11", "too many calls" };
static int segment(int W, int lam, Z v, char *buf, int *len, int *Wb, int *lb, Z *vb) {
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
            int top = g >= 3 * P2(-2) ? 3 : 2;              /* FO-1: top digit 2 or 3 becomes the E_a pseudo-digit */
            v = 4 * g - top * P2(0); W = top == 2 ? 5 : 6; lam += 3; buf[n++] = top == 2 ? 'x' : 'y'; continue;
        }
        if (g < P2(0)) { v = g; lam++; buf[n++] = 'c'; continue; }
        if ((W == 2 || W == 3 || W == 5) && g < P2(1)) {   /* FO-2: absorption */
            v = g - P2(0); W = W == 2 ? 1 : W == 3 ? 4 : 6; lam++; buf[n++] = 'a'; continue;
        }
        if (W == 2) return F_W11;
        buf[n++] = 'b'; *len = n; *Wb = W; *lb = lam; *vb = v; return F_OK;
    }
}
/* cell index of phi = (cap - v) / 2^lam, floor */
static ll cellof(int W, int lam, Z v) {
    Z cap = (W == 2 || W == 3 || W == 5) ? P2(1) : P2(0);
    Z num = cap - v; if (num < 0) { fprintf(stderr, "negative phi\n"); exit(2); }
    int sh = Q + lam - G; if (sh < 1) { fprintf(stderr, "shift\n"); exit(2); }
    Z den = (Z)3 << sh; ll k = (ll)(num / den); ll km = ((ll)1 << G) - 1; if (k > km) k = km; /* phi = 1 lies in the last cell */
    return k;
}
static ll nfail, nimg, nbis; static double phimax;
static int curW, curlam; static ll curk; static int curbr;
static void report(const char *what) { if (nfail < 20) printf("FAIL %s from state W=%d lam=%d k=%lld br=%d\n", what, curW, curlam, curk, curbr); nfail++; }
static void image(int W, int lam, Z lo, Z hi, int depth) {
    char b1[1000], b2[1000]; int n1 = 0, n2 = 0, W1, W2, l1, l2; Z v1, v2;
    int r1 = segment(W, lam, lo, b1, &n1, &W1, &l1, &v1), r2 = segment(W, lam, hi, b2, &n2, &W2, &l2, &v2);
    if (r1) { report(FN[r1]); return; }
    if (r2) { report(FN[r2]); return; }
    if (n1 == n2 && !memcmp(b1, b2, n1) && W1 == W2 && l1 == l2) {
        ll ka = cellof(W1, l1, v2), kb = cellof(W1, l1, v1);       /* phi decreasing in v */
        for (ll k = ka; k <= kb; k++) { nimg++; if (!inset(W1, l1, k)) { report("image cell not in the set"); return; } }
        return;
    }
    if (depth > 90) { report("bisection depth"); return; }
    nbis++;
    Z mid = lo + (hi - lo) / 2;
    image(W, lam, lo, mid, depth + 1); image(W, lam, mid, hi, depth + 1);
}
/* the transfer law FY-1 (AGFY §2): W_rule, W', Lambda' - Lambda, v_init */
static void law(int W, int K0, int *W2, int *d, Z *vi) {
    int wr = (W == 3 || W == 4) ? 2 : (W == 5 || W == 6) ? 1 : 0;       /* 0 blank, 1 "1011", 2 "11" */
    if (K0) { *W2 = wr == 0 ? 1 : wr == 1 ? 3 : 0; *d = wr == 2 ? -7 : -5; *vi = wr == 2 ? P2(-1) / 3 * 1 : 2 * P2(0) / 3; }
    else    { *W2 = wr == 0 ? 0 : wr == 1 ? 1 : 2; *d = wr == 1 ? -10 : -8; *vi = wr == 1 ? 3 * P2(-2) : 0; }
}

/* (R0) pattern: does every g in [lo, hi] (units 2^-60) have "11" among its first KB fraction bits? returns 0 if yes,
   else the length of a prefix without 11 that meets the interval (KB) */
static int KB;
static int nopat(ll a, int t, Z lo, Z hi, int last) {
    Z s = (Z)1 << (60 - t), plo = (Z)a * s, phi = plo + s;
    if (phi < lo || plo > hi) return 0;
    if (t == KB) return 1;
    if (nopat(2 * a, t + 1, lo, hi, 0)) return 1;
    if (!last && nopat(2 * a + 1, t + 1, lo, hi, 1)) return 1;
    return 0;
}

/* bits[1..45] of the current prefix; deepest t (0..42) with bits t+1,t+2,t+3 = 0,1,1 */
static int bitsv[64];
static int deepest(void) { for (int t = 42; t >= 0; t--) if (!bitsv[t + 1] && bitsv[t + 2] && bitsv[t + 3]) return t; return -1; }
static int Tdfs(ll a, int t, Z lo, Z hi) {           /* prefix a of length t (fraction bits 1..t) */
    Z s = (Z)1 << (60 - t), plo = (Z)a * s, phi = plo + s;
    if (phi <= lo || plo > hi) return 1000;             /* the closed interval [plo, phi) misses [lo, hi] */
    if (t == 45) return deepest();
    int m = 1000;
    for (int bit = 0; bit < 2; bit++) { bitsv[t + 1] = bit; int r = Tdfs(2 * a + bit, t + 1, lo, hi); if (r < m) m = r; if (m < 0) return m; }
    return m;
}
int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage: agGA_check G Z C1 C2 SETFILE STARTFILE\n"); return 1; }
    G = atoi(argv[1]); ZZ = atoi(argv[2]); C1 = atoi(argv[3]); C2 = atoi(argv[4]); EPSB = ZZ; int TAU = ZZ; KB = 44;
    argv[3] = argv[5]; argv[4] = argv[6];
    DEN = (Z)3 << Q;
    FILE *f = fopen(argv[3], "r"); if (!f) { perror("set"); return 1; }
    ll cap = 1 << 20; S = malloc(sizeof(st) * cap); int W, lam; ll k;
    while (fscanf(f, "%d %d %lld", &W, &lam, &k) == 3) { if (nS >= cap) { cap *= 2; S = realloc(S, sizeof(st) * cap); } S[nS].W = W; S[nS].lam = lam; S[nS].k = k; nS++; }
    fclose(f); qsort(S, nS, sizeof(st), cmpst);
    printf("set: %lld states (G=%d)\n", nS, G);
    /* (3) start cells */
    f = fopen(argv[4], "r"); if (!f) { perror("start"); return 1; }
    unsigned long long ph; int ns = 0, nsin = 0;
    while (fscanf(f, "%d %d %llx", &W, &lam, &ph) == 3) { ns++; ll kk = (ll)(ph >> (62 - G)); if (inset(W, lam, kk)) nsin++; else printf("FAIL start state not in the set: %d %d %llx\n", W, lam, ph); }
    fclose(f); printf("start states in the set: %d / %d\n", nsin, ns);
    if (nsin != ns) nfail++;
    /* (1)(2) closure */
    int minT = 1000; double minM = 1e9;
    for (ll i = 0; i < nS; i++) {
        Z one = (Z)1 << 60, cw = (Z)1 << (60 - G), tau = (Z)1 << (60 - ZZ);
        Z glo = one - (Z)(S[i].k + 1) * cw - tau, ghi = one - (Z)S[i].k * cw + tau;
        int T = Tdfs(0, 0, glo, ghi); if (T < minT) minT = T;
        if (T < 0) { curW = S[i].W; curlam = S[i].lam; curk = S[i].k; curbr = -1; report("no 011 pattern in the window"); continue; }
        if (T + 1 - S[i].lam < minM) minM = T + 1 - S[i].lam;
        Z e0 = P2(-ZZ + C2), e1 = P2(S[i].lam - T + C1) + P2(-ZZ + C2);
        curW = S[i].W; curlam = S[i].lam; curk = S[i].k;
        double hi = (double)(S[i].k + 1) / (double)((ll)1 << G); if (hi > phimax) phimax = hi;
        for (int br = 0; br < 2; br++) {
            curbr = br; int W2, d; Z vi; law(S[i].W, br == 0, &W2, &d, &vi);
            int l2 = S[i].lam + d;
            /* v' = v_init + (1 - phi) 2^(l2-1) +- eps, phi in [k, k+1] / 2^G */
            Z eps = br == 0 ? e0 : e1;
            Z a = vi + (Z)3 * (((Z)1 << G) - (S[i].k + 1)) * ((Z)1 << (Q - G + l2 - 1)) - eps;
            Z b = vi + (Z)3 * (((Z)1 << G) - S[i].k) * ((Z)1 << (Q - G + l2 - 1)) + eps;
            if (a < 0) a = 0;
            if (b >= P2(0)) { report("V' overflows in the birth call"); continue; }
            if (W2 == 0 && b >= P2(-1)) { report("blank W' with V' >= 1/2 (E_a top after a birth)"); continue; }
            image(W2, l2, a, b, 0);
        }
    }
    printf("closure: %s (failures %lld), image cells checked %lld, bisections %lld\n", nfail ? "FAIL" : "OK", nfail, nimg, nbis);
    printf("max phi (upper cell edge) = %.9f; 1 - max phi = %.9f\n", phimax, 1 - phimax);
    printf("min T over the set = %d; min over cells of T + 1 - Lambda = %.0f\n", minT, minM);
    /* (5) the (R0) top-bit pattern */
    int bad = 0, fW = -1, fl = 0; ll fk0 = 0, fk1 = 0;
    for (ll i = 0; i < nS; i++) {
        Z one = (Z)1 << 60, cw = (Z)1 << (60 - G), tau = (Z)1 << (60 - TAU);
        Z lo = one - (Z)(S[i].k + 1) * cw - tau, hi = one - (Z)S[i].k * cw + tau;
        if (nopat(0, 0, lo, hi, 0)) {   /* print maximal runs of consecutive failing cells (the set is sorted) */
            if (!bad || S[i].W != fW || S[i].lam != fl || S[i].k > fk1 + 64) {
                if (bad) printf("R0-pattern FAIL W=%d lam=%d phi in [%.7f, %.7f]\n", fW, fl, (double)fk0 / ((ll)1 << G), (double)(fk1 + 1) / ((ll)1 << G));
                fW = S[i].W; fl = S[i].lam; fk0 = S[i].k; }
            fk1 = S[i].k; bad++; }
    }
    if (bad) printf("R0-pattern FAIL W=%d lam=%d phi in [%.7f, %.7f]\n", fW, fl, (double)fk0 / ((ll)1 << G), (double)(fk1 + 1) / ((ll)1 << G));
    printf("R0 pattern (11 among the first %d fraction bits of 1 - phi, tau = 2^-%d): %s (%d cells fail)\n", KB, TAU, bad ? "FAIL" : "OK", bad);
    return nfail || bad;
}
