/* agAE_tok.c (agent AE, 2026-12-19): machine #1, token view of the tape at every D right-turn (state D reads 0 after a
 * right move) and, with ALLTURNS=1, at every turn.  Left of the head the tape is read by the gaps between 1s:
 *   gap 2 (001) -> counts,  gap 3 -> ","  (separator 0001),  gap 1 -> "|"  (a counter's 01),  gap 0 -> "*" (junction 11),
 *   other gaps g -> "<g>".  So HOME(a,k,r) prints as  a | k1 , k2 , ... , 0^r ,  and a nested tape as  c | P , w * c' | ...
 * Right of the head: words as in agAD_words (cut before a 0 that follows a 1), run-length.
 *   ./_build/agAE_tok MAXSTEPS "tape in words with <S>"     or     ./_build/agAE_tok MAXSTEPS -h a r k_1 .. k_m
 * Stops at the first HOME (env NOHOME=1: never) or MAXSTEPS. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *t; static long lo, hi;
static void left(long f, long p) {   /* cells [f,p): f = first 1 */
    long q = f; long run = 0; int first = 1;
    for (;;) { long s = q + 1; while (s < p && !t[s]) s++; if (s >= p) break; long g = s - q - 1; q = s;
        if (g == 2) { run++; continue; }
        printf("%s%ld", first ? "" : " ", run); first = 0; run = 0;
        if (g == 3) printf(" ,"); else if (g == 1) printf(" |"); else if (g == 0) printf(" *"); else printf(" <%ld>", g); }
    if (run || first) printf("%s%ld", first ? "" : " ", run);
    long z = p - q - 1; if (z > 0) printf(" +0^%ld", z);
}
static void words(long a, long b) {
    char prev[512] = "", cur[512]; int cnt = 0; long q = a;
    while (q < b) { int n = 0; cur[n++] = '0' + t[q++]; while (q < b && !(t[q] == 0 && t[q - 1] == 1) && n < 500) cur[n++] = '0' + t[q++]; cur[n] = 0;
        if (!strcmp(cur, prev)) cnt++; else { if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); } strcpy(prev, cur); cnt = 1; } }
    if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); }
}
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); int all = getenv("ALLTURNS") != 0, nohome = getenv("NOHOME") != 0;
    long span = 1L << 24; t = calloc(2 * span, 1); long j = span, p = -1; int st = 0;
    if (!strcmp(v[2], "-h")) { long a = atol(v[3]), r = atol(v[4]); t[j++] = 1; for (long u = 0; u < a; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
        for (int i = 5; i < c; i++) { long k = atol(v[i]); for (long u = 0; u < k; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        for (long i = 0; i < r; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; } p = j + 1; st = 3; }
    else { char *s = strdup(v[2]); for (char *tk = strtok(s, " "); tk; tk = strtok(0, " ")) {
        if (tk[0] == '<') { st = tk[1] - 'A'; p = j; continue; }
        char *e = strchr(tk, '^'); long n = 1; if (e) { *e = 0; n = atol(e + 1); }
        for (long u = 0; u < n; u++) for (char *q = tk; *q; q++) t[j++] = *q - '0'; } }
    lo = span; hi = j > p ? j : p; int dir = 0; long homes = 0;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        int d = D[st][x];
        if (dir && d != dir && (all || (st == 3 && d < 0) || (getenv("BTURN") && st == 1 && d < 0))) { long f = lo; while (f < p && !t[f]) f++; long l = hi; while (l > p && !t[l]) l--;
            printf("%9lld %c ", i, 'A' + st); if (f < p) left(f, p); printf("  <%c>", 'A' + st); if (l >= p) words(p, l + 1); printf("\n"); }
        dir = d; t[p] = W[st][x]; p += d; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
        if (!nohome && i > 0 && st == 3 && d > 0 && !t[p] && !t[p - 1] && t[p - 2]) { int blank = 1; for (long q = p; q <= hi; q++) if (t[q]) { blank = 0; break; }
            if (blank) { /* HOME shape: only gaps 2 then one 1 then 2/3 */ long f = lo; while (!t[f]) f++; long q = f, g; int ok = 1, ph = 0; for (;;) { long s2 = q + 1; while (s2 < p && !t[s2]) s2++; if (s2 >= p) break; g = s2 - q - 1; q = s2; if (ph == 0) { if (g == 1) ph = 1; else if (g != 2) { ok = 0; break; } } else if (g != 2 && g != 3) { ok = 0; break; } }
                if (ok && ph) { homes++; printf("%9lld HOME ", i + 1); left(f, p); printf("\n"); if (homes >= (getenv("NH") ? atol(getenv("NH")) : 1)) return 0; } } }
    }
    printf("LIMIT\n");
}
