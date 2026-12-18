/* agH_sgen.c (agent H, 2026-12-18, round 5): generate a closed set of FORMs with SET BLOCKS (w|w|...)^v for
 * rule_check.c.  It explores symbolically: a form is  state, L side, R side; a side is a list of cells and set
 * blocks (exponent: a linear expression in the variables n, m, p), near the head first, ending in $ (blank).
 * The head reads only cells.  When the next step needs the inside of a block, the form is split
 * (SPLITVAR v: v = 0 / v+1; SPLITW: peel one word next to the head).  After each GO the cells farther than
 * K from the head are folded into set blocks (absorbed into a neighbouring block of a set that has the word,
 * or a new block of >= MINW words of the first set given that fits), and every block gets a fresh variable:
 * the target is reached by INCLUSION (rule_check checks it).  This tool only proposes; rule_check decides.
 *   ./agH_sgen SPEC T0 K MINW SETS OUT [MAXN [ANCH_L ANCH_R]]   (ANCH: cells next to $ never folded)
 *   SETS: words in tape order, sets separated by ';', words by ',':  e.g. 00000,10000;01,11;11111
 *   T0: the INIT configuration is the one after T0 steps from the blank tape (folded the same way). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXI 400
typedef struct { int t, v, sid; long c[3], k; } Item;     /* t 0: cell v;  t 1: block of set sid, exponent c.n + k */
typedef struct { int n; Item it[MAXI]; } Side;              /* it[0] nearest the head (R: it[0] is the head cell); always $ at the end */
typedef struct { int st; Side L, R; } Form;

static int NXs[6][2], WR[6][2], MV[6][2], HL[6][2];
static int K, MINW, ANCH[2]; static long MINK[16];
static int nset; static int nw[16], wl[16][8]; static char ws[16][8][33];
static const char VN[3] = {'n', 'm', 'p'};

static void pex(char *o, const long *c, long k) {
    int any = 0; o[0] = 0;
    for (int v = 0; v < 3; v++) if (c[v]) { o += sprintf(o, "%s", any ? "+" : ""); if (c[v] != 1) o += sprintf(o, "%ld", c[v]); o += sprintf(o, "%c", VN[v]); any = 1; }
    if (k || !any) sprintf(o, "%s%ld", any ? "+" : "", k);
}
static void pblock(char *o, const Item *x) {
    o += sprintf(o, "(");
    for (int i = 0; i < nw[x->sid]; i++) o += sprintf(o, "%s%s", i ? "|" : "", ws[x->sid][i]);
    o += sprintf(o, ")^"); pex(o, x->c, x->k);
}
static void ptext(char *o, const Form *f) {
    o += sprintf(o, "%c $", 'A' + f->st);
    char b[512];
    for (int i = f->L.n - 1; i >= 0; i--) { const Item *x = &f->L.it[i]; if (x->t) { pblock(b, x); o += sprintf(o, " %s", b); } else o += sprintf(o, " %d", x->v); }
    o += sprintf(o, " |");
    for (int i = 0; i < f->R.n; i++) { const Item *x = &f->R.it[i]; if (x->t) { pblock(b, x); o += sprintf(o, " %s", b); } else o += sprintf(o, " %d", x->v); }
    sprintf(o, " $");
}

/* ---- the forms table ---- */
#define MAXN 20000
static Form *FS; static char **TX; static int nf;
static int lookup(const Form *f, int *isnew) {
    char b[16384]; ptext(b, f);
    for (int i = 0; i < nf; i++) if (!strcmp(TX[i], b)) { *isnew = 0; return i; }
    if (nf == MAXN) { fprintf(stderr, "too many forms\n"); exit(2); }
    FS[nf] = *f; TX[nf] = strdup(b); *isnew = 1; return nf++;
}

static void ins(Side *s, int at, Item x) { if (s->n == MAXI) { fprintf(stderr, "side too long\n"); exit(2); } memmove(&s->it[at + 1], &s->it[at], sizeof(Item) * (s->n - at)); s->it[at] = x; s->n++; }
static void del(Side *s, int at) { memmove(&s->it[at], &s->it[at + 1], sizeof(Item) * (s->n - at - 1)); s->n--; }
static Item cell(int v) { Item x; memset(&x, 0, sizeof x); x.v = v; return x; }
static void dropz(Side *s) { while (s->n && !s->it[s->n - 1].t && !s->it[s->n - 1].v) s->n--; }

/* does the run of cells s->it[a..] (outward) start with word j of set S?  side: 0 L, 1 R (tape order) */
static int wordat(const Side *s, int a, int lim, int S, int j, int side, int fromfar) {
    int L = wl[S][j]; if (a + L > lim) return 0;
    for (int i = 0; i < L; i++) {
        /* outward cells a..a+L-1.  R: tape order = outward.  L: tape order = inward (reverse) */
        int ti = side ? i : L - 1 - i;
        (void)fromfar;
        const Item *x = &s->it[a + i]; if (x->t || x->v != ws[S][j][ti] - '0') return 0;
    }
    return 1;
}
static int anyword(const Side *s, int a, int lim, int S, int side) { for (int j = 0; j < nw[S]; j++) if (wordat(s, a, lim, S, j, side, 0)) return wl[S][j]; return 0; }
/* run of cells ending at lim (exclusive, outward), word ending exactly at lim */
static int anyword_end(const Side *s, int lim, int lo, int S, int side) { for (int j = 0; j < nw[S]; j++) { int L = wl[S][j]; if (lim - L >= lo && wordat(s, lim - L, lim, S, j, side, 1)) return L; } return 0; }

/* fold one side: cells beyond K into blocks; merge equal blocks */
static int fold(Side *s, int side) {
    if (getenv("DBG")) fprintf(stderr, "fold side %d n %d\n", side, s->n);
    dropz(s);
    int w = 0; while (w < s->n && w < K && !s->it[w].t) w++;
    int i = w;
    while (i < s->n) {
        if (s->it[i].t) { i++; continue; }
        int a = i, b = i; while (b < s->n && !s->it[b].t) b++;      /* run [a,b) */
        int prevb = (a > 0 && s->it[a - 1].t) ? a - 1 : -1, nextb = b < s->n ? b : -1;
        if (getenv("DBG")) fprintf(stderr, " run %d %d of %d\n", a, b, s->n);
        int bend = b; if (nextb < 0) { b -= ANCH[side]; if (b <= a) { i = bend; continue; } }
        /* A: absorb into the previous block (words just outside it) */
        if (prevb >= 0) { int S = s->it[prevb].sid, L; while ((L = anyword(s, a, b, S, side))) { for (int q = 0; q < L; q++) del(s, a); b -= L; s->it[prevb].k++; } }
        /* B: absorb into the next block (words just inside it) */
        if (nextb >= 0) { nextb = b; int S = s->it[nextb].sid, L; while ((L = anyword_end(s, b, a, S, side))) { for (int q = 0; q < L; q++) del(s, b - L); b -= L; nextb -= L; s->it[nextb].k++; } }
        /* C: a new block from the start of the run */
        if (b - a > 0) {
            int bS = -1, bo = 0, bc = 0, bp = 0;
            for (int off = 0; off < 8 && a + off < b; off++) for (int S = 0; S < nset; S++) {
                int cnt = 0, p = a + off, L; while ((L = anyword(s, p, b, S, side))) { p += L; cnt++; }
                if (cnt >= MINW && p - a - off > bp) { bS = S; bo = off; bc = cnt; bp = p - a - off; }
            }
            if (getenv("DBG")) fprintf(stderr, "  C: bS %d bo %d bc %d bp %d (a %d b %d)\n", bS, bo, bc, bp, a, b);
            if (bS >= 0) { int S = bS, cnt = bc, p; a += bo; p = a + bp;
                {
                    for (int q = a; q < p; q++) del(s, a);
                    Item x; memset(&x, 0, sizeof x); x.t = 1; x.sid = S; x.k = cnt; ins(s, a, x);
                    b = b - (p - a) + 1; a = a + 1;
                    if (nextb >= 0) { int S2 = s->it[b].sid, L2; nextb = b; while ((L2 = anyword_end(s, b, a, S2, side))) { for (int q = 0; q < L2; q++) del(s, b - L2); b -= L2; s->it[b].k++; } }
                }
            }
        }
        i = b + (nextb < 0 ? ANCH[side] : 0);
    }
    /* merge adjacent blocks of one set */
    for (int j = 0; j + 1 < s->n; j++) if (s->it[j].t && s->it[j + 1].t && s->it[j].sid == s->it[j + 1].sid) {
        for (int v = 0; v < 3; v++) s->it[j].c[v] += s->it[j + 1].c[v]; s->it[j].k += s->it[j + 1].k; del(s, j + 1); j--; }
    /* drop empty constant blocks */
    for (int j = 0; j < s->n; j++) if (s->it[j].t && !s->it[j].c[0] && !s->it[j].c[1] && !s->it[j].c[2] && !s->it[j].k) { del(s, j); j--; }
    dropz(s);
    return 1;
}

/* canonical target: fold both sides, then fresh variables; asg gets "v:=expr" */
static int canon(Form *f, char *asg) {
    fold(&f->L, 0); fold(&f->R, 1);
    int nv = 0; asg[0] = 0;
    Side *sd[2] = {&f->L, &f->R};
    for (int s = 0; s < 2; s++) for (int j = 0; j < sd[s]->n; j++) if (sd[s]->it[j].t) {
        if (nv == 3) return 0;
        Item *x = &sd[s]->it[j]; long keep = x->k < MINK[x->sid] ? x->k : MINK[x->sid];
        char e[64]; pex(e, x->c, x->k - keep);
        asg += sprintf(asg, " %c:=%s", VN[nv], e);
        memset(x->c, 0, sizeof x->c); x->k = keep; x->c[nv] = 1; nv++;
    }
    return 1;
}

/* the next step's need: 0 can step; 1 L front blocks a left move; 2 R head is a block; 3 halts */
static int need(const Form *f) {
    int b;
    if (f->R.n == 0) b = 0; else if (f->R.it[0].t) return 2; else b = f->R.it[0].v;
    if (HL[f->st][b]) return 3;
    if (MV[f->st][b] < 0 && f->L.n && f->L.it[0].t) return 1;
    return 0;
}
static void step(Form *f) {
    if (f->R.n == 0) ins(&f->R, 0, cell(0));
    int b = f->R.it[0].v, st = f->st;
    f->R.it[0].v = WR[st][b];
    if (MV[st][b] > 0) { Item x = f->R.it[0]; del(&f->R, 0); ins(&f->L, 0, x); }
    else { Item x = f->L.n ? f->L.it[0] : cell(0); if (f->L.n) del(&f->L, 0); ins(&f->R, 0, x); }
    f->st = NXs[st][b];
}

static FILE *out;
static int PAR[MAXN]; static char PJ[MAXN];
static char NAME[MAXN][16];
int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage\n"); return 1; }
    const char *spec = argv[1]; long T0 = atol(argv[2]); K = atoi(argv[3]); MINW = atoi(argv[4]);
    int maxn = argc > 7 ? atoi(argv[7]) : 8000;
    ANCH[0] = argc > 8 ? atoi(argv[8]) : 0; ANCH[1] = argc > 9 ? atoi(argv[9]) : 0;
    for (int s = 0; s < 6; s++) for (int r = 0; r < 2; r++) { const char *t = spec + 7 * s + 3 * r;
        HL[s][r] = t[2] == '-'; WR[s][r] = HL[s][r] ? 0 : t[0] - '0'; MV[s][r] = t[1] == 'R' ? 1 : -1; NXs[s][r] = HL[s][r] ? 0 : t[2] - 'A'; }
    { char *p = strdup(argv[5]); char *sv1, *sv2; for (char *g = strtok_r(p, ";", &sv1); g; g = strtok_r(0, ";", &sv1)) { char *q = strdup(g); int n = 0; for (char *w = strtok_r(q, ",", &sv2); w; w = strtok_r(0, ",", &sv2)) { strcpy(ws[nset][n], w); wl[nset][n] = strlen(w); n++; } nw[nset] = n;
        for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (strcmp(ws[nset][i], ws[nset][j]) > 0) { char t[33]; strcpy(t, ws[nset][i]); strcpy(ws[nset][i], ws[nset][j]); strcpy(ws[nset][j], t); int u = wl[nset][i]; wl[nset][i] = wl[nset][j]; wl[nset][j] = u; }
        nset++; } }
    if (getenv("MINK")) { char *q = getenv("MINK"); for (int i = 0; i < 16 && *q; i++) { MINK[i] = strtol(q, &q, 10); if (*q == ',') q++; } }
    FS = malloc(sizeof(Form) * MAXN); TX = malloc(sizeof(char *) * MAXN);
    /* the INIT configuration */
    long span = 1L << 22; unsigned char *tp = calloc(2 * span, 1); long p = span, lo = p, hi = p; int st = 0;
    for (long i = 0; i < T0; i++) { int x = tp[p]; if (HL[st][x]) { printf("halts\n"); return 1; } tp[p] = WR[st][x]; p += MV[st][x]; st = NXs[st][x]; if (p < lo) lo = p; if (p > hi) hi = p; }
    Form f0; memset(&f0, 0, sizeof f0); f0.st = st;
    for (long q = p - 1; q >= lo; q--) f0.L.it[f0.L.n++] = cell(tp[q]);
    for (long q = p; q <= hi; q++) f0.R.it[f0.R.n++] = cell(tp[q]);
    char asg0[256]; if (!canon(&f0, asg0)) { printf("INIT: too many blocks\n"); return 1; }
    int isn; lookup(&f0, &isn);
    out = fopen(argv[6], "w");
    fprintf(out, "# generated by agH_sgen (agent H): K=%d MINW=%d SETS=%s T0=%ld\nSPEC %s\n", K, MINW, argv[5], T0, spec);
    char *body = malloc(1 << 20);
    for (int u = 0; u < nf; u++) {
        if (nf > maxn) { printf("more than %d forms: FAILED\n", maxn); return 1; }
        sprintf(NAME[u], "N%d", u);
        Form f = FS[u]; int nd = need(&f);
        char *o = body; o[0] = 0;
        if (nd == 3) { printf("HALT reached in %s: %s\n", NAME[u], TX[u]); int z = u, d = 0; while (z && d < 60) { printf("  <%c N%d: %s\n", PJ[z], PAR[z], TX[PAR[z]]); z = PAR[z]; d++; } return 1; }
        if (nd == 1 || nd == 2) {
            Side *s = nd == 1 ? &f.L : &f.R; Item B = s->it[0];
            if (B.k >= 1) {
                o += sprintf(o, "SPLITW %c 0", nd == 1 ? 'L' : 'R');
                for (int j = 0; j < nw[B.sid]; j++) {
                    Form g = f; Side *t = nd == 1 ? &g.L : &g.R; t->it[0].k--;
                    int L = wl[B.sid][j];
                    for (int q = 0; q < L; q++) { int ti = nd == 1 ? L - 1 - q : q; /* outward order */ (void)ti; }
                    /* insert the word next to the head: outward order cells */
                    for (int q = L - 1; q >= 0; q--) { int ti = nd == 1 ? L - 1 - q : q; ins(t, 0, cell(ws[B.sid][j][ti] - '0')); }
                    if (!t->it[L].c[0] && !t->it[L].c[1] && !t->it[L].c[2] && !t->it[L].k) del(t, L);
                    int c = lookup(&g, &isn); if (isn) { PAR[c] = u; PJ[c] = 'W'; } o += sprintf(o, " N%d", c);
                }
                o += sprintf(o, "\n");
            } else {
                int v = -1; for (int q = 0; q < 3; q++) if (B.c[q]) { v = q; break; }
                if (v < 0) { printf("internal: empty block\n"); return 1; }
                Form g0 = f, g1 = f;
                Side *s0[2] = {&g0.L, &g0.R}, *s1[2] = {&g1.L, &g1.R};
                for (int sd = 0; sd < 2; sd++) {
                    for (int j = 0; j < s0[sd]->n; j++) { Item *x = &s0[sd]->it[j]; if (x->t && x->c[v]) { x->k += 0; x->c[v] = 0; if (!x->c[0] && !x->c[1] && !x->c[2] && !x->k) { del(s0[sd], j); j--; } } }
                    for (int j = 0; j < s1[sd]->n; j++) { Item *x = &s1[sd]->it[j]; if (x->t && x->c[v]) x->k += x->c[v]; }
                    dropz(s0[sd]);
                    /* merge equal neighbours after a block vanished */
                    for (int j = 0; j + 1 < s0[sd]->n; j++) if (s0[sd]->it[j].t && s0[sd]->it[j + 1].t && s0[sd]->it[j].sid == s0[sd]->it[j + 1].sid) {
                        for (int q = 0; q < 3; q++) s0[sd]->it[j].c[q] += s0[sd]->it[j + 1].c[q]; s0[sd]->it[j].k += s0[sd]->it[j + 1].k; del(s0[sd], j + 1); j--; }
                }
                int c0 = lookup(&g0, &isn); if (isn) { PAR[c0] = u; PJ[c0] = 'V'; } int c1 = lookup(&g1, &isn); if (isn) { PAR[c1] = u; PJ[c1] = 'V'; }
                o += sprintf(o, "SPLITVAR %c N%d N%d\n", VN[v], c0, c1);
            }
        } else {
            long n = 0; Form g = f;
            long gmax = getenv("GOMAX") ? atol(getenv("GOMAX")) : 1000000;
            while (n < gmax) { if (need(&g)) break; step(&g); n++; }
            if (n >= 1000000 && gmax >= 1000000) { printf("GO too long from %s: %s\n", NAME[u], TX[u]); return 1; }
            if (getenv("DBG2")) { char b[16384]; ptext(b, &g); fprintf(stderr, "pre-fold from N%d: %s\n", u, b); }
            char asg[256]; if (!canon(&g, asg)) { printf("more than 3 blocks after GO from %s\n", NAME[u]); return 1; }
            int c = lookup(&g, &isn); if (isn) { PAR[c] = u; PJ[c] = 'G'; }
            o += sprintf(o, "GO\nSTEP %ld\nTO N%d%s\n", n, c, asg);
        }
        fprintf(out, "FORM N%d\nF %s\n%s", u, TX[u], body);
    }
    fprintf(out, "INIT N0 START %ld AT", T0);
    { /* asg0 is " n:=5 m:=3": turn into n=5 */ char *q = asg0; while (*q) { if (*q == ':') { q++; continue; } fputc(*q, out); q++; } }
    fprintf(out, "\n"); fclose(out);
    printf("forms %d written\n", nf); return 0;
}
