/* agGA_auto.c (agent GA, 2027-01-01): agFY_auto.c with a CELL-DEPENDENT low-digit error (AGGA §3).
 * For a source cell, T(cell) = min over g in [1 - phi_hi - tau, 1 - phi_lo + tau] of the deepest t in 0..42 with
 * fraction bits t+1, t+2, t+3 of g equal to 0 1 1 (T = -1 if some g has none).  The K>=1 / D'1 branch then gets
 * eps1 = 2^(Lambda - T + C1) + 2^(-Z + C2), the K = 0 branch eps0 = 2^(-Z + C2); tau = 2^-Z (the Sigma of the climb).
 * usage: agGA_auto G Z C1 C2 SETFILE STARTFILE
 * Original header:
 * agFY_auto.c (agent FY, 2027-01-01): the top-digit automaton of F15's birth-to-birth map, AGFY §2-§3.
 *
 * State at a birth (an RA call): W (end-word class, one of one/11/Eb/AEb/Ea/AEa), Lambda = e_V - 2 nu (an integer),
 * phi = c / 2^(e_V) in (0, 1] (the clock phase, c = Cap - val).
 * One step (FY-1 / FY-2 of AGFY):
 *   branch br in {CUT K=0, CUT K>=1, D'1} (chosen by the low bits: free, all three are tried), Wrule from W;
 *   W' = Wafter(br), Lambda' = Lambda + delta(br, Wrule), v' = v_init(br, Wrule) + (1 - phi) 2^(Lambda' - 1) +- eps;
 *   then the next segment exactly as agFT_jump runs it (clean val += 2^e, EXT FO-1, absorption FO-2) up to the next
 *   birth, which gives (W'', Lambda'', phi'').  eps = 2^-EPSB is the low-digit input ("free carry-in").
 * phi is kept in cells of width 2^-G; every image is rounded outwards to whole cells.
 * Fixed point: P = 100 fraction bits in signed __int128; every rounding is outward.
 *
 * usage: agFY_auto G EPSB LAMLO LAMHI SETFILE [STARTFILE]
 *   STARTFILE: lines "W lam phi" (phi as hex of phi*2^62): start from these birth states instead (reachable set).
 *   the initial set = the one-step images of ALL (W, Lambda in [LAMLO, LAMHI], phi in (0, 1]) (whole interval, not cells);
 *   then the forward closure on cells.  SETFILE gets the closed set (one line per state: W Lambda k).
 * Leaks (a piece that leaves the domain of the maps) are counted and printed; a leak in the closure = no proof.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef __int128 X;
typedef long long ll;
#define P 100
static const X ONE = (X)1 << P;
static int G, EPSB, ZZ, C1, C2; static ll leak_not, minT = 1000; static double maxeps1;
enum { Wblank, Wone, W11, WEb, WAEb, WEa, WAEa };
static const char *WN[] = { "blank", "one", "11", "Eb", "AEb", "Ea", "AEa" };

static X shl(X a, int s) { return s >= 0 ? a * ((X)1 << s) : 0; }
static X shr_floor(X a, int s) { return a >> s; }                          /* arithmetic shift = floor */
static X shr_ceil(X a, int s) { return -((-a) >> s); }
static X mulpow_lo(X a, int k) { return k >= 0 ? shl(a, k) : shr_floor(a, -k); }   /* a * 2^k rounded down */
static X mulpow_hi(X a, int k) { return k >= 0 ? shl(a, k) : shr_ceil(a, -k); }
static X pw(int k) { return k >= -P ? (k >= 0 ? ONE << k : ONE >> (-k)) : 0; }   /* 2^k, exact for k >= -P */

static int wrule(int W) { return (W == WEb || W == WAEb) ? 2 : (W == WEa || W == WAEa) ? 1 : 0; }
static int wafter(int k0, int wr) { if (k0) return wr == 0 ? Wone : wr == 1 ? WEb : Wblank; return wr == 0 ? Wblank : wr == 1 ? Wone : W11; }
static int delta(int br, int wr) { return br == 0 ? -5 - 2 * (wr == 2) : -8 - 2 * (wr == 1); }
static void vinit(int br, int wr, X *lo, X *hi) {
    if (br == 0) { if (wr == 2) { *lo = ONE / 6; *hi = ONE / 6 + 1; } else { *lo = 2 * ONE / 3; *hi = 2 * ONE / 3 + 1; } }
    else { *lo = *hi = (wr == 1) ? 3 * (ONE / 4) : 0; }
}
static int capof(int W) { return (W == W11 || W == WEb || W == WEa) ? 2 : 1; }

/* ---------------- leaks and results ---------------- */
static ll leak_extra, leak_ovf, leak_exttop, leak_th, leak_lam, leak_phi;
typedef struct { int W, lam; X plo, phi; } ev;
#define MAXOUT 4096
static ev out[MAXOUT]; static int nout;

/* run one segment from a root return (W, lam, v in [lo, hi]) to its birth; pieces split exactly at thresholds */
static void segment(int W, int lam, X lo, X hi, int depth) {
    for (int guard = 0; guard < 400; guard++) {
        if (lam > 8 || lam < -P + 4) { leak_lam++; return; }
        X th = (W == Wblank) ? ONE / 2 : ONE;
        if (hi >= th) { if (lo >= th) { leak_th++; return; } segment(W, lam, th, hi, depth + 1); hi = th - 1; }  /* "val >= threshold" piece */
        X e = pw(lam);
        X glo = lo + e, ghi = hi + e;
        if (W == Wblank) {
            X T = ONE / 2;
            if (ghi < T) { lo = glo; hi = ghi; lam++; continue; }
            if (glo < T) { segment(W, lam, lo, T - e - 1, depth + 1); lo = T - e; continue; }
            /* EXT: g in [1/2, 1); g >= 1 is EXT + RA in one call (leak) */
            if (ghi >= ONE) { if (glo >= ONE) { leak_extra++; return; } segment(W, lam, ONE - e, hi, depth + 1); hi = ONE - e - 1; continue; }
            X Q3 = 3 * (ONE / 4);
            if (glo < Q3 && ghi >= Q3) { segment(W, lam, Q3 - e, hi, depth + 1); hi = Q3 - e - 1; continue; }
            int top = glo >= Q3 ? 3 : 2;
            lo = 4 * glo - top * ONE; hi = 4 * ghi - top * ONE; W = top == 2 ? WEa : WAEa; lam += 3; continue;
        }
        if (ghi < ONE) { lo = glo; hi = ghi; lam++; continue; }
        if (glo < ONE) { segment(W, lam, lo, ONE - e - 1, depth + 1); lo = ONE - e; continue; }
        if (W == W11 || W == WEb || W == WEa) {
            X T2 = 2 * ONE;
            if (ghi < T2) { lo = glo - ONE; hi = ghi - ONE; W = W == W11 ? Wone : W == WEb ? WAEb : WAEa; lam++; continue; }
            if (glo < T2) { segment(W, lam, lo, T2 - e - 1, depth + 1); lo = T2 - e; continue; }
        }
        /* birth in this call: phi = (Cap - v) / 2^lam */
        X cap = capof(W) * ONE;
        if (nout >= MAXOUT) { fprintf(stderr, "out overflow\n"); exit(2); }
        out[nout].W = W; out[nout].lam = lam;
        out[nout].plo = mulpow_lo(cap - hi, -lam); out[nout].phi = mulpow_hi(cap - lo, -lam); nout++;
        return;
    }
    fprintf(stderr, "segment guard\n"); exit(2);
}

/* one birth step from (W, lam, phi in [plo, phi]); results appended to out[] */
static void step(int W, int lam, X plo, X phi, int br, X eps) {
    int wr = wrule(W), W2 = wafter(br == 0, wr), lam2 = lam + delta(br, wr);
    X a, b; vinit(br, wr, &a, &b);
    X lo = a + mulpow_lo(ONE - phi, lam2 - 1), hi = b + mulpow_hi(ONE - plo, lam2 - 1);
    lo -= eps; hi += eps; if (lo < 0) lo = 0;
    if (hi >= ONE) { if (lo >= ONE) { leak_ovf++; return; } leak_ovf++; hi = ONE - 1; }          /* tail overflow (M#-type) */
    if (W2 == Wblank && hi >= ONE / 2) { leak_exttop++; if (lo >= ONE / 2) return; hi = ONE / 2 - 1; }  /* E_a top after a birth */
    segment(W2, lam2, lo, hi, 0);
}

/* T: min over g in [glo, ghi] (units 2^-P) of deep011(g); DFS over 45-bit prefixes */
static int d011(unsigned long long a) { /* a = first 45 fraction bits of g, bit 44 = fraction bit 1 */
    int best = -1; for (int t = 0; t <= 42; t++) { int b1 = (a >> (44 - t)) & 1, b2 = (a >> (43 - t)) & 1, b3 = (a >> (42 - t)) & 1; if (!b1 && b2 && b3) best = t; } return best; }
static int Tcell(X glo, X ghi) {
    if (glo < 0) glo = 0; if (ghi >= ONE) ghi = ONE - 1;
    unsigned long long a0 = (unsigned long long)(glo >> (P - 45)), a1 = (unsigned long long)(ghi >> (P - 45));
    if (a1 - a0 > (1ULL << 24)) return -2;
    int mn = 1000; for (unsigned long long a = a0; a <= a1; a++) { int d = d011(a); if (d < mn) mn = d; if (mn < 0) break; } return mn; }
/* ---------------- the cell set ---------------- */
typedef struct { int W, lam; ll k; } st;
static st *tab; static ll tcap, tn; static st *q; static ll qh, qt, qcap;
static unsigned long long hsh(int W, int lam, ll k) { unsigned long long h = (unsigned long long)k * 0x9E3779B97F4A7C15ULL ^ ((unsigned long long)(W * 131 + lam + 1000) << 40); h ^= h >> 29; return h * 0xBF58476D1CE4E5B9ULL; }
static int add(int W, int lam, ll k) {
    unsigned long long h = hsh(W, lam, k) & (tcap - 1);
    while (tab[h].W) { if (tab[h].W == W && tab[h].lam == lam && tab[h].k == k) return 0; h = (h + 1) & (tcap - 1); }
    tab[h].W = W; tab[h].lam = lam; tab[h].k = k; tn++;
    if (tn * 2 > tcap) { fprintf(stderr, "table full\n"); exit(2); }
    if (qt >= qcap) { qcap *= 2; q = realloc(q, sizeof(st) * qcap); }
    q[qt].W = W; q[qt].lam = lam; q[qt].k = k; qt++;
    return 1;
}
static ll ncellmax = 1 << 20;
static void addimg(const ev *o) {
    X lo = o->plo, hi = o->phi;
    if (hi > ONE) leak_phi++;               /* phi > 1 would break (IR); never expected */
    if (lo < 0) lo = 0;
    ll k0 = (ll)(lo >> (P - G)), k1 = (ll)(hi >> (P - G)); ll km = ((ll)1 << G) - 1;
    if (k0 > km) k0 = km; if (k1 > km) k1 = km;
    if (k1 - k0 > ncellmax) { fprintf(stderr, "image too wide (%lld cells) W=%s lam=%d\n", k1 - k0 + 1, WN[o->W], o->lam); exit(2); }
    for (ll k = k0; k <= k1; k++) add(o->W, o->lam, k);
}

int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage: agGA_auto G Z C1 C2 SETFILE STARTFILE\n"); return 1; }
    G = atoi(argv[1]); ZZ = atoi(argv[2]); C1 = atoi(argv[3]); C2 = atoi(argv[4]); int l0 = 0, l1 = 0; EPSB = ZZ;
    argv[5] = argv[5]; argv[6] = argv[6];
    tcap = 1 << 24; tab = calloc(tcap, sizeof(st)); qcap = 1 << 16; q = malloc(sizeof(st) * qcap);
    if (argc >= 7) {   /* start from given birth states: lines "W lam phi62hex" (phi = value / 2^62), e.g. the orbit's T lines */
        FILE *sf = fopen(argv[6], "r"); if (!sf) { perror("start"); return 1; }
        int W, lam; unsigned long long ph; int ns = 0;
        while (fscanf(sf, "%d %d %llx", &W, &lam, &ph) == 3) {
            ev o; o.W = W; o.lam = lam; o.plo = (X)ph << (P - 62); o.phi = ((X)ph + 1) << (P - 62); addimg(&o); ns++;
        }
        fclose(sf); printf("start: %d orbit states, %lld cells\n", ns, tn);
    } else
    /* initial set: one-step images of everything */
    for (int W = Wone; W <= WAEa; W++) for (int lam = l0; lam <= l1; lam++) for (int br = 0; br < 3; br++) {
        nout = 0; step(W, lam, 1, ONE, br, pw(-ZZ));
        for (int i = 0; i < nout; i++) addimg(&out[i]);
    }
    ll leaks0[6] = { leak_extra, leak_ovf, leak_exttop, leak_th, leak_lam, leak_phi };
    printf("initial images: %lld cells; leaks from the generous start (not part of the closure): extra %lld ovf %lld exttop %lld th %lld lam %lld phi %lld\n",
           tn, leaks0[0], leaks0[1], leaks0[2], leaks0[3], leaks0[4], leaks0[5]);
    leak_extra = leak_ovf = leak_exttop = leak_th = leak_lam = leak_phi = 0;
    while (qh < qt) {
        st s = q[qh++];
        X plo = (X)s.k << (P - G), phi = (X)(s.k + 1) << (P - G);
        X tau = pw(-ZZ); int T = Tcell(ONE - phi - tau, ONE - plo + tau);
        if (T < minT) minT = T;
        if (T < 0) { leak_not++; continue; }
        X e0 = pw(-ZZ + C2), e1 = pw(s.lam - T + C1) + pw(-ZZ + C2);
        { double d = (double)e1 / (double)ONE; if (d > maxeps1) maxeps1 = d; }
        for (int br = 0; br < 3; br++) { nout = 0; step(s.W, s.lam, plo, phi, br, br == 0 ? e0 : e1); for (int i = 0; i < nout; i++) addimg(&out[i]); }
    }
    printf("closure: %lld states; leaks inside the closure: extra %lld ovf %lld exttop %lld th %lld lam %lld phi>1 %lld no011 %lld\n",
           tn, leak_extra, leak_ovf, leak_exttop, leak_th, leak_lam, leak_phi, leak_not);
    printf("min T over the set = %lld; max eps1 = 2^%.2f\n", minT, maxeps1 > 0 ? __builtin_log2(maxeps1) : -999.0);
    /* summary: per (W, lam) the phi range, and the max phi */
    double mx = 0; int mW = 0, ml = 0;
    FILE *f = fopen(argv[5], "w");
    for (ll i = 0; i < qt; i++) {
        double hi = (double)(q[i].k + 1) / (double)((ll)1 << G);
        if (hi > mx) { mx = hi; mW = q[i].W; ml = q[i].lam; }
        if (f) fprintf(f, "%d %d %lld\n", q[i].W, q[i].lam, q[i].k);
    }
    if (f) fclose(f);
    printf("max phi (upper cell edge) = %.9f at W=%s lam=%d\n", mx, WN[mW], ml);
    /* clusters: sorted runs of consecutive cells per (W, lam) */
    for (int W = Wone; W <= WAEa; W++) for (int lam = -12; lam <= 8; lam++) {
        ll c = 0; ll kmin = -1, kmax = -1;
        for (ll i = 0; i < qt; i++) if (q[i].W == W && q[i].lam == lam) { c++; if (kmin < 0 || q[i].k < kmin) kmin = q[i].k; if (q[i].k > kmax) kmax = q[i].k; }
        if (c) printf("  W=%-4s lam=%3d cells %8lld  phi in [%.6f, %.6f]\n", WN[W], lam, c, (double)kmin / ((ll)1 << G), (double)(kmax + 1) / ((ll)1 << G));
    }
    return 0;
}
