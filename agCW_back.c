/* agCW_back.c (agent CW, 2026-12-20): backward local analysis of the halting transition.
 *
 * Patterns: (state, partial window of radius R around the head; cells 0, 1 or unknown).
 * A pattern P stands for every configuration whose state and cells agree with P on P's specified cells.
 *
 * Mode TREE:  agCW_back tree MACHINE DEPTH
 *   Exact backward tree from the halting pattern (halt state on the halt symbol), no truncation.
 *   A node at depth j = all configurations that halt in exactly j steps and whose j-step history stays inside the
 *   node's specified cells. Every configuration halting in exactly j steps matches exactly one node of depth j.
 *
 * Mode CLOSE: agCW_back close MACHINE WINFILE R MAXCELLS RK MAXPAT
 *   Candidate "forbidden events" K = (state q, read r, <= MAXCELLS other cells within radius RK) that never occur in the
 *   window table WINFILE (agCW_win output, radius 6), with (q,r) itself occurring; only minimal ones (no sub-pattern of K
 *   is also unobserved). For each K: backward closure of the halting pattern, truncated to radius R, stopped at patterns
 *   contained in K. CLOSED means: every configuration from which the machine halts is preceded, at some earlier time, by
 *   an occurrence of K, unless the start configuration itself lies in the closure (that is reported as INIT).
 *   Soundness: preimages are exact, truncation only enlarges patterns, and a pattern contained in K is an occurrence of K.
 *   So if CLOSED: (K never occurs on the orbit from blank) => the machine never halts.
 *   Also mode UNION: all minimal unobserved K at once (reports which were used as blockers).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static int wr[6][2], mv[6][2], nx[6][2];
static int hs = -1, hr = -1;

static int parse(const char *s) {
    if (strlen(s) != 41) return -1;
    for (int q = 0; q < 6; q++)
        for (int r = 0; r < 2; r++) {
            const char *p = s + q * 7 + r * 3;
            if (p[0] == '-') { nx[q][r] = -1; hs = q; hr = r; continue; }
            wr[q][r] = p[0] - '0';
            mv[q][r] = (p[1] == 'R') ? 1 : -1;
            nx[q][r] = p[2] - 'A';
        }
    return hs < 0 ? -1 : 0;
}

static int R, W;
static uint32_t FULL;
typedef struct { int s; uint32_t m, v; } Pat;

static void pstr(Pat p, char *buf) {
    int k = 0;
    int lo = W, hi = -1;
    for (int i = 0; i < W; i++) if ((p.m >> i) & 1) { if (i < lo) lo = i; if (i > hi) hi = i; }
    if (lo > R) lo = R;
    if (hi < R) hi = R;
    for (int i = lo; i <= hi; i++) {
        char c = ((p.m >> i) & 1) ? ('0' + ((p.v >> i) & 1)) : '.';
        if (i == R) { buf[k++] = '['; buf[k++] = 'A' + p.s; buf[k++] = c; buf[k++] = ']'; }
        else buf[k++] = c;
        if (i != hi) buf[k++] = ' ';
    }
    buf[k] = 0;
}

/* preimages of p; returns count */
static int preimages(Pat p, Pat *out, int *lab) {
    int n = 0;
    for (int q = 0; q < 6; q++)
        for (int r = 0; r < 2; r++) {
            if (nx[q][r] != p.s) continue;
            int d = mv[q][r];
            int idx = R - d;
            uint32_t b = 1u << idx;
            if ((p.m & b) && (((p.v >> idx) & 1) != (uint32_t)wr[q][r])) continue;
            uint32_t m = p.m | b, v = (p.v & ~b) | (r ? b : 0);
            if (d > 0) { m = (m << 1) & FULL; v = (v << 1) & FULL; }
            else { m >>= 1; v >>= 1; }
            out[n].s = q; out[n].m = m; out[n].v = v & m;
            lab[n] = q * 2 + r;
            n++;
        }
    return n;
}

/* ---------- hash set ---------- */
static uint64_t *hkeys; static uint64_t hcap, hcnt;
static uint64_t key(Pat p) { return 1ull | ((uint64_t)p.s << 1) | ((uint64_t)p.m << 4) | ((uint64_t)p.v << (4 + W)); }
static void hclear(uint64_t cap) { if (!hkeys || cap != hcap) { free(hkeys); hkeys = calloc(cap, 8); hcap = cap; } else memset(hkeys, 0, cap * 8); hcnt = 0; }
static int hins(uint64_t k) {
    uint64_t h = (k * 0x9E3779B97F4A7C15ull) >> 20;
    for (;;) {
        h &= hcap - 1;
        if (!hkeys[h]) { hkeys[h] = k; hcnt++; return 1; }
        if (hkeys[h] == k) return 0;
        h++;
    }
}

/* ---------- tree mode ---------- */
static void tree(int depth) {
    Pat *cur = malloc(sizeof(Pat) * 4000000), *nxt = malloc(sizeof(Pat) * 4000000);
    int *clab = malloc(sizeof(int) * 4000000), *nlab = malloc(sizeof(int) * 4000000);
    int nc = 1, nn;
    cur[0].s = hs; cur[0].m = 1u << R; cur[0].v = (uint32_t)hr << R; clab[0] = -1;
    char buf[256];
    for (int d = 0; d <= depth; d++) {
        printf("DEPTH %d nodes %d\n", d, nc);
        if (nc <= 40)
            for (int i = 0; i < nc; i++) { pstr(cur[i], buf); printf("  %s\n", buf); }
        if (d == depth) break;
        nn = 0;
        for (int i = 0; i < nc; i++) {
            Pat o[12]; int l[12];
            int k = preimages(cur[i], o, l);
            for (int j = 0; j < k; j++) { if (nn >= 4000000) break; nxt[nn] = o[j]; nlab[nn] = l[j]; nn++; }
        }
        Pat *t = cur; cur = nxt; nxt = t; int *tl = clab; clab = nlab; nlab = tl; nc = nn;
        if (nc == 0) { printf("DEPTH %d nodes 0 (backward tree finite)\n", d + 1); break; }
    }
}

/* ---------- window table ---------- */
#define WR 6
static uint64_t obs[6][2][1 << (2 * WR)];
static uint64_t ev[6][2];
static int load(const char *fn) {
    FILE *f = fopen(fn, "r");
    if (!f) return -1;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        int a, r; unsigned c; unsigned long long n;
        if (sscanf(line, "W %d %d %u %llu", &a, &r, &c, &n) == 4) { obs[a][r][c] += n; ev[a][r] += n; }
    }
    fclose(f);
    return 0;
}
/* number of observed head events matching pattern k (cells within radius WR) */
static uint64_t kcount(Pat k) {
    uint32_t cm = 0, cv = 0;
    int r = (k.v >> R) & 1;
    for (int o = -WR; o <= WR; o++) {
        if (!o) continue;
        int i = R + o;
        if (i < 0 || i >= W) continue;
        if (!((k.m >> i) & 1)) continue;
        int bit = o < 0 ? (o + WR) : (WR + o - 1);
        cm |= 1u << bit;
        if ((k.v >> i) & 1) cv |= 1u << bit;
    }
    uint64_t n = 0;
    for (uint32_t c = 0; c < (1u << (2 * WR)); c++)
        if ((c & cm) == cv) n += obs[k.s][r][c];
    return n;
}
/* K given in pattern coordinates (radius R >= RK). unobserved? */
static int unobserved(Pat k) {
    uint32_t cm = 0, cv = 0;
    int r = (k.v >> R) & 1;
    for (int o = -WR; o <= WR; o++) {
        if (!o) continue;
        int i = R + o;
        if (i < 0 || i >= W) continue;
        if (!((k.m >> i) & 1)) continue;
        int bit = o < 0 ? (o + WR) : (WR + o - 1);
        cm |= 1u << bit;
        if ((k.v >> i) & 1) cv |= 1u << bit;
    }
    for (uint32_t c = 0; c < (1u << (2 * WR)); c++)
        if (obs[k.s][r][c] && (c & cm) == cv) return 0;
    return 1;
}

static Pat *K; static int nK; static int *used;
static int inK(Pat p) {
    for (int i = 0; i < nK; i++)
        if (p.s == K[i].s && (p.m & K[i].m) == K[i].m && (p.v & K[i].m) == K[i].v) return i;
    return -1;
}

/* targets: the halting pattern by default; env TARGET = patterns separated by ';', e.g. "1 1 . [B0];[E0] . 1" */
static Pat tgt[64]; static int ntgt;
static void settargets(void) {
    const char *e = getenv("TARGET");
    ntgt = 0;
    if (!e || !*e) { tgt[0].s = hs; tgt[0].m = 1u << R; tgt[0].v = (uint32_t)hr << R; ntgt = 1; return; }
    char buf[1024]; strncpy(buf, e, 1023); buf[1023] = 0;
    char *save1;
    for (char *ps = strtok_r(buf, ";", &save1); ps; ps = strtok_r(0, ";", &save1)) {
        /* tokens */
        char *tok[64]; int nt = 0, hp = -1; char *save2;
        for (char *t = strtok_r(ps, " ", &save2); t; t = strtok_r(0, " ", &save2)) { if (t[0] == '[') hp = nt; tok[nt++] = t; }
        if (hp < 0) { fprintf(stderr, "bad target\n"); exit(1); }
        Pat p = { tok[hp][1] - 'A', 1u << R, (uint32_t)(tok[hp][2] - '0') << R };
        for (int i = 0; i < nt; i++) {
            if (i == hp || tok[i][0] == '.') continue;
            int idx = R + (i - hp);
            if (idx < 0 || idx >= W) { fprintf(stderr, "target too wide\n"); exit(1); }
            p.m |= 1u << idx; if (tok[i][0] == '1') p.v |= 1u << idx;
        }
        tgt[ntgt++] = p;
    }
}

/* returns 0 closed, 1 init reached, 2 too big */
static Pat *wl; static uint64_t maxpat;
static int closure(uint64_t *size, Pat *initwit) {
    hclear(1ull << 25);
    uint64_t head = 0, tail = 0;
    for (int i = 0; i < ntgt; i++) if (hins(key(tgt[i]))) wl[tail++] = tgt[i];
    while (head < tail) {
        Pat p = wl[head++];
        int ki = inK(p);
        if (ki >= 0) { used[ki]++; continue; }
        if (p.s == 0 && p.v == 0) { *size = tail; *initwit = p; return 1; }
        Pat o[12]; int l[12];
        int k = preimages(p, o, l);
        for (int j = 0; j < k; j++)
            if (hins(key(o[j]))) {
                if (tail >= maxpat) { *size = tail; return 2; }
                wl[tail++] = o[j];
            }
    }
    *size = tail;
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: see header\n"); return 1; }
    if (parse(argv[2])) { fprintf(stderr, "bad machine\n"); return 1; }
    if (!strcmp(argv[1], "tree")) {
        R = 15; W = 31; FULL = 0x7fffffffu;
        printf("M %s halt %c%d\n", argv[2], 'A' + hs, hr);
        tree(atoi(argv[3]));
        return 0;
    }
    int unionmode = !strcmp(argv[1], "union");
    if (argc < 8) { fprintf(stderr, "usage\n"); return 1; }
    if (load(argv[3])) { fprintf(stderr, "no winfile\n"); return 1; }
    R = atoi(argv[4]); W = 2 * R + 1; FULL = (W >= 32) ? 0xffffffffu : ((1u << W) - 1);
    int maxc = atoi(argv[5]), rk = atoi(argv[6]);
    maxpat = strtoull(argv[7], 0, 10);
    settargets();
    wl = malloc(sizeof(Pat) * maxpat);
    /* enumerate candidates */
    int noff = 2 * rk;
    int offs[32]; int t = 0;
    for (int o = -rk; o <= rk; o++) if (o) offs[t++] = o;
    Pat *cand = malloc(sizeof(Pat) * 2000000); int nc = 0;
    for (int q = 0; q < 6; q++)
        for (int r = 0; r < 2; r++) {
            if (nx[q][r] < 0 || ev[q][r] == 0) continue;
        if (getenv("NOTSELF")) { int skip = 0; for (int i = 0; i < ntgt; i++) if (tgt[i].s == q && ((tgt[i].v >> R) & 1) == (uint32_t)r) skip = 1; if (skip) continue; }
            for (uint32_t sub = 0; sub < (1u << noff); sub++) {
                if (__builtin_popcount(sub) > maxc) continue;
                int nb = __builtin_popcount(sub);
                for (uint32_t vals = 0; vals < (1u << nb); vals++) {
                    Pat k = { q, 1u << R, (uint32_t)r << R };
                    int bi = 0;
                    for (int i = 0; i < noff; i++)
                        if ((sub >> i) & 1) {
                            int idx = R + offs[i];
                            k.m |= 1u << idx;
                            if ((vals >> bi) & 1) k.v |= 1u << idx;
                            bi++;
                        }
                    if (!unobserved(k)) continue;
                    /* minimal: dropping any one non-head cell gives an observed pattern */
                    int minimal = 1;
                    for (int i = 0; i < W && minimal; i++) {
                        if (i == R || !((k.m >> i) & 1)) continue;
                        Pat k2 = k; k2.m &= ~(1u << i); k2.v &= k2.m;
                        if (unobserved(k2)) minimal = 0;
                    }
                    if (minimal) cand[nc++] = k;
                }
            }
        }
    printf("M %s halt %c%d R=%d maxcells=%d rk=%d candidates=%d\n", argv[2], 'A' + hs, hr, R, maxc, rk, nc);
    char buf[256];
    if (unionmode) {
        K = cand; nK = getenv("NOK") ? 0 : nc; used = calloc(nc + 1, sizeof(int));
        uint64_t sz; Pat w;
        int res = closure(&sz, &w);
        printf("UNION %s size %llu\n", res == 0 ? "CLOSED" : res == 1 ? "INIT" : "BIG", (unsigned long long)sz);
        if (res == 1) { pstr(w, buf); printf("  init witness %s\n", buf); }
        if (res == 0)
            for (int i = 0; i < nc; i++) if (used[i]) { pstr(cand[i], buf); printf("  used %-40s blocks %d  event %c%d count %llu\n", buf, used[i], 'A' + cand[i].s, (cand[i].v >> R) & 1, (unsigned long long)ev[cand[i].s][(cand[i].v >> R) & 1]); }
        return 0;
    }
    used = calloc(2, sizeof(int));
    /* exact tree nodes to depth TD (no truncation since TD <= R) */
    int TD = R < 10 ? R : 10;
    Pat *tn = malloc(sizeof(Pat) * 2000000); int *td = malloc(sizeof(int) * 2000000); int ntn = ntgt, lv0 = 0;
    for (int i = 0; i < ntgt; i++) { tn[i] = tgt[i]; td[i] = 0; }
    for (int d = 1; d <= TD; d++) {
        int lv1 = ntn;
        for (int i = lv0; i < lv1 && ntn < 1999980; i++) { Pat o[12]; int l[12]; int k = preimages(tn[i], o, l); for (int j = 0; j < k; j++) { tn[ntn] = o[j]; td[ntn] = d; ntn++; } }
        lv0 = lv1;
    }
    for (int i = 0; i < nc; i++) {
        K = &cand[i]; nK = 1; used[0] = 0;
        uint64_t sz; Pat w;
        int res = closure(&sz, &w);
        pstr(cand[i], buf);
        int r = (cand[i].v >> R) & 1;
        printf("K %-36s cells %d  event %c%d count %llu : %s size %llu blocks %d", buf, __builtin_popcount(cand[i].m) - 1,
               'A' + cand[i].s, r, (unsigned long long)ev[cand[i].s][r],
               res == 0 ? "CLOSED" : res == 1 ? "INIT" : "BIG", (unsigned long long)sz, used[0]);
        if (res == 1) { pstr(w, buf); printf("  wit %s", buf); }
        /* relation to the exact halting tree: smallest depth j with node <= K (node contained in K); EQ if equal */
        int gd = -1, eq = 0;
        for (int j = 0; j < ntn; j++)
            if (tn[j].s == cand[i].s && (tn[j].m & cand[i].m) == cand[i].m && (tn[j].v & cand[i].m) == cand[i].v) {
                if (gd < 0 || td[j] < gd) { gd = td[j]; eq = (tn[j].m == cand[i].m); }
                else if (td[j] == gd && tn[j].m == cand[i].m) eq = 1;
            }
        printf("  tree %s%d", eq ? "EQ" : "GEN", gd);
        /* nearest observed: drop one cell, count */
        uint64_t near = ~0ull;
        for (int b = 0; b < W; b++) {
            if (b == R || !((cand[i].m >> b) & 1)) continue;
            Pat k2 = cand[i]; k2.m &= ~(1u << b); k2.v &= k2.m;
            uint64_t n = kcount(k2); if (n < near) near = n;
        }
        printf("  near %llu", (unsigned long long)near);
        printf("\n");
        fflush(stdout);
    }
    return 0;
}
