/* rule_check_lv.c (2026-12-31, agent DT): a PROTOTYPE copy of rule_check.c with one change (9), for the coordinator to
 * decide on.  It is not rule_check.c; certificates for the project are still checked by rule_check.c.
 *   (9) LEVEL MATCHING.  APPLY searches the split  side = context + P'  in a third way: the canonical side with every
 *       literal cell on the head side of a plain variable block moved to its far side by the identity
 *       (c u)^e c = c (u c)^e  (farfloat below).  canon puts constant copies on the HEAD side (w^(e+k) = w^e w^k with
 *       w^k next to the head), so the unmodified APPLY can never match an instance w^e that is the head end of a longer
 *       block w^(e+k) -- exactly the induction hypothesis of a level recursion, whose low digits sit next to the head.
 *       Soundness: every move is an identity of strings for all values of the variables; the moved side is used only to
 *       choose the split, and the context keeps the moved items, so  context + P'  is the same string as the side.
 *       Nothing else changes (STEP, canon, formeq, forms, DFA, set blocks are as in rule_check.c).
 *       Tests: agDT_lv_tests/run.sh.  Regression: same verdict as rule_check.c on every *.rule file of the repo.
 *
 * rule_check.c (2026-12-18, bear, agent F): an independent checker for non-halting proofs written with
 * SYMBOLIC EXPONENTS and INDUCTION ("rule" certificates).  It complements cert_check.c (regular languages),
 * which cannot express counting relations such as "while there is a defect, the left block is long".
 *
 *   ./_build/rule_check CERTFILE      -> "PASS <spec> (non-halting)"   if a CYCLE line is verified
 *                                        "RULES OK <spec> <r>"          if all r rules hold but there is no CYCLE
 *                                        "FAIL line <l>: <reason>"      otherwise
 *
 * ---------------------------------------------------------------------------------------------------------
 * Objects.
 *   Variables n, m, p, q, s range over the naturals 0, 1, 2, ...  (q and s added 2026-12-20, coordinator: NV 3 -> 5;
 *   the code is generic in NV.)  An exponent is  c_n*n + c_m*m + c_p*p + c_q*q + c_s*s + k  with
 *   natural coefficients.  A configuration (a "form") is
 *       state,  L = x_1 ... x_r  (tape left of the head, far end first),  R = y_1 ... y_s (head cell first)
 *   where every x_i / y_j is a word over {0,1} raised to an exponent.  A side may be marked with $ (written
 *   at its far end): then beyond it the tape is blank (all 0).  A side without $ is a WINDOW: the cells
 *   beyond it are unknown context, and a proof may never read them.  The head reads the first cell of R
 *   (if R is empty and marked $, a blank 0).
 *
 * Certificate (text; '#' starts a comment):
 *   SPEC <machine in bbchallenge notation>
 *   RULE <name> DIRECT | RULE <name> INDUCTION <var>
 *   P <state> <L tokens> | <R tokens>          tokens: 0110  or  10^2n+1  ($ first in L / last in R = blank end)
 *   Q <state> <L tokens> | <R tokens>
 *   DIRECT proof:     lines  STEP <k>  |  APPLY <rule> [v:=expr ...]   then END
 *   INDUCTION proof:  BASE  <lines>  INDSTEP  <lines>  END
 *   CYCLE <rule> START <t> AT [v=<int> ...] NEXT [v:=expr ...]
 *   or a CLOSED SET OF FORMS (instead of CYCLE; forms may name each other in any order):
 *   FORM <name>  then  F <state> <L> | <R>  then one justification:
 *       SPLIT L|R <child0> <child1>      the unknown cell just beyond that (window) side is 0 or 1
 *       SPLITVAR <v> <child0> <child1>   v = 0 or v = v+1
 *       GO  <proof lines>  TO <form> [v:=expr ...]
 *       EMPTY                            an @ side allows no context (the form has no member)
 *   A window side of a form may carry @q,q,...  (L: first token, R: last token): its context is then in
 *   the language of the DFA given once, before the forms, as  DFA n  and n rows "acc d0 d1".
 *   INIT <form> START <t> AT [v=<int> ...]
 *
 * What is checked.
 *   STEP k   : k machine steps on the symbolic form.  A step needs the head cell CONCRETE: it must be a
 *              literal cell (a word with a constant exponent, which is expanded into cells).  A cell inside
 *              a block with a variable exponent is never read: "head crosses an exponent" is a failure.
 *              So a run of STEPs is the same computation for every value of the variables.  Reading a
 *              halting transition, or a cell beyond a window side, is a failure.
 *   APPLY    : an earlier rule (or, in INDSTEP, the rule being proved, see below) instantiated with the
 *              substitution v := expr (natural coefficients, so naturals go to naturals).  The current form
 *              must be  (context) + P'  on each side (P' = the instantiated P; on a $ side of P' the side
 *              must match whole) and the state must agree; it becomes (context) + Q'.
 *   RULE     : DIRECT: starting from P, the proof lines end exactly at Q.
 *              INDUCTION v: BASE starts from P[v:=0] and ends at Q[v:=0]; INDSTEP starts from P[v:=v+1] and
 *              ends at Q[v:=v+1], and may APPLY the rule itself only with v := v (other variables free).
 *   CYCLE    : rule X is POSITIVE (every instance makes >= 1 machine step), Q_X equals P_X[NEXT] as forms,
 *              and the configuration reached from the blank tape after t steps (run here, no halt allowed) is
 *              (context) + P_X(AT).
 *   Forms are compared by a canonical form (below); equal canonical forms denote equal tapes for every
 *   value of the variables.  The canonical form is not complete (two equal families may print differently):
 *   that only makes the checker refuse, never accept wrongly.
 *
 * Soundness.
 *   (1) A STEP sequence only reads concrete cells, which are the same cells for all variable values, and
 *       never reads beyond a window; so for every value of the variables and every context, the machine
 *       goes from the start form to the end form in exactly that many steps without halting.
 *   (2) APPLY of a proven rule replaces an instance of P by the same instance of Q; contexts are untouched
 *       because the rule's proof never read them.  Padding a $ side with 0s at its far end and the canonical
 *       rewrites (w^(e+k) = w^e w^k, primitive roots, c (u c)^e = (c u)^e c, w^e w^f = w^(e+f), dropping
 *       blank cells at a $ end) are identities of strings, so the matching is exact.
 *   (3) INDUCTION: by induction on v, for all values of the other variables; INDSTEP only uses the claim at
 *       v (the same rule, v := v) to show it at v+1.  Rules are checked in file order, and APPLY only names
 *       rules already checked (or the rule itself as above), so there is no circularity.
 *   (4) POSITIVE: a proof with a STEP k >= 1, or with an APPLY of a positive rule, makes >= 1 step; for
 *       INDUCTION the base must be positive and then the self-application counts as positive.
 *   (5) CYCLE: the blank tape reaches C_0 = ctx + P(a_0); if C_i = ctx + P(a_i) then the rule takes it in
 *       >= 1 steps to ctx + Q(a_i) = ctx + P(NEXT(a_i)) = C_{i+1}.  So the machine runs forever.
 *   (6) FORMS: the family of a form F is every configuration  ctx_L + F.L , state, F.R + ctx_R  for every value
 *       of the variables and EVERY context on its window sides (a $ side has no context).
 *       SPLIT: the child forms must equal F with that side extended at its far end by the cell 0 / 1; since
 *       the first context cell is 0 or 1, every member of F is a member of a child (0 steps).  SPLITVAR: the
 *       children must equal F[v:=0] and F[v:=v+1].  GO: the proof starts from F (it may not read the context,
 *       so it is valid for every context), and its end must be  ctx' + G[subst]  with G's $ sides matched
 *       whole; so every member of F reaches a member of G.  The edges that may make 0 steps (SPLIT, SPLITVAR,
 *       GO with a non-positive proof) must form no cycle, so every infinite path through the forms makes
 *       infinitely many machine steps; every form has an edge, so the path never stops; and the
 *       configuration after START is a member of the INIT form.  So the machine runs forever.
 *   (7) DFA CONTEXTS: a context is an infinite sequence of cells read AWAY from the head, blank from some
 *       point on.  For a set S of DFA states, C(S) = { w 0 0 0 ... : delta(q, w) accepting for some q in S }.
 *       The DFA must be zero-closed (accepting q => delta(q,0) accepting; checked), so that for a context
 *       c x in C(S) (c its first cell) the rest x is in C({delta(q,c) : q in S}) (also when w is empty: then
 *       c = 0 and x = 0 0 0 ...).  SPLIT on an @ side: each child's set must contain those successor states.
 *       In every SPLIT, SPLITVAR and GO a child/target side with @ is allowed only if the parent side has @
 *       and the target set covers it (SPLIT, SPLITVAR) or by the check below (GO); a side without @ allows
 *       any context, so it covers everything.  GO into a target side with @T: the end of the proof is
 *       X + target window, and the new context is X followed by the old context.  For every value of the
 *       variables the action of X (read away from the head) on the states is one of a finite set of
 *       functions f (for w^e: f_w^(k + g t), t = 0, 1, ..., with g = gcd of e's coefficients, a superset of
 *       the values e takes; eventually periodic, so finite); the check is, for every such f: if the old
 *       context was blank, f(t) is accepting for some t in T; if it was in C(S), S is inside f(T) (then for
 *       c in C(s), s = f(t): X c is in C(t)).  An old context that was unknown cannot be moved into an @.
 *       (Since 2026-12-18 evening, coordinator: the GO check uses language inclusion instead of S inside f(T).
 *       Let acc'(q) = some 0^k leads from q to an accepting state; then C(q) = { u 0 0 ... : acc'(delta(q,u)) }
 *       (zero-closure makes "some prefix accepted" equal to "acc' after a finite prefix"), and for a finite
 *       word X:  X c in C(t)  <=>  c in C(f(t)).  So the condition is exactly: for every f and every s in S,
 *       C(s) is inside the union over t in T of C(f(t)), i.e. every u with acc'(delta(s,u)) has some t with
 *       acc'(delta(f(t),u)).  This is decided by a subset construction over pairs (delta(s,u), {delta(f(t),u)});
 *       past a size cap the checker refuses.  For a blank old context: some t in T with acc'(f(t)).)
 *       EMPTY: from the states of an @ set no accepting state is reachable, so C(set) is empty and the form
 *       has no member.  INIT: the context of the reached configuration is blank.
 *   (8) SET BLOCKS (2026-12-18, agent H, at the coordinator's request).  In a FORM line only (never in a RULE),
 *       a window item may be  (w1|w2|...)^e  with a finite set W of words: it stands for ANY concatenation
 *       of e words of W (chosen freely, independently in every member).  The family of a form is the union,
 *       over all values of the variables AND all choices of the words, of the configurations of (6)/(7).
 *       - The head never reads inside a set block (pop fails as for a variable exponent).  A set block is
 *         never moved into an @ context (ctxok refuses it).
 *       - Canonical form (used for equality): a set block is opaque; only the identity (W)^a (W)^b = (W)^(a+b)
 *         and dropping (W)^0 are applied.  So formeq / APPLY see set blocks only as themselves.
 *       - SPLITW side k child_1..child_|W|: the k-th set block from the head, (W)^e with constant part >= 1,
 *         equals the union over w in W of (W)^(e-1) w (w on the head side), for every value of the variables;
 *         child_i must equal the form with w_i (words sorted in tape order) and contexts as the parent.  So
 *         the union of the children's families is the parent's family: every member is in some child
 *         (0 steps; these are 0-step edges in the cycle check, like SPLIT).
 *       - GO / INIT: the reached side must be INCLUDED in the target side (sidesub), not equal: items match
 *         one by one, and a target block (W)^E may take words of W written as cells, at most one block (W)^Er
 *         of the same W, and more words, with E = Er + (number of words) (or E = that number).  This is the
 *         one-way rule  w (W)^e, (W)^e w  inside  (W)^(e+1)  for w in W: every concatenation on the left is a
 *         concatenation of E words of W.  So every member of the reached family is a member of the target
 *         family, which is what (6) needs.  It is never used for equality.
 *         (2026-12-20, coordinator, proposed by agent CO) The one block taken may also be (W1)^Er with W1 a
 *         SUBSET of W (same orientation, word by word): every concatenation of Er words of W1 is a
 *         concatenation of Er words of W, so the inclusion stays sound.  Still never used for equality.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NV 5
static const char VN[NV] = {'n', 'm', 'p', 'q', 's'};
typedef struct { long c[NV], k; } Ex;
typedef struct { char w[33]; int len; Ex e; int sid; } It;  /* word w raised to exponent e; sid > 0: a set block (W)^e, W = wsets[sid] */
#define MAXW 8
typedef struct { int n, rev, len[MAXW]; char w[MAXW][33]; } WSet;   /* words in STORED orientation (reversed on the R side), sorted by tape order */
#define MAXS 256
static WSet wsets[MAXS]; static int nws = 1;
typedef struct { It *v; int n, cap, bnd; } Side;            /* far end first; R is stored REVERSED */
#define MAXQ 256
typedef unsigned long long QSet[MAXQ / 64];
typedef struct { int st; Side L, R; int ann[2]; QSet set[2]; } Cf;   /* head reads the LAST cell of R; ann: side 0=L 1=R has @states */
typedef struct { char name[64]; Cf P, Q; int pos, ind, indv; } Rule;

static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static Rule rules[512]; static int nrules;
static int lineno; static char why[256];
#define FAILX(...) do { snprintf(why, sizeof why, __VA_ARGS__); return 0; } while (0)

static int isvar(Ex e) { for (int i = 0; i < NV; i++) if (e.c[i]) return 1; return 0; }
static int exeq(Ex a, Ex b) { for (int i = 0; i < NV; i++) if (a.c[i] != b.c[i]) return 0; return a.k == b.k; }
static int iteq(const It *a, const It *b) { return a->sid == b->sid && a->len == b->len && !memcmp(a->w, b->w, a->len) && exeq(a->e, b->e); }
static void push(Side *s, It x) {
    if (s->n == s->cap) { s->cap = s->cap ? 2 * s->cap : 16; s->v = realloc(s->v, sizeof(It) * s->cap); if (!s->v) { fprintf(stderr, "out of memory\n"); exit(3); } }
    s->v[s->n++] = x;
}
static It lit(int b) { It x; memset(&x, 0, sizeof x); x.w[0] = '0' + b; x.len = 1; x.e.k = 1; return x; }
static void sfree(Side *s) { free(s->v); s->v = 0; s->n = s->cap = 0; }

/* canonical form of one side (see the header) */
static void canon2(Side *s, int full) {
    Side t = {0}; t.bnd = s->bnd;
    for (int i = 0; i < s->n; i++) {
        It x = s->v[i]; long reps = x.e.k;
        if (x.sid) { if (isvar(x.e) || x.e.k) push(&t, x); continue; }   /* a set block is opaque; (W)^0 is empty */
        if (isvar(x.e)) {
            int p = 1; while (p < x.len && (x.len % p || memcmp(x.w, x.w + p, x.len - p))) p++;   /* primitive root */
            int f = x.len / p; It b = x; b.len = p; b.w[p] = 0;
            for (int v = 0; v < NV; v++) b.e.c[v] *= f;
            b.e.k = 0; push(&t, b); reps = x.e.k * f; x = b;
        }
        if (reps > 50000000) { fprintf(stderr, "constant exponent too large\n"); exit(3); }
        for (long r = 0; r < reps; r++) for (int j = 0; j < x.len; j++) push(&t, lit(x.w[j] - '0'));
    }
    for (int changed = full; changed;) {
        changed = 0;
        for (int i = 1; i < t.n; i++) {
            It *a = &t.v[i - 1], *b = &t.v[i];
            if (a->sid || b->sid) {   /* (W)^a (W)^b = (W)^(a+b) */
                if (a->sid == b->sid) { for (int v = 0; v < NV; v++) a->e.c[v] += b->e.c[v]; a->e.k += b->e.k;
                    memmove(b, b + 1, sizeof(It) * (t.n - i - 1)); t.n--; changed = 1; i--; }
            } else if (isvar(b->e) && !isvar(a->e) && a->w[0] == b->w[b->len - 1]) {   /* c (u c)^e  =  (c u)^e c */
                It nb = *b; nb.w[0] = a->w[0]; memcpy(nb.w + 1, b->w, b->len - 1);
                It na = *a; *a = nb; *b = na; changed = 1;
            } else if (isvar(a->e) && isvar(b->e) && a->len == b->len && !memcmp(a->w, b->w, a->len)) {
                for (int v = 0; v < NV; v++) a->e.c[v] += b->e.c[v];
                memmove(b, b + 1, sizeof(It) * (t.n - i - 1)); t.n--; changed = 1; i--;
            }
        }
    }
    if (full && t.bnd) {   /* blank cells at the far end of a $ side */
        int z = 0;
        while (z < t.n) { It *x = &t.v[z]; int allz = !x->sid; for (int j = 0; j < x->len; j++) if (x->w[j] != '0') allz = 0; if (!allz) break; z++; }
        memmove(t.v, t.v + z, sizeof(It) * (t.n - z)); t.n -= z;
    }
    sfree(s); *s = t;
}

static void canon(Side *s) { canon2(s, 1); }

/* pop the cell next to the head from a side: 0 ok, -1 crosses a variable exponent, -2 beyond a window */
static int pop(Side *s, int *bit) {
    for (;;) {
        if (s->n == 0) { if (s->bnd) { *bit = 0; return 0; } return -2; }
        It *x = &s->v[s->n - 1];
        if (isvar(x->e) || x->sid) return -1;
        if (x->len == 1 && x->e.k == 1) { *bit = x->w[0] - '0'; s->n--; return 0; }
        It y = *x; s->n--;               /* constant item: expand it into cells */
        for (long r = 0; r < y.e.k; r++) for (int j = 0; j < y.len; j++) push(s, lit(y.w[j] - '0'));
    }
}

static void pside(const Side *s, int rev) {
    for (int j = 0; j < s->n; j++) {
        const It *x = &s->v[rev ? s->n - 1 - j : j];
        if (x->sid) { const WSet *W = &wsets[x->sid]; putchar('(');
            for (int k = 0; k < W->n; k++) { if (k) putchar('|'); for (int i = 0; i < W->len[k]; i++) putchar(W->w[k][W->rev ? W->len[k] - 1 - i : i]); }
            putchar(')'); }
        for (int i = 0; i < x->len; i++) putchar(x->w[rev ? x->len - 1 - i : i]);
        if (isvar(x->e) || x->e.k != 1) {
            printf("^"); int any = 0;
            for (int v = 0; v < NV; v++) if (x->e.c[v]) { printf("%s%ld%c", any ? "+" : "", x->e.c[v], VN[v]); any = 1; }
            if (x->e.k || !any) printf("%s%ld", any ? "+" : "", x->e.k);
        }
        putchar(' ');
    }
}
static void pform_(const char *tag, const Cf *c) {   /* RULE_DEBUG=1: print a form */
    if (!getenv("RULE_DEBUG")) return;
    printf("  [%s] %c %s", tag, 'A' + c->st, c->L.bnd ? "$ " : ""); pside(&c->L, 0); printf("| "); pside(&c->R, 1); printf("%s\n", c->R.bnd ? "$" : "");
}
static int step(Cf *c, long k) {
    for (long i = 0; i < k; i++) {
        int b, z, r = pop(&c->R, &b);
        if (r == -1) FAILX("head crosses an exponent (step %ld)", i + 1);
        if (r == -2) FAILX("reads beyond the right window (step %ld)", i + 1);
        if (HL[c->st][b]) FAILX("halts (state %c reads %d, step %ld)", 'A' + c->st, b, i + 1);
        int wv = W[c->st][b];
        if (MV[c->st][b] > 0) push(&c->L, lit(wv));
        else {
            push(&c->R, lit(wv));
            r = pop(&c->L, &z);
            if (r == -1) FAILX("head crosses an exponent (step %ld)", i + 1);
            if (r == -2) FAILX("reads beyond the left window (step %ld)", i + 1);
            push(&c->R, lit(z));
        }
        c->st = NX[c->st][b];
    }
    return 1;
}

/* ---- parsing ---- */
/* audit J (2026-12-18): every number is bounded, so no integer overflow can make a false identity */
#define BIG 1000000000000L          /* 1e12: bound on any coefficient or constant after substitution */
static void bigfail(void) { printf("FAIL: a number exceeds the bound %ld (overflow guard)\n", BIG); exit(1); }
static long bmul(long a, long b) { if (a < 0 || b < 0 || (a && b > BIG / a)) bigfail(); return a * b; }
static long badd(long a, long b) { if (a < 0 || b < 0 || a > BIG - b) bigfail(); return a + b; }
static int pexpr(const char *s, Ex *e) {     /* "2n+m+3", "n", "0" */
    memset(e, 0, sizeof *e);
    if (!*s) return 0;
    while (*s) {
        long a = 1; int dig = 0;
        if (*s >= '0' && *s <= '9') { const char *s0 = s; while (*s >= '0' && *s <= '9') s++; if (s - s0 > 9) return 0; a = strtol(s0, 0, 10); dig = 1; }
        int v = -1; for (int i = 0; i < NV; i++) if (*s == VN[i]) v = i;
        if (v >= 0) { e->c[v] = badd(e->c[v], a); s++; } else if (dig) e->k = badd(e->k, a); else return 0;
        if (*s == '+') { s++; if (!*s) return 0; } else if (*s) return 0;
    }
    return 1;
}
static int wcmp(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
/* "(w|w|...)^e": intern the word set (rev: stored reversed, for the R side) */
static int psetblock(const char *t, It *x, int rev) {
    memset(x, 0, sizeof *x);
    const char *c = strchr(t, ')'); if (t[0] != '(' || !c || c[1] != '^') return 0;
    char tw[MAXW][33]; int n = 0, L = 0;
    for (const char *p = t + 1; p <= c; p++) {
        if (*p == '|' || *p == ')') { if (L < 1 || n == MAXW) return 0; tw[n][L] = 0; n++; L = 0; continue; }
        if ((*p != '0' && *p != '1') || L == 32) return 0;
        tw[n][L++] = *p;
    }
    qsort(tw, n, sizeof tw[0], wcmp);
    for (int i = 1; i < n; i++) if (!strcmp(tw[i], tw[i - 1])) return 0;
    WSet W; memset(&W, 0, sizeof W); W.n = n; W.rev = rev;
    for (int i = 0; i < n; i++) { int l = strlen(tw[i]); W.len[i] = l; for (int j = 0; j < l; j++) W.w[i][j] = tw[i][rev ? l - 1 - j : j]; }
    int id = 0; for (int i = 1; i < nws; i++) if (!memcmp(&wsets[i], &W, sizeof W)) id = i;
    if (!id) { if (nws == MAXS) return 0; wsets[nws] = W; id = nws++; }
    x->sid = id; x->len = 0;
    return pexpr(c + 2, &x->e);
}
static int allowset;   /* set blocks only in FORM lines */
static int ptok(const char *t, It *x) {
    memset(x, 0, sizeof *x);
    const char *h = strchr(t, '^'); int L = h ? (int)(h - t) : (int)strlen(t);
    if (L < 1 || L > 32) return 0;
    for (int i = 0; i < L; i++) { if (t[i] != '0' && t[i] != '1') return 0; x->w[i] = t[i]; }
    x->len = L;
    if (h) return pexpr(h + 1, &x->e);
    x->e.k = 1; return 1;
}
/* the context DFA (one per file): states 0..nq-1, read AWAY from the head; zero-closed (checked) */
static int nq, qacc[MAXQ], qd[MAXQ][2];
static int qacc2[MAXQ];   /* acc'(q): some 0^k (k >= 0) leads from q to an accepting state; C(q) = { u 0^w : acc'(delta(q,u)) } */
static void zsat(void) { for (int q = 0; q < nq; q++) { int r = q; qacc2[q] = 0; for (int k = 0; k <= nq; k++) { if (qacc[r]) { qacc2[q] = 1; break; } r = qd[r][0]; } } }
/* is C(s) inside the union of C(b) for b in B?  subset construction over (a, set of b); refuses (0) past a cap */
static int incl(int s, const unsigned char *B0) {
    typedef struct { int a; unsigned char b[MAXQ]; } Nd;
    int cap = 4096, n = 0, h = 0; Nd *v = malloc(sizeof(Nd) * cap); if (!v) exit(3);
    v[n].a = s; memcpy(v[n].b, B0, nq); n++;
    while (h < n) {
        Nd cu = v[h++];
        int any = 0; for (int q = 0; q < nq; q++) if (cu.b[q] && qacc2[q]) any = 1;
        if (qacc2[cu.a] && !any) { free(v); return 0; }
        for (int x = 0; x < 2; x++) {
            Nd nx; memset(&nx, 0, sizeof nx); nx.a = qd[cu.a][x];
            for (int q = 0; q < nq; q++) if (cu.b[q]) nx.b[qd[q][x]] = 1;
            int seen = 0; for (int i = 0; i < n && !seen; i++) if (v[i].a == nx.a && !memcmp(v[i].b, nx.b, nq)) seen = 1;
            if (seen) continue;
            if (n == 20000) { free(v); return 0; }
            if (n == cap) { cap *= 2; v = realloc(v, sizeof(Nd) * cap); if (!v) exit(3); }
            v[n++] = nx;
        }
    }
    free(v); return 1;
}
static int qin(const QSet S, int q) { return S[q >> 6] >> (q & 63) & 1; }
static void qadd(QSet S, int q) { S[q >> 6] |= 1ULL << (q & 63); }
static int pqset(const char *s, QSet S) {      /* "0,3,5" */
    memset(S, 0, sizeof(QSet)); if (!nq) return 0;
    while (*s) { char *e; long q = strtol(s, &e, 10); if (e == s || q < 0 || q >= nq) return 0; qadd(S, q); s = e; if (*s == ',') s++; else if (*s) return 0; }
    return 1;
}
static int pform(char *s, Cf *c) {           /* "<state> <L tokens> | <R tokens>" */
    memset(c, 0, sizeof *c);
    char *tok[1024]; int nt = 0; for (char *p = strtok(s, " \t\r\n"); p; p = strtok(0, " \t\r\n")) { if (nt >= 1024) FAILX("form: more than 1024 tokens (refused, not truncated)"); tok[nt++] = p; }
    if (nt < 2 || strlen(tok[0]) != 1 || tok[0][0] < 'A' || tok[0][0] > 'F') FAILX("form: bad state");
    c->st = tok[0][0] - 'A';
    int bar = -1; for (int i = 1; i < nt; i++) if (!strcmp(tok[i], "|")) { if (bar >= 0) FAILX("form: two bars"); bar = i; }
    if (bar < 0) FAILX("form: no bar");
    int i0 = 1; if (i0 < bar && !strcmp(tok[i0], "$")) { c->L.bnd = 1; i0++; }
    else if (i0 < bar && tok[i0][0] == '@') { if (!pqset(tok[i0] + 1, c->set[0])) FAILX("form: bad state set %s", tok[i0]); c->ann[0] = 1; i0++; }
    for (int i = i0; i < bar; i++) { It x;
        if (tok[i][0] == '(') { if (!allowset) FAILX("form: a set block %s is allowed only in a FORM", tok[i]); if (!psetblock(tok[i], &x, 0)) FAILX("form: bad set block %s", tok[i]); }
        else if (!ptok(tok[i], &x)) FAILX("form: bad token %s", tok[i]);
        push(&c->L, x); }
    int i1 = nt; if (i1 - 1 > bar && !strcmp(tok[i1 - 1], "$")) { c->R.bnd = 1; i1--; }
    else if (i1 - 1 > bar && tok[i1 - 1][0] == '@') { if (!pqset(tok[i1 - 1] + 1, c->set[1])) FAILX("form: bad state set %s", tok[i1 - 1]); c->ann[1] = 1; i1--; }
    for (int i = i1 - 1; i > bar; i--) {      /* R reversed, words reversed */
        It x;
        if (tok[i][0] == '(') { if (!allowset) FAILX("form: a set block %s is allowed only in a FORM", tok[i]); if (!psetblock(tok[i], &x, 1)) FAILX("form: bad set block %s", tok[i]); push(&c->R, x); continue; }
        if (!ptok(tok[i], &x)) FAILX("form: bad token %s", tok[i]);
        for (int a = 0, b = x.len - 1; a < b; a++, b--) { char q = x.w[a]; x.w[a] = x.w[b]; x.w[b] = q; }
        push(&c->R, x);
    }
    return 1;
}
static void subst_side(const Side *s, const Ex S[NV], Side *o) {
    *o = (Side){0}; o->bnd = s->bnd;
    for (int i = 0; i < s->n; i++) {
        It x = s->v[i]; Ex e = {{0}, x.e.k};
        for (int v = 0; v < NV; v++) { for (int u = 0; u < NV; u++) e.c[u] = badd(e.c[u], bmul(x.e.c[v], S[v].c[u])); e.k = badd(e.k, bmul(x.e.c[v], S[v].k)); }
        x.e = e; push(o, x);
    }
    canon(o);
}
static void subst(const Cf *c, const Ex S[NV], Cf *o) { o->st = c->st; subst_side(&c->L, S, &o->L); subst_side(&c->R, S, &o->R); }
static void ident(Ex S[NV]) { memset(S, 0, sizeof(Ex) * NV); for (int v = 0; v < NV; v++) S[v].c[v] = 1; }
static int psubst(char **tok, int nt, Ex S[NV]) {   /* v:=expr ... */
    ident(S);
    for (int i = 0; i < nt; i++) {
        int v = -1; for (int u = 0; u < NV; u++) if (tok[i][0] == VN[u]) v = u;
        if (v < 0 || strncmp(tok[i] + 1, ":=", 2) || !pexpr(tok[i] + 3, &S[v])) FAILX("bad substitution %s", tok[i]);
    }
    return 1;
}
static int formeq(Cf *a, Cf *b) {
    canon(&a->L); canon(&a->R); canon(&b->L); canon(&b->R);
    if (a->st != b->st || a->L.bnd != b->L.bnd || a->R.bnd != b->R.bnd || a->L.n != b->L.n || a->R.n != b->R.n) return 0;
    for (int i = 0; i < a->L.n; i++) if (!iteq(&a->L.v[i], &b->L.v[i])) return 0;
    for (int i = 0; i < a->R.n; i++) if (!iteq(&a->R.v[i], &b->R.v[i])) return 0;
    return 1;
}
static int sideeq(const Side *a, const Side *b) {
    if (a->n != b->n) return 0;
    for (int i = 0; i < a->n; i++) if (!iteq(&a->v[i], &b->v[i])) return 0;
    return 1;
}
/* LV (2026-12-31, agent DT): the inverse of canon's rotation,  (c u)^e c  =  c (u c)^e.  A literal cell c on the head
   side of a plain variable block w^e with w[0] = c (w in stored order, far end first) is moved to the far side and the
   block is rotated; repeated until no such pair is left (each move takes a literal one item farther from the head, so
   this stops).  Every move is an identity of strings for every value of the variables, so a split of the result is a
   split of the original side.  Canon puts constants on the HEAD side of a block; after this they are on the FAR side,
   so APPLY can find an instance P' = w^e at the head end of a longer block w^(e+k) -- the shape of the induction
   hypothesis in a level recursion (low digits next to the head). */
static void farfloat(Side *s) {
    for (int changed = 1; changed;) {
        changed = 0;
        for (int i = 0; i + 1 < s->n; i++) {
            It *x = &s->v[i], *c = &s->v[i + 1];
            if (x->sid || !isvar(x->e) || c->sid || isvar(c->e) || c->len != 1 || c->e.k != 1 || c->w[0] != x->w[0]) continue;
            It b = *x, lc = *c;
            memmove(b.w, x->w + 1, x->len - 1); b.w[x->len - 1] = x->w[0]; b.w[x->len] = 0;
            s->v[i] = lc; s->v[i + 1] = b; changed = 1;
        }
    }
}
/* find a split  C = context + rest  with canon(rest) = P (P canonical); replace rest by Q.  The canonical form
   may move a context cell into a block, so the split is searched in the side with constants expanded but
   nothing rotated (and then in the canonical side). */
static int apply_side(Side *cs, const Side *ps, const Side *qs) {
    if (ps->bnd) {
        if (!cs->bnd) return 0;
        canon(cs); if (!sideeq(cs, ps)) return 0;
        cs->n = 0; for (int i = 0; i < qs->n; i++) push(cs, qs->v[i]);
        return 1;
    }
    for (int pass = 0; pass < 3; pass++) {   /* LV: pass 2 = canonical side with constants floated AWAY from the head */
        Side raw = {0}; raw.bnd = cs->bnd;
        if (cs->bnd) for (int i = 0; i < ps->n + 64; i++) push(&raw, lit(0));   /* blank cells at a $ end */
        for (int i = 0; i < cs->n; i++) push(&raw, cs->v[i]);
        canon2(&raw, pass ? 1 : 0);
        if (pass == 2) farfloat(&raw);
        int lo = raw.n - ps->n - 64; if (lo < 0) lo = 0;
        for (int j = raw.n; j >= lo; j--) {
            Side rest = {0}; for (int i = j; i < raw.n; i++) push(&rest, raw.v[i]);
            canon(&rest); int ok = sideeq(&rest, ps); sfree(&rest);
            if (ok) {
                raw.n = j; for (int i = 0; i < qs->n; i++) push(&raw, qs->v[i]);
                sfree(cs); *cs = raw; return 1;
            }
        }
        sfree(&raw);
    }
    return 0;
}
static int apply(Cf *c, const Rule *r, const Ex S[NV]) {
    Cf P, Q; subst(&r->P, S, &P); subst(&r->Q, S, &Q);
    if (c->st != P.st) FAILX("APPLY %s: state %c, rule needs %c", r->name, 'A' + c->st, 'A' + P.st);
    if (getenv("RULE_DEBUG")) pform_("needs P", &P);
    if (!apply_side(&c->L, &P.L, &Q.L)) FAILX("APPLY %s: left side does not match", r->name);
    if (!apply_side(&c->R, &P.R, &Q.R)) FAILX("APPLY %s: right side does not match", r->name);
    c->st = Q.st; return 1;
}

/* ---- closed sets of forms ---- */
typedef struct { char name[64]; Cf F; int line, just, zc[MAXW + 1], nz; } Form;   /* zc: zero-step edges */
#define MAXF 8192
static Form forms[MAXF]; static int nforms, initline = -1;
static int formidx(const char *n) { for (int i = 0; i < nforms; i++) if (!strcmp(forms[i].name, n)) return i; return -1; }
static Cf fsub(const Cf *c, const Ex S[NV]) { Cf o; subst(c, S, &o); return o; }
/* ---- contexts in a regular language (the DFA) ----
   An item w^e, read away from the head, acts on the DFA states as a function; for all the values of e
   (over-approximated by k + g*t, g = gcd of the coefficients) the set of its powers is finite (eventually
   periodic), and so is the set of actions of a whole word of items. */
typedef struct { unsigned char *v; int n, cap; } FnSet;            /* n functions of nq bytes each */
static int fnadd(FnSet *S, const unsigned char *f) {
    for (int i = 0; i < S->n; i++) if (!memcmp(S->v + (size_t)i * nq, f, nq)) return 0;
    if (S->n == S->cap) { S->cap = S->cap ? 2 * S->cap : 16; S->v = realloc(S->v, (size_t)S->cap * nq); if (!S->v) exit(3); }
    memcpy(S->v + (size_t)S->n * nq, f, nq); S->n++; return 1;
}
static long gcdl(long a, long b) { while (b) { long t = a % b; a = b; b = t; } return a; }
static void itemfns(const It *x, FnSet *out) {
    unsigned char g[MAXQ], h[MAXQ], t[MAXQ];
    for (int q = 0; q < nq; q++) { int s2 = q; for (int i = x->len - 1; i >= 0; i--) s2 = qd[s2][x->w[i] - '0']; g[q] = s2; }
    long G = 0; for (int v = 0; v < NV; v++) G = gcdl(G, x->e.c[v]);
    for (int q = 0; q < nq; q++) h[q] = q;                              /* h = g^k */
    for (long r = 0; r < x->e.k; r++) { for (int q = 0; q < nq; q++) t[q] = g[h[q]]; memcpy(h, t, nq); }
    out->n = 0;
    if (!G) { fnadd(out, h); return; }
    unsigned char gG[MAXQ]; for (int q = 0; q < nq; q++) gG[q] = q;      /* gG = g^G */
    for (long r = 0; r < G; r++) { for (int q = 0; q < nq; q++) t[q] = g[gG[q]]; memcpy(gG, t, nq); }
    while (fnadd(out, h)) { for (int q = 0; q < nq; q++) t[q] = gG[h[q]]; memcpy(h, t, nq); }
}
/* X = items 0..j-1 of a side (far end first).  kind: 1 = the old context is blank ($), 2 = it is in C(fset).
   Is  X + old context  in C(gset) for every value of the variables? */
static int ctxok(const Side *X, int j, int kind, const QSet fset, const QSet gset) {
    FnSet T = {0}, U = {0}, I = {0}; unsigned char id[MAXQ], f[MAXQ];
    for (int q = 0; q < nq; q++) id[q] = q;
    fnadd(&T, id);
    for (int i = j - 1; i >= 0; i--) {             /* outward from the head */
        if (X->v[i].sid) { free(T.v); free(U.v); free(I.v); return 0; }   /* a set block is never moved into an @ context */
        itemfns(&X->v[i], &I); U.n = 0;
        for (int a = 0; a < T.n; a++) for (int b = 0; b < I.n; b++) {
            for (int q = 0; q < nq; q++) f[q] = I.v[(size_t)b * nq + T.v[(size_t)a * nq + q]];
            fnadd(&U, f);
            if (U.n > 100000) { free(T.v); free(U.v); free(I.v); return 0; }
        }
        FnSet sw = T; T = U; U = sw;
    }
    int ok = 1;
    for (int a = 0; a < T.n && ok; a++) {
        const unsigned char *t = T.v + (size_t)a * nq;
        if (kind == 1) { int any = 0; for (int g = 0; g < nq; g++) if (qin(gset, g) && qacc2[t[g]]) any = 1; ok = any; }
        else {   /* every old context c in C(S): X c in C(T)  <=>  c in the union of C(f(t)), t in T */
            unsigned char img[MAXQ]; memset(img, 0, sizeof img); for (int g = 0; g < nq; g++) if (qin(gset, g)) img[t[g]] = 1;
            for (int q = 0; q < nq && ok; q++) if (qin(fset, q) && !img[q] && !incl(q, img)) ok = 0;
        }
    }
    free(T.v); free(U.v); free(I.v);
    return ok;
}
/* INCLUSION (only for the end of a GO and for INIT, never for equality): is every member of the canonical side r
   a member of the canonical side g?  A set block (W)^E of g may take, in order: words of W written as cells, at
   most one block (W)^Er of r (the same W), more words of W; with E = Er + (number of words), or E = that number
   if r has no block there.  (w (W)^e and (W)^e w are inside (W)^(e+1) for w in W.)  Other items must be equal. */
static int subm(const Side *r, int i, const Side *g, int j);
/* is the word set of block a a subset of the word set of block b (same orientation)?  (2026-12-20, coordinator) */
static int wsub(int a, int b) {
    if (!a || !b) return 0;
    if (a == b) return 1;
    const WSet *A = &wsets[a], *B = &wsets[b];
    if (A->rev != B->rev) return 0;
    for (int x = 0; x < A->n; x++) {
        int f = 0;
        for (int y = 0; y < B->n && !f; y++) if (A->len[x] == B->len[y] && !memcmp(A->w[x], B->w[y], (size_t)A->len[x])) f = 1;
        if (!f) return 0;
    }
    return 1;
}
static int subblk(const Side *r, int i, const Side *g, int j, long cnt, int had, Ex Er) {
    const It *G = &g->v[j]; const WSet *W = &wsets[G->sid];
    if (had) { Ex t = Er; t.k += cnt; if (exeq(t, G->e) && subm(r, i, g, j + 1)) return 1; }
    else if (!isvar(G->e) && G->e.k == cnt && subm(r, i, g, j + 1)) return 1;
    if (cnt > G->e.k) return 0;
    if (!had && i < r->n && wsub(r->v[i].sid, G->sid) && subblk(r, i + 1, g, j, cnt, 1, r->v[i].e)) return 1;
    for (int k = 0; k < W->n; k++) {
        int L = W->len[k], ok = i + L <= r->n;
        for (int q = 0; q < L && ok; q++) { const It *c = &r->v[i + q]; if (c->sid || isvar(c->e) || c->len != 1 || c->e.k != 1 || c->w[0] != W->w[k][q]) ok = 0; }
        if (ok && subblk(r, i + L, g, j, cnt + 1, had, Er)) return 1;
    }
    return 0;
}
static int subm(const Side *r, int i, const Side *g, int j) {
    if (j == g->n) return i == r->n;
    if (g->v[j].sid) return subblk(r, i, g, j, 0, 0, (Ex){{0}, 0});
    return i < r->n && iteq(&r->v[i], &g->v[j]) && subm(r, i + 1, g, j + 1);
}
static int sidesub(const Side *r, const Side *g) { return subm(r, 0, g, 0); }
/* is the side cs (whose old context is of kind fkind: 0 unknown, 1 blank, 2 in C(fset)) = ctx + gs with ctx
   allowed by the target (gann: target context in C(gset); otherwise any context)? */
static int gside(const Side *cs0, const Side *gs, int gann, const QSet gset, int fkind, const QSet fset) {
    if (gs->bnd) {
        Side c = {0}; c.bnd = cs0->bnd; for (int i = 0; i < cs0->n; i++) push(&c, cs0->v[i]);
        int ok = cs0->bnd; if (ok) { canon(&c); ok = sidesub(&c, gs); }
        sfree(&c); return ok;
    }
    if (gann && fkind == 0) return 0;
    for (int pass = 0; pass < 2; pass++) {
        Side raw = {0}; raw.bnd = cs0->bnd;
        if (cs0->bnd) for (int i = 0; i < gs->n + 64; i++) push(&raw, lit(0));
        for (int i = 0; i < cs0->n; i++) push(&raw, cs0->v[i]);
        canon2(&raw, pass);
        int lo = raw.n - gs->n - 64; if (lo < 0) lo = 0;
        for (int j = raw.n; j >= lo; j--) {
            Side rest = {0}; for (int i = j; i < raw.n; i++) push(&rest, raw.v[i]);
            canon(&rest); int ok = sidesub(&rest, gs); sfree(&rest);
            if (ok && (!gann || ctxok(&raw, j, fkind, fset, gset))) { sfree(&raw); return 1; }
        }
        sfree(&raw);
    }
    return 0;
}
static int fkind(const Cf *F, int side) { const Side *s = side ? &F->R : &F->L; return s->bnd ? 1 : F->ann[side] ? 2 : 0; }
/* c (reached from a member of form F, or concrete if F is NULL) is a member of form G instantiated as Gi */
static int member(const Cf *c, const Cf *Gi, const Cf *G, const Cf *F) {
    if (c->st != Gi->st) return 0;
    for (int side = 0; side < 2; side++) {
        const Side *cs = side ? &c->R : &c->L, *gs = side ? &Gi->R : &Gi->L;
        int k = F ? fkind(F, side) : 1;
        if (!gside(cs, gs, G->ann[side], G->set[side], k, F ? F->set[side] : G->set[side])) return 0;
    }
    return 1;
}
/* may a child side (cann, cset) stand for the parent's context (pann, pset)?  arbitrary covers everything */
static int annok(int pann, const QSet pset, int cann, const QSet cset) {
    if (!cann) return 1;
    if (!pann) return 0;
    for (int q = 0; q < nq; q++) if (qin(pset, q) && !qin(cset, q)) return 0;
    return 1;
}
/* ---- the certificate ---- */
static char **lines; static int nlines, cur;
static int splitline(char *buf, char **tok) { int nt = 0; for (char *p = strtok(buf, " \t\r\n"); p && nt < 64; p = strtok(0, " \t\r\n")) tok[nt++] = p; return nt; }

/* run proof lines until one of the stop words; returns 1 ok; *pos set if a positive step happened */
static int proof(Cf *c, Rule *self, int selfok, int selfpos, int *pos, const char *stop1, const char *stop2, char **stopped) {
    *pos = 0;
    for (; cur < nlines; cur++) {
        lineno = cur + 1; static char buf[4096]; strncpy(buf, lines[cur], sizeof buf - 1); char *tok[64]; int nt = splitline(buf, tok);
        if (!nt) continue;
        if (!strcmp(tok[0], stop1) || (stop2 && !strcmp(tok[0], stop2))) { *stopped = lines[cur]; cur++; return 1; }
        pform_("before", c);
        if (!strcmp(tok[0], "STEP")) {
            if (nt != 2) FAILX("STEP k");
            if (strlen(tok[1]) > 9 || strspn(tok[1], "0123456789") != strlen(tok[1])) FAILX("STEP k");
            long k = atol(tok[1]);
            if (!step(c, k)) return 0;
            if (k > 0) *pos = 1;
        } else if (!strcmp(tok[0], "APPLY")) {
            if (nt < 2) FAILX("APPLY rule");
            Ex S[NV]; if (!psubst(tok + 2, nt - 2, S)) return 0;
            const Rule *r = 0;
            if (self && !strcmp(tok[1], self->name)) {
                if (!selfok) FAILX("the rule may apply itself only in INDSTEP");
                Ex id = {{0}, 0}; id.c[self->indv] = 1;
                if (!exeq(S[self->indv], id)) FAILX("the induction hypothesis may only be used with %c:=%c", VN[self->indv], VN[self->indv]);
                r = self; if (selfpos) *pos = 1;
            } else {
                for (int i = 0; i < nrules; i++) if (!strcmp(rules[i].name, tok[1])) r = &rules[i];
                if (!r) FAILX("unknown rule %s", tok[1]);
                if (r->pos) *pos = 1;
            }
            if (!apply(c, r, S)) return 0;
        } else FAILX("unexpected line: %s", tok[0]);
    }
    FAILX("end of file inside a proof");
}
static int endform(Cf *c, const Cf *Q, const Ex S[NV], const char *what) {
    Cf T; subst(Q, S, &T);
    if (!formeq(c, &T)) FAILX("%s does not end at Q", what);
    return 1;
}

static int runblank(long long t, Cf *c) {   /* the configuration after t steps from the blank tape */
    long S = 1L << 24; unsigned char *tp = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0;
    for (long long i = 0; i < t; i++) {
        int b = tp[p];
        if (HL[st][b]) { free(tp); FAILX("the machine halts at step %lld before START", i); }
        tp[p] = W[st][b]; p += MV[st][b]; st = NX[st][b];
        if (p < lo) lo = p;
        if (p > hi) hi = p;
        if (p < 1 || p > 2 * S - 2) { free(tp); FAILX("tape too small"); }
    }
    memset(c, 0, sizeof *c); c->st = st; c->L.bnd = c->R.bnd = 1;
    for (long u = lo; u < p; u++) push(&c->L, lit(tp[u]));
    for (long u = hi; u >= p; u--) push(&c->R, lit(tp[u]));
    free(tp); return 1;
}

static int checkforms(void) {
    for (int i = 0; i < nforms; i++) {
        Form *f = &forms[i]; f->nz = 0;
        static char b2[4096]; char *tok[64]; cur = f->just; lineno = cur + 1;
        strncpy(b2, lines[cur], sizeof b2 - 1); int nt = splitline(b2, tok);
        Ex id[NV]; ident(id);
        if (!strcmp(tok[0], "SPLIT")) {
            if (nt != 4 || (strcmp(tok[1], "L") && strcmp(tok[1], "R"))) FAILX("SPLIT L|R child0 child1");
            int c0 = formidx(tok[2]), c1 = formidx(tok[3]);
            if (c0 < 0 || c1 < 0) FAILX("SPLIT: unknown form");
            for (int b = 0; b < 2; b++) {
                Cf e = fsub(&f->F, id); Side *sd = tok[1][0] == 'L' ? &e.L : &e.R;
                if (sd->bnd) FAILX("SPLIT of a $ side");
                Side t = {0}; push(&t, lit(b)); for (int j = 0; j < sd->n; j++) push(&t, sd->v[j]); sfree(sd); *sd = t;
                const Form *cf = &forms[b ? c1 : c0];
                Cf ch = fsub(&cf->F, id);
                if (!formeq(&e, &ch)) FAILX("SPLIT: child %s is not %s extended by %d", cf->name, f->name, b);
                int sd2 = tok[1][0] == 'R';
                QSet ps; memset(ps, 0, sizeof ps);
                for (int q = 0; q < nq; q++) if (qin(f->F.set[sd2], q)) qadd(ps, qd[q][b]);
                if (!annok(f->F.ann[sd2], ps, cf->F.ann[sd2], cf->F.set[sd2]) || !annok(f->F.ann[!sd2], f->F.set[!sd2], cf->F.ann[!sd2], cf->F.set[!sd2]))
                    FAILX("SPLIT: the context of child %s is not implied by %s", cf->name, f->name);
            }
            f->zc[0] = c0; f->zc[1] = c1; f->nz = 2;
        } else if (!strcmp(tok[0], "EMPTY")) {
            /* some @ side allows no context at all: no state of its set reaches an accepting state */
            int empty = 0;
            for (int sd2 = 0; sd2 < 2; sd2++) if (f->F.ann[sd2]) {
                QSet R; memcpy(R, f->F.set[sd2], sizeof R);
                for (int ch = 1; ch;) { ch = 0; for (int q = 0; q < nq; q++) if (qin(R, q)) for (int b = 0; b < 2; b++) if (!qin(R, qd[q][b])) { qadd(R, qd[q][b]); ch = 1; } }
                int any = 0; for (int q = 0; q < nq; q++) if (qin(R, q) && qacc[q]) any = 1;
                if (!any) empty = 1;
            }
            if (!empty) FAILX("EMPTY: form %s may have members", f->name);
        } else if (!strcmp(tok[0], "SPLITVAR")) {
            int v = -1; for (int u = 0; u < NV; u++) if (nt == 4 && tok[1][0] == VN[u] && !tok[1][1]) v = u;
            if (v < 0) FAILX("SPLITVAR v child0 child1");
            int c0 = formidx(tok[2]), c1 = formidx(tok[3]);
            if (c0 < 0 || c1 < 0) FAILX("SPLITVAR: unknown form");
            Ex S[NV]; ident(S); S[v] = (Ex){{0}, 0};
            Cf e0 = fsub(&f->F, S), ch0 = fsub(&forms[c0].F, id);
            if (!formeq(&e0, &ch0)) FAILX("SPLITVAR: child %s is not %s[%c:=0]", forms[c0].name, f->name, VN[v]);
            ident(S); S[v].k = 1;
            Cf e1 = fsub(&f->F, S), ch1 = fsub(&forms[c1].F, id);
            if (!formeq(&e1, &ch1)) FAILX("SPLITVAR: child %s is not %s[%c:=%c+1]", forms[c1].name, f->name, VN[v], VN[v]);
            for (int b = 0; b < 2; b++) for (int sd2 = 0; sd2 < 2; sd2++) {
                const Form *cf = &forms[b ? c1 : c0];
                if (!annok(f->F.ann[sd2], f->F.set[sd2], cf->F.ann[sd2], cf->F.set[sd2])) FAILX("SPLITVAR: the context of child %s is not implied by %s", cf->name, f->name);
            }
            f->zc[0] = c0; f->zc[1] = c1; f->nz = 2;
        } else if (!strcmp(tok[0], "SPLITW")) {
            /* SPLITW L|R k child...: the k-th set block (W)^e of that side, counted from the head (0 = nearest),
               has e = e' + 1 (constant part >= 1); it is  (W)^e' w  (w next to the head side), one child per w in W */
            if (nt < 4 || (strcmp(tok[1], "L") && strcmp(tok[1], "R"))) FAILX("SPLITW L|R k child...");
            int sd2 = tok[1][0] == 'R', k = atoi(tok[2]);
            Cf e = fsub(&f->F, id); Side *sd = sd2 ? &e.R : &e.L; int bi = -1;
            for (int j = sd->n - 1, c = 0; j >= 0; j--) if (sd->v[j].sid && c++ == k) { bi = j; break; }
            if (bi < 0) FAILX("SPLITW: no set block %d on side %s", k, tok[1]);
            It B = sd->v[bi]; const WSet *Ws = &wsets[B.sid];
            if (B.e.k < 1) FAILX("SPLITW: the exponent of the block has no constant part >= 1 (SPLITVAR first)");
            if (nt - 3 != Ws->n) FAILX("SPLITW: %d children for %d words", nt - 3, Ws->n);
            if (Ws->n > MAXW) FAILX("SPLITW: too many words");
            for (int w = 0; w < Ws->n; w++) {
                int c = formidx(tok[3 + w]); if (c < 0) FAILX("SPLITW: unknown form %s", tok[3 + w]);
                Cf x = fsub(&f->F, id); Side *xs = sd2 ? &x.R : &x.L;
                Side t = {0}; t.bnd = xs->bnd;
                for (int j = 0; j < xs->n; j++) {
                    if (j != bi) { push(&t, xs->v[j]); continue; }
                    It b2 = B; b2.e.k -= 1; push(&t, b2);
                    for (int q = 0; q < Ws->len[w]; q++) push(&t, lit(Ws->w[w][q] - '0'));
                }
                sfree(xs); *xs = t;
                Cf ch = fsub(&forms[c].F, id);
                if (!formeq(&x, &ch)) FAILX("SPLITW: child %s is not %s with word %d peeled", forms[c].name, f->name, w);
                for (int s3 = 0; s3 < 2; s3++) if (!annok(f->F.ann[s3], f->F.set[s3], forms[c].F.ann[s3], forms[c].F.set[s3])) FAILX("SPLITW: the context of child %s is not implied by %s", forms[c].name, f->name);
                f->zc[f->nz++] = c;
            }
        } else {   /* GO */
            cur = f->just + 1;
            Cf c = fsub(&f->F, id); int pos; char *stopped;
            if (!proof(&c, 0, 0, 0, &pos, "TO", 0, &stopped)) return 0;
            lineno = cur; strncpy(b2, stopped, sizeof b2 - 1); nt = splitline(b2, tok);
            if (nt < 2) FAILX("TO form");
            int g = formidx(tok[1]); if (g < 0) FAILX("TO: unknown form %s", tok[1]);
            Ex S[NV]; if (!psubst(tok + 2, nt - 2, S)) return 0;
            Cf G = fsub(&forms[g].F, S);
            if (!member(&c, &G, &forms[g].F, &f->F)) FAILX("GO of %s does not end in form %s", f->name, forms[g].name);
            if (!pos) { f->zc[0] = g; f->nz = 1; }
        }
    }
    /* no cycle of zero-step edges (iterative colouring DFS) */
    int *col = calloc(nforms, sizeof(int));
    for (int r = 0; r < nforms; r++) {
        if (col[r]) continue;
        static int stk[MAXF], it[MAXF]; int sp = 0; stk[0] = r; it[0] = 0; col[r] = 1;
        while (sp >= 0) {
            int u = stk[sp], nx = -1;
            if (it[sp] < forms[u].nz) nx = forms[u].zc[it[sp]++]; else { col[u] = 2; sp--; continue; }
            if (nx < 0) continue;
            if (col[nx] == 1) { lineno = forms[nx].line + 1; free(col); FAILX("a cycle of steps that may make 0 machine steps through form %s", forms[nx].name); }
            if (col[nx] == 0) { if (sp == MAXF - 1) { free(col); FAILX("forms too deep"); } col[nx] = 1; stk[++sp] = nx; it[sp] = 0; }
        }
    }
    free(col);
    return 1;
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: rule_check CERTFILE\n"); return 2; }
    FILE *F = fopen(argv[1], "r"); if (!F) { perror("open"); return 2; }
    static char buf[1 << 16]; int cap = 64; lines = malloc(sizeof(char *) * cap);
    while (fgets(buf, sizeof buf, F)) {
        if (!strchr(buf, '\n') && !feof(F)) { printf("FAIL line %d: line too long\n", nlines + 1); return 1; }   /* audit J */
        char *h = strchr(buf, '#'); if (h) *h = 0;
        { /* audit 2026-12-19 (coordinator, after agent AJ): lines other than P/Q/F forms are copied into 4096-byte buffers
             and split into at most 64 tokens; refuse longer ones instead of truncating them silently */
            const char *s0 = buf + strspn(buf, " \t");
            int isform = (s0[0] == 'P' || s0[0] == 'Q' || s0[0] == 'F') && (s0[1] == ' ' || s0[1] == '\t');
            if (!isform) {
                if (strlen(buf) >= 4000) { printf("FAIL line %d: line too long for a non-form line\n", nlines + 1); return 1; }
                int nt = 0, in = 0; for (const char *q = buf; *q; q++) { int sp = (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n'); if (!sp && !in) nt++; in = !sp; }
                if (nt > 64) { printf("FAIL line %d: more than 64 tokens on a non-form line\n", nlines + 1); return 1; }
            }
        }
        if (nlines == cap) { cap *= 2; lines = realloc(lines, sizeof(char *) * cap); }
        lines[nlines++] = strdup(buf);
    }
    char spec[128] = ""; int cycled = 0;
    for (cur = 0; cur < nlines;) {
        lineno = cur + 1; strncpy(buf, lines[cur], sizeof buf - 1); char *tok[64]; int nt = splitline(buf, tok);
        if (!nt) { cur++; continue; }
        if (!strcmp(tok[0], "SPEC")) {
            if (nt != 2 || strlen(tok[1]) != 41 || spec[0]) { printf("FAIL line %d: SPEC (exactly one, 41 characters)\n", lineno); return 1; }   /* audit J */
            for (int f = 0; f < 6; f++) {
                for (int b = 0; b < 2; b++) {
                    const char *t = tok[1] + 7 * f + 3 * b;
                    int okc = (t[0] == '-' && t[1] == '-' && t[2] == '-') || ((t[0] == '0' || t[0] == '1') && (t[1] == 'L' || t[1] == 'R') && t[2] >= 'A' && t[2] <= 'F');
                    if (!okc) { printf("FAIL line %d: SPEC letters\n", lineno); return 1; }
                }
                if (f < 5 && tok[1][7 * f + 6] != '_') { printf("FAIL line %d: SPEC letters\n", lineno); return 1; }
            }
            strcpy(spec, tok[1]);
            for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
                const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
                if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; }
            }
            cur++; continue;
        }
        if (!spec[0]) { printf("FAIL line %d: SPEC must come first\n", lineno); return 1; }
        if (cycled) { printf("FAIL line %d: nothing may follow CYCLE\n", lineno); return 1; }
        if (!strcmp(tok[0], "RULE")) {
            if (nrules == 512) { printf("FAIL line %d: too many rules\n", lineno); return 1; }
            Rule *r = &rules[nrules]; memset(r, 0, sizeof *r);
            if (nt < 3 || strlen(tok[1]) > 63) goto bad;
            for (int i = 0; i < nrules; i++) if (!strcmp(rules[i].name, tok[1])) { snprintf(why, sizeof why, "duplicate rule %s", tok[1]); goto bad; }
            strcpy(r->name, tok[1]);
            if (!strcmp(tok[2], "DIRECT") && nt == 3) r->ind = 0;
            else if (!strcmp(tok[2], "INDUCTION") && nt == 4 && strlen(tok[3]) == 1) {
                r->ind = 1; r->indv = -1; for (int v = 0; v < NV; v++) if (tok[3][0] == VN[v]) r->indv = v;
                if (r->indv < 0) { snprintf(why, sizeof why, "bad induction variable"); goto bad; }
            } else { snprintf(why, sizeof why, "RULE name DIRECT | RULE name INDUCTION v"); goto bad; }
            cur++;
            char pb[1 << 16];
            if (cur + 1 >= nlines || strncmp(lines[cur], "P ", 2) || strncmp(lines[cur + 1], "Q ", 2)) { lineno = cur + 1; snprintf(why, sizeof why, "P and Q lines expected"); goto bad; }
            lineno = cur + 1; strncpy(pb, lines[cur] + 2, sizeof pb - 1); if (!pform(pb, &r->P)) goto bad;
            lineno = cur + 2; strncpy(pb, lines[cur + 1] + 2, sizeof pb - 1); if (!pform(pb, &r->Q)) goto bad;
            if (r->P.ann[0] || r->P.ann[1] || r->Q.ann[0] || r->Q.ann[1]) { snprintf(why, sizeof why, "@ contexts are for FORMs only"); goto bad; }
            if (r->P.L.bnd != r->Q.L.bnd || r->P.R.bnd != r->Q.R.bnd) { snprintf(why, sizeof why, "P and Q must have the same $ ends"); goto bad; }
            cur += 2;
            char *stopped; Ex S[NV];
            if (!r->ind) {
                ident(S); Cf c; subst(&r->P, S, &c); int pos;
                if (!proof(&c, 0, 0, 0, &pos, "END", 0, &stopped)) goto bad;
                if (!endform(&c, &r->Q, S, "the proof")) goto bad;
                r->pos = pos;
            } else {
                lineno = cur + 1;
                int ntb = 0;
                while (cur < nlines && !(ntb = splitline(strcpy(buf, lines[cur]), tok))) cur++;
                lineno = cur + 1;
                if (cur >= nlines || ntb != 1 || strcmp(tok[0], "BASE")) { snprintf(why, sizeof why, "BASE expected"); goto bad; }
                cur++;
                ident(S); S[r->indv] = (Ex){{0}, 0};
                Cf c; subst(&r->P, S, &c); int pb0, ps0;
                if (!proof(&c, r, 0, 0, &pb0, "INDSTEP", 0, &stopped)) goto bad;
                if (!endform(&c, &r->Q, S, "BASE")) goto bad;
                ident(S); S[r->indv].k = 1;
                Cf d; subst(&r->P, S, &d);
                if (!proof(&d, r, 1, pb0, &ps0, "END", 0, &stopped)) goto bad;
                if (!endform(&d, &r->Q, S, "INDSTEP")) goto bad;
                r->pos = pb0 && ps0;
            }
            nrules++;
            continue;
        }
        if (!strcmp(tok[0], "DFA")) {
            /* DFA n  then n lines "acc d0 d1" */
            if (nq || nt != 2 || (nq = atoi(tok[1])) < 1 || nq > MAXQ) { snprintf(why, sizeof why, "DFA n (once, 1..%d)", MAXQ); goto bad; }
            for (int q = 0; q < nq; q++) {
                cur++; lineno = cur + 1;
                if (cur >= nlines || splitline(strcpy(buf, lines[cur]), tok) != 3) { snprintf(why, sizeof why, "DFA row"); goto bad; }
                qacc[q] = atoi(tok[0]); qd[q][0] = atoi(tok[1]); qd[q][1] = atoi(tok[2]);
                if ((qacc[q] != 0 && qacc[q] != 1) || qd[q][0] < 0 || qd[q][0] >= nq || qd[q][1] < 0 || qd[q][1] >= nq) { snprintf(why, sizeof why, "DFA row"); goto bad; }
            }
            for (int q = 0; q < nq; q++) if (qacc[q] && !qacc[qd[q][0]]) { snprintf(why, sizeof why, "DFA is not zero-closed: %d accepts, its 0-successor does not", q); goto bad; }
            zsat();
            cur++; continue;
        }
        if (!strcmp(tok[0], "FORM")) {
            if (nforms == MAXF || nt != 2 || strlen(tok[1]) > 63) { snprintf(why, sizeof why, "FORM name"); goto bad; }
            Form *f = &forms[nforms]; memset(f, 0, sizeof *f); strcpy(f->name, tok[1]); f->line = cur;
            for (int i = 0; i < nforms; i++) if (!strcmp(forms[i].name, f->name)) { snprintf(why, sizeof why, "duplicate form %s", f->name); goto bad; }
            cur++; lineno = cur + 1;
            if (cur >= nlines || strncmp(lines[cur], "F ", 2)) { snprintf(why, sizeof why, "F line expected"); goto bad; }
            char pb[1 << 16]; strncpy(pb, lines[cur] + 2, sizeof pb - 1); allowset = 1; int okf = pform(pb, &f->F); allowset = 0; if (!okf) goto bad;
            cur++;
            while (cur < nlines && !splitline(strcpy(buf, lines[cur]), tok)) cur++;
            f->just = cur; lineno = cur + 1;
            if (cur >= nlines) { snprintf(why, sizeof why, "justification expected"); goto bad; }
            nt = splitline(strcpy(buf, lines[cur]), tok);
            if (!strcmp(tok[0], "SPLIT") || !strcmp(tok[0], "SPLITVAR") || !strcmp(tok[0], "SPLITW")) cur++;
            else if (!strcmp(tok[0], "GO")) {
                while (cur < nlines && (!(nt = splitline(strcpy(buf, lines[cur]), tok)) || strcmp(tok[0], "TO"))) cur++;
                if (cur >= nlines) { snprintf(why, sizeof why, "GO without TO"); goto bad; }
                cur++;
            } else if (!strcmp(tok[0], "EMPTY")) cur++;
            else { snprintf(why, sizeof why, "SPLIT, SPLITVAR, SPLITW, GO or EMPTY expected"); goto bad; }
            nforms++; continue;
        }
        if (!strcmp(tok[0], "INIT")) {
            if (initline >= 0) { snprintf(why, sizeof why, "two INIT lines"); goto bad; }
            initline = cur; cur++; continue;
        }
        if (!strcmp(tok[0], "CYCLE")) {
            /* CYCLE rule START t AT v=int ... NEXT v:=expr ... */
            if (nt < 4 || strcmp(tok[2], "START")) { snprintf(why, sizeof why, "CYCLE rule START t AT ... NEXT ..."); goto bad; }
            const Rule *r = 0; for (int i = 0; i < nrules; i++) if (!strcmp(rules[i].name, tok[1])) r = &rules[i];
            if (!r) { snprintf(why, sizeof why, "unknown rule %s", tok[1]); goto bad; }
            if (!r->pos) { snprintf(why, sizeof why, "rule %s is not positive (it may make 0 steps)", r->name); goto bad; }
            long long t = atoll(tok[3]); if (t < 0) goto bad;
            int ia = -1, in = -1; for (int i = 4; i < nt; i++) { if (!strcmp(tok[i], "AT")) ia = i; if (!strcmp(tok[i], "NEXT")) in = i; }
            if (ia < 0 || in < ia) { snprintf(why, sizeof why, "CYCLE needs AT then NEXT"); goto bad; }
            Ex A[NV]; memset(A, 0, sizeof A);
            for (int i = ia + 1; i < in; i++) {
                int v = -1; for (int u = 0; u < NV; u++) if (tok[i][0] == VN[u]) v = u;
                if (v < 0 || tok[i][1] != '=' || tok[i][2] < '0' || tok[i][2] > '9') { snprintf(why, sizeof why, "bad AT %s", tok[i]); goto bad; }
                { const char *d = tok[i] + 2; if (strlen(d) > 9 || strspn(d, "0123456789") != strlen(d)) { snprintf(why, sizeof why, "bad AT %s", tok[i]); goto bad; } A[v].k = atol(d); }
            }
            Ex N[NV]; if (!psubst(tok + in + 1, nt - in - 1, N)) goto bad;
            { Cf q = r->Q, pn; Ex id[NV]; ident(id); Cf qq; subst(&q, id, &qq); subst(&r->P, N, &pn);
              if (!formeq(&qq, &pn)) { snprintf(why, sizeof why, "Q of %s is not P[NEXT]", r->name); goto bad; } }
            Cf c; if (!runblank(t, &c)) goto bad;
            if (!apply(&c, r, A)) { snprintf(why + strlen(why), sizeof why - strlen(why), " (configuration after START)"); goto bad; }
            cycled = 1; cur++; continue;
        }
        snprintf(why, sizeof why, "unexpected line"); goto bad;
    }
    if (nforms || initline >= 0) {
        if (cycled) { lineno = initline + 1; snprintf(why, sizeof why, "use either CYCLE or FORMs"); goto bad; }
        if (initline < 0) { lineno = nlines; snprintf(why, sizeof why, "FORMs without INIT"); goto bad; }
        if (!checkforms()) goto bad;
        lineno = initline + 1; strncpy(buf, lines[initline], sizeof buf - 1); char *tok[64]; int nt = splitline(buf, tok);
        if (nt < 5 || strcmp(tok[2], "START") || strcmp(tok[4], "AT")) { snprintf(why, sizeof why, "INIT form START t AT v=int ..."); goto bad; }
        int g = formidx(tok[1]); if (g < 0) { snprintf(why, sizeof why, "INIT: unknown form"); goto bad; }
        long long t = atoll(tok[3]); if (t < 0) goto bad;
        Ex A[NV]; memset(A, 0, sizeof A);
        for (int i = 5; i < nt; i++) {
            int v = -1; for (int u = 0; u < NV; u++) if (tok[i][0] == VN[u]) v = u;
            if (v < 0 || tok[i][1] != '=' || tok[i][2] < '0' || tok[i][2] > '9') { snprintf(why, sizeof why, "bad AT %s", tok[i]); goto bad; }
            { const char *d = tok[i] + 2; if (strlen(d) > 9 || strspn(d, "0123456789") != strlen(d)) { snprintf(why, sizeof why, "bad AT %s", tok[i]); goto bad; } A[v].k = atol(d); }
        }
        Cf c; if (!runblank(t, &c)) goto bad;
        Cf G = fsub(&forms[g].F, A);
        if (!member(&c, &G, &forms[g].F, 0)) { snprintf(why, sizeof why, "the configuration after START is not in form %s", forms[g].name); goto bad; }
        printf("PASS %s (non-halting, %d forms)\n", spec, nforms); return 0;
    }
    if (cycled) printf("PASS %s (non-halting)\n", spec); else printf("RULES OK %s %d\n", spec, nrules);
    return 0;
bad:
    printf("FAIL line %d: %s\n", lineno, why);
    return 1;
}
