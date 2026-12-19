/* agAD_chain.c (agent AD, 2026-12-19): machine #1, closure test of the HOME class
 *   I' = { HOME(a,k,r) : k_1 even >= 2, at most one odd k_i (i >= 2) }.
 * stdin lines "a r k_1 .. k_m": start from HOME(a,k,r), run the real machine, parse every HOME (as agAA_reorg.c),
 * up to NH HOMEs (env, default 20) or MAXSTEPS (env, default 2e9) per line.  Prints every HOME outside I' and a summary:
 * lines, HOMEs seen, outside, odd HOMEs, halts, overflow, and the smallest a seen at an odd HOME. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXK 400000
static unsigned char *t; static long lo, hi; static long ks[MAXK]; static int nk; static long a, r;
static int parse(long p) {
    long f = lo; while (f < p && !t[f]) f++;
    long l = p - 1; while (l >= f && !t[l]) l--;
    if (f >= p || l != p - 2) return 0;
    long q = f, g; nk = 0; a = 0; r = 0;
#define NEXTGAP() ({ long _s = q + 1; while (_s <= l && !t[_s]) _s++; long _g = (_s <= l) ? _s - q - 1 : -1; q = _s; _g; })
    g = NEXTGAP(); while (g == 2) { a++; g = NEXTGAP(); }
    if (g != 1) return 0;
    long run = 0; int any = 0;
    for (;;) { g = NEXTGAP(); if (g == -1) break; if (g == 2) run++; else if (g == 3) { if (nk >= MAXK) return 0; ks[nk++] = run; run = 0; any = 1; } else return 0; }
    if (run != 0 || !any) return 0;
    while (nk > 1 && ks[nk - 1] == 0) { nk--; r++; }
    return 1;
}
int main(void) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MAXST = getenv("MAXSTEPS") ? atoll(getenv("MAXSTEPS")) : 2000000000LL; long NH = getenv("NH") ? atol(getenv("NH")) : 20;
    long span = 1L << 25; t = malloc(2 * span); static long in[MAXK]; char *buf = malloc(1 << 20);
    long lines = 0, homes = 0, outside = 0, oddh = 0, halts = 0, ovf = 0, amin = 1L << 60;
    while (fgets(buf, 1 << 20, stdin)) {
        int n = 0; char *s = buf, *e; long A0 = strtol(s, &e, 10); if (e == s) continue; s = e; long R0 = strtol(s, &e, 10); s = e;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; in[n++] = v; s = e; }
        lines++; memset(t, 0, 2 * span); long j = span; t[j++] = 1; for (long u = 0; u < A0; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
        for (int i = 0; i < n; i++) { for (long u = 0; u < in[i]; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        lo = span; long p = j + 1; hi = p; int st = 3; long nh = 0;
        for (long long i = 1; i <= MAXST; i++) {
            int x = t[p]; if (H[st][x]) { halts++; printf("HALT line %ld\n", lines); break; }
            t[p] = W[st][x]; p += D[st][x]; st = S[st][x];
            int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
            if (lo < 2 || hi > 2 * span - 2) { ovf++; break; }
            if (!(rec && st == 3) || !parse(p)) continue;
            homes++; nh++; int odd = 0; for (int u = 0; u < nk; u++) odd += ks[u] & 1;
            int in1 = nk >= 1 && ks[0] >= 2 && !(ks[0] & 1) && odd <= 1;
            if (odd) { oddh++; if (a < amin) amin = a; }
            if (!in1) { outside++; printf("OUTSIDE line %ld home %ld: a=%ld r=%ld k:", lines, nh, a, r); for (int u = 0; u < nk && u < 50; u++) printf(" %ld", ks[u]); printf("\n"); }
            if (nh >= NH) break;
        }
    }
    printf("SUMMARY lines %ld homes %ld outside %ld oddhomes %ld halts %ld ovf %ld min-a-at-odd %ld\n", lines, homes, outside, oddh, halts, ovf, amin);
}
