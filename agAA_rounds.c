/* agAA_rounds.c (agent AA, 2026-12-19): machine #1 from the BLANK tape: print every ROUND START, i.e. the first
 * configuration "$ A | w" (A at the left end, no 1 left of it, reading 0) after the head has been within 12 cells of
 * the right end of the tape.  w is tokenised: maximal pieces "0 1^h" are printed as h (h = 0 for a lone 0), runs of
 * equal tokens as h*n.  Also prints HOME records (D on a new right record, as agY_m1home) as "HOME a k.. r".
 *   ./_build/agAA_rounds MAXSTEPS [MAXTOK]  */
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    int W[6][2], D[6][2], S[6][2], H[6][2];
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    long long MX = atoll(v[1]); int maxtok = c > 2 ? atoi(v[2]) : 1000000;
    long span = 1L << 26; unsigned char *t = calloc(2 * span, 1);
    long lo = span, p = span, hi = span; int st = 0, nearR = 0; long first1 = span + 1;
    for (long long i = 0; i < MX; i++) {
        int x = t[p]; if (H[st][x]) { printf("HALT %lld\n", i); return 0; }
        if (p >= hi - 12) nearR = 1;
        if (nearR && st == 0 && x == 0 && p < first1) {
            long f = p; while (!t[f]) f++; if (f > hi) f = p;
            nearR = 0; long l = hi; while (l > p && !t[l]) l--;
            printf("%lld R:", i); int nt = 0;
            long q = p + 1; int prev = -1, cnt = 0;
            while (q <= l + 1) {   /* token: one 0 then 1^h */
                long h = 0; q++; while (q <= l && t[q]) { h++; q++; }
                if (h == prev) cnt++; else { if (prev >= 0 && nt < maxtok) { if (cnt > 1) printf(" %d*%d", prev, cnt); else printf(" %d", prev); nt++; } prev = (int)h; cnt = 1; }
            }
            if (prev >= 0) { if (cnt > 1) printf(" %d*%d", prev, cnt); else printf(" %d", prev); }
            printf("\n");
        }
        t[p] = W[st][x]; p += D[st][x]; st = S[st][x]; if (p > hi) hi = p; if (p < lo) lo = p;
        if (t[p - D[st][x] * 0] && 0) {}
        if (W[S[st][x]][0] && 0) {}
        { long pp = p - (D[st][x]); (void)pp; }
        if (p - 1 >= 0) { if (t[p - (p > lo ? 0 : 0)] ) {} }
        /* maintain first1 */
        if (first1 > p - 1 && t[p - 1]) first1 = p - 1;
        if (first1 > p + 1 && t[p + 1]) first1 = p + 1;
        while (first1 <= hi && !t[first1]) first1++;
        if (lo < 2 || hi > 2 * span - 2) { printf("OVF\n"); return 0; }
    }
}
