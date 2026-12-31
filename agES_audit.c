/* agES_audit.c (agent ES, 2026-12-31): plain-TM audit of AGEM's EM-2 and EM-3 for F06.
 * F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC.  Plain transition table, no M06 rules used.
 * mode 0: orbit from blank tape, MAXT steps.   mode 1: random tapes (TRIALS trials, LEN cells, density P%, MAXS steps each).
 * Round = steps from one E0 step to the next.  An END/CH round = start rule + D-part + TURN + ER.
 * EM-2 check at every TURN (vs a snapshot taken when the start rule has finished); EM-3 check at every E0 with (SW).
 * usage: agES_audit 0 MAXT          agES_audit 1 TRIALS LEN P MAXS SEED
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static const int WR[6][2] = {{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2] = {{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2] = {{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
enum {A,B,C,D,E,F};
enum {T_NONE=0,T_END=1,T_CH0=2,T_CH1=3};

#define TS (1<<22)
#define ORG (1<<21)
static uint8_t tape[TS];
static int64_t lastr[TS];   /* round of last visit */
static int64_t dvis[TS];    /* round in which D (D-part) stood on the cell */
typedef struct { int x, ys, y0; int8_t type, hasD, turned; } Meta;
static Meta *meta; static int64_t nmeta;
#define RING 4096
#define W 1024
static uint8_t snap[RING][W+8]; static int64_t snaptag[RING]; static int snaplo[RING];

static int64_t r = 0, rstart = 1;
/* counters */
static long long em2_turns, em2_empty, em2_bad, em2_skip, em2_bad_o_ys, em2_bad_del, em2_bad_vis;
static long long sw_events, sw_badtype, sw_bad_land, sw_110100, sw_110110, sw_110110_bad, sw_110110_nosnap;
static long long caseh[16][4];   /* [case][0 = all, 1 = prefix 1101, 2 = c(e+6)=0 with prefix 1101, 3 = c(e+4)=1] */
static long long sw_bad_first, e0_events, nsw_1101x0;
static long long ch0e5_c4[2], ch0e5_c3[2];
static int verbose = 0;

static const char *cname[16] = {"1:ys>=e+7","2:ys=e+6","3:END x=e+6","4:END x=e+5","5:END x=e+4","5':END other",
  "6:CH0 x=e+5","6:CH0 x=e+6","6:CH0 other","7:CH1 b=e+5","7:CH1 b=e+4","7:CH1 b<=e+3","7:CH1 other","?", "", ""};

static void take_snap(int64_t rr, int ys) {
  int s = rr % RING; snaptag[s] = rr; int lo = ys - W + 4; snaplo[s] = lo;
  memcpy(snap[s], tape + lo, W);
}
static int snapval(int64_t rr, int p, int *ok) {
  int s = rr % RING; if (snaptag[s] != rr) { *ok = 0; return 0; }
  int k = p - snaplo[s]; if (k < 0 || k >= W) { *ok = 0; return 0; } return snap[s][k];
}

static void em2_check(int y0) {   /* called when D reads 0 with 0 on the left, before TURN */
  Meta *m = &meta[r]; int ys = m->ys; int ok = 1; em2_turns++;
  if (y0 == ys) em2_empty++;
  if (ys - y0 > W - 16) { em2_skip++; return; }
  int bad = 0;
  for (int p = y0 + 1; p < ys; p++) { int v = snapval(r, p + 1, &ok); if (!ok) { em2_skip++; return; } if (tape[p] != v) bad = 1; }
  if (y0 < ys) { if (tape[ys] != 1) { em2_bad_o_ys++; bad = 1; } if (snapval(r, y0 + 1, &ok) != 1) { em2_bad_del++; bad = 1; } }
  if (tape[y0] != 0 || snapval(r, y0, &ok) != 0) bad = 1;
  for (int p = y0 + 1; p <= ys; p++) if (snapval(r, p, &ok) == 0 && dvis[p] != r) { em2_bad_vis++; bad = 1; }
  for (int p = ys + 1; p < ys + 4; p++) if (tape[p] != snapval(r, p, &ok)) bad = 1;
  for (int p = y0 - 1; p > y0 - 8 && p > ys - W + 5; p--) if (tape[p] != snapval(r, p, &ok)) bad = 1;
  if (bad) em2_bad++;
}

static void em3_check(int e) {
  e0_events++;
  int64_t R = lastr[e + 1];
  if (R < rstart) return;
  for (int j = 2; j <= 6; j++) if (lastr[e + j] != R) return;
  sw_events++;
  Meta *m = &meta[R];
  if (m->type == T_NONE || !m->hasD) { sw_badtype++; return; }
  if (R + 1 <= r && meta[R + 1].x > e) sw_bad_land++;   /* the E landing of round R must be <= e */
  int c[7]; for (int j = 1; j <= 6; j++) c[j] = tape[e + j];
  int pre = (c[1] == 1 && c[2] == 1 && c[3] == 0 && c[4] == 1);
  int cs;
  if (m->ys >= e + 7) cs = 0; else if (m->ys == e + 6) cs = 1;
  else if (m->type == T_END) cs = (m->x == e + 6) ? 2 : (m->x == e + 5) ? 3 : (m->x == e + 4) ? 4 : 5;
  else if (m->type == T_CH0) cs = (m->x == e + 5) ? 6 : (m->x == e + 6) ? 7 : 8;
  else cs = (m->ys == e + 5) ? 9 : (m->ys == e + 4) ? 10 : (m->ys <= e + 3) ? 11 : 12;
  caseh[cs][0]++; if (pre) { caseh[cs][1]++; if (c[6] == 0) caseh[cs][2]++; }
  if (c[4] == 1) caseh[cs][3]++;
  if (cs == 6) { ch0e5_c4[c[4]]++; ch0e5_c3[c[3]]++; }
  if (pre && c[6] == 0) {
    nsw_1101x0++;
    if (c[5] == 0) { sw_110100++; if (verbose) printf("X110100 e=%d R=%lld type=%d x=%d ys=%d\n", e - ORG, (long long)R, m->type, m->x - ORG, m->ys - ORG); }
    else {
      sw_110110++;
      if (m->ys < e + 7) { sw_110110_bad++; if (R == rstart) sw_bad_first++;
        if (verbose) printf("X110110 e=%d R-rstart=%lld type=%d x-e=%d ys-e=%d\n", e - ORG, (long long)(R - rstart), m->type, m->x - e, m->ys - e); }
      else { int ok = 1; int pat[6] = {1,1,0,1,1,0};
        for (int j = 0; j < 6; j++) { int v = snapval(R, e + 2 + j, &ok); if (!ok) break; if (v != pat[j]) { sw_110110_bad++; break; } }
        if (!ok) sw_110110_nosnap++; }
    }
  }
}

/* run from current tape/head/state for up to maxs steps; returns 1 on halt */
static int pos, st;
static int run(long long maxs, int lo, int hi) {
  int64_t cnt = 0; int8_t phase = 0;   /* phase: 1 = D-part active in round r */
  for (long long t = 0; t < maxs; t++) {
    if (pos < lo || pos > hi) return 2;
    int b = tape[pos];
    if (st == E && b == 0) {
      em3_check(pos);
      r++; if (r >= nmeta) { fprintf(stderr, "meta overflow\n"); exit(1); }
      meta[r].x = pos; meta[r].ys = 0; meta[r].y0 = 0; meta[r].type = T_NONE; meta[r].hasD = 0; meta[r].turned = 0;
      cnt = 0; phase = 0;
    }
    if (st == D && phase == 1 && b == 0 && tape[pos - 1] == 0 && !meta[r].turned) { meta[r].turned = 1; meta[r].y0 = pos; em2_check(pos); phase = 2; }
    if (st == D && phase == 1) dvis[pos] = r;
    lastr[pos] = r;
    if (st == F && b == 0) return 1;
    /* classify the start rule */
    if (cnt == 1 && st == C) meta[r].type = b ? -1 : -2;            /* C1: CAS/BNC/END, C0: CH */
    else if (cnt == 2 && meta[r].type == -1) meta[r].type = (st == A && b == 1) ? T_END : T_NONE;
    else if (cnt == 3 && meta[r].type == -2) meta[r].type = (st == C && b == 1) ? T_CH0 : T_CH1;
    tape[pos] = WR[st][b]; int ns = NX[st][b]; pos += MV[st][b]; st = ns; cnt++;
    if (st == D && phase == 0 && (meta[r].type == T_CH0 || meta[r].type == T_CH1 || (meta[r].type == T_END && cnt == 5))) {
      phase = 1; meta[r].hasD = 1; meta[r].ys = pos; take_snap(r, pos);
    }
  }
  return 0;
}

static void report(void) {
  printf("E0 events %lld\n", e0_events);
  printf("EM-2: turns %lld (empty phases y0=ys: %lld), checked bad %lld [o(ys)!=1: %lld, i(y0+1)!=1: %lld, unvisited 0: %lld], skipped %lld\n",
         em2_turns, em2_empty, em2_bad, em2_bad_o_ys, em2_bad_del, em2_bad_vis, em2_skip);
  printf("EM-3: (SW) events %lld, last round not END/CH %lld, landing > e %lld\n", sw_events, sw_badtype, sw_bad_land);
  printf("      1101?0 under SW %lld: 110100 %lld, 110110 %lld (bad %lld, of which first round of a trial %lld, no snapshot %lld)\n", nsw_1101x0, sw_110100, sw_110110, sw_110110_bad, sw_bad_first, sw_110110_nosnap);
  for (int i = 0; i < 13; i++) if (caseh[i][0]) printf("  case %-14s all %10lld  prefix1101 %9lld  1101?0 %8lld  c(e+4)=1 %10lld\n", cname[i], caseh[i][0], caseh[i][1], caseh[i][2], caseh[i][3]);
  printf("  CH0 x=e+5: c(e+4)=0 %lld, c(e+4)=1 %lld; c(e+3)=0 %lld, c(e+3)=1 %lld\n", ch0e5_c4[0], ch0e5_c4[1], ch0e5_c3[0], ch0e5_c3[1]);
}

int main(int argc, char **argv) {
  int mode = atoi(argv[1]);
  verbose = getenv("VERB") != NULL;
  if (mode == 0) {
    long long maxt = atoll(argv[2]);
    nmeta = maxt / 5 + 1000; meta = calloc(nmeta, sizeof(Meta));
    pos = ORG; st = A; int h = run(maxt, 16, TS - 16);
    printf("orbit maxt %lld halt %d rounds %lld\n", maxt, h, (long long)r);
    report();
  } else {
    long long trials = atoll(argv[2]); int len = atoi(argv[3]); int P = atoi(argv[4]); long long maxs = atoll(argv[5]);
    srand48(atol(argv[6]));
    nmeta = 1LL << 25; meta = calloc(nmeta, sizeof(Meta));
    long long halts = 0, outs = 0;
    for (long long tr = 0; tr < trials; tr++) {
      int lo = ORG - 4000, hi = ORG + 4000;
      memset(tape + lo - 8, 0, hi - lo + 16);
      int p = P ? P : 20 + (int)(drand48() * 60);
      for (int i = 0; i < len; i++) tape[ORG - len / 2 + i] = drand48() * 100 < p;
      pos = ORG + (int)(drand48() * len / 2) - len / 4;
      st = drand48() < 0.5 ? E : D; if (st == E) tape[pos] = 0;
      rstart = r + 1;
      if (r > nmeta - 2 * maxs) { fprintf(stderr, "meta full at trial %lld\n", tr); break; }
      int h = run(maxs, lo, hi); if (h == 1) halts++; if (h == 2) outs++;
    }
    printf("random trials %lld len %d P %d maxs %lld: halts %lld out %lld rounds %lld\n", trials, len, P, maxs, halts, outs, (long long)r);
    report();
  }
  return 0;
}
