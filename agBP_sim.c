/* agBP_sim.c (2026-12-20, agent BP): independent simulator for the audit AGBP of AGBN's F1/F2 (Pi) lives of machine #1
 * 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---.  Written from the machine table only (no agBN/agBK/agBI code read or reused).
 * stdin: one job per line  "<id> <tape>"  where tape = cells c-1, c, c+1, ... (blank after).  Start: state A on c.
 * Runs until the head first arrives at c-1.  Reading c-2 (left of the window) is reported as LEFT.
 * Output per job: "<id> END <state> <tape from c-1, trailing 0s removed> FC <state at first arrival at c> EV <events>"
 *   events: every right move from c+5: <state><read>:<cells c+1..c+4>><state after the next arrival at c+5 from c+6>,
 *   with '*' if after the first arrival at c.  "BAD" is printed if a P7/P9 (E0, 0000/0100) return before the
 *   first arrival at c is not A.  Step cap 2e9 (reported as CAP). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* table: state A..F, read 0/1 -> write, move (+1 R, -1 L), next (-1 halt) */
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define T 1000000
static unsigned char tp[T];
int main(void) {
    static char line[1 << 20], ev[1 << 16];
    while (fgets(line, sizeof line, stdin)) {
        char id[256], tape[1 << 19];
        if (sscanf(line, "%255s %524287s", id, tape) != 2) continue;
        memset(tp, 0, sizeof tp);
        long base = 10, L = strlen(tape);           /* cell c-1 at index base */
        for (long i = 0; i < L; i++) tp[base + i] = tape[i] - '0';
        long c = base + 1, h = c, hi = base + L; int st = 0; long steps = 0; int fc = -1, bad = 0, left = 0, halted = 0;
        int pend = 0; char pbuf[32]; int pidx = 0; int pafter = 0; ev[0] = 0;
        int isP = 0;
        while (1) {
            if (h == c - 2 || h < 1) { left = 1; break; }
            if (h >= T - 2) { left = 2; break; }
            int b = tp[h];
            if (NX[st][b] < 0) { halted = 1; break; }
            int ns = NX[st][b]; long nh = h + MV[st][b];
            if (h == c + 5 && MV[st][b] > 0) {   /* departure from c+5 */
                char w[5]; for (int k = 0; k < 4; k++) w[k] = '0' + tp[c + 1 + k]; w[4] = 0;
                snprintf(pbuf, sizeof pbuf, "%c%d:%s>", 'A' + st, b, w); pend = 1; pafter = fc >= 0;
                isP = (st == 4 && b == 0 && (!strcmp(w, "0000") || !strcmp(w, "0100")));
            }
            tp[h] = WR[st][b]; st = ns; h = nh; steps++;
            if (h > hi) hi = h;
            if (pend && h == c + 5) {           /* arrival at c+5: from c+6 (a departure always goes to c+6) */
                pidx += snprintf(ev + pidx, sizeof ev - pidx, "%s%s%c%s", pidx ? "," : "", pbuf, 'A' + st, pafter ? "*" : "");
                if (isP && !pafter && st != 0) bad = 1;
                pend = 0;
            }
            if (h == c && fc < 0) fc = st;
            if (h == c - 1) break;
            if (steps > 2000000000L) { left = 3; break; }
        }
        if (pend) { pidx += snprintf(ev + pidx, sizeof ev - pidx, "%s%sNONE%s", pidx ? "," : "", pbuf, pafter ? "*" : ""); if (isP && !pafter) bad = 1; }
        long e = hi; while (e > c - 1 && tp[e] == 0) e--;
        printf("%s END %c ", id, halted ? 'H' : 'A' + st);
        for (long i = c - 1; i <= e; i++) putchar('0' + tp[i]);
        printf(" FC %c STEPS %ld EV %s%s%s\n", fc >= 0 ? 'A' + fc : '-', steps, ev, bad ? " BAD" : "", left == 1 ? " LEFT" : left == 2 ? " RIGHT" : left == 3 ? " CAP" : "");
    }
    return 0;
}
