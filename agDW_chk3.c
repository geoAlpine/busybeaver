/* agDW_chk3.c (agent DW, 2026-12-31): computed check of Lemma DW-3 (the n = 3m call on a base 1^b, b >= 1):
 *     Phi^b(3m, X)  =  (b + 3m + 3,  T_{3m+4}(X)),  with exactly one RB event, whose face is the run 1^(b+3).
 * and of Lemma DW-G (any base b):  Phi^b(3m+1, X) = (b + 3m + 4, T_{3m+1}(X)).
 * Method: plain TM runs (F15) from  0^inf 1^b [A] 0 0 0 1^n 0 X 0^inf  to the first A0 event whose L is one 1-run
 * (blank to its left) and whose R starts with 1 (the call's return, AGDQ).  The reference T_{3m+4}(X) is the run from
 * 0^inf [A] 0 0 0 1^(3m+4) 0 X.  X is a random digit-grammar word (AGDU DU-2: D3 states 0..3, D_p p in {4,7,10}
 * states 0/1) with a long D3 tail so that no tick reaches the end.  Prints counts; any mismatch is printed.
 * usage: agDW_chk3 SEED TRIALS MAXM MAXB   (m in 1..MAXM, b in 2..MAXB+1) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *M = "1RB1LE_1RC1LD_1RD0LF_0LA0RD_---1LB_0LD1LF";
static int wr[6][2], mv[6][2], nx[6][2];
#define NC (1 << 21)
static unsigned char tp[NC];
static unsigned long long rs = 88172645463325252ULL;
static unsigned rnd(unsigned n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs % n); }
/* build X as a cell string; returns length */
static int enc(char *out, int K) {
    /* digits right to left so that borrow states can take tl(enc rest) */
    static char buf[2][200000]; int cur = 0; buf[0][0] = 0; int len = 0;
    for (int d = 0; d < K; d++) {
        int last = (d == 0);               /* rightmost digit: plain D3 state 0 */
        int kind = last ? 0 : rnd(10);      /* 0..6: D3, 7..9: D_p */
        char *rest = buf[cur], *o = buf[1 - cur]; int rl = len, ol = 0;
        if (kind < 7) {
            int s = last ? 0 : rnd(4);
            if (rl == 0 && s >= 2) s = 0;
            const char *pat = s == 0 ? "1110" : s == 1 ? "1010" : s == 2 ? "11110" : "10110";
            int pl = strlen(pat); memcpy(o, pat, pl); ol = pl;
            if (s >= 2) { memcpy(o + ol, rest + 1, rl - 1); ol += rl - 1; } else { memcpy(o + ol, rest, rl); ol += rl; }
        } else {
            int p = kind == 7 ? 4 : kind == 8 ? 7 : 10; int s = rnd(2);
            if (s) { for (int i = 0; i < p + 2; i++) o[ol++] = '1'; o[ol++] = '0'; }
            else { o[ol++] = '1'; o[ol++] = '0'; for (int i = 0; i < p; i++) o[ol++] = '1'; o[ol++] = '0'; }
            memcpy(o + ol, rest, rl); ol += rl;
        }
        cur = 1 - cur; len = ol;
    }
    memcpy(out, buf[cur], len); out[len] = 0; return len;
}
/* run; returns value j+2 or -1; word after the first 1 of R into w; counts RB events and records faces */
static int nrb, faces[16];
static long run(int b, int n, const char *X, char *w) {
    memset(tp, 0, NC);
    long base = 1000, h = base + b; for (int i = 0; i < b; i++) tp[base + i] = 1;
    long x = h + 2; tp[x++] = 0; for (int i = 0; i < n; i++) tp[x++] = 1; tp[x++] = 0;
    for (const char *p = X; *p; p++) tp[x++] = *p - '0';
    long hi = x;
    int q = 0; long t = 0; nrb = 0;
    while (t < 200000000L) {
        int r = tp[h];
        if (q == 0 && r == 0 && t > 0) {
            /* L = cells [lo, h): one 1-run with blank left? */
            long j = 0; while (tp[h - 1 - j]) j++;
            int blankleft = 1; for (long y = h - 1 - j; y >= base - 2; y--) if (tp[y]) { blankleft = 0; break; }
            if (tp[h + 2] == 1 && blankleft) {
                long k = 0; long e = hi + 8; while (e > h + 3 && !tp[e - 1]) e--;
                for (long y = h + 3; y < e; y++) w[k++] = '0' + tp[y]; w[k] = 0;
                return j + 2;
            }
            /* RB: R starts 1, L ends 1 0 0 1^j */
            if (tp[h + 2] == 1 && !tp[h - 1 - j] && !tp[h - 2 - j] && tp[h - 3 - j]) {
                long f = 0; while (tp[h - 3 - j - f]) f++;
                if (nrb < 16) faces[nrb] = (int)f; nrb++;
            }
        }
        if (nx[q][r] < 0) return -2;
        tp[h] = wr[q][r]; h += mv[q][r]; q = nx[q][r]; t++;
        if (h + 3 > hi) hi = h + 3;
        if (h < 10 || h > NC - 10) return -3;
    }
    return -1;
}
int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: agDW_chk3 SEED TRIALS MAXM MAXB\n"); return 1; }
    for (int q = 0; q < 6; q++) for (int r = 0; r < 2; r++) {
        const char *p = M + 7 * q + 3 * r;
        if (p[2] == '-') { nx[q][r] = -1; continue; }
        wr[q][r] = p[0] - '0'; mv[q][r] = p[1] == 'R' ? 1 : -1; nx[q][r] = p[2] - 'A';
    }
    rs += strtoull(argv[1], 0, 10) * 2654435761ULL;
    long T = atol(argv[2]); int MAXM = atoi(argv[3]), MAXB = atoi(argv[4]);
    static char X[200000], w1[400000], w2[400000];
    long ok3 = 0, okG = 0, bad = 0, skip = 0, rbok = 0;
    for (long tr = 0; tr < T; tr++) {
        int m = 1 + rnd(MAXM), b = 2 + rnd(MAXB);  /* DW-3 needs b >= 2: for b = 1 the RB4 leaves base 0 */
        int K = 4 * m + 8 + rnd(10);
        enc(X, K);
        if (X[0] != '1') { skip++; continue; }
        long ref = run(0, 3 * m + 4, X, w2); int nrb0 = nrb;
        if (ref < 0 || nrb0) { skip++; continue; }      /* reference not clean (tick reached the end) */
        long v = run(b, 3 * m, X, w1);
        int good = (v == b + 3 * m + 3) && !strcmp(w1, w2) && nrb == 1 && faces[0] == b + 3;
        if (good) ok3++; else { bad++; if (bad < 10) printf("DW3 MISMATCH m=%d b=%d v=%ld (want %d) nrb=%d face=%d same=%d\n", m, b, v, b + 3 * m + 3, nrb, nrb ? faces[0] : -1, !strcmp(w1, w2)); }
        if (nrb == 1 && faces[0] == b + 3) rbok++;
        /* DW-G: base b, n = 3m+1 against base 0 */
        long r0 = run(0, 3 * m + 1, X, w2); int c0 = nrb;
        long rb = run(b, 3 * m + 1, X, w1);
        if (r0 >= 0 && !c0) { if (rb == r0 + b && !strcmp(w1, w2) && nrb == 0) okG++; else { bad++; if (bad < 10) printf("DWG MISMATCH m=%d b=%d\n", m, b); } }
    }
    printf("DW3 identical %ld  DWG identical %ld  mismatches %ld  skipped(ref not clean) %ld\n", ok3, okG, bad, skip);
    return 0;
}
