/* agDU_a.c (agent DU): the A-form of the AGDQ calculus.  Claim (Theorem DU-1): for words starting with 1,
 * T_{3m+1} = A^(2^(m-1)), where A(Z) = Psi(tl Z).  This file compares DQ's Phi (copied from agDQ_calc.c) with the A-form. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef long long ll;
#define WMAX (1 << 22)
static uint8_t W[WMAX]; static ll Wn; static int bad;
static int top(ll d) { return d < Wn ? W[Wn - 1 - d] : 0; }
static void pop(void) { if (Wn > 0) Wn--; }
static void push(int b) { if (Wn >= WMAX) { printf("WOVF\n"); exit(2); } W[Wn++] = b; }
/* ---- DQ reference ---- */
static ll Phi(ll n, ll t);
static void Psi(void) {
    if (bad) return;
    if (top(0) == 1) { pop(); push(0); push(1); return; }
    if (top(1) == 0) { bad = 1; return; }
    pop(); ll p = 0; while (top(0) == 1) { pop(); p++; } pop();
    ll p2 = Phi(p, 0); if (bad) return;
    push(0); for (ll i = 0; i < p2 - 1; i++) push(1);
}
static ll Phi(ll n, ll t) {
    if (bad) return -1;
    if (n == 2) { Psi(); return 4 + 3 * t; }
    if (n == 1) { if (top(0) == 1) { pop(); return 5 + 3 * t; }
                  if (top(1) == 0) { bad = 2; return -1; }
                  pop(); ll r = 0; while (top(0) == 1) { pop(); r++; } pop(); return Phi(r, t + 1); }
    if (n % 3 != 1) { bad = 3; return -1; }
    ll m = (n - 1) / 3;
    if (top(0) != 1) { bad = 4; return -1; }
    pop();
    for (ll i = m; i >= 1; i--) {
        ll k = 2;
        for (ll s = 0; s < i - 1; s++) { ll r = Phi(k, 0); if (bad) return -1; ll want = (k == 2) ? 4 : k + 3; if (r != want) { bad = 5; return -1; } k = want; }
        if (i - 1 >= 1) { if (top(0) != 1) { bad = 6; return -1; } pop(); }
    }
    Psi(); if (bad) return -1;
    return 3 * m + 4 + 3 * t;
}
/* ---- A-form ---- */
static void Aop(void);
static void Apow(ll k) { /* A^(2^k) */ if (k > 40) { bad = 9; return; } ll c = 1LL << k; for (ll i = 0; i < c && !bad; i++) Aop(); }
static void Psi2(void);
/* Phi_t(n, V) in A-form: returns n'; leaves T on stack */
static ll Phi2(ll n, ll t) {
    if (bad) return -1;
    if (n == 2) { Psi2(); return 4 + 3 * t; }
    if (n == 1) { if (top(0) == 1) { pop(); return 5 + 3 * t; }
                  if (top(1) == 0) { bad = 2; return -1; }
                  pop(); ll r = 0; while (top(0) == 1) { pop(); r++; } pop(); return Phi2(r, t + 1); }
    if (n % 3 != 1) { bad = 3; return -1; }
    if (top(0) != 1) { bad = 4; return -1; }
    Apow((n - 4) / 3); if (bad) return -1;
    return n + 3 + 3 * t;
}
static void Psi2(void) {
    if (bad) return;
    if (top(0) == 1) { pop(); push(0); push(1); return; }
    if (top(1) == 0) { bad = 1; return; }
    pop(); ll p = 0; while (top(0) == 1) { pop(); p++; } pop();
    ll p2 = Phi2(p, 0); if (bad) return;
    push(0); for (ll i = 0; i < p2 - 1; i++) push(1);
}
static void Aop(void) { if (bad) return; if (top(0) != 1) { bad = 4; return; } pop(); Psi2(); }
static uint64_t rs = 88172645463325252ULL; static uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static uint8_t S0[WMAX]; static ll S0n;
int main(int argc, char **argv) {
    rs ^= atoll(argv[1]) * 2654435761ULL; ll cnt = atoll(argv[2]); int maxn = atoi(argv[3]); int maxlen = atoi(argv[4]);
    ll same = 0, diff = 0, bothbad = 0, badmis = 0, nb[10] = {0};
    static ll runs[4096];
    for (ll it = 0; it < cnt; it++) {
        ll n = (rnd() % 4 == 0) ? 2 : 3 * (ll)(rnd() % ((maxn - 1) / 3)) + 4;
        int nr = 1 + (int)(rnd() % maxlen);
        for (int i = 0; i < nr; i++) { int one = (i % 2 == 0); ll v = one ? 1 + (ll)(rnd() % 6) : 1 + (ll)((rnd() % 6 == 0) ? 1 : 0); if (one && rnd() % 5 == 0) v = 3 * (ll)(rnd() % 6) + 6; runs[i] = v; }
        if (n == 2 && rnd() % 2 == 0) runs[0] = 0;
        Wn = 0; for (int i = nr - 1; i >= 0; i--) for (ll c = 0; c < runs[i]; c++) push(i % 2 == 0);
        memcpy(S0, W, Wn); S0n = Wn;
        bad = 0; ll r1 = Phi(n, 0); int b1 = bad; static uint8_t R1[WMAX]; ll R1n = Wn; memcpy(R1, W, Wn);
        memcpy(W, S0, S0n); Wn = S0n; bad = 0; ll r2 = Phi2(n, 0); int b2 = bad;
        if (b1 || b2) { if (b1 && b2) { bothbad++; nb[b1]++; } else { badmis++; if (badmis < 10) printf("BADMIS n=%lld b1=%d b2=%d\n", n, b1, b2); } continue; }
        ll a = 0; while (a < R1n && R1[a] == 0) a++; ll b = 0; while (b < Wn && W[b] == 0) b++;
        int ok = r1 == r2 && R1n - a == Wn - b && !memcmp(R1 + a, W + b, Wn - b);
        if (ok) same++; else { diff++; if (diff < 10) printf("DIFF n=%lld\n", n); }
    }
    printf("same %lld diff %lld bothbad %lld badmismatch %lld  (bad kinds:", same, diff, bothbad, badmis);
    for (int i = 0; i < 10; i++) if (nb[i]) printf(" %d:%lld", i, nb[i]); printf(")\n");
    return 0;
}
