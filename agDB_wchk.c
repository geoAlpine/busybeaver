/* agDB_wchk.c (agent DB, 2026-12-20): exhaustive small-window cross-checks of the hand lemmas of AGDB §2-§3.
 * Machines: F13 = 1RB1LB_1RC1LE_1RD0LF_0LA0RD_---1LD_0LD1LF, F15 = 1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF.
 * For every start state q (A..F), every window of W=2R+1 cells (head in the middle), run up to TMAX steps while the
 * head stays in the window (cells outside are never read).  Checks:
 *  (H13) every E0 step of F13 at time i>=2 is preceded by B1 (i-1) and A1 (i-2) whose left cells were (c(y-2),c(y-1)) = (0,1);
 *        an E0 at time i<2 is counted as "start".
 *  (H15) every E0 step of F15 at time i>=1 is preceded by A1 (i-1) with c(y-1)=0.
 *  (B0)  in both machines, every B step at time i>=2 preceded by A0 (i-1) and D0 (i-2) reads 0.
 *  (EQ)  lockstep F13 vs F15 from the same configuration, start state in {A,C,D,F}: as long as every A1 of F13 has
 *        (c(y-2),c(y-1)) = (1,1), the two runs make identical writes and moves, the states agree at every step except the
 *        two middle steps of each A1 chain (F13 B,E vs F15 E,B), and neither halts.  Stops at the first A1 with another
 *        left side (counted), or when the window is left.  Start A reading 0 with a 1 to its right is excluded
 *        (such an A was not entered by D0, which always leaves 0 to the right of A).
 *  (DFA) start F13 in D at p reading 0 or 1 ("D entered by a left move"): the run until the first A0, D1, E0 or
 *        B0-after-A1 equals the prediction of the leftward-reading automaton of AGDB §3.
 * Usage: agDB_wchk R TMAX */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int wr[2][6][2], mv[2][6][2], nx[2][6][2];
static void parse(int m, const char *s) {
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = s + q * 7 + r * 3;
        if (p[0] == '-') { nx[m][q][r] = -1; continue; }
        wr[m][q][r] = p[0] - '0'; mv[m][q][r] = p[1] == 'R' ? 1 : -1; nx[m][q][r] = p[2] - 'A';
    }
}
enum { A, B, C, D, E, F };
int main(int argc, char **argv) {
    int R = atoi(argv[1]), TMAX = atoi(argv[2]), W = 2 * R + 1;
    parse(0, "1RB1LB_1RC1LE_1RD0LF_0LA0RD_---1LD_0LD1LF");
    parse(1, "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF");
    long bad = 0, nE0[2] = {0, 0}, nE0start[2] = {0, 0}, nB = 0, eqstop = 0, eqruns = 0, eqchains = 0, eqesc = 0, dfa = 0, dfabad = 0;
    int tp[64], tq[64];
    for (int m = 0; m < 2; m++) for (int q0 = 0; q0 < 6; q0++) for (long w = 0; w < (1L << W); w++) {
        for (int i = 0; i < W; i++) tp[i] = (w >> i) & 1;
        int h = R, q = q0; int hq[256], hr[256], hl1[256], hl2[256];
        for (int t = 0; t < TMAX; t++) {
            if (h < 0 || h >= W) break;
            int r = tp[h];
            hq[t] = q; hr[t] = r; hl1[t] = h >= 1 ? tp[h - 1] : -1; hl2[t] = h >= 2 ? tp[h - 2] : -1;
            if (q == E && r == 0) {
                nE0[m]++;
                if (m == 0) {
                    if (t < 2) nE0start[m]++;
                    else if (!(hq[t-1] == B && hr[t-1] == 1 && hq[t-2] == A && hr[t-2] == 1 && hl1[t-2] == 1 && hl2[t-2] == 0)) { bad++; printf("H13 fail q0=%c w=%lx t=%d\n", 'A'+q0, w, t); }
                } else {
                    if (t < 1) nE0start[m]++;
                    else if (!(hq[t-1] == A && hr[t-1] == 1 && hl1[t-1] == 0)) { bad++; printf("H15 fail q0=%c w=%lx t=%d\n", 'A'+q0, w, t); }
                }
                break;
            }
            if (q == B && t >= 2 && hq[t-1] == A && hr[t-1] == 0 && hq[t-2] == D && hr[t-2] == 0) { nB++; if (r != 0) { bad++; printf("B0 fail m=%d q0=%c w=%lx t=%d\n", m, 'A'+q0, w, t); } }
            tp[h] = wr[m][q][r]; int nq = nx[m][q][r]; h += mv[m][q][r]; q = nq;
        }
    }
    /* EQ */
    int qs[4] = {A, C, D, F};
    for (int k = 0; k < 4; k++) for (long w = 0; w < (1L << W); w++) {
        int t0[64], t1[64];
        for (int i = 0; i < W; i++) t0[i] = t1[i] = (w >> i) & 1;
        if (qs[k] == A && t0[R] == 0 && t0[R + 1] == 1) continue; /* start A0 then B1: A not entered by D0 (excluded, see doc) */
        int h0 = R, h1 = R, q0 = qs[k], q1 = qs[k]; eqruns++;
        int t = 0;
        while (t < TMAX) {
            if (h0 < 0 || h0 >= W) { eqesc++; break; }
            if (h0 != h1 || q0 != q1) { bad++; printf("EQ state/head mismatch k=%d w=%lx t=%d\n", k, w, t); break; }
            int r = t0[h0];
            if (r != t1[h1]) { bad++; printf("EQ tape mismatch\n"); break; }
            if (q0 == A && r == 1) {
                if (h0 < 2) { eqesc++; break; }
                if (!(t0[h0-1] == 1 && t0[h0-2] == 1)) { eqstop++; break; }
                /* three steps each */
                int ok = 1;
                for (int s = 0; s < 3; s++) {
                    if (h0 < 0 || h0 >= W || h1 < 0 || h1 >= W) { ok = 0; break; }
                    int a = t0[h0], b = t1[h1];
                    if (nx[0][q0][a] < 0 || nx[1][q1][b] < 0) { bad++; printf("EQ halt in chain\n"); ok = 0; break; }
                    t0[h0] = wr[0][q0][a]; int n0 = nx[0][q0][a]; h0 += mv[0][q0][a]; q0 = n0;
                    t1[h1] = wr[1][q1][b]; int n1 = nx[1][q1][b]; h1 += mv[1][q1][b]; q1 = n1;
                }
                if (!ok) break;
                for (int i = 0; i < W; i++) if (t0[i] != t1[i]) { bad++; printf("EQ chain tape mismatch\n"); break; }
                eqchains++; t += 3; continue;
            }
            if (nx[0][q0][r] < 0 || nx[1][q1][r] < 0) { bad++; printf("EQ halt k=%d w=%lx t=%d q=%c\n", k, w, t, 'A'+q0); break; }
            if (wr[0][q0][r] != wr[1][q1][r] || mv[0][q0][r] != mv[1][q1][r] || nx[0][q0][r] != nx[1][q1][r]) {
                bad++; printf("EQ transition mismatch k=%d w=%lx t=%d %c%d\n", k, w, t, 'A'+q0, r); break; }
            t0[h0] = wr[0][q0][r]; t1[h1] = t0[h0]; int n = nx[0][q0][r]; h0 += mv[0][q0][r]; h1 = h0; q0 = q1 = n; t++;
        }
    }
    /* DFA: start F13 in D at p; predict from leftward reading */
    for (long w = 0; w < (1L << W); w++) {
        int tpp[64]; for (int i = 0; i < W; i++) tpp[i] = (w >> i) & 1;
        /* prediction */
        char pred[256] = ""; int pl = 0; int pos = R; int st = 0; /* 0=D',1=A',2=X1,3=X2 */
        int done = 0;
        while (!done) {
            if (pos < 0) { pl = -1; break; }
            int c = tpp[pos];
            switch (st) {
            case 0: pl += sprintf(pred + pl, c ? "D1" : "D0"); if (c) done = 1; else st = 1; break;
            case 1: pl += sprintf(pred + pl, c ? "A1" : "A0"); if (!c) done = 1; else st = 2; break;
            case 2: pl += sprintf(pred + pl, c ? "B1" : "B0"); if (!c) done = 1; else st = 3; break;
            case 3: pl += sprintf(pred + pl, c ? "E1" : "E0"); if (!c) done = 1; else st = 0; break;
            }
            pos--;
        }
        if (pl < 0) continue;
        dfa++;
        char act[256] = ""; int al = 0; int h = R, q = D;
        for (int t = 0; t < 200; t++) {
            int r = tpp[h];
            al += sprintf(act + al, "%c%d", 'A' + q, r);
            if ((q == A && r == 0) || (q == D && r == 1) || (q == E && r == 0) || (q == B && r == 0)) break;
            tpp[h] = wr[0][q][r]; int nq = nx[0][q][r]; h += mv[0][q][r]; q = nq;
        }
        if (strcmp(act, pred)) { dfabad++; bad++; printf("DFA mismatch w=%lx pred=%s act=%s\n", w, pred, act); }
    }
    printf("R=%d TMAX=%d: E0 F13 %ld (start %ld), E0 F15 %ld (start %ld), B-after-A0-after-D0 %ld; EQ runs %ld chains %ld stopped-at-bad-A1 %ld escaped %ld; DFA cases %ld mismatches %ld; FAILURES %ld\n",
           R, TMAX, nE0[0], nE0start[0], nE0[1], nE0start[1], nB, eqruns, eqchains, eqstop, eqesc, dfa, dfabad, bad);
    return 0;
}
