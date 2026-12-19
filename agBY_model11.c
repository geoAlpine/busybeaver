/* agBY_model11.c (agent BY, 2026-12-20): agBW_model10.c + hooks for the CHAINED junctions (a nest / N0 that starts right
 * after a nest record, in state D just right of the record (001)^(z+2)): BYCNEST/BYCNEST0, BYCNCE, BYCNMH/BYCNMH0, BYCN0 of
 * agBY_rules.rule (see AGBY_2026-12-20.md).  NOBY=1 gives model10's bookkeeping.  Transitions unchanged.
 * Original header: */
/* agBW_model10.c (agent BW, 2026-12-20): agBR_model9.c + ruled(): branches with a junction RULE in agBW_rules.rule are
 * counted as ruled (see AGBW_2026-12-20.md); LINEBR=1 prints the branches of every matched line; NOMACHINE counts too.
 * Original header: */
/* agBR_model9.c (agent BR, 2026-12-20): agAU_model8.c (unchanged copy) plus the branches below, read off machine tapes
 * (AGBR_2026-12-20.md §2).  NOBR=1 switches them off (then the behaviour is agAU_model8's).
 *   Q0EH    Q0E(X)|H(x>=1) R   -> Q0E(X+2)|H(x-1) R, inner counter c-1
 *   Q0EH0E  Q0E(X)|H(0) E1(0)  -> Q0E(X)|E0(2), c-1
 *   Q0EE0   Q0E(X)|E0(y>=1)    -> Q0E(X+2)|E0(y-1), c-1
 *   Q0EE1   Q0E(X)|E1(y>=1)    -> Q0E(X+2)|E1(y-1), c-1;  Q0E(X)|E1(0) -> T2(-1, X+2), c-1
 *   JQ      Q0E(X)|H(0) L, Q0E(X)|E0(0) (L empty): a new frame of type 3 (separator 00001 right after this level's counter,
 *           which becomes c-1; no prefix); inner counter X-1, inner list L (generic nest start)
 *   M1E0    MERGE1E with no element before w: Q0E(w+t)|E0(0) (was "MERGE1E with no element before w")
 *   JQM     the counter of a JQ frame dies: the level below gets its counter c' as an element, then the inner list (one right
 *           pass); that level has no counter, and its JN1 frame dissolves: the outer list is FP (w last), a separator 1, c',
 *           the inner elements (state with sep1pos; HOME1 when the right pass reaches E1(0))
 *   SEP1    the left pass over  w 1 c' t  makes  C(w) H(c'-1) C(t+1)  (t = next element / v / first zero segment);
 *           w and c' are converted by this junction (it is the Q1(w, X+1) record of a Q0(X = c'-1) cycle)
 * Tools added: UDUMP=1 (state at the two old unknowns), TRF=1 (frames in TRACE), RESYNC=1 with TAPECMP=1 (after the last
 * model state found on the tape, print the next NRS depth-0 D-turn tapes parsed as model states), SEPQ=1 (TAPECMP also
 * renders depth-2 states in a JN1 + JQ frame), CHAINPRINT=1 (every HOME of a model chain).
 * Original header: */
/* agAE_model3.c (agent AE, 2026-12-19): agAD_model2.c extended by NESTING (a frame stack: the inner counter's tape right of
 * a junction runs the same model; when the inner counter is 0 at a left end the inner list MERGES into the outer element
 * and the ABSORPTION junction Q0 follows), see AGAE_2026-12-19.md.  Original header of agAD_model2.c:
 * machine #1, a SWEEP MODEL (left pass / left end / right pass on token lists),
 * compared with the real machine from HOME(a,k,r) (env HOMEA=a, default 0) to the next HOME.
 * stdin: lines "r k_1 .. k_m".  Prints MISMATCH lines, (VERB=1: all lines) and a SUMMARY with the unknown reasons.
 *
 * Tokens (complemented words):  C(y) = (011)^y 0111 (y >= -1, C(-1) = "1"),  H(x) = (011)^x 0,  E1(x) = (011)^x 01 (end),
 * E0(x) = (011)^x (end).   States at a D right-turn: counter c (or NONE), restored prefix P, junction:
 *   HOME (P = k, r trailing zero segments), Q1(v,j) = ..(001)^v 1 (001)^j D|Z, Q2(v,j) = ..(001)^v 0001 (001)^j D|Z,
 *   T1(v,x) = ..(001)^v 0001 (001)^x D|$, T2(v,x) = ..(001)^v 0001 (001)^x 0 D|$  (v = -1: no element before).
 * LEFT PASS: the complemented list T:
 *   HOME: C(k) C(0)^(r+1) E1(0);  Q1: C(P) C(v) H(j) Z;  Q2: C(P) C(v) dis(j,Z);  T1: C(P) C(v) E1(x+1);  T2: C(P) C(v) C(x) E1(0)
 *   dis(j, C(z) Z') = C(j+1) C(z-1) Z' (z >= 0);  dis(j, E1(0)) = E0(j+2);  dis(j, E0(x)) = C(j+1) E0(x-1) (x >= 1).
 *   Parity obstruction (SWO): converting a restored element needs its right neighbour's run even; if the neighbour p_(i+1)
 *   is odd the pass stops: Q1(p_i, p_(i+1)) | C(z+1) rest  (z = the run after p_(i+1)), counter unchanged.
 * LEFT END: c >= 1: c-1 (LT);  c = 0: the counter dies (LT0/XL10), c := NONE;  NONE: the BOUNCER (SWL, BS, BC, BE):
 *   c := T0 + 4 T1 + 6, T := C(T2+2) shift(T3 ..), shift(C(z) R) = C(z-1) R;  (T2 = 0, T3 = E1(0): single element, T1(-1,3)).
 * RIGHT PASS: restore C(even >= 0) tokens; at the first other token: C(odd z) -> Q1(prev, z+2); H(x) -> Q2(prev, x);
 *   E1(0) -> HOME (if a counter);  E0(odd x) -> T1(prev, x);  E1(even x >= 4) -> T2(prev, x).
 *   T1(-1,3) -> T2(-1,4) -> HOME([4])  (T1F, T2F).
 * Anything else: UNKNOWN <reason>. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXT 300000
typedef struct { int ty; long v; } Tok;   /* 0 C, 1 H, 2 E1, 3 E0 */
static Tok T[MAXT], Z[MAXT], U[MAXT]; static long nt, nz;
static long P[MAXT]; static long np;
static const char *unk;
static long sep1pos = -1;   /* agBR: HOME1: a JN1 separator 1 in front of P[sep1pos] (P[sep1pos-1] = w) */
static int nobr; static int empv, jqe, t1m0, jqh, nmh;
#define BYON (!getenv("NOBY"))   /* agBY */
static int q1f;   /* agBY: the left pass started from Q1(v, j) with v the first element (np = 0) */
static int nestrec, chained, chainednest;   /* agBW: the right pass right after a nest record (its first stop is reached in state D, not A) */   /* agBW: 1 = the T1(-1,1) after E0E / NESTE (tape: counter c+1 then 01, nothing after: EMP); 2 = its T2(-1,2) */   /* agBR: NOBR=1 switches the agBR branches off (agAU_model8 behaviour) */
static long outk[MAXT], nout, outa, outr;
enum { J_HOME, J_Q1, J_Q2, J_T1, J_T2, J_Q0, J_R0 };
#define MAXD 64
static long FC[MAXD], *FP[MAXD], FN[MAXD]; static int FT[MAXD]; static int depth; static long maxdepth, nnest, nmerge, nq0;
/* transitions of the model that are not (yet) a composition of RULEs of agAE_rules.rule: counted per input line */
static const char *nrname[96]; static long nrcnt[96], nrlines[96], nrmis[96], nrunk[96]; static int nnr; static int nrhit[96];
static const char *lastbr;
/* agBW: ruled(): the branch has a junction RULE of agBW_rules.rule (counted, does NOT mark the line as rule-less) */
static const char *rdname[96], *rdrule[96]; static long rdcnt[96]; static int nrd; static char linebr[4096]; static int lbn;
static void lbadd(const char *tag, const char *why) { if (getenv("LINEBR") && lbn < 3900) lbn += snprintf(linebr + lbn, 4096 - lbn, " [%s%s]", tag, why); }
static void ruled(const char *why, const char *rule) { int f = -1; for (int u = 0; u < nrd; u++) if (!strcmp(rdname[u], why)) f = u; if (f < 0) { if (nrd >= 96) return; f = nrd++; rdname[f] = why; rdrule[f] = rule; } rdcnt[f]++; lbadd("R:", why); }
static void norule0(const char *why);
static void norule(const char *why);
#define BRR(name, rule, cond) do { if (!getenv("NOBW") && (cond)) ruled(name, rule); else norule(name); } while (0)

static void norule(const char *why) { lbadd("N:", why); norule0(why); }
static void norule0(const char *why) { int f = -1; for (int u = 0; u < nnr; u++) if (!strcmp(nrname[u], why)) f = u; if (f < 0) { if (nnr >= 96) return; f = nnr++; nrname[f] = why; } nrcnt[f]++; nrhit[f] = 1; lastbr = why; }
#define NONE (-1)
static long T2OMC = 1, LJA = 0, LJB = 0, LJC = 0, LJD = 0, NEC = 0, NEX1 = 0, NEX2 = 0, NCMC = 0, LNNE = 0, LNNO = 0, LNC1 = 0, LNX1 = 0, LNC0 = 2, LNX0 = 0, LNE0 = 2;
static long sweeps; static int trace, oldq0; static long prerest, nnorm;
static Tok NL[MAXT]; static long nNL, nxc, WP[MAXT], nwp; static int nft; static const char *nname;
/* agAI: H(x) C(-1) C(-1) = (011)^(x+1) concatenates with the next word: H(x) C(-1) C(-1) w(y) = w(y+x+1) */
static void normT(void) {
    long o = 0;
    for (long i = 0; i < nt; i++) {
        if (i + 3 < nt && T[i].ty == 1 && T[i + 1].ty == 0 && T[i + 1].v == -1 && T[i + 2].ty == 0 && T[i + 2].v == -1 && !(T[i + 3].ty == 0 && T[i + 3].v == -1)) {
            Tok w = T[i + 3]; w.v += T[i].v + 1; T[o++] = w; i += 3; nnorm++; continue; }
        T[o++] = T[i]; }
    nt = o;
}
/* agAS: J instrumentation. JSIG=1 prints a parity signature of every intermediate state (loop top) to stdout. */
static int jsig;
static void sigpush(char *b, int *n, char ch) { if (*n >= 2 && b[*n-1] == '+' && b[*n-2] == ch) return; if (*n >= 1 && b[*n-1] == ch) { b[(*n)++] = '+'; return; } b[(*n)++] = ch; }
static char tokch(Tok t) { if (t.ty == 0) return t.v < 0 ? 'm' : (t.v % 2 ? 'O' : 'c'); if (t.ty == 1) return t.v % 2 ? 'H' : 'h'; if (t.ty == 2) return t.v % 2 ? 'E' : 'e'; return t.v % 2 ? 'F' : 'f'; }
static void jdump(long c, int J, long v, long j, long r) {
    static char b[1 << 16]; int n = 0;
    for (int d = 0; d < depth; d++) { b[n++] = '['; b[n++] = '0' + FT[d]; b[n++] = FC[d] == NONE ? 'N' : (FC[d] % 2 ? 'k' : 'K'); b[n++] = ':';
        int n0 = n; for (long u = 0; u < FN[d]; u++) { if (u == FN[d] - 1 && n - n0 > 0) b[n++] = '|'; sigpush(b, &n, FP[d][u] % 2 ? 'o' : 'e'); } (void)n0; b[n++] = ']'; }
    n += sprintf(b + n, " c%s %s v%c j%c P:", c == NONE ? "N" : c == 0 ? "0" : c == 1 ? "1" : "2", (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], v < 0 ? '-' : v % 2 ? 'o' : 'e', j < 0 ? '-' : j % 2 ? 'o' : 'e');
    for (long u = 0; u < np; u++) sigpush(b, &n, P[u] % 2 ? 'o' : 'e');
    b[n++] = ' '; b[n++] = 'Z'; b[n++] = ':'; if (J != J_HOME) for (long u = 0; u < nz; u++) sigpush(b, &n, tokch(Z[u]));
    b[n] = 0; puts(b); (void)r;
}
/* agAS ledger: Omega = number of odd values among all frame prefixes FP[d][*] (w included), the current restored P,
   the junction element v (Q1, Q2, T1, T2 with v >= 0) and the absorption value X (Q0). JOM=1: histogram + examples. */
static int rareflag, curom;
static long jc2viol, starviol, starcnt;
#define RF(x) do { if ((x) > rareflag) rareflag = (x); } while (0)
static int jom; static long omh[8], omfirst_lowc, omex;
static void jledger(long c, int J, long v, long j) {
    int om = 0; char where[64] = "";
    for (int d = 0; d < depth; d++) for (long u = 0; u < FN[d]; u++) if (FP[d][u] % 2) { om++; snprintf(where, sizeof where, "FP%d[%ld/%ld]", d, u, FN[d]); }
    for (long u = 0; u < np; u++) if (P[u] % 2) { om++; snprintf(where, sizeof where, "P[%ld/%ld]", u, np); }
    if ((J == J_Q1 || J == J_Q2 || J == J_T1 || J == J_T2) && v >= 0 && v % 2) { om++; snprintf(where, sizeof where, "v"); }
    if (J == J_Q0 && j % 2) { om++; snprintf(where, sizeof where, "X"); }
    omh[om > 7 ? 7 : om]++;
    if ((om >= 2 && omex++ < 20) || (om == 1 && getenv("JOM1"))) { char w2[64]; strcpy(w2, where); for (char *q = w2; *q; q++) if (*q == '/') { char *z = q; while (*z && *z != ']') z++; long a1 = atol(strchr(w2, '[') + 1), a2 = atol(q + 1); sprintf(strchr(w2, '[') + 1, "%s]", a1 == 0 ? "first" : a1 == a2 - 1 ? "last" : "mid"); break; } printf("OM%d %s ", om, w2); jdump(c, J, v, j, 0); }
}
static char evkey[4096][400]; static long evcnt[4096]; static int nev;
static void evk(const char *k) { if (!jom) return; for (int u = 0; u < nev; u++) if (!strcmp(evkey[u], k)) { evcnt[u]++; return; } if (nev < 4096) { snprintf(evkey[nev], 400, "%s", k); evcnt[nev++] = 1; } }
static char par(long x) { return x < 0 ? '-' : x % 2 ? 'o' : 'e'; }
static void mev(const char *name, long c) {
    if (jom && (!strcmp(name, "LNEND") || !strcmp(name, "MERGE2") || !strcmp(name, "HCOE"))) { starcnt++; if (curom > 0) { starviol++; RF(10); } }   /* called at a merge / LN end, before depth-- : frame depth-1 is the one closing */
    if (!jom) return; char b[96]; int d = depth - 1; long w = FN[d] ? FP[d][FN[d] - 1] : -1; int oddpre = 0; for (long u = 0; u + 1 < FN[d]; u++) if (FP[d][u] % 2) oddpre++;
    snprintf(b, sizeof b, "%s ft%d w%c t1%c t2%c FN%s FC%s K%c oddpre%d c%ld", name, FT[d], par(w), T[0].ty == 0 ? par(T[0].v) : 'x', nt > 1 && T[1].ty == 0 ? par(T[1].v) : 'x', FN[d] == 1 ? "=1" : FN[d] == 0 ? "=0" : ">1", FC[d] == NONE ? "N" : FC[d] < 2 ? "<2" : ">=2", par(FC[d]), oddpre, c < 0 ? -1 : c > 2 ? 3 : c);
    evk(b); }
/* agAS: the invariant J at a loop-top state (see AGAS_2026-12-19.md):
   JA  Omega <= 1 (ledger above);  JB  the first element of the current level odd => c >= 2;
   JC  every frame prefix value (w included) is even.  Violations are counted and the first ones printed. */
static long jviol[3], jchecked; static int lnhit; static const char *lastodd; static int lastdepth;
static int firstodd(int J, long v, long j) { if (np >= 1) return P[0] % 2 != 0; if ((J == J_Q1 || J == J_Q2 || J == J_T1 || J == J_T2) && v >= 0) return v % 2 != 0; if (J == J_Q0) return j % 2 != 0; return 0; }
static void jcheck(long c, int J, long v, long j) {
    jchecked++; int om = 0, fpodd = 0; curom = 0;
    for (int d = 0; d < depth; d++) for (long u = 0; u < FN[d]; u++) if (FP[d][u] % 2) { om++; fpodd++; }
    for (long u = 0; u < np; u++) if (P[u] % 2) om++;
    if ((J == J_Q1 || J == J_Q2 || J == J_T1 || J == J_T2) && v >= 0 && v % 2) om++;
    if (J == J_Q0 && j % 2) om++;
    curom = om;
    int bad[3] = { om > 1, firstodd(J, v, j) && (c == NONE || c < 2), fpodd > 0 };
    { int b2 = 0; for (int d = 0; d < depth; d++) { if (FN[d] && FP[d][FN[d] - 1] % 2) b2 = 1; if (FT[d] == 1) for (long u = 0; u < FN[d]; u++) if (FP[d][u] % 2) b2 = 1; }
      if (b2) { if (jc2viol++ < 5) { printf("JC2VIOL "); jdump(c, J, v, j, 0); } RF(9); } }
    for (int u = 0; u < 3; u++) if (bad[u]) { if (u < 2) { RF(8); } else { RF(4); } if (jviol[u]++ < 5) { printf("JVIOL J%c ", 'A' + u); jdump(c, J, v, j, 0); } }
}

/* agAT: history of loop-top states (HIST=1): at an odd-creating branch (LNEND, LNN, MERGE2) the descriptors of the
   state S whose left pass reached that left end, and of the state before S, are recorded as events. */
static int histon; static int viol1; static char hring[4][200]; static int hpos;
static char tcls(Tok t) { if (t.ty == 0) return t.v == -1 ? 'm' : t.v == 0 ? 'z' : (t.v % 2 ? 'O' : 'c'); if (t.ty == 1) return t.v == 0 ? 'h' : t.v % 2 ? 'H' : 'g'; if (t.ty == 2) return t.v == 0 ? 'e' : t.v % 2 ? 'E' : 'f'; return t.v == 0 ? 'x' : t.v % 2 ? 'F' : 'G'; }
static void hdesc(char *b, long c, int J, long v, long j) {
    int n = sprintf(b, "%s c%s d%d np%s v%c j%c Z:", (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], c == NONE ? "N" : c == 0 ? "0" : c == 1 ? "1" : "2+", depth, np == 0 ? "0" : np == 1 ? "1" : "2+", v < 0 ? '-' : v % 2 ? 'o' : 'e', j < 0 ? '-' : j % 2 ? 'o' : 'e');
    if (J != J_HOME) for (long u = 0; u < nz && u < 3; u++) b[n++] = tcls(Z[u]); b[n] = 0; }
static void hpush(long c, int J, long v, long j) { if (!histon) return; hpos = (hpos + 1) & 3; hdesc(hring[hpos], c, J, v, j); }
static void hev(const char *br) { if (!histon) return; char b[512]; snprintf(b, sizeof b, "HIST %s | S %s | S-1 %s", br, hring[hpos], hring[(hpos + 3) & 3]); evk(b); }

static int zsigon;
static void zsig(long c, int J, long v, long j) {   /* agAT: ZSIG=1: the token classes of the unread list Z (runs of C(even>=0) as '*') */
    if (!zsigon || J == J_HOME) return; char b[400]; int n = sprintf(b, "ZS %s c%s jp%c Z:", (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], c == NONE ? "N" : c == 0 ? "0" : c == 1 ? "1" : "2+", j < 0 ? '-' : j % 2 ? 'o' : 'e');
    for (long u = 0; u < nz && n < 380; u++) { char ch = tcls(Z[u]); if (ch == 'c' || ch == 'z') { if (n > 0 && b[n-1] == '*') continue; ch = '*'; } if (Z[u].ty == 0 && Z[u].v == 1) ch = '1'; b[n++] = ch; }
    b[n] = 0; evk(b); }
/* agAU: TAPECMP=1 debugging aid: render depth-0 loop-top states (counter known, v >= 0) as machine tapes and look for
   them, in order, in the real machine run (finds the first sweep where the model and the machine part). */
static int tapecmp, virt; static char *rs[20000]; static long rh[20000], rsw[20000]; static int nrs;
static void rput(char **b, long *n, long *cp, const char *w) { long l = strlen(w); if (*n + l + 1 > *cp) { *cp = (*cp + l) * 2; *b = realloc(*b, *cp); } memcpy(*b + *n, w, l); *n += l; (*b)[*n] = 0; }
static void rrep(char **b, long *n, long *cp, const char *w, long k) { for (long u = 0; u < k; u++) rput(b, n, cp, w); }
static void render(long c, int J, long v, long j, long r) {
    if (virt) { virt = 0; return; }   /* a virtual state (HCO: the machine passes it with another separator) */
    if (!tapecmp || c == NONE || nrs >= 20000) return;
    int jq2 = depth == 2 && getenv("SEPQ") && FT[0] == 0 && FT[1] == 3 && FN[1] == 0 && FC[0] != NONE && FC[1] != NONE && FN[0] >= 1;   /* agBR: JN1 frame + JQ frame */
    if (!jq2 && (depth > 1 || (depth == 1 && !getenv("SEP1")))) return;
    if (!jq2 && depth == 1 && (FC[0] == NONE || FN[0] < 1 || (FT[0] == 1 && !getenv("SEPJ0")) || FT[0] == 2)) return;
    if (!(J == J_HOME || ((J == J_Q1 || J == J_Q2 || J == J_T1 || J == J_T2) && v >= 0 && j >= 0))) return;
    char *b = malloc(64); long n = 0, cp = 64; b[0] = 0;
    if (jq2) { rput(&b, &n, &cp, "1"); rrep(&b, &n, &cp, "001", FC[0]); rput(&b, &n, &cp, "01");
        for (long u = 0; u + 1 < FN[0]; u++) { rrep(&b, &n, &cp, "001", FP[0][u]); rput(&b, &n, &cp, "0001"); }
        rrep(&b, &n, &cp, "001", FP[0][FN[0] - 1]); rput(&b, &n, &cp, "1"); rrep(&b, &n, &cp, "001", FC[1]); rput(&b, &n, &cp, "00001"); rrep(&b, &n, &cp, "001", c); rput(&b, &n, &cp, "01"); }
    else if (depth == 1) { rput(&b, &n, &cp, "1"); rrep(&b, &n, &cp, "001", FC[0]); rput(&b, &n, &cp, "01");
        for (long u = 0; u + 1 < FN[0]; u++) { rrep(&b, &n, &cp, "001", FP[0][u]); rput(&b, &n, &cp, "0001"); }
        rrep(&b, &n, &cp, "001", FP[0][FN[0] - 1]); rput(&b, &n, &cp, FT[0] == 1 && getenv("SEPJ0") ? getenv("SEPJ0") : getenv("SEP1")); rrep(&b, &n, &cp, "001", c); rput(&b, &n, &cp, getenv("SEP2") ? getenv("SEP2") : "01"); }
    else { rput(&b, &n, &cp, "1"); rrep(&b, &n, &cp, "001", c); rput(&b, &n, &cp, "01"); }
    for (long u = 0; u < np; u++) { rrep(&b, &n, &cp, "001", P[u]); rput(&b, &n, &cp, (sep1pos >= 0 && u + 1 == sep1pos) ? "1" : "0001"); }
    long head;
    if (J == J_HOME) { rrep(&b, &n, &cp, "0001", r); head = n + 1; }
    else {
        rrep(&b, &n, &cp, "001", v);
        if (J == J_Q1) rput(&b, &n, &cp, "1"); else rput(&b, &n, &cp, "0001");
        rrep(&b, &n, &cp, "001", j); if (J == J_T2) rput(&b, &n, &cp, "0");
        head = n;
        if (J == J_Q1 || J == J_Q2) for (long u = 0; u < nz; u++) {
            Tok t = Z[u]; if (t.ty == 0) { rrep(&b, &n, &cp, "011", t.v < 0 ? 0 : t.v); rput(&b, &n, &cp, t.v < 0 ? "1" : "0111"); }
            else if (t.ty == 1) { rrep(&b, &n, &cp, "011", t.v); rput(&b, &n, &cp, "0"); }
            else if (t.ty == 2) { rrep(&b, &n, &cp, "011", t.v); rput(&b, &n, &cp, "01"); }
            else rrep(&b, &n, &cp, "011", t.v); }
    }
    while (n > 0 && b[n - 1] == '0') b[--n] = 0;
    rs[nrs] = b; rh[nrs] = head; rsw[nrs] = sweeps; nrs++;
}
static void udump(const char *tag, long c, long j) { if (!getenv("UDUMP")) return; FILE *uf = getenv("UDSTDOUT") ? stdout : stderr; fprintf(uf, "UD %s c=%ld j=%ld d=%d", tag, c, j, depth);
    for (int d = 0; d < depth; d++) { fprintf(uf, " [FT%d FC%ld FN%ld:", FT[d], FC[d], FN[d]); for (long u = (FN[d] > 4 ? FN[d] - 4 : 0); u < FN[d]; u++) fprintf(uf, " %ld", FP[d][u]); fprintf(uf, "]"); }
    fprintf(uf, " P[%ld]:", np); for (long u = (np > 4 ? np - 4 : 0); u < np; u++) fprintf(uf, " %ld", P[u]); fprintf(uf, " Z:"); for (long u = 0; u < nz && u < 12; u++) fprintf(uf, " %c%ld", "CHEe"[Z[u].ty], Z[u].v); fprintf(uf, " (nz %ld)\n", nz); }
static int model(long a0, long r0, long *k, long m) {
    lbn = 0; linebr[0] = 0; empv = 0; jqe = 0; t1m0 = 0; jqh = 0; nmh = 0; nestrec = chained = chainednest = 0; lastodd = 0; sep1pos = -1; nobr = getenv("NOBR") != 0; long c = a0; int J = J_HOME; long v = 0, j = 0, r = r0; np = 0; for (long i = 0; i < m; i++) P[np++] = k[i]; nz = 0; sweeps = 0; depth = 0; memset(nrhit, 0, sizeof nrhit); lastbr = "-"; virt = 0;
    for (;;) {
        if (++sweeps > 2000000) { unk = "too many sweeps"; return 0; }
        if (J != J_T1 && J != J_T2) empv = 0;   /* agBW */
        if (jsig) jdump(c, J, v, j, r);
        if (jom) jledger(c, J, v, j);
        if (jom) jcheck(c, J, v, j);
        hpush(c, J, v, j);
        render(c, J, v, j, r);
        zsig(c, J, v, j);
        if (histon && depth > 0 && FT[depth - 1] == 1 && (c == 1 || c == 0) && (J == J_Q1 || J == J_Q2 || J == J_Q0)) { if ((J == J_Q1 && c == 1) || (J == J_Q2 && c == 0) || J == J_Q0) RF(1); char b[200]; int n = sprintf(b, "NEAR %s c%ld np%s Z:", (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], c, np == 0 ? "0" : np == 1 ? "1" : "2+"); for (long u = 0; u < nz && u < 3; u++) b[n++] = tcls(Z[u]); b[n] = 0; evk(b); }
        if (jom && lastodd) { char b[96]; snprintf(b, sizeof b, "AFTER %s -> %s depth%+d np%s v%c Z0%c c%s", lastodd, (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], depth - lastdepth, np == 0 ? "0" : np == 1 ? "1" : ">1", par(v), nz && J != J_HOME ? tokch(Z[0]) : '-', c == NONE ? "N" : c < 2 ? "<2" : ">=2"); evk(b); if (depth > lastdepth || J == J_Q0) { viol1 = 1; RF(2); } lastodd = 0; }
        if (trace) { fprintf(stderr, "S%ld d=%d c=%ld %s v=%ld j=%ld r=%ld P[%ld]:", sweeps, depth, c, (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], v, j, r, np); for (long u = (np > 8 ? np - 8 : 0); u < np; u++) fprintf(stderr, " %ld", P[u]); fprintf(stderr, " Z[%ld]:", nz); for (long u = (getenv("TRZ") && atoi(getenv("TRZ")) == 1 && nz > 8 ? nz - 8 : 0); u < nz && u < (getenv("TRZ") ? (atoi(getenv("TRZ")) > 1 ? atoi(getenv("TRZ")) : nz) : 8); u++) fprintf(stderr, " %c%ld", "CHEe"[Z[u].ty], Z[u].v); fprintf(stderr, "\n"); if (getenv("TRF")) udump("FR", c, j); }
        if (sep1pos >= 0 && !(J == J_HOME || J == J_Q1 || J == J_Q2 || J == J_T1 || J == J_T2)) { unk = "SEP1 with another state"; return 0; }
        if (J == J_Q0 && oldq0) {   /* absorption cycle: two sweeps, Q0(X)|C(y) Z -> Q0(X+2)|C(y-1) Z  or (y = 0) R0(X+2)|Z ; c - 1 */
            nq0++;
            if (np < 1 || P[np - 1] % 2) { unk = "Q0: element before X odd"; return 0; }
            if (P[np - 1] == 0 && np == 1) norule("Q0 with p = 0 the first element");
            if (j % 2) { unk = "Q0: X odd"; return 0; }
            if (nz == 1 && Z[0].ty == 2 && Z[0].v == 0) {   /* Q0(X)|E1(0) -> T2(p, X+2), c-1 (Q0LE, Q0XE, SW.., LT, RP.., T1R) */
                if (c == NONE) { unk = "Q0|E1(0) without counter"; return 0; }
                if (np == 1) norule("Q0|E1(0) with p the first element");
                if (c >= 1) c--; else if (depth == 0) c = NONE; else { unk = "Q0|E1(0): inner counter dies"; return 0; }
                v = P[--np]; j += 2; J = J_T2; nz = 0; continue; }
            if (nz == 1 && Z[0].ty == 2 && Z[0].v >= 1) {   /* Q0(X)|E1(y) -> Q0(X+2)|E1(y-1), c-1 (Q0Lg, Q0X, SW.., LT, RP.., Q0R / Q0RE) */
                if (c == NONE) { unk = "Q0|E1 without counter"; return 0; }
                if (np == 1) norule("Q0|E1(y) with p first");
                if (c >= 1) c--; else if (depth == 0) c = NONE; else { unk = "Q0|E1: inner counter dies"; return 0; }
                j += 2; Z[0].v--; continue; }
            if (!(nz >= 1 && Z[0].ty == 0 && Z[0].v >= 0)) { unk = "Q0: next not C(>=0)"; return 0; }
            if (c == NONE) { unk = "Q0 without counter"; return 0; }
            if (np == 1 && Z[0].v == 0) norule("Q0 y=0 with p the first element");
            if (np == 1 && c == 0) norule("Q0 with p first and c=0");
            if (c >= 1) c--; else if (depth == 0) c = NONE; else { unk = "Q0: inner counter dies"; return 0; }
            j += 2;
            if (Z[0].v >= 1) { Z[0].v--; continue; }
            for (long u = 1; u < nz; u++) Z[u - 1] = Z[u]; nz--; v = j; j = -1; J = J_Q2; continue;   /* R0(X) = Q2(X, -1) */
        }
        if (J == J_Q0 && np == 0 && depth > 0 && !getenv("NOQ0E")) {   /* agAR Q0E: X right after the inner counter's 01 (no element before):
                                       Q0(X)|C(y) -> Q0(X+2)|C(y-1), y = 0: R0(X+2)|Z', one counter per cycle (as the absorption cycle) */
            if (j % 2) { unk = "Q0E: X odd"; return 0; }
            if (c == NONE || c < 1) { udump("Q0E0", c, j); unk = "Q0E with inner counter 0"; return 0; }
            if (!nobr && nz >= 2 && Z[0].ty == 1 && Z[0].v >= 1) {   /* agBR Q0EH: Q0E(X)|H(x) R -> Q0E(X+2)|H(x-1) R, inner counter - 1 (machine tape, AGBR §2) */
                if (Z[0].v >= 2) BRR("Q0EH (Q0E|H(x>=1): X+2, x-1)", "BRQ0EH", 1); else BRR("Q0EH (Q0E|H(1))", "BRQ0EH1", !(Z[1].ty == 0 && Z[1].v == -1)); c--; j += 2; Z[0].v--; continue; }
            if (!nobr && nz == 2 && Z[0].ty == 1 && Z[0].v == 0 && Z[1].ty == 2 && Z[1].v == 0) {   /* agBR Q0EH0E: Q0E(X)|H(0) E1(0) -> Q0E(X)|E0(2), counter - 1
                                       (the machine opens a JQ frame with counter X and the inner Q1(X,1)-like end, which closes at once) */
                BRR("Q0EH0E (Q0E|H(0) E1(0) -> Q0E|E0(2))", "BRQ0EH0E", j >= 2); c--; nz = 0; Z[nz++] = (Tok){3, 2}; continue; }
            if (!nobr && nz == 1 && Z[0].ty == 2) {   /* agBR Q0EE1: as Q0|E1: Q0E(X)|E1(y) -> Q0E(X+2)|E1(y-1); y = 0: T2(-1, X+2); counter - 1 (machine tape, AGBR §2) */
                if (c < 1) { unk = "Q0E|E1 with counter 0"; return 0; }
                if (Z[0].v >= 2) BRR("Q0EE1 (Q0E|E1(y>=1): X+2, y-1)", "BRQ0EE1", 1); else if (Z[0].v == 1) BRR("Q0EE1 (Q0E|E1(1))", "BRQ0EE11", 1); else BRR("Q0EE10 (Q0E|E1(0) -> T2(-1, X+2))", "BRQ0EE10", 1); c--; j += 2;
                if (Z[0].v >= 1) { Z[0].v--; continue; }
                v = -1; J = J_T2; nz = 0; continue; }
            if (!nobr && nz == 1 && Z[0].ty == 3 && Z[0].v >= 1) {   /* agBR Q0EE0: Q0E(X)|E0(y) -> Q0E(X+2)|E0(y-1), counter - 1 */
                if (c < 1) { unk = "Q0E|E0 with counter 0"; return 0; }
                if (Z[0].v >= 2) BRR("Q0EE0 (Q0E|E0(y>=1): X+2, y-1)", "BRQ0EE0", 1); else BRR("Q0EE0 (Q0E|E0(1))", "BRQ0EE01", 1); c--; j += 2; Z[0].v--; continue; }
            if (!nobr && ((nz >= 2 && Z[0].ty == 1 && Z[0].v == 0) || (nz == 1 && Z[0].ty == 3 && Z[0].v == 0))) {
                /* agBR JQ: Q0E(X)|H(0) L  or  Q0E(X)|E0(0) (L empty): X becomes a new counter X-1 behind the separator 00001 that follows
                   the counter c of this level (frame type 3, no prefix); this level's counter is c-1 (machine tape, AGBR §2) */
                if (Z[0].ty == 3) { BRR("JQ start (Q0E|E0(0))", "BRJQE", j >= 2); jqe = j >= 2; } else { int ce = nz == 3 && Z[1].ty == 0 && Z[1].v >= 0 && Z[1].v % 2 == 0 && Z[2].ty == 2 && Z[2].v == 0;
                       int cl = nz >= 3 && Z[1].ty == 0 && Z[1].v >= 0 && Z[1].v % 2 == 0 && Z[2].ty == 0 && Z[2].v >= 0 && Z[2].v % 2 == 0;
                       jqh = j >= 2 && (ce || cl) && !getenv("NOBW"); BRR("JQ start (Q0E|H(0) L)", "BWJQH0CE/CL/CL0", jqh); }
                if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
                c--; nft = 3; nxc = j - 1; nname = "JQ"; nwp = 0; nNL = 0; if (Z[0].ty == 1) for (long u = 1; u < nz; u++) NL[nNL++] = Z[u];
                goto startnest; }
            if (!(nz >= 1 && Z[0].ty == 0 && Z[0].v >= 0)) { udump("Q0E", c, j); unk = "Q0E: next not C(>=0)"; return 0; }
            if (Z[0].v >= 1) BRR("Q0E|C(y>=1) (Q0 right after the inner counter)", "BRQ0EC", 1); else BRR("Q0E|C(0) (Q0 right after the inner counter)", "BRQ0EC0", 1);   /* agBW */
            c--; j += 2;
            if (Z[0].v >= 1) { Z[0].v--; continue; }
            for (long u = 1; u < nz; u++) Z[u - 1] = Z[u]; nz--; v = j; j = -1; J = J_Q2; continue; }
        if (J == J_R0) { unk = "R0 left pass"; return 0; }
        /* ---- left pass: build T; check obstruction */
        nt = 0; q1f = (J == J_Q1 && np == 0); long npre = np; /* elements restored before the pass: P[0..np-1] and (v) */
        for (long i = 0; i < np; i++) T[nt++] = (Tok){0, P[i]};
        long nconv; int qfirst = 0;   /* number of leading tokens of T that are converted in this pass (restored before) */
        if (J == J_Q0) {   /* agAI: the absorption junction as a left pass: T = C(P) C(p) H(X+2) C(y-1) Z' | H(X+2) E1(y-1) | E1(X+2)
                              (Q0Lg/Q0L0/Q0LE, Q0X/Q0X1/Q0XZ/Q0XE/Q0XEZ, SW..; the right pass then meets H(X+2) again: Q0R/Q0R0/Q0RE) */
            if (np < 1 && (depth == 0 || getenv("NOQ0E"))) { unk = "Q0 with no element before X"; return 0; }
            if (np < 1) norule("Q0E (Q0 right after the inner counter)");
            if (j % 2) { unk = "Q0: X odd"; return 0; }
            if (np == 1) { qfirst = 1; if (P[0] == 0 || c == NONE || c == 0 || !(nz >= 1 && ((Z[0].ty == 0 && Z[0].v >= 1)))) norule("Q0 with p first (no Q0X1 form)"); }
            nconv = np;
            if (nz >= 1 && Z[0].ty == 0 && Z[0].v >= 0) { T[nt++] = (Tok){1, j + 2}; T[nt++] = (Tok){0, Z[0].v - 1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
            else if (nz == 1 && Z[0].ty == 2 && Z[0].v >= 1) { T[nt++] = (Tok){1, j + 2}; T[nt++] = (Tok){2, Z[0].v - 1}; }
            else if (nz == 1 && Z[0].ty == 2 && Z[0].v == 0) { T[nt++] = (Tok){2, j + 2}; }
            else if (nz >= 2 && Z[0].ty == 1 && Z[0].v == 0) {   /* agAI Q0H0: Q0(X) | H(0) L: an inner tape behind the junction after p (JN1), counter X */
                if (nz == 2 && Z[1].ty == 2 && Z[1].v == 0) {   /* Q0(X) | H(0) E1(0): Q1(p, X+1) | E0(2), counter unchanged (as HCE) */
                    norule("Q0H0E (Q0|H(0) E1(0))"); T[nt++] = (Tok){1, j}; T[nt++] = (Tok){3, 2}; }
                else if (nz >= 4 && Z[1].ty == 0 && Z[1].v == -1 && Z[2].ty == 0 && Z[2].v == 0 && !getenv("NOQ0HCC")) {   /* agAR Q0HCC: Q0(X) | H(0) C(-1) C(0) rest:
                                       as NCC with z = X-1: after one more sweep Q2(p, X+1) | C(1) rest */
                    norule("Q0HCC (Q0|H(0) C(-1) C(0))"); if (np >= 1 && P[0] % 2) { evk("SHORTCUT with first odd: Q0HC"); RF(3); }
                    if (c == NONE || c < 1) { unk = "Q0HCC with counter < 1"; return 0; }
                    c--; v = P[--np]; j = j + 1; { long nn = 0; Z[nn++] = (Tok){0, 1}; for (long u = 3; u < nz; u++) Z[nn++] = Z[u]; nz = nn; } J = J_Q2; continue; }
                else {
                nft = 0; nxc = j; nname = "Q0H0"; nwp = 0; for (long u = 0; u < np; u++) WP[nwp++] = P[u];
                nNL = 0; for (long u = 1; u < nz; u++) NL[nNL++] = Z[u]; goto startnest; } }
            else if (nz >= 2 && Z[0].ty == 1 && Z[0].v >= 1) { if (BYON && Z[0].v == 1) BRR("Q0|H(1) pass", "Q0Lg+BYQ0RH0", c != NONE && c >= 1); else BRR("Q0|H pass", "Q0Lg+Q0R", Z[0].v >= 2);   /* agBY */ if (getenv("BWSTAT")) printf("ST Q0H X=%ld h=%ld np=%ld p=%ld c=%ld nz=%ld z1=%d:%ld d=%d\n", j, Z[0].v, np, np ? P[np-1] : -1, c, nz, Z[1].ty, Z[1].v, depth); T[nt++] = (Tok){1, j + 2}; T[nt++] = (Tok){1, Z[0].v - 1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
            else if (nz == 1 && Z[0].ty == 3 && Z[0].v == 1 && !getenv("NOQ0E01")) { BRR("Q0|E0(1) pass -> E0(X+2)", "Q0Lg+E0E", np >= 1 && P[np - 1] >= 2 && P[np - 1] % 2 == 0); T[nt++] = (Tok){3, j + 2}; }
            else if (nz == 1 && Z[0].ty == 3 && Z[0].v >= 1) { BRR("Q0|E0 pass", "Q0Lg+Q0R", 1); T[nt++] = (Tok){1, j + 2}; T[nt++] = (Tok){3, Z[0].v - 1}; }
            else if (nz == 1 && Z[0].ty == 3 && Z[0].v == 0) {   /* agAI Q0|E0(0): at once a nest behind the junction 1 (JN1), inner counter X, inner T1(-1,1) */
                
                if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
                norule("Q0E0N (Q0|E0(0) nest)");
                nnest++; FC[depth] = c; FN[depth] = np; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FT[depth] = 0; depth++;
                if (depth > maxdepth) maxdepth = depth;
                c = j; np = 0; v = -1; j = 1; J = J_T1; nz = 0; continue; }
            else { unk = "Q0: next not C(>=0) or E1"; return 0; }
        }
        else if (J == J_HOME) { nconv = np; for (long i = 0; i < r + 1; i++) T[nt++] = (Tok){0, 0}; T[nt++] = (Tok){2, 0}; }
        else {
            if (v >= 0) T[nt++] = (Tok){0, v};
            nconv = nt - (v >= 0 ? 1 : 0);   /* v itself is converted by the junction rule */
            if (J == J_Q1) { if ((v < 2 && !(v == 0 && !getenv("NOXL0"))) || v % 2 || j % 2 == 0) { unk = "Q1 left pass: v not even>=2 or j even"; return 0; }
                T[nt++] = (Tok){1, j}; for (long i = 0; i < nz; i++) T[nt++] = Z[i]; }
            else if (J == J_Q2 && getenv("OLDQ2H1") && j % 2 && nz >= 2 && Z[0].ty == 1 && Z[0].v == 1) {   /* R0(X)|H(1) Z' : two sweeps [OBSERVED] */
                if (c == NONE || c < 2) { unk = "R0H1 with c < 2"; return 0; }
                if (depth > 0) { unk = "R0H1 inside a nest"; return 0; }
                norule("Q2(v,j)|H(1) Z (two sweeps)");
                c -= 2; P[np++] = v; P[np++] = j + 1;
                if (nz == 2 && Z[1].ty == 2 && Z[1].v == 0) { if (j != -1) { unk = "Q2H1 E1 with j != -1"; return 0; } if (c < 1) { unk = "R0H1 E1 with c < 3"; return 0; } c -= 1; P[np++] = 2; nout = np; memcpy(outk, P, np * sizeof(long)); outr = 0; while (nout > 1 && outk[nout - 1] == 0) { nout--; outr++; } outa = c; return 1; }
                if (Z[1].ty == 0 && Z[1].v == 0) { v = 2; j = -1; for (long u = 2; u < nz; u++) Z[u - 2] = Z[u]; nz -= 2; continue; }
                unk = "R0H1: next not C(0) or E1(0)"; return 0;
            }
            else if (J == J_Q2) { if (j % 2 == 0) { unk = "Q2 with j even"; return 0; }
                if (nz && Z[0].ty == 0 && Z[0].v >= 0) { T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){0, Z[0].v - 1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
                else if (nz >= 2 && Z[0].ty == 1 && Z[0].v == 0) { BRR("Q2|H(0) left start", "BWQ2H0", v >= 0 && j >= 1 && Z[1].ty == 0 && Z[1].v >= 0); if (getenv("BWSTAT")) printf("ST Q2H0 v=%ld j=%ld np=%ld c=%ld nz=%ld z1=%d:%ld d=%d\n", v, j, np, c, nz, Z[1].ty, Z[1].v, depth); T[nt++] = (Tok){1, j + 1}; T[nt++] = (Tok){0, -1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
                else if (nz >= 3 && Z[0].ty == 1 && Z[0].v == 1 && Z[1].ty == 1 && Z[1].v == 1 && !getenv("NOQ2HH")) { norule("Q2|H(1) H(1)"); if ((np >= 1 && P[0] % 2) || (np == 0 && v >= 0 && v % 2)) { evk("SHORTCUT with first odd: Q2HH"); RF(3); } if (c == NONE || c < 1) { unk = "Q2HH with counter < 1"; return 0; } c--; T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){0, 1}; T[nt++] = (Tok){0, -1}; for (long i = 2; i < nz; i++) T[nt++] = Z[i]; }
                else if (nz >= 2 && Z[0].ty == 1 && Z[0].v >= 1) { T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){1, Z[0].v - 1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
                else if (nz == 1 && Z[0].ty == 2 && Z[0].v == 0) T[nt++] = (Tok){3, j + 2};
                else if (nz == 1 && Z[0].ty == 3 && Z[0].v >= 1) { T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){3, Z[0].v - 1}; }
                else if (nz == 1 && Z[0].ty == 3 && Z[0].v == 0 && getenv("Q2E0T")) { norule("Q2|E0(0) left start"); T[nt++] = (Tok){atoi(getenv("Q2E0T")), j + atoi(getenv("Q2E0X"))}; }
                else if (nz == 1 && Z[0].ty == 2 && Z[0].v >= 1) { BRR("Q2|E1(x>0) left start", "BWQ2E1", v >= 0 && j >= 1); if (getenv("BWSTAT")) printf("ST Q2E1 v=%ld j=%ld x=%ld np=%ld c=%ld d=%d\n", v, j, Z[0].v, np, c, depth); T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){2, Z[0].v - 1}; }
                else { if (getenv("DBG") && nz && Z[0].ty == 1) { fprintf(stderr, "DBG Q2H c=%ld v=%ld j=%ld Z:", c, v, j); for (long u = 0; u < nz && u < 6; u++) fprintf(stderr, " %c%ld", "CHEe"[Z[u].ty], Z[u].v); fprintf(stderr, " (nz %ld)\n", nz); }
                unk = nz && Z[0].ty == 0 ? "Q2 meets C(-1) (nesting)" : nz && Z[0].ty == 1 ? "Q2 meets H" : nz && Z[0].ty == 3 ? "Q2 meets E0" : "Q2 meets E1(x>0)"; return 0; } }
            else if (J == J_T1) { if (j % 2 == 0 || j < 1) { unk = "T1 with x even or < 1"; return 0; }  if (v < 0) { if (depth == 0) { unk = "T1(-1,x) at depth 0"; return 0; } if (j == 1) { BRR("T1(-1,1) pass after E0E/NESTE", "EMP", empv == 1 && c != NONE && c >= 2); empv = empv == 1 ? 2 : 5; } else if (c == 0 && depth > 0 && FT[depth - 1] == 0 && FN[depth - 1] >= 1 && FP[depth - 1][FN[depth - 1] - 1] >= 2 && FP[depth - 1][FN[depth - 1] - 1] % 2 == 0 && !getenv("NOBW")) { ruled("T1(-1,x) pass with c = 0 (MERGE1E)", "BRM1E"); t1m0 = 1; empv = 0; }
                else { BRR("T1(-1,x) pass", "T1M", c != NONE && c >= 1); empv = 0; } } T[nt++] = (Tok){2, j + 1}; }
            else if (J == J_T2 && j % 2 && v >= 0) {   /* agAI T2O: T2(v, x odd): the left start stops at once (SWO at v): Q1(v,x) | E1(1), counter unchanged */
                BRR("T2O (T2 with x odd)", "T2O", 1);
                J = J_Q1; nz = 0; Z[nz++] = (Tok){2, 1}; continue; }
            else if (J == J_T2 && j % 2 && v < 0 && !getenv("NOT2OM")) {   /* agAR T2OM: T2(-1, x odd) -> Q2(-1, x) | E1(1) (as T2O, no element before) */
                norule("T2OM (T2(-1, x odd))"); if (np >= 1 && P[0] % 2) { evk("SHORTCUT with first odd: T2OM"); RF(3); }
                if (c == NONE || c < T2OMC) { unk = "T2OM: counter too small"; return 0; }
                c -= T2OMC; J = J_Q2; nz = 0; Z[nz++] = (Tok){2, 1}; continue; }
            else if (J == J_T2) { if (j % 2 || j < 2) { unk = "T2 with x odd or < 2"; return 0; } if (v < 0) { if (depth == 0) { unk = "T2(-1,x) at depth 0"; return 0; } if (empv == 2) BRR("T2(-1,2) pass after E0E/NESTE", "EMP", j == 2 && c != NONE && c >= 1); else if (empv == 5) norule("T2(-1,2) pass after another T1(-1,1)"); else BRR("T2(-1,x) pass", "T2M", c != NONE && c >= 1); empv = 0; } T[nt++] = (Tok){0, j}; T[nt++] = (Tok){2, 0}; }
        }
        (void)npre;
        long sp1 = -1;
        if (sep1pos >= 0) {   /* agBR SEP1: a JN1 separator 1 between w = P[s-1] and c' = P[s] (made by JQM): the left pass makes
                                 C(w) H(c'-1) C(t+1) where C(t) is the token after C(c') (next element, v, or the first zero segment);
                                 w and c' are converted by this junction (machine tape, AGBR §2) */
            sp1 = sep1pos; sep1pos = -1;
            if (J == J_Q0) { unk = "SEP1 with a Q0 state"; return 0; }
            { int sh = sp1 >= 2 && sp1 + 2 < nt && T[sp1 - 2].ty == 0 && T[sp1 - 1].ty == 0 && T[sp1 - 1].v >= 2 && T[sp1 - 1].v % 2 == 0 && T[sp1].ty == 0 && T[sp1].v >= 2 && T[sp1 + 1].ty == 0 && T[sp1 + 1].v >= 2 && T[sp1 + 1].v % 2 == 0 && T[sp1 + 2].ty == 0 && T[sp1 + 2].v >= 0 && T[sp1 + 2].v % 2 == 0;
              int n0 = sh && T[sp1 + 2].v == 0, t2 = sh && T[sp1 + 1].v == 2;
              BRR("SEP1 left pass (w 1 c': H(c'-1) C(t+1))", "BWSEP1E/O(2)", n0 || t2); } if (getenv("BWSTAT")) { printf("ST SEP1 sp1=%ld nt=%ld J=%d T:", sp1, nt, J); for (long u = (sp1 > 2 ? sp1 - 2 : 0); u < nt && u < sp1 + 4; u++) printf(" %c%ld", "CHEe"[T[u].ty], T[u].v); printf("\n"); }
            if (sp1 < 1 || sp1 + 1 >= nt || T[sp1 - 1].ty != 0 || T[sp1 - 1].v < 2 || T[sp1 - 1].v % 2 || T[sp1].ty != 0 || T[sp1].v < 1 || T[sp1 + 1].ty != 0 || T[sp1 + 1].v < 0) { unk = "SEP1: shape (w even >= 2, C(c'), C(t>=0))"; return 0; }
            T[sp1] = (Tok){1, T[sp1].v - 1}; T[sp1 + 1].v++; }
        /* obstruction: converting T[i] (i < nconv, i >= 1; T[0] at the left end) needs run of T[i+1] even.
           For the junction element v the junction rules handle it (Q1: XL; Q2: YL+SW with j+1 even; T1/T2 even) */
        long stop = -1;
        for (long i = nconv - 1; i >= (getenv("NOLT0OBS") ? 1 : 0); i--) {
            if (sp1 >= 0 && (i == sp1 || i == sp1 - 1)) continue;
            if (T[i].ty != 0) { unk = "left pass over a non-C restored token"; return 0; }
            long nb = (i + 1 < nt && T[i + 1].ty == 0) ? T[i + 1].v : (i + 1 < nt && T[i + 1].ty == 1 ? T[i + 1].v : 0);
            if (i + 1 < nt && (T[i + 1].ty == 0 || T[i + 1].ty == 1) && nb % 2 != 0) {
                if (T[i + 1].ty == 1) { unk = "obstruction at H"; return 0; }
                stop = i; break; }
        }
        if (J == J_HOME) { /* HOME: also the zero segments may be SZ-converted (k_i = 0 with an odd right neighbour) */
            for (long i = nconv - 1; i >= 1 && stop < 0; i--) ; }
        if (stop >= 0 && sp1 >= 0 && stop > sp1) { unk = "SEP1: the pass stops right of the separator"; return 0; }
        if (stop >= 0) {
            long i = stop; if (T[i].v < 0 || T[i].v % 2) { unk = "SWO with v odd"; return 0; } if (i == 0 && T[i].v < 2) { unk = "SWO at the first element with v < 2"; return 0; }
            int e1n = (i + 2 == nt - 1 && (T[i + 2].ty == 2 || T[i + 2].ty == 3));
            if (!e1n && !(i + 2 < nt && T[i + 2].ty == 0 && T[i + 2].v >= 0)) { if (getenv("DBG")) { fprintf(stderr, "DBGSWO"); for (long u = i; u < nt && u < i + 5; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); } unk = "SWO: token after the odd one not C(>=0)"; return 0; }
            if (e1n) norule("SWO before E1 (ODDE)");
            np = 0; for (long u = 0; u < i; u++) P[np++] = T[u].v; v = T[i].v; j = T[i + 1].v; J = J_Q1;
            nz = 0; Z[nz++] = (Tok){T[i + 2].ty, T[i + 2].v + 1}; for (long u = i + 3; u < nt; u++) Z[nz++] = T[u];
            continue;   /* this was a partial sweep (no left end) */
        }
        /* ---- left end */
        if (nt < 2 && !(nt == 1 && T[0].ty == 2)) { unk = "list too short"; return 0; }
        if (depth > 0 && FT[depth - 1] == 2 && c == 0) {   /* agAR LN: the inner counter dies (LT0, as at depth 0); the next left end bounces */
            if (T[0].ty != 0 || T[0].v < 2 || T[0].v % 2) { unk = "LN LT0: first element not even>=2"; return 0; }
            norule("LN LT0"); c = NONE; goto rightpass; }
        if (depth > 0 && FT[depth - 1] == 2 && c == NONE) {   /* agAR LN end: the inner list bounces off the outer counter K (K plays the bouncer's t1):
                                       T = C(t1) C(t2) rest -> counter K + 4 t1 + LNE0, list C(t2+1) rest (C(t2+1) is restored as it is) */
            norule("LN end (bounce off the outer counter)"); mev("LNEND", c); hev(depth == 1 ? "LNEND0" : FT[depth-2] == 1 ? "LNJ0" : "LNN"); if (depth == 1 && nt >= 2 && T[1].ty == 0) { evk(T[1].v == 0 ? "LNEND depth0 t2=0 (k1 = 1)" : "LNEND depth0 t2>0"); if (T[1].v == 0) RF(3); } lastodd = "LNEND"; lastdepth = depth - 1; lnhit = 1;
            if (getenv("DBG")) { fprintf(stderr, "DBGLN d=%d parentFT=%d K=%ld T:", depth, depth >= 2 ? FT[depth-2] : -1, FC[depth-1]); for (long u = 0; u < nt && u < 5; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); }
            if (nt == 2 && T[0].ty == 0 && T[0].v >= 0 && T[1].ty == 2 && T[1].v >= 0 && depth >= 2 && FT[depth - 2] == 0 && !getenv("NOLNNE")) {
                /* agAU LNNE: LN end inside a JN1 frame with the inner list C(t1) E1(x) (the "LN end: inner list not C C" class):
                   as LNN, K + 2 t1 + 1 and the frame below loses t1 + 1; the inner level is then T2(-1, x+1) (no element).
                   Read off the machine tape (HOME(0,[6,6,4,4],23), AGAU §2). */
                norule("LNNE (LN end in a JN1 frame, inner list C(t1) E1(x))"); mev("LNNE", c); lastodd = "LNNE"; lastdepth = depth - 1;
                depth--; free(FP[depth]);
                if (FC[depth - 1] == NONE || FC[depth - 1] < T[0].v + 1) { unk = "LNNE: outer counter runs out"; return 0; }
                c = FC[depth] + 2 * T[0].v + 1; FC[depth - 1] -= T[0].v + 1;
                np = 0; v = -1; j = T[1].v + 1; J = J_T2; nz = 0; continue; }
            if (!(nt >= 3 && T[0].ty == 0 && T[0].v >= 0 && T[1].ty == 0 && T[1].v >= 0)) { unk = "LN end: inner list not C C"; return 0; }
            if (T[1].v % 2) { unk = "LN end: t2 odd"; return 0; }
            depth--; free(FP[depth]);
            if (depth == 0) c = FC[depth] + 4 * T[0].v + LNE0;
            else if (FT[depth - 1] == 1 && !getenv("NOLNJ0")) {   /* agAR LNJ0: two counters inside a JN0 frame: the frame dissolves, its counter K becomes the
                                       element K + t1 of the outer list, then the record Q2(K + t1, 1) | C(t2 + 1) rest  (t2 = 0 seen) */
                norule("LN end inside a JN0 frame"); { depth++; mev("LNJ0", c); depth--; } lastodd = "LNJ0"; lastdepth = depth - 1;
                if (T[1].v != 0) { unk = "LNJ0 with t2 != 0"; return 0; }
                long K = FC[depth]; depth--; c = FC[depth]; if (c == NONE || c < 2) { unk = "LNJ0: outer counter < 2"; return 0; } c -= 2;
                np = FN[depth]; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
                v = K + T[0].v + LJA; j = 1 + LJB; J = J_Q2; nz = 0; Z[nz++] = (Tok){0, T[1].v + 1 + LJC}; for (long u = 2 + LJD; u < nt; u++) Z[nz++] = T[u];
                prerest = 0; continue; }
            else if (FT[depth - 1] == 2 && !getenv("OLDLNINLN")) {   /* agAT: an LN end inside an LN frame: the LNN formula does NOT hold here
                                       (306 / 306 machine mismatches in the fuzz search, AGAT §5); stop as unknown */
                if (getenv("LNLNDUMP")) { fprintf(stderr, "LNLN d=%d FT:", depth + 1); for (int d = 0; d <= depth; d++) fprintf(stderr, " %d", FT[d]); fprintf(stderr, " FC:"); for (int d = 0; d <= depth; d++) fprintf(stderr, " %ld", FC[d]); fprintf(stderr, " FN:"); for (int d = 0; d <= depth; d++) fprintf(stderr, " %ld", FN[d]); fprintf(stderr, " T:"); for (long u = 0; u < nt && u < 12; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, " nt=%ld\n", nt); }
                if (!getenv("NOLNLN")) {   /* agAU LNLN: an LN end inside an LN frame. Observed only for the inner list T = C(2) C(0)^m E1(0)
                                       (always m = 3 in the searches). Both LN frames dissolve: the frame counter K1 becomes the element
                                       K1 + 1 of the level below, followed by the inner elements unchanged; the counter K0 of the level
                                       below loses 2.  HOME(0,[2,0,0,0,4,16,4,2,0,16,9],0): K0 = 95, K1 = 53 -> HOME(93,[54,2],3). */
                    int shp = nt >= 3 && T[0].ty == 0 && T[0].v == 2 && T[nt - 1].ty == 2 && T[nt - 1].v == 0; for (long u = 1; shp && u < nt - 1; u++) if (!(T[u].ty == 0 && T[u].v == 0)) shp = 0;
                    if (!shp) { unk = "LN end inside an LN frame: inner list not C(2) C(0)^m E1(0)"; return 0; }
                    norule("LNLN (LN end inside an LN frame)"); { depth++; mev("LNLN", c); depth--; } lastodd = "LNLN"; lastdepth = depth - 1;
                    long K1 = FC[depth]; depth--; free(FP[depth]); c = FC[depth];
                    if (c == NONE || c < 2) { unk = "LNLN: counter below < 2"; return 0; }
                    if (K1 % 2 == 0) { unk = "LNLN: K1 even"; return 0; }
                    c -= 2; long nu = 0; for (long u = 0; u < FN[depth]; u++) U[nu++] = (Tok){0, FP[depth][u]};
                    U[nu++] = (Tok){0, K1 + 1}; for (long u = 0; u < nt; u++) U[nu++] = T[u];
                    memcpy(T, U, nu * sizeof(Tok)); nt = nu; prerest = 0; goto rightpass; }
                unk = "LN end inside an LN frame (LNN wrong here)"; return 0; }
            else {   /* agAR LNN: two counters inside a frame: K bounces off the frame's junction by absorption cycles (+2 each),
                        each cycle costs the outer counter one: K + 2 t1 + 1, outer counter - (t1 + 1) */
                norule("LN end inside a frame"); { depth++; mev("LNN", c); depth--; } lastodd = "LNN"; lastdepth = depth;
                if (FC[depth - 1] == NONE || FC[depth - 1] < T[0].v + 1 + LNNO) { unk = "LN end inside a frame: outer counter runs out"; return 0; }
                c = FC[depth] + 2 * T[0].v + 1 + LNNE; FC[depth - 1] -= T[0].v + 1 + LNNO; }
            long nu = 0; U[nu++] = (Tok){0, T[1].v + 1}; for (long u = 2; u < nt; u++) U[nu++] = T[u];
            memcpy(T, U, nu * sizeof(Tok)); nt = nu; prerest = 1; goto rightpass; }
        if (c == 0 && depth > 0) {   /* the inner counter is 0: the inner list merges into the outer element w */
            nmerge++;
            if (FT[depth - 1] == 3) {   /* agBR JQM: the counter of a JQ frame dies. The level below (its counter c' = FC, no elements: a JQ frame
                                       is made only by Q0E) gets c' as an element followed by the inner list, restored by one right pass, and has
                                       no counter. If that level is the inner tape of a JN1 frame (w, separator 1), the frame dissolves: the outer
                                       level gets the list FP (w last), the separator 1, c', the inner elements: HOME1 (machine tape, AGBR §2). */
                int ok = nt >= 1 && T[0].ty == 0 && T[0].v >= 0 && T[0].v % 2 == 0;
                if (!ok) { if (getenv("DBG")) { fprintf(stderr, "DBGJQM T:"); for (long u = 0; u < nt && u < 12; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, " (%ld)\n", nt); } unk = "JQ merge: first inner token not C(even)"; return 0; }
                depth--; free(FP[depth]); long cp = FC[depth];
                if (cp == NONE) { unk = "JQ merge: lower counter dead"; return 0; }
                if (depth < 1 || FT[depth - 1] != 0) { unk = "JQ merge: level below not in a JN1 frame"; return 0; }
                { int okj = J == J_HOME && nt >= 2 && T[0].ty == 0 && T[0].v >= 2 && T[0].v % 2 == 0 && T[nt - 1].ty == 2 && T[nt - 1].v == 0; for (long u = 1; okj && u < nt - 1; u++) if (!(T[u].ty == 0 && T[u].v == 0)) okj = 0;
                  int okl = nt >= 3 && T[0].ty == 0 && T[0].v >= 2 && T[0].v % 2 == 0 && T[1].ty == 0 && T[1].v >= 0 && T[1].v % 2 == 0;
                  if (okj) ruled("JQM (JQ merge, JN1 frame dissolves: HOME1)", "BRJQM"); else BRR("JQM (left end = LT)", "BWJQML", okl); } if (getenv("BWSTAT")) { printf("ST JQM cp=%ld nt=%ld T:", cp, nt); for (long u = 0; u < nt && u < 8; u++) printf(" %c%ld", "CHEe"[T[u].ty], T[u].v); printf("\n"); }
                depth--; c = FC[depth]; np = 0; for (long u = 0; u < FN[depth]; u++) P[np++] = FP[depth][u]; free(FP[depth]);
                if (np < 1) { unk = "JQ merge: no w"; return 0; }
                long nu = 0; for (long u = 0; u < np; u++) U[nu++] = (Tok){0, P[u]}; sep1pos = np; U[nu++] = (Tok){0, cp}; prerest = nu;
                for (long u = 0; u < nt; u++) U[nu++] = T[u];
                memcpy(T, U, nu * sizeof(Tok)); nt = nu; np = 0; goto rightpass; }
            if (FT[depth - 1] == 0 && nt == 1 && T[0].ty == 2 && T[0].v >= 0) {   /* agAI MERGE1E: JN1 merge of a lone E1(t): Q0(w+t) | E0(0) */
                if (t1m0) ruled("MERGE1E (JN1 merge of E1(t))", "BRM1E"); else norule("MERGE1E (JN1 merge of E1(t))"); mev("MERGE1E", c);
                depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v;
                np = FN[depth] - 1; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
                if (np < 1 && (nobr || depth == 0)) { udump("M1E", c, X); unk = "MERGE1E with no element before w"; return 0; }
                if (np < 1) { if (t1m0) ruled("M1E0 (MERGE1E with no element before w -> Q0E|E0(0))", "BRM1E"); else norule("M1E0 (MERGE1E with no element before w -> Q0E|E0(0))"); } t1m0 = 0;   /* agBR: the machine shows Q0E(w+t)|E0(0) */
                nz = 0; Z[nz++] = (Tok){3, 0}; J = J_Q0; j = X; continue; }
            if (FT[depth - 1] == 1) {   /* agAI MERGE2: inner tape behind a separator: C(t1) H(x) rest -> Q2(w+t1+1, x) | rest */
                if (getenv("BWSTAT")) printf("ST M2 t1=%ld T1=%d:%ld nt=%ld w=%ld FN=%ld\n", T[0].v, nt > 1 ? T[1].ty : -1, nt > 1 ? T[1].v : -9, nt, FP[depth-1][FN[depth-1]-1], FN[depth-1]); if (BYON && q1f && nt >= 2 && T[0].ty == 0 && T[1].ty == 1 && T[1].v % 2) BRR("MERGE2 with H(odd) second (Q1 left start XL1)", "XL1", T[0].v >= 2 && T[0].v % 2 == 0 && !(nt >= 3 && T[2].ty == 0 && T[2].v == -1)); else   /* agBY */
                BRR("MERGE2", "ASMERGE2", nt >= 2 && T[0].ty == 0 && T[0].v >= 2 && T[0].v % 2 == 0 && (T[1].ty == 0 || T[1].ty == 1) && T[1].v >= 0 && T[1].v % 2 == 0); mev("MERGE2", c); hev("MERGE2"); lastodd = "MERGE2"; lastdepth = depth - 1;
                if (getenv("DBG")) { fprintf(stderr, "DBGM2 w=%ld T:", FP[depth-1][FN[depth-1]-1]); for (long u = 0; u < nt && u < 5; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); }
                int e1only = (nt == 1 && T[0].ty == 2 && T[0].v >= 0);
                if (!e1only && !(nt >= 2 && T[0].ty == 0 && T[0].v >= 0)) { unk = "MERGE2: first inner token not C(>=0)"; return 0; }
                depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v + 1;
                long nu = 0; for (long u = 0; u < FN[depth] - 1; u++) U[nu++] = (Tok){0, FP[depth][u]}; U[nu++] = (Tok){0, X}; free(FP[depth]);
                if (e1only) { np = nu - 2; for (long u = 0; u < np; u++) P[u] = U[u].v; v = np >= 0 ? U[np].v : -1; if (np < 0) np = 0; j = X; J = J_T2; nz = 0; continue; }
                prerest = nu; for (long u = 1; u < nt; u++) U[nu++] = T[u];
                memcpy(T, U, nu * sizeof(Tok)); nt = nu; goto rightpass; }
            int nmhok = nmh && nt >= 3 && T[0].ty == 0 && T[1].ty == 1; nmh = 0;   /* agBW: the merge right after BWNMH */
            if (T[0].v < 2 || T[0].v % 2 || T[1].v % 2) { if (nmhok) ruled("MERGE with t1 odd or 0, or t2 odd (after NEST z = -1)", "BWNMH/BWNMH0"); else norule("MERGE with t1 odd or 0, or t2 odd"); }
            if (T[0].ty != 0 || T[0].v < 0) { unk = "merge: first inner token not C(>=0)"; return 0; }
            if (nt == 2 && T[1].ty == 2 && T[1].v >= 1 && T[1].v % 2 == 0) {   /* merge before the end marker E1(x): Q0(w+t1) | E1(x+1) (MERGE) */
                if (T[0].v < 2 || T[0].v % 2) norule("MERGE with t1 odd or 0, or t2 odd");
                mev("MERGE-E", c); depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v;
                np = FN[depth] - 1; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
                nz = 0; Z[nz++] = (Tok){2, T[1].v + 1}; J = J_Q0; j = X; continue; }
            if (nt >= 3 && T[0].ty == 0 && T[0].v >= 0 && T[1].ty == 1) {   /* agAI MERGEH: C(t1) H(x) rest -> Q0(w+t1) | H(x+1) rest */
                if (nmhok) ruled("MERGEH (JN1 merge, H second, after NEST z = -1)", "BWNMH/BWNMH0"); else norule("MERGEH (JN1 merge, H second)"); if (getenv("BWSTAT")) { printf("ST MH w=%ld FN=%ld T:", FP[depth-1][FN[depth-1]-1], FN[depth-1]); for (long u = 0; u < nt && u < 5; u++) printf(" %c%ld", "CHEe"[T[u].ty], T[u].v); printf("\n"); } mev("MERGEH", c);
                depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v;
                np = FN[depth] - 1; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
                nz = 0; Z[nz++] = (Tok){1, T[1].v + 1}; for (long u = 2; u < nt; u++) Z[nz++] = T[u];
                J = J_Q0; j = X; continue; }
            if (nt < 2 || T[1].ty != 0 || T[1].v < 0) { if (getenv("DBG")) { fprintf(stderr, "DBGM w=%ld T:", FP[depth-1][FN[depth-1]-1]); for (long u = 0; u < nt && u < 5; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); }
                unk = "merge: second inner token not C(>=0)"; return 0; }
            mev("MERGE", c); depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v;
            np = FN[depth] - 1; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
            nz = 0; Z[nz++] = (Tok){0, T[1].v + 1}; for (long u = 2; u < nt; u++) Z[nz++] = T[u];
            J = J_Q0; j = X; continue;
        }
        if (c != NONE && nt == 1 && T[0].ty == 2 && T[0].v >= 2 && T[0].v % 2 == 0) {   /* T1(-1,x): the list is E1(x+1) only */
            if (c >= 1) c--; else { unk = "T1(-1,x) with c = 0 at depth 0"; return 0; }
            v = -1; j = T[0].v; J = J_T2; np = 0; nz = 0; continue; }
        if (c != NONE && T[0].ty == 0 && T[0].v >= 1 && T[0].v % 2) {   /* agAI LTO: the first element odd: two left-end sweeps, c - 2, k1 + 1 */
            if (c < 2) { unk = "LTO with c < 2"; return 0; }
            BRR("LTO (first element odd)", "ASLTO", nt >= 2 && T[1].ty == 0 && T[1].v >= 0 && T[1].v % 2 == 0);   /* agBW */ { char b[64]; snprintf(b, sizeof b, "LTO depth%s c%s", depth ? ">0" : "0", c > 5 ? ">5" : (char[]){(char)('0' + c), 0}); evk(b); } c -= 2; T[0].v++; }
        else if (c != NONE) {
            if (T[0].ty != 0 || T[0].v < 2 || T[0].v % 2) { unk = "LT: first element not even>=2"; return 0; }
            if (T[1].ty == 0 && T[1].v % 2) { unk = "LT: second run odd"; return 0; }
            if (c >= 1) c--; else c = NONE;
        } else {
            if (T[0].ty != 0 || T[0].v < 2 || T[0].v % 2) { unk = "bouncer: t1 not C(even>=2)"; return 0; }
            if (T[1].ty != 0 || T[1].v < 0) { unk = "bouncer: t2 not C(>=0)"; return 0; }
            if (T[1].v % 2) { unk = "SWL: second run odd"; return 0; }
            int t3h = (nt >= 4 && T[2].ty == 1 && T[2].v >= 0 && T[2].v % 2 == 0);   /* agAI: t3 = H(even x): c one less, T = C(x+2) shift(t4) .. */
            if (!t3h && (nt < 4 || T[2].ty != 0 || T[2].v < 0 || T[2].v % 2)) { unk = "bouncer: t3 not C(even)"; return 0; }
            if (t3h) norule("bounce with t3 = H");
            c = T[0].v + 4 * T[1].v + 6 - (t3h ? 1 : 0);
            if (!t3h && T[2].v == 0 && T[3].ty == 2 && T[3].v == 0 && nt == 4) { np = 0; v = -1; j = 3; J = J_T1;
                /* T1F, T2F */ if (c < 2) { unk = "single element with c < 2"; return 0; } c -= 2; nout = 1; outk[0] = 4; outr = 0; outa = c; return 1; }
            if (t3h && T[2].v == 0 && 0) ;
            if (t3h && T[3].ty == 0 && T[3].v == -1) {   /* agAR TWO COUNTERS (LN): t3 = H(even x), t4 = C(-1): the bounced counter stays at the left
                                       end (outer counter, outer list EMPTY) and an inner counter x-1 starts behind its separator 01 */
                norule("LN start (two counters)");
                c = c + LNC0; nft = 2; nxc = T[2].v - 1 + LNX0; nname = "LN"; nwp = 0;
                nNL = 0; for (long u = 4; u < nt; u++) NL[nNL++] = T[u]; goto startnest; }
            if (!(T[3].ty == 0 && T[3].v >= 0) && !(T[3].ty == 1 && T[3].v >= 1)) { unk = "bouncer: t4 not C(>=0) or H(>=1)"; return 0; }
            if (T[3].ty == 1) norule("bounce with t4 = H");
            long nu = 0; U[nu++] = (Tok){0, T[2].v + 2}; U[nu++] = (Tok){T[3].ty, T[3].v - 1}; for (long i = 4; i < nt; i++) U[nu++] = T[i];
            memcpy(T, U, nu * sizeof(Tok)); nt = nu;
        }
        if (0) {
        startnest: ;   /* agAI: generic start of an inner tape. Frame prefix WP (w last), type nft, counter nxc, inner list NL */
            if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
            if (sep1pos >= 0) { unk = "SEP1 at a nest start"; return 0; }
            { char nb[64]; snprintf(nb, sizeof nb, "%s", nname); }
            nnest++; FC[depth] = c; FN[depth] = nwp; FP[depth] = malloc((nwp + 1) * sizeof(long)); memcpy(FP[depth], WP, nwp * sizeof(long)); FT[depth] = nft; depth++;
            if (depth > maxdepth) maxdepth = depth;
            if (nNL >= 3 && NL[0].ty == 0 && NL[0].v >= 0 && NL[1].ty == 0 && NL[1].v == -1 && !(NL[2].ty == 0 && NL[2].v == -1)) {   /* agAR NCM: C(t1) C(-1) rest:
                                       the inner record Q2(-1, t1+1) | C(1) C(-1) rest' (counter nxc+1) */
                norule(nft == 2 ? "LN nest C C(-1)" : nft == 3 ? "JQ nest C C(-1)" : nft ? "NEST2 C C(-1)" : (nname[0] == 'Q' ? "Q0H0 nest C C(-1)" : "NEST C C(-1)"));
                c = nxc + NCMC; nz = 0; Z[nz++] = (Tok){0, 1}; Z[nz++] = (Tok){0, -1};
                long st = getenv("NCMB") ? 2 : 3; if (st == 3 && !(NL[2].ty == 0 && NL[2].v == 0)) { unk = "NCM: no C(0) after C(-1)"; return 0; }
                for (long u = st; u < nNL; u++) Z[nz++] = NL[u];
                np = 0; v = -1; j = NL[0].v + 1; J = J_Q2; continue; }
            if (nNL >= 2 && NL[0].ty == 0 && NL[0].v >= 0 && !(nNL == 2 && NL[1].ty == 2 && NL[1].v == 0)) {   /* C(t1) L': the inner record Q2(-1, t1+1) | L' with counter nxc+1
                                       (for L' = C(t2) rest the inner pass gives T = C(t1+2) C(t2-1) rest, counter nxc) */
                { int cc = NL[0].v % 2 == 0 && NL[1].ty == 0 && NL[1].v >= 0 && NL[1].v % 2 == 0 && WP[nwp - 1] % 2 == 0;   /* agBW */
                  if (getenv("BWSTAT")) { printf("ST NCL %s ft=%d xc=%ld w=%ld L:", nname, nft, nxc, nwp ? WP[nwp-1] : -9); for (long u = 0; u < nNL && u < 4; u++) printf(" %c%ld", "CHEe"[NL[u].ty], NL[u].v); printf("\n"); }
                  if (!nft && nname[0] == 'N' && WP[nwp - 1] == 0) BRR("NEST C L (v = 0)", "BWNESTV0/BWNESTV00", !chainednest && cc && nwp >= 2 && nxc >= 2);
                  else if (!nft && nname[0] == 'N' && nxc == 0) { if (chainednest && BYON) { nmh = !getenv("NOBW") && cc && WP[nwp - 1] >= 1 && nNL >= 3 && !(NL[2].ty == 0 && NL[2].v == -1); BRR("chained NEST C L (z = -1, inner counter 0, then MERGEH)", "BYCNMH/BYCNMH0", nmh); }
                    else { nmh = !getenv("NOBW") && !chainednest && cc && WP[nwp - 1] >= 2 && nNL >= 3 && !(NL[2].ty == 0 && NL[2].v == -1); BRR("NEST C L (z = -1, inner counter 0, then MERGEH)", "BWNMH/BWNMH0", nmh); } }
                  else if (!nft && nname[0] == 'N' && chainednest && BYON) BRR("chained NEST C L", "BYCNEST/BYCNEST0", cc && nxc >= 2);   /* agBY */
                  else if (!nft && nname[0] == 'N') BRR(chainednest ? "NEST C L right after a nest record" : "NEST C L", "NEST", !chainednest && cc && WP[nwp - 1] >= 2 && nxc >= 2);
                  else if (nft == 1) BRR(chainednest ? "NEST2 C L right after a nest record" : "NEST2 C L", "NEST2", !chainednest && cc);
                  else if (nft == 3) { BRR("JQ nest C L", "BWJQH0CL/CL0", jqh && cc); jqh = 0; }
                  else if (BYON && !nft && nname[0] == 'Q') BRR("Q0H0 nest C L", "BYQ0H0CL/CL0", nxc % 2 == 0 && NL[0].v % 2 == 0 && NL[1].ty == 0 && NL[1].v >= 0 && NL[1].v % 2 == 0);   /* agBY */
                  else norule(nft == 2 ? "LN nest" : nft == 3 ? "JQ nest C L" : (nname[0] == 'Q' ? "Q0H0 nest C L" : "NEST C L")); }
                if (!nft && nname[0] == 'N' && (NL[0].v % 2 || NL[1].ty != 0 || NL[1].v % 2 || (WP[nwp - 1] < 2 && !(WP[nwp - 1] == 0 && nwp >= 2 && nxc >= 2)))) norule("NEST with t1 or t2 odd, v < 2, or t2 not C");
                c = nxc; long nu = 0; U[nu++] = (Tok){0, NL[0].v + 2};
                if (NL[1].ty == 0 && NL[1].v >= 0) U[nu++] = (Tok){0, NL[1].v - 1};
                else if (NL[1].ty == 1 && NL[1].v >= 1) U[nu++] = (Tok){1, NL[1].v - 1};
                else if ((NL[1].ty == 2 || NL[1].ty == 3) && NL[1].v >= 1 && nNL == 2 && !getenv("NONCE")) { norule("nest C E(x>0)"); U[nu++] = (Tok){NL[1].ty, NL[1].v - 1}; }
                else { if (getenv("DBG")) { fprintf(stderr, "DBGNCL %s ft=%d xc=%ld L:", nname, nft, nxc); for (long u = 0; u < nNL && u < 6; u++) fprintf(stderr, " %c%ld", "CHEe"[NL[u].ty], NL[u].v); fprintf(stderr, " (%ld)\n", nNL); } unk = "nest C L: L' not C or H(>=1)"; return 0; }
                for (long u = 2; u < nNL; u++) U[nu++] = NL[u];
                chainednest = 0; nestrec = 1; memcpy(T, U, nu * sizeof(Tok)); nt = nu; goto rightpass; }
            if (nNL >= 3 && NL[0].ty == 1 && NL[0].v % 2 == 0 && NL[1].ty == 0 && NL[1].v == -1 && !(NL[2].ty == 0 && NL[2].v == -1)) {   /* agAR: H(even h) C(-1) rest: two counters
                                       inside the new frame (as LN at the bounce): its counter stays, a counter h-1 starts behind its 01 */
                norule(nft == 2 ? "LN in LN" : nft == 3 ? "JQ nest then LN" : nft ? "NEST2 then LN" : (nname[0] == 'Q' ? "Q0H0 then LN" : "NEST then LN"));
                c = nxc + LNC1; nft = 2; nxc = NL[0].v - 1 + LNX1; nname = "LN"; nwp = 0;
                { long nn = 0; for (long u = 2; u < nNL; u++) NL[nn++] = NL[u]; nNL = nn; } goto startnest; }
            if (nNL >= 2 && NL[0].ty == 1 && NL[1].ty == 0 && NL[1].v >= 0) {   /* H(h) C(y) rest: inner record Q2(-1,h) | H(y+2) rest */
                if (BYON && nft == 1) BRR("NEST2 H C", "BYN2HC1/BYN2HC10", !chainednest && NL[0].v == 1 && NL[1].v % 2 == 0 && !(nNL >= 3 && NL[2].ty == 0 && NL[2].v == -1)); else   /* agBY */
                norule(nft == 2 ? "LN nest" : nft == 3 ? "JQ nest H C" : nft ? "NEST2 H C" : (nname[0] == 'Q' ? "Q0H0 nest H C" : "NEST H C")); if (getenv("BWSTAT")) printf("ST NHC %s ft=%d xc=%ld v=%ld h=%ld y=%ld nNL=%ld n3=%d:%ld\n", nname, nft, nxc, nwp ? WP[nwp-1] : -9, NL[0].v, NL[1].v, nNL, nNL > 2 ? NL[2].ty : -1, nNL > 2 ? NL[2].v : -9);
                if (NL[1].v % 2) { norule("nest H C with y odd (any frame type)");
                    if (getenv("HCDUMP")) { fprintf(stderr, "HCODD %s ft=%d xc=%ld NL:", nname, nft, nxc); for (long u = 0; u < nNL && u < 10; u++) fprintf(stderr, " %c%ld", "CHEe"[NL[u].ty], NL[u].v); fprintf(stderr, " (%ld)\n", nNL); } 
                    if (getenv("OLDHCODD")) goto hcold;
                    /* agAU HCO: H(h) C(y odd) R: the old record Q2(-1,h) | H(y+2) R is WRONG (159 / 159 machine mismatches, AGAU §2).
                       Observed (machine trace, HOME(0,[4,8,4,8,2,2],26)): the inner right pass restores the whole list: the inner
                       state is HOME(xc, [h+1, y-1, R], .) (R = C(even) .. E1(0)), which then makes an ordinary left end. */
                    { int okr = NL[nNL - 1].ty == 2 && NL[nNL - 1].v == 0; for (long u = 2; okr && u < nNL - 1; u++) if (!(NL[u].ty == 0 && NL[u].v >= 0 && NL[u].v % 2 == 0)) okr = 0;
                      if (!okr) { unk = "nest H C(y odd): rest not C(even).. E1(0)"; return 0; }
                      norule("HCO (nest H(h) C(y odd) R -> HOME [h+1, y-1, R])");
                      if (NL[0].v % 2 == 0) { norule("HCO with h even (creates the odd h+1)"); c = nxc; mev("HCOE", c); hev("HCOE"); lastodd = "HCOE"; lastdepth = depth; }
                      c = nxc; np = 0; P[np++] = NL[0].v + 1; P[np++] = NL[1].v - 1; for (long u = 2; u < nNL - 1; u++) P[np++] = NL[u].v;
                      J = J_HOME; r = 0; while (np > 1 && P[np - 1] == 0) { np--; r++; } nz = 0; v = 0; j = 0; virt = 1; continue; }
                    hcold: ; }
                c = nxc; nz = 0; Z[nz++] = (Tok){1, NL[1].v + 2}; for (long u = 2; u < nNL; u++) Z[nz++] = NL[u];
                np = 0; v = -1; j = NL[0].v; J = J_Q2; continue; }
            if (nNL == 2 && NL[0].ty == 1 && NL[0].v == 1 && NL[1].ty == 2 && NL[1].v == 0) {   /* H(1) E1(0): T1(-1,3) -> T2(-1,4) -> HOME([4]) */
                norule(nft == 2 ? "LN nest" : nft == 3 ? "JQ nest H1 E" : nft ? "NEST2 H1 E" : (nname[0] == 'Q' ? "Q0H0 nest H1 E" : "NEST H1 E"));
                c = nxc; np = 0; v = -1; j = 3; J = J_T1; nz = 0; continue; }
            if (nNL == 2 && NL[0].ty == 0 && NL[0].v >= 0 && NL[1].ty == 2 && NL[1].v == 0) {   /* C(t) E1(0): inner T1(-1, t+3) */
                if (!nft && nname[0] == 'N' && chainednest && BYON) BRR(nxc == 0 ? "chained NEST C E (z = -1, inner counter 0)" : "chained NEST C E", "BYCNCE", NL[0].v % 2 == 0);   /* agBY */
                else if (!nft && nname[0] == 'N' && nxc == 0) BRR("NEST C E (z = -1, inner counter 0)", "BWNCE0", !chainednest && NL[0].v % 2 == 0 && WP[nwp - 1] % 2 == 0 && WP[nwp - 1] >= 2);
                else if (!nft && nname[0] == 'N') BRR("NEST C E (NEST1)", "BWNEST1", !chainednest && NL[0].v % 2 == 0 && WP[nwp - 1] % 2 == 0 && WP[nwp - 1] >= 2 && nxc >= 2);   /* agBW */
                else if (nft == 3) { BRR("JQ nest C E", "BWJQH0CE", jqh && NL[0].v % 2 == 0); jqh = 0; }
                else norule(nft == 2 ? "LN nest" : nft == 3 ? "JQ nest C E" : nft ? "NEST2 C E" : (nname[0] == 'Q' ? "Q0H0 nest C E" : "NEST C E (NEST1)"));
                c = nxc; np = 0; v = -1; j = NL[0].v + 3; J = J_T1; nz = 0; continue; }
            if (nNL == 1 && NL[0].ty == 2 && NL[0].v >= 2 && NL[0].v % 2 == 0 && !getenv("NONE1")) {   /* agAR: E1(even x) = H(x) C(-1) with nothing after:
                                       two counters in the new frame (LN, counter x-1) with an empty list */
                norule(nft == 2 ? "LN in LN (E)" : nft == 3 ? "JQ nest then LN (E)" : nft ? "NEST2 then LN (E)" : (nname[0] == 'Q' ? "Q0H0 then LN (E)" : "NEST then LN (E)"));
                c = nxc + LNC1; nft = 2; nxc = NL[0].v - 1 + LNX1; nname = "LN"; nwp = 0; nNL = 0; goto startnest; }
            if (nNL == 1 && NL[0].ty == 3 && NL[0].v >= 1 && NL[0].v % 2 == 1) {   /* agAR: E0(odd x) alone: the inner record Q2(-1, x) | E1(1) */
                norule(nft == 2 ? "LN nest E0" : nft == 3 ? "JQ nest E0" : nft ? "NEST2 E0" : (nname[0] == 'Q' ? "Q0H0 nest E0" : "NEST E0"));
                c = nxc; np = 0; v = -1; j = NL[0].v; J = J_Q2; nz = 0; Z[nz++] = (Tok){2, 1}; continue; }
            if (nNL == 0) {   /* agAR: an empty inner list: the inner T1(-1,1) (as E0E/NESTE) */
                if (jqe && nft == 3) { ruled("empty inner list (JQ from E0(0))", "BRJQE"); empv = 1; } else norule("empty inner list"); jqe = 0; c = nxc + NEC; np = 0; v = -1; j = 1; J = J_T1; nz = 0; continue; }
            if (getenv("DBG")) { fprintf(stderr, "DBGSN %s ft=%d xc=%ld L:", nname, nft, nxc); for (long u = 0; u < nNL && u < 5; u++) fprintf(stderr, " %c%ld", "CHEe"[NL[u].ty], NL[u].v); fprintf(stderr, " (%ld)\n", nNL); }
            unk = nft == 2 ? "LN: inner list of another shape" : nft == 3 ? "JQ: inner list of another shape" : nft ? "NEST2: inner list of another shape" : nname[0] == 'Q' ? "Q0H0: inner list of another shape" : "NEST: inner list of another shape"; return 0;
        }
        /* ---- right pass */
        rightpass: ;
        chained = nestrec; nestrec = 0;
        normT();
        np = 0; long i = 0;
        for (; i < nt; i++) { if (T[i].ty == 0 && T[i].v >= 0 && (T[i].v % 2 == 0 || i < prerest)) P[np++] = T[i].v; else break; }
        prerest = 0;
        if (i >= nt) { unk = "right pass ran off the list"; return 0; }
        Tok t = T[i];
        if (t.ty == 2 && t.v == 0) {
            if (sep1pos >= 0) { J = J_HOME; r = 0; while (np > sep1pos + 1 && P[np - 1] == 0) { np--; r++; } continue; }   /* agBR HOME1 */
            if (c == NONE) { J = J_HOME; r = 0; while (np > 1 && P[np - 1] == 0) { np--; r++; } continue; }
            if (depth > 0) { J = J_HOME; r = 0; while (np > 1 && P[np - 1] == 0) { np--; r++; } continue; }
            nout = np; memcpy(outk, P, np * sizeof(long)); outr = 0; while (nout > 1 && outk[nout - 1] == 0) { nout--; outr++; } outa = c; return 1; }
        if (np == 0 && depth > 0 && t.ty == 2 && t.v >= 2 && t.v % 2 == 0 && i == nt - 1) { v = -1; j = t.v; J = J_T2; nz = 0; continue; }
        if (np == 0) { unk = "right pass stops at the first token"; return 0; }
        v = P[--np];
        if (sep1pos >= 0 && sep1pos >= np) { unk = "SEP1: right pass stops at the separator"; return 0; }
        if (t.ty == 0 && (t.v % 2 != 0)) { /* C(odd z), z >= -1 */
            if (i + 2 == nt - 1 && T[i + 1].ty == 0 && T[i + 1].v == -1 && T[i + 2].ty == 2 && T[i + 2].v == 0) {   /* agAI N0 (was NEST0): C(z odd) C(-1) E1(0) at the end:
                                       the absorption junction Q0(z-1) | E0(3) with p = v (not a nest) */
                if (chained && BYON) BRR("chained N0", "BYCN0", t.v >= 1); else   /* agBY */
                BRR(chained ? "N0 right after a nest record" : "N0 (C(odd) C(-1) E1(0))", "N0", !chained && np >= 1 && v >= 2 && v % 2 == 0 && t.v >= 1);
                P[np++] = v; j = t.v - 1; J = J_Q0; nz = 0; Z[nz++] = (Tok){3, 3}; continue; }
            if (i + 2 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1 && T[i + 2].ty == 0 && T[i + 2].v == -1 && i + 3 < nt && !(T[i + 3].ty == 0 && T[i + 3].v == -1) && !getenv("NONCC")) {
                /* agAR NCC: C(z odd) C(-1) C(-1) C(0) rest: no nest; after one more sweep (counter - 1) the record Q2(v, z+2) | C(1) rest */
                norule("NCC (C(odd) C(-1) C(-1))"); if ((np >= 1 && P[0] % 2) || (np == 0 && v % 2)) { evk("SHORTCUT with first odd: NCC "); RF(3); }
                if (c == NONE || c < 1) { unk = "NCC with counter < 1"; return 0; }
                if (!(T[i + 3].ty == 0 && T[i + 3].v == 0)) { unk = "NCC: no C(0) after C(-1) C(-1)"; return 0; }
                c--; J = J_Q2; j = t.v + 2; nz = 0;
                if (!getenv("OLDNCC") && i + 4 < nt - 1 && !(T[i + 4].ty == 0 && T[i + 4].v >= 0)) { unk = "NCC: the token after C(0) is not C(>=0)"; return 0; }
                if (!getenv("OLDNCC") && !getenv("NCCV") && i + 4 < nt - 1) {   /* (C(0) right before the last token: the old record, matches) */   /* agAU NCC': C(z odd) C(-1) C(-1) C(0) C(y) R -> Q2(v, z+2) | C(y+1) R' where R' = R with a C(0)
                       inserted before its last token. The old record Q2(v,z+2) | C(1) C(y) R is wrong when y > 0 (3 machine mismatches,
                       AGAU §2); the new one: 1036 / 1036 NCC lines, and every depth-0 intermediate state found on the machine tape. */
                    norule("NCC' (zero moved to the end)");
                    Z[nz++] = (Tok){0, T[i + 4].v + 1}; for (long u = i + 5; u < nt - 1; u++) Z[nz++] = T[u]; Z[nz++] = (Tok){0, 0}; Z[nz++] = T[nt - 1]; continue; }
                if (getenv("NCCV") && atoi(getenv("NCCV")) == 1 && i + 4 < nt && T[i + 4].ty == 0 && T[i + 4].v >= 0) {   /* trial: C(y+1) R, a C(0) moved before the end */
                    Z[nz++] = (Tok){0, T[i + 4].v + 1}; for (long u = i + 5; u < nt - 1; u++) Z[nz++] = T[u]; Z[nz++] = (Tok){0, 0}; Z[nz++] = T[nt - 1]; continue; }
                if (getenv("NCCV") && atoi(getenv("NCCV")) == 3 && i + 4 < nt && T[i + 4].ty == 0 && T[i + 4].v >= 0) {   /* trial: C(y+1) C(0) R */
                    Z[nz++] = (Tok){0, T[i + 4].v + 1}; Z[nz++] = (Tok){0, 0}; for (long u = i + 5; u < nt; u++) Z[nz++] = T[u]; continue; }
                Z[nz++] = (Tok){0, 1}; for (long u = i + 4; u < nt; u++) Z[nz++] = T[u]; continue; }
            if (i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) {   /* NESTING (JN1): C(z odd) C(-1) L: inner tape behind the junction 1 after v, counter z+1 */
                nft = 0; nxc = t.v + 1; nname = "NEST"; nwp = 0; for (long u = 0; u < np; u++) WP[nwp++] = P[u]; WP[nwp++] = v;
                chainednest = chained; nNL = 0; for (long u = i + 2; u < nt; u++) NL[nNL++] = T[u]; goto startnest;
            }

            J = J_Q1; j = t.v + 2; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; continue; }
        if (t.ty == 1 && t.v % 2 && i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) {
            if (i + 2 == nt - 1 && T[i + 2].ty == 2 && T[i + 2].v == 0) {   /* agAI HCE: H(x odd) C(-1) E1(0) at the end: Q1(v, x) | E0(2), counter unchanged */
                BRR("HCE (H(odd) C(-1) E1(0))", "ASHCE", !chained && v >= 0 && v % 2 == 0);
                J = J_Q1; j = t.v; nz = 0; Z[nz++] = (Tok){3, 2}; continue; }
            /* agAI NEST2: H(x odd) C(-1) L: an inner tape behind the separator of v (JN0), counter x-1 */
            nft = 1; nxc = t.v - 1; nname = "NEST2"; nwp = 0; for (long u = 0; u < np; u++) WP[nwp++] = P[u]; WP[nwp++] = v;
            chainednest = chained; nNL = 0; for (long u = i + 2; u < nt; u++) NL[nNL++] = T[u]; goto startnest;
            if (getenv("DBG")) { fprintf(stderr, "DBGHC c=%ld v=%ld x=%ld tail:", c, v, t.v); for (long u = i + 1; u < nt && u < i + 6; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, " (%ld left)\n", nt - i - 1); } unk = "H(odd) followed by C(-1)"; return 0; }
        if (t.ty == 1 && t.v % 2 == 0) {   /* H(even x): the absorption junction Q0(x) (XR0 for x = 0, Q0R, Q0RE) or R0(x) = Q2(x,-1) (Q0R0) */
            P[np++] = v;
            if (i + 1 >= nt) { unk = "H(even) at the end"; return 0; }
            Tok n2 = T[i + 1];
            if (n2.ty == 0 && n2.v == -1) {
                if (t.v == 0) norule("R0 with x = 0");
                if (i + 2 >= nt || (T[i + 2].ty == 0 && T[i + 2].v == -1)) { unk = "R0: C(-1) then nothing or C(-1)"; return 0; }
                v = t.v; j = -1; J = J_Q2; nz = 0; for (long u = i + 2; u < nt; u++) Z[nz++] = T[u]; continue; }
            if ((n2.ty == 0 && n2.v >= 0) || n2.ty == 2) {
                if (n2.ty == 2 && t.v == 0 && n2.v == 0) BRR("XR0E (H(0) E1(0))", "XR0E", !chained);
                j = t.v; J = J_Q0; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; continue; }
            if (n2.ty == 1 && t.v >= 2) { j = t.v; J = J_Q0; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; continue; }
            if (n2.ty == 3 && i + 1 == nt - 1) { if (t.v == 0) norule("XR0 before E0"); j = t.v; J = J_Q0; nz = 0; Z[nz++] = n2; continue; }
            unk = "H(even) followed by H or E0"; return 0; }
        if (t.ty == 1) { J = J_Q2; j = t.v; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; if (nz == 0) { unk = "H at the end"; return 0; } continue; }
        if (t.ty == 3 && t.v % 2 == 1 && t.v >= 1 && i == nt - 1) { if (t.v == 1 && v < 0) norule("TR1 with x = 1 and no element"); J = J_T1; j = t.v; nz = 0; continue; }
        if (t.ty == 2 && t.v % 2 == 0 && t.v >= 2 && i == nt - 1) { J = J_T2; j = t.v; nz = 0; continue; }
        if (t.ty == 3 && t.v % 2 == 0 && t.v >= 0 && i == nt - 1) {   /* E0(even x): an EMPTY inner tape with counter x+1 (E0E), i.e. the inner T1(-1,1) with counter x (agAI; EMP for x >= 2 is T1(-1,1), T2(-1,2)) */
            if (v < 1) norule("E0(even) after a 0 element");
            
            if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
            nnest++; FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 0; depth++;
            if (depth > maxdepth) maxdepth = depth;
            if (t.v == 0) norule("E0E with n = 0 (inner counter 1)");
            c = t.v; np = 0; v = -1; j = 1; J = J_T1; nz = 0; empv = 1; continue; }
        if (t.ty == 2 && t.v % 2 == 1 && i == nt - 1) {   /* agAI NESTE: E1(odd x) at the end = H(x) C(-1) with nothing after: inner T1(-1,1), counter x-1 */
            
            if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
            BRR("NESTE (E1(odd) at the end)", "NESTE", !chained && v >= 0 && v % 2 == 0);
            nnest++; FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 1; depth++;
            if (depth > maxdepth) maxdepth = depth;
            c = t.v - 1; np = 0; v = -1; j = 1; J = J_T1; nz = 0; empv = 1; continue; }
        unk = t.ty == 3 ? "right pass meets E0(even or <3)" : t.ty == 2 ? "right pass meets E1(odd or 2)" : "right pass meets other"; return 0;
    }
}
/* ---- the real machine */
static unsigned char *tp; static long lo, hi; static long ks[MAXT]; static int nk; static long ma, mr;
static int parse(long p) {
    long f = lo; while (f < p && !tp[f]) f++;
    long l = p - 1; while (l >= f && !tp[l]) l--;
    if (f >= p || l != p - 2) return 0;
    long q = f, g; nk = 0; ma = 0; mr = 0;
#define NEXTGAP() ({ long _s = q + 1; while (_s <= l && !tp[_s]) _s++; long _g = (_s <= l) ? _s - q - 1 : -1; q = _s; _g; })
    g = NEXTGAP(); while (g == 2) { ma++; g = NEXTGAP(); }
    if (g != 1) return 0;
    long run = 0; int any = 0;
    for (;;) { g = NEXTGAP(); if (g == -1) break; if (g == 2) run++; else if (g == 3) { if (nk >= MAXT) return 0; ks[nk++] = run; run = 0; any = 1; } else return 0; }
    if (run != 0 || !any) return 0;
    while (nk > 1 && ks[nk - 1] == 0) { nk--; mr++; }
    return 1;
}
static int machine(long A0, long R0, long *in, int n, long long MAXST) {
    static int init = 0; static int W[6][2], D[6][2], S[6][2], H[6][2]; const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    long span = 1L << 24;
    if (!init) { init = 1; for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; } tp = malloc(2 * span); }
    memset(tp, 0, 2 * span); long j = span; tp[j++] = 1; for (long u = 0; u < A0; u++) { tp[j++] = 0; tp[j++] = 0; tp[j++] = 1; } tp[j++] = 0; tp[j++] = 1;
    for (int i = 0; i < n; i++) { for (long u = 0; u < in[i]; u++) { tp[j++] = 0; tp[j++] = 0; tp[j++] = 1; } tp[j++] = 0; tp[j++] = 0; tp[j++] = 0; tp[j++] = 1; }
    for (long i = 0; i < R0; i++) { tp[j++] = 0; tp[j++] = 0; tp[j++] = 0; tp[j++] = 1; }
    lo = span; long p = j + 1; hi = p; int st = 3;
    for (long long i = 1; i <= MAXST; i++) {
        int x = tp[p]; if (H[st][x]) return -1;
        tp[p] = W[st][x]; p += D[st][x]; st = S[st][x];
        int rec = 0; if (p > hi) { hi = p; rec = 1; } if (p < lo) lo = p;
        if (lo < 2 || hi > 2 * span - 2) return -2;
        if (rec && st == 3 && parse(p)) return 1;
    }
    return 0;
}

/* agBR: RESYNC=1 (with TAPECMP=1): after the last model state found on the tape, keep running the machine and print the
   first NRS (env, default 1) D right-turn tapes that parse as a depth-0 model state (no frame). */
static int pd0(unsigned char *tq, long f, long p, long l, char *out) {
    long q = f; if (!tq[q]) return 0; q++;
    long K = 0; while (q + 2 < p && !tq[q] && !tq[q+1] && tq[q+2]) { K++; q += 3; }
    if (!(q + 1 < p + 1 && !tq[q] && tq[q+1])) return 0; q += 2;   /* 01 */
    long gm[4096]; int gs[4096]; int ng = 0;   /* sep: 0 = 0001, 1 = '1', 2 = '0' then end, 3 = end */
    for (;;) { long m = 0; while (q + 2 < p && !tq[q] && !tq[q+1] && tq[q+2]) { m++; q += 3; }
        if (ng >= 4095) return 0;
        if (q == p) { gm[ng] = m; gs[ng++] = 3; break; }
        if (q + 3 < p && !tq[q] && !tq[q+1] && !tq[q+2] && tq[q+3]) { gm[ng] = m; gs[ng++] = 0; q += 4; continue; }
        if (tq[q]) { gm[ng] = m; gs[ng++] = 1; q++; continue; }
        if (q + 1 == p && !tq[q]) { gm[ng] = m; gs[ng++] = 2; q++; break; }
        return 0; }
    /* right part */
    char zb[8192]; int zn = 0; zb[0] = 0; long r = p; int blank = 1; for (long u = p; u <= l; u++) if (tq[u]) blank = 0;
    while (!blank) {
        int any = 0; for (long u = r; u <= l; u++) if (tq[u]) any = 1; if (!any) break;
        if (tq[r]) { zn += sprintf(zb + zn, " C-1"); r++; continue; }
        long x = 0; while (!tq[r] && tq[r+1] && tq[r+2] && !(tq[r+3])) { /* 011 followed by 0 */ x++; r += 3; }
        /* now at a 0 */
        if (tq[r]) return 0;
        int rest = 0; for (long u = r; u <= l; u++) if (tq[u]) rest = 1;
        if (!rest) { zn += sprintf(zb + zn, " E0(%ld)", x); break; }
        if (tq[r+1] && tq[r+2] && tq[r+3]) { zn += sprintf(zb + zn, " C%ld", x); r += 4; continue; }
        if (tq[r+1] && !tq[r+2]) { int rest2 = 0; for (long u = r + 2; u <= l; u++) if (tq[u]) rest2 = 1; if (!rest2) { zn += sprintf(zb + zn, " E1(%ld)", x); break; }
            zn += sprintf(zb + zn, " H%ld", x); r += 1; continue; }
        if (!tq[r+1]) { zn += sprintf(zb + zn, " H%ld", x); r += 1; continue; }
        return 0; }
    int n = sprintf(out, "K=%ld", K);
    int last = ng - 1;
    if (blank && last >= 1 && gs[last] == 2 && gm[last] == 0 && gs[last-1] == 0) {   /* HOME: ... 0001 0 | */
        long rr = 0; int e = last - 1; while (e >= 1 && gm[e] == 0 && gs[e - 1] == 0) { rr++; e--; }
        n += sprintf(out + n, " HOME r=%ld k:", rr); for (int u = 0; u <= e; u++) n += sprintf(out + n, " %s%ld", u > 0 && gs[u-1] == 1 ? "!" : "", gm[u]); return 1; }
    const char *J = 0; long v = -1, jj = gm[last];
    if (last >= 1) v = gm[last - 1];
    int psep = last >= 1 ? gs[last - 1] : -1;
    if (gs[last] == 3 && psep == 1) J = "Q1"; else if (gs[last] == 3 && psep != 1) J = blank ? "T1" : "Q2";
    else if (gs[last] == 2 && psep != 1) J = blank ? "T2" : "T2Z"; else if (gs[last] == 2 && psep == 1) J = "Q1Z0";
    if (!J) return 0;
    n += sprintf(out + n, " %s v=%ld j=%ld P:", J, last >= 1 ? v : -1, jj); for (int u = 0; u < last - 1; u++) n += sprintf(out + n, " %s%ld", u > 0 && gs[u-1] == 1 ? "!" : "", gm[u]);
    if (last >= 2 && gs[last-2] == 1) n += sprintf(out + n, " !v");
    n += sprintf(out + n, " |%s", zb); return 1;
}
static void machine_cmp(long A0, long R0, long *in, int n, long long MAXST) {
    static unsigned char *tq; long span = 1L << 24; if (!tq) tq = malloc(2 * span);
    static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,0}}, D[6][2] = {{1,-1},{-1,1},{-1,-1},{-1,1},{1,1},{-1,0}}, S[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
    memset(tq, 0, 2 * span); long x = span; tq[x++] = 1; for (long u = 0; u < A0; u++) { x += 2; tq[x++] = 1; } x++; tq[x++] = 1;
    for (int i = 0; i < n; i++) { for (long u = 0; u < in[i]; u++) { x += 2; tq[x++] = 1; } x += 3; tq[x++] = 1; } for (long i = 0; i < R0; i++) { x += 3; tq[x++] = 1; }
    long lo = span, hi = x + 1, p = x + 1; int st = 3; int k = (nrs > 0 && rsw[0] == 1) ? 1 : 0; long long tlast = 0;
    for (long long t = 1; t <= MAXST && k < nrs; t++) {
        int b = tq[p]; if (S[st][b] < 0) break; tq[p] = W[st][b]; p += D[st][b]; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p;
        if (st != 3) continue;
        long f = lo; while (!tq[f]) f++; long l = hi + 2; while (!tq[l]) l--;
        long L = strlen(rs[k]); if (l - f + 1 != L) continue;
        int eq = 1; for (long u = 0; u < L && eq; u++) if (tq[f + u] != rs[k][u] - '0') eq = 0;
        if (!eq) continue;
        if (!getenv("QUIETCMP")) printf("TAPECMP found model state %d (sweep %ld) at step %lld head offset %ld (model mark %ld)\n", k, rsw[k], t, p - f, rh[k]); k++; tlast = t;
    }
    if (k >= nrs && getenv("RESYNC")) { int want = getenv("NRS") ? atoi(getenv("NRS")) : 1, got = 0; int pdir = 1; static char ob[1 << 16];
        for (long long t = tlast + 1; t <= MAXST && got < want; t++) {
            int b = tq[p]; if (S[st][b] < 0) { printf("RESYNC halt at %lld\n", t); break; }
            int d = D[st][b]; int turn = (st == 3 && d < 0 && pdir > 0); pdir = d;
            if (turn) { long f = lo; while (!tq[f]) f++; long l = hi + 2; while (!tq[l]) l--; if (pd0(tq, f, p, l, ob)) { printf("RESYNC t=%lld %s\n", t, ob); got++; } }
            tq[p] = W[st][b]; p += d; st = S[st][b]; if (p < lo) lo = p; if (p > hi) hi = p; } }
    if (k < nrs) printf("TAPECMP NOT FOUND model state %d (sweep %ld): %.200s\n", k, rsw[k], rs[k]);
}
int main(void) {
    static long in[MAXT]; char *buf = malloc(1 << 20); long nm = 0, nmis = 0, nu = 0, nmfull = 0; int verb = getenv("VERB") != 0;
    if (getenv("T2OMC")) T2OMC = atol(getenv("T2OMC")); if (getenv("LJA")) LJA = atol(getenv("LJA")); if (getenv("LJB")) LJB = atol(getenv("LJB")); if (getenv("LJC")) LJC = atol(getenv("LJC")); if (getenv("LJD")) LJD = atol(getenv("LJD")); if (getenv("NEC")) NEC = atol(getenv("NEC")); if (getenv("NEX1")) NEX1 = atol(getenv("NEX1")); if (getenv("NEX2")) NEX2 = atol(getenv("NEX2")); if (getenv("NCMC")) NCMC = atol(getenv("NCMC")); if (getenv("LNNE")) LNNE = atol(getenv("LNNE")); if (getenv("LNNO")) LNNO = atol(getenv("LNNO")); if (getenv("LNC1")) LNC1 = atol(getenv("LNC1")); if (getenv("LNX1")) LNX1 = atol(getenv("LNX1")); if (getenv("LNC0")) LNC0 = atol(getenv("LNC0")); if (getenv("LNX0")) LNX0 = atol(getenv("LNX0")); if (getenv("LNE0")) LNE0 = atol(getenv("LNE0"));
    trace = getenv("TRACE") != 0; jsig = getenv("JSIG") != 0; jom = getenv("JOM") != 0; histon = getenv("HIST") != 0; zsigon = getenv("ZSIG") != 0; if (histon || zsigon) jom = 1; oldq0 = getenv("OLDQ0") != 0;
    long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0; int nomach = getenv("NOMACHINE") != 0;
    long long MAXST = getenv("MAXSTEPS") ? atoll(getenv("MAXSTEPS")) : 2000000000LL;
    char ureasons[64][64]; long ucount[64]; int nur = 0;
    long chain = getenv("CHAIN") ? atol(getenv("CHAIN")) : 0;
    if (chain) {   /* agAI: model-only chains HOME -> HOME (no machine): I' check at every HOME, unknown reasons */
        long tr = 0, viol = 0, unkc = 0, odds = 0; long maxm = 0, na0 = 0, nk1odd = 0, mina_k1odd = 1L << 60;
        while (fgets(buf, 1 << 20, stdin)) {
            int n = 0; char *s = buf, *e; long LA = A0; if (getenv("LINEA")) { LA = strtol(s, &e, 10); if (e == s) continue; s = e; } long R0 = strtol(s, &e, 10); if (e == s) continue; s = e;
            for (;;) { long v = strtol(s, &e, 10); if (e == s) break; in[n++] = v; s = e; }
            long A = LA;
            for (long it = 0; it < chain; it++) {
                unk = 0; lnhit = 0; rareflag = 0; int ok = model(A, R0, in, n); tr++;
                if (getenv("BROUT")) { static long brc[96]; long cap = atol(getenv("BROUT")); for (int u = 0; u < nnr; u++) if (nrhit[u] && brc[u]++ < cap) { printf("RAREB%d %ld %ld", u, A, R0); for (int w = 0; w < n; w++) printf(" %ld", in[w]); printf("\n"); } }
                if (!ok && getenv("BROUT")) { static long unkc2[96]; int f = -1; for (int u = 0; u < nur; u++) if (!strcmp(ureasons[u], unk)) f = u; if (f < 0 || unkc2[f]++ < atol(getenv("BROUT"))) { printf("RAREU %ld %ld", A, R0); for (int w = 0; w < n; w++) printf(" %ld", in[w]); printf(" # %s\n", unk); } }
                if (rareflag && getenv("RAREOUT")) { printf("RARE%d %ld %ld", rareflag, A, R0); for (int u = 0; u < n; u++) printf(" %ld", in[u]); printf("\n"); } rareflag = 0;
                if (lnhit && getenv("JHARVEST")) { printf("HARV %ld %ld", A, R0); for (int u = 0; u < n; u++) printf(" %ld", in[u]); printf("\n"); }
                if (!ok && getenv("JUNKOUT")) { printf("UNKH %ld %ld", A, R0); for (int u = 0; u < n; u++) printf(" %ld", in[u]); printf(" # %s\n", unk); }
                if (!ok) { unkc++; int f = -1; for (int u = 0; u < nur; u++) if (!strcmp(ureasons[u], unk)) f = u; if (f < 0 && nur < 64) { f = nur++; strcpy(ureasons[f], unk); ucount[f] = 0; } if (f >= 0) ucount[f]++; break; }
                int nodd = 0; for (long u = 0; u < nout; u++) if (outk[u] % 2) nodd++;
                if (nodd) odds++;
                int outI = getenv("CHAINI3") ? (outk[0] < 1 || nodd > 1 || (outk[0] % 2 && outa < 2)) : getenv("CHAINI1") ? (outk[0] % 2 || outk[0] < 2 || nodd > 1) : (outk[0] < 2 || nodd > 1 || (outk[0] % 2 && outa < 2));   /* agAR: I'' by default */
                if (outI && getenv("RAREOUT")) printf("RARE11 %ld %ld (next HOME outside the invariant)\n", A, R0);
                if (outk[0] % 2) { nk1odd++; if (outa < mina_k1odd) mina_k1odd = outa; }
                if (outI) { viol++; if (viol <= 5) { printf("OUTSIDE I'' it %ld a=%ld r=%ld k:", it, outa, outr); for (long u = 0; u < nout && u < 30; u++) printf(" %ld", outk[u]); printf("\n"); } }
                if (outa == 0 && getenv("CHAINA0") && ++na0 >= atol(getenv("CHAINA0"))) { if (getenv("CHAINPRINT0")) { printf("%ld", outr); for (long u = 0; u < nout; u++) printf(" %ld", outk[u]); printf("\n"); } break; }
                if (getenv("CHAINPRINT")) { printf("CH %ld %ld", outa, outr); for (long u = 0; u < nout; u++) printf(" %ld", outk[u]); printf("\n"); }   /* agBR: every HOME of the chain */
                if (getenv("CHAINPRINT0") && outa == 0) { printf("%ld", outr); for (long u = 0; u < nout; u++) printf(" %ld", outk[u]); printf("\n"); }
                if (nout > MAXT / 2) break;
                if (nout > maxm) maxm = nout;
                A = outa; R0 = outr; n = nout; for (long u = 0; u < nout; u++) in[u] = outk[u];
            }
        }
        if (jom) for (int u = 0; u < nev; u++) printf("EV %-70s %ld\n", evkey[u], evcnt[u]);
    if (jom) printf("J checked %ld states: JA viol %ld, JB viol %ld, JC viol %ld, JC2 viol %ld; creating branches %ld entered with Omega>0 %ld\n", jchecked, jviol[0], jviol[1], jviol[2], jc2viol, starcnt, starviol);
    if (jom) { printf("OMEGA hist:"); for (int u = 0; u < 8; u++) printf(" %ld", omh[u]); printf("\n"); }
        if (getenv("BROUT")) for (int u = 0; u < nnr; u++) printf("BRNAME %d %s %ld\n", u, nrname[u], nrcnt[u]);
        printf("CHAIN transitions %ld unknown %ld outside-I'' %ld homes-with-odd %ld k1-odd %ld (min a %ld) maxdepth %ld maxm %ld\n", tr, unkc, viol, odds, nk1odd, nk1odd ? mina_k1odd : -1, maxdepth, maxm);
        for (int u = 0; u < nur; u++) printf("  unknown: %-44s %ld\n", ureasons[u], ucount[u]);
        return 0;
    }
    while (fgets(buf, 1 << 20, stdin)) {
        int n = 0; char *s = buf, *e; long LA = A0; if (getenv("LINEA")) { LA = strtol(s, &e, 10); if (e == s) continue; s = e; } long R0 = strtol(s, &e, 10); if (e == s) continue; s = e;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; in[n++] = v; s = e; }
        A0 = LA; unk = 0; tapecmp = getenv("TAPECMP") != 0; nrs = 0; int ok = model(A0, R0, in, n);
        if (tapecmp) { machine_cmp(A0, R0, in, n, MAXST); for (int u = 0; u < nrs; u++) free(rs[u]); }
        if (!ok) { nu++; int f = -1; for (int u = 0; u < nur; u++) if (!strcmp(ureasons[u], unk)) f = u; if (f < 0 && nur < 64) { f = nur++; strcpy(ureasons[f], unk); ucount[f] = 0; } if (f >= 0) ucount[f]++;
            if (verb) printf("UNKNOWN %s (sweep %ld): %s", unk, sweeps, buf);
            if (getenv("PRINTOUT")) { int res = machine(A0, R0, in, n, MAXST); if (res == 1) { printf("OUTU %ld %ld", ma, mr); for (long u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); } else printf("OUTU-FAIL %d\n", res); }
            continue; }
        if (getenv("SHOWNR")) { int hit = 0; for (int u = 0; u < nnr; u++) if (nrhit[u] && strstr(nrname[u], getenv("SHOWNR"))) hit = 1; if (hit) printf("NRHIT %s", buf); if (getenv("ONLYNR")) continue; }
        if (nomach) { if (!getenv("QUIETMODEL")) { printf("MODEL a=%ld r=%ld k:", outa, outr); for (long u = 0; u < nout; u++) printf(" %ld", outk[u]); printf("\n"); } nm++; { int any = 0; for (int u = 0; u < nnr; u++) if (nrhit[u]) { nrlines[u]++; any = 1; } if (!any) nmfull++; } if (getenv("LINEBR")) printf("LB%s\n", linebr); continue; }
        int res = machine(A0, R0, in, n, MAXST);
        int eq = res == 1 && ma == outa && mr == outr && nk == nout; for (long u = 0; eq && u < nk; u++) if (ks[u] != outk[u]) eq = 0;
        if (eq && getenv("PRINTOUT")) { printf("OUT %ld %ld", ma, mr); for (long u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); }
        if (!eq && res == 1 && getenv("PRINTOUT")) { printf("OUTM %ld %ld", ma, mr); for (long u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); }
        if (eq && getenv("LINEBR")) printf("LB%s\n", linebr);
        if (eq) { nm++; int any = 0; for (int u = 0; u < nnr; u++) if (nrhit[u]) { nrlines[u]++; any = 1; } if (!any) nmfull++; if (verb) printf("MATCH sweeps %ld: %s", sweeps, buf); }
        else { nmis++; for (int u = 0; u < nnr; u++) if (nrhit[u]) nrmis[u]++;
            if (getenv("MISBR")) { printf("MISBR"); for (int u = 0; u < nnr; u++) if (nrhit[u]) printf(" [%s]", nrname[u]); printf("\n"); }
            printf("MISMATCH (machine res %d) sweeps %ld: %s  model a=%ld r=%ld k:", res, sweeps, buf, outa, outr); for (long u = 0; u < nout && u < 60; u++) printf(" %ld", outk[u]); printf("\n   machine a=%ld r=%ld k:", ma, mr); for (long u = 0; u < nk && u < 60; u++) printf(" %ld", ks[u]); printf("\n"); }
    }
    if (jom) for (int u = 0; u < nev; u++) printf("EV %-70s %ld\n", evkey[u], evcnt[u]);
    if (jom) printf("J checked %ld states: JA viol %ld, JB viol %ld, JC viol %ld, JC2 viol %ld; creating branches %ld entered with Omega>0 %ld\n", jchecked, jviol[0], jviol[1], jviol[2], jc2viol, starcnt, starviol);
    if (jom) { printf("OMEGA hist:"); for (int u = 0; u < 8; u++) printf(" %ld", omh[u]); printf("\n"); }
    printf("SUMMARY match %ld mismatch %ld unknown %ld   (nest %ld merge %ld norm %ld maxdepth %ld)\n", nm, nmis, nu, nnest, nmerge, nnorm, maxdepth);
    for (int u = 0; u < nur; u++) printf("  unknown: %-44s %ld\n", ureasons[u], ucount[u]);
    printf("  matches whose every transition has a RULE composition: %ld of %ld\n", nmfull, nm);
    for (int u = 0; u < nrd; u++) printf("  ruled (agBW): %-40s by %-10s %ld times\n", rdname[u], rdrule[u], rdcnt[u]);
    for (int u = 0; u < nnr; u++) printf("  no rule yet: %-40s %ld times, in %ld matched lines, %ld mismatched lines\n", nrname[u], nrcnt[u], nrlines[u], nrmis[u]);
}
