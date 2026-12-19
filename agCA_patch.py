#!/usr/bin/env python3
# agCA_patch.py (agent CA, 2026-12-20): builds agCA_orbit.c from agBY_model11.c. Run from the repo root: python3 agCA_patch.py
import re, sys
src = open('agBY_model11.c').read()
lines = src.split('\n')

def rep(s, old, new, cnt=1):
    n = s.count(old)
    if n != cnt:
        sys.exit('pattern count %d != %d: %r' % (n, cnt, old[:80]))
    return s.replace(old, new)

# 1. RET in the model body (lines 201..691, 1-based, of agBY_model11.c)
for i in range(200, 691):
    lines[i] = lines[i].replace('return 0;', 'RET(0);').replace('return 1;', 'RET(1);')
s = '\n'.join(lines)

# 2. header
s = rep(s, '/* agBY_model11.c (agent BY', '''/* agCA_orbit.c (agent CA, 2026-12-20): agBY_model11.c with the SAME model transitions, made fast enough for long chains
 * (a windowed list: the untouched middle of P and of Z is kept out of the per-sweep copies, behind two sentinel tokens;
 * every windowed sweep is checked afterwards and redone on the full list if it touched anything hidden), plus orbit
 * logging (CALOG=1): R0 events and counter parities, Q0E, MERGEH, MERGE t1 odd, nests, (Pi)-candidate right-pass stops,
 * M2 events (NCC, Q0HCC, LN LT0), odd values, c'.  NOWIN=1 = the plain model11 lists (reference).  See AGCA_2026-12-20.md.
 * Original header: */
/* agBY_model11.c (agent BY''')
s = rep(s, '#define MAXT 300000', '#define MAXT 2000000')

# getenv cache for the model body
s = rep(s, '#include <string.h>', '''#include <string.h>
#include <stdarg.h>
#include <stdint.h>
static const char *gek[512]; static char *gev[512]; static int gen;
static char *genv(const char *k) { for (int u = 0; u < gen; u++) if (gek[u] == k) return gev[u]; char *r = getenv(k); if (gen < 512) { gek[gen] = k; gev[gen++] = r; } return r; }''')

# 3. window + CA block before model()
block = r'''
/* ===================== agCA: windowed lists and orbit logging ===================== */
static long c, v, j, r; static int J;
#define MAGP (1L << 60)
#define MAGZ ((1L << 60) + 2)
#define BIGV (1L << 58)
#define WINMAX 8192
static long *HPb; static long hp0, hp1; static Tok *HZb; static long hz0, hz1;
static int hasP, hasZ, winiter, winforbid, nowin, ca_needflat; static long nwin, nroll, nflat, ncreate, nocreate_until;
typedef struct { long r0, r0odd, r0h1, r0h1odd, r0h1c1, minv_c1, minv_any, q0e, mergeh, mt1, nest, nestc1, nestx1, pin, pih, pie, ncc, q0hcc, lnlt0, lnstart, arr, arr0; } CAS;
static CAS CA; static int arrflag; static int calog;
static char *cabuf; static long calen, cacap;
static void caev(const char *fmt, ...) {
    if (!calog) return; va_list ap; char b[4096]; va_start(ap, fmt); int n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap); if (n < 0) return; if (n > 4095) n = 4095;
    if (calen + n + 2 > cacap) { cacap = (calen + n + 2) * 2; cabuf = realloc(cabuf, cacap); } memcpy(cabuf + calen, b, n); calen += n; cabuf[calen++] = '\n'; cabuf[calen] = 0; }
static int tokstr(char *b, int bn, Tok *A, long s, long n) {   /* run-length token word A[s..n) */
    int o = 0; b[0] = 0;
    for (long u = s; u < n; ) { long w = u + 1; while (w < n && A[w].ty == A[u].ty && A[w].v == A[u].v) w++;
        if (A[u].v >= BIGV || A[u].v <= -2) ca_needflat = 1;
        if (o < bn - 48) { const char *nm = A[u].ty == 0 ? "C" : A[u].ty == 1 ? "H" : A[u].ty == 2 ? "E1_" : "E0_"; o += snprintf(b + o, bn - o, "%s%s%ld", o ? " " : "", nm, A[u].v); if (w - u > 1) o += snprintf(b + o, bn - o, "^%ld", w - u); }
        else if (o < bn - 4) { o += snprintf(b + o, bn - o, " .."); u = n; break; }
        u = w; }
    return o; }
static const char *tailclass(Tok *A, long s, long n, long *jj) {   /* blank / E1(0) / C(0)^j E1(0) / C(2p) E1(0) / other */
    *jj = 0; if (n == s) return "blank";
    for (long u = s; u < n; u++) if (A[u].v >= BIGV) { ca_needflat = 1; return "sent"; }
    if (A[n - 1].ty == 2 && A[n - 1].v == 0) { long u = s; while (u < n - 1 && A[u].ty == 0 && A[u].v == 0) u++; if (u == n - 1) { *jj = n - 1 - s; return n - 1 == s ? "E1(0)" : "C0^jE1(0)"; }
        if (n - s == 2 && A[s].ty == 0 && A[s].v >= 2 && A[s].v % 2 == 0) { *jj = A[s].v; return "C(2p)E1(0)"; } }
    return "other"; }
static char tbuf[1 << 16];
static void ca_pi(char kind, long x, long s) {   /* a right-pass stop that is a (Pi)-candidate: C(z odd) C(-1) L, H(x odd) C(-1) L, E1(x odd) at the end */
    if (kind == 'N') CA.pin++; else if (kind == 'H') CA.pih++; else CA.pie++;
    if (!calog) return; long jj; const char *cl = tailclass(T, s, nt, &jj); tokstr(tbuf, 600, T, s, nt);
    caev("PI %c x=%ld d=%d c=%ld np=%ld cls=%s j=%ld L=%s", kind, x, depth, c, np + (hasP ? hp1 - hp0 - 1 : 0), cl, jj, tbuf); }
static void ca_nest(const char *nm, int ft, long cc, long xc) {
    CA.nest++; if (cc == 1) CA.nestc1++; if (xc == 1) CA.nestx1++;
    if (calog) { tokstr(tbuf, 300, NL, 0, nNL); caev("NEST %s ft=%d c=%ld xc=%ld d=%d L=%s", nm, ft, cc, xc, depth, tbuf); } }
static void ca_top(void) {   /* loop-top state: R0 events and AGBS's ARR */
    if (J == J_Q2 && j == -1) { CA.r0++; if (c != NONE && c % 2) CA.r0odd++;
        if (nz >= 1 && Z[0].ty == 1 && Z[0].v == 1) { CA.r0h1++; if (c != NONE && c % 2) CA.r0h1odd++; if (CA.minv_any < 0 || v < CA.minv_any) CA.minv_any = v;
            if (c == 1) { CA.r0h1c1++; if (CA.minv_c1 < 0 || v < CA.minv_c1) CA.minv_c1 = v; arrflag = 1; }
            if (calog) { long u = 1; while (u < nz && Z[u].ty == 0 && Z[u].v == 0) u++; if (u < nz && Z[u].v >= BIGV) ca_needflat = 1; char e[64]; if (u < nz) snprintf(e, sizeof e, "%s%ld", Z[u].ty == 0 ? "C" : Z[u].ty == 1 ? "H" : Z[u].ty == 2 ? "E1_" : "E0_", Z[u].v); else strcpy(e, "-");
                caev("R0H1 c=%ld d=%d v=%ld nC0=%ld next=%s", c, depth, v, u - 1, e); } }
        else if (calog) caev("R0 c=%ld d=%d v=%ld Z0=%s%ld", c, depth, v, nz ? (Z[0].ty == 0 ? "C" : Z[0].ty == 1 ? "H" : Z[0].ty == 2 ? "E1_" : "E0_") : "-", nz ? Z[0].v : 0); }
    if (arrflag && J != J_HOME && nz >= 4 && Z[0].ty == 0 && Z[0].v == 0 && Z[1].ty == 0 && Z[1].v == 2 && Z[2].ty == 0 && Z[2].v == 0 && Z[3].ty == 0 && Z[3].v == -1) {
        CA.arr++; if (c == 0) CA.arr0++; caev("ARR c=%ld J=%d v=%ld j=%ld d=%d", c, J, v, j, depth); arrflag = 0; } }
static int normpat(Tok *A, long i, long n) { return i >= 0 && i + 3 < n && A[i].ty == 1 && A[i + 1].ty == 0 && A[i + 1].v == -1 && A[i + 2].ty == 0 && A[i + 2].v == -1 && !(A[i + 3].ty == 0 && A[i + 3].v == -1); }
/* snapshot of everything one sweep can change (depth 0, window sizes) */
static struct { long c, v, j, r; int J; long np, nz, sep1pos; int empv, jqe, t1m0, jqh, nmh, nestrec, chained, chainednest, q1f, lnhit, virt, rareflag, viol1, curom, lastdepth, arrflag;
    const char *unk, *lastbr, *lastodd; long sweeps, prerest, nnest, nmerge, nq0, nnorm, maxdepth; int nnr, nrd; CAS CA; long calen; } S;
static long Psn[WINMAX]; static Tok Zsn[WINMAX]; static long nrcnt_s[96]; static int nrhit_s[96]; static const char *nrname_s[96]; static long rdcnt_s[96]; static const char *rdname_s[96], *rdrule_s[96];
static void win_snap(void) {
    S.c = c; S.v = v; S.j = j; S.r = r; S.J = J; S.np = np; S.nz = nz; S.sep1pos = sep1pos; S.empv = empv; S.jqe = jqe; S.t1m0 = t1m0; S.jqh = jqh; S.nmh = nmh; S.nestrec = nestrec; S.chained = chained; S.chainednest = chainednest;
    S.q1f = q1f; S.lnhit = lnhit; S.virt = virt; S.rareflag = rareflag; S.viol1 = viol1; S.curom = curom; S.lastdepth = lastdepth; S.arrflag = arrflag; S.unk = unk; S.lastbr = lastbr; S.lastodd = lastodd;
    S.sweeps = sweeps; S.prerest = prerest; S.nnest = nnest; S.nmerge = nmerge; S.nq0 = nq0; S.nnorm = nnorm; S.maxdepth = maxdepth; S.nnr = nnr; S.nrd = nrd; S.CA = CA; S.calen = calen;
    memcpy(Psn, P, np * sizeof(long)); memcpy(Zsn, Z, nz * sizeof(Tok)); memcpy(nrcnt_s, nrcnt, sizeof nrcnt); memcpy(nrhit_s, nrhit, sizeof nrhit); memcpy(nrname_s, nrname, sizeof nrname);
    memcpy(rdcnt_s, rdcnt, sizeof rdcnt); memcpy(rdname_s, rdname, sizeof rdname); memcpy(rdrule_s, rdrule, sizeof rdrule); }
static void win_rollback(void) {
    c = S.c; v = S.v; j = S.j; r = S.r; J = S.J; np = S.np; nz = S.nz; sep1pos = S.sep1pos; empv = S.empv; jqe = S.jqe; t1m0 = S.t1m0; jqh = S.jqh; nmh = S.nmh; nestrec = S.nestrec; chained = S.chained; chainednest = S.chainednest;
    q1f = S.q1f; lnhit = S.lnhit; virt = S.virt; rareflag = S.rareflag; viol1 = S.viol1; curom = S.curom; lastdepth = S.lastdepth; arrflag = S.arrflag; unk = S.unk; lastbr = S.lastbr; lastodd = S.lastodd;
    sweeps = S.sweeps; prerest = S.prerest; nnest = S.nnest; nmerge = S.nmerge; nq0 = S.nq0; nnorm = S.nnorm; maxdepth = S.maxdepth; nnr = S.nnr; nrd = S.nrd; CA = S.CA; calen = S.calen; if (cabuf) cabuf[calen] = 0;
    memcpy(P, Psn, np * sizeof(long)); memcpy(Z, Zsn, nz * sizeof(Tok)); memcpy(nrcnt, nrcnt_s, sizeof nrcnt); memcpy(nrhit, nrhit_s, sizeof nrhit); memcpy(nrname, nrname_s, sizeof nrname);
    memcpy(rdcnt, rdcnt_s, sizeof rdcnt); memcpy(rdname, rdname_s, sizeof rdname); memcpy(rdrule, rdrule_s, sizeof rdrule); depth = 0; ca_needflat = 0; nroll++; }
static long nocrP, nocrZ;
static void win_reset(void) { hasP = hasZ = winiter = winforbid = 0; hp0 = hp1 = hz0 = hz1 = MAXT; ca_needflat = 0; nocreate_until = 0; nocrP = nocrZ = 0; }
static void caerr(const char *m) { fprintf(stderr, "agCA window error: %s\n", m); printf("CAERROR %s\n", m); exit(3); }
static void win_flatten(void) {
    if (hasP) { long s = -1; for (long u = 0; u < np; u++) if (P[u] == MAGP) { s = u; break; } if (s < 0) caerr("flatten: SENT_P lost");
        long nh = hp1 - hp0, tl = np - s - 1; if (s + nh + tl >= MAXT) caerr("MAXT");
        memmove(P + s + nh, P + s + 1, tl * sizeof(long)); memcpy(P + s, HPb + hp0, nh * sizeof(long)); np = s + nh + tl; hasP = 0; hp0 = hp1 = MAXT; }
    if (hasZ) { long s = -1; for (long u = 0; u < nz; u++) if (Z[u].ty == 0 && Z[u].v == MAGZ) { s = u; break; } if (s < 0) caerr("flatten: SENT_Z lost");
        long nh = hz1 - hz0, tl = nz - s - 1; if (s + nh + tl >= MAXT) caerr("MAXT");
        memmove(Z + s + nh, Z + s + 1, tl * sizeof(Tok)); memcpy(Z + s, HZb + hz0, nh * sizeof(Tok)); nz = s + nh + tl; hasZ = 0; hz0 = hz1 = MAXT; }
    nflat++; }
static void win_createP(void) {
    const long FT = 6, PT = 12;
    if (hasP || sweeps < nocrP || np < FT + PT + 48) return;
    long e = np - PT; int ok = 1; for (long u = FT; u <= e && ok; u++) if (P[u] < 0 || P[u] % 2 || P[u] >= BIGV) ok = 0;
    if (ok) { long nh = e - FT; hp0 = MAXT; hp1 = MAXT + nh; memcpy(HPb + hp0, P + FT, nh * sizeof(long)); P[FT] = MAGP; memmove(P + FT + 1, P + e, PT * sizeof(long)); np = FT + 1 + PT; hasP = 1; ncreate++; }
    else nocrP = sweeps + 64; }
static void win_createZ(void) {
    const long ZT = 16, ZE = 3;
    if (hasZ || sweeps < nocrZ || nz < ZT + ZE + 48) return;
    long e = nz - ZE; int ok = 1; for (long u = ZT - 3; u < nz && ok; u++) if (normpat(Z, u, nz) || Z[u].v >= BIGV) ok = 0;
    if (ok) { long nh = e - ZT; hz0 = MAXT; hz1 = MAXT + nh; memcpy(HZb + hz0, Z + ZT, nh * sizeof(Tok)); Z[ZT] = (Tok){0, MAGZ}; memmove(Z + ZT + 1, Z + e, ZE * sizeof(Tok)); nz = ZT + 1 + ZE; hasZ = 1; ncreate++; }
    else nocrZ = sweeps + 64; }
static void win_create(void) { win_createP(); win_createZ(); }
static void win_pre(void) {
    if (depth != 0 || sep1pos >= 0 || J == J_HOME) { win_flatten(); return; }
    if (hasP) { long s = -1; for (long u = 0; u < np; u++) if (P[u] == MAGP) { s = u; break; } if (s < 0) caerr("pre: SENT_P lost");
        if (s < 4) { long k = 6 - s; if (k > hp1 - hp0) k = hp1 - hp0; memmove(P + s + k, P + s, (np - s) * sizeof(long)); memcpy(P + s, HPb + hp0, k * sizeof(long)); hp0 += k; np += k; s += k; }
        if (s > 12) { int ok = 1; for (long u = 6; u < s; u++) if (P[u] < 0 || P[u] % 2) ok = 0;
            if (ok) { long k = s - 6; hp0 -= k; memcpy(HPb + hp0, P + 6, k * sizeof(long)); memmove(P + 6, P + s, (np - s) * sizeof(long)); np -= k; s = 6; } }
        long tl = np - s - 1;
        if ((tl < 6 || P[s + 1] < 0 || P[s + 1] % 2) && hp1 > hp0) { long k = 12 - tl; if (k < 1) k = 1; if (k > hp1 - hp0) k = hp1 - hp0; memmove(P + s + 1 + k, P + s + 1, tl * sizeof(long)); memcpy(P + s + 1, HPb + hp1 - k, k * sizeof(long)); hp1 -= k; np += k; tl += k; }
        if (tl > 28) { long k = tl - 12, q = 0; while (q < k && P[s + 1 + q] >= 0 && P[s + 1 + q] % 2 == 0) q++; while (q > 0 && (P[s + 1 + q] < 0 || P[s + 1 + q] % 2)) q--;
            if (q > 0) { memcpy(HPb + hp1, P + s + 1, q * sizeof(long)); hp1 += q; memmove(P + s + 1, P + s + 1 + q, (np - s - 1 - q) * sizeof(long)); np -= q; tl -= q; } }
        if (hp1 == hp0) { memmove(P + s, P + s + 1, (np - s - 1) * sizeof(long)); np--; hasP = 0; }
        else if (s < 4 || tl < 1 || P[s + 1] < 0 || P[s + 1] % 2) { win_flatten(); return; } }
    if (hasZ) { long s = -1; for (long u = 0; u < nz; u++) if (Z[u].ty == 0 && Z[u].v == MAGZ) { s = u; break; } if (s < 0) caerr("pre: SENT_Z lost");
        if (s < 10) { long k = 20 - s; if (k > hz1 - hz0) k = hz1 - hz0; memmove(Z + s + k, Z + s, (nz - s) * sizeof(Tok)); memcpy(Z + s, HZb + hz0, k * sizeof(Tok)); hz0 += k; nz += k; s += k; }
        if (hz1 == hz0) { memmove(Z + s, Z + s + 1, (nz - s - 1) * sizeof(Tok)); nz--; hasZ = 0; }
        else if (s > 40) { int ok = 1; for (long u = 0; u + 3 <= s && ok; u++) if (normpat(Z, u, nz)) ok = 0;
            if (ok) { long k = s - 20; hz0 -= k; memcpy(HZb + hz0, Z + 20, k * sizeof(Tok)); memmove(Z + 20, Z + s, (nz - s) * sizeof(Tok)); nz -= k; s = 20; } }
        if (hasZ && (s < 6 || nz - s - 1 < 1)) { win_flatten(); return; } }
    win_create();
    if (np > WINMAX - 64 || nz > WINMAX - 64) win_flatten(); }
static int win_post_ok(void) {
    if (ca_needflat || depth != 0 || S.nnest != nnest || S.nmerge != nmerge || sep1pos >= 0) return 0;
    if (np > WINMAX - 8 || nz > WINMAX - 8) return 0;
    long cp = 0, cz = 0;
    for (long u = 0; u < np; u++) { if (P[u] == MAGP) cp++; else if (P[u] >= BIGV || P[u] <= -BIGV) return 0; }
    for (long u = 0; u < nz; u++) { if (Z[u].ty == 0 && Z[u].v == MAGZ) cz++; else if (Z[u].v >= BIGV || Z[u].v <= -BIGV) return 0; }
    if (v >= BIGV || j >= BIGV) return 0;
    if (cp != (hasP ? 1 : 0) || cz != (hasZ ? 1 : 0)) return 0;
    return 1; }
static long fr[8];
static void win_top(void) {
    if (winiter) { winiter = 0; if (!win_post_ok()) { win_rollback(); win_flatten(); winforbid = 1; } }
    if (nowin) return;
    if (winforbid) { winforbid = 0; return; }
    if (hasP || hasZ) win_pre(); else if (depth == 0 && sep1pos < 0 && J != J_HOME) win_create();
    if (hasP || hasZ) { if (np >= WINMAX || nz >= WINMAX) { win_flatten(); return; } win_snap(); winiter = 1; nwin++; }
    else fr[depth > 0 ? 1 : J == J_HOME ? 2 : sep1pos >= 0 ? 3 : (np < 66 && nz < 67) ? 4 : 5]++; }
#define RET(x) do { if (winiter) { win_rollback(); win_flatten(); winforbid = 1; winiter = 0; goto looptop; } return (x); } while (0)
'''
s = rep(s, 'static int model(long a0, long r0, long *k, long m) {', block + 'static int model(long a0, long r0, long *k, long m) {')
s = rep(s, 'long c = a0; int J = J_HOME; long v = 0, j = 0, r = r0;', 'c = a0; J = J_HOME; v = 0; j = 0; r = r0; win_reset(); arrflag = 0;')
s = rep(s, '''    for (;;) {
        if (++sweeps > 2000000) { unk = "too many sweeps"; RET(0); }''', '''    for (;;) {
      looptop: ;
        win_top();
        if (c != NONE && (c >= BIGV || c < -1)) { unk = "overflow (counter)"; RET(0); }
        ca_top();
        if (++sweeps > 4000000000000L) { unk = "too many sweeps"; RET(0); }''')

# getenv -> genv inside model body
a = s.index('static int model(long a0, long r0, long *k, long m) {')
b = s.index('/* ---- the real machine */')
s = s[:a] + s[a:b].replace('getenv(', 'genv(') + s[b:]
s = s.replace('#define BYON (!getenv("NOBY"))', '#define BYON (!genv("NOBY"))')
s = rep(s, 'for (long i = nconv - 1; i >= (genv("NOLT0OBS") ? 1 : 0); i--) {', 'for (long i = nconv - 1, lo0 = genv("NOLT0OBS") ? 1 : 0; i >= lo0; i--) {')

# 4. CA hooks
s = rep(s, '''        if (J == J_Q0 && np == 0 && depth > 0 && !genv("NOQ0E")) {   /* agAR Q0E: X right after the inner counter's 01 (no element before):''',
'''        if (J == J_Q0 && np == 0 && depth > 0 && !genv("NOQ0E")) { CA.q0e++; if (calog) { char zb[300]; tokstr(zb, 200, Z, 0, nz < 6 ? nz : 6); caev("Q0E c=%ld X=%ld d=%d Z=%s", c, j, depth, zb); }   /* agAR Q0E: X right after the inner counter's 01 (no element before):''')
s = rep(s, '''norule("Q0HCC (Q0|H(0) C(-1) C(0))");''', '''norule("Q0HCC (Q0|H(0) C(-1) C(0))"); CA.q0hcc++; if (calog) { tokstr(tbuf, 400, Z, 3, nz); caev("M2 Q0HCC n=%ld d=%d c=%ld R=C%ld %s", j + 2, depth, c, j, tbuf); }''')
s = rep(s, '''            norule("LN LT0"); c = NONE; goto rightpass; }''', '''            norule("LN LT0"); CA.lnlt0++; if (calog) { tokstr(tbuf, 400, T, 1, nt); caev("M2 LNLT0 n=%ld d=%d R=C%ld %s", T[0].v, depth, T[0].v - 2, tbuf); } c = NONE; goto rightpass; }''')
s = rep(s, '''            if (T[0].v < 2 || T[0].v % 2 || T[1].v % 2) { if (nmhok)''', '''            if (T[0].v < 2 || T[0].v % 2 || T[1].v % 2) { CA.mt1++; caev("MT1 t1=%ld t2=%s%ld w=%ld c=%ld d=%d", T[0].v, T[1].ty == 0 ? "C" : T[1].ty == 1 ? "H" : "E", T[1].v, FP[depth - 1][FN[depth - 1] - 1], FC[depth - 1], depth); } if (T[0].v < 2 || T[0].v % 2 || T[1].v % 2) { if (nmhok)''')
s = rep(s, '''                if (nmhok) ruled("MERGEH (JN1 merge, H second, after NEST z = -1)", "BWNMH/BWNMH0"); else norule("MERGEH (JN1 merge, H second)");''',
'''                CA.mergeh++; caev("MERGEH t1=%ld x=%ld w=%ld c=%ld d=%d", T[0].v, T[1].v, FP[depth - 1][FN[depth - 1] - 1], FC[depth - 1], depth); if (nmhok) ruled("MERGEH (JN1 merge, H second, after NEST z = -1)", "BWNMH/BWNMH0"); else norule("MERGEH (JN1 merge, H second)");''')
s = rep(s, '''                norule("LN start (two counters)");''', '''                norule("LN start (two counters)"); CA.lnstart++; caev("LNSTART c=%ld x=%ld", c, T[2].v);''')
s = rep(s, '''            if (sep1pos >= 0) { unk = "SEP1 at a nest start"; RET(0); }''', '''            if (sep1pos >= 0) { unk = "SEP1 at a nest start"; RET(0); }
            ca_nest(nname, nft, c, nxc);''')
s = rep(s, '''        if (t.ty == 0 && (t.v % 2 != 0)) { /* C(odd z), z >= -1 */''', '''        if (t.ty == 0 && (t.v % 2 != 0)) { /* C(odd z), z >= -1 */
            if (i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) ca_pi('N', t.v, i + 2);''')
s = rep(s, '''norule("NCC (C(odd) C(-1) C(-1))");''', '''norule("NCC (C(odd) C(-1) C(-1))"); CA.ncc++; if (calog) { tokstr(tbuf, 400, T, i + 4, nt); caev("M2 NCC n=%ld d=%d c=%ld R=C%ld %s", t.v + 3, depth, c, t.v + 1, tbuf); }''')
s = rep(s, '''        if (t.ty == 1 && t.v % 2 && i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) {''', '''        if (t.ty == 1 && t.v % 2 && i + 1 < nt && T[i + 1].ty == 0 && T[i + 1].v == -1) { ca_pi('H', t.v, i + 2);''')
s = rep(s, '''        if (t.ty == 2 && t.v % 2 == 1 && i == nt - 1) {''', '''        if (t.ty == 2 && t.v % 2 == 1 && i == nt - 1) { ca_pi('E', t.v, nt);''')

open('agCA_orbit.c', 'w').write(s)
print('ok')

# 5. chain loop
s = open('agCA_orbit.c').read()
s = rep(s, '''    if (chain) {   /* agAI: model-only chains HOME -> HOME (no machine): I' check at every HOME, unknown reasons */''', '''    HPb = malloc(2 * MAXT * sizeof(long)); HZb = malloc(2 * MAXT * sizeof(Tok)); nowin = getenv("NOWIN") != 0; calog = getenv("CALOG") != 0;
    long TR0 = getenv("TR0") ? atol(getenv("TR0")) : 0; const char *ckpt = getenv("CKPT"); double tlim = getenv("TLIM") ? atof(getenv("TLIM")) : 1e30; time_t tstart = time(0);
    const char *hdl = getenv("HDUMPLIST"); FILE *hdf = getenv("HDUMP") ? fopen(getenv("HDUMP"), "a") : 0;
    if (chain) {   /* agAI: model-only chains HOME -> HOME (no machine): I' check at every HOME, unknown reasons */''')
s = rep(s, '''                unk = 0; lnhit = 0; rareflag = 0; int ok = model(A, R0, in, n); tr++;''', '''                long idx = TR0 + it;
                if (difftime(time(0), tstart) > tlim) { printf("STOP time limit at transition %ld\\n", idx); break; }
                if (ckpt && idx % 100 == 0) { FILE *cf = fopen(ckpt, "w"); if (cf) { fprintf(cf, "%ld %ld %ld", idx, A, R0); for (int u = 0; u < n; u++) fprintf(cf, " %ld", in[u]); fprintf(cf, "\\n"); fclose(cf); } }
                if (hdf && hdl) { char key[32]; snprintf(key, sizeof key, ",%ld,", idx); char hl[8192]; snprintf(hl, sizeof hl, ",%s,", hdl); if (strstr(hl, key)) { fprintf(hdf, "%ld %ld %ld", idx, A, R0); for (int u = 0; u < n; u++) fprintf(hdf, " %ld", in[u]); fprintf(hdf, "\\n"); fflush(hdf); } }
                memset(&CA, 0, sizeof CA); CA.minv_c1 = CA.minv_any = -1; calen = 0; if (cabuf) cabuf[0] = 0;
                unk = 0; lnhit = 0; rareflag = 0; int ok = model(A, R0, in, n); tr++;
                {   /* agCA: one line per transition, then its events */
                    long k1 = n >= 1 ? in[0] : 0, k2 = n >= 2 ? in[1] : 0, mx = 0, mn = 1L << 60; for (int u = 0; u < n; u++) { if (in[u] > mx) mx = in[u]; if (in[u] < mn) mn = in[u]; }
                    long cp = k1 + 4 * k2 + 6 - 2 * ((long)n + R0);
                    printf("T %ld a=%ld r=%ld m=%d k1=%ld k2=%ld max=%ld min=%ld cp=%ld", idx, A, R0, n, k1, k2, mx, mn, cp);
                    if (ok) { printf(" -> a=%ld r=%ld m=%ld odd=", outa, outr, nout); int any = 0; for (long u = 0; u < nout; u++) if (outk[u] % 2) { printf("%s%ld@%ld/-%ld", any ? "," : "", outk[u], u, nout - u); any = 1; } if (!any) printf("-"); }
                    else printf(" -> UNKNOWN");
                    printf(" sw=%ld | r0=%ld r0odd=%ld r0h1=%ld r0h1odd=%ld r0h1c1=%ld minv1=%ld minv=%ld q0e=%ld mergeh=%ld mt1=%ld nest=%ld nestc1=%ld nestx1=%ld pin=%ld pih=%ld pie=%ld ncc=%ld q0hcc=%ld lnlt0=%ld lnstart=%ld arr=%ld arr0=%ld\\n",
                        sweeps, CA.r0, CA.r0odd, CA.r0h1, CA.r0h1odd, CA.r0h1c1, CA.minv_c1, CA.minv_any, CA.q0e, CA.mergeh, CA.mt1, CA.nest, CA.nestc1, CA.nestx1, CA.pin, CA.pih, CA.pie, CA.ncc, CA.q0hcc, CA.lnlt0, CA.lnstart, CA.arr, CA.arr0);
                    if (calog && calen) { char *p0 = cabuf; while (*p0) { char *e2 = strchr(p0, '\\n'); if (!e2) break; printf("E %ld %.*s\\n", idx, (int)(e2 - p0), p0); p0 = e2 + 1; } }
                    if (!ok) { printf("UH %ld %ld %ld", idx, A, R0); for (int u = 0; u < n; u++) printf(" %ld", in[u]); printf(" # %s\\n", unk); }
                    if (ok) { long omx = 0; for (long u = 0; u < nout; u++) if (outk[u] > omx) omx = outk[u]; if (omx >= BIGV / 4 || outa >= BIGV / 4) { printf("STOP overflow guard at transition %ld\\n", idx); fflush(stdout); break; } }
                    if (getenv("WINSTAT") && idx % atol(getenv("WINSTAT")) == 0) fprintf(stderr, "WIN idx=%ld nwin=%ld nroll=%ld nflat=%ld ncreate=%ld fr %ld %ld %ld %ld %ld\\n", idx, nwin, nroll, nflat, ncreate, fr[1], fr[2], fr[3], fr[4], fr[5]);
                    fflush(stdout);
                }''')
s = rep(s, '''                if (nout > MAXT / 2) break;''', '''                if (nout > MAXT / 2) { printf("STOP list longer than MAXT/2 at transition %ld\\n", TR0 + it); break; }''')
s = rep(s, '#include <stdint.h>', '#include <stdint.h>\n#include <time.h>')
open('agCA_orbit.c', 'w').write(s)
print('ok2')
