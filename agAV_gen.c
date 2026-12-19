/* agAV_gen.c (agent AV, 2026-12-19): agAP_gen.c + env ANYT=1 (the target is matched after every step, not only at left events).
 * agAP_gen.c: agent AP's copy of agAJ_gen.c (2026-12-19).  Additions: env DUMPEV=k DUMPPFX=p (dump the form every k
 * left events), env TQ=1 (with TEMPL: the final rule's Q is the matched template T_Y(a n + b, y) written by substitution).
 * agAJ_gen.c (agent AJ, 2026-12-19): writes rule_check proofs by SYMBOLIC simulation.
 *
 * It includes rule_check.c unchanged (its main renamed), so the forms, the canonical form, STEP and APPLY used here are
 * exactly rule_check's.  This program is only a proof WRITER: every line it writes is checked again by ./_build/rule_check.
 *
 * Starting from a form (state, L | R, with symbolic exponents), it steps the machine (STEP) while the head reads literal
 * cells, and whenever the head is near a block with a variable exponent it looks for a "chain" (an iteration that moves
 * the head by P = j*p cells into the block, eats j copies, and returns to the same state with the same window):
 *   right (block on R):  RULE C INDUCTION n   P q [$] S | Lt X^(jn)      Q q [$] o^n S | Lt
 *   left  (block on L):  RULE C INDUCTION n   P q X^(jn) Lt | S [$]      Q q Lt | S o^n [$]
 * (BASE empty, INDSTEP = STEP s, APPLY C), found by running the machine on the concrete window, checked here at once
 * with rule_check's own step/apply/formeq, and applied with n := (exponent of the block + copies absorbed)/j.
 *
 *   ./_build/agAJ_gen SPEC FORMFILE OUTFILE [MAXEVENTS] [TARGETFILE]
 *   FORMFILE: one line "<state> <L> | <R>" (rule_check form).  TARGETFILE: one line, the Q form; the run stops at the first
 *   "left event" (no 1 and no variable block left of the head) whose form equals it, and writes
 *   SPEC, the chain RULEs, and  RULE <name> DIRECT / P / Q / proof / END  to OUTFILE.  env NAME=rule name (default PERIOD).
 *   Without a target it prints the form at every left event (env SHOW=k: every k-th).  env STOPAT=k: stop after k events
 *   and write the rule with Q = the reached form.
 */
#define main rc_main
#include "rule_check.c"
#undef main

#define MAXCR 4000
static Rule cr[MAXCR]; static char *crtext[MAXCR]; static int ncr;
static char *out; static size_t outn, outcap;
static void emit(const char *s) { size_t l = strlen(s); if (outn + l + 1 > outcap) { outcap = (outn + l + 1) * 2 + 65536; out = realloc(out, outcap); } memcpy(out + outn, s, l); outn += l; out[outn] = 0; }
#define MAXSEG 600
static char *segP[MAXSEG], *segQ[MAXSEG], *segB[MAXSEG]; static int nseg; static long sinceseg;
static long pend; static long long totsteps, napply, nstepl;
static void flush_steps(void) { char b[64]; while (pend > 0) { long k = pend > 900000000 ? 900000000 : pend; sprintf(b, "STEP %ld\n", k); emit(b); pend -= k; nstepl++; } }

/* outward cells of a side: from the head outward, up to a variable item; returns count; *var = index of var item or -1;
   *bnd = side ends (blank beyond) */
static int outcells(const Side *s, unsigned char *c, int max, int *var, int *bnd) {
    int n = 0; *var = -1; *bnd = 0;
    for (int i = s->n - 1; i >= 0; i--) {
        const It *x = &s->v[i];
        if (isvar(x->e) || x->sid) { *var = i; return n; }
        for (long r = 0; r < x->e.k; r++) for (int j = x->len - 1; j >= 0; j--) { if (n >= max) return n; c[n++] = x->w[j] - '0'; }
    }
    *bnd = s->bnd; return n;
}
static void exstr(Ex e, long add, long div, char *b) {   /* (e + add)/div as text */
    int any = 0; b[0] = 0;
    for (int v = 0; v < NV; v++) if (e.c[v]) { b += sprintf(b, "%s%ld%c", any ? "+" : "", e.c[v] / div, VN[v]); any = 1; }
    long k = (e.k + add) / div;
    if (k || !any) sprintf(b, "%s%ld", any ? "+" : "", k);
}
static void cellstr(char *b, const unsigned char *c, int n, int rev) {   /* tokens of <= 32 cells */
    for (int i = 0; i < n; i++) { if (i % 32 == 0) *b++ = ' '; *b++ = '0' + c[rev ? n - 1 - i : i]; }
    *b = 0;
}
#define CB 300
#define AH 400
#define SCR (CB + AH + 64 * 8 + 16)
#define FCN (1 << 22)
static unsigned long long fcache[FCN]; static long nfc;
static int nofc = -1;
static void fcadd(unsigned long long h) { if (nofc < 0) nofc = getenv("NOFC") != 0; if (nofc || nfc > FCN / 2) return; unsigned long long sl = h & (FCN - 1); while (fcache[sl]) { if (fcache[sl] == h) return; sl = (sl + 1) & (FCN - 1); } fcache[sl] = h; nfc++; }
static long long nattempt; static long skip[2];
static long vdist(const Side *s) {   /* literal cells between the head and the nearest variable item (huge if none) */
    long n = 0;
    for (int i = s->n - 1; i >= 0; i--) { const It *x = &s->v[i]; if (isvar(x->e) || x->sid) return n; n += (long)x->len * x->e.k; if (n > 100000000L) break; }
    return 1L << 40;
} static char tplres[200]; static const char *PFX = "";
static void stripz(Side *s) {   /* drop blank cells at a $ end (identity of strings; rule_check's canonical form does the same) */
    if (!s->bnd) return; int z = 0;
    while (z < s->n && !isvar(s->v[z].e) && !s->v[z].sid) { const It *x = &s->v[z]; int allz = 1; for (int j = 0; j < x->len; j++) if (x->w[j] != '0') allz = 0; if (!allz || !x->e.k) { if (!allz) break; } z++; }
    if (z) { memmove(s->v, s->v + z, sizeof(It) * (s->n - z)); s->n -= z; }
}
/* dir 1: block on R (head cell = first ahead cell), dir 0: block on L (head cell = first behind cell) */
static int try_chain(Cf *c, int dir, int verbose) {
    Side *A = dir ? &c->R : &c->L, *B = dir ? &c->L : &c->R;
    static unsigned char ac[AH + 8], bc[CB + 8]; int avar, abnd, bvar, bbnd;
    int h0 = dir ? 0 : 1;
    int na = outcells(A, ac, AH, &avar, &abnd);
    if (avar < 0 || na >= AH) return 0;
    if (!dir && na == AH) return 0;
    int nb = outcells(B, bc, CB, &bvar, &bbnd);
    const It *X = &A->v[avar]; int p = X->len;
    if (p > 32) return 0;
    unsigned char Xo[33]; for (int i = 0; i < p; i++) Xo[i] = X->w[p - 1 - i] - '0';
    /* ahead lits: right: u = 0..na-1 are ac[0..]; left: u = 1..na.  periodic aligned region [a0, h0+na) */
    int a = na;  /* number of ahead lits */
    int a0 = a; while (a0 - p >= 0) { int ok = 1; for (int i = 0; i < p; i++) if (ac[a0 - p + i] != Xo[i]) ok = 0; if (!ok) break; a0 -= p; }
    if (a0 > 64) return 0;
    /* failure cache: the same local window (state, ahead cells, block word, behind cells) fails again */
    unsigned long long hk = 1469598103934665603ull;
#define HK(x) do { hk ^= (unsigned long long)(x); hk *= 1099511628211ull; } while (0)
    HK(dir); HK(c->st); HK(na); for (int i = 0; i < na; i++) HK(ac[i]); HK(p); for (int i = 0; i < p; i++) HK(Xo[i]); HK(nb); HK(bbnd); HK(bvar >= 0);
    for (int i = 0; i < nb; i++) HK(bc[i]);
    for (int i = 0; i < NV; i++) HK(X->e.c[i]);
    hk |= 1;
    { unsigned long long sl = hk & (FCN - 1); while (fcache[sl]) { if (fcache[sl] == hk) return 0; sl = (sl + 1) & (FCN - 1); } }
    nattempt++;
    /* scratch in outward coordinates u, index u + CB */
    static unsigned char s0[SCR], s1[SCR];
    int ulo_av = -(nb) + h0 - 0;  /* lowest behind u with a known cell: behind cells u = h0-1-k, k < nb */
    int padded = 0;
    if (bbnd) { ulo_av = h0 - CB; padded = 1; }
    if (bvar >= 0 || !bbnd) { ulo_av = h0 - nb; padded = 0; }
    int umax = h0 + a + 6 * p; if (umax + CB >= SCR) { fcadd(hk); return 0; }
    memset(s0, 0, SCR);
    for (int k = 0; k < CB; k++) { int u = h0 - 1 - k; s0[u + CB] = k < nb ? bc[k] : 0; }
    for (int k = 0; k < a; k++) s0[h0 + k + CB] = ac[k];
    for (int u = h0 + a; u < umax; u++) s0[u + CB] = Xo[(u - h0 - a) % p];
    memcpy(s1, s0, SCR);
    int u = 0, st = c->st, lo = 0, hi = 0; long s = 0, lim = 4000 + 400L * p; int sgn = dir ? 1 : -1;
    int done[5] = {0};
    for (;;) {
        if (u < ulo_av || u >= umax) { fcadd(hk); return 0; }
        int x = s1[u + CB];
        if (HL[st][x]) { fcadd(hk); return 0; }
        s1[u + CB] = W[st][x]; u += MV[st][x] * sgn; st = NX[st][x]; s++;
        if (u < lo) lo = u; if (u > hi) hi = u;
        if (s > lim) { fcadd(hk); return 0; }
        if (st != c->st || u <= 0 || (u % p) != 0 || u / p > 4 || done[u / p]) continue;
        int j = u / p, P = u; done[j] = 1;
        if (P > 32) continue;
        /* lookahead: visited u < h0 + ab + P needed; ab = start of absorbed copies, aligned: (a - ab) % p == 0, ab >= a0 */
        int need = hi - P + 1 - h0; if (need < 0) need = 0;   /* ab >= need */
        int ab = a; while (ab - p >= a0 && ab - p >= need) ab -= p;
        if (ab < need) continue;
        /* divisibility: block exponent coefficients and absorbed copies by j */
        Ex E = X->e; int okd = 1; for (int v = 0; v < NV; v++) if (E.c[v] % j) okd = 0;
        if (!okd) continue;
        while (((a - ab) / p) % j && ab + p <= a) ab += p;
        if (((a - ab) / p) % j) continue;
        /* shift invariance: after[u + P] == before[u] for u in [lo, h0 + ab + 2p), and behind padding check */
        int ok = 1;
        for (int y = lo; y < h0 + ab + 2 * p && ok; y++) if (y + P + CB < SCR && s1[y + P + CB] != s0[y + CB]) ok = 0;
        if (!ok) continue;
        int clo = -lo + h0;   /* number of behind cells used: u in [lo, h0) */
        int usepad = padded && clo > nb;
        if (!padded && clo > nb) continue;
        /* build the rule text */
        char Stxt[1200], Ltxt[1200], Otxt[64], Xt[40], buf[4000];
        unsigned char tmp[CB + AH + 64];
        int ns = 0; for (int y = lo; y < h0; y++) tmp[ns++] = s0[y + CB];          /* behind cells, u increasing */
        int nl = 0; unsigned char lt[AH + 8]; for (int y = h0; y < h0 + ab; y++) lt[nl++] = s0[y + CB];
        unsigned char ow[64]; for (int y = 0; y < P; y++) ow[y] = s1[lo + y + CB];   /* o, u increasing */
        if (dir) {
            cellstr(Stxt, tmp, ns, 0);             /* L tokens left to right = u increasing */
            cellstr(Ltxt, lt, nl, 0);              /* R head-first = u increasing */
            for (int i = 0; i < p; i++) Xt[i] = '0' + Xo[i]; Xt[p] = 0;
            for (int i = 0; i < P; i++) Otxt[i] = '0' + ow[i]; Otxt[P] = 0;
            snprintf(buf, sizeof buf, "P %c%s%s |%s %s^%dn\nQ %c%s %s^n%s |%s\n", 'A' + c->st, usepad ? " $" : "", Stxt, Ltxt, Xt, j,
                     'A' + c->st, usepad ? " $" : "", Otxt, Stxt, Ltxt);
        } else {
            cellstr(Stxt, tmp, ns, 1);             /* R head-first = u decreasing */
            cellstr(Ltxt, lt, nl, 1);              /* L left to right = u decreasing */
            for (int i = 0; i < p; i++) Xt[i] = '0' + Xo[p - 1 - i]; Xt[p] = 0;
            for (int i = 0; i < P; i++) Otxt[i] = '0' + ow[P - 1 - i]; Otxt[P] = 0;
            snprintf(buf, sizeof buf, "P %c %s^%dn%s |%s%s\nQ %c%s |%s %s^n%s\n", 'A' + c->st, Xt, j, Ltxt, Stxt, usepad ? " $" : "",
                     'A' + c->st, Ltxt, Stxt, Otxt, usepad ? " $" : "");
        }
        char full[4200]; snprintf(full, sizeof full, "%s#%ld", buf, s);
        int id = -1; for (int i = 0; i < ncr; i++) if (!strcmp(crtext[i], full)) { id = i; break; }
        if (id < 0) {
            if (ncr == MAXCR) { fprintf(stderr, "too many chain rules\n"); exit(1); }
            Rule *r = &cr[ncr]; memset(r, 0, sizeof *r); sprintf(r->name, "%sC%d", PFX, ncr); r->ind = 1; r->indv = 0;
            char pb[4000], *nlp; strcpy(pb, buf + 2); nlp = strchr(pb, '\n'); *nlp = 0;
            if (!pform(pb, &r->P)) { fprintf(stderr, "pform P: %s\n%s", why, buf); exit(1); }
            strcpy(pb, strchr(buf, '\n') + 3); nlp = strchr(pb, '\n'); *nlp = 0;
            if (!pform(pb, &r->Q)) { fprintf(stderr, "pform Q: %s\n%s", why, buf); exit(1); }
            /* check INDSTEP here with rule_check's functions */
            Ex S1[NV]; ident(S1); S1[0].k = 1; Cf d; subst(&r->P, S1, &d);
            if (!step(&d, s)) { if (verbose) fprintf(stderr, "chain step fails: %s\n%s", why, buf); continue; }
            Ex Id[NV]; ident(Id);
            if (!apply(&d, r, Id)) { if (verbose) fprintf(stderr, "chain self-apply fails: %s\n%s", why, buf); continue; }
            Cf q1; subst(&r->Q, S1, &q1);
            if (!formeq(&d, &q1)) { if (verbose) fprintf(stderr, "chain end differs\n%s", buf); continue; }
            crtext[ncr] = strdup(full); id = ncr++; if (nrules < 512) rules[nrules++] = *r;
        }
        /* apply with n := (E + absorbed)/j */
        char ex[200]; exstr(E, (a - ab) / p, j, ex);
        Ex Sn[NV]; ident(Sn); char tk[220]; sprintf(tk, "n:=%s", ex); char *tkp = tk;
        if (!psubst(&tkp, 1, Sn)) { fprintf(stderr, "subst %s\n", tk); exit(1); }
        Cf save = *c; Side sl = {0}, sr = {0};
        for (int i = 0; i < c->L.n; i++) push(&sl, c->L.v[i]); sl.bnd = c->L.bnd;
        for (int i = 0; i < c->R.n; i++) push(&sr, c->R.v[i]); sr.bnd = c->R.bnd;
        save.L = sl; save.R = sr;
        if (!apply(c, &cr[id], Sn)) { if (verbose) fprintf(stderr, "apply fails: %s (%s)\n%s", why, tk, buf); sfree(&c->L); sfree(&c->R); *c = save; continue; }
        sfree(&sl); sfree(&sr);
        if (getenv("STRIP")) { stripz(&c->L); stripz(&c->R); }
        flush_steps();
        char line[300]; sprintf(line, "APPLY %sC%d %s\n", PFX, id, tk); emit(line); napply++;
        return 1;
    }
}
static int sidehas1(const Side *s) {
    for (int i = s->n - 1; i >= 0; i--) { const It *x = &s->v[i]; if (isvar(x->e) || x->sid) return 1; for (int j = 0; j < x->len; j++) if (x->w[j] == '1' && x->e.k) return 1; }
    return 0;
}
static void printform(FILE *f, Cf *c) {
    canon(&c->L); canon(&c->R);
    FILE *o = stdout; stdout = f;
    printf("%c %s", 'A' + c->st, c->L.bnd ? "$ " : ""); pside(&c->L, 0); printf("| "); pside(&c->R, 1); printf("%s\n", c->R.bnd ? "$" : "");
    fflush(stdout); stdout = o;
}
static void sumside(FILE *f, const Side *s, int rev) {   /* compact: literal stretches as #k, variable items as word^e */
    int k = 0;
    for (int jj = 0; jj < s->n; jj++) { int i = rev ? s->n - 1 - jj : jj; const It *x = &s->v[i];
        if (!isvar(x->e)) { k += x->len * x->e.k; continue; }
        if (k) { fprintf(f, " #%d", k); if (getenv("LITS")) { /* print the literal stretch, at most 300 cells at each end */
            int st0 = jj - 1, cnt = 0; char bb[700]; int bl = 0; (void)st0;
            for (int q = jj - 1; q >= 0 && cnt < 300; q--) { int ii = rev ? s->n - 1 - q : q; const It *y = &s->v[ii]; if (isvar(y->e)) break; for (long r = 0; r < y->e.k && cnt < 300; r++) for (int a = y->len - 1; a >= 0 && cnt < 300; a--) { bb[bl++] = y->w[rev ? y->len-1-a : a]; cnt++; } }
            bb[bl] = 0; fprintf(f, "[..."); for (int q = bl - 1; q >= 0; q--) fputc(bb[q], f); fprintf(f, "]"); } }
        k = 0; fprintf(f, " ");
        for (int a = 0; a < x->len; a++) fputc(x->w[rev ? x->len - 1 - a : a], f);
        fprintf(f, "^(%ldm+%ldn)", x->e.c[1], x->e.c[0]); }
    if (k) fprintf(f, " #%d", k);
}
static void emitlits(char *b, size_t *n, const char *r, int L) {   /* literal cells as tokens: periodic stretches as w^k, others 32 per token */
    int i = 0, run = 0;
    while (i < L) {
        int bp = 0, bk = 0;
        for (int p = 1; p <= 32 && i + 2 * p <= L; p++) { int k = 1; while (i + (k + 1) * p <= L && !memcmp(r + i, r + i + k * p, p)) k++; if (k >= 2 && k * p > bk * bp) { bp = p; bk = k; } }
        if (bp && bk * bp >= 64) { *n += sprintf(b + *n, " %.*s^%d", bp, r + i, bk); i += bk * bp; run = 0; continue; }
        if (run % 32 == 0) b[(*n)++] = ' '; b[(*n)++] = r[i++]; run++;
    }
}
static char *formtext(Cf *c) {   /* canonical form as a rule_check form line (at most ~1000 tokens: rule_check reads 1024) */
    canon(&c->L); canon(&c->R);
    size_t cap = 64 + 40 * (size_t)(c->L.n + c->R.n) + 4096; char *b = malloc(cap); size_t n = 0;
    char *r = malloc(c->L.n + c->R.n + 8); int rl = 0;
    n += sprintf(b + n, "%c%s", 'A' + c->st, c->L.bnd ? " $" : "");
    for (int sd = 0; sd < 2; sd++) {
        const Side *S = sd ? &c->R : &c->L;
        if (sd) { n += sprintf(b + n, " |"); }
        for (int jj = 0; jj < S->n; jj++) { int i = sd ? S->n - 1 - jj : jj; const It *x = &S->v[i];
            if (!isvar(x->e) && x->len == 1 && x->e.k == 1) { r[rl++] = x->w[0]; continue; }
            if (rl) { emitlits(b, &n, r, rl); rl = 0; }
            b[n++] = ' ';
            for (int a = 0; a < x->len; a++) b[n++] = x->w[sd ? x->len - 1 - a : a];
            if (isvar(x->e) || x->e.k != 1) { char eb[200]; Ex e = x->e; exstr(e, 0, 1, eb); n += sprintf(b + n, "^%s", eb); }
        }
        if (rl) { emitlits(b, &n, r, rl); rl = 0; }
    }
    n += sprintf(b + n, "%s", c->R.bnd ? " $" : ""); b[n] = 0; free(r);
    int nt = 0; for (size_t i = 0; i < n; i++) if (b[i] == ' ') nt++;
    if (nt > 1000) { fprintf(stderr, "formtext: %d tokens (rule_check reads at most 1024)\n", nt); exit(1); }
    return b;
}
static int verify_seg(const char *P, const char *body, const char *Q, Cf *mine) {   /* run the segment exactly as rule_check does */
    char *b = malloc(strlen(body) + 8); strcpy(b, body); strcat(b, "END\n");
    int nl = 0; for (char *q = b; *q; q++) if (*q == '\n') nl++;
    char **ls = malloc(sizeof(char *) * (nl + 1)); int k = 0; char *st = b;
    for (char *q = b; *q; q++) if (*q == '\n') { *q = 0; ls[k++] = st; st = q + 1; }
    char **ol = lines; int onl = nlines, ocur = cur; lines = ls; nlines = k; cur = 0;
    char pb[1 << 16]; strcpy(pb, P); Cf c0; pform(pb, &c0); Ex Id[NV]; ident(Id); Cf c; subst(&c0, Id, &c); int pos; char *stopped;
    int ok = proof(&c, 0, 0, 0, &pos, "END", 0, &stopped);
    if (!ok) fprintf(stderr, "verify: proof fails at line %d: %s\n", cur + 1, why);
    lines = ol; nlines = onl; cur = ocur;
    if (!ok) return 0;
    strcpy(pb, Q); Cf q; pform(pb, &q); Cf q2; subst(&q, Id, &q2);
    if (!formeq(&c, &q2)) { char *t = formtext(&c); fprintf(stderr, "verify: end differs\nRC   %s\nMINE %s\n", t, Q); return 0; }
    (void)mine; free(b); free(ls); return 1;
}
/* the tape of a form for given values of the variables, as a string with the head marked; blanks at $ ends trimmed */
static char *tapestr(const Cf *c, long vm, long vn, long vp) {
    long val[NV] = {vn, vm, vp}; size_t cap = 1 << 16, n = 0; char *b = malloc(cap);
    for (int sd = 0; sd < 2; sd++) {
        const Side *S = sd ? &c->R : &c->L;
        if (sd) { if (n + 4 > cap) { cap *= 2; b = realloc(b, cap); } b[n++] = '['; b[n++] = 'A' + c->st; b[n++] = ']'; }
        int z = 0;   /* skip blank literal items at the $ end (far end = index 0 on both sides) */
        if (S->bnd) while (z < S->n && !isvar(S->v[z].e) && !S->v[z].sid && !memchr(S->v[z].w, '1', S->v[z].len)) z++;
        for (int jj = 0; jj < S->n - z; jj++) { int i = sd ? S->n - 1 - jj : jj + z; const It *x = &S->v[i];
            long e = x->e.k; for (int v = 0; v < NV; v++) e += x->e.c[v] * val[v];
            for (long r = 0; r < e; r++) for (int a = 0; a < x->len; a++) { if (n + 4 > cap) { cap *= 2; b = realloc(b, cap); } b[n++] = x->w[sd ? x->len - 1 - a : a]; }
        }
    }
    b[n] = 0;
    char *h = strchr(b, '['); char *st = b; if (c->L.bnd) while (st < h && *st == '0') st++;
    size_t e2 = n; if (c->R.bnd) while (e2 > (size_t)(h - b) + 4 && b[e2 - 1] == '0') e2--;
    b[e2] = 0; char *r = strdup(st); free(b); return r;
}
static int sametape(const Cf *a, const Cf *b) {
    static const long vals[3][3] = {{3, 4, 0}, {9, 2, 0}, {5, 11, 0}};
    for (int t = 0; t < 3; t++) { char *x = tapestr(a, vals[t][0], vals[t][1], vals[t][2]), *y = tapestr(b, vals[t][0], vals[t][1], vals[t][2]);
        int eq = !strcmp(x, y); free(x); free(y); if (!eq) return 0; }
    return 1;
}
static char *readline1(const char *fn);
/* templates (env TEMPL="A=file,B=file,..."): forms T(m, n) of the phase types; detect tape == T(a*n + b, y) */
typedef struct { char name[8]; Cf T; char *s0, *uw, *vw; int iu, iv, lu, lv; } Tpl;
static Tpl tpl[8]; static int ntpl;
static char *tsub(const Cf *T, long x, long y) { Ex S[NV]; ident(S); S[1] = (Ex){{0}, x}; S[0] = (Ex){{0}, y}; Cf g; subst(T, S, &g); char *r = tapestr(&g, 0, 0, 0); sfree(&g.L); sfree(&g.R); return r; }
static void tpl_init(void) {
    char *e = getenv("TEMPL"); if (!e) return; char *d = strdup(e);
    char *sv; for (char *q = strtok_r(d, ",", &sv); q; q = strtok_r(0, ",", &sv)) { char *eq = strchr(q, '='); *eq = 0; Tpl *t = &tpl[ntpl++]; strcpy(t->name, q);
        char *txt = readline1(eq + 1); txt[strcspn(txt, "\n")] = 0; if (!pform(txt, &t->T)) { fprintf(stderr, "TEMPL %s: %s\n", q, why); exit(2); }
        t->s0 = tsub(&t->T, 0, 0); char *s10 = tsub(&t->T, 1, 0), *s01 = tsub(&t->T, 0, 1);
        int i = 0; while (t->s0[i] && t->s0[i] == s10[i]) i++; t->iu = i; t->lu = strlen(s10) - strlen(t->s0);
        i = 0; while (t->s0[i] && t->s0[i] == s01[i]) i++; t->iv = i; t->lv = strlen(s01) - strlen(t->s0);
        t->uw = strndup(s10 + t->iu, t->lu); t->vw = strndup(s01 + t->iv, t->lv);
        /* the inserted block may sit anywhere inside a run of copies; check by rebuilding */
        if (t->iu > t->iv) { fprintf(stderr, "TEMPL %s: U after V\n", q); exit(2); }
        fprintf(stderr, "template %s: |s0| %zu iu %d iv %d U %s V %s\n", t->name, strlen(t->s0), t->iu, t->iv, t->uw, t->vw); }
}
static int tpl_match(Cf *c, char *res) {   /* c has variable n only (one variable item expected) */
    int nv = 0; for (int sd = 0; sd < 2; sd++) { Side *S = sd ? &c->R : &c->L; for (int i = 0; i < S->n; i++) if (isvar(S->v[i].e)) { nv++; if (S->v[i].e.c[1] || S->v[i].e.c[2]) return 0; } }
    if (nv != 1) return 0;
    long v1 = 3, v2 = 7;
    char *r1 = tapestr(c, 0, v1, 0), *r2 = tapestr(c, 0, v2, 0); int found = 0;
    for (int k = 0; k < ntpl && !found; k++) { Tpl *t = &tpl[k];
        long xs[2]; long y = -1; int ok = 1;
        for (int w = 0; w < 2 && ok; w++) { char *r = w ? r2 : r1;
            if (getenv("LPDBG") && w == 0 && k == 0) { const char *u = strstr(r, "1000101010"); printf("LP %ld %.*s\n", (long)0, u ? (int)(u - r) + 0 : 60, r); }
            if (getenv("TPLDBG") && w == 0) { static int best[8]; int i0 = 0; while (r[i0] && r[i0] == t->s0[i0]) i0++; if (i0 > best[k]) { best[k] = i0; fprintf(stderr, "BEST %s %d of iu %d |r| %zu\n", t->name, i0, t->iu, strlen(r)); } static long cnt; if (0 && cnt++ % 4000 == 0) { int i = 0; while (r[i] && r[i] == t->s0[i]) i++; fprintf(stderr, "TPLDBG %s prefix %d of iu %d; |r| %zu |s0| %zu\n", t->name, i, t->iu, strlen(r), strlen(t->s0)); if (i < t->iu) fprintf(stderr, "  r  %.120s\n  s0 %.120s\n", r + (i > 40 ? i - 40 : 0), t->s0 + (i > 40 ? i - 40 : 0)); } }
            if (strncmp(r, t->s0, t->iu)) { ok = 0; break; }
            long x = 0; const char *p = r + t->iu; while (!strncmp(p, t->uw, t->lu)) { p += t->lu; x++; }
            /* rest must be s0[iu:iv] vw^y s0[iv:] ; try x, x-1, x-2 */
            int got = 0;
            for (long xx = x; xx >= 0 && xx >= x - 3 && !got; xx--) { const char *q = r + t->iu + xx * t->lu;
                if (strncmp(q, t->s0 + t->iu, t->iv - t->iu)) continue; q += t->iv - t->iu;
                long yy = 0; const char *q2 = q; while (!strncmp(q2, t->vw, t->lv)) { q2 += t->lv; yy++; }
                for (long y2 = yy; y2 >= 0 && y2 >= yy - 3; y2--) { if (!strcmp(q + y2 * t->lv, t->s0 + t->iv)) { if (w == 0) y = y2; else if (y2 != y) continue; xs[w] = xx; got = 1; break; } }
            }
            if (getenv("TPLDBG")) { long x0 = x; const char *q = r + t->iu + x0 * t->lu; int i = 0; while (q[i] && q[i] == t->s0[t->iu + i]) i++;
                fprintf(stderr, "DBG %s w%d x %ld got %d; after U: common %d of mid %d\n   r  %.150s\n   s0 %.150s\n", t->name, w, x, got, i, t->iv - t->iu, q + (i > 60 ? i - 60 : 0), t->s0 + t->iu + (i > 60 ? i - 60 : 0)); }
            if (!got) ok = 0;
        }
        if (!ok) continue;
        long a = (xs[1] - xs[0]) / (v2 - v1), b = xs[0] - a * v1;
        if (a * (v2 - v1) != xs[1] - xs[0] || a < 0 || b < 0) continue;
        Ex S[NV]; ident(S); S[1] = (Ex){{a, 0, 0}, b}; S[0] = (Ex){{0}, y}; Cf g; subst(&t->T, S, &g);
        if (sametape(c, &g)) { sprintf(res, "%s m:=%ldn+%ld n:=%ld", t->name, a, b, y); found = 1; }
    }
    free(r1); free(r2); return found;
}
static char *readline1(const char *fn) { FILE *f = fopen(fn, "r"); if (!f) { perror(fn); exit(2); } static char b[1 << 20]; char *r = malloc(1 << 20); if (!fgets(b, sizeof b, f)) exit(2); fclose(f); strcpy(r, b); return r; }
int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage\n"); return 2; }
    if (!strcmp(argv[1], "--tplinfo")) {   /* env TEMPL: print name s0 iu iv uw vw per template */
        tpl_init(); for (int k = 0; k < ntpl; k++) printf("%s %s %d %d %s %s\n", tpl[k].name, tpl[k].s0, tpl[k].iu, tpl[k].iv, tpl[k].uw, tpl[k].vw); return 0; }
    if (!strcmp(argv[1], "--subst")) {   /* --subst FORMFILE "v:=expr ..." : print the canonical form of the substituted form */
        char *t = readline1(argv[2]); t[strcspn(t, "\n")] = 0; Cf f; if (!pform(t, &f)) { fprintf(stderr, "%s\n", why); return 2; }
        char *tk[8]; int nt = 0; char *sb = strdup(argv[3]); for (char *q = strtok(sb, " "); q && nt < 8; q = strtok(0, " ")) tk[nt++] = q;
        Ex S[NV]; if (!psubst(tk, nt, S)) { fprintf(stderr, "%s\n", why); return 2; }
        Cf g; subst(&f, S, &g); printf("%s\n", formtext(&g)); return 0; }
    const char *spec = argv[1];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) {
        const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; }
    }
    long maxev = argc > 4 ? atol(argv[4]) : 100000;
    char *ptxt = readline1(argv[2]); char ptxt0[1 << 16]; strncpy(ptxt0, ptxt, sizeof ptxt0 - 1); ptxt0[strcspn(ptxt0, "\n")] = 0;
    Cf c; char tmpb[1 << 16]; strcpy(tmpb, ptxt0); if (!pform(tmpb, &c)) { fprintf(stderr, "P: %s\n", why); return 2; }
    Cf Pf; strcpy(tmpb, ptxt0); pform(tmpb, &Pf);
    Cf Tg; int havet = 0; char ttxt0[1 << 16] = "";
    if (argc > 5) { char *t = readline1(argv[5]); strncpy(ttxt0, t, sizeof ttxt0 - 1); ttxt0[strcspn(ttxt0, "\n")] = 0; strcpy(tmpb, ttxt0); if (!pform(tmpb, &Tg)) { fprintf(stderr, "T: %s\n", why); return 2; } havet = 1; }
    long show = getenv("SHOW") ? atol(getenv("SHOW")) : 1; long stopat = getenv("STOPAT") ? atol(getenv("STOPAT")) : -1;
    int verbose = getenv("VERB") ? 1 : 0; if (getenv("PREFIX")) PFX = getenv("PREFIX"); long SEG = getenv("SEG") ? atol(getenv("SEG")) : 150;
    long ev = 0; int wasl = 1; int ok = 0; tpl_init();
    canon(&c.L); canon(&c.R);
    for (long long it = 0;; it++) {
        int atl = !sidehas1(&c.L);
        if ((atl || getenv("ANYT")) && havet && c.st == Tg.st && (!getenv("EVMIN") || ev >= atol(getenv("EVMIN")))) { if (sametape(&c, &Tg)) { ok = 1; break; } }
        if (atl && ntpl && c.st == tpl[0].T.st) { char res[200]; if (tpl_match(&c, res)) { printf("TEMPLATE %s ev %ld\n", res, ev); fflush(stdout); ok = 3; strcpy(tplres, res); break; } }
        if (atl && !wasl) {
            ev++;
            if (!havet && show > 0 && ev % show == 0) { printf("EV %ld steps %lld applies %lld rules %d: %c", ev, totsteps, napply, ncr, 'A'+c.st); sumside(stdout, &c.L, 0); printf(" |"); sumside(stdout, &c.R, 1); printf("\n"); }
            if (getenv("DUMPEV") && ev % atol(getenv("DUMPEV")) == 0) { char fn[256]; sprintf(fn, "%s.ev%ld", getenv("DUMPPFX") ? getenv("DUMPPFX") : "dump", ev); FILE *df = fopen(fn, "w"); Cf cp = c; Side l = {0}, r = {0}; for (int i = 0; i < c.L.n; i++) push(&l, c.L.v[i]); l.bnd = c.L.bnd; for (int i = 0; i < c.R.n; i++) push(&r, c.R.v[i]); r.bnd = c.R.bnd; cp.L = l; cp.R = r; printform(df, &cp); fclose(df); sfree(&cp.L); sfree(&cp.R); }
            if (stopat > 0 && ev == stopat) { ok = 2; break; }
            if (ev >= maxev) break;
        }
        wasl = atl;
        if (getenv("MAXIT") && it >= atoll(getenv("MAXIT"))) { if (getenv("DUMP")) { FILE *df = fopen(getenv("DUMP"), "w"); printform(df, &c); fclose(df); } break; }
        if (getenv("PROGR") && it % atoll(getenv("PROGR")) == 0) { fprintf(stderr, "it %lld ev %ld steps %lld applies %lld rules %d attempts %lld: %c", it, ev, totsteps, napply, ncr, nattempt, 'A'+c.st); sumside(stderr, &c.L, 0); fprintf(stderr, " |"); sumside(stderr, &c.R, 1); fprintf(stderr, "\n"); }
        /* chain attempts */
        int done = 0;
        { /* a side is scanned again only when the head may have come within AH cells of a variable item */
          if (--skip[1] <= 0) { long d = vdist(&c.R); if (d < AH) { if (try_chain(&c, 1, verbose)) done = 1; skip[1] = 0; } else skip[1] = d - AH + 1; }
          if (!done && --skip[0] <= 0) { long d = vdist(&c.L); if (d < AH) { if (try_chain(&c, 0, verbose)) done = 1; skip[0] = 0; } else skip[0] = d - AH + 1; }
          if (done) skip[0] = skip[1] = 0; }
        if (done) { sinceseg++;
            int idem = 0;
            if (sinceseg >= SEG) {   /* close a segment only where the canonical text reads back the same (canon is not idempotent at $ ends) */
                Cf cp = c; Side l = {0}, r = {0}; for (int i = 0; i < c.L.n; i++) push(&l, c.L.v[i]); l.bnd = c.L.bnd; for (int i = 0; i < c.R.n; i++) push(&r, c.R.v[i]); r.bnd = c.R.bnd;
                cp.L = l; cp.R = r; char *t1 = formtext(&cp); char *tb = strdup(t1); Cf f2; if (pform(tb, &f2)) { Ex Id[NV]; ident(Id); Cf g; subst(&f2, Id, &g); char *t2 = formtext(&g); idem = !strcmp(t1, t2);
                    if (!idem && getenv("IDEMDBG")) { static int shown; if (shown++ < 2) { int i = 0; while (t1[i] == t2[i]) i++; int a0 = i > 150 ? i - 150 : 0; fprintf(stderr, "NONIDEM at %d\nT1 %.400s\nT2 %.400s\n", i, t1 + a0, t2 + a0); } }
                    free(t2); }
                free(t1); free(tb); sfree(&cp.L); sfree(&cp.R); }
            if (sinceseg >= SEG && idem) { flush_steps(); if (nseg == MAXSEG - 1) { fprintf(stderr, "too many segments\n"); return 1; }
                segP[nseg] = nseg ? segQ[nseg - 1] : strdup(ptxt0); segQ[nseg] = formtext(&c); segB[nseg] = out ? strdup(out) : strdup("");
                if (getenv("VERIFY") && !verify_seg(segP[nseg], segB[nseg], segQ[nseg], &c)) { fprintf(stderr, "segment %d fails\n", nseg); return 1; }
                nseg++;
                outn = 0; if (out) out[0] = 0; sinceseg = 0; }
            continue; }
        /* one concrete step */
        if (!step(&c, 1)) { flush_steps(); fprintf(stderr, "STUCK after %lld steps, %ld events: %s\n", totsteps, ev, why); printform(stderr, &c); ok = 0; break; }
        pend++; totsteps++;
    }
    flush_steps();
    fprintf(stderr, "events %ld steps %lld applies %lld chain rules %d attempts %lld ok %d\n", ev, totsteps, napply, ncr, nattempt, ok);
    if (!ok) { printform(stderr, &c); return 1; }
    FILE *o = fopen(argv[3], "w");
    fprintf(o, "# written by agAJ_gen (agent AJ, 2026-12-19); checked by rule_check\nSPEC %s\n", spec);
    for (int i = 0; i < ncr; i++) { char *t = strdup(crtext[i]); char *h = strrchr(t, '#'); long s = atol(h + 1); *h = 0;
        fprintf(o, "RULE %sC%d INDUCTION n\n%sBASE\nINDSTEP\nSTEP %ld\nAPPLY %sC%d\nEND\n", PFX, i, t, s, PFX, i); free(t); }
    const char *nm = getenv("NAME") ? getenv("NAME") : "PERIOD";
    segP[nseg] = nseg ? segQ[nseg - 1] : strdup(ptxt0); segQ[nseg] = formtext(&c); segB[nseg] = out ? strdup(out) : strdup(""); nseg++;
    if (getenv("FORMS")) {   /* a chain of FORMs ending in the template form G_<type><parity>_0 */
        if (ok != 3) { fprintf(stderr, "FORMS needs a template match\n"); return 1; }
        char ty[8]; long a, b, y; if (sscanf(tplres, "%7s m:=%ldn+%ld n:=%ld", ty, &a, &b, &y) != 4) { fprintf(stderr, "bad tplres\n"); return 1; }
        fprintf(o, "# TEMPLATE %s\n", tplres);
        for (int i = 0; i < nseg; i++) {
            fprintf(o, "FORM %s", nm); if (i) fprintf(o, "_I%d", i); fprintf(o, "\nF %s\nGO\n%s", segP[i], segB[i]);
            if (i + 1 < nseg) fprintf(o, "TO %s_I%d\n", nm, i + 1);
            else { long ob = getenv("OFFB") ? atol(getenv("OFFB")) : 0; if (y < 2 * ob) { fprintf(stderr, "y %ld below 2*OFFB\n", y); return 1; }
                fprintf(o, "TO G_%s%ld_0 m:=%ldn+%ld n:=%ld\n", ty, y % 2, a, b, (y - 2 * ob) / 2); }
        }
        fclose(o); fprintf(stderr, "forms %d\n", nseg); return 0;
    }
    for (int i = 0; i < nseg; i++) fprintf(o, "RULE %s_S%d DIRECT\nP %s\nQ %s\n%sEND\n", nm, i, segP[i], segQ[i], segB[i]);
    if (ok == 3) fprintf(o, "# TEMPLATE %s\n", tplres);
    char *qfinal = ok == 1 ? ttxt0 : segQ[nseg - 1];
    if (ok == 3 && getenv("TQ")) {   /* Q = the matched template, written by substitution (rule_check checks the proof ends there) */
        char ty[8]; long a, b, y; if (sscanf(tplres, "%7s m:=%ldn+%ld n:=%ld", ty, &a, &b, &y) != 4) { fprintf(stderr, "bad tplres\n"); return 1; }
        for (int k = 0; k < ntpl; k++) if (!strcmp(tpl[k].name, ty)) { Ex S[NV]; ident(S); S[1] = (Ex){{a, 0, 0}, b}; S[0] = (Ex){{0}, y}; Cf g; subst(&tpl[k].T, S, &g); qfinal = formtext(&g); }
    }
    fprintf(o, "RULE %s DIRECT\nP %s\nQ %s\n", nm, ptxt0, qfinal);
    for (int i = 0; i < nseg; i++) fprintf(o, "APPLY %s_S%d\n", nm, i);
    fprintf(o, "END\n"); fclose(o);
    fprintf(stderr, "segments %d\n", nseg);
    return 0;
}
