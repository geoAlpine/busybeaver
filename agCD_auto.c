/* agCD_auto.c (2026-12-20, agent CD): agCB_auto.c plus one job kind "Q @S <state> <k> <c>": stop at the c-th time the head is in
 * <state> with the left side fully literal and exactly k cells long (k = 0: left window used up), and write that form as Q.
 * "Q @J [c]": stop at the c-th loop form (default 1), state E with the cells 10100100100 just left of the head.
 * "Q @R": stop when the head is about to read the first cell beyond the right window (the right window is used up).
 * Still only a writer; rule_check checks every rule.
 * Header of agCB_auto.c:
 * agCB_auto.c (2026-12-20, agent CB): agBV_auto.c plus env DUMP=1, which prints to stderr the symbolic form before every
 * APPLY line of a proof (to read off loop invariants).  Still only a writer; rule_check checks every rule.
 * Header of agBV_auto.c:
 * agBV_auto.c (2026-12-20, agent BV): agBT_auto.c with one more job kind: "Q @H" stops at the first configuration
 * whose next transition halts (state F reading 1) and writes it as Q.  The rule then says P reaches that configuration;
 * the halt itself is the next machine step (F1 = --- in the table).  Still only a writer: rule_check checks every rule.
 * Header of agBT_auto.c:
 * agBT_auto.c (2026-12-20, agent BT): a copy of agBN_auto.c (agent BN) with two changes:
 *   (1) a job whose Q line is "Q ?" stops at the first arrival at c (PAIR frame) and writes the reached form as Q;
 *   (2) excursion rules may have a right WINDOW (no $): the excursion proof then may not read beyond it, which rule_check
 *       enforces, so such a rule holds for every right context.
 * It is still only a proof writer; rule_check checks everything it writes.
 * Header of agBN_auto.c:
 * agBN_auto.c (2026-12-20, agent BN): a PROOF WRITER for rule_check certificates of machine #1.  It is not a checker:
 * everything it writes is checked afterwards by the unchanged rule_check.c.  It includes rule_check.c (unchanged) to
 * reuse its forms, stepping and APPLY, and renames rule_check's main.
 *
 *   ./_build/agBN_auto BASE.rule JOBS > generated.rule
 *
 * BASE.rule is loaded with rule_check's own code (its rules become available).  JOBS has blocks
 *     JOB <name> <PAIR|PLAIN>
 *     P <form>
 *     Q <form>
 * For each job the writer runs the machine symbolically from P:
 *   - a literal head cell: one machine step (runs of steps are written as STEP k);
 *   - the head on a block w^e (variable e) of R: it writes a right-walk rule  s A | (w^q)^n  ->  s v^n A |
 *     (A = up to 4 literal cells left of the head; the crossing of one copy is checked on literal cells);
 *   - a left move into a block w^e of L: a left-walk rule  s (w^q)^n | R0  ->  s | R0 u^n;
 *   - PAIR jobs (frame with c = the first cell of P's L, or the head cell of P if P's L is empty): every right move
 *     from c+5 starts an EXCURSION RULE with an empty left window (P = the configuration at c+6 after the move,
 *     Q = the configuration at c+6 just before the next left move), as in agBK's KX* rules;
 *   - it stops when the form equals Q.
 * Output: rule text (walk rules, excursion rules, then the job's rule), in rule_check syntax.
 * Machine-stepping happens only here, in C. */
#include <stdarg.h>
#define main rc_main
#include "rule_check.c"
#undef main

static void cfcopy(const Cf *a, Cf *b) {
    *b = *a; b->L.v = 0; b->L.n = b->L.cap = 0; b->R.v = 0; b->R.n = b->R.cap = 0; b->L.bnd = a->L.bnd; b->R.bnd = a->R.bnd;
    for (int i = 0; i < a->L.n; i++) push(&b->L, a->L.v[i]);
    for (int i = 0; i < a->R.n; i++) push(&b->R, a->R.v[i]);
}
static void cffree(Cf *c) { sfree(&c->L); sfree(&c->R); }
/* literal cells nearest the head on a side (up to k), in order away from the head; returns count, -1 var block first */
static int peekcells(const Side *s, int k, char *out) {
    Side t = {0}; t.bnd = s->bnd; for (int i = 0; i < s->n; i++) push(&t, s->v[i]);
    int n = 0;
    while (n < k) { int b; int r = pop(&t, &b); if (r == -1) { if (n == 0) { sfree(&t); return -1; } break; } if (r == -2) break; out[n++] = '0' + b; }
    out[n] = 0; sfree(&t); return n;
}
static long exact_len(const Side *s) { long n = 0; for (int i = 0; i < s->n; i++) { const It *x = &s->v[i]; if (isvar(x->e) || x->sid) return -1; n += (long)x->len * x->e.k; } return n; }
/* far-end literal prefix length */
static long pre_len(const Side *s) { long n = 0; for (int i = 0; i < s->n; i++) { const It *x = &s->v[i]; if (isvar(x->e) || x->sid) return n; n += (long)x->len * x->e.k; } return n; }

static void exstr(Ex e, char *o) {
    int k = 0, any = 0; o[0] = 0;
    for (int v = 0; v < NV; v++) if (e.c[v]) { k += sprintf(o + k, "%s%ld%c", any ? "+" : "", e.c[v], VN[v]); any = 1; }
    if (e.k || !any) sprintf(o + k, "%s%ld", any ? "+" : "", e.k);
}
static void sidestr(const Side *s, int rev, char *o) {
    int k = 0; o[0] = 0;
    for (int j = 0; j < s->n; j++) {
        const It *x = &s->v[rev ? s->n - 1 - j : j];
        if (x->sid) { fprintf(stderr, "set block\n"); exit(4); }
        for (int i = 0; i < x->len; i++) o[k++] = x->w[rev ? x->len - 1 - i : i];
        if (isvar(x->e) || x->e.k != 1) { char e[128]; exstr(x->e, e); k += sprintf(o + k, "^%s", e); }
        o[k++] = ' ';
    }
    o[k] = 0;
}
static char *formstr(const Cf *c0) {
    static char buf[1 << 16]; char l[1 << 15], r[1 << 15]; Cf c; cfcopy(c0, &c); canon(&c.L); canon(&c.R);
    sidestr(&c.L, 0, l); sidestr(&c.R, 1, r);
    snprintf(buf, sizeof buf, "%c %s%s| %s%s", 'A' + c.st, c.L.bnd ? "$ " : "", l, r, c.R.bnd ? "$" : "");
    cffree(&c); return buf;
}
/* ---- output buffer of generated rules ---- */
static char *outbuf; static size_t outn, outcap;
static void emit(const char *fmt, ...) {
    char tmp[1 << 16]; va_list ap; va_start(ap, fmt); int n = vsnprintf(tmp, sizeof tmp, fmt, ap); va_end(ap);
    if (outn + n + 1 > outcap) { outcap = (outn + n + 1) * 2; outbuf = realloc(outbuf, outcap); }
    memcpy(outbuf + outn, tmp, n); outn += n; outbuf[outn] = 0;
}
static Rule *addrule(const char *name, const char *P, const char *Q, int pos, int ind) {
    if (nrules >= 510) { fprintf(stderr, "too many rules (rule_check holds 512)\n"); exit(5); }
    Rule *r = &rules[nrules]; memset(r, 0, sizeof *r); strcpy(r->name, name);
    char b[1 << 16]; strcpy(b, P); if (!pform(b, &r->P)) { fprintf(stderr, "pform P %s: %s\n", P, why); exit(4); }
    strcpy(b, Q); if (!pform(b, &r->Q)) { fprintf(stderr, "pform Q %s: %s\n", Q, why); exit(4); }
    canon(&r->P.L); canon(&r->P.R); canon(&r->Q.L); canon(&r->Q.R);
    r->pos = pos; r->ind = ind; r->indv = ind ? 0 : 0; nrules++; return r;
}
/* walk rule cache */
typedef struct { char P[512], Q[512], name[32]; } WR;
static WR wr[4096]; static int nwr; static const char *prefix = "NB";
static const char *findwalk(const char *P, const char *Q) { for (int i = 0; i < nwr; i++) if (!strcmp(wr[i].P, P) && !strcmp(wr[i].Q, Q)) return wr[i].name; return 0; }

/* literal run of one copy: L = A (window), R = word (window).  RW: stop when L has k+len cells and R is empty.
   returns steps or -1; fills final L */
static long litrun_rw(int st, const char *A, const char *w, int *endst, char *fin) {
    Cf c; memset(&c, 0, sizeof c); c.st = st; int k = strlen(A), L = strlen(w);
    for (int i = 0; i < k; i++) push(&c.L, lit(A[i] - '0'));
    for (int i = L - 1; i >= 0; i--) push(&c.R, lit(w[i] - '0'));
    long t = 0;
    while (1) {
        long le = exact_len(&c.L);
        if (le == k + L && c.R.n == 0) break;
        if (t > 100000) { cffree(&c); return -1; }
        if (!step(&c, 1)) { cffree(&c); return -1; }
        t++;
    }
    *endst = c.st; char tmp[256]; peekcells(&c.L, k + L, tmp);   /* away from head: reversed tape order */
    int n = strlen(tmp); for (int i = 0; i < n; i++) fin[i] = tmp[n - 1 - i]; fin[n] = 0;
    cffree(&c); return t;
}
/* LW: L = w (window), R = R0 (window); stop at the first time L is empty */
static long litrun_lw(int st, const char *w, const char *R0, int *endst, char *fin) {
    Cf c; memset(&c, 0, sizeof c); c.st = st; int m = strlen(R0), L = strlen(w);
    for (int i = 0; i < L; i++) push(&c.L, lit(w[i] - '0'));
    for (int i = m - 1; i >= 0; i--) push(&c.R, lit(R0[i] - '0'));
    long t = 0;
    while (c.L.n > 0) {
        if (t > 100000) { cffree(&c); return -1; }
        if (!step(&c, 1)) { cffree(&c); return -1; }
        t++;
    }
    *endst = c.st; peekcells(&c.R, m + L + 64, fin);
    cffree(&c); return t;
}
static int nwalk;
static const char *mkwalk(const char *P, const char *Q, long t, long base) {
    const char *f = findwalk(P, Q); if (f) return f;
    WR *x = &wr[nwr++]; strcpy(x->P, P); strcpy(x->Q, Q); snprintf(x->name, sizeof x->name, "%sW%d", prefix, ++nwalk);
    emit("RULE %s INDUCTION n\nP %s\nQ %s\nBASE\nSTEP %ld\nINDSTEP\nSTEP %ld\nAPPLY %s\nSTEP 0\nEND\n", x->name, P, Q, base, t, x->name);
    addrule(x->name, P, Q, t > 0 || base > 0, 1);
    return x->name;
}
static void rev(char *s) { int n = strlen(s); for (int i = 0; i < n / 2; i++) { char q = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = q; } }
/* try a right walk at the current form; on success apply it and write the APPLY line into pl */
static int try_rw(Cf *c, char *pl) {
    It x = c->R.v[c->R.n - 1]; if (!isvar(x.e) || x.sid) return 0;
    char w[64]; memcpy(w, x.w, x.len); w[x.len] = 0; rev(w);   /* tape order */
    char Lc[48]; int kmax = peekcells(&c->L, 40, Lc); if (kmax < 0) kmax = 0;   /* Lc: away from head */
    for (int q = 1; q <= 4; q++) {
        int g = 1; for (int v = 0; v < NV; v++) if (x.e.c[v] % q) g = 0;
        if (!g) continue;
        char wq[256] = ""; for (int i = 0; i < q; i++) strcat(wq, w);
        for (int k = 0; k <= kmax; k++) {
            char A[48]; for (int i = 0; i < k; i++) A[i] = Lc[k - 1 - i]; A[k] = 0;   /* tape order */
            int es; char fin[256]; long t = litrun_rw(c->st, A, wq, &es, fin);
            if (t < 0 || es != c->st) continue;
            if (strcmp(fin + strlen(wq), A)) continue;
            char v[256]; memcpy(v, fin, strlen(wq)); v[strlen(wq)] = 0;
            char P[512], Q[512]; snprintf(P, sizeof P, "%c %s | %s^n", 'A' + c->st, A, wq); snprintf(Q, sizeof Q, "%c %s^n %s |", 'A' + c->st, v, A);
            const char *nm = mkwalk(P, Q, t, 0);
            Ex S[NV]; ident(S); Ex e = x.e; for (int vv = 0; vv < NV; vv++) e.c[vv] /= q; S[0] = e;
            Rule *r = 0; for (int i = 0; i < nrules; i++) if (!strcmp(rules[i].name, nm)) r = &rules[i];
            if (!apply(c, r, S)) { fprintf(stderr, "RW apply failed %s: %s\n", nm, why); continue; }
            char es2[64]; exstr(e, es2); sprintf(pl, "APPLY %s n:=%s", nm, es2); return 1;
        }
    }
    return 0;
}
static int try_lw(Cf *c, char *pl) {
    It x = c->L.v[c->L.n - 1]; if (!isvar(x.e) || x.sid) return 0;
    char w[64]; memcpy(w, x.w, x.len); w[x.len] = 0;   /* tape order */
    char Rc[48]; int mmax = peekcells(&c->R, 40, Rc); if (mmax < 1) return 0;   /* Rc: away from head = tape order */
    for (int q = 1; q <= 4; q++) {
        int g = 1; for (int v = 0; v < NV; v++) if (x.e.c[v] % q) g = 0;
        if (!g) continue;
        char wq[256] = ""; for (int i = 0; i < q; i++) strcat(wq, w);
        for (int m = 1; m <= mmax; m++) {
            char R0[48]; memcpy(R0, Rc, m); R0[m] = 0;
            int es; char fin[512]; long t = litrun_lw(c->st, wq, R0, &es, fin);
            if (t < 0 || es != c->st) continue;
            if ((int)strlen(fin) < m + (int)strlen(wq) || strncmp(fin, R0, m)) continue;
            char u[256]; memcpy(u, fin + m, strlen(wq)); u[strlen(wq)] = 0;
            char P[512], Q[512]; snprintf(P, sizeof P, "%c %s^n | %s", 'A' + c->st, wq, R0); snprintf(Q, sizeof Q, "%c | %s %s^n", 'A' + c->st, R0, u);
            const char *nm = mkwalk(P, Q, t, 0);
            Ex S[NV]; ident(S); Ex e = x.e; for (int vv = 0; vv < NV; vv++) e.c[vv] /= q; S[0] = e;
            Rule *r = 0; for (int i = 0; i < nrules; i++) if (!strcmp(rules[i].name, nm)) r = &rules[i];
            if (!apply(c, r, S)) { fprintf(stderr, "LW apply failed %s: %s\n", nm, why); continue; }
            char es2[64]; exstr(e, es2); sprintf(pl, "APPLY %s n:=%s", nm, es2); return 1;
        }
    }
    return 0;
}
/* canonical rotation: if the canonical form of side (0 L, 1 R) has a literal cell next to the head, apply the zero-step
   rule KROT<L|R><state><cell> of agBK_rules.rule (P = Q, one window cell), which makes rule_check use that form */
static int rotate(Cf *c, int side, char *pl) {
    Side t = {0}; Side *s = side ? &c->R : &c->L; t.bnd = s->bnd; for (int i = 0; i < s->n; i++) push(&t, s->v[i]);
    canon(&t); char h[4]; int k = peekcells(&t, 1, h); sfree(&t);
    if (k != 1) return 0;
    char nm[32]; snprintf(nm, sizeof nm, "KROT%c%c%c", side ? 'R' : 'L', 'A' + c->st, h[0]);
    Rule *r = 0; for (int i = 0; i < nrules; i++) if (!strcmp(rules[i].name, nm)) r = &rules[i];
    if (!r) return 0;
    Cf d; cfcopy(c, &d);
    Ex S[NV]; ident(S); if (!apply(&d, r, S)) { cffree(&d); return 0; }
    Side *s2 = side ? &d.R : &d.L; char h2[4]; if (peekcells(s2, 1, h2) != 1) { cffree(&d); return 0; }
    cffree(c); *c = d;
    sprintf(pl, "APPLY %s", nm); return 1;
}
/* ---- the symbolic run ---- */
typedef struct { char *s; size_t n, cap; } Buf;
static int dumpf;
static void bput(Buf *b, const char *s) { size_t l = strlen(s); if (b->n + l + 2 > b->cap) { b->cap = (b->n + l + 2) * 2; b->s = realloc(b->s, b->cap); } memcpy(b->s + b->n, s, l); b->n += l; b->s[b->n++] = '\n'; b->s[b->n] = 0; }
static int nexc; static const char *jobname;
static int arrived, nowrap_after, qauto, qk, qh, qs, qsst, qsk, qsc, qscnt, qr, qj, qjc, qjn;   /* PAIR: the head has been on c (the life has ended); env NOWRAP_AFTER=1: no excursion rules after that */
/* mode 0: stop at Q.  mode 1: excursion: stop when L is empty and the next move is left.  pair: wrap excursions from c+5
   (cpos = number of L cells at c, i.e. head at c+5 when exact L length == cpos+5) */
static int run(Cf *c, const Cf *Q, int mode, int pair, long cpos, Buf *pf, int depth) {
    long acc = 0, guard = 0; char line[256];
#define FLUSH do { if (acc) { char sl[32]; sprintf(sl, "STEP %ld", acc); bput(pf, sl); acc = 0; } } while (0)
    while (1) {
        if (++guard > 5000000) { fprintf(stderr, "%s: step budget\n", jobname); return 0; }
        if (mode == 0 && qauto && arrived) { FLUSH; return 1; }
        if (mode == 0 && qk && c->L.n == 0 && c->st == 2) { char hh[4]; if (peekcells(&c->R, 1, hh) == 1 && hh[0] == '1') { FLUSH; return 1; } }
        if (getenv("TRACEQ") && mode == 0) fprintf(stderr, "TQ len=%ld %s\n", exact_len(&c->L), formstr(c));
        if (mode == 0 && qj && c->st == 4) { char lc[16]; if (peekcells(&c->L, 11, lc) == 11 && !strcmp(lc, "00100100101") && ++qjn == qjc) { FLUSH; return 1; } }
        if (mode == 0 && qs && (qsst < 0 || c->st == qsst) && exact_len(&c->L) == qsk) { if (++qscnt == qsc) { FLUSH; return 1; } }
        if (mode == 0 && !qauto && !qk && !qh && !qs && !qr && !qj && Q->st == c->st) { Cf a, b; cfcopy(c, &a); cfcopy(Q, &b); int eq = formeq(&a, &b); cffree(&a); cffree(&b); if (eq) { FLUSH; return 1; } }
        char h[4]; int hb = peekcells(&c->R, 1, h);
        if (hb == -1 && rotate(c, 1, line)) { FLUSH; bput(pf, line); continue; }
        if (dumpf && hb == -1) fprintf(stderr, "DUMP %s :: %s\n", jobname, formstr(c));
        if (hb == -1) { FLUSH; if (!try_rw(c, line)) { fprintf(stderr, "%s: no right walk at %s\n", jobname, formstr(c)); return 0; } bput(pf, line); continue; }
        if (hb == 0 && !c->R.bnd && mode == 0 && qr) { FLUSH; return 1; }
        if (hb == 0 && !c->R.bnd) { fprintf(stderr, "%s: reads beyond the right window at %s\n", jobname, formstr(c)); return 0; }
        int b = hb ? h[0] - '0' : 0;
        if (HL[c->st][b] && mode == 0 && qh) { FLUSH; return 1; }
        if (HL[c->st][b]) { fprintf(stderr, "%s: halt at %s\n", jobname, formstr(c)); return 0; }
        int mv = MV[c->st][b];
        if (mv < 0) {
            if (c->L.n == 0 && !c->L.bnd) { if (mode == 1) { FLUSH; return 1; } fprintf(stderr, "%s: left window at %s\n", jobname, formstr(c)); return 0; }
            It *t = &c->L.v[c->L.n - 1];
            if ((isvar(t->e) || t->sid) && rotate(c, 0, line)) { FLUSH; bput(pf, line); continue; }
            if (dumpf && (isvar(t->e) || t->sid)) fprintf(stderr, "DUMPL %s :: %s\n", jobname, formstr(c));
            if (isvar(t->e) || t->sid) { FLUSH; if (!try_lw(c, line)) { fprintf(stderr, "%s: no left walk at %s\n", jobname, formstr(c)); return 0; } bput(pf, line); continue; }
            if (!step(c, 1)) { fprintf(stderr, "%s: step %s\n", jobname, why); return 0; }
            acc++; if (pair && exact_len(&c->L) == cpos) arrived = 1;
            continue;
        }
        long le = exact_len(&c->L);
        if (!step(c, 1)) { fprintf(stderr, "%s: step %s\n", jobname, why); return 0; }
        acc++;
        if (pair && le == cpos + 5 && !(nowrap_after && arrived)) {
            FLUSH;
            /* excursion rule */
            Cf e; memset(&e, 0, sizeof e); e.st = c->st; for (int i = 0; i < c->R.n; i++) push(&e.R, c->R.v[i]); e.R.bnd = c->R.bnd;
            char Pstr[1 << 16]; strcpy(Pstr, formstr(&e));
            Buf sub = {0}; Cf e2; cfcopy(&e, &e2);
            if (!run(&e2, 0, 1, 0, 0, &sub, depth + 1)) return 0;
            char Qstr[1 << 16]; strcpy(Qstr, formstr(&e2));
            char nm[64]; snprintf(nm, sizeof nm, "%s_X%d", jobname, ++nexc);
            emit("RULE %s DIRECT\nP %s\nQ %s\n%sEND\n", nm, Pstr, Qstr, sub.s ? sub.s : "STEP 0\n");
            addrule(nm, Pstr, Qstr, 1, 0);
            Ex S[NV]; ident(S); Rule *r = &rules[nrules - 1];
            if (!apply(c, r, S)) { fprintf(stderr, "%s: excursion apply failed: %s\n", jobname, why); return 0; }
            sprintf(line, "APPLY %s", nm); bput(pf, line);
            cffree(&e2); cffree(&e); free(sub.s);
        }
    }
}
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: agBN_auto BASE JOBS [prefix]\n"); return 2; }
    if (argc > 3) prefix = argv[3];
    dumpf = getenv("DUMP") != 0;
    nowrap_after = getenv("NOWRAP_AFTER") && atoi(getenv("NOWRAP_AFTER"));
    char *av[2] = {argv[0], argv[1]};
    FILE *so = stdout; stdout = stderr; int rc = rc_main(2, av); stdout = so;
    if (rc) { fprintf(stderr, "base file failed\n"); return 2; }
    /* the base may already contain walk rules of ours: register them for reuse */
    for (int i = 0; i < nrules; i++) if (!strncmp(rules[i].name, prefix, strlen(prefix)) && rules[i].name[strlen(prefix)] == 'W') {
        WR *x = &wr[nwr++]; strcpy(x->name, rules[i].name);
        strcpy(x->P, formstr(&rules[i].P)); strcpy(x->Q, formstr(&rules[i].Q));
        int k = atoi(rules[i].name + strlen(prefix) + 1); if (k > nwalk) nwalk = k;
    }
    FILE *J = fopen(argv[2], "r"); if (!J) { perror("jobs"); return 2; }
    char ln[1 << 16], name[64] = "", kind[16] = "", Ps[1 << 16] = "", Qs[1 << 16] = "";
    int ok = 1;
    while (fgets(ln, sizeof ln, J)) {
        char *h = strchr(ln, '#'); if (h) *h = 0;
        if (!strncmp(ln, "JOB ", 4)) { sscanf(ln + 4, "%63s %15s", name, kind); continue; }
        if (!strncmp(ln, "P ", 2)) { strcpy(Ps, ln + 2); continue; }
        if (!strncmp(ln, "Q ", 2)) {
            strcpy(Qs, ln + 2);
            jobname = name; nexc = 0; outn = 0; if (outbuf) outbuf[0] = 0;
            Cf P, Q; char b[1 << 16]; strcpy(b, Ps); if (!pform(b, &P)) { fprintf(stderr, "%s P: %s\n", name, why); return 3; }
            qauto = (Qs[0] == '?'); qk = !strncmp(Qs, "@C1", 3); qh = !strncmp(Qs, "@H", 2);
            qs = !strncmp(Qs, "@S", 2); qscnt = 0; if (qs) { char sc; if (sscanf(Qs + 2, " %c %d %d", &sc, &qsk, &qsc) != 3) { fprintf(stderr, "bad @S\n"); return 3; } qsst = sc == '*' ? -1 : sc - 'A'; }
            qr = !strncmp(Qs, "@R", 2); qj = !strncmp(Qs, "@J", 2); qjn = 0; qjc = 1; if (qj) sscanf(Qs + 2, "%d", &qjc);
            if (qauto || qk || qh || qs || qr || qj) strcpy(Qs, Ps);
            strcpy(b, Qs); if (!pform(b, &Q)) { fprintf(stderr, "%s Q: %s\n", name, why); return 3; }
            canon(&P.L); canon(&P.R); canon(&Q.L); canon(&Q.R);
            long cpos = exact_len(&P.L); int pair = !strcmp(kind, "PAIR");
            if (pair && cpos != 0 && cpos != 6) { fprintf(stderr, "%s: PAIR needs P.L of 0 or 6 cells\n", name); return 3; }
            if (cpos == 6) cpos = 0;
            Buf pf = {0}; Cf c; cfcopy(&P, &c); arrived = 0;
            if (!run(&c, &Q, 0, pair, cpos, &pf, 0)) { ok = 0; fprintf(stderr, "JOB %s FAILED\n", name); fputs(outbuf ? outbuf : "", stdout); continue; }
            if (qauto || qk || qh || qs || qr || qj) { strcpy(Qs, formstr(&c)); }
            char *Pt = strtok(Ps, "\n"), *Qt = strtok(Qs, "\n");
            emit("RULE %s DIRECT\nP %s\nQ %s\n%sEND\n", name, Pt, Qt, pf.s ? pf.s : "STEP 0\n");
            addrule(name, Pt, Qt, 1, 0);
            fputs(outbuf, stdout); fflush(stdout);
            fprintf(stderr, "JOB %s ok\n", name);
        }
    }
    return ok ? 0 : 1;
}
