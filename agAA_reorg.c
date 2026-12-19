/* agAA_reorg.c (agent AA, 2026-12-19): machine #1, the reorganisation after HOME(0,k,r).
 * Reads lines "r k_1 ... k_m" on stdin; builds HOME(0,k,r) on a blank tape (state D on the blank 1 right of the last 1),
 * runs the real machine until the next HOME (D on a new right record whose tape parses as HOME, see agY_m1home.c),
 * (env RUNALL=1: do not stop at HOMEs, only report HALT/OVF/LIMIT after MAXSTEPS) (env HOMEA=a: start from HOME(a,k,r) instead of HOME(0,k,r)); prints "IN r k.. -> a' r' m' k'..  steps S  drecs X" or HALT / LIMIT.  Env MAXSTEPS (default 1e9). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXK 100000
static long ks[MAXK]; static int nk; static long a, r;
static unsigned char *t; static long lo, hi;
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
    long long MAXST = getenv("MAXSTEPS") ? atoll(getenv("MAXSTEPS")) : 1000000000LL;
    long span = 1L << 24; t = malloc(2 * span);
    static long in[MAXK]; char buf[1 << 16];
    while (fgets(buf, sizeof buf, stdin)) {
        int n = 0; char *s = buf, *e; long R0 = strtol(s, &e, 10); if (e == s) continue; s = e;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; in[n++] = v; s = e; }
        memset(t, 0, 2 * span); long p = span; long j = p;
        long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0;
        t[j++] = 1; for (long u = 0; u < A0; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
        for (int i = 0; i < n; i++) { for (long u = 0; u < in[i]; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        lo = span; p = j + 1; hi = p; int st = 3;
        printf("IN %ld", R0); for (int i = 0; i < n; i++) printf(" %ld", in[i]);
        long long i; long drec = 0; int done = 0;
        for (i = 1; i <= MAXST; i++) {
            int x = t[p]; if (H[st][x]) { printf(" -> HALT at %lld\n", i); done = 1; break; }
            t[p] = W[st][x]; p += D[st][x]; st = S[st][x];
            int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
            if (lo < 2 || hi > 2 * span - 2) { printf(" -> OVF\n"); done = 1; break; }
            if (!(rec && st == 3)) continue;
            if (getenv("RUNALL")) continue;
            if (!parse(p)) { drec++; continue; }
            printf(" -> a=%ld r=%ld m=%d k:", a, r, nk); for (int u = 0; u < nk; u++) printf(" %ld", ks[u]);
            printf("  steps %lld drecs %ld\n", i, drec); done = 1; break;
        }
        if (!done) printf(" -> LIMIT\n");
        fflush(stdout);
    }
}
