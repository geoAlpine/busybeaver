/* agFF_trace.c (agent FF, 2026-12-31): F15 A0-event tracer that prints the macro APPLY line of each event,
 * used to write the instance rules of agFF_lemmas.rule (the rules are then checked by rule_check, not by this program).
 * usage: agFF_trace LCELLS RCELLS NEV      L written far end first (cells below are blank), the marker "00" is inserted
 *        between L and R, state A on the first marker cell.
 * Event classes (from the macro windows of agDQ_calc / agDF_macro):
 *   R = 0 1^k 0 ...      -> I(k)        APPLY MAC_I n:=k-1
 *   R = 0 0 ...          -> RA
 *   R = 1..., L top 1^j, then a 0-run w:  w = 1 -> II1 (APPLY MAC_II1 n:=j), w = 2 -> RB, w >= 3 or blank -> II0H n:=j
 * The program also prints the face run below an RB / RA chain start, for choosing the episode rule by hand. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,1},{1,1},{1,0},{0,0},{9,1},{0,1}};
static const int MV[6][2] = {{+1,-1},{+1,-1},{+1,-1},{-1,+1},{0,-1},{-1,-1}};
static const int NX[6][2] = {{1,4},{2,3},{3,5},{0,3},{-1,1},{3,5}};
#define TN (1 << 20)
static unsigned char tp[TN];
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agFF_trace LCELLS RCELLS NEV\n"); return 1; }
    int base = 1 << 19, pos = base, hd, st = 0; long long steps = 0;
    for (const char *q = argv[1]; *q; q++) tp[pos++] = (unsigned char)(*q - '0');
    hd = pos; pos += 2; for (const char *q = argv[2]; *q; q++) tp[pos++] = (unsigned char)(*q - '0');
    int nev = atoi(argv[3]); long long last = 0;
    for (int e = 0; e < nev; e++) {
        /* at an A0 event */
        int y = hd, k = 0;
        if (tp[y + 1] != 0) { printf("# EV %d: second marker cell is 1 (not a macro event)\n", e); }
        char line[256];
        if (tp[y + 2] == 0 && tp[y + 3] == 1) { int i = y + 3; while (tp[i]) { i++; k++; } snprintf(line, sizeof line, "APPLY MAC_I n:=%d", k - 1); }
        else if (tp[y + 2] == 0) snprintf(line, sizeof line, "# RA");
        else {
            int x = y - 1, j = 0; while (x > base - 2 && tp[x]) { x--; j++; }
            int w = 0; while (x >= base - 4 && !tp[x] && w < 4) { x--; w++; }
            if (x < base - 4) w = 99;     /* blank */
            if (w == 1) snprintf(line, sizeof line, "APPLY MAC_II1 n:=%d", j);
            else if (w == 2) { int f = 0; while (tp[x]) { x--; f++; } snprintf(line, sizeof line, "# RB j=%d face=%d", j, f); }
            else snprintf(line, sizeof line, "APPLY II0H n:=%d", j);
        }
        printf("%-28s # EV %d t=%lld (+%lld)  L top:", line, e, steps, steps - last); last = steps;
        { int i = y - 1, c = 0; while (i > base && c < 8) { int b = tp[i], r = 0; while (i > base - 1 && tp[i] == b) { i--; r++; } printf(" %c%d", b ? '1' : '0', r); c++; } }
        printf("  R:"); { int i = y + 2, c = 0, end = pos + 4; while (i < end && c < 10) { int b = tp[i], r = 0; while (i < end + 64 && tp[i] == b) { i++; r++; } printf(" %c%d", b ? '1' : '0', r); c++; } }
        printf("\n");
        /* step to the next A0 event */
        do {
            int c = tp[hd]; int ns = NX[st][c]; if (ns < 0) { printf("# HALT\n"); return 0; }
            tp[hd] = (unsigned char)WR[st][c]; hd += MV[st][c]; st = ns; steps++;
            if (hd <= 4 || hd >= TN - 4 || steps > 100000000LL) { printf("# LIMIT\n"); return 0; }
        } while (!(st == 0 && tp[hd] == 0));
    }
    return 0;
}
