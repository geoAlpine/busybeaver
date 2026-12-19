/* agAY_zpre.c (agent AY, 2026-12-19): exhaustive check of the "first Z" predecessor lemma (AGAY §2, Lemma Z) for machine #1
 * 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Z = a configuration with the head in B or D reading 0 and T[h-3] = T[h-2] = 1.
 * env TARGET=1 checks P1 (A0/E0 with T[h-5..h-4]=11, T[h-2..h-1]=00), TARGET=2 checks P3 (E1 with T[h-4..h-3]=11) instead of Z.
 * Enumerates every window configuration c0 (18 cells, head at cell 10, any state, any cells; cells outside the window are
 * never visited within DEPTH <= 4 steps since |move| = 1 per step and 8 - 4 - 3 >= 0), runs DEPTH steps, and for every run
 * c0 -> c1 -> ... -> cD with cD in Z and c1 .. c(D-1) not in Z and no halt, records the step types of the last steps
 * (state, read, move of c(D-1), c(D-2), ...) as a pattern.  c0 may be any (also unreachable) configuration, so c1.. are
 * configurations that really have a predecessor; the claim is checked for histories of length DEPTH-1 >= 3.
 * Prints the distinct last-3-step patterns, with the cells T[h-3..h+1] of cD's left context at time c(D-3).
 *   cc -O2 -o _build/agAY_zpre agAY_zpre.c ; ./_build/agAY_zpre */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static int tgt;   /* env TARGET: 0 = Z (default), 1 = P1, 2 = P3 */
static int isZ(int st, int h, const int *T) {
    if (tgt == 1) return (st == 0 || st == 4) && T[h] == 0 && T[h - 5] && T[h - 4] && !T[h - 2] && !T[h - 1];
    if (tgt == 2) return st == 4 && T[h] == 1 && T[h - 4] && T[h - 3];
    return (st == 1 || st == 3) && T[h] == 0 && T[h - 3] && T[h - 2]; }
static char seen[1 << 22]; 
int main(void) {
    const int D = 4, W = 18; tgt = getenv("TARGET") ? atoi(getenv("TARGET")) : 0;
    long nrun = 0, nz = 0;
    for (int st0 = 0; st0 < 6; st0++) for (int m = 0; m < (1 << W); m++) {
        int T[18]; for (int i = 0; i < W; i++) T[i] = (m >> i) & 1;
        int h = 10, st = st0; int hs[8], ss[8], rs[8]; int ok = 1;
        for (int s = 0; s < D; s++) {
            int b = T[h]; hs[s] = h; ss[s] = st; rs[s] = b;
            if (s >= 1 && isZ(st, h, T)) { ok = 0; break; }
            int nx = NX[st][b]; if (nx < 0) { ok = 0; break; }
            T[h] = WR[st][b]; h += MV[st][b]; st = nx;
        }
        if (!ok) continue; nrun++;
        if (!isZ(st, h, T)) continue; nz++;
        /* pattern: last 3 steps (state, read, position relative to the final head) */
        int key = 0; for (int s = D - 3; s < D; s++) key = key * 128 + ss[s] * 16 + rs[s] * 8 + (hs[s] - h + 4);
        if (!seen[key]) { seen[key] = 1;
            printf("Z at final h; last 3 steps:");
            for (int s = D - 3; s < D; s++) printf(" %c%d@%+d", 'A' + ss[s], rs[s], hs[s] - h);
            printf("  -> %c%d\n", 'A' + st, T[h]); }
    }
    printf("runs %ld, runs ending in a first Z after >= 3 non-Z steps: %ld\n", nrun, nz);
}
