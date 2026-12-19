/* agY_m1home.c (agent Y, 2026-12-19): machine #1 (1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---), the HOME macro model.
 * HOME(a, k_1..k_m, r) =  $ 1 (001)^a 01 (001)^k_1 0001 (001)^k_2 0001 ... (001)^k_m 0001 (0001)^r 0  D | $
 * (state D reading the blank just right of the tape).  Model (normal sweep, agY_rules.rule):
 *     a >= 1, every k_i even, k_1 >= 2 (k_i = 0 allowed for i >= 2)   ==>   the next HOME is HOME(a-1, k_1..k_m, r+1).
 * Also: HOME(0, k_1..k_m, r) -> G = $ 1 (001)^k_1 0001 (001)^k_2 0001 ... (0001)^(r+1) 0 D  (LT with the blank as the
 * counter's last cells; the a-block and its 01 disappear), checked at the next D right-record.
 * Runs the real machine N steps; at every step with state D on a cell right of the old right end, parses the tape
 * as a HOME (or reports it is not one); for consecutive HOMEs it builds the predicted tape cell by cell and compares.
 *   ./_build/agY_m1home N [VERBOSE]
 * Output: one line per HOME when VERBOSE, and totals: homes, covered transitions (model applies), matches,
 * mismatches, uncovered transitions (by reason). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXK 100000
static long ks[MAXK], pks[MAXK]; static int nk, pnk; static long a, r, pa, pr; static int phome = 0; static int pzero = 0; static long gmatch = 0, gmism = 0;
static unsigned char *t; static long lo, hi;
/* parse tape [first 1 .. head-1]; head must be last1 + 2 */
static int parse(long p) {
    long f = lo; while (f < p && !t[f]) f++;
    long l = p - 1; while (l >= f && !t[l]) l--;
    if (f >= p || l != p - 2) return 0;
    long q = f, g; nk = 0; a = 0; r = 0;
    /* gaps */
#define NEXTGAP() ({ long _s = q + 1; while (_s <= l && !t[_s]) _s++; long _g = (_s <= l) ? _s - q - 1 : -1; q = _s; _g; })
    g = NEXTGAP(); while (g == 2) { a++; g = NEXTGAP(); }
    if (g != 1) return 0;
    long run = 0; int any = 0;
    for (;;) { g = NEXTGAP(); if (g == -1) break; if (g == 2) run++; else if (g == 3) { if (nk >= MAXK) return 0; ks[nk++] = run; run = 0; any = 1; } else return 0; }
    if (run != 0 || !any) return 0;
    /* trailing zero segments -> r ; the last separator belongs to k_m */
    while (nk > 1 && ks[nk - 1] == 0) { nk--; r++; }
    return 1;
}
static char *build(long A, long *K, int n, long R, long *len) {   /* tape from first 1 to last 1 */
    long L = 1 + 3 * A + 2; for (int i = 0; i < n; i++) L += 3 * K[i] + 4; L += 4 * R;
    char *s = malloc(L + 1); long j = 0; s[j++] = 1;
    for (long i = 0; i < A; i++) { s[j++] = 0; s[j++] = 0; s[j++] = 1; }
    s[j++] = 0; s[j++] = 1;
    for (int i = 0; i < n; i++) { for (long u = 0; u < K[i]; u++) { s[j++] = 0; s[j++] = 0; s[j++] = 1; } s[j++] = 0; s[j++] = 0; s[j++] = 0; s[j++] = 1; }
    for (long i = 0; i < R; i++) { s[j++] = 0; s[j++] = 0; s[j++] = 0; s[j++] = 1; }
    *len = j; return s;
}
int main(int c, char **v) {
    long long N = atoll(v[1]); int verb = c > 2 ? atoi(v[2]) : 0;
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long span = 1L << 26; t = calloc(2 * span, 1); long p = span; lo = hi = p; int st = 0;
    long homes = 0, nothome = 0, cov = 0, match = 0, mism = 0, unc_a0 = 0, unc_odd = 0, unc_small = 0;
    for (long long i = 1; i <= N; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT at %lld\n", i); return 0; }
        t[p] = W[st][x]; p += D[st][x]; st = S[st][x];
        int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
        if (lo < 2 || hi > 2 * span - 2) { printf("OVF\n"); return 0; }
        if (!(rec && st == 3)) continue;
        if (pzero) {   /* previous HOME had a = 0: expect G = $ 1 (001)^k_1 0001 (001)^k_2 0001 ... (0001)^(r+1) 0 D */
            pzero = 0; long L1; char *s1 = build(0, pks, pnk, pr + 1, &L1);   /* = 1 01 (001)^k1 ...: drop the leading "1 0" */
            long f = lo; while (!t[f]) f++; long l = p - 2; int eq = (l - f + 1 == L1 - 2);
            for (long u = 0; eq && u < L1 - 2; u++) if (t[f + u] != s1[u + 2]) eq = 0;
            free(s1); if (eq) gmatch++; else { gmism++; printf("G MISMATCH at %lld\n", i); }
        }
        if (!parse(p)) { nothome++; if (verb > 1) printf("%lld not-a-home\n", i); phome = 0; continue; }
        homes++;
        if (verb) { printf("%lld HOME a=%ld r=%ld m=%d k:", i, a, r, nk); for (int u = 0; u < nk && u < 400; u++) printf(" %ld", ks[u]); printf(nk > 400 ? " ...\n" : "\n"); }
        if (phome) {
            int ok = pa >= 1; int ev = 1, sm = 1; for (int u = 0; u < pnk; u++) { if (pks[u] & 1) ev = 0; } if (pks[0] < 2) sm = 0;
            if (!ok) unc_a0++; else if (!ev) unc_odd++; else if (!sm) unc_small++;
            else {
                cov++; long L1, L2; char *s1 = build(pa - 1, pks, pnk, pr + 1, &L1);
                long f = lo; while (!t[f]) f++; long l = p - 2;
                int eq = (l - f + 1 == L1); for (long u = 0; eq && u < L1; u++) if (t[f + u] != s1[u]) eq = 0;
                (void)L2; free(s1);
                if (eq) match++; else { mism++; printf("MISMATCH at %lld\n", i); }
            }
        }
        phome = 1; pzero = (a == 0); pa = a; pr = r; pnk = nk; memcpy(pks, ks, sizeof(long) * nk);
    }
    printf("after a=0: next D record is G: match %ld mismatch %ld\n", gmatch, gmism);
    printf("steps %lld homes %ld non-home-records-in-D %ld | transitions: covered %ld match %ld mismatch %ld | uncovered: a=0 %ld, odd k %ld, k_1<2 %ld\n",
           N, homes, nothome, cov, match, mism, unc_a0, unc_odd, unc_small);
}
