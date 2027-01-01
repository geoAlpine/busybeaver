/* agGA_fossil.c (agent GA, 2027-01-01): the fossil check of AGGA §4.
 * For every cell of a closed set (agFY_auto format, G = 40): enumerate the 45-bit prefixes a of g = 1 - phi over the
 * cell, and for every added period-2 pattern p in {0000.., 0101.., 1010.., 1111..} and carry-in c in {0, 1} form the
 * 45-bit string a + p + c (overflow dropped); list the positions q in 1..44 with bits q, q+1 = 1 ("11").
 * Per cell: minD = worst (largest) shallowest '11', maxD = worst (smallest) deepest '11', inner = largest distance
 * between consecutive '11' positions, or EMPTY if some variant has no '11' at all.
 * It also runs every cell's two branches to the next birth (segment() copied verbatim from agFY_check.c) and reports
 * the largest number of non-birth root calls in a segment, s_max - 1, where s = 1 + that number is the depth shift of
 * the old window in the new val (AGGA §4.2).
 * usage: agGA_fossil SETFILE
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
#define GG 40
typedef __int128 Z;
typedef long long ll;
#define Q 100
static Z DEN;                 /* 3 * 2^Q */
static int G = GG, EPSB;
/* W codes as in the set file: 0 blank 1 one 2 11 3 Eb 4 AEb 5 Ea 6 AEa */
static Z P2(int k) { return (Z)3 << (Q + k); }          /* 2^k as a numerator, k >= -Q */

/* ---- the set (copied from agFY_check.c) ---- */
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

static int calls_max;
static void law(int W, int K0, int *W2, int *d, Z *vi) {   /* copied from agFY_check.c */
    int wr = (W == 3 || W == 4) ? 2 : (W == 5 || W == 6) ? 1 : 0;
    if (K0) { *W2 = wr == 0 ? 1 : wr == 1 ? 3 : 0; *d = wr == 2 ? -7 : -5; *vi = wr == 2 ? P2(-1) / 3 * 1 : 2 * P2(0) / 3; }
    else    { *W2 = wr == 0 ? 0 : wr == 1 ? 1 : 2; *d = wr == 1 ? -10 : -8; *vi = wr == 1 ? 3 * P2(-2) : 0; }
}
static void segmax(int W, int lam, Z lo, Z hi, int depth) {
    char b1[1000], b2[1000]; int n1 = 0, n2 = 0, W1, W2, l1, l2; Z v1, v2;
    int r1 = segment(W, lam, lo, b1, &n1, &W1, &l1, &v1), r2 = segment(W, lam, hi, b2, &n2, &W2, &l2, &v2);
    if (r1 || r2) { printf("segment failure\n"); exit(2); }
    if (n1 - 1 > calls_max) calls_max = n1 - 1; if (n2 - 1 > calls_max) calls_max = n2 - 1;
    if ((n1 == n2 && !memcmp(b1, b2, n1)) || depth > 60) return;
    Z mid = lo + (hi - lo) / 2; segmax(W, lam, lo, mid, depth + 1); segmax(W, lam, mid, hi, depth + 1);
}
int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: agGA_fossil SETFILE\n"); return 1; }
    FILE *f = fopen(argv[1], "r"); if (!f) { perror("set"); return 1; }
    ll cap = 1 << 16; S = malloc(sizeof(st) * cap); int W, lam; ll k;
    while (fscanf(f, "%d %d %lld", &W, &lam, &k) == 3) { if (nS >= cap) { cap *= 2; S = realloc(S, sizeof(st) * cap); } S[nS].W = W; S[nS].lam = lam; S[nS].k = k; nS++; }
    fclose(f);
    const unsigned long long M45 = (1ULL << 45) - 1;
    unsigned long long pat[4] = { 0, 0x0AAAAAAAAAAAULL & M45, 0x155555555555ULL & M45, M45 };
    int gminD = 0, gmaxD = 1000, ginner = 0, nempty = 0;
    for (ll i = 0; i < nS; i++) {
        /* g in [1 - (k+1)/2^G, 1 - k/2^G]: 45-bit prefixes a0..a1 (closed interval, cell edges included) */
        unsigned long long a0 = (((1ULL << G) - (unsigned long long)S[i].k - 1) << (45 - G)), a1 = (((1ULL << G) - (unsigned long long)S[i].k) << (45 - G));
        if (a1 > M45) a1 = M45;
        int minD = 0, maxD = 1000, inner = 0, empty = 0;
        for (unsigned long long a = a0; a <= a1; a++) for (int p = 0; p < 4; p++) for (int c = 0; c < 2; c++) {
            unsigned long long x = (a + pat[p] + (unsigned long long)c) & M45;
            int sh = -1, de = -1, last = 0, in = 0;     /* fraction bit q (1..45) = bit 45-q of x */
            for (int q = 1; q <= 44; q++) if (((x >> (45 - q)) & 1) && ((x >> (44 - q)) & 1)) { if (sh < 0) sh = q; if (q - last > in) in = q - last; last = q; de = q; }
            if (sh < 0) { empty = 1; continue; }
            if (sh > minD) minD = sh; if (de < maxD) maxD = de; if (in > inner) inner = in;
        }
        if (getenv("SHOWD") && maxD < atoi(getenv("SHOWD"))) printf("lowdeep W=%d lam=%d k=%lld phi=%.9f deepest=%d shallowest=%d\n", S[i].W, S[i].lam, S[i].k, (double)S[i].k / (double)(1ULL << G), maxD, minD);
        if (empty) { nempty++; if (nempty <= 10) printf("EMPTY cell W=%d lam=%d k=%lld\n", S[i].W, S[i].lam, S[i].k); continue; }
        if (minD > gminD) gminD = minD; if (maxD < gmaxD) gmaxD = maxD; if (inner > ginner) ginner = inner;
        for (int br = 0; br < 2; br++) {
            int W2, d; Z vi; law(S[i].W, br == 0, &W2, &d, &vi); int l2 = S[i].lam + d;
            Z A = vi + (Z)3 * (((Z)1 << G) - (S[i].k + 1)) * ((Z)1 << (Q - G + l2 - 1)), B = vi + (Z)3 * (((Z)1 << G) - S[i].k) * ((Z)1 << (Q - G + l2 - 1));
            segmax(W2, l2, A, B, 0);
        }
    }
    printf("cells %lld, EMPTY %d; over the others: worst shallowest '11' = %d, worst deepest '11' = %d, largest inner gap = %d\n", nS, nempty, gminD, gmaxD, ginner);
    printf("largest number of non-birth calls in a segment = %d, so s_max = %d\n", calls_max, calls_max + 1);
    printf("chain gap bound Zc = max(inner, s_max + worst shallowest - worst deepest) = %d\n",
           ginner > calls_max + 1 + gminD - gmaxD ? ginner : calls_max + 1 + gminD - gmaxD);
    return nempty ? 1 : 0;
}
