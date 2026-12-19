/* agBI_life.c (2026-12-20, agent BI, audit of AGBE/AGBG): independent life simulator for machine #1
 *   1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---
 * Written from the machine table only (no agBE_/agBG_ code).
 *
 * stdin, one job per line:   <id> <cidx> <tape>
 *   tape  = cells (0/1) from the leftmost context cell; blank (0) beyond both ends;
 *   cidx  = index of cell c in tape; the head starts at c in state A.
 * The run stops when the head first stands on c-1 (the end of the rule chains), or after CAP steps (env CAP,
 * default 2e9), or at a halt.
 * stdout, one line per job:
 *   <id> end=<L|CAP|HALT> steps=<t> firstc=<t of first arrival at c, -1 if none> fin=<state> tape=<cells c-1..last 1>
 *        ev=<list>
 *   ev lists, in time order, every excursion from c+5 (a step at c+5 that moves right) and its return (the next
 *   arrival at c+5 from c+6):  <t>:<state><read>:<c+1..c+4 before the step>><return state>   (return '-' if the run
 *   stopped first).  A '*' after the event marks a departure that happened after the first arrival at c.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* state A..F = 0..5; [state][read] */
static const int WR[6][2] = {{1, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 0}, {1, -1}};
static const int MV[6][2] = {{1, -1}, {-1, 1}, {-1, -1}, {-1, 1}, {1, 1}, {-1, 0}};
static const int NS[6][2] = {{1, 2}, {0, 3}, {1, 5}, {0, 4}, {3, 0}, {3, -1}};

int main(void) {
    long long cap = getenv("CAP") ? atoll(getenv("CAP")) : 2000000000LL;
    static char line[1 << 20];
    const long SZ = 1L << 22;
    unsigned char *tp = malloc(SZ);
    char *ev = malloc(1 << 20);
    while (fgets(line, sizeof line, stdin)) {
        char id[256], ts[1 << 19]; long cidx;
        if (sscanf(line, "%255s %ld %524287s", id, &cidx, ts) != 3) continue;
        memset(tp, 0, SZ);
        long base = SZ / 4, n = strlen(ts);
        for (long i = 0; i < n; i++) tp[base + i] = ts[i] - '0';
        long c = base + cidx, h = c; int st = 0;
        long long t = 0, firstc = -1; int pending = 0; size_t el = 0; ev[0] = 0;
        const char *end = "CAP";
        long hi = base + n;
        while (t < cap) {
            if (h < c) { end = "L"; break; }
            int b = tp[h];
            if (NS[st][b] < 0) { end = "HALT"; break; }
            if (h == c + 5 && MV[st][b] > 0) {   /* excursion from c+5 */
                if (pending) { el += sprintf(ev + el, ">?"); }
                el += sprintf(ev + el, " %lld:%c%d:%d%d%d%d%s", t, 'A' + st, b, tp[c + 1], tp[c + 2], tp[c + 3], tp[c + 4], firstc >= 0 ? "*" : "");
                pending = 1;
            }
            tp[h] = WR[st][b]; int ns = NS[st][b]; long nh = h + MV[st][b];
            if (nh == c + 5 && h == c + 6) { if (pending) { el += sprintf(ev + el, ">%c", 'A' + ns); pending = 0; } else el += sprintf(ev + el, " ?ret%c", 'A' + ns); }
            h = nh; st = ns; t++;
            if (h == c && firstc < 0) firstc = t;
            if (h > hi) hi = h;
            if (h < 2 || h > SZ - 2 || el > (1 << 20) - 200) { end = "OOB"; break; }
        }
        if (pending) el += sprintf(ev + el, ">-");
        long last = hi + 2; while (last > c - 1 && !tp[last]) last--;
        printf("%s end=%s steps=%lld firstc=%lld fin=%c tape=", id, end, t, firstc, 'A' + st);
        for (long i = c - 1; i <= last; i++) putchar('0' + tp[i]);
        printf(" ev=%s\n", ev);
    }
    return 0;
}
