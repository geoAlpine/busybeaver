/* agCU_mem.c (agent CU, 2026-12-20).  Enumerates small members of the FORMS of a rule_check certificate and
   simulates machine SPEC on each; reports forms that contain a halting member.
   ./_build/agCU_mem FILE VMAX CTXLEN CAP [MAXMEM] [FORMPREFIX]
     VMAX   : each variable n,m,p (and each set-block exponent) takes the values 0..VMAX (exponent = c.v + k)
     CTXLEN : @ contexts: every word u (read away from the head; u0 skipped when u is accepted) of length <= CTXLEN
              with delta(q,u) accepting for some q of the set (zero-closed DFA, so u 0 0 0 ... is in C(q))
     CAP    : machine steps per member; a member that halts within CAP is printed (first 2 per form)
     MAXMEM : per-form member cap (default 200000; the enumeration is cut, and "cut" is printed)
   Window sides without @ are filled with blank (one particular context: a member of the family).
   Placeholder forms (GO / TO itself) are reported as such but still enumerated. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char spec[64]; static int ns;
static int dfan, dacc[512], dd[512][2];
#define SZ (1<<21)
static unsigned char tp[SZ];
typedef struct { char w[8][40]; int nw; int c[3]; int k; int set; } It;   /* set: nw>1 or written (..) */
typedef struct { It it[64]; int n; int at[32]; int nat; int dollar; } Side;
static int VMAX, CTXLEN, MAXMEM = 200000; static long long CAP;
static int parse_exp(const char *s, int *c, int *k) {   /* "m", "m+1", "2n+1", "3" */
  c[0] = c[1] = c[2] = 0; *k = 0;
  while (*s) { int co = 0, has = 0; while (*s >= '0' && *s <= '9') { co = co * 10 + *s - '0'; s++; has = 1; }
    if (*s == 'n' || *s == 'm' || *s == 'p') { c[*s == 'n' ? 0 : *s == 'm' ? 1 : 2] += has ? co : 1; s++; } else *k += co;
    if (*s == '+') s++; else if (*s) return -1; }
  return 0; }
static void parse_tok(Side *S, char *t) {
  if (t[0] == '@') { char *q = t + 1; while (*q) { S->at[S->nat++] = atoi(q); while (*q && *q != ',') q++; if (*q) q++; } return; }
  if (t[0] == '$') { S->dollar = 1; return; }
  It *I = &S->it[S->n++]; memset(I, 0, sizeof *I); char *car = strchr(t, '^');
  char body[256]; if (car) { memcpy(body, t, car - t); body[car - t] = 0; parse_exp(car + 1, I->c, &I->k); } else { strcpy(body, t); I->k = 1; }
  if (body[0] == '(') { I->set = 1; char *b = body + 1; body[strlen(body) - 1] = 0; char *sv; char *tok = strtok_r(b, "|", &sv); while (tok) { strcpy(I->w[I->nw++], tok); tok = strtok_r(NULL, "|", &sv); } }
  else { strcpy(I->w[0], body); I->nw = 1; } }
static int st0; static Side L, R;
static long long nmem, nhalt; static int printed; static char fname[64];
static char Ls[20000], Rs[20000]; static int vals[3];
static char ctxL[4096][64]; static int nctxL; static char ctxR[4096][64]; static int nctxR;
static void ctxwords(Side *S, char out[][64], int *no, int maxo) {  /* enumerate accepted words */
  *no = 0; if (!S->nat) { out[(*no)++][0] = 0; return; }
  for (int len = 0; len <= CTXLEN; len++) for (long b = 0; b < (1L << len); b++) {
    int ok = 0, okp = 0; for (int a = 0; a < S->nat; a++) { int q = S->at[a]; for (int i = 0; i < len; i++) { if (i == len - 1 && dacc[q]) okp = 1; q = dd[q][(b >> i) & 1]; } if (dacc[q]) ok = 1; }
    if (!ok) continue; if (len && !((b >> (len - 1)) & 1) && okp) continue;   /* u0 with u accepted: the same context */ if (*no >= maxo) return; for (int i = 0; i < len; i++) out[*no][i] = '0' + ((b >> i) & 1); out[*no][len] = 0; (*no)++; } }
static long long run(const char *Lt, const char *Rt) {   /* the tape is all 0 on entry and is cleared on exit */
  long p = SZ / 2; long ll = strlen(Lt), lo = p - ll, hi = p; for (long i = 0; i < ll; i++) tp[p - ll + i] = Lt[i] - '0';
  for (long i = 0; Rt[i]; i++) { tp[p + i] = Rt[i] - '0'; hi = p + i; } int st = st0; long long r = -1;
  for (long long i = 0; i < CAP; i++) { int b = tp[p]; const char *e = spec + 7 * st + 3 * b; if (e[0] == '-') { r = i; break; }
    tp[p] = e[0] - '0'; p += e[1] == 'R' ? 1 : -1; st = e[2] - 'A'; if (p < lo) lo = p; if (p > hi) hi = p; if (p < 4 || p > SZ - 4) { r = -2; break; } }
  memset(tp + lo, 0, hi - lo + 1); return r; }
static void member(void) {
  static char Lt[30000], Rt[30000];
  for (int a = 0; a < nctxL; a++) for (int b = 0; b < nctxR; b++) {
    if (nmem >= MAXMEM) return; nmem++;
    int lu = strlen(ctxL[a]); for (int i = 0; i < lu; i++) Lt[i] = ctxL[a][lu - 1 - i]; strcpy(Lt + lu, Ls);
    strcpy(Rt, Rs); strcat(Rt, ctxR[b]);
    long long r = run(Lt, Rt); if (r >= 0) { nhalt++; if (printed < 2 || getenv("ALL")) { printed++; printf("  HALT %s step %lld: %c %s | %s  (n=%d m=%d p=%d)\n", fname, r, 'A' + st0, Lt, Rt, vals[0], vals[1], vals[2]); } } } }
/* expand side items one by one; set blocks enumerate word sequences */
static void expR(int i, int pos);
static void expL(int i, int pos) {
  if (nmem >= MAXMEM) return;
  if (i == L.n) { Ls[pos] = 0; expR(0, 0); return; }
  It *I = &L.it[i]; int e = I->k + I->c[0] * vals[0] + I->c[1] * vals[1] + I->c[2] * vals[2];
  if (!I->set) { int q = pos; for (int r = 0; r < e; r++) { strcpy(Ls + q, I->w[0]); q += strlen(I->w[0]); } expL(i + 1, q); return; }
  long tot = 1; for (int r = 0; r < e; r++) tot *= I->nw;
  for (long c = 0; c < tot; c++) { long cc = c; int q = pos; for (int r = 0; r < e; r++) { strcpy(Ls + q, I->w[cc % I->nw]); q += strlen(I->w[cc % I->nw]); cc /= I->nw; } expL(i + 1, q); } }
static void expR(int i, int pos) {
  if (nmem >= MAXMEM) return;
  if (i == R.n) { Rs[pos] = 0; member(); return; }
  It *I = &R.it[i]; int e = I->k + I->c[0] * vals[0] + I->c[1] * vals[1] + I->c[2] * vals[2];
  if (!I->set) { int q = pos; for (int r = 0; r < e; r++) { strcpy(Rs + q, I->w[0]); q += strlen(I->w[0]); } expR(i + 1, q); return; }
  long tot = 1; for (int r = 0; r < e; r++) tot *= I->nw;
  for (long c = 0; c < tot; c++) { long cc = c; int q = pos; for (int r = 0; r < e; r++) { strcpy(Rs + q, I->w[cc % I->nw]); q += strlen(I->w[cc % I->nw]); cc /= I->nw; } expR(i + 1, q); } }
int main(int argc, char **argv) {
  if (argc < 5) { fprintf(stderr, "usage\n"); return 1; }
  VMAX = atoi(argv[2]); CTXLEN = atoi(argv[3]); CAP = atoll(argv[4]); if (argc > 5) MAXMEM = atoi(argv[5]); const char *pre = argc > 6 ? argv[6] : "";
  FILE *f = fopen(argv[1], "r"); char line[8192]; char cur[64] = ""; char fl[8192]; int haveF = 0;
  int nforms = 0, nhf = 0, nph = 0; char lastto[64] = "";
  /* first pass: SPEC, DFA */
  while (fgets(line, sizeof line, f)) {
    if (!strncmp(line, "SPEC ", 5)) { sscanf(line + 5, "%63s", spec); ns = (strlen(spec) + 1) / 7; }
    if (!strncmp(line, "DFA ", 4)) { dfan = atoi(line + 4); for (int i = 0; i < dfan; i++) { if (!fgets(line, sizeof line, f)) return 1; sscanf(line, "%d %d %d", &dacc[i], &dd[i][0], &dd[i][1]); } } }
  rewind(f);
  /* forms: process at each FORM boundary */
  char lines[64][8192]; int nl = 0;
  for (;;) {
    char *g = fgets(line, sizeof line, f);
    if (!g || !strncmp(line, "FORM ", 5) || !strncmp(line, "INIT", 4)) {
      if (cur[0] && haveF && !strncmp(cur, pre, strlen(pre))) {
        int ph = 0; for (int i = 0; i < nl; i++) { char a[64]; if (sscanf(lines[i], "TO %63s", a) == 1 && !strcmp(a, cur)) ph = 1; }
        memset(&L, 0, sizeof L); memset(&R, 0, sizeof R);
        char buf[8192]; strcpy(buf, fl); char *tok = strtok(buf + 2, " \t\n"); st0 = tok[0] - 'A'; Side *S = &L;
        while ((tok = strtok(NULL, " \t\n"))) { if (!strcmp(tok, "|")) { S = &R; continue; } parse_tok(S, tok); }
        int used = 0; for (int i = 0; i < L.n; i++) for (int v = 0; v < 3; v++) if (L.it[i].c[v]) used |= 1 << v; for (int i = 0; i < R.n; i++) for (int v = 0; v < 3; v++) if (R.it[i].c[v]) used |= 1 << v;
        { int sv = CTXLEN; if (getenv("LCTX")) CTXLEN = atoi(getenv("LCTX")); ctxwords(&L, ctxL, &nctxL, 4096); CTXLEN = sv; }   /* env LCTX: left context length */ ctxwords(&R, ctxR, &nctxR, 4096);
        nmem = nhalt = 0; printed = 0; strcpy(fname, cur); if (getenv("DBG")) { fprintf(stderr, "%s L items %d at %d ctx %d / R items %d at %d ctx %d\n", cur, L.n, L.nat, nctxL, R.n, R.nat, nctxR); for (int i = 0; i < R.n; i++) fprintf(stderr, "  R%d nw %d w0 %s c %d %d %d k %d\n", i, R.it[i].nw, R.it[i].w[0], R.it[i].c[0], R.it[i].c[1], R.it[i].c[2], R.it[i].k); }
        for (int mx = 0; mx <= VMAX; mx++) for (vals[0] = 0; vals[0] <= mx; vals[0]++) for (vals[1] = 0; vals[1] <= mx; vals[1]++) for (vals[2] = 0; vals[2] <= mx; vals[2]++) if ((vals[0] == mx || vals[1] == mx || vals[2] == mx) && !(vals[0] && !(used & 1)) && !(vals[1] && !(used & 2)) && !(vals[2] && !(used & 4))) expL(0, 0);   /* by increasing max value */
        nforms++; if (nhalt) nhf++; if (ph) nph++;
        printf("%s%s members %lld%s halts %lld\n", cur, ph ? " (placeholder)" : "", nmem, nmem >= MAXMEM ? " (cut)" : "", nhalt); fflush(stdout);
      }
      if (!g || !strncmp(line, "INIT", 4)) { if (!g) break; cur[0] = 0; continue; }
      sscanf(line + 5, "%63s", cur); haveF = 0; nl = 0; continue; }
    if (!strncmp(line, "F ", 2)) { strcpy(fl, line); haveF = 1; continue; }
    if (cur[0] && nl < 64) strcpy(lines[nl++], line);
  }
  printf("forms %d, with a halting member %d, placeholders %d\n", nforms, nhf, nph);
  (void)lastto; return 0; }
