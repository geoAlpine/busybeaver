/* agAR_first.c (agent AR, 2026-12-19): machine #1 from the BLANK tape; prints the first N HOMEs (state D on a new
 * right record with the tape $ 1 (001)^a 01 ((001)^k 0001)* 0 D | $), with the same parse() as agAI_model4 / agAR_model5.
 *   ./_build/agAR_first N MAXSTEPS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXT 300000
/* ---- the real machine */
static unsigned char *tp; static long lo, hi; static long ks[MAXT]; static int nk; static long ma, mr;
static int parse(long p) {
    long f = lo; while (f < p && !tp[f]) f++;
    long l = p - 1; while (l >= f && !tp[l]) l--;
    if (f >= p || l != p - 2) return 0;
    long q = f, g; nk = 0; ma = 0; mr = 0;
#define NEXTGAP() ({ long _s = q + 1; while (_s <= l && !tp[_s]) _s++; long _g = (_s <= l) ? _s - q - 1 : -1; q = _s; _g; })
    g = NEXTGAP(); while (g == 2) { ma++; g = NEXTGAP(); }
    if (g != 1) return 0;
    long run = 0; int any = 0;
    for (;;) { g = NEXTGAP(); if (g == -1) break; if (g == 2) run++; else if (g == 3) { if (nk >= MAXT) return 0; ks[nk++] = run; run = 0; any = 1; } else return 0; }
    if (run != 0 || !any) return 0;
    while (nk > 1 && ks[nk - 1] == 0) { nk--; mr++; }
    return 1;
}
static int machine0(long long MAXST, int nhome) {
    static int init = 0; static int W[6][2], D[6][2], S[6][2], H[6][2]; const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    long span = 1L << 24;
    if (!init) { init = 1; for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; } tp = malloc(2 * span); }
    memset(tp, 0, 2 * span); lo = span; long p = span; hi = p; int st = 0; int got = 0;
    for (long long i = 1; i <= MAXST; i++) {
        int x = tp[p]; if (H[st][x]) return -1;
        tp[p] = W[st][x]; p += D[st][x]; st = S[st][x];
        int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
        if (lo < 2 || hi > 2 * span - 2) return -2;
        if (rec && st == 3 && parse(p)) { printf("HOME t=%lld a=%ld r=%ld m=%d k:", i, ma, mr, nk); for (int u = 0; u < nk && u < 40; u++) printf(" %ld", ks[u]); printf("\n"); if (++got >= nhome) return 1; }
    }
    return 0;
}
int main(int c, char **v) { int n = c > 1 ? atoi(v[1]) : 3; long long mx = c > 2 ? atoll(v[2]) : 100000000LL; int r = machine0(mx, n); printf("result %d\n", r); return 0; }
