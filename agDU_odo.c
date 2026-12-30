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
/* digit list: type[i] = 3 (D3) or p (D_p, p = 1 mod 3, >= 4); st[i] */
static int ty[64], st[64], nd; static int ty2[64], st2[64];
static uint8_t E[1 << 16]; static ll En;
static void enc(const int *t, const int *s, int n) {   /* builds the cell string left to right into E, with borrows */
    En = 0; int borrow = 0;
    for (int i = 0; i < n; i++) {
        char w[64]; int L = 0;
        if (t[i] == 3) { const char *pat[4] = {"1110", "1010", "11110", "10110"}; strcpy(w, pat[s[i]]); L = strlen(w); }
        else if (s[i] == 1) { for (int k = 0; k < t[i] + 2; k++) w[L++] = '1'; w[L++] = '0'; }
        else { w[L++] = '1'; w[L++] = '0'; for (int k = 0; k < t[i]; k++) w[L++] = '1'; w[L++] = '0'; }
        for (int k = borrow ? 1 : 0; k < L; k++) E[En++] = w[k] - '0';
        borrow = (t[i] == 3 && s[i] >= 2);
    }
    if (borrow) { /* tail [] borrowed: invalid encoding, caller avoids */ }
}
static int tick(int i, ll N) {  /* apply N ticks to digit i of (ty2, st2); return 0 ok, 1 BAD (reaches the end) */
    if (N == 0) return 0;
    if (i >= nd) return 1;
    if (ty2[i] == 3) {
        /* passes through s1->s2 (needs borrow) and s3->s0 (emits) */
        int s = st2[i]; ll carry = 0;
        for (ll k = 0; k < N; k++) { if (s == 1 && i + 1 >= nd) return 1; if (s == 3) carry++; s = (s + 1) & 3; }
        st2[i] = s; return tick(i + 1, carry);
    } else {
        int s = st2[i]; ll em = s == 0 ? (N + 1) / 2 : N / 2; if (N % 2) st2[i] = 1 - s;
        ll per = 1LL << ((ty2[i] - 4) / 3);
        return tick(i + 1, em * per);
    }
}
int main(int argc, char **argv) {
    rs ^= atoll(argv[1]) * 2654435761ULL; ll cnt = atoll(argv[2]);
    ll same = 0, diff = 0, bb = 0, mis = 0;
    for (ll it = 0; it < cnt; it++) {
        nd = 1 + rnd() % 8;
        for (int i = 0; i < nd; i++) { if (rnd() % 3) { ty[i] = 3; st[i] = rnd() % 4; } else { int ps[4] = {4, 7, 10, 13}; ty[i] = ps[rnd() % 4]; st[i] = rnd() % 2; } }
        if (ty[nd - 1] == 3 && st[nd - 1] >= 2) st[nd - 1] -= 2;   /* last digit cannot borrow from the blank */
        ll K = 1 + rnd() % 12;
        enc(ty, st, nd); Wn = 0; for (ll k = En - 1; k >= 0; k--) push(E[k]);
        bad = 0; for (ll k = 0; k < K && !bad; k++) Aop();
        memcpy(ty2, ty, sizeof ty); memcpy(st2, st, sizeof st); int b2 = tick(0, K);
        if (bad || b2) { if (bad && b2) bb++; else { mis++; if (mis < 5) printf("MIS bad=%d b2=%d\n", bad, b2); } continue; }
        if (ty2[nd - 1] == 3 && st2[nd - 1] >= 2) { mis++; continue; }
        enc(ty2, st2, nd);
        ll b = 0; while (b < Wn && W[b] == 0) b++; ll e2 = En; while (e2 > 0 && E[e2 - 1] == 0) e2--;
        int ok = (Wn - b == e2); for (ll k = 0; ok && k < e2; k++) if (W[Wn - 1 - k] != E[k]) ok = 0;
        if (ok) same++; else diff++;
    }
    printf("odometer check: same %lld diff %lld bothBAD %lld mismatch %lld\n", same, diff, bb, mis);
    return 0;
}
