/* agDQ_calc.c (agent DQ, 2026-12-31): the word calculus of AGDQ §2 for F15, checked against the plain TM.
 * The calculus (Lemmas DQ-B, DQ-C, DQ-D of AGDQ) evaluates a frame step Phi(n, Y) on the word Y alone, without L:
 *   Psi(1 W)          = 1 0 W
 *   Psi(0 1^p 0 V)    = 1^(p'-1) 0 V'      where (p', V') = Phi(p, V)        ("raw read" of p)
 *   Psi(0 0 ...)      = BAD (RA)
 *   Phi(2, X)         = (4, Psi(X))
 *   Phi_t(1, 1 W)     = (5+3t, W);   Phi_t(1, 0 1^r 0 V) = Phi_{t+1}(r, V)     (the I(r) merges into the base 1^(3+3t))
 *   (Phi = Phi_0; Phi_t(2, X) = (4+3t, Psi(X)); Phi_t(3m+1, 1 R) = (3m+4+3t, Psi(X_0)); the frame steps inside are Phi_0)
 *   Phi(3m+1, 1 R)    = (3m+4, Psi(X_0)),  m >= 1, where X_m' = R and for i = m..1:
 *                        X_i' -> apply Phi(2), Phi(4), ..., Phi(3i-5) (i-1 frame steps, each must return k+3, resp. 4 for k = 2)
 *                        -> X_{i-1}; then X_{i-1} = 1 X_{i-1}' (must start with 1) for i-1 >= 1; X_0 = X_1'.
 *   anything else (Phi(p, .) with p = 0 mod 3 or p = 2 mod 3, p >= 3; Phi(1 or 3m+1, 0 ...)) = BAD.
 * Word = stack of cells, top = first cell of the word; blank (0) below the bottom.
 * Usage:
 *   agDQ_calc rand SEED COUNT MAXN MAXLEN : random inputs (n in {2,4,7,..<=MAXN}, Y random runs), compare calculus vs TM
 *   agDQ_calc file F                      : inputs from lines "n r1 r2 r3 ..." (alternating run lengths, first is a 1-run)
 * For every input: run the plain TM from  0^inf [A] 0 0 | 0 1^n 0 Y 0^inf  until the next A0 event with blank L (the return of
 * the root frame, AGDF/AGDJ), and compare n' and the whole word Y' with the calculus.  Also records whether the TM run had an
 * RA/RB event (an A1 step) and whether the calculus reported BAD.                                                         */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
#define WMAX (1 << 24)
static uint8_t W[WMAX]; static ll Wn;           /* W[Wn-1] = first cell */
static int bad; static ll calls, rawreads[64];
static int top(ll d) { return d < Wn ? W[Wn - 1 - d] : 0; }
static void pop(void) { if (Wn > 0) Wn--; }
static void push(int b) { if (Wn >= WMAX) { printf("WOVF\n"); exit(2); } W[Wn++] = b; }
static ll Phi(ll n, ll t);
static void Psi(void) {
    if (bad) return;
    if (top(0) == 1) { pop(); push(0); push(1); return; }
    if (top(1) == 0) { bad = 1; return; }                     /* 0 0: RA */
    pop(); ll p = 0; while (top(0) == 1) { pop(); p++; } pop();  /* 0 1^p 0 */
    rawreads[p < 63 ? p : 63]++;
    ll p2 = Phi(p, 0); if (bad) return;
    push(0); for (ll i = 0; i < p2 - 1; i++) push(1);
}
static ll Phi(ll n, ll t) {   /* t = number of merges already in the base (base run 3+3t); t > 0 only after a raw read of p = 1 */
    if (bad) return -1;
    calls++;
    if (n == 2) { Psi(); return 4 + 3 * t; }
    if (n == 1) { if (top(0) == 1) { pop(); return 5 + 3 * t; }
                  if (top(1) == 0) { bad = 2; return -1; }
                  pop(); ll r = 0; while (top(0) == 1) { pop(); r++; } pop(); return Phi(r, t + 1); }   /* I(r) merges into the base */
    if (n % 3 != 1) { bad = 3; return -1; }
    ll m = (n - 1) / 3;
    if (top(0) != 1) { bad = 4; return -1; }
    pop();                                                     /* X_m' */
    for (ll i = m; i >= 1; i--) {
        ll k = 2;
        for (ll s = 0; s < i - 1; s++) { ll r = Phi(k, 0); if (bad) return -1; ll want = (k == 2) ? 4 : k + 3; if (r != want) { bad = 5; return -1; } k = want; }
        if (i - 1 >= 1) { if (top(0) != 1) { bad = 6; return -1; } pop(); }
    }
    Psi(); if (bad) return -1;
    return 3 * m + 4 + 3 * t;
}
/* plain TM */
static int wr[6][2], mv[6][2], nx[6][2];
static const char *M15 = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static uint8_t *tp; static ll TP;
/* returns 0 ok (n2, word in out), 1 halt, 2 step limit, 3 overflow; rare = number of A1 steps */
static int tm_eval(ll n, const ll *runs, int nr, ll maxsteps, ll *n2, uint8_t **out, ll *outn, ll *rare) {
    ll len = 3 + n + 1; for (int i = 0; i < nr; i++) len += runs[i];
    ll need = 2 * len + 1000000; if (need > TP) { TP = need; tp = realloc(tp, TP); }
    memset(tp, 0, TP); ll h = TP / 4; ll x = h + 2; /* marker h, h+1 */
    x++; for (ll i = 0; i < n; i++) tp[x++] = 1; x++;
    for (int i = 0; i < nr; i++) { for (ll c = 0; c < runs[i]; c++) tp[x++] = (i % 2 == 0); }
    ll lo = h; int q = 0; ll s = 0; *rare = 0;
    for (;;) {
        int r = tp[h];
        if (s > 0 && q == 0 && r == 0) { int blankL = 1; for (ll i = h - 1; i >= lo - 2 && i >= 0; i--) if (tp[i]) { blankL = 0; break; } if (blankL) break; }
        if (nx[q][r] < 0) return 1;
        if (q == 0 && r == 1) (*rare)++;
        tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; s++;
        if (h < lo) lo = h;
        if (h < 4 || h > TP - 4) return 3;
        if (s > maxsteps) return 2;
    }
    /* R from h+2: expect 0 1^n2 0 Y' */
    ll y = h + 2; if (tp[y] != 0 || tp[y + 1] != 1) { *n2 = -1; return 0; }
    y++; ll c = 0; while (tp[y]) { c++; y++; } *n2 = c; y++;
    ll e = TP - 1; while (e > y && !tp[e]) e--;
    *outn = e >= y ? e - y + 1 : 0; *out = tp + y; return 0;
}
static uint64_t rs = 88172645463325252ULL; static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static ll nin, nagree, ndis, nbad_tmrare, nbad_tmclean, nclean_tmrare, ntmfail;
static void one(ll n, ll *runs, int nr, int verbose) {
    /* calculus */
    Wn = 0; for (int i = nr - 1; i >= 0; i--) for (ll c = 0; c < runs[i]; c++) push(i % 2 == 0);
    bad = 0; ll n2c = Phi(n, 0);
    ll n2t, outn = 0, rare; uint8_t *out = 0; int st = tm_eval(n, runs, nr, 2000000000LL, &n2t, &out, &outn, &rare);
    nin++;
    if (st) { ntmfail++; if (verbose) printf("TMFAIL st=%d n=%lld\n", st, n); return; }
    if (bad) { if (rare) nbad_tmrare++; else { nbad_tmclean++; if (verbose) { printf("BAD%d but TM clean: n=%lld runs", bad, n); for (int i = 0; i < nr; i++) printf(" %lld", runs[i]); printf("\n"); } } return; }
    if (rare) { nclean_tmrare++; if (verbose) { printf("CALC clean but TM had A1: n=%lld runs", n); for (int i = 0; i < nr; i++) printf(" %lld", runs[i]); printf("\n"); } return; }
    /* compare words: calculus word is W top..bottom then blank */
    ll cn = 0; { ll b = 0; while (b < Wn && W[b] == 0) b++; cn = Wn - b; }
    int same = (n2c == n2t) && (cn == outn);
    if (same) for (ll i = 0; i < cn; i++) if (W[Wn - 1 - i] != out[i]) { same = 0; break; }
    if (same) nagree++; else { ndis++; if (verbose) { printf("DISAGREE n=%lld calc n'=%lld tm n'=%lld runs", n, n2c, n2t); for (int i = 0; i < nr; i++) printf(" %lld", runs[i]); printf("\n"); } }
}
int main(int argc, char **argv) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) { const char *p = M15 + q * 7 + r * 3;
        if (p[0] == '-') { nx[q][r] = -1; continue; } wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A'; }
    static ll runs[4096];
    if (!strcmp(argv[1], "rand")) {
        rs ^= atoll(argv[2]) * 2654435761ULL; ll cnt = atoll(argv[3]); int maxn = atoi(argv[4]); int maxlen = atoi(argv[5]);
        for (ll it = 0; it < cnt; it++) {
            ll n = (rnd() % 4 == 0) ? 2 : 3 * (ll)(rnd() % ((maxn - 1) / 3)) + 4;
            int nr = 1 + (int)(rnd() % maxlen); for (int i = 0; i < nr; i++) { int one = (i % 2 == 0); runs[i] = one ? 1 + (ll)(rnd() % 6) : 1 + (ll)((rnd() % 5 == 0) ? 1 : 0); }
            if (n == 2 && rnd() % 2 == 0) runs[0] = 0;
            one(n, runs, nr, 1);
        }
    } else {
        FILE *f = fopen(argv[2], "r"); char line[100000];
        while (fgets(line, sizeof line, f)) { char *p = line; ll n = strtoll(p, &p, 10); int nr = 0; for (;;) { char *q; ll v = strtoll(p, &q, 10); if (q == p) break; runs[nr++] = v; p = q; if (nr >= 4096) break; } one(n, runs, nr, 1); }
    }
    printf("inputs %lld: calculus clean and TM clean, identical %lld, different %lld; calculus BAD and TM had A1 %lld; calculus BAD but TM clean %lld; calculus clean but TM had A1 %lld; TM fail/limit %lld\n",
           nin, nagree, ndis, nbad_tmrare, nbad_tmclean, nclean_tmrare, ntmfail);
    printf("raw reads p:"); for (int i = 0; i < 64; i++) if (rawreads[i]) printf(" %d:%lld", i, rawreads[i]); printf("\n");
    return 0;
}
