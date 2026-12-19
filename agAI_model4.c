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
static long outk[MAXT], nout, outa, outr;
enum { J_HOME, J_Q1, J_Q2, J_T1, J_T2, J_Q0, J_R0 };
#define MAXD 64
static long FC[MAXD], *FP[MAXD], FN[MAXD]; static int FT[MAXD]; static int depth; static long maxdepth, nnest, nmerge, nq0;
/* transitions of the model that are not (yet) a composition of RULEs of agAE_rules.rule: counted per input line */
static const char *nrname[32]; static long nrcnt[32], nrlines[32]; static int nnr; static int nrhit[32];
static void norule(const char *why) { int f = -1; for (int u = 0; u < nnr; u++) if (!strcmp(nrname[u], why)) f = u; if (f < 0) { f = nnr++; nrname[f] = why; } nrcnt[f]++; nrhit[f] = 1; }
#define NONE (-1)
static long sweeps; static int trace, oldq0; static long prerest;
static int model(long a0, long r0, long *k, long m) {
    long c = a0; int J = J_HOME; long v = 0, j = 0, r = r0; np = 0; for (long i = 0; i < m; i++) P[np++] = k[i]; nz = 0; sweeps = 0; depth = 0; memset(nrhit, 0, sizeof nrhit);
    for (;;) {
        if (++sweeps > 2000000) { unk = "too many sweeps"; return 0; }
        if (trace) { fprintf(stderr, "S%ld d=%d c=%ld %s v=%ld j=%ld r=%ld P[%ld]:", sweeps, depth, c, (const char*[]){"HOME","Q1","Q2","T1","T2","Q0","R0"}[J], v, j, r, np); for (long u = (np > 8 ? np - 8 : 0); u < np; u++) fprintf(stderr, " %ld", P[u]); fprintf(stderr, " Z[%ld]:", nz); for (long u = 0; u < nz && u < 8; u++) fprintf(stderr, " %c%ld", "CHEe"[Z[u].ty], Z[u].v); fprintf(stderr, "\n"); }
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
        if (J == J_R0) { unk = "R0 left pass"; return 0; }
        /* ---- left pass: build T; check obstruction */
        nt = 0; long npre = np; /* elements restored before the pass: P[0..np-1] and (v) */
        for (long i = 0; i < np; i++) T[nt++] = (Tok){0, P[i]};
        long nconv; int qfirst = 0;   /* number of leading tokens of T that are converted in this pass (restored before) */
        if (J == J_Q0) {   /* agAI: the absorption junction as a left pass: T = C(P) C(p) H(X+2) C(y-1) Z' | H(X+2) E1(y-1) | E1(X+2)
                              (Q0Lg/Q0L0/Q0LE, Q0X/Q0X1/Q0XZ/Q0XE/Q0XEZ, SW..; the right pass then meets H(X+2) again: Q0R/Q0R0/Q0RE) */
            if (np < 1) { unk = "Q0 with no element before X"; return 0; }
            if (j % 2) { unk = "Q0: X odd"; return 0; }
            if (np == 1) { qfirst = 1; if (P[0] == 0 || c == NONE || c == 0 || !(nz >= 1 && ((Z[0].ty == 0 && Z[0].v >= 1)))) norule("Q0 with p first (no Q0X1 form)"); }
            nconv = np;
            if (nz >= 1 && Z[0].ty == 0 && Z[0].v >= 0) { T[nt++] = (Tok){1, j + 2}; T[nt++] = (Tok){0, Z[0].v - 1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
            else if (nz == 1 && Z[0].ty == 2 && Z[0].v >= 1) { T[nt++] = (Tok){1, j + 2}; T[nt++] = (Tok){2, Z[0].v - 1}; }
            else if (nz == 1 && Z[0].ty == 2 && Z[0].v == 0) { T[nt++] = (Tok){2, j + 2}; }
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
                else if (nz >= 2 && Z[0].ty == 1 && Z[0].v >= 1) { T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){1, Z[0].v - 1}; for (long i = 1; i < nz; i++) T[nt++] = Z[i]; }
                else if (nz == 1 && Z[0].ty == 2 && Z[0].v == 0) T[nt++] = (Tok){3, j + 2};
                else if (nz == 1 && Z[0].ty == 3 && Z[0].v >= 1) { T[nt++] = (Tok){0, j + 1}; T[nt++] = (Tok){3, Z[0].v - 1}; }
                else { if (getenv("DBG") && nz && Z[0].ty == 1) { fprintf(stderr, "DBG Q2H c=%ld v=%ld j=%ld Z:", c, v, j); for (long u = 0; u < nz && u < 6; u++) fprintf(stderr, " %c%ld", "CHEe"[Z[u].ty], Z[u].v); fprintf(stderr, " (nz %ld)\n", nz); }
                unk = nz && Z[0].ty == 0 ? "Q2 meets C(-1) (nesting)" : nz && Z[0].ty == 1 ? "Q2 meets H" : nz && Z[0].ty == 3 ? "Q2 meets E0" : "Q2 meets E1(x>0)"; return 0; } }
            else if (J == J_T1) { if (j % 2 == 0 || j < 1) { unk = "T1 with x even or < 1"; return 0; }  if (v < 0) { unk = "T1 left pass with no element (x != 3 path)"; return 0; } T[nt++] = (Tok){2, j + 1}; }
            else if (J == J_T2) { if (j % 2 || j < 2) { unk = "T2 with x odd or < 2"; return 0; } if (v < 0) { unk = "T2 left pass with no element"; return 0; } T[nt++] = (Tok){0, j}; T[nt++] = (Tok){2, 0}; }
        }
        (void)npre;
        /* obstruction: converting T[i] (i < nconv, i >= 1; T[0] at the left end) needs run of T[i+1] even.
           For the junction element v the junction rules handle it (Q1: XL; Q2: YL+SW with j+1 even; T1/T2 even) */
        long stop = -1;
        for (long i = nconv - 1; i >= (getenv("NOLT0OBS") ? 1 : 0); i--) {
            if (T[i].ty != 0) { unk = "left pass over a non-C restored token"; return 0; }
            long nb = (i + 1 < nt && T[i + 1].ty == 0) ? T[i + 1].v : (i + 1 < nt && T[i + 1].ty == 1 ? T[i + 1].v : 0);
            if (i + 1 < nt && (T[i + 1].ty == 0 || T[i + 1].ty == 1) && nb % 2 != 0) {
                if (T[i + 1].ty == 1) { unk = "obstruction at H"; return 0; }
                stop = i; break; }
        }
        if (J == J_HOME) { /* HOME: also the zero segments may be SZ-converted (k_i = 0 with an odd right neighbour) */
            for (long i = nconv - 1; i >= 1 && stop < 0; i--) ; }
        if (stop >= 0) {
            long i = stop; if (T[i].v < 0 || T[i].v % 2) { unk = "SWO with v odd"; return 0; } if (i == 0 && T[i].v < 2) { unk = "SWO at the first element with v < 2"; return 0; }
            if (!(i + 2 < nt && T[i + 2].ty == 0 && T[i + 2].v >= 0)) { unk = "SWO: token after the odd one not C(>=0)"; return 0; }
            np = 0; for (long u = 0; u < i; u++) P[np++] = T[u].v; v = T[i].v; j = T[i + 1].v; J = J_Q1;
            nz = 0; Z[nz++] = (Tok){0, T[i + 2].v + 1}; for (long u = i + 3; u < nt; u++) Z[nz++] = T[u];
            continue;   /* this was a partial sweep (no left end) */
        }
        /* ---- left end */
        if (nt < 2) { unk = "list too short"; return 0; }
        if (c == 0 && depth > 0) {   /* the inner counter is 0: the inner list merges into the outer element w */
            nmerge++;
            if (FT[depth - 1] == 1) {   /* agAI MERGE2: inner tape behind a separator: C(t1) H(x) rest -> Q2(w+t1+1, x) | rest */
                norule("MERGE2");
                if (getenv("DBG")) { fprintf(stderr, "DBGM2 w=%ld T:", FP[depth-1][FN[depth-1]-1]); for (long u = 0; u < nt && u < 5; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); }
                if (!(nt >= 2 && T[0].ty == 0 && T[0].v >= 0)) { unk = "MERGE2: first inner token not C(>=0)"; return 0; }
                depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v + 1;
                long nu = 0; for (long u = 0; u < FN[depth] - 1; u++) U[nu++] = (Tok){0, FP[depth][u]}; U[nu++] = (Tok){0, X}; free(FP[depth]);
                prerest = nu; for (long u = 1; u < nt; u++) U[nu++] = T[u];
                memcpy(T, U, nu * sizeof(Tok)); nt = nu; goto rightpass; }
            if (T[0].v < 2 || T[0].v % 2 || T[1].v % 2) norule("MERGE with t1 odd or 0, or t2 odd");
            if (T[0].ty != 0 || T[0].v < 0) { unk = "merge: first inner token not C(>=0)"; return 0; }
            if (nt == 2 && T[1].ty == 2 && T[1].v >= 1 && T[1].v % 2 == 0) {   /* merge before the end marker E1(x): Q0(w+t1) | E1(x+1) (MERGE) */
                if (T[0].v < 2 || T[0].v % 2) norule("MERGE with t1 odd or 0, or t2 odd");
                depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v;
                np = FN[depth] - 1; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
                nz = 0; Z[nz++] = (Tok){2, T[1].v + 1}; J = J_Q0; j = X; continue; }
            if (nt < 2 || T[1].ty != 0 || T[1].v < 0) { if (getenv("DBG")) { fprintf(stderr, "DBGM w=%ld T:", FP[depth-1][FN[depth-1]-1]); for (long u = 0; u < nt && u < 5; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); }
                unk = "merge: second inner token not C(>=0)"; return 0; }
            depth--; c = FC[depth]; long X = FP[depth][FN[depth] - 1] + T[0].v;
            np = FN[depth] - 1; memcpy(P, FP[depth], np * sizeof(long)); free(FP[depth]);
            nz = 0; Z[nz++] = (Tok){0, T[1].v + 1}; for (long u = 2; u < nt; u++) Z[nz++] = T[u];
            J = J_Q0; j = X; continue;
        }
        if (c != NONE) {
            if (T[0].ty != 0 || T[0].v < 2 || T[0].v % 2) { unk = "LT: first element not even>=2"; return 0; }
            if (T[1].ty == 0 && T[1].v % 2) { unk = "LT: second run odd"; return 0; }
            if (c >= 1) c--; else c = NONE;
        } else {
            if (T[0].ty != 0 || T[0].v < 2 || T[0].v % 2) { unk = "bouncer: t1 not C(even>=2)"; return 0; }
            if (T[1].ty != 0 || T[1].v < 0) { unk = "bouncer: t2 not C(>=0)"; return 0; }
            if (T[1].v % 2) { unk = "SWL: second run odd"; return 0; }
            if (nt < 4 || T[2].ty != 0 || T[2].v < 0 || T[2].v % 2) { unk = "bouncer: t3 not C(even)"; return 0; }
            c = T[0].v + 4 * T[1].v + 6;
            if (T[2].v == 0 && T[3].ty == 2 && T[3].v == 0 && nt == 4) { np = 0; v = -1; j = 3; J = J_T1;
                /* T1F, T2F */ if (c < 2) { unk = "single element with c < 2"; return 0; } c -= 2; nout = 1; outk[0] = 4; outr = 0; outa = c; return 1; }
            if (!(T[3].ty == 0 && T[3].v >= 0)) { unk = "bouncer: t4 not C(>=0)"; return 0; }
            long nu = 0; U[nu++] = (Tok){0, T[2].v + 2}; U[nu++] = (Tok){0, T[3].v - 1}; for (long i = 4; i < nt; i++) U[nu++] = T[i];
            memcpy(T, U, nu * sizeof(Tok)); nt = nu;
        }
        /* ---- right pass */
        rightpass: ;
        np = 0; long i = 0;
        for (; i < nt; i++) { if (T[i].ty == 0 && T[i].v >= 0 && (T[i].v % 2 == 0 || i < prerest)) P[np++] = T[i].v; else break; }
        prerest = 0;
        if (i >= nt) { unk = "right pass ran off the list"; return 0; }
        Tok t = T[i];
        if (t.ty == 2 && t.v == 0) {
            if (c == NONE) { J = J_HOME; r = 0; while (np > 1 && P[np - 1] == 0) { np--; r++; } continue; }
            if (depth > 0) { J = J_HOME; r = 0; while (np > 1 && P[np - 1] == 0) { np--; r++; } continue; }
            nout = np; memcpy(outk, P, np * sizeof(long)); outr = 0; while (nout > 1 && outk[nout - 1] == 0) { nout--; outr++; } outa = c; return 1; }
        if (np == 0) { unk = "right pass stops at the first token"; return 0; }
        v = P[--np];
        if (t.ty == 0 && (t.v % 2 != 0)) { /* C(odd z), z >= -1 */
            if (i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) {   /* NESTING: push the outer frame (c, P with v last) */
                nnest++;
                if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
                if (c == NONE) { unk = "nesting without counter"; return 0; }
                if (i + 2 == nt - 1 && T[i + 2].ty == 2 && T[i + 2].v == 0) {   /* NEST0: only E1(0) after C(-1) [OBSERVED: z = 1, v = 4] */
                    if (t.v != 1 || v != 4) { unk = "NEST0 with z != 1 or v != 4"; return 0; }
                    norule("NEST0 (only E1(0) after C(-1))");
                    if (c < 3) { unk = "NEST0 with c < 3"; return 0; }
                    FC[depth] = c - 3; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 0; depth++;
                    if (depth > maxdepth) maxdepth = depth;
                    c = 4; np = 1; P[0] = 2; r = 0; J = J_HOME; continue;
                }
                if (i + 3 == nt - 1 && T[i + 2].ty == 0 && T[i + 2].v == 0 && T[i + 3].ty == 2 && T[i + 3].v == 0) {   /* NEST1 [OBSERVED]: inner T1(-1,3) -> T2(-1,4) -> HOME([4]) */
                    if (t.v != 1 || v < 1) norule("NEST1 with z != 1 or v = 0");
                    if (t.v + 1 < 2) { unk = "NEST1 with inner counter < 2"; return 0; }
                    FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 0; depth++;
                    if (depth > maxdepth) maxdepth = depth;
                    c = t.v + 1 - 2; np = 1; P[0] = 4; r = 0; J = J_HOME; continue; }
                if (!(i + 3 < nt && T[i + 2].ty == 0 && T[i + 2].v >= 0 && T[i + 3].ty == 0 && T[i + 3].v >= 0)) {
                    if (getenv("DBG")) { fprintf(stderr, "DBGN c=%ld v=%ld z=%ld tail:", c, v, t.v); for (long u = i + 2; u < nt && u < i + 6; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, "\n"); }
                    unk = "nesting: fewer than 2 C tokens after C(-1)"; return 0; }
                if (T[i + 2].v % 2 || T[i + 3].v % 2 || v < 2) norule("NEST with t1 or t2 odd or v < 2");
                FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 0; depth++;
                if (depth > maxdepth) maxdepth = depth;
                c = t.v + 1;   /* inner counter j = z+2, minus the inner LT */
                long nu = 0; U[nu++] = (Tok){0, T[i + 2].v + 2}; U[nu++] = (Tok){0, T[i + 3].v - 1}; for (long u = i + 4; u < nt; u++) U[nu++] = T[u];
                memcpy(T, U, nu * sizeof(Tok)); nt = nu; goto rightpass;
            }
            if (i + 1 < nt && T[i + 1].ty == 1 && T[i + 1].v == 0) { unk = "odd run followed by H(0)"; return 0; }
            J = J_Q1; j = t.v + 2; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; continue; }
        if (t.ty == 1 && t.v % 2 && i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) {
            if (i + 3 < nt && T[i + 2].ty == 0 && T[i + 2].v >= 0 && T[i + 3].ty == 0 && T[i + 3].v >= 0) {   /* agAI NEST2: H(x odd) C(-1) C(t1) C(t2): inner tape behind the separator of v, counter x-1 */
                if (c == NONE) { unk = "NEST2 without counter"; return 0; }
                if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
                norule("NEST2 (H(odd) C(-1))");
                nnest++; FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 1; depth++;
                if (depth > maxdepth) maxdepth = depth;
                c = t.v - 1;
                long nu = 0; U[nu++] = (Tok){0, T[i + 2].v + 2}; U[nu++] = (Tok){0, T[i + 3].v - 1}; for (long u = i + 4; u < nt; u++) U[nu++] = T[u];
                memcpy(T, U, nu * sizeof(Tok)); nt = nu; goto rightpass; }
            if (i + 3 < nt && T[i + 2].ty == 1 && ((T[i + 3].ty == 0 && T[i + 3].v >= 0) || (T[i + 3].ty == 2 && T[i + 3].v == 0))) {   /* agAI NEST2H: H(x odd) C(-1) H(h) C(y) rest: inner record Q2(-1,h) | H(y+2) rest, counter x-1;
                                       H(x) C(-1) H(1) E1(0): inner T1(-1,3) -> T2(-1,4) -> HOME([4]) */
                if (c == NONE) { unk = "NEST2 without counter"; return 0; }
                if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
                norule("NEST2H (H(odd) C(-1) H)");
                if (T[i + 3].ty == 2 && T[i + 2].v != 1) { unk = "NEST2H E1 with h != 1"; return 0; }
                if (T[i + 3].ty == 2 && t.v - 1 < 2) { unk = "NEST2H E1 with inner counter < 2"; return 0; }
                nnest++; FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 1; depth++;
                if (depth > maxdepth) maxdepth = depth;
                c = t.v - 1;
                if (T[i + 3].ty == 2) { c -= 2; np = 1; P[0] = 4; r = 0; J = J_HOME; continue; }
                long h = T[i + 2].v, y = T[i + 3].v; nz = 0; Z[nz++] = (Tok){1, y + 2}; for (long u = i + 4; u < nt; u++) Z[nz++] = T[u];
                np = 0; v = -1; j = h; J = J_Q2; continue; }
            if (getenv("DBG")) { fprintf(stderr, "DBGHC c=%ld v=%ld x=%ld tail:", c, v, t.v); for (long u = i + 1; u < nt && u < i + 6; u++) fprintf(stderr, " %c%ld", "CHEe"[T[u].ty], T[u].v); fprintf(stderr, " (%ld left)\n", nt - i - 1); } unk = "H(odd) followed by C(-1)"; return 0; }
        if (t.ty == 1 && t.v % 2 == 0) {   /* H(even x): the absorption junction Q0(x) (XR0 for x = 0, Q0R, Q0RE) or R0(x) = Q2(x,-1) (Q0R0) */
            P[np++] = v;
            if (i + 1 >= nt) { unk = "H(even) at the end"; return 0; }
            Tok n2 = T[i + 1];
            if (n2.ty == 0 && n2.v == -1) {
                if (t.v == 0) { unk = "H(0) followed by C(-1)"; return 0; }
                if (i + 2 >= nt || (T[i + 2].ty == 0 && T[i + 2].v == -1)) { unk = "R0: C(-1) then nothing or C(-1)"; return 0; }
                v = t.v; j = -1; J = J_Q2; nz = 0; for (long u = i + 2; u < nt; u++) Z[nz++] = T[u]; continue; }
            if ((n2.ty == 0 && n2.v >= 0) || n2.ty == 2) {
                if (n2.ty == 2 && t.v == 0 && n2.v == 0) norule("XR0E (H(0) E1(0))");
                j = t.v; J = J_Q0; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; continue; }
            unk = "H(even) followed by H or E0"; return 0; }
        if (t.ty == 1) { J = J_Q2; j = t.v; nz = 0; for (long u = i + 1; u < nt; u++) Z[nz++] = T[u]; if (nz == 0) { unk = "H at the end"; return 0; } continue; }
        if (t.ty == 3 && t.v % 2 == 1 && t.v >= 1 && i == nt - 1) { if (t.v == 1 && v < 0) norule("TR1 with x = 1 and no element"); J = J_T1; j = t.v; nz = 0; continue; }
        if (t.ty == 2 && t.v % 2 == 0 && t.v >= 2 && i == nt - 1) { J = J_T2; j = t.v; nz = 0; continue; }
        if (t.ty == 3 && t.v % 2 == 0 && t.v >= 2 && i == nt - 1) {   /* E0(even x): an EMPTY inner tape with counter x+1 [OBSERVED] */
            if (v < 1) norule("E0(even) after a 0 element");
            if (c == NONE) { unk = "E0(even) without counter"; return 0; }
            if (depth >= MAXD - 1) { unk = "nesting too deep"; return 0; }
            if (t.v + 1 < 3) { unk = "E0(even) with inner counter < 3"; return 0; }
            nnest++; FC[depth] = c; FN[depth] = np + 1; FP[depth] = malloc((np + 1) * sizeof(long)); memcpy(FP[depth], P, np * sizeof(long)); FP[depth][np] = v; FT[depth] = 0; depth++;
            if (depth > maxdepth) maxdepth = depth;
            c = t.v + 1 - 3; np = 1; P[0] = 2; r = 0; J = J_HOME; continue; }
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
int main(void) {
    static long in[MAXT]; char *buf = malloc(1 << 20); long nm = 0, nmis = 0, nu = 0, nmfull = 0; int verb = getenv("VERB") != 0;
    trace = getenv("TRACE") != 0; oldq0 = getenv("OLDQ0") != 0;
    long A0 = getenv("HOMEA") ? atol(getenv("HOMEA")) : 0; int nomach = getenv("NOMACHINE") != 0;
    long long MAXST = getenv("MAXSTEPS") ? atoll(getenv("MAXSTEPS")) : 2000000000LL;
    char ureasons[64][64]; long ucount[64]; int nur = 0;
    while (fgets(buf, 1 << 20, stdin)) {
        int n = 0; char *s = buf, *e; long R0 = strtol(s, &e, 10); if (e == s) continue; s = e;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; in[n++] = v; s = e; }
        unk = 0; int ok = model(A0, R0, in, n);
        if (!ok) { nu++; int f = -1; for (int u = 0; u < nur; u++) if (!strcmp(ureasons[u], unk)) f = u; if (f < 0 && nur < 64) { f = nur++; strcpy(ureasons[f], unk); ucount[f] = 0; } if (f >= 0) ucount[f]++;
            if (verb) printf("UNKNOWN %s (sweep %ld): %s", unk, sweeps, buf);
            if (getenv("PRINTOUT")) { int res = machine(A0, R0, in, n, MAXST); if (res == 1) { printf("OUTU %ld %ld", ma, mr); for (long u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); } else printf("OUTU-FAIL %d\n", res); }
            continue; }
        if (nomach) { printf("MODEL a=%ld r=%ld k:", outa, outr); for (long u = 0; u < nout; u++) printf(" %ld", outk[u]); printf("\n"); nm++; continue; }
        int res = machine(A0, R0, in, n, MAXST);
        int eq = res == 1 && ma == outa && mr == outr && nk == nout; for (long u = 0; eq && u < nk; u++) if (ks[u] != outk[u]) eq = 0;
        if (eq && getenv("PRINTOUT")) { printf("OUT %ld %ld", ma, mr); for (long u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); }
        if (!eq && res == 1 && getenv("PRINTOUT")) { printf("OUTM %ld %ld", ma, mr); for (long u = 0; u < nk; u++) printf(" %ld", ks[u]); printf("\n"); }
        if (eq) { nm++; int any = 0; for (int u = 0; u < nnr; u++) if (nrhit[u]) { nrlines[u]++; any = 1; } if (!any) nmfull++; if (verb) printf("MATCH sweeps %ld: %s", sweeps, buf); }
        else { nmis++; printf("MISMATCH (machine res %d) sweeps %ld: %s  model a=%ld r=%ld k:", res, sweeps, buf, outa, outr); for (long u = 0; u < nout && u < 60; u++) printf(" %ld", outk[u]); printf("\n   machine a=%ld r=%ld k:", ma, mr); for (long u = 0; u < nk && u < 60; u++) printf(" %ld", ks[u]); printf("\n"); }
    }
    printf("SUMMARY match %ld mismatch %ld unknown %ld   (nest %ld merge %ld q0 %ld maxdepth %ld)\n", nm, nmis, nu, nnest, nmerge, nq0, maxdepth);
    for (int u = 0; u < nur; u++) printf("  unknown: %-44s %ld\n", ureasons[u], ucount[u]);
    printf("  matches whose every transition has a RULE composition: %ld of %ld\n", nmfull, nm);
    for (int u = 0; u < nnr; u++) printf("  no rule yet: %-40s %ld times, in %ld matched lines\n", nrname[u], nrcnt[u], nrlines[u]);
}
