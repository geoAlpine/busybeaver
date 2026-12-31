/* agEM_hs.c (agent EM, 2026-12-31): segment backward reasoning ("halting segment" style) for F06 from the (H') window.
 * Segment = cells [e-L, e+R] (W = L+R+1 cells).  Abstract node: the segment cells over {0,1,?}, and the head either inside
 * (position, state) or outside on the left / right (state forgotten).  Over-approximation of the real history of the segment:
 *   - inside node (p, q): predecessors by the inverse of every table transition (q0, r) -> (w, d, q):
 *       p0 = p - d inside: needs cell[p0] in {w, ?}; predecessor has cell[p0] = r, head (p0, q0);
 *       p0 outside: the head entered the segment by this step: predecessor = outside node on that side, same cells.
 *   - outside node on side s: predecessor = the exit step: head inside at the boundary cell b of side s, any transition
 *       (q0, r) whose move goes out through side s, writing w: needs cell[b] in {w, ?}; predecessor (b, q0) with cell[b] = r.
 *   - an outside node whose cells are all 0/? may be the segment before it was ever visited (blank): INITIAL.
 *   - an inside node in state A with all cells 0/? may be the start of the run (t = 0): INITIAL.
 * If the backward closure of the start set contains no INITIAL node, no configuration of the orbit from the blank tape has
 * the start pattern at any position: every real history of the segment is a path in this graph ending at an INITIAL node.
 * Usage: agEM_hs L R MODE MAXNODES  (MODE 0: E|0 110100 at e, 1: E|0 110110, 3: both, 2: F|0 halting)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static const int TW[6][2] = {{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int TD[6][2] = {{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int TN[6][2] = {{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static int W;
/* key: cells 2 bits each (0,1,2=?) in bits 0..2W-1, pos+1 (0..W+1) 6 bits, state 3 bits (7 = outside) */
typedef uint64_t K;
static K mk(const unsigned char *c, int pos, int q) { K k = 0; for (int i = 0; i < W; i++) k |= (K)c[i] << (2*i); k |= (K)(pos + 1) << 54; k |= (K)q << 61; return k; }
static void unk(K k, unsigned char *c, int *pos, int *q) { for (int i = 0; i < W; i++) c[i] = (k >> (2*i)) & 3; *pos = (int)((k >> 54) & 63) - 1; *q = (int)(k >> 61); }
static K *ht; static size_t hcap, hn; static K *queue; static size_t qh, qt, QCAP; static long *parent;
static int ins(K k) { size_t i = (k * 0x9E3779B97F4A7C15ULL) >> 20 & (hcap - 1); K kk = k + 1;
  while (ht[i]) { if (ht[i] == kk) return 0; i = (i + 1) & (hcap - 1); } ht[i] = kk; hn++; return 1; }
static void add(const unsigned char *c, int pos, int q, long par) { K k = mk(c, pos, q); if (!ins(k)) return;
  if (qt >= QCAP) { printf("QUEUE FULL nodes=%zu\n", hn); exit(2); } parent[qt] = par; queue[qt++] = k; }
static void show(size_t i) { unsigned char c[64]; int pos, q; unk(queue[i], c, &pos, &q);
  printf("  pos=%d q=%c cells=", pos, q == 7 ? '-' : 'A' + q); for (int j = 0; j < W; j++) putchar(c[j] == 2 ? '?' : '0' + c[j]); putchar('\n'); }
int main(int argc, char **argv) {
  int L = atoi(argv[1]), R = atoi(argv[2]), mode = atoi(argv[3]); QCAP = atol(argv[4]); W = L + R + 1;
  if (W > 27) { printf("W too big\n"); return 1; }
  hcap = 1; while (hcap < QCAP * 2) hcap <<= 1; ht = calloc(hcap, sizeof(K)); queue = malloc(QCAP * sizeof(K)); parent = malloc(QCAP * sizeof(long));
  unsigned char c[64]; const char *pats[2] = { "110100", "110110" };
  for (int v = 0; v < 2; v++) {
    if (mode == 2) { if (v) break; memset(c, 2, W); c[L] = 0; add(c, L, 5, -1); continue; }
    if (mode != 3 && v != mode) continue;
    memset(c, 2, W); c[L] = 0; for (int i = 0; i < 6; i++) c[L+1+i] = pats[v][i] - '0'; add(c, L, 4, -1); }
  long initial = 0;
  while (qh < qt) {
    size_t me = qh; K k = queue[qh++]; int pos, q; unk(k, c, &pos, &q);
    int blankc = 1; for (int i = 0; i < W; i++) if (c[i] == 1) { blankc = 0; break; }
    if (q == 7) {
      if (blankc) { initial++; if (initial <= 3) { printf("INITIAL (outside, blank-consistent):\n"); for (size_t j = me; ; j = parent[j]) { show(j); if (parent[j] < 0) break; } } }
      int side = pos < 0 ? 0 : 1, b = side ? W - 1 : 0, dir = side ? 1 : -1;
      for (int q0 = 0; q0 < 6; q0++) for (int r = 0; r < 2; r++) { if (TN[q0][r] < 0 || TD[q0][r] != dir) continue;
        if (c[b] != 2 && c[b] != TW[q0][r]) continue; unsigned char d[64]; memcpy(d, c, W); d[b] = r; add(d, b, q0, me); }
    } else {
      if (q == 0 && blankc) { initial++; if (initial <= 3) { printf("INITIAL (start, state A):\n"); for (size_t j = me; ; j = parent[j]) { show(j); if (parent[j] < 0) break; } } }
      for (int q0 = 0; q0 < 6; q0++) for (int r = 0; r < 2; r++) { if (TN[q0][r] != q) continue;
        int p0 = pos - TD[q0][r];
        if (p0 < 0 || p0 >= W) { add(c, p0 < 0 ? -1 : W, 7, me); continue; }
        if (c[p0] != 2 && c[p0] != TW[q0][r]) continue; unsigned char d[64]; memcpy(d, c, W); d[p0] = r; add(d, p0, q0, me); }
    }
    if (initial > 3) break;
  }
  printf("L=%d R=%d mode=%d closure=%zu initial=%ld %s\n", L, R, mode, hn, initial, initial ? "FAIL" : (qh == qt ? "CLOSED: start pattern unreachable" : "?"));
  return 0; }
