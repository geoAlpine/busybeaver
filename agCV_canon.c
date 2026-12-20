/* agCV_canon.c (agent CV, 2026-12-20): which canonical configurations C(W) (AGCJ §2, W in E) violate (S) before their
 * first return?  Runs F09's table from C(W) until the first later canonical configuration (canonical test as agCQ_lemE.c),
 * and reports the first non-standard KK0 step (C reads 0 at p, (p-2,p-1)=(1,0), cells p+1..p+4 != 1 0 1 0), with its type
 * (D1 = walk ended with C on a 0-run of length 2 [PC]; D0 = walk of length 1 onto a 0-run of length 4 [PA]; F0 = after E [PB]).
 *   agCV_canon LMAX N        all W in E with |W| <= LMAX: one line per W: "W ok steps W'" | "W SFAIL type step" | "W LIMIT"
 *   agCV_canon - N < Wfile   the same for the listed W */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SPAN (1L << 22)
static unsigned char t[2 * SPAN];
static const int WR[6][2] = {{1,1},{1,1},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{1,1},{-1,-1},{1,-1},{-1,-1},{-1,1},{-1,0}};
static const int NS[6][2] = {{1,0},{2,4},{0,3},{1,2},{5,4},{1,-1}};
static char out[1 << 20];
static int canon(long p, long hi) {
    if (t[p] != 0 || t[p + 1] != 0) return 0;
    long r = hi; while (r > p && t[r] == 0) r--;
    long len = r - (p + 2) + 1; if (len < 2 || len % 2) return 0;
    long m = 0;
    for (long x = p + 2; x <= r; x += 2) { if (t[x] != 1) return 0; out[m++] = t[x + 1] ? '1' : '.'; }
    if (out[m - 1] != '1') return 0;
    out[m - 1] = 0; return 1;
}
static long long NST; static char cur[1<<16];
static void one(void){
    memset(t + SPAN - 400000, 0, 800000 + 2*strlen(cur)+16);
    long p = SPAN, x = SPAN; t[x++] = 0; t[x++] = 0;
    for (const char *c = cur; *c; c++) { t[x++] = 1; t[x++] = *c == '1'; }
    t[x++] = 1; t[x++] = 1; long hi = x - 1, lo = p;
    int q = 2, pq = -1; long nleft = 0;
    for (long long i = 0; i < NST; i++) {
        int b = t[p];
        if (i > 0 && q == 2 && nleft == 0 && canon(p, hi)) { printf("%s ok %lld %s\n", cur, i, out); return; }
        if (q == 2 && b == 0 && t[p-2] == 1 && t[p-1] == 0 && !(t[p+1]==1&&t[p+2]==0&&t[p+3]==1&&t[p+4]==0)) {
            printf("%s SFAIL %s %lld\n", cur, pq==3? (t[p+1]==0?"D1":"?") : pq==1 ? (t[p+2]==0?"D0":"F0") : "?", i); return; }
        if (NS[q][b] < 0) { printf("%s HALT %lld\n", cur, i); return; }
        int wv = WR[q][b]; t[p] = wv;
        if (MV[q][b] > 0) nleft += wv; else nleft -= t[p - 1];
        p += MV[q][b]; pq = q; q = NS[q][b];
        if (p > hi) hi = p; if (p < lo) lo = p;
        if (p < SPAN - 399000 || p > SPAN + 399000) { printf("%s OVF\n", cur); return; }
    }
    printf("%s LIMIT\n", cur);
}
static void gen(int pos, int L) {
    if (pos == L) { cur[pos] = 0; one(); return; }
    cur[pos] = '.'; gen(pos + 1, L);
    if (pos + 2 <= L) { cur[pos] = '1'; cur[pos + 1] = '1'; gen(pos + 2, L); }
}
int main(int c, char **v) {
    NST = atoll(v[2]);
    if (!strcmp(v[1], "-")) { while (fgets(cur, sizeof cur, stdin)) { cur[strcspn(cur, "\n")] = 0; one(); fflush(stdout);} return 0; }
    int LM = atoi(v[1]); for (int L = 0; L <= LM; L++) gen(0, L);
    return 0;
}
