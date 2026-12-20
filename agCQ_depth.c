/* agCQ_depth.c (agent CQ, 2026-12-20): nesting depth of the counter region of F09's table.
 * A C-configuration (AGCL §1) is: state C, head on 0, right of the head [0] (1 b)* 1 1 then blank.
 * Its left part L = cells from the leftmost 1 to the cell left of the head. DEPTH(L) = number of maximal runs of 1s of
 * length >= 5 in L (AGCL §3: such a run inside the counter region marks a further counter level; the plain counter
 * 11 (0000|0001)^n has depth 0).
 *   ./_build/agCQ_depth NSTEPS [W]   from the blank tape (state from env START_STATE, default A), or from C(W).
 * For every canonical configuration (AGCJ) prints "CANON step |W| maxdepth_since_previous #Cconfigs_since_previous";
 * the first time each depth value d occurs prints "NEWDEPTH d step L" (L truncated to 400 cells). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SPAN (1L << 23)
static unsigned char t[2 * SPAN];
static const int WR[6][2] = {{1,1},{1,1},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{1,1},{-1,-1},{1,-1},{-1,-1},{-1,1},{-1,0}};
static const int NS[6][2] = {{1,0},{2,4},{0,3},{1,2},{5,4},{1,-1}};
int main(int c, char **v) {
    long long N = atoll(v[1]);
    long p = SPAN, x = SPAN; int q = getenv("START_STATE") ? getenv("START_STATE")[0] - 'A' : 0;
    if (c > 2) { t[x++] = 0; t[x++] = 0; for (char *s = v[2]; *s; s++) { t[x++] = 1; t[x++] = *s == '1'; } t[x++] = 1; t[x++] = 1; q = 2; }
    long l1 = 2 * SPAN, r1 = 0;
    for (long y = SPAN; y < x; y++) if (t[y]) { if (y < l1) l1 = y; if (y > r1) r1 = y; }
    int seen[1000] = {0}; long long ncfg = 0; int maxd = 0;
    for (long long i = 1; i <= N; i++) {
        int b = t[p];
        if (NS[q][b] < 0) { printf("HALT %lld\n", i); return 0; }
        int w = WR[q][b]; t[p] = w;
        if (w) { if (p < l1) l1 = p; if (p > r1) r1 = p; }
        else { if (p == l1) { while (l1 <= r1 && !t[l1]) l1++; } if (p == r1) { while (r1 >= l1 && !t[r1]) r1--; } }
        p += MV[q][b]; q = NS[q][b];
        if (p < 16 || p > 2 * SPAN - 16) { printf("OVF %lld\n", i); return 0; }
        if (q != 2 || t[p] != 0) continue;
        long s = p + 1; if (t[s] == 0) s++;
        if (r1 < s + 1 || (r1 - s + 1) % 2) continue;
        long y; for (y = s; y < r1; y += 2) if (t[y] != 1) break;
        if (y < r1 || t[r1 - 1] != 1) continue;
        /* C-configuration */
        ncfg++;
        int d = 0, run = 0;
        for (long z = l1; z < p; z++) { if (t[z]) run++; else { if (run >= 5) d++; run = 0; } }
        if (run >= 5) d++;
        if (d > maxd) maxd = d;
        if (d < 1000 && !seen[d]) { seen[d] = 1; printf("NEWDEPTH %d %lld ", d, i); for (long z = l1; z < p && z < l1 + 400; z++) putchar('0' + t[z]); putchar('\n'); }
        if (l1 >= p && s == p + 2) { /* canonical: nothing left of the head, 0 0 follows */
            printf("CANON %lld %ld %d %lld\n", i, (r1 - s + 1) / 2 - 1, maxd, ncfg); fflush(stdout); maxd = 0; ncfg = 0; }
    }
    printf("END %lld\n", N); return 0;
}
