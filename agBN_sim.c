/* agBN_sim.c (2026-12-20, agent BN): own simulator for machine #1 1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---,
 * written from the table (no code from other agents).  One job per stdin line:
 *     <state A..F> <tape 0/1 string> <head index> <c index> <stop index>
 * The tape is blank (0) to the right of the string; the cells left of index 0 are UNKNOWN: reading one is reported as
 * "WINDOW" (this mimics an empty left window).  The run stops when the head first stands on <stop index>
 * (after at least one step), or on halt, or after CAP steps (env CAP, default 1e8).
 * Output line:  <OK|HALT|CAP|WINDOW> steps=<t> state=<s> head=<h> firstc=<t of first arrival at c, -1 none>
 *               tape=<final tape from index 0, trailing 0s trimmed> ev=<events>
 * An event is a right move from c+5:  <state><read>:<c+1..c+4>><return state>  ('*' if after the first arrival at c;
 * '?' if the run stopped before the return).  BAD=<k> counts P7/P9 departures (E0 at c+5, window 0000/0100) before
 * the first arrival at c whose return state is B, D or E (not A, C, F).
 * Machine-stepping is in C only (CLAUDE.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int MV[6][2] = {{1,-1},{-1,1},{-1,-1},{-1,1},{1,1},{-1,0}};
static const int NX[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define MAXT 400000
static char line[2*MAXT];
static unsigned char T[MAXT];
int main(void){
    long cap = getenv("CAP") ? atol(getenv("CAP")) : 100000000L;
    char st[8]; static char tp[MAXT];
    while (fgets(line, sizeof line, stdin)) {
        long h, c, stop;
        if (sscanf(line, "%7s %s %ld %ld %ld", st, tp, &h, &c, &stop) != 5) continue;
        long L = strlen(tp); if (L >= MAXT - 10) { printf("TOOLONG\n"); continue; }
        memset(T, 0, sizeof T); for (long i = 0; i < L; i++) T[i] = tp[i] - '0';
        int s = st[0] - 'A'; long t = 0, firstc = -1, hi = L; int res = 0; /* 0 ok 1 halt 2 cap 3 window */
        char ev[4096]; int evn = 0; ev[0] = 0; int pend = 0; int bad = 0; int pendp79 = 0, pendafter = 0;
        while (1) {
            if (h < 0) { res = 3; break; }
            if (h >= MAXT - 2) { res = 2; break; }
            int b = T[h];
            if (NX[s][b] < 0) { res = 1; break; }
            int ns = NX[s][b], d = MV[s][b];
            if (h == c + 5 && d == 1) {
                char w[5]; for (int i = 0; i < 4; i++) w[i] = '0' + T[c + 1 + i]; w[4] = 0;
                pendp79 = (s == 4 && b == 0 && (!strcmp(w, "0000") || !strcmp(w, "0100")));
                pendafter = firstc >= 0;
                if (evn < 4000) evn += snprintf(ev + evn, 4096 - evn, "%s%c%d:%s>", evn ? "," : "", 'A' + s, b, w);
                pend = 1;
            }
            T[h] = WR[s][b]; h += d; s = ns; t++;
            if (h > hi) hi = h;
            if (pend && h == c + 5 && d == -1) {
                if (evn < 4000) evn += snprintf(ev + evn, 4096 - evn, "%c%s", 'A' + s, pendafter ? "*" : "");
                if (pendp79 && !pendafter && (s == 1 || s == 3 || s == 4)) bad++;
                pend = 0;
            }
            if (h == c && firstc < 0) firstc = t;
            if (h == stop) break;
            if (t >= cap) { res = 2; break; }
        }
        if (pend && evn < 4000) evn += snprintf(ev + evn, 4096 - evn, "?");
        long e = hi + 2; while (e > 0 && T[e - 1] == 0) e--;
        static char out[MAXT]; for (long i = 0; i < e; i++) out[i] = '0' + T[i]; out[e] = 0;
        static const char *RN[] = {"OK", "HALT", "CAP", "WINDOW"};
        printf("%s steps=%ld state=%c head=%ld firstc=%ld BAD=%d tape=%s ev=%s\n", RN[res], t, 'A' + s, h, firstc, bad, e ? out : "-", ev);
    }
    return 0;
}
