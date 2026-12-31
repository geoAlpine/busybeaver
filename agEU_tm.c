/* agEU_tm.c (agent EU, 2026-12-31): plain-TM audit of AGER Lemma ER-A and Theorem ER-1 (F3 parity in a DW-3 tail).
 * Independent of the macro engines: runs the F15 transition table cell by cell and classifies A0 events by reading
 * the tape (I: R = 0 1..; RA: R = 0 0..; R = 1..: II1 / II0 / RB by the cells below L's top 1-run).
 * Marker convention (AGDF): an A0 event is state A reading 0 at y; L = cells < y, R = cells >= y+2.
 * mode a: ER-A.  Tape: [P = 111 000] | 0 11 0 Z'  .  Return: L = P 1^j, R starts 1.  Check value 4 and head of W.
 * mode t: ER-1.  Tape: [P = 111 000] 1^b | 0 1^(3m) 0 Y .  Return: L = P 1^j, R starts 1 (value b+3m+3 expected).
 *         phase-1 test: first A0 event with L = P 1^(c1+3) 0, c1 = b+3m-1: F3 holds iff R starts with 1.
 *         counts RA and RB events strictly before the return; "clean tail" = 0 RA and exactly 1 RB.
 * Words: g = enc(random digit list D3.s / D4 / D7 / D10) + blank (AGDU encoding, borrows), r = random bits + blank.
 * EXT (I(1) on L ending "1 0" with R = 0 1 0 then blank, and its two RAs) is counted separately and treated as a tick.
 * env NDMAX (max digits, default 20), MMAX (max m, default 4).
 * usage: agEU_tm a|t g|r NTRIAL SEED [allowdirty]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TN (1 << 20)
#define OFF 64
static unsigned char tp[TN]; static int hmax = 8192; static int badraw_tr; static long badraw_clean; static long extclean, f3ext[2][2];
static unsigned long long rng;
static unsigned long long rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
/* F15 1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF ; states 0..5 = A..F ; write, move(+1 R / -1 L), next ; -1 halt */
static const int W_[6][2] = {{1,1},{1,1},{1,0},{0,0},{-1,1},{0,1}};
static const int M_[6][2] = {{1,-1},{1,-1},{1,-1},{-1,1},{0,-1},{-1,-1}};
static const int N_[6][2] = {{1,4},{2,3},{3,5},{0,3},{-1,1},{3,5}};
static int wb[TN]; static int wk;
static void put(int b, int k) { for (int i = 0; i < k; i++) wb[wk++] = b; }
static void enc_list(int nd) {   /* random digit list, encoded right to left so borrows are easy */
    int t[64], p[64], s[64];
    for (int i = 0; i < nd; i++) { int r = rnd() % 10; if (r < 7) { t[i] = 3; p[i] = 3; s[i] = rnd() % 4; }
        else { t[i] = 1; p[i] = (r == 7) ? 4 : (r == 8 ? 7 : 10); s[i] = rnd() % 2; } }
    static int tmp[TN]; int n = 0;   /* tmp holds enc(rest) */
    for (int i = nd - 1; i >= 0; i--) {
        int d[64], k = 0;
        if (t[i] == 3) { if (s[i] == 0) { d[k++]=1; d[k++]=1; d[k++]=1; d[k++]=0; }
            else if (s[i] == 1) { d[k++]=1; d[k++]=0; d[k++]=1; d[k++]=0; }
            else if (s[i] == 2) { d[k++]=1; d[k++]=1; d[k++]=1; d[k++]=1; d[k++]=0; }
            else { d[k++]=1; d[k++]=0; d[k++]=1; d[k++]=1; d[k++]=0; } }
        else { if (s[i] == 1) { for (int q = 0; q < p[i] + 2; q++) d[k++] = 1; d[k++] = 0; }
            else { d[k++]=1; d[k++]=0; for (int q = 0; q < p[i]; q++) d[k++] = 1; d[k++] = 0; } }
        int borrow = (t[i] == 3 && s[i] >= 2);
        int st = borrow ? 1 : 0; if (n == 0) st = 0;
        memmove(tmp + k, tmp + st, sizeof(int) * (n - st)); n = n - st + k;
        memcpy(tmp, d, sizeof(int) * k);
    }
    for (int i = 0; i < n; i++) wb[wk++] = tmp[i];
}
static void rand_bits(int len) { for (int i = 0; i < len; i++) wb[wk++] = rnd() & 1; }
/* classify A0 event at y: 0 I, 1 RA, 2 II1, 3 II0, 4 RB */
static int cls(int y, int lo) {
    if (tp[y + 2] == 0) return tp[y + 3] ? 0 : 1;
    int x = y - 1; while (x >= lo && tp[x]) x--;           /* skip top 1-run */
    if (x < lo) return 3;                                   /* blank below: II0 */
    /* tp[x] = 0 */
    if (x - 1 < lo || tp[x - 1] == 0) { if (x - 2 < lo || tp[x - 2] == 0) return 3; return 4; }
    return 2;
}
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage\n"); return 1; }
    char mode = argv[1][0], wm = argv[2][0]; long nt = atol(argv[3]);
    rng = 0x9E3779B97F4A7C15ULL ^ (strtoull(argv[4], 0, 10) * 0x2545F4914F6CDD1DULL); for (int i = 0; i < 5; i++) rnd();
    int allowdirty = argc > 5 ? atoi(argv[5]) : 0; int ndmax = getenv("NDMAX") ? atoi(getenv("NDMAX")) : 20;
    long st_clean = 0, st_dirty = 0, st_other = 0, viol = 0, valbad = 0;
    long f3[2][2][2] = {{{0}}};   /* [clean?][head(Y) is 10?][F3 holds?] */
    long rethead[2][2] = {{0}}; long nophase = 0;
    for (long tr = 0; tr < nt; tr++) {
        memset(tp, 0, (hmax + 64 < TN ? hmax + 64 : TN)); hmax = 8192;
        int pos = OFF; int lo = OFF;
        tp[pos++] = 1; tp[pos++] = 1; tp[pos++] = 1; tp[pos++] = 0; tp[pos++] = 0; tp[pos++] = 0;
        int Pend = pos; int b = 0, m = 0;
        if (mode == 't') { b = 3 * (1 + rnd() % 3); m = 1 + rnd() % (getenv("MMAX") ? atoi(getenv("MMAX")) : 4); for (int i = 0; i < b; i++) tp[pos++] = 1; }
        int y = pos; tp[pos++] = 0; tp[pos++] = 0;   /* marker */
        tp[pos++] = 0;
        int k = (mode == 'a') ? 2 : 3 * m; for (int i = 0; i < k; i++) tp[pos++] = 1; tp[pos++] = 0;
        wk = 0; int Ystart = pos;
        if (mode == 'a') { if (wm == 'g') { enc_list(1 + rnd() % 12); /* Z' = tl enc */ memmove(wb, wb + 1, sizeof(int) * (wk - 1)); wk--; }
                           else rand_bits(1 + rnd() % 40); }
        else { do { wk = 0; if (wm == 'g') enc_list(2 + rnd() % ndmax); else { wb[wk++] = 1; rand_bits(2 + rnd() % 60); } } while (wk < 2 || wb[0] != 1); }
        for (int i = 0; i < wk; i++) tp[pos++] = wb[i];
        if (pos > hmax) hmax = pos;
        int headY10 = (mode == 't') ? (wb[1] == 0) : (wb[0] == 1);
        /* run */
        int h = y, s = 0; long steps = 0; int nra = 0, nrb = 0, a1 = 0, fail = 0, phase = -1;
        int c1 = b + 3 * m - 1; int first = 1; badraw_tr = 0; int rb4ok = 0; int extp = 0, next_ = 0;
        for (;;) {
            if (h < lo + 1 || h > TN - 8 || steps > 50000000) { fail = 1; break; }
            if (s == 0 && tp[h] == 0) {
                if (!first) {
                    /* return test: L = P 1^j */
                    int j = h - Pend, allone = 1; for (int x = Pend; x < h; x++) if (!tp[x]) { allone = 0; break; }
                    if (allone && j >= 0 && tp[h + 2] == 1) {
                        int val = j + 2; int expv = (mode == 'a') ? 4 : b + 3 * m + 3;
                        int clean = (nra == 0 && nrb == (mode == 't' ? 1 : 0) && (mode == 'a' || rb4ok));
                        if (mode == 'a') {
                            if (!clean) { st_dirty++; break; }
                            st_clean++; badraw_clean += badraw_tr;
                            if (val != 4) valbad++;
                            int wh10 = (tp[h + 3] == 1 && tp[h + 4] == 0);
                            /* ER-A: W head 10 iff Z' starts with 1 */
                            if (wh10 != headY10) viol++;
                        } else {
                            if (clean) st_clean++; else st_dirty++; if (clean && next_) extclean++; if (clean && next_) f3ext[headY10][phase > 0]++;
                            if (clean && val != expv) valbad++;
                            if (phase < 0) nophase++;
                            else f3[clean][headY10][phase]++;
                            int wh10 = (tp[h + 3] == 1 && tp[h + 4] == 0);
                            rethead[clean][wh10]++;
                        }
                        break;
                    }
                    if (mode == 't' && phase < 0 && h - Pend == c1 + 4) {
                        int ok = 1; for (int x = Pend; x < h - 1; x++) if (!tp[x]) { ok = 0; break; }
                        if (ok && tp[h - 1] == 0) phase = (tp[h + 2] == 1);
                    }
                }
                first = 0;
                int c = cls(h, lo);
                if (c == 0 && tp[h-1] == 0 && tp[h-2] == 1) { int kk = 0; while (tp[h+3+kk]) kk++; if (kk >= 5 && kk % 3 == 2) badraw_tr = 1; }
                if (c == 0 && tp[h-1] == 0 && tp[h-2] == 1 && tp[h+3] == 1 && tp[h+4] == 0) { int bl = 1; for (int q = h + 5; q <= hmax + 2; q++) if (tp[q]) { bl = 0; break; } if (bl) extp = 2; }
                if (c == 1 && extp > 0) { extp--; next_++; } else if (c == 1) nra++; else if (c == 4) { nrb++; if (mode == 't') { int x = h - 1; while (tp[x]) x--; int ok = (tp[x] == 0 && tp[x-1] == 0 && x - 2 - Pend + 1 == b + 3); for (int q = Pend; q <= x - 2 && ok; q++) if (!tp[q]) ok = 0; if (ok && nrb == 1) rb4ok = 1; } }
                if (!allowdirty && (nra > 0 || next_ > 0 || nrb > (mode == 't' ? 1 : 0))) { st_dirty++; fail = 2; break; }
            }
            int r = tp[h]; int nw = W_[s][r];
            if (nw < 0) { fail = 3; break; }
            if (s == 0 && r == 1) a1++;
            tp[h] = nw; h += M_[s][r]; if (h > hmax) hmax = h; s = N_[s][r]; steps++;
        }
        if (fail == 1 || fail == 3) st_other++;
    }
    printf("clean trials with a raw read of p = 2 mod 3, p >= 5 (calculus-BAD, machine-clean): %ld\n", badraw_clean);
    printf("mode %c words %c trials %ld: clean %ld dirty %ld other(abort/halt) %ld | ER-A violations %ld | value!=law %ld\n",
           mode, wm, nt, st_clean, st_dirty, st_other, viol, valbad);
    if (mode == 't') {
        for (int c = 1; c >= 0; c--) for (int hy = 1; hy >= 0; hy--)
            printf("  %s tails, head(Y)=%s: F3 holds %ld, F3 fails %ld\n", c ? "clean" : "dirty", hy ? "10" : "11",
                   f3[c][hy][1], f3[c][hy][0]);
        printf("  clean tails containing an EXT: %ld; head(Y)=10: F3 holds %ld fails %ld; head(Y)=11: holds %ld fails %ld\n", extclean, f3ext[1][1], f3ext[1][0], f3ext[0][1], f3ext[0][0]);
        printf("  returned word head: clean 10:%ld 11:%ld ; dirty 10:%ld 11:%ld ; returns with no phase-1 event seen %ld\n",
               rethead[1][1], rethead[1][0], rethead[0][1], rethead[0][0], nophase);
    }
    return 0;
}
