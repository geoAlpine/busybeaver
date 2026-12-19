/* agAD_rstat.c (agent AD, 2026-12-19): machine #1 from the blank tape (or env START="r k1 .. km" with HOMEA):
 * for every reorganisation (from a HOME with a = 0 to the next HOME) count the ROUNDS (bouncer starts: state D at a
 * right turn with the tape left of the head = $ 1 (001)^c, i.e. no 01 counter delimiter and no 0001 separator) and the
 * maximal number of counters (words "01" preceded by 001 or by the left end 1) seen at D right turns (nesting depth).
 * Prints one line per reorganisation:  step  rounds  maxcounters  m(before)  a'(after)
 *   ./_build/agAD_rstat MAXSTEPS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXK 200000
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
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]);
    long span = 1L << 26; t = calloc(2 * span, 1); long p = span; lo = hi = p; int st = 0, dir = 0;
    if (getenv("START")) { long j = span; long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0; char *s = getenv("START"), *e; long R0 = strtol(s, &e, 10); s = e;
        t[j++] = 1; for (long i = 0; i < A0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
        for (;;) { long k = strtol(s, &e, 10); if (e == s) break; s = e; for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        p = j + 1; hi = p; st = 3; dir = 1; }
    int inreorg = 0, prevb = 0; long rounds = 0, maxc = 0, m0 = 0; long long t0 = 0;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (dir > 0 && d < 0 && st == 3 && inreorg) {
            long f = lo; while (f < p && !t[f]) f++;
            /* bouncer: tape left of head is 1 (001)^c exactly */
            int bo = 1; if (!(t[f])) bo = 0; for (long q = f + 1; q < p && bo; q += 3) { if (q + 2 >= p + 1) { bo = 0; break; } if (t[q] || t[q + 1] || !t[q + 2]) bo = 0; }
            int isb = bo && (p - f - 1) % 3 == 0; if (isb && !prevb) rounds++; prevb = isb;
            long nc = 0; for (long q = f; q < p - 1; q++) if (t[q] && !t[q + 1] && t[q + 2] && (q == f || (!t[q - 1] && !t[q - 2] && q - 2 >= f))) { if (q + 3 < p && !t[q + 3]) nc++; else if (q + 3 >= p) nc++; }
            if (nc > maxc) maxc = nc;
        }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
        if (rec && st == 3 && parse(p)) {
            if (inreorg) { printf("%lld rounds %ld maxcnt %ld m %ld -> a %ld m %d\n", t0, rounds, maxc, m0, a, nk); inreorg = 0; }
            if (a == 0) { inreorg = 1; prevb = 0; rounds = 0; maxc = 0; m0 = nk; t0 = i; }
        }
    }
}
