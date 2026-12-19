/* agBT_after.c -- agent BT, 2026-12-20. Machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.
 * Finite check: what a life can do after its first excursion (the E1 departure from c+5 at the end of the RA pair
 * A0@c B1@c+1 D1@c+2 E0@c+3 D1@c+4 E1@c+5, which leaves c..c+5 = 100100).  Abstraction as in AGBA (N5): during an
 * excursion cells <= c+5 are fixed; a return is a left move c+6 -> c+5 in one of A, B, C, D, F (E is never entered by a
 * left move); every return is allowed at every excursion point.  The life ends when the head reaches c.
 * For each return state r of the E1 excursion it explores all configurations (state, head in c+1..c+5, cells c+1..c+5)
 * and reports whether a P7 (E0 at c+5, c+1..c+4 = 0000) or P9 (0100) departure, a Z/P1/P3 event with the head at
 * c+2..c+4 (AGBA's danger offsets; the unknown cell c-2 is never counted as 1: only a P1 test at h = c+3 reads it, and the
 * C/D/F continuations below have no A0/E0 step at c+3 -- see AGBT section 1), or a halt is reachable.
 * Cell c is 1 (written by A0@c) and c-1 is 1 (birth); both are fixed during the life (the head never reaches c before
 * the end).  Prints, per r: reachable departures (state,read,window), and whether the life can end. */
#include <stdio.h>
#include <string.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static unsigned char seen[6][8][64];
static int dep[6][2][16], ends, halts, p79, dz;
static void go(int st, int h, int cells) { /* cells bit i = cell c+i, i=0..5 ; c-1 = 1 always */
    for (;;) {
        if (h == 0) { ends = 1; return; }
        if (seen[st][h][cells & 63]) return; seen[st][h][cells & 63] = 1;
        int b = (cells >> h) & 1;
        if (NX[st][b] < 0) { halts = 1; return; }
        /* danger events with head in c+2..c+4 (AGBA offsets): Z = B/D read 0 with T[h-3]=T[h-2]=1; P1 = A0/E0 with
           T[h-5]T[h-4]=11, T[h-2]=T[h-1]=0; P3 = E1 with T[h-4]T[h-3]=11.  T[c-1] = 1. */
        int full = (cells << 1) | 1; /* bit j = cell c-1+j */
#define CL(k) (((k) < -1) ? -1 : ((full >> ((k) + 1)) & 1))
        if (h >= 2 && h <= 4) {
            if ((st == 1 || st == 3) && b == 0 && CL(h - 3) == 1 && CL(h - 2) == 1) dz |= 1;
            if ((st == 0 || st == 4) && b == 0 && CL(h - 5) == 1 && CL(h - 4) == 1 && CL(h - 2) == 0 && CL(h - 1) == 0) dz |= 2;
            if (st == 4 && b == 1 && CL(h - 4) == 1 && CL(h - 3) == 1) dz |= 4;
        }
        int nc = (cells & ~(1 << h)) | (WR[st][b] << h);
        int m = MV[st][b];
        if (h == 5 && m > 0) { int win = (nc >> 1) & 15; dep[st][b][win] = 1;
            if (st == 4 && b == 0 && (win == 0 || win == 2)) p79 = 1; /* window bits: bit0=c+1 .. bit3=c+4; 0100 -> c+2=1 -> bit1 */
            const int rs[5] = {0, 1, 2, 3, 5};
            for (int i = 0; i < 5; i++) go(rs[i], 5, nc);
            return; }
        cells = nc; h += m; st = NX[st][b];
    }
}
int main(void) {
    const int rs[5] = {0, 1, 2, 3, 5};
    int base = 0x01 | (0 << 1) | (0 << 2) | (1 << 3) | (0 << 4) | (0 << 5); /* 100100 */
    for (int i = 0; i < 5; i++) {
        memset(seen, 0, sizeof seen); memset(dep, 0, sizeof dep); ends = halts = p79 = dz = 0;
        go(rs[i], 5, base);
        printf("E1 return %c: life can end %d, halt reachable %d, P7/P9 reachable %d, danger %d; departures:", "ABCDEF"[rs[i]], ends, halts, p79, dz);
        for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) for (int w = 0; w < 16; w++) if (dep[s][b][w])
            printf(" %c%d:%d%d%d%d", "ABCDEF"[s], b, w & 1, (w >> 1) & 1, (w >> 2) & 1, (w >> 3) & 1);
        printf("\n");
    }
    return 0;
}
