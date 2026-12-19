/* agBY_step.c (agent BY, 2026-12-20): explore machine #1 from a word tape.  Plain machine steps only (no rules).
 *   TAPE="w w^k <S w ..."  (agAM_rsim / agAD_probe syntax: '<S' puts the head, in state S, on the next cell)
 *   ./_build/agBY_step [maxsteps]   prints the tape at every right->left turn in state D (as the models' "D-turns"),
 *   compressed as 001^k / 011^k runs, with the head marked, until maxsteps or until the head leaves the
 *   written region by more than WIN cells (default 0 = never).  env: ALL=1 prints every step, NTURN=k stops after k turns. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SPAN 2000000
static unsigned char t[2 * SPAN];
static void comp(long a, long b) {   /* print cells [a,b) greedily compressed into 001^k / 011^k runs (k >= 2) */
    for (long x = a; x < b;) {
        int done = 0;
        for (int q = 0; q < 2 && !done; q++) { const char *w = q ? "011" : "001"; long k = 0;
            while (x + 3 * k + 3 <= b && t[x + 3 * k] == w[0] - '0' && t[x + 3 * k + 1] == w[1] - '0' && t[x + 3 * k + 2] == w[2] - '0') k++;
            if (k >= 2) { printf(" %s^%ld", w, k); x += 3 * k; done = 1; } }
        if (!done) { printf(" %d", t[x]); x++; }
    }
}
static void show(long lo, long hi, long head, int st, long long step) {
    long f = lo; while (f < head && !t[f]) f++;
    long l = hi; while (l > head && !t[l]) l--;
    printf("%lld:", step); comp(f, head); printf(" <%c", 'A' + st); comp(head, l + 1); printf("\n");
}
int main(int argc, char **argv) {
    static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}}, D[6][2] = {{1,-1},{-1,1},{-1,-1},{-1,1},{1,1},{-1,0}}, S[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
    long long maxs = argc > 1 ? atoll(argv[1]) : 1000;
    char *ss = strdup(getenv("TAPE") ? getenv("TAPE") : ""); long j = SPAN, p = -1; int st = 0;
    for (char *tk = strtok(ss, " "); tk; tk = strtok(0, " ")) { if (tk[0] == '<') { st = tk[1] - 'A'; p = j; continue; }
        char *ee = strchr(tk, '^'); long nn = 1; if (ee) { *ee = 0; nn = atol(ee + 1); } for (long u = 0; u < nn; u++) for (char *q = tk; *q; q++) t[j++] = *q - '0'; }
    if (p < 0) p = j;
    long lo = SPAN, hi = j > p ? j : p; int all = getenv("ALL") != 0; long nturn = getenv("NTURN") ? atol(getenv("NTURN")) : -1; long turns = 0; int pd = 1;
    show(lo, hi, p, st, 0);
    for (long long s = 1; s <= maxs; s++) {
        int b = t[p]; if (S[st][b] < 0) { printf("HALT at %lld\n", s); return 0; }
        int d = D[st][b]; int turn = (st == 3 && d < 0 && pd > 0); pd = d;
        t[p] = W[st][b]; p += d; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (all || turn) { show(lo, hi, p, st, s); if (turn && ++turns == nturn) return 0; }
    }
    return 0;
}
