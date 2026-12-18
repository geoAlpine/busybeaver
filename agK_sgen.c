/* agK_sgen.c (agent K, 2026-12-18): generator of a closed set of FORMs with set blocks (rule_check.c, note (8)),
 * written for candidate 1 (1RB0RF_1LC1RE_0LD0LC_1RD0RB_1RA0RB_1RC---).  It only PROPOSES; rule_check decides.
 * Idea taken from agH_sgen.c (agent H); the folding is new: every concrete cell carries a POSITIONAL tag
 * (region P/L/M/R and a phase in that region's word grid), and cells are folded into a block only when their
 * tags fit the block's region and grid.  The tags are bookkeeping of this generator only (not in the proof).
 *   - home moment H: state A reads 0 and the 5 cells left of the head are 0 1 0 1 1 (tape order): these 5 and
 *     the head cell become M (middle), the left side beyond them L (2-cell grid from the far end, after the
 *     prefix P = the 2 cells next to $), the right side R (3-cell grid from the cell after the head).
 *   - between home moments, the left side is re-tagged by parity from the far end up to the first M cell;
 *     when the head stands at the left end, M tags on the right side are cleared (the old middle becomes digits).
 *   - fold: cells farther than K from the head, adjacent to a block of the same region and grid, forming a word
 *     of the block's set, are absorbed (inclusion w (W)^e in (W)^(e+1)); runs of >= MINW such words not next
 *     to a block become a new block.  Each block then gets a fresh variable (at most 3: n, m, p).
 *   ./agK_sgen SPEC T0 K MINW SETS OUT [MAXN]
 *   SETS: region:words,...;...   e.g.  L:01,11;R:000,100;R:111   (words in tape order)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { X = 0, P = 1, LL = 2, M = 3, RR = 4 };
static const int GL[5] = {1, 2, 2, 6, 3};
static const char RC[5] = {'x', 'P', 'L', 'M', 'R'};
#define MAXI 600
typedef struct { int t, v, sid, reg, ph; long c[3], k; } Item;
typedef struct { int n; Item it[MAXI]; } Side;   /* it[0] nearest the head (R: the head cell); $ beyond the last */
typedef struct { int st; Side L, R; } Form;

static int NXs[6][2], WR[6][2], MV[6][2], HL[6][2];
static int K, MINW;
static int nset, nw[16], wl[16][8], setreg[16]; static char ws[16][8][33];
static const char VN[3] = {'n', 'm', 'p'};

static Item cell(int v, int reg, int ph) { Item x; memset(&x, 0, sizeof x); x.v = v; x.reg = reg; x.ph = ph; return x; }
static void ins(Side *s, int at, Item x) { if (s->n == MAXI) { fprintf(stderr, "side too long\n"); exit(2); } memmove(&s->it[at + 1], &s->it[at], sizeof(Item) * (s->n - at)); s->it[at] = x; s->n++; }
static void del(Side *s, int at) { memmove(&s->it[at], &s->it[at + 1], sizeof(Item) * (s->n - at - 1)); s->n--; }
static int zeroex(const Item *x) { return !x->c[0] && !x->c[1] && !x->c[2] && !x->k; }
static void dropz(Side *s) { while (s->n && !s->it[s->n - 1].t && !s->it[s->n - 1].v) s->n--; }

/* tag of the cell just right of x (dir +1) or left (dir -1); x may be a block */
static Item nbr(const Item *x, int dir) {
    (void)x; (void)dir; return cell(0, X, 0);
    if (x->t) { int r = setreg[x->sid]; if (r == RR || r == LL) return cell(0, r, dir > 0 ? 0 : GL[r] - 1); return cell(0, X, 0); }
    int r = x->reg, ph = x->ph;
    if (dir > 0) {
        if (r == RR) return cell(0, RR, (ph + 1) % 3);
        if (r == M) return ph == 5 ? cell(0, RR, 0) : cell(0, M, ph + 1);
        if (r == P) return ph == 0 ? cell(0, P, 1) : cell(0, LL, 0);
        if (r == LL) return cell(0, LL, (ph + 1) % 2);
    } else {
        if (r == RR) return ph == 0 ? cell(0, X, 0) : cell(0, RR, ph - 1);
        if (r == LL) return cell(0, LL, (ph + 1) % 2);
    }
    return cell(0, X, 0);
}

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
static void ptext(char *o, const Form *f, int tags) {
    o += sprintf(o, "%c $", 'A' + f->st); char b[512];
    for (int i = f->L.n - 1; i >= 0; i--) { const Item *x = &f->L.it[i]; if (x->t) { pblock(b, x); o += sprintf(o, " %s", b); } else if (tags) o += sprintf(o, " %d%c%d", x->v, RC[x->reg], x->ph); else o += sprintf(o, " %d", x->v); }
    o += sprintf(o, " |");
    for (int i = 0; i < f->R.n; i++) { const Item *x = &f->R.it[i]; if (x->t) { pblock(b, x); o += sprintf(o, " %s", b); } else if (tags) o += sprintf(o, " %d%c%d", x->v, RC[x->reg], x->ph); else o += sprintf(o, " %d", x->v); }
    sprintf(o, " $");
}

#define MAXN 8000
static Form *FS; static char **TX, **KX; static int nf;
static int lookup(const Form *f, int *isnew) {
    static char b[65536], t[65536]; ptext(t, f, 0); ptext(b, f, 1);
    for (int i = 0; i < nf; i++) if (!strcmp(KX[i], b)) { *isnew = 0; return i; }
    if (nf == MAXN) { printf("too many forms\n"); exit(2); }
    FS[nf] = *f; TX[nf] = strdup(t); KX[nf] = strdup(b); *isnew = 1; return nf++;
}

/* ---- tags ---- */
static int ishome(const Form *f) {   /* H': A reads 0 and the 4 cells left of the head are 1 0 1 1 (tape order) */
    static const int want[4] = {1, 1, 0, 1};
    if (f->st != 0 || f->R.n == 0 || f->R.it[0].t || f->R.it[0].v != 0 || f->L.n < 4) return 0;
    for (int i = 0; i < 4; i++) if (f->L.it[i].t || f->L.it[i].v != want[i]) return 0;
    return 1;
}
static void retag(Form *f) {
    Side *L = &f->L, *R = &f->R;
    if (L->n == 0) for (int i = 0; i < R->n; i++) if (!R->it[i].t && R->it[i].reg == M) R->it[i].reg = X;
    if (ishome(f)) {
        for (int i = 0; i < L->n; i++) if (!L->it[i].t && L->it[i].reg == M) L->it[i].reg = X;
        for (int i = 0; i < R->n; i++) if (!R->it[i].t && R->it[i].reg == M) R->it[i].reg = X;
        for (int i = 0; i < 4; i++) { L->it[i].reg = M; L->it[i].ph = 4 - i; }
        R->it[0].reg = M; R->it[0].ph = 5;
    }
    /* parity from the far end of L */
    int i = L->n - 1, pos = 0;
    if (i >= 1 && !L->it[i].t && !L->it[i - 1].t && L->it[i].reg != M && L->it[i - 1].reg != M) { L->it[i].reg = P; L->it[i].ph = 0; L->it[i - 1].reg = P; L->it[i - 1].ph = 1; i -= 2; }
    for (; i >= 0; i--) {
        Item *x = &L->it[i];
        if (x->t) { if (setreg[x->sid] == LL) continue; break; }
        if (x->reg == M) break;
        x->reg = LL; x->ph = pos % 2; pos++;
    }
    /* R: 3-cell grid anchored at the far end (the last cell, a 1, has phase 0; an R block ends a word) */
    int ph = -1;
    for (int j = R->n - 1; j >= 0; j--) {
        Item *x = &R->it[j];
        if (x->t) { if (setreg[x->sid] != RR) break; if (ph != -1 && ph != 2) break; ph = 2; continue; }
        if (x->reg == M || x->reg == LL) break;
        if (ph == -1) ph = 0;
        x->reg = RR; x->ph = ph; ph = (ph + 2) % 3;
    }
}

/* ---- folding ---- */
/* the cells of side s at outward indices a..a+len-1, read in TAPE order: L side tape order is outward reversed */
static int tapeidx(int side, int a, int len, int q) { return side ? a + q : a + len - 1 - q; }
static int wordok(const Side *s, int side, int a, int S, int j, int far) {
    int len = wl[S][j]; if (a < 0 || a + len > s->n) return 0;
    for (int q = 0; q < len; q++) {
        const Item *x = &s->it[tapeidx(side, a, len, q)];
        if (x->t || x->v != ws[S][j][q] - '0' || x->reg != setreg[S] || x->ph != q % GL[setreg[S]]) return 0;
    }
    (void)far; return 1;
}
static int dist(const Side *s, int side, int i) {   /* cell distance from the head; blocks in between: far */
    for (int j = 0; j < i; j++) if (s->it[j].t) return 1 << 20;
    return side ? i : i + 1;
}
static int fold(Side *s, int side) {
    dropz(s);
    for (int changed = 1; changed;) {
        changed = 0;
        for (int j = 0; j < s->n && !changed; j++) if (s->it[j].t) {
            int S = s->it[j].sid;
            for (int w = 0; w < nw[S] && !changed; w++) {
                int len = wl[S][w];
                /* near side: cells j-len..j-1 */
                if (j - len >= 0 && dist(s, side, j - len) > K && wordok(s, side, j - len, S, w, 0)) {
                    for (int q = 0; q < len; q++) del(s, j - len); s->it[j - len].k++; changed = 1; break;
                }
                /* far side: cells j+1..j+len */
                if (j + len < s->n && wordok(s, side, j + 1, S, w, 1)) {
                    int ok = 1; for (int q = 1; q <= len; q++) if (s->it[j + q].t) ok = 0;
                    if (ok) { for (int q = 0; q < len; q++) del(s, j + 1); s->it[j].k++; changed = 1; break; }
                }
            }
        }
        if (changed) continue;
        /* merge adjacent blocks of one set */
        for (int j = 0; j + 1 < s->n && !changed; j++) if (s->it[j].t && s->it[j + 1].t && s->it[j].sid == s->it[j + 1].sid) {
            for (int v = 0; v < 3; v++) s->it[j].c[v] += s->it[j + 1].c[v]; s->it[j].k += s->it[j + 1].k; del(s, j + 1); changed = 1; }
        if (changed) continue;
        /* new block: a run of >= MINW words of one set, all cells far from the head */
        for (int a = 0; a < s->n && !changed; a++) {
            if (s->it[a].t || dist(s, side, a) <= K) continue;
            for (int S = 0; S < nset && !changed; S++) {
                int p = a, cnt = 0;
                for (;;) { int got = 0; for (int w = 0; w < nw[S]; w++) if (wordok(s, side, p, S, w, 0)) { p += wl[S][w]; cnt++; got = 1; break; } if (!got) break; }
                if (cnt >= MINW && nw[S] == 1 && setreg[S] == LL && !(side == 0 && p < s->n && !s->it[p].t && s->it[p].reg == P)) continue;   /* a zero block only right after the prefix */
                if (cnt >= MINW) {
                    for (int q = a; q < p; q++) del(s, a);
                    Item x; memset(&x, 0, sizeof x); x.t = 1; x.sid = S; x.k = cnt; ins(s, a, x); changed = 1;
                }
            }
        }
    }
    for (int j = 0; j < s->n; j++) if (s->it[j].t && zeroex(&s->it[j])) { del(s, j); j--; }
    dropz(s);
    return 1;
}
/* fresh variables; asg gets " v:=expr" (or "v=int" for INIT) */
static int canon(Form *f, char *asg, int init) {
    retag(f); fold(&f->L, 0); fold(&f->R, 1); retag(f);
    int nv = 0; asg[0] = 0;
    Item *bl[8]; int nb = 0;
    for (int j = f->L.n - 1; j >= 0; j--) if (f->L.it[j].t) { if (nb == 8) return 0; bl[nb++] = &f->L.it[j]; }
    for (int j = 0; j < f->R.n; j++) if (f->R.it[j].t) { if (nb == 8) return 0; bl[nb++] = &f->R.it[j]; }
    if (nb > 3) return 0;
    for (int b = 0; b < nb; b++) {
        Item *x = bl[b]; char e[64]; pex(e, x->c, x->k);
        asg += sprintf(asg, init ? " %c=%s" : " %c:=%s", VN[nv], e);
        memset(x->c, 0, sizeof x->c); x->k = 0; x->c[nv] = 1; nv++;
    }
    return 1;
}

/* 0 step; 1 L front block blocks a left move; 2 R head is a block; 3 halts */
static int need(const Form *f) {
    int b;
    if (f->R.n == 0) b = 0; else if (f->R.it[0].t) return 2; else b = f->R.it[0].v;
    if (HL[f->st][b]) return 3;
    if (MV[f->st][b] < 0 && f->L.n && f->L.it[0].t) return 1;
    return 0;
}
static void step(Form *f) {
    if (f->R.n == 0) { Item y = f->L.n ? nbr(&f->L.it[0], 1) : cell(0, X, 0); ins(&f->R, 0, y); }
    int b = f->R.it[0].v, st = f->st;
    f->R.it[0].v = WR[st][b];
    if (MV[st][b] > 0) { Item x = f->R.it[0]; del(&f->R, 0); ins(&f->L, 0, x); }
    else { Item x; if (f->L.n) { x = f->L.it[0]; del(&f->L, 0); } else x = nbr(&f->R.it[0], -1); ins(&f->R, 0, x); }
    f->st = NXs[st][b];
}

static int PAR[MAXN]; static char PJ[MAXN];
static void trace(int u) { int z = u, d = 0; while (z && d < 60) { printf("  <%c N%d: %s\n", PJ[z], PAR[z], KX[PAR[z]]); z = PAR[z]; d++; } }
int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage: SPEC T0 K MINW SETS OUT [MAXN]\n"); return 1; }
    const char *spec = argv[1]; long T0 = atol(argv[2]); K = atoi(argv[3]); MINW = atoi(argv[4]);
    int maxn = argc > 7 ? atoi(argv[7]) : 6000;
    long gomax = getenv("GOMAX") ? atol(getenv("GOMAX")) : 5000;
    for (int s = 0; s < 6; s++) for (int r = 0; r < 2; r++) { const char *t = spec + 7 * s + 3 * r;
        HL[s][r] = t[2] == '-'; WR[s][r] = HL[s][r] ? 0 : t[0] - '0'; MV[s][r] = t[1] == 'R' ? 1 : -1; NXs[s][r] = HL[s][r] ? 0 : t[2] - 'A'; }
    { char *p = strdup(argv[5]), *sv1, *sv2;
      for (char *g = strtok_r(p, ";", &sv1); g; g = strtok_r(0, ";", &sv1)) {
        char *q = strdup(g); int n = 0;
        setreg[nset] = q[0] == 'L' ? LL : RR; q += 2;
        for (char *w = strtok_r(q, ",", &sv2); w; w = strtok_r(0, ",", &sv2)) { strcpy(ws[nset][n], w); wl[nset][n] = strlen(w); n++; }
        for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (strcmp(ws[nset][i], ws[nset][j]) > 0) { char t[33]; strcpy(t, ws[nset][i]); strcpy(ws[nset][i], ws[nset][j]); strcpy(ws[nset][j], t); int u = wl[nset][i]; wl[nset][i] = wl[nset][j]; wl[nset][j] = u; }
        nw[nset++] = n; } }
    FS = malloc(sizeof(Form) * MAXN); TX = malloc(sizeof(char *) * MAXN); KX = malloc(sizeof(char *) * MAXN);
    long span = 1L << 22; unsigned char *tp = calloc(2 * span, 1); long p = span, lo = p, hi = p; int st = 0;
    for (long i = 0; i < T0; i++) { int x = tp[p]; if (HL[st][x]) { printf("halts\n"); return 1; } tp[p] = WR[st][x]; p += MV[st][x]; st = NXs[st][x]; if (p < lo) lo = p; if (p > hi) hi = p; }
    Form f0; memset(&f0, 0, sizeof f0); f0.st = st;
    for (long q = p - 1; q >= lo; q--) f0.L.it[f0.L.n++] = cell(tp[q], X, 0);
    for (long q = p; q <= hi; q++) f0.R.it[f0.R.n++] = cell(tp[q], X, 0);
    if (!ishome(&f0)) { printf("T0 is not a home moment\n"); return 1; }
    char asg0[256]; if (!canon(&f0, asg0, 1)) { printf("INIT: too many blocks\n"); return 1; }
    int isn; lookup(&f0, &isn);
    FILE *out = fopen(argv[6], "w");
    fprintf(out, "# generated by agK_sgen (agent K): K=%d MINW=%d SETS=%s T0=%ld GOMAX=%ld\nSPEC %s\n", K, MINW, argv[5], T0, gomax, spec);
    static char body[1 << 16];
    for (int u = 0; u < nf; u++) {
        if (nf > maxn) { printf("more than %d forms: FAILED\n", maxn); fclose(out); return 1; }
        Form f = FS[u]; int nd = need(&f); char *o = body; o[0] = 0;
        if (nd == 3) { printf("HALT reached in N%d: %s\n", u, KX[u]); trace(u); fclose(out); return 1; }
        if (nd == 1 || nd == 2) {
            Side *s = nd == 1 ? &f.L : &f.R; Item B = s->it[0];
            if (B.k >= 1) {
                o += sprintf(o, "SPLITW %c 0", nd == 1 ? 'L' : 'R');
                for (int j = 0; j < nw[B.sid]; j++) {
                    Form g = f; Side *t = nd == 1 ? &g.L : &g.R; t->it[0].k--;
                    int L = wl[B.sid][j], r = setreg[B.sid];
                    /* insert the word next to the head; tape order q */
                    for (int q = 0; q < L; q++) { int qq = nd == 1 ? q : L - 1 - q; Item y = cell(ws[B.sid][j][qq] - '0', r, qq % GL[r]); ins(t, 0, y); }
                    if (zeroex(&t->it[L])) del(t, L);
                    int c = lookup(&g, &isn); if (isn) { PAR[c] = u; PJ[c] = 'W'; } o += sprintf(o, " N%d", c);
                }
                o += sprintf(o, "\n");
            } else {
                int v = -1; for (int q = 0; q < 3; q++) if (B.c[q]) { v = q; break; }
                if (v < 0) { printf("internal: empty block\n"); return 1; }
                Form g0 = f, g1 = f; Side *s0[2] = {&g0.L, &g0.R}, *s1[2] = {&g1.L, &g1.R};
                for (int sd = 0; sd < 2; sd++) {
                    for (int j = 0; j < s0[sd]->n; j++) { Item *x = &s0[sd]->it[j]; if (x->t && x->c[v]) { x->c[v] = 0; if (zeroex(x)) { del(s0[sd], j); j--; } } }
                    for (int j = 0; j < s1[sd]->n; j++) { Item *x = &s1[sd]->it[j]; if (x->t && x->c[v]) x->k += x->c[v]; }
                    dropz(s0[sd]);
                }
                int c0 = lookup(&g0, &isn); if (isn) { PAR[c0] = u; PJ[c0] = 'V'; }
                int c1 = lookup(&g1, &isn); if (isn) { PAR[c1] = u; PJ[c1] = 'V'; }
                o += sprintf(o, "SPLITVAR %c N%d N%d\n", VN[v], c0, c1);
            }
        } else {
            long n = 0; Form g = f;
            while (n < gomax) { if (need(&g)) break; step(&g); n++; }
            char asg[256];
            if (!canon(&g, asg, 0)) { static char b[65536]; ptext(b, &g, 1); printf("more than 3 blocks after GO from N%d: %s\n  from %s\n", u, b, KX[u]); trace(u); fclose(out); return 1; }
            int c = lookup(&g, &isn); if (isn) { PAR[c] = u; PJ[c] = 'G'; }
            o += sprintf(o, "GO\nSTEP %ld\nTO N%d%s\n", n, c, asg);
        }
        fprintf(out, "FORM N%d\nF %s\n%s", u, TX[u], body);
    }
    fprintf(out, "INIT N0 START %ld AT%s\n", T0, asg0);
    fclose(out);
    printf("closed: %d forms\n", nf);
    return 0;
}
