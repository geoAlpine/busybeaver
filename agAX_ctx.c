/* agAX_ctx.c (agent AX, 2026-12-19): machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---, from the blank tape.
 * The only way to halt (read off the table): A reads 1 at p (written 0), C at p-1 reads 1, F at p-2 reads 1.  A is
 * entered from B0 or D0 at p+1 (moving left) or from E1 at p-1 (moving right, which writes 0 at p-1: no halt).  So the
 * machine halts iff some step has the head in state B or D reading 0 with the three cells to its left equal to 111.
 * This program counts, over the run, the 3-cell left contexts of every (state, read) and, every SAMPLE steps, where
 * "111" occurs left of the head (distance from the head to the nearest 111 on its left, in cells; -1 = none).
 *   ./_build/agAX_ctx STEPS [SAMPLE]
 * Output: table "state read left3 count", histogram of the nearest-111 distance (capped at 64), and the first
 * examples (EX lines: step, state, the 40 cells left of the head and the 10 right of it).
 *   cc -O2 -o _build/agAX_ctx agAX_ctx.c */
#include <stdio.h>
#include <stdlib.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define CAP (1L << 26)
static unsigned char T[CAP];
int main(int argc, char **argv) {
    long long N = atoll(argv[1]); long SAMPLE = argc > 2 ? atol(argv[2]) : 100000; int shape = getenv("SHAPE") != 0;
    long h = CAP / 2, lo = h; int st = 0; static long long cnt[6][2][8]; static long long dist[66]; static long long tok[2][100][10]; long hiT = h; int nex = 0;
    for (long long t = 0; t < N; t++) {
        int b = T[h];
        cnt[st][b][T[h - 1] * 4 + T[h - 2] * 2 + T[h - 3]]++;
        if (NX[st][b] < 0) { printf("HALT at %lld\n", t); break; }
        if (t % SAMPLE == 0) {
            /* tokens 0^p 1^q of the left part read left to right and of the right part read right to left */
            for (int side = 0; side < 2; side++) {
                long x = side ? hiT : lo, dir = side ? -1 : 1; long z = 99, p = 99, q = 0; int lastc = -1;
                if (shape) printf(side ? " | %c%d |" : "SHAPE", 'A' + st, b);
                if (side) { while (x > h && !T[x]) x--; } else { while (x < h && !T[x]) x++; }
                for (; side ? x > h : x < h; x += dir) {
                    if (T[x]) { if (!q) p = z; q++; }
                    else if (q) { tok[side][p > 99 ? 99 : p][q > 9 ? 9 : q]++; if (shape) { int c = (p > 9 ? 9 : p) * 10 + (q > 9 ? 9 : q); if (c != lastc) { if (lastc >= 0) printf(" %02d", lastc); lastc = c; } } z = 1; q = 0; }
                    else if (z != 99) z++;
                }
                if (shape) { if (lastc >= 0) printf(" %02d", lastc); printf(" cur(%ld,%ld)", z == 99 ? 99 : (q ? p : z), q); if (side) printf("\n"); }
            }
            long d = -1; for (long x = h - 1; x >= lo + 2 && x >= h - 64; x--) if (T[x] && T[x - 1] && T[x - 2]) { d = h - x; break; }
            dist[d < 0 ? 65 : d]++;
            if (d >= 0 && d <= 12 && nex < 30) { nex++; printf("EX t=%lld %c%d d=%ld ", t, 'A' + st, b, d); for (long x = h - 40; x < h; x++) putchar('0' + T[x]); printf(" [%d] ", b); for (long x = h + 1; x < h + 10; x++) putchar('0' + T[x]); printf("\n"); }
        }
        T[h] = WR[st][b]; h += MV[st][b]; st = NX[st][b]; if (h < lo) lo = h;
        if (h > hiT) hiT = h;
        if (h < 8 || h > CAP - 8) { printf("tape end\n"); break; }
    }
    for (int s = 0; s < 6; s++) for (int b = 0; b < 2; b++) for (int c = 0; c < 8; c++) if (cnt[s][b][c]) printf("CTX %c%d left(h-1,h-2,h-3)=%d%d%d %lld\n", 'A' + s, b, c >> 2, (c >> 1) & 1, c & 1, cnt[s][b][c]);
    for (int sd = 0; sd < 2; sd++) for (int p = 0; p < 100; p++) for (int q = 0; q < 10; q++) if (tok[sd][p][q]) printf("TOK %s 0^%d1^%d %lld\n", sd ? "right(rev)" : "left", p, q, tok[sd][p][q]);
    for (int d = 0; d < 66; d++) if (dist[d]) printf("DIST %d %lld\n", d == 65 ? -1 : d, dist[d]);
    return 0;
}
