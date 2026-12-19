/* agAD_probe.c (agent AD, 2026-12-19): machine #1 from an arbitrary tape written in words.
 *   ./_build/agAD_probe MAXSTEPS "1 001^21 01 001^6 0001 001^5 <D> 011 0111 01 0"
 * tokens: a 0/1 word w or w^n (n >= 0); "<S>" puts the head (state S) on the next cell.  Blank elsewhere.
 * Prints the tape in words at every D right-turn (env ALLTURNS=1: every turn); stops at the first HOME-shaped D record
 * (env NOHOME=1: never) or at HALT / MAXSTEPS.  HOME: $ 1 (001)^a 01 ((001)^k 0001)* 0 D | $ (as agAA_reorg.c). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXK 200000
static unsigned char *t; static long lo, hi; static long ks[MAXK]; static int nk; static long a, r;
static void pw(long A, long b) {
    static char prev[1 << 16], cur[1 << 16]; prev[0] = 0; int cnt = 0; long q = A;
    while (q < b) { int n = 0; cur[n++] = '0' + t[q++]; while (q < b && !(t[q] == 0 && t[q - 1] == 1) && n < 60000) cur[n++] = '0' + t[q++]; cur[n] = 0;
        if (!strcmp(cur, prev)) cnt++; else { if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); } strcpy(prev, cur); cnt = 1; } }
    if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); }
}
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
    long long MX = atoll(v[1]); int all = getenv("ALLTURNS") != 0, nohome = getenv("NOHOME") != 0;
    long span = 1L << 23; t = calloc(2 * span, 1); long j = span, p = -1; int st = 0;
    char *s = strdup(v[2]); for (char *tk = strtok(s, " "); tk; tk = strtok(0, " ")) {
        if (tk[0] == '<') { st = tk[1] - 'A'; p = j; continue; }
        char *e = strchr(tk, '^'); long n = 1; if (e) { *e = 0; n = atol(e + 1); }
        for (long u = 0; u < n; u++) for (char *q = tk; *q; q++) t[j++] = *q - '0';
    }
    if (p < 0) { fprintf(stderr, "no head\n"); return 1; }
    lo = span; hi = j > p ? j : p; int dir = 0;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (dir && d != dir && (all || (st == 3 && d < 0))) { long f = lo; while (f < p && !t[f]) f++; long l = hi; while (l > p && !t[l]) l--;
            printf("%8lld %c", i, 'A' + st); if (f < p) pw(f, p); printf(" <%c>", 'A' + st); if (l >= p) pw(p, l + 1); printf("\n"); }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
        (void)rec; int endr = 0; if (st == 3 && d > 0 && !nohome && !t[p] && !t[p - 1] && t[p - 2]) { endr = 1; for (long q = p + 1; q <= hi; q++) if (t[q]) { endr = 0; break; } }
        if (endr && parse(p)) { printf("HOME at %lld a=%ld r=%ld m=%d k:", i + 1, a, r, nk); for (int u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); return 0; }
    }
    printf("LIMIT\n");
}
