/* en_nfa.h (agent EN): the cell-level NFA N of R-words.  Grammar G_R (left to right, blank after the end):
 *   word   := digit* W            (phase F: the first cell of the next digit is present)
 *   F-digits: D3.0 1110 ->F, D3.1 1010 ->F, D3.2 11110 ->B, D3.3 10110 ->B,
 *             D_p.1 1^(p+2) 0 ->F and D_p.0 1 0 1^p 0 ->F for p >= 3, p = 0 or 1 (mod 3)
 *             (p = 1 mod 3: AGDU's digits; p = 0 mod 3: the Omega digits of AGEC/AGEI)
 *   B-digits (phase B: the first cell was borrowed): each F-digit without its first 1; in addition the borrowed
 *             D3.0 and D3.1 (full or borrowed) may themselves borrow (->B): the Delta pairs of AGEH/AGEI
 *   W (EH-4): blank, 1, 11, 11011, 10011, 1101011, 1001011; in phase B without their first 1.
 * Start states: F, B; J0 = one extra leading 1 then F or B (J0F, J0B separately).                                 */
static int EXTRA; static int qJ, qJF, qJB;
#define CH1 8
static void chain(int start, int *c) { c[0] = start; for (int i = 1; i <= CH1; i++) { c[i] = newq(); tr(c[i - 1], 1, c[i]); } tr(c[CH1], 1, c[CH1 - 2]); }
static int qE;
static int okp(long p) { return p >= 3 && (p % 3 == 0 || p % 3 == 1); }
static void build(void) {
    NQ = 0; FLAG = 0;
    qF = newq(); qB = newq();
    int a[CH1 + 1], b[CH1 + 1];
    chain(qF, a); chain(qB, b);
    tr(a[3], 0, qF); tr(a[3], 0, qB); tr(a[4], 0, qB);   /* D3.0 may also borrow (Delta) */
    for (int l = 5; l <= CH1; l++) if (okp(l - 2)) tr(a[l], 0, qF);
    tr(b[2], 0, qF); tr(b[2], 0, qB); tr(b[3], 0, qB);
    for (int l = 4; l <= CH1; l++) if (okp(l - 1)) tr(b[l], 0, qF);
    int v = newq(), bv = newq(); tr(a[1], 0, v); tr(qB, 0, bv);
    int w[CH1 + 1], x[CH1 + 1]; chain(v, w); chain(bv, x);
    tr(w[1], 0, qF); tr(w[1], 0, qB); tr(w[2], 0, qB);   /* D3.1 may also borrow (Delta) */ for (int p = 3; p <= CH1; p++) if (okp(p)) tr(w[p], 0, qF);
    tr(x[1], 0, qF); tr(x[1], 0, qB); tr(x[2], 0, qB); for (int p = 3; p <= CH1; p++) if (okp(p)) tr(x[p], 0, qF);
    qE = newq(); FLAG |= 1ULL << qE;
    FLAG |= 1ULL << qF; FLAG |= 1ULL << a[1]; FLAG |= 1ULL << a[2];
    path(a[2], "011", qE); path(v, "011", qE); path(a[2], "01011", qE); path(v, "01011", qE);
    FLAG |= 1ULL << qB; FLAG |= 1ULL << b[1];
    path(b[1], "011", qE); path(bv, "011", qE); path(b[1], "01011", qE); path(bv, "01011", qE);
    qJ = newq(); tr(qJ, 1, qF); tr(qJ, 1, qB);
    qJF = newq(); tr(qJF, 1, qF); qJB = newq(); tr(qJB, 1, qB);
    if (NQ > 64) { printf("NFA too large %d\n", NQ); exit(3); }
    (void)EXTRA;
}
