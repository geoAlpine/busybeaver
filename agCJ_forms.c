/* agCJ_forms.c (agent CJ, 2026-12-20): generator of a closed set of FORMS with set blocks for rule_check.
 * Nothing here is trusted: the output is a certificate for rule_check.c, which re-checks every step.
 *
 *   ./_build/agCJ_forms SPEC CONFIG OUT.rule
 *
 * CONFIG (text, one directive per line):
 *   SET w1|w2|...          a word set (tape order); up to 8 sets, words up to 16 cells
 *   START <form line>      the first form, e.g.  START C $ | 0 0 (10|1111)^n 11 $   (blocks must use declared sets)
 *   INIT <t> <v=val ...>   INIT line copied to the output (the start form is the INIT form)
 *   MARGIN <k>             cells next to the head that are never folded into a block (default 6)
 *   NEWBLK <k>             a run of >= k words of one set (not next to a block) becomes a new block (0 = never; default 0)
 *   MAXFORMS <k>           stop after k forms (default 8000)
 *
 * Forms: state, L (far end first) and R (head first); both sides are $ (blank beyond).  Items are cells or set
 * blocks (W)^e where e = (sum of a set of variables) + a constant.  Every variable occurs in one block only.
 * Exploration of a form F:
 *   - if the next step cannot be made because the head would read inside a block (R's first item is a block, or
 *     the move is left and L's last item is a block): if the block's constant part is >= 1, SPLITW that block;
 *     otherwise SPLITVAR one of its variables (children: v := 0, v := v+1).
 *   - else GO: run steps (each one concrete) until the head is blocked; then FOLD: concrete words of a set that
 *     sit next to a block of that set (outside the head margin) are absorbed into it; the result, with one fresh
 *     variable per block, is the target form (TO ... with v := source exponent + number of absorbed words).
 * The output lists every form with its justification, then INIT.  rule_check decides whether it is a proof.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXI 2048
#define NSETS 8
#define NV 3
static const char VN[NV] = {'n', 'm', 'p'};
static int W[6][2], MV[6][2], NX[6][2], HL[6][2];
static int nsets; static int sside[NSETS], snb[NSETS]; static int swn[NSETS]; static char sw[NSETS][8][17]; static int swl[NSETS][8];
static int MARGIN = 6, NEWBLK = 0, MAXFORMS = 8000;

typedef struct { char k, c, s, a; unsigned char mask; } It;   /* k=0: cell c; k=1: block of set s, exponent = vars(mask) + a */
typedef struct { int st, nL, nR; It *L, *R; } Cf;            /* L far..near, R near..far (head reads R[0]) */

static Cf cnew(void) { Cf c; c.st = 0; c.nL = c.nR = 0; c.L = malloc(sizeof(It) * MAXI); c.R = malloc(sizeof(It) * MAXI); return c; }
static void ccopy(Cf *d, const Cf *s) { d->st = s->st; d->nL = s->nL; d->nR = s->nR; memcpy(d->L, s->L, sizeof(It) * s->nL); memcpy(d->R, s->R, sizeof(It) * s->nR); }
static It cell(int b) { It x = {0, (char)b, 0, 0, 0}; return x; }

/* normalise: merge adjacent blocks of the same set; drop blocks with empty exponent; drop blank cells at the far ends */
static void normside(It *v, int *n, int farfirst) {
    It t[MAXI]; int m = 0;
    for (int i = 0; i < *n; i++) {
        It x = v[i];
        if (x.k == 1 && !x.mask && !x.a) continue;
        if (x.k == 1 && m && t[m - 1].k == 1 && t[m - 1].s == x.s) { t[m - 1].mask |= x.mask; t[m - 1].a += x.a; continue; }
        t[m++] = x;
    }
    /* far end zeros */
    if (farfirst) { int z = 0; while (z < m && t[z].k == 0 && t[z].c == 0) z++; memmove(t, t + z, sizeof(It) * (m - z)); m -= z; }
    else { while (m && t[m - 1].k == 0 && t[m - 1].c == 0) m--; }
    memcpy(v, t, sizeof(It) * m); *n = m;
}
static void norm(Cf *c) { normside(c->L, &c->nL, 1); normside(c->R, &c->nR, 0); }

/* rename variables in order of first appearance (L far..near, then R near..far); returns number of vars, map old->new */
static int renum(Cf *c, int map[8]) {
    for (int i = 0; i < 8; i++) map[i] = -1;
    int nv = 0;
    for (int side = 0; side < 2; side++) {
        It *v = side ? c->R : c->L; int n = side ? c->nR : c->nL;
        for (int i = 0; i < n; i++) if (v[i].k == 1) for (int b = 0; b < 8; b++) if (v[i].mask >> b & 1) { if (map[b] < 0) map[b] = nv++; }
    }
    for (int side = 0; side < 2; side++) {
        It *v = side ? c->R : c->L; int n = side ? c->nR : c->nL;
        for (int i = 0; i < n; i++) if (v[i].k == 1) { unsigned char m2 = 0; for (int b = 0; b < 8; b++) if (v[i].mask >> b & 1) m2 |= 1 << map[b]; v[i].mask = m2; }
    }
    return nv;
}

static void pexp(char *o, unsigned char mask, int a) {
    int any = 0; o[0] = 0;
    for (int b = 0; b < 8; b++) if (mask >> b & 1) { sprintf(o + strlen(o), "%s%c", any ? "+" : "", b < NV ? VN[b] : '?'); any = 1; }
    if (a || !any) sprintf(o + strlen(o), "%s%d", any ? "+" : "", a);
}
static void pblock(char *o, const It *x) {
    char e[64]; strcat(o, "(");
    for (int k = 0; k < swn[(int)x->s]; k++) { if (k) strcat(o, "|"); strcat(o, sw[(int)x->s][k]); }
    pexp(e, x->mask, x->a); strcat(o, ")^"); strcat(o, e);
}
/* text of a form: "<st> $ <L> | <R> $" with cells grouped */
static void ftext(const Cf *c, char *o) {
    o[0] = 0; sprintf(o, "%c $", 'A' + c->st);
    int incell = 0;
    for (int i = 0; i < c->nL; i++) {
        if (c->L[i].k == 0) { if (!incell) strcat(o, " "); incell = 1; char s[2] = {(char)('0' + c->L[i].c), 0}; strcat(o, s); }
        else { incell = 0; strcat(o, " "); pblock(o, &c->L[i]); }
    }
    strcat(o, " |"); incell = 0;
    for (int i = 0; i < c->nR; i++) {
        if (c->R[i].k == 0) { if (!incell) strcat(o, " "); incell = 1; char s[2] = {(char)('0' + c->R[i].c), 0}; strcat(o, s); }
        else { incell = 0; strcat(o, " "); pblock(o, &c->R[i]); }
    }
    strcat(o, " $");
}

/* ---- form table ---- */
typedef struct { char *text; Cf c; int nv; } Form;
static Form *forms; static int nf; static int *parent; static int curparent = -1;
static int findform(const char *t) { for (int i = 0; i < nf; i++) if (!strcmp(forms[i].text, t)) return i; return -1; }
static int addform(Cf *c) {   /* c normalised and renumbered */
    static char buf[1 << 16]; ftext(c, buf);
    int i = findform(buf); if (i >= 0) return i;
    if (nf >= MAXFORMS) { fprintf(stderr, "too many forms\n"); return -1; }
    forms[nf].text = strdup(buf); forms[nf].c = cnew(); ccopy(&forms[nf].c, c);
    int nv = 0; unsigned char all = 0;
    for (int s = 0; s < 2; s++) { It *v = s ? c->R : c->L; int n = s ? c->nR : c->nL; for (int k = 0; k < n; k++) if (v[k].k == 1) all |= v[k].mask; }
    for (int b = 0; b < 8; b++) if (all >> b & 1) nv++;
    forms[nf].nv = nv; parent[nf] = curparent;
    return nf++;
}

/* ---- parsing a form line (START) ---- */
static int findset(const char *body) {   /* "w|w|..." */
    char tmp[256]; strcpy(tmp, body);
    for (int s = 0; s < nsets; s++) {
        char t2[256] = ""; for (int k = 0; k < swn[s]; k++) { if (k) strcat(t2, "|"); strcat(t2, sw[s][k]); }
        if (!strcmp(t2, tmp)) return s;
    }
    return -1;
}
static int parseform(char *s, Cf *c) {
    char *tok[1024]; int nt = 0; for (char *p = strtok(s, " \t\r\n"); p; p = strtok(0, " \t\r\n")) tok[nt++] = p;
    c->st = tok[0][0] - 'A'; c->nL = c->nR = 0; int side = 0;
    for (int i = 1; i < nt; i++) {
        if (!strcmp(tok[i], "$")) continue;
        if (!strcmp(tok[i], "|")) { side = 1; continue; }
        It *v = side ? c->R : c->L; int *n = side ? &c->nR : &c->nL;
        if (tok[i][0] == '(') {
            char *cl = strchr(tok[i], ')'); *cl = 0; int sid = findset(tok[i] + 1); if (sid < 0) { fprintf(stderr, "unknown set %s\n", tok[i]); return 0; }
            char *e = cl + 2; It x = {1, 0, (char)sid, 0, 0};
            for (char *q = e; *q; q++) { if (*q == 'n') x.mask |= 1; else if (*q == 'm') x.mask |= 2; else if (*q == 'p') x.mask |= 4; else if (*q >= '0' && *q <= '9') x.a = x.a * 10 + (*q - '0'); }
            v[(*n)++] = x;
        } else for (char *q = tok[i]; *q; q++) v[(*n)++] = cell(*q - '0');
    }
    return 1;
}

/* ---- exploration ---- */
typedef struct { int kind; int a, b; int ch[8]; int nch; long steps; char subst[256]; int target; char side; int bidx; int var; } Just;
static Just *just;
static int queue[1 << 20], qh, qt; static char *queued;
static void enq(int i) { if (!queued[i]) { queued[i] = 1; queue[qt++] = i; } }

/* blocked? returns 0 if a step can be made; 1 = R[0] is a block; 2 = left move needs L's last which is a block */
static int blocked(const Cf *c) {
    int b;
    if (c->nR == 0) b = 0; else { if (c->R[0].k == 1) return 1; b = c->R[0].c; }
    if (HL[c->st][b]) return 3;
    if (MV[c->st][b] < 0 && c->nL > 0 && c->L[c->nL - 1].k == 1) return 2;
    return 0;
}
static int dostep(Cf *c) {
    int b = c->nR ? c->R[0].c : 0;
    int w = W[c->st][b];
    if (MV[c->st][b] > 0) {
        if (c->nR) { memmove(c->R, c->R + 1, sizeof(It) * (c->nR - 1)); c->nR--; }
        if (c->nL >= MAXI - 2) return 0;
        c->L[c->nL++] = cell(w);
    } else {
        if (c->nR) c->R[0] = cell(w); else { c->R[0] = cell(w); c->nR = 1; }
        It z = c->nL ? c->L[--c->nL] : cell(0);
        if (c->nR >= MAXI - 2) return 0;
        memmove(c->R + 1, c->R, sizeof(It) * c->nR); c->R[0] = z; c->nR++;
    }
    c->st = NX[c->st][b];
    return 1;
}

/* fold one side. v = items in FAR-FIRST order, n items; protect = number of cells at the near end not to touch.
   blocks carry src mask (source vars) in .mask and count in .a (a = absorbed words + source constant). */
static int wordat(const It *v, int n, int i, int s, int k, int dir) {   /* does word k of set s occupy cells starting at i going dir (+1 = toward near end, tape order for L) */
    int L = swl[s][k];
    for (int q = 0; q < L; q++) { int j = i + dir * q; if (j < 0 || j >= n || v[j].k != 0) return 0; }
    return 1;
}
/* side orientation: for L, far-first order = tape order. For R (stored head-first) we pass a reversed copy, which is far-first,
   i.e. reversed tape order; words must then be matched reversed. tapedir = +1 if far-first order equals tape order. */
static int matchword(const It *v, int n, int i, int s, int k, int dir, int tapedir) {
    /* cells v[i], v[i+dir], ... must spell word k in the order they appear along +dir in far-first order */
    int L = swl[s][k];
    if (!wordat(v, n, i, s, k, dir)) return 0;
    for (int q = 0; q < L; q++) {
        int j = i + dir * q;
        /* position q along dir; in tape order the word index is: */
        int tpos = (dir * tapedir > 0) ? q : (L - 1 - q);
        if (v[j].c != sw[s][k][tpos] - '0') return 0;
    }
    return 1;
}
static void foldside(It *v, int *n, int protect, int tapedir) {
    int sbit = tapedir > 0 ? 1 : 2;
    int changed = 1;
    while (changed) {
        changed = 0;
        int cnt = 0, nearlim = *n;      /* items with index >= nearlim are protected cells */
        for (int i = *n - 1; i >= 0 && cnt < protect; i--) { if (v[i].k != 0) break; cnt++; nearlim = i; }
        for (int i = 0; i < *n && !changed; i++) {
            if (v[i].k != 1) continue;
            int s = v[i].s; if (!(sside[s] & sbit)) continue;
            for (int k = 0; k < swn[s] && !changed; k++) {      /* toward the far end: word on [i-L, i-1] */
                int L = swl[s][k];
                if (i - L >= 0 && matchword(v, *n, i - 1, s, k, -1, tapedir)) {
                    memmove(v + i - L, v + i, sizeof(It) * (*n - i)); *n -= L; v[i - L].a++; changed = 1;
                }
            }
            for (int k = 0; k < swn[s] && !changed; k++) {      /* toward the near end: word on [i+1, i+L], outside the margin */
                int L = swl[s][k];
                if (i + L < nearlim && matchword(v, *n, i + 1, s, k, +1, tapedir)) {
                    memmove(v + i + 1, v + i + 1 + L, sizeof(It) * (*n - i - 1 - L)); *n -= L; v[i].a++; changed = 1;
                }
            }
        }
        if (!changed) {
            for (int s = 0; s < nsets && !changed; s++) { int nbk = snb[s] >= 0 ? snb[s] : NEWBLK; if (nbk <= 0 || !(sside[s] & sbit)) continue;
                for (int i = 0; i < nearlim && !changed; i++) {
                    if (v[i].k != 0) continue;
                    int j = i, words = 0;
                    for (;;) { int ok = 0; for (int k = 0; k < swn[s]; k++) { int L = swl[s][k]; if (j + L <= nearlim && matchword(v, *n, j, s, k, +1, tapedir)) { j += L; words++; ok = 1; break; } } if (!ok) break; }
                    if (words >= nbk) {
                        It b = {1, 0, (char)s, (char)words, 0};
                        memmove(v + i + 1, v + j, sizeof(It) * (*n - j)); v[i] = b; *n -= (j - i - 1); changed = 1;
                    }
                } }
        }
    }
}

/* is the concrete configuration c a member of the start form (L blank; R = cells, one block, cells)?  returns the word count or -1 */
static int startmember(const Cf *c) {
    const Cf *f = &forms[0].c;
    if (c->st != f->st) return -1;
    for (int i = 0; i < c->nL; i++) if (c->L[i].c) return -1;
    if (f->nL) return -1;
    int bi = -1; for (int i = 0; i < f->nR; i++) if (f->R[i].k) { if (bi >= 0) return -1; bi = i; }
    if (bi < 0) return -1;
    int n = c->nR; while (n > 0 && c->R[n - 1].c == 0) n--;
    int suf = f->nR - bi - 1;
    if (n < bi + suf) return -1;
    for (int i = 0; i < bi; i++) if (c->R[i].c != f->R[i].c) return -1;
    for (int i = 0; i < suf; i++) if (c->R[n - suf + i].c != f->R[bi + 1 + i].c) return -1;
    int s = f->R[bi].s, j = bi, cnt = 0;
    while (j < n - suf) { int ok = 0; for (int k = 0; k < swn[s]; k++) { int L = swl[s][k]; if (j + L > n - suf) continue; int m = 1; for (int q = 0; q < L; q++) if (c->R[j + q].c != sw[s][k][q] - '0') m = 0; if (m) { j += L; cnt++; ok = 1; break; } } if (!ok) return -1; }
    if (cnt < f->R[bi].a) return -1;
    return cnt;
}

static char errmsg[512];
static int explore(int fi) {
    Cf c = cnew(); ccopy(&c, &forms[fi].c);
    Just *J = &just[fi]; memset(J, 0, sizeof *J);
    int bl = blocked(&c);
    if (bl == 3) { sprintf(errmsg, "form %d halts: %s", fi, forms[fi].text); return 0; }
    if (bl == 1 || bl == 2) {
        It *x = bl == 1 ? &c.R[0] : &c.L[c.nL - 1];
        J->side = bl == 1 ? 'R' : 'L';
        if (x->a >= 1) {   /* SPLITW */
            J->kind = 3; int s = x->s; J->nch = swn[s];
            for (int k = 0; k < swn[s]; k++) {
                Cf d = cnew(); ccopy(&d, &c);
                It *y = bl == 1 ? &d.R[0] : &d.L[d.nL - 1]; y->a--;
                It blk = *y; int L = swl[s][k];
                if (bl == 1) {   /* R head-first: word (tape order) then block */
                    memmove(d.R + L + 1, d.R + 1, sizeof(It) * (d.nR - 1)); d.nR += L;
                    for (int q = 0; q < L; q++) d.R[q] = cell(sw[s][k][q] - '0');
                    d.R[L] = blk;
                } else {         /* L far-first: block then word */
                    d.L[d.nL - 1] = blk; for (int q = 0; q < L; q++) d.L[d.nL++] = cell(sw[s][k][q] - '0');
                }
                norm(&d);   /* the child keeps the parent's variable names */
                int ci = addform(&d); if (ci < 0) return 0; J->ch[k] = ci;
                enq(ci);
                free(d.L); free(d.R);
            }
        } else {           /* SPLITVAR on the lowest var of the block */
            int v = 0; while (!(x->mask >> v & 1)) v++;
            J->kind = 2; J->var = v;
            for (int b = 0; b < 2; b++) {
                Cf d = cnew(); ccopy(&d, &c);
                for (int s2 = 0; s2 < 2; s2++) { It *vv = s2 ? d.R : d.L; int nn = s2 ? d.nR : d.nL;
                    for (int i = 0; i < nn; i++) if (vv[i].k == 1 && (vv[i].mask >> v & 1)) { if (b == 0) vv[i].mask &= ~(1 << v); else vv[i].a += 1; } }
                norm(&d);
                /* do NOT renumber: the child's text must be F[v:=0] / F[v:=v+1] with the same names. Renumbering only
                   changes names if a variable disappeared; rule_check compares after substitution with the identity,
                   so the names must agree.  We keep the names. */
                int ci = addform(&d); if (ci < 0) return 0; J->ch[b] = ci;
                enq(ci);
                free(d.L); free(d.R);
            }
            J->nch = 2;
        }
        free(c.L); free(c.R); return 1;
    }
    /* GO */
    long k = 0;
    int concrete = 1; for (int i = 0; i < c.nL; i++) if (c.L[i].k) concrete = 0; for (int i = 0; i < c.nR; i++) if (c.R[i].k) concrete = 0;
    while (!(bl = blocked(&c))) { if (!dostep(&c)) { sprintf(errmsg, "tape too long in GO from %d", fi); return 0; } k++; if (k > 5000000) { sprintf(errmsg, "GO too long from %d", fi); return 0; }
        if (concrete) { int cnt = startmember(&c); if (cnt >= 0) { J->kind = 1; J->steps = k; J->target = 0; sprintf(J->subst, " n:=%d", cnt); free(c.L); free(c.R); return 1; } } }
    if (bl == 3) { sprintf(errmsg, "GO from form %d reaches a halt after %ld steps: %s", fi, k, forms[fi].text); return 0; }
    J->kind = 1; J->steps = k;
    /* fold: blocks keep source mask in .mask and constant in .a; folding adds absorbed words to .a */
    It tmp[MAXI]; int n;
    foldside(c.L, &c.nL, bl == 2 ? 0 : MARGIN, +1);
    n = c.nR; for (int i = 0; i < n; i++) tmp[i] = c.R[n - 1 - i];
    foldside(tmp, &n, bl == 1 ? 0 : MARGIN, -1);
    c.nR = n; for (int i = 0; i < n; i++) c.R[i] = tmp[n - 1 - i];
    /* merge adjacent same-set blocks and drop blank far ends (as rule_check's canon) */
    normside(c.L, &c.nL, 1); normside(c.R, &c.nR, 0);
    /* target: one fresh variable per block; subst = source mask + constant */
    Cf g = cnew(); ccopy(&g, &c);
    int nb = 0; char sub[256] = "";
    for (int s2 = 0; s2 < 2; s2++) { It *vv = s2 ? g.R : g.L; int nn = s2 ? g.nR : g.nL;
        for (int i = 0; i < nn; i++) if (vv[i].k == 1) {
            if (nb >= NV) { static char tb[1 << 16]; ftext(&g, tb); snprintf(errmsg, sizeof errmsg, "more than %d blocks after GO from %d: %.400s", NV, fi, tb); return 0; }
            char e[64]; pexp(e, vv[i].mask, vv[i].a);
            sprintf(sub + strlen(sub), " %c:=%s", VN[nb], e);
            vv[i].mask = 1 << nb; vv[i].a = 0; nb++;
        } }
    int ti = addform(&g); if (ti < 0) return 0;
    enq(ti);
    J->target = ti; strcpy(J->subst, sub);
    free(c.L); free(c.R); free(g.L); free(g.R);
    return 1;
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: agCJ_forms SPEC CONFIG OUT\n"); return 2; }
    const char *spec = argv[1];
    for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = spec + 7 * f + 3 * b; HL[f][b] = t[0] == '-';
        if (!HL[f][b]) { W[f][b] = t[0] - '0'; MV[f][b] = t[1] == 'R' ? 1 : -1; NX[f][b] = t[2] - 'A'; } }
    FILE *F = fopen(argv[2], "r"); if (!F) return 2;
    char line[4096], startl[4096] = "", initl[256] = "";
    while (fgets(line, sizeof line, F)) {
        line[strcspn(line, "\n")] = 0;
        if (!strncmp(line, "SET ", 4)) { char *p = line + 4; swn[nsets] = 0; sside[nsets] = 3; snb[nsets] = -1;
            if (*p == 'L' || *p == 'R' || *p == 'B') { sside[nsets] = *p == 'L' ? 1 : *p == 'R' ? 2 : 3; p++; while (*p == ' ') p++; snb[nsets] = strtol(p, &p, 10); while (*p == ' ') p++; } for (char *q = strtok(p, "|"); q; q = strtok(0, "|")) { strcpy(sw[nsets][swn[nsets]], q); swl[nsets][swn[nsets]] = strlen(q); swn[nsets]++; }
            /* sort words like rule_check (strcmp order) */
            for (int i = 0; i < swn[nsets]; i++) for (int j = i + 1; j < swn[nsets]; j++) if (strcmp(sw[nsets][i], sw[nsets][j]) > 0) { char t[17]; strcpy(t, sw[nsets][i]); strcpy(sw[nsets][i], sw[nsets][j]); strcpy(sw[nsets][j], t); int l = swl[nsets][i]; swl[nsets][i] = swl[nsets][j]; swl[nsets][j] = l; }
            nsets++; }
        else if (!strncmp(line, "START ", 6)) strcpy(startl, line + 6);
        else if (!strncmp(line, "INIT ", 5)) strcpy(initl, line + 5);
        else if (!strncmp(line, "MARGIN ", 7)) MARGIN = atoi(line + 7);
        else if (!strncmp(line, "NEWBLK ", 7)) NEWBLK = atoi(line + 7);
        else if (!strncmp(line, "MAXFORMS ", 9)) MAXFORMS = atoi(line + 9);
    }
    fclose(F);
    forms = calloc(MAXFORMS + 16, sizeof(Form)); parent = calloc(MAXFORMS + 16, sizeof(int)); just = calloc(MAXFORMS + 16, sizeof(Just));
    Cf s0 = cnew(); if (!parseform(startl, &s0)) return 2; norm(&s0);
    queued = calloc(MAXFORMS + 16, 1);
    int i0 = addform(&s0); enq(i0);
    int ok = 1;
    while (qh < qt) { int fi = queue[qh++]; if (just[fi].kind) continue; curparent = fi; if (!explore(fi)) { ok = 0; break; } if (nf >= MAXFORMS) { ok = 0; sprintf(errmsg, "MAXFORMS reached"); break; } }
    fprintf(stderr, "%s forms=%d %s\n", ok ? "CLOSED" : "FAILED", nf, ok ? "" : errmsg);
    if (!ok) {   /* print the unfinished frontier for diagnosis */
        int shown = 0; for (int i = 0; i < nf && shown < 6; i++) if (!just[i].kind) { fprintf(stderr, "  open %d: %s\n", i, forms[i].text); shown++; }
        int x = curparent; fprintf(stderr, "chain:\n"); for (int d = 0; x >= 0 && d < 60; d++, x = parent[x]) fprintf(stderr, "  %d [%s %ld]: %s\n", x, just[x].kind==1?"GO":just[x].kind==2?"SPLITVAR":just[x].kind==3?"SPLITW":"-", just[x].steps, forms[x].text);
        return 1;
    }
    FILE *O = fopen(argv[3], "w");
    fprintf(O, "# generated by agCJ_forms.c (agent CJ, 2026-12-20); checked by rule_check.c\nSPEC %s\n", spec);
    for (int i = 0; i < nf; i++) {
        Just *J = &just[i];
        fprintf(O, "FORM f%d\nF %s\n", i, forms[i].text);
        if (J->kind == 1) fprintf(O, "GO\nSTEP %ld\nTO f%d%s\n", J->steps, J->target, J->subst);
        else if (J->kind == 2) fprintf(O, "SPLITVAR %c f%d f%d\n", VN[J->var], J->ch[0], J->ch[1]);
        else if (J->kind == 3) { fprintf(O, "SPLITW %c 0", J->side); for (int k = 0; k < J->nch; k++) fprintf(O, " f%d", J->ch[k]); fprintf(O, "\n"); }
    }
    fprintf(O, "INIT f%d %s\n", i0, initl);
    fclose(O);
    return 0;
}
