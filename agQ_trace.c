/* agQ_trace.c (agent Q): print every step (state, head, window) of the real machine from a tape string.
 *   ./agQ_trace LEFT RIGHT STATE STEPS   (head on RIGHT[0]; LEFT ends just left of the head) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC = "1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB";
int main(int c, char **v) {
    int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = SPEC + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    long span = 1 << 20; unsigned char *t = calloc(2 * span, 1); long p = span;
    const char *L = v[1], *R = v[2]; int st = v[3][0] - 'A'; long long N = atoll(v[4]);
    int nl = strlen(L), nr = strlen(R); for (int i = 0; i < nl; i++) t[p - nl + i] = L[i] - '0'; for (int i = 0; i < nr; i++) t[p + i] = R[i] - '0';
    long lo = p - nl - 3, hi = p + nr + 3;
    for (long long i = 0; i <= N; i++) {
        if (p - 2 < lo) lo = p - 2; if (p + 2 > hi) hi = p + 2;
        printf("%5lld %c ", i, 'A' + st); for (long z = lo; z <= hi; z++) { if (z == p) putchar('['); putchar(48 + t[z]); if (z == p) putchar(']'); } putchar('\n');
        int x = t[p]; if (Hl[st][x]) { printf("HALT\n"); return 1; }
        t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x];
    }
    return 0;
}
