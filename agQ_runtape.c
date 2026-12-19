/* run the real machine from a tape file "S HEADOFFSET CELLS" until halt or CAP steps */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    const char *SPEC = "1RB1LC_0RC0RB_1LD0LA_1LE---_1LF0LA_1LA0LB"; int Wt[6][2], Mv[6][2], Sx[6][2], Hl[6][2];
    for (int q = 0; q < 6; q++) for (int k = 0; k < 2; k++) { const char *f = SPEC + q * 7 + 3 * k; Hl[q][k] = f[0] == '-'; Wt[q][k] = Hl[q][k] ? 0 : f[0] - '0'; Mv[q][k] = f[1] == 'R' ? 1 : -1; Sx[q][k] = Hl[q][k] ? 0 : f[2] - 'A'; }
    FILE *f = fopen(v[1], "r"); char sc; long ho; static char cells[1 << 22]; if (fscanf(f, " %c %ld %4194303s", &sc, &ho, cells) != 3) return 5;
    long span = 1L << 26; unsigned char *t = calloc(span, 1); long p = span / 2; long n = strlen(cells); for (long z = 0; z < n; z++) t[p - ho + z] = cells[z] - '0';
    int st = sc - 'A'; long long cap = atoll(v[2]);
    for (long long i = 0; i < cap; i++) { int x = t[p]; if (Hl[st][x]) { printf("HALT after %lld steps\n", i); return 1; } t[p] = Wt[st][x]; p += Mv[st][x]; st = Sx[st][x]; if (p < 2 || p > span - 3) { printf("tape limit\n"); return 2; } }
    printf("no halt in %lld steps\n", cap); return 0;
}
