/* agCQ_lemE.c (agent CQ, 2026-12-20): exhaustive test of Lemma E (AGCJ §4) for F09's table.
 * For every bit string W in E (all 1-runs even) of length <= LMAX, start F09's table in the canonical configuration C(W)
 * (state C, tape 0 0 (1 b_1)...(1 b_m) 1 1, head on the first 0) and run to the first later canonical configuration C(W').
 * Report HALT / LIMIT / W' not in E. Canonical test as in agCJ_epoch.c.
 *   ./_build/agCQ_lemE LMAX NSTEPS PART NPART      (enumerates lengths 0..LMAX; only indices = PART mod NPART)
 *   ./_build/agCQ_lemE - NSTEPS < Wfile            (one W per line; prints "W steps W'" or HALT/LIMIT)
 * Output: one line per exceptional W, then a summary line. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SPAN (1L << 22)
static unsigned char t[2 * SPAN];
/* F09 = 1RB1RA_1LC1LE_1RA1LD_0LB0LC_1LF0RE_1LB--- ; states A..F = 0..5 */
static const int WR[6][2] = {{1,1},{1,1},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{1,1},{-1,-1},{1,-1},{-1,-1},{-1,1},{-1,0}};
static const int NS[6][2] = {{1,0},{2,4},{0,3},{1,2},{5,4},{1,-1}};
static char out[1 << 20];
static long lastlo, lasthi;
static int canon(long p, long hi) {
    if (t[p] != 0 || t[p + 1] != 0) return 0;
    long r = hi; while (r > p && t[r] == 0) r--;
    long len = r - (p + 2) + 1; if (len < 2 || len % 2) return 0;
    long m = 0;
    for (long x = p + 2; x <= r; x += 2) { if (t[x] != 1) return 0; out[m++] = t[x + 1] ? '1' : '.'; }
    if (out[m - 1] != '1') return 0;
    out[m - 1] = 0; return 1;
}
static int inE(const char *s) { int r = 0; for (; *s; s++) { if (*s == '1') r++; else { if (r & 1) return 0; r = 0; } } return !(r & 1); }
/* returns steps (>0) and fills out; -1 halt; 0 limit; -2 overflow */
static long long run(const char *w, long long N) {
    long lo = lastlo < SPAN - 8 ? lastlo : SPAN - 8, hi0 = lasthi > SPAN + 8 ? lasthi : SPAN + 8;
    memset(t + lo, 0, hi0 - lo + 8);
    long p = SPAN, x = SPAN; t[x++] = 0; t[x++] = 0;
    for (const char *c = w; *c; c++) { t[x++] = 1; t[x++] = *c == '1'; }
    t[x++] = 1; t[x++] = 1; long hi = x - 1; lo = p;
    int q = 2; long nleft = 0; long long ret = 0;
    for (long long i = 1; i <= N; i++) {
        int b = t[p];
        if (NS[q][b] < 0) { ret = -1; break; }
        int wv = WR[q][b]; t[p] = wv;
        if (MV[q][b] > 0) nleft += wv; else nleft -= t[p - 1];
        p += MV[q][b]; q = NS[q][b];
        if (p > hi) hi = p; if (p < lo) lo = p;
        if (p < 8 || p > 2 * SPAN - 8) { ret = -2; break; }
        if (q == 2 && nleft == 0 && canon(p, hi)) { ret = i; break; }
    }
    lastlo = lo; lasthi = hi;
    return ret;
}
static long long cnt, nhalt, nlim, nbad, nok, idx, maxst; static char maxw[256];
static int part, npart; static long long NST;
static char cur[256];
static void test(void) {
    long long r = run(cur, NST);
    if (r == -1) { nhalt++; printf("HALT %s\n", cur); }
    else if (r == 0) { nlim++; printf("LIMIT %s\n", cur); }
    else if (r == -2) { nlim++; printf("OVF %s\n", cur); }
    else if (!inE(out)) { nbad++; printf("NOTE %s -> %s\n", cur, out); }
    else { nok++; if (r > maxst) { maxst = r; strcpy(maxw, cur); } }
    fflush(stdout);
}
static void gen(int pos, int L) {
    if (pos == L) { if (idx++ % npart == part) { cur[pos] = 0; cnt++; test(); } return; }
    cur[pos] = '.'; gen(pos + 1, L);
    if (pos + 2 <= L) { cur[pos] = '1'; cur[pos + 1] = '1'; gen(pos + 2, L); }
}
int main(int c, char **v) {
    lastlo = 0; lasthi = 2 * SPAN - 9;
    if (c >= 3 && !strcmp(v[1], "-")) {
        NST = atoll(v[2]);
        while (fgets(cur, sizeof cur, stdin)) {
            cur[strcspn(cur, "\n")] = 0;
            long long r = run(cur, NST);
            if (r > 0) printf("%s %lld %s %s\n", cur, r, out, inE(out) ? "E" : "notE");
            else printf("%s %s\n", cur, r == -1 ? "HALT" : r == 0 ? "LIMIT" : "OVF");
            fflush(stdout);
        }
        return 0;
    }
    if (c < 5) { fprintf(stderr, "usage\n"); return 2; }
    int L = atoi(v[1]); NST = atoll(v[2]); part = atoi(v[3]); npart = atoi(v[4]);
    for (int l = 0; l <= L; l++) gen(0, l);
    printf("SUMMARY tested %lld ok %lld halt %lld limit %lld notE %lld maxsteps %lld at %s\n", cnt, nok, nhalt, nlim, nbad, maxst, maxw);
    return 0;
}
