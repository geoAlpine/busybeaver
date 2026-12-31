/* agFF_du4.c (agent FF, 2026-12-31): plain-TM check of Lemma DU-4 (tick types of T_{3m+1} by x mod 4).
 * Runs F15 from  (blank or G 0^z 1^b) | 0 1^(3m+1) 0 Z  with Z = a list of D3 digits in random states (clean for 2^(m-1)
 * ticks), until the call's return test.  A tick = an II0H event with j = 0 followed by an I(2) event (in a clean
 * calculus run these are exactly the phase starts, DQ-C).  Its type is read from L right after the I(2):
 *   1110 pushed on 0^f (f >= 1)  -> a_f ;   merged (no 0 below the pushed 111)  -> b, with the 1-run length e.
 * Checks: number of ticks = 2^(m-1); x even <-> b (e >= 6); x = 3 mod 4 <-> a_3; x = 1 mod 4 <-> a_f, f >= 6 (m >= 3);
 * and also that every f is = 0 mod 3 and every e = 0 mod 3 when b = 0 mod 3.   usage: agFF_du4 MMAX TRIALS SEED */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long ull;
static ull rng = 88172645463325252ULL;
static ull rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static const int WR[6][2] = {{1,1},{1,1},{1,0},{0,0},{9,1},{0,1}};
static const int MV[6][2] = {{+1,-1},{+1,-1},{+1,-1},{-1,+1},{0,-1},{-1,-1}};
static const int NX[6][2] = {{1,4},{2,3},{3,5},{0,3},{-1,1},{3,5}};
#define TN (1 << 16)
static unsigned char tp[TN];
int main(int argc, char **argv) {
    int mmax = argc > 1 ? atoi(argv[1]) : 10; long nt = argc > 2 ? atol(argv[2]) : 100; rng ^= (ull)(argc > 3 ? atol(argv[3]) : 1) * 0x9E3779B97F4A7C15ULL;
    long ok = 0, bad = 0, dirty = 0;
    for (long t = 0; t < nt; t++) {
        int m = 1 + (int)(rnd() % (ull)mmax), b = 3 * (int)(rnd() % 4), z = 1 + (int)(rnd() % 5), blank = (int)(rnd() % 2);
        memset(tp, 0, sizeof tp);
        int pos = 1000;
        if (!blank) { tp[pos++] = 1; pos += z; }       /* G = 1, then 0^z */
        int lo = pos;                                 /* return test: L = (below lo) 1^j */
        for (int i = 0; i < b; i++) tp[pos++] = 1;
        int hd = pos; pos += 2;                        /* marker */
        tp[pos++] = 0; for (int i = 0; i < 3 * m + 1; i++) tp[pos++] = 1; tp[pos++] = 0;
        int nd = 3 * m + 8;                            /* D3 digits: 4^nd >> 2^(m-1) ticks */
        static const char *code[4] = {"1110", "1010", "11110", "10110"};
        int borrow = 0;
        for (int i = 0; i < nd; i++) {
            int s = (int)(rnd() % 4); if (i == nd - 1 && s >= 2) s = 0;
            const char *c = code[s]; if (borrow) c++;
            for (; *c; c++) tp[pos++] = (unsigned char)(*c - '0');
            borrow = (s >= 2);
        }
        int st = 0; long long steps = 0; int ticks = 0, fail = 0, pend = 0, isdirty = 0;
        for (;;) {
            /* step to the next A0 event */
            do { int c = tp[hd]; int ns = NX[st][c]; if (ns < 0) { isdirty = 1; break; }
                 tp[hd] = (unsigned char)WR[st][c]; hd += MV[st][c]; st = ns; steps++;
                 if (hd < 10 || hd > TN - 10 || steps > 200000000LL) { isdirty = 1; break; }
            } while (!(st == 0 && tp[hd] == 0));
            if (isdirty) break;
            int y = hd;
            if (tp[y + 2] == 0 && tp[y + 3] == 0) { isdirty = 1; break; }           /* RA */
            if (tp[y + 2] == 0) {                                                     /* I(k) */
                int k = 0, i = y + 3; while (tp[i]) { i++; k++; }
                if (pend && k == 2) {  /* the tick's I(2): L after it is L + 111 0; inspect the cells below the pushed 111 */
                    int below = y - 1, f = 0; while (below > 0 && !tp[below] && f < 100) { below--; f++; }
                    int x = ++ticks; int e = 0;
                    if (f == 0) { int q = y - 1; while (tp[q]) { q--; e++; } e += 3; }
                    if (f >= 100) f = 99;   /* blank */
                    int typ = (f == 0) ? 0 : (f == 3 ? 3 : 6);
                    if (m >= 3) {
                        int want = (x % 2 == 0) ? 0 : (x % 4 == 3 ? 3 : 6);
                        if (typ != want) fail = 1;
                        if (typ == 6 && (f < 6 || f % 3)) fail = 1;
                        if (typ == 0 && (e < 6 || e % 3)) fail = 1;
                    }
                }
                pend = 0; continue;
            }
            /* R starts with 1 */
            int x = y - 1, j = 0; while (tp[x]) { x--; j++; }
            if (x < lo) break;                                                        /* the call's return test */
            int w = 0; while (x > 0 && !tp[x] && w < 3) { x--; w++; }
            if (w == 2) { isdirty = 1; break; }                                       /* RB */
            pend = (w >= 3 && j == 0);                                                /* II0H with j = 0 */
        }
        if (isdirty) { dirty++; continue; }
        if (ticks != (1 << (m - 1))) fail = 1;
        if (fail) { bad++; if (bad < 5) printf("FAIL m=%d b=%d ticks=%d\n", m, b, ticks); } else ok++;
    }
    printf("DU-4: %ld calls ok, %ld fail, %ld not clean (RA/RB/limit)\n", ok, bad, dirty);
    return 0;
}
