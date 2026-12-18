/* cert_check.c (2026-12-18, bear): independent checker of a forward closed-language certificate for a
 * 6-state 2-symbol Turing machine.  Deliberately small: every condition is spelled out here, and nothing is
 * trusted from the search program that produced the certificate.
 *
 * A configuration (tape with finitely many 1s, head position, state) is written as a word
 *        u  h(f,b)  v        u, v in {0,1}*,  h(f,b) = "head in state f reading symbol b"
 * for any padding of the tape with 0s on both sides.  Letters: 0 -> '0', 1 -> '1', 2 + 2f + b -> h(f,b).
 *
 * Certificate: a complete DFA over these 14 letters (states 0..n-1, start 0).  K = the words it accepts.
 * The checker verifies
 *   (C1) init:      h(A,0) is accepted                                         (blank tape, state A)
 *        or, if the file has a line "START t" after n:  the checker itself runs the machine t steps from the
 *        blank tape, requires that it does not halt in those t steps, and requires that the word of the
 *        configuration reached (cells from min(first 1, head) to max(last 1, head)) is accepted
 *   (C2) left pad:  delta(0,'0') == 0               => w in K  <=>  0w in K
 *   (C3) right pad: for every state X reachable by {0,1}* h {0,1}*:  X accepting => delta(X,'0') accepting
 *                                                   => w in K  =>  w0 in K   (w well formed)
 *   (C4) closure:   for every p reachable from 0 by {0,1}* and every machine rule
 *        (f,b) -> write c, move R, state g:  for x in {0,1}:  L01(p.h(f,b).x)  <=  L01(p.c.h(g,x))
 *        (f,b) -> write c, move L, state g:  for x in {0,1}:  L01(p.x.h(f,b))  <=  L01(p.h(g,x).c)
 *        where L01(q) = { v in {0,1}* : delta(q, v) accepting }  and  <= is set inclusion
 *   (C5) no halt:   for every p reachable by {0,1}* and every halting (f,b):  L01(p.h(f,b)) is empty
 *
 * Soundness (why C1-C5 imply that the machine never halts from the blank tape): let R = the configurations
 * that have at least one well-formed word in K.  C1: the initial configuration (or, with START t, the
 * configuration after t steps, the steps before it being run here without a halt) is in R.  Take c in R with word
 * w = u h(f,b) v in K.  By C2 and C3 we may pad w with a 0 on the side the head moves to, so the neighbour
 * cell x is present in the word; C4 (with p = delta(0,u), u in {0,1}*) then gives a word of the successor
 * configuration in K.  So R contains every configuration reached from the blank tape.  C5: no word of a
 * halting configuration (head on a halting (f,b)) is in K, so no reached configuration is halting.
 *
 * Inclusion L01(X) <= L01(Y) is computed exactly as the greatest fixpoint of
 *        X <= Y  iff  (X accepting => Y accepting)  and  delta(X,0) <= delta(Y,0)  and  delta(X,1) <= delta(Y,1)
 *
 * Certificate file format (text):  SPEC on the first line (bbchallenge notation), then "n", optionally a line
 *   "START t", then n lines
 *   "<accepting 0/1> <14 successor states>"   (letters in the order 0, 1, h(A,0), h(A,1), ..., h(F,1)).
 *
 *   cc -O2 -o _build/cert_check cert_check.c
 *   ./_build/cert_check CERTFILE        -> prints PASS or FAIL <condition and witness>; exit 0 only on PASS
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NL 14
static int n, acc[1 << 16], dl[1 << 16][NL];
static int W[6][2], MV[6][2], NX[6][2], HALT[6][2];
static unsigned char *incl;   /* incl[X*n+Y] = 1 iff L01(X) <= L01(Y) */

static int H(int f, int b) { return 2 + 2 * f + b; }

static int fail(const char *what) { printf("FAIL %s\n", what); return 1; }

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: cert_check CERTFILE\n"); return 2; }
    FILE *F = fopen(argv[1], "r");
    if (!F) { perror("open"); return 2; }
    char spec[128];
    if (fscanf(F, "%127s %d", spec, &n) != 2 || n < 1 || n > (1 << 16)) return fail("format: header");
    if (strlen(spec) != 41) return fail("format: spec length");
    for (int f = 0; f < 5; f++) if (spec[7 * f + 6] != '_') return fail("format: spec separators");   /* audit J */
    for (int f = 0; f < 6; f++)
        for (int b = 0; b < 2; b++) {
            const char *t = spec + 7 * f + 3 * b;
            if (t[0] == '-') { HALT[f][b] = 1; continue; }
            if ((t[0] != '0' && t[0] != '1') || (t[1] != 'L' && t[1] != 'R') || t[2] < 'A' || t[2] > 'F')
                return fail("format: spec letters");
            HALT[f][b] = 0; W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A';
        }
    long long startT = 0;
    { long pos = ftell(F); char w[16]; if (fscanf(F, "%15s", w) == 1 && !strcmp(w, "START")) { if (fscanf(F, "%lld", &startT) != 1 || startT < 0) return fail("format: START"); } else fseek(F, pos, SEEK_SET); }
    for (int q = 0; q < n; q++) {
        if (fscanf(F, "%d", &acc[q]) != 1 || (acc[q] != 0 && acc[q] != 1)) return fail("format: accepting flag");
        for (int a = 0; a < NL; a++)
            if (fscanf(F, "%d", &dl[q][a]) != 1 || dl[q][a] < 0 || dl[q][a] >= n) return fail("format: transition");
    }
    { char extra[8]; if (fscanf(F, "%7s", extra) == 1) return fail("format: trailing text after the rows"); }   /* audit J */
    fclose(F);

    /* reachability: P0 = states reachable from 0 by {0,1}*;  P1 = reachable by {0,1}* h {0,1}* */
    unsigned char *P0 = calloc(n, 1), *P1 = calloc(n, 1);
    int *stack = malloc(sizeof(int) * n), sp = 0;
    P0[0] = 1; stack[sp++] = 0;
    while (sp) { int q = stack[--sp]; for (int a = 0; a < 2; a++) { int r = dl[q][a]; if (!P0[r]) { P0[r] = 1; stack[sp++] = r; } } }
    for (int q = 0; q < n; q++) if (P0[q]) for (int a = 2; a < NL; a++) { int r = dl[q][a]; if (!P1[r]) { P1[r] = 1; stack[sp++] = r; } }
    while (sp) { int q = stack[--sp]; for (int a = 0; a < 2; a++) { int r = dl[q][a]; if (!P1[r]) { P1[r] = 1; stack[sp++] = r; } } }

    /* inclusion relation over {0,1}-suffixes: greatest fixpoint */
    incl = malloc((size_t)n * n);
    if (!incl || !P0 || !P1 || !stack) return fail("out of memory");
    for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) incl[(size_t)x * n + y] = !(acc[x] && !acc[y]);
    for (int changed = 1; changed;) {
        changed = 0;
        for (int x = 0; x < n; x++) for (int y = 0; y < n; y++) {
            size_t k = (size_t)x * n + y;
            if (incl[k] && !(incl[(size_t)dl[x][0] * n + dl[y][0]] && incl[(size_t)dl[x][1] * n + dl[y][1]])) { incl[k] = 0; changed = 1; }
        }
    }
    /* states with a nonempty {0,1}-language: can reach an accepting state by {0,1}* */
    unsigned char *live = calloc(n, 1);
    for (int q = 0; q < n; q++) live[q] = acc[q];
    for (int changed = 1; changed;) {
        changed = 0;
        for (int q = 0; q < n; q++) if (!live[q] && (live[dl[q][0]] || live[dl[q][1]])) { live[q] = 1; changed = 1; }
    }

    /* C1 */
    if (startT == 0) { if (!acc[dl[0][H(0, 0)]]) return fail("C1 init: h(A,0) not accepted"); }
    else {
        long S = 1L << 24; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
        if (!tp) return fail("C1 start: out of memory");
        for (long long i = 0; i < startT; i++) {
            int b = tp[p];
            if (HALT[st][b]) return fail("C1 start: the machine halts before step START");
            tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b];
            if (p < lo) lo = p;
            if (p > hi) hi = p;
            if (p < 1 || p > 2 * S - 2) return fail("C1 start: tape too small for START");
        }
        long a = lo, b = hi; while (a < p && !tp[a]) a++; while (b > p && !tp[b]) b--;
        int q = 0; for (long u = a; u <= b; u++) q = dl[q][u == p ? H(st, tp[u]) : tp[u]];
        if (!acc[q]) return fail("C1 start: the configuration after START steps is not accepted");
        free(tp);
    }
    /* C2 */
    if (dl[0][0] != 0) return fail("C2 left pad: delta(start,'0') != start");
    /* C3 */
    for (int x = 0; x < n; x++)
        if (P1[x] && acc[x] && !acc[dl[x][0]]) { printf("FAIL C3 right pad at state %d\n", x); return 1; }
    /* C4, C5 */
    for (int p = 0; p < n; p++) {
        if (!P0[p]) continue;
        for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
            if (HALT[f][b]) {
                if (live[dl[p][H(f, b)]]) { printf("FAIL C5 halting %c%d reachable in K from prefix state %d\n", 'A' + f, b, p); return 1; }
                continue;
            }
            int c = W[f][b], g = NX[f][b];
            for (int x = 0; x < 2; x++) {
                int X, Y;
                if (MV[f][b] > 0) { X = dl[dl[p][H(f, b)]][x]; Y = dl[dl[p][c]][H(g, x)]; }
                else              { X = dl[dl[p][x]][H(f, b)]; Y = dl[dl[p][H(g, x)]][c]; }
                if (!incl[(size_t)X * n + Y]) {
                    printf("FAIL C4 rule %c%d (x=%d) at prefix state %d: L(%d) not <= L(%d)\n", 'A' + f, b, x, p, X, Y);
                    return 1;
                }
            }
        }
    }
    if (startT) printf("PASS %s n=%d START %lld\n", spec, n, startT); else printf("PASS %s n=%d\n", spec, n);
    return 0;
}
