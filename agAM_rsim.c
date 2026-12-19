/* agAM_rsim.c (agent AM, 2026-12-19): agAE_rsim.c extended: exponents  c*v+k  (one variable per token, or a constant),
 * TR=1 prints every action ("APP name n m p" with the bound values, "RAW k" for a raw segment of k steps),
 * STOPQ="form" stops when the whole tape equals the form (both sides must be $; variables bind freely, printed),
 * GLUEMAX=k: rules whose name starts with "G_" are used only when no other rule applies (glue).
 * Original header of agAE_rsim.c:
 * agAE_rsim.c (agent AE, 2026-12-19): machine #1, a RULE-DRIVEN simulator.
 *   ./_build/agAE_rsim RULEFILE  < lines "a r k_1 .. k_m"
 * Starts from HOME(a,k,r) and moves ONLY by applying the rules of RULEFILE (each one checked by rule_check: RULES OK),
 * instantiated on the concrete tape (exact cell matching, the same matching as rule_check's APPLY: P's window sides
 * must match exactly, a $ side must be blank beyond).  When no rule applies it makes ONE raw machine step and counts it
 * ("raw").  It stops at the next HOME (state D on the blank right end, tape $ 1 (001)^a 01 ((001)^k 0001)* 0 D | $).
 * So a transition with raw = 0 is a composition of RULE instances, glued on the concrete tape (no hand joints).
 * env: NH (HOMEs per line, default 1), MAXAPP (rule applications per line, default 5e7), CMP=1 (also run the plain
 *      machine and compare every HOME), SEQ=1 (print the rule-name sequence, run-length), RAWCTX=n (print the context of
 *      the first n raw steps), QUIET=1.
 * Rule syntax read here: RULE name ..., P/Q lines with tokens w or w^e, e = v | 2v (v in n,m,p), $ at the far end.
 * Rules whose P/Q use anything else are skipped (reported).  An application that changes nothing is never made. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAXR 400
#define MAXTK 64
typedef struct { char w[64]; int wl; int c; int var; int k; } Tk;     /* count = c*val[var] + k; var -1: literal (count c) */
typedef struct { char st; int nl, nr; Tk L[MAXTK], R[MAXTK]; int ld, rd; } Form;
typedef struct { char name[64]; Form P, Q; long used; int direct; } Rule;
static Rule R[MAXR]; static int nr;
static int vid(char ch) { return ch == 'n' ? 0 : ch == 'm' ? 1 : ch == 'p' ? 2 : -1; }
static int parsetok(const char *s, Tk *t) {
    const char *e = strchr(s, '^'); int l = e ? (int)(e - s) : (int)strlen(s); if (l <= 0 || l >= 64) return 0;
    for (int i = 0; i < l; i++) if (s[i] != '0' && s[i] != '1') return 0;
    memcpy(t->w, s, l); t->w[l] = 0; t->wl = l; t->var = -1; t->c = 1; t->k = 0;
    if (!e) return 1;
    e++; long cst = 0; int var = -1, cv = 0;
    while (*e) { long num = -1; if (*e >= '0' && *e <= '9') { num = 0; while (*e >= '0' && *e <= '9') num = num * 10 + (*e++ - '0'); }
        if (*e && vid(*e) >= 0) { if (var >= 0 && var != vid(*e)) return 0; var = vid(*e); cv += num < 0 ? 1 : (int)num; e++; }
        else if (num >= 0) cst += num; else return 0;
        if (*e == '+') e++; else if (*e) return 0; }
    if (var < 0) { t->c = (int)cst; t->var = -1; return 1; }
    t->c = cv; t->var = var; t->k = (int)cst; return 1;
}
static int parseform(char *s, Form *f) {
    char *tk[400]; int n = 0; for (char *p = strtok(s, " \t\n"); p; p = strtok(0, " \t\n")) tk[n++] = p;
    if (n < 2) return 0; f->st = tk[0][0]; int bar = -1; for (int i = 1; i < n; i++) if (!strcmp(tk[i], "|")) bar = i; if (bar < 0) return 0;
    f->nl = f->nr = 0; f->ld = f->rd = 0;
    for (int i = 1; i < bar; i++) { if (!strcmp(tk[i], "$")) { if (i != 1) return 0; f->ld = 1; continue; } if (f->nl >= MAXTK || !parsetok(tk[i], &f->L[f->nl++])) return 0; }
    for (int i = bar + 1; i < n; i++) { if (!strcmp(tk[i], "$")) { if (i != n - 1) return 0; f->rd = 1; continue; } if (f->nr >= MAXTK || !parsetok(tk[i], &f->R[f->nr++])) return 0; }
    return 1;
}
/* ---- tape */
static unsigned char *t; static long SPAN, lo, hi;   /* nonblank cells within [lo,hi] (a bound, not exact) */
static long val[3]; static int bnd[3];
static long head; static int state;
/* match the left side tokens L[i..0] going left from position pos (pos = one past the last cell to match, exclusive end) */
static int matchL(Form *f, int i, long end, long *start) {
    if (i < 0) { if (f->ld) { for (long x = lo; x < end; x++) if (t[x]) return 0; } *start = end; return 1; }
    Tk *k = &f->L[i];
    if (k->var < 0 || bnd[k->var]) { long cnt = k->var < 0 ? k->c : k->c * val[k->var] + k->k; long len = cnt * k->wl; if (end - len < 1) return 0;
        for (long q = 0; q < cnt; q++) { long b = end - (q + 1) * k->wl; if (b < lo && f->ld == 0) { /* window: cells are whatever they are */ } for (int u = 0; u < k->wl; u++) if (t[b + u] != k->w[u] - '0') return 0; }
        return matchL(f, i - 1, end - len, start); }
    long K = 0; for (;;) { long b = end - (K + 1) * k->wl; if (b < 1) break; int ok = 1; for (int u = 0; u < k->wl; u++) if (t[b + u] != k->w[u] - '0') { ok = 0; break; } if (!ok) break; K++; if (b < lo - 64) break; }
    for (long v = (K - k->k) / k->c; v >= 0 && K >= k->k; v--) { bnd[k->var] = 1; val[k->var] = v; if (matchL(f, i - 1, end - (v * k->c + k->k) * k->wl, start)) return 1; }
    bnd[k->var] = 0; return 0;
}
static int matchR(Form *f, int i, long pos, long *endp) {
    if (i >= f->nr) { if (f->rd) { for (long x = pos; x <= hi; x++) if (t[x]) return 0; } *endp = pos; return 1; }
    Tk *k = &f->R[i];
    if (k->var < 0 || bnd[k->var]) { long cnt = k->var < 0 ? k->c : k->c * val[k->var] + k->k; long len = cnt * k->wl; if (pos + len >= 2 * SPAN - 1) return 0;
        for (long q = 0; q < cnt; q++) { long b = pos + q * k->wl; for (int u = 0; u < k->wl; u++) if (t[b + u] != k->w[u] - '0') return 0; }
        return matchR(f, i + 1, pos + len, endp); }
    long K = 0; for (;;) { long b = pos + K * k->wl; if (b + k->wl >= 2 * SPAN - 1) break; int ok = 1; for (int u = 0; u < k->wl; u++) if (t[b + u] != k->w[u] - '0') { ok = 0; break; } if (!ok) break; K++; if (b > hi + 64) break; }
    for (long v = (K - k->k) / k->c; v >= 0 && K >= k->k; v--) { bnd[k->var] = 1; val[k->var] = v; if (matchR(f, i + 1, pos + (v * k->c + k->k) * k->wl, endp)) return 1; }
    bnd[k->var] = 0; return 0;
}
static long sidelen(Tk *k, int n) { long s = 0; for (int i = 0; i < n; i++) s += (k[i].var < 0 ? k[i].c : k[i].c * val[k[i].var] + k[i].k) * k[i].wl; return s; }
static long writeside(Tk *k, int n, long pos) { for (int i = 0; i < n; i++) { long cnt = k[i].var < 0 ? k[i].c : k[i].c * val[k[i].var] + k[i].k; for (long q = 0; q < cnt; q++) for (int u = 0; u < k[i].wl; u++) t[pos++] = k[i].w[u] - '0'; } return pos; }
static unsigned char *sav; static long savn; static long ua0, ua1, uhead, ulo, uhi; static int ustate;
static void undo(void) { memcpy(t + ua0, sav, ua1 - ua0); head = uhead; state = ustate; lo = ulo; hi = uhi; }
static long mstart, mend; static long lastval[3];
/* agAM: raw clusters (SEGOUT): from the first raw step to the last raw step, consecutive raws separated by <= 1 rule */
static FILE *segf; static int segon, segrules; static unsigned char *segP, *segQ; static long segPlo, segPhi, segQlo, segQhi, segPh, segQh, segwmin, segwmax, segQwmin, segQwmax; static int segPs, segQs;
static char segacts[1 << 16], segQacts[1 << 16];
static void segsnap(unsigned char **buf, long *blo, long *bhi) { long n = hi - lo + 1; *buf = realloc(*buf, n + 16); memcpy(*buf, t + lo, n); *blo = lo; *bhi = hi; }
static int cellat(unsigned char *b, long blo, long bhi, long x) { return (x < blo || x > bhi) ? 0 : b[x - blo]; }
static void segclose(void) {
    if (!segon) return; segon = 0; if (!segf) return;
    long a = segQwmin, b = segQwmax; if (segPh < a) a = segPh; if (segQh < a) a = segQh; if (segPh > b) b = segPh; if (segQh > b) b = segQh;
    fprintf(segf, "SEG %s| P %c ", segQacts, 'A' + segPs); for (long x = a; x < segPh; x++) fputc('0' + cellat(segP, segPlo, segPhi, x), segf); fprintf(segf, " | ");
    for (long x = segPh; x <= b; x++) fputc('0' + cellat(segP, segPlo, segPhi, x), segf);
    fprintf(segf, " | Q %c ", 'A' + segQs); for (long x = a; x < segQh; x++) fputc('0' + cellat(segQ, segQlo, segQhi, x), segf); fprintf(segf, " | ");
    for (long x = segQh; x <= b; x++) fputc('0' + cellat(segQ, segQlo, segQhi, x), segf); fprintf(segf, "\n");
}
static int matchrule(Rule *r) {
    Form *P = &r->P; if (P->st - 'A' != state) return 0;
    bnd[0] = bnd[1] = bnd[2] = 0;
    if (!matchR(P, 0, head, &mend)) return 0;
    if (!matchL(P, P->nl - 1, head, &mstart)) return 0;
    for (int u = 0; u < 3; u++) if (!bnd[u]) val[u] = 0;
    return 1;
}
static int applyrule(Rule *r) {   /* after a successful matchrule (val, mstart, mend set) */
    Form *P = &r->P, *Q = &r->Q; long startL = mstart, endR = mend;
    long lq = sidelen(Q->L, Q->nl), rq = sidelen(Q->R, Q->nr), lp = head - startL, rp = endR - head;
    long base;
    if (!P->ld) base = startL; else if (!P->rd) base = endR - rq - lq; else base = startL;
    if (!P->ld && !P->rd && lq + rq != lp + rp) { fprintf(stderr, "length mismatch in %s\n", r->name); exit(2); }
    long a0 = base < startL ? base : startL, a1 = base + lq + rq > endR ? base + lq + rq : endR;
    if (a1 - a0 > savn) { savn = 2 * (a1 - a0) + 1024; sav = realloc(sav, savn); }
    memcpy(sav, t + a0, a1 - a0);
    long nh = base + lq;
    for (long x = a0; x < a1; x++) t[x] = 0;
    long e = writeside(Q->L, Q->nl, base); writeside(Q->R, Q->nr, e);
    int same = (nh == head && Q->st - 'A' == state && !memcmp(sav, t + a0, a1 - a0));
    if (same) return 0;
    ua0 = a0; ua1 = a1; uhead = head; ustate = state; ulo = lo; uhi = hi;
    head = nh; state = Q->st - 'A'; if (a0 < lo) lo = a0; if (a1 - 1 > hi) hi = a1 - 1; if (head < lo) lo = head; if (head > hi) hi = head;
    if (lo < 64 || hi > 2 * SPAN - 64) { fprintf(stderr, "tape overflow\n"); exit(3); }
    r->used++; return 1;
}
/* choose the matching rule with the largest window (ties: the later rule in the file); apply it */
static int step_rules(void) {
    int best = -1; long bw = -1; long bv[3], bs = 0, be = 0;
    for (int pass = 0; pass < 2 && best < 0; pass++)
    for (int i = 0; i < nr; i++) if ((R[i].name[0] == 'G' && R[i].name[1] == '_') == pass && matchrule(&R[i])) { long w = 4 * (mend - mstart) + (R[i].P.ld || R[i].P.rd ? 1L << 40 : 0) + 2 * R[i].direct + (getenv("TIEEARLY") ? 0 : 1); if (getenv("TIEEARLY") ? w > bw : w >= bw) {
        /* reject no-op candidates: try apply on a copy is costly; instead require w > 0 and handle no-op after */
        bw = w; best = i; memcpy(bv, val, sizeof bv); bs = mstart; be = mend; } }
    if (best < 0) return -1;
    memcpy(val, bv, sizeof bv); mstart = bs; mend = be;
    if (applyrule(&R[best])) { memcpy(lastval, val, sizeof lastval); return best; }
    /* no-op: try the others in order */
    for (int i = 0; i < nr; i++) if (i != best && matchrule(&R[i]) && applyrule(&R[i])) { memcpy(lastval, val, sizeof lastval); return i; }
    return -1;
}
/* ---- HOME parse (as agAD_model2) */
static long ks[1 << 20]; static int nk; static long ma, mr;
static int parse(long p) {
    long f = lo; while (f < p && !t[f]) f++;
    long l = p - 1; while (l >= f && !t[l]) l--;
    if (f >= p || l != p - 2) return 0;
    for (long x = p; x <= hi; x++) if (t[x]) return 0;
    long q = f, g; nk = 0; ma = 0; mr = 0;
#define NEXTGAP() ({ long _s = q + 1; while (_s <= l && !t[_s]) _s++; long _g = (_s <= l) ? _s - q - 1 : -1; q = _s; _g; })
    g = NEXTGAP(); while (g == 2) { ma++; g = NEXTGAP(); }
    if (g != 1) return 0;
    long run = 0; int any = 0;
    for (;;) { g = NEXTGAP(); if (g == -1) break; if (g == 2) run++; else if (g == 3) { ks[nk++] = run; run = 0; any = 1; } else return 0; }
    if (run != 0 || !any) return 0;
    while (nk > 1 && ks[nk - 1] == 0) { nk--; mr++; }
    return 1;
}
static int W[6][2], D[6][2], S[6][2], H[6][2];
static void words(long a, long b) {   /* print cells [a,b) as words */
    char prev[256] = "", cur[256]; int cnt = 0; long q = a;
    while (q < b) { int n = 0; cur[n++] = '0' + t[q++]; while (q < b && !(t[q] == 0 && t[q - 1] == 1) && n < 250) cur[n++] = '0' + t[q++]; cur[n] = 0;
        if (!strcmp(cur, prev)) cnt++; else { if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); } strcpy(prev, cur); cnt = 1; } }
    if (cnt) { if (cnt > 1) printf(" %s^%d", prev, cnt); else printf(" %s", prev); }
}
int main(int argc, char **argv) {
    const char *line = "1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
    for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
    FILE *fp = fopen(argv[1], "r"); if (!fp) { perror(argv[1]); return 1; }
    char buf[1 << 16]; int cur = -1, skipped = 0;
    while (fgets(buf, sizeof buf, fp)) {
        if (!strncmp(buf, "RULE ", 5)) { cur = nr; sscanf(buf + 5, "%63s", R[nr].name); R[nr].direct = strstr(buf, "DIRECT") != 0; R[nr].P.st = 0; R[nr].Q.st = 0; nr++; continue; }
        if (cur >= 0 && buf[0] == 'P' && buf[1] == ' ' && !R[cur].P.st) { if (!parseform(buf + 2, &R[cur].P)) { R[cur].P.st = '?'; } continue; }
        if (cur >= 0 && buf[0] == 'Q' && buf[1] == ' ' && !R[cur].Q.st) { if (!parseform(buf + 2, &R[cur].Q)) { R[cur].Q.st = '?'; } continue; }
    }
    { int k = 0; for (int i = 0; i < nr; i++) { if (getenv("NOSHIFT") && (!strncmp(R[i].name, "WR", 2) || !strncmp(R[i].name, "WL", 2))) { continue; }
        if (R[i].P.st == '?' || R[i].Q.st == '?' || !R[i].P.st || !R[i].Q.st) { fprintf(stderr, "skip rule %s\n", R[i].name); skipped++; continue; } R[k++] = R[i]; } nr = k; }
    /* priority: later rules first (composites are later), but the walks (single-token INDUCTION walks) last */
    static Rule tmp[MAXR]; int nt = 0;
    if (getenv("TIELATE")) for (int i = nr - 1; i >= 0; i--) tmp[nt++] = R[i]; else for (int i = 0; i < nr; i++) tmp[nt++] = R[i];
    memcpy(R, tmp, nr * sizeof(Rule));
    segf = getenv("SEGOUT") ? fopen(getenv("SEGOUT"), "a") : 0;
    int trp = getenv("TR") != 0; int hasstop = 0; static Rule stopR;
    if (getenv("STOPQ")) { char *sq = strdup(getenv("STOPQ")); if (!parseform(sq, &stopR.P)) { fprintf(stderr, "bad STOPQ\n"); return 1; } hasstop = 1; }
    long NH = getenv("NH") ? atol(getenv("NH")) : 1; long MAXAPP = getenv("MAXAPP") ? atol(getenv("MAXAPP")) : 50000000;
    FILE *evout = getenv("EVOUT") ? fopen(getenv("EVOUT"), "a") : 0;
    int cmp = getenv("CMP") != 0, seq = getenv("SEQ") != 0, quiet = getenv("QUIET") != 0; long rawctx = getenv("RAWCTX") ? atol(getenv("RAWCTX")) : 0;
    SPAN = 1L << 24; t = calloc(2 * SPAN, 1); unsigned char *mt = calloc(2 * SPAN, 1);
    static long in[1 << 20]; char *lb = malloc(1 << 22);
    long lines = 0, homes = 0, rawhomes = 0, totraw = 0, mism = 0, fails = 0;
    while (fgets(lb, 1 << 22, stdin)) {
        int n = 0; char *s = lb, *e; long A0 = strtol(s, &e, 10); if (e == s) continue; s = e; long R0 = strtol(s, &e, 10); s = e;
        for (;;) { long v = strtol(s, &e, 10); if (e == s) break; in[n++] = v; s = e; }
        lines++;
        if (getenv("TAPE")) { /* start from a word tape (agAD_probe syntax), ignore a r k */
            memset(t, 0, 2 * SPAN); long j = SPAN, p = -1; int st = 0; char *ss = strdup(getenv("TAPE"));
            for (char *tk = strtok(ss, " "); tk; tk = strtok(0, " ")) { if (tk[0] == '<') { st = tk[1] - 'A'; p = j; continue; }
                char *ee = strchr(tk, '^'); long nn = 1; if (ee) { *ee = 0; nn = atol(ee + 1); } for (long u = 0; u < nn; u++) for (char *q = tk; *q; q++) t[j++] = *q - '0'; }
            lo = SPAN; head = p; hi = j > p ? j : p; state = st; goto started; }
        memset(t, 0, 2 * SPAN); long j = SPAN; t[j++] = 1; for (long u = 0; u < A0; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 1;
        for (int i = 0; i < n; i++) { for (long u = 0; u < in[i]; u++) { t[j++] = 0; t[j++] = 0; t[j++] = 1; } t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        for (long i = 0; i < R0; i++) { t[j++] = 0; t[j++] = 0; t[j++] = 0; t[j++] = 1; }
        lo = SPAN; head = j + 1; hi = head; state = 3;
        started:;
        /* the plain machine, for CMP */
        long mp = 0, mlo = 0, mhi = 0; int mst = 3; long long msteps = 0;
        if (cmp) { memcpy(mt, t, 2 * SPAN); mp = head; mlo = lo; mhi = hi; }
        long nh = 0, app = 0, raw = 0; char last[64] = ""; long lastc = 0;
        if (seq) printf("SEQ line %ld:", lines);
        for (;;) {
            int done = 0;
            int bi = step_rules();
            if (bi >= 0) { int i = bi; done = 1; app++;
                if (trp) printf("APP %s %ld %ld %ld\n", R[i].name, lastval[0], lastval[1], lastval[2]);
                if (segon) { if (++segrules >= 2) segclose(); else { long l0 = mstart < ua0 ? mstart : ua0, l1 = mend > ua1 ? mend : ua1; if (l0 < segwmin) segwmin = l0; if (l1 - 1 > segwmax) segwmax = l1 - 1; if (head < segwmin) segwmin = head; if (head > segwmax) segwmax = head;
                    char tmpb[256]; snprintf(tmpb, sizeof tmpb, "APPLY %s %ld %ld %ld;", R[i].name, lastval[0], lastval[1], lastval[2]); strncat(segacts, tmpb, sizeof segacts - strlen(segacts) - 1); } }
                if (seq) { if (!strcmp(last, R[i].name)) lastc++; else { if (lastc) printf(lastc > 1 ? " %s*%ld" : " %s", last, lastc); strcpy(last, R[i].name); lastc = 1; } }
            }
            if (!done) {
                /* a raw SEGMENT: raw steps until some rule applies again (or HOME); with EVOUT it is printed as an event rule */
                if (segf && !segon) { segsnap(&segP, &segPlo, &segPhi); segPh = head; segPs = state; segwmin = segwmax = head; segacts[0] = 0; }
                long h0 = head; int s0 = state; long tmin = head, tmax = head; long W0 = 400; static unsigned char snap[1024]; memcpy(snap, t + h0 - W0, 2 * W0 + 1);
                long k = 0; int halted = 0;
                for (;;) {
                    int x = t[head]; if (H[state][x]) { halted = 1; break; }
                    if (rawctx > 0) { rawctx--; printf("RAW line %ld: %c", lines, 'A' + state); long a = head - 40 < lo ? lo : head - 40; words(a, head); printf(" <%c>", 'A' + state); long b = head + 40 > hi + 1 ? hi + 1 : head + 40; words(head, b); printf("\n"); }
                    if (head < tmin) tmin = head; if (head > tmax) tmax = head;
                    t[head] = W[state][x]; head += D[state][x]; state = S[state][x]; raw++; k++; if (head < lo) lo = head; if (head > hi) hi = head;
                    if (!hasstop && state == 3 && t[head] == 0 && t[head - 1] == 0 && t[head - 2] == 1 && parse(head)) break;
                    if (hasstop && matchrule(&stopR)) break;
                    if (k > 300 || head - h0 > W0 - 10 || h0 - head > W0 - 10) break;
                    if (step_rules() >= 0) { undo(); break; }
                }
                if (halted) { printf("HALT line %ld\n", lines); fails++; break; }
                if (trp) printf("RAW %ld\n", k);
                if (segf) { if (tmin < segwmin) segwmin = tmin; if (tmax > segwmax) segwmax = tmax; if (head < segwmin) segwmin = head; if (head > segwmax) segwmax = head;
                    char tmpb[64]; snprintf(tmpb, sizeof tmpb, "STEP %ld;", k); strncat(segacts, tmpb, sizeof segacts - strlen(segacts) - 1);
                    segon = 1; segrules = 0; segsnap(&segQ, &segQlo, &segQhi); segQh = head; segQs = state; segQwmin = segwmin; segQwmax = segwmax; strcpy(segQacts, segacts); }
                if (evout && k <= 300) { /* P: state s0, cells [tmin,h0) | [h0,tmax]; Q: state, cells [tmin,head) | [head,tmax] (head may be at tmax+1 or tmin-1) */
                    long a = tmin, b = tmax; if (head < a) a = head; if (head > b + 1) b = head - 1;
                    fprintf(evout, "%c ", 'A' + s0); for (long q = a; q < h0; q++) fputc('0' + snap[q - h0 + W0], evout); fprintf(evout, " | "); for (long q = h0; q <= b; q++) fputc('0' + snap[q - h0 + W0], evout);
                    fprintf(evout, " ; %c ", 'A' + state); for (long q = a; q < head; q++) fputc('0' + t[q], evout); fprintf(evout, " | "); for (long q = head; q <= b; q++) fputc('0' + t[q], evout); fprintf(evout, " ; %ld\n", k); }
                if (seq) { if (!strcmp(last, "raw")) lastc += k; else { if (lastc) printf(lastc > 1 ? " %s*%ld" : " %s", last, lastc); strcpy(last, "raw"); lastc = k; } }
            }
            if (hasstop && matchrule(&stopR)) { long e0 = mend, s0 = mstart; (void)e0; (void)s0; printf("STOPPED line %ld app %ld raw %ld vals %ld %ld %ld tape:", lines, app, raw, val[0], val[1], val[2]); words(lo, head); printf(" <%c>", 'A' + state); words(head, hi + 1); printf("\n"); break; }
            if (!hasstop && state == 3 && t[head] == 0 && head >= 2 && t[head - 1] == 0 && t[head - 2] == 1 && parse(head)) {
                nh++; homes++; if (raw) rawhomes++; totraw += raw;
                if (seq) { if (lastc) printf(lastc > 1 ? " %s*%ld" : " %s", last, lastc); printf("\n"); last[0] = 0; lastc = 0; }
                if (!quiet) { printf("HOME line %ld #%ld raw %ld app %ld: a=%ld r=%ld k:", lines, nh, raw, app, ma, mr); for (int u = 0; u < nk && u < 40; u++) printf(" %ld", ks[u]); if (nk > 40) printf(" ..(%d)", nk); printf("\n"); }
                if (cmp) { /* run the machine to its next HOME and compare tapes */
                    long long lim = 4000000000LL; int ok = 0;
                    for (long long i = 0; i < lim; i++) { int x = mt[mp]; if (H[mst][x]) break; int d = D[mst][x]; mt[mp] = W[mst][x]; mp += d; mst = S[mst][x]; msteps++; if (mp < mlo) mlo = mp; if (mp > mhi) mhi = mp;
                        if (mst == 3 && d > 0 && !mt[mp] && !mt[mp - 1] && mt[mp - 2]) { int blank = 1; for (long q = mp; q <= mhi; q++) if (mt[q]) { blank = 0; break; } if (!blank) continue;
                            /* is it a HOME? use the same parse on mt */ unsigned char *sv = t; long slo = lo, shi = hi; t = mt; lo = mlo; hi = mhi; long sk = nk, sma = ma, smr = mr; static long kk[1 << 20]; memcpy(kk, ks, sizeof(long) * sk);
                            int ph = parse(mp); long mk = nk, mma = ma, mmr = mr; int eq = ph && mk == sk && mma == sma && mmr == smr; for (long u = 0; eq && u < sk; u++) if (ks[u] != kk[u]) eq = 0;
                            t = sv; lo = slo; hi = shi; nk = sk; ma = sma; mr = smr; memcpy(ks, kk, sizeof(long) * sk);
                            if (ph) { ok = eq; break; } } }
                    if (!ok) { mism++; printf("MISMATCH line %ld home %ld\n", lines, nh); }
                }
                segclose(); raw = 0; if (nh >= NH) break;
            }
            if (app > MAXAPP) { printf("MAXAPP line %ld\n", lines); fails++; break; }
        }
    }
    printf("SUMMARY lines %ld homes %ld homes-with-raw %ld rawsteps %ld mismatch %ld fail %ld rules %d skipped %d\n", lines, homes, rawhomes, totraw, mism, fails, nr, skipped);
    if (getenv("USAGE")) for (int i = 0; i < nr; i++) printf("  used %-8s %ld\n", R[i].name, R[i].used);
}
