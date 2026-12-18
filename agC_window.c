/* agC_window.c (agent C, 2026-12-18): product of a tape DFA (tape_regex.py format) with a register of the last
 * k symbols read.  Same language, more states, so that cert_search2's TAPE mode can pop the last cell exactly.
 * Reachable part only; state 0 = (start, 0^k) and it loops on 0 when the input start does.
 *   ./agC_window AFILE k OUTFILE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    FILE *F = fopen(v[1], "r"); int m, k = atoi(v[2]); if (!F || fscanf(F, "%d", &m) != 1) return 2;
    static char line[1 << 16]; if (!fgets(line, sizeof line, F) || !fgets(line, sizeof line, F)) return 2;
    int *acc = calloc(m, sizeof(int)); { char *p = line; for (;;) { char *e; long x = strtol(p, &e, 10); if (e == p) break; acc[x] = 1; p = e; } }
    int (*A)[2] = malloc(sizeof(int[2]) * m); for (int i = 0; i < m; i++) if (fscanf(F, "%d %d", &A[i][0], &A[i][1]) != 2) return 2;
    int K = 1 << k, N = m * K; int *id = malloc(sizeof(int) * N); for (int i = 0; i < N; i++) id[i] = -1;
    int *q = malloc(sizeof(int) * N), nq = 0; id[0] = 0; q[nq++] = 0;
    int (*D)[2] = malloc(sizeof(int[2]) * N);
    for (int i = 0; i < nq; i++) { int a = q[i] / K, w = q[i] % K;
        for (int x = 0; x < 2; x++) { int s = A[a][x] * K + (((w << 1) | x) & (K - 1)); if (id[s] < 0) { id[s] = nq; q[nq++] = s; } D[i][x] = id[s]; } }
    FILE *O = fopen(v[3], "w"); fprintf(O, "%d\n", nq);
    for (int i = 0; i < nq; i++) if (acc[q[i] / K]) fprintf(O, "%d ", i); fprintf(O, "\n");
    for (int i = 0; i < nq; i++) fprintf(O, "%d %d\n", D[i][0], D[i][1]);
    fclose(O); printf("%d states (A %d, k %d)\n", nq, m, k); return 0;
}
