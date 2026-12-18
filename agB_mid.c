/* agB_mid.c: middle zone of each tape after T0: strip the longest prefix accepted by DFA L and the longest
 * suffix whose reverse... (suffix accepted by DFA R read forward from the suffix start). Print the middle as
 * runs with long runs abstracted: 1^k (k>=6) -> 1^+, (10)^k k>=4 -> (10)+, (100)^k -> (100)+, (110)^k -> (110)+.
 * Output one line per distinct shape with count.   ./agB_mid SPEC LDFA RDFA N T0 EVERY */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { int m; int *acc; int (*d)[2]; } Dfa;
static Dfa load(const char *f) { Dfa D; FILE *F = fopen(f, "r"); if (fscanf(F, "%d", &D.m) != 1) exit(2); static char line[1 << 16]; if (!fgets(line, sizeof line, F) || !fgets(line, sizeof line, F)) exit(2);
  D.acc = calloc(D.m, sizeof(int)); char *p = line; for (;;) { char *e; long x = strtol(p, &e, 10); if (e == p) break; D.acc[x] = 1; p = e; }
  D.d = malloc(sizeof(int[2]) * D.m); for (int i = 0; i < D.m; i++) if (fscanf(F, "%d %d", &D.d[i][0], &D.d[i][1]) != 2) exit(2); fclose(F); return D; }
#define MAXS 200000
static char *shapes[MAXS]; static long counts[MAXS]; static int ns;
int main(int c, char **v) {
  const char *s = v[1]; Dfa L = load(v[2]), R = load(v[3]); long long N = atoll(v[4]), T0 = atoll(v[5]), EV = atoll(v[6]);
  int W[6][2], M[6][2], X[6][2], H[6][2];
  for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *t = s + 7 * f + 3 * b; H[f][b] = t[0] == '-'; if (!H[f][b]) { W[f][b] = t[0] - '0'; M[f][b] = t[1] == 'R' ? 1 : -1; X[f][b] = t[2] - 'A'; } }
  long S = 1 << 20; unsigned char *t = calloc(2 * S, 1); long p = S, lo = S, hi = S; int st = 0; char buf[1 << 16];
  for (long long i = 0; i <= N; i++) {
    if (i >= T0 && (i - T0) % EV == 0) {
      long a = lo, b = hi; while (a <= b && !t[a]) a++; while (b >= a && !t[b]) b--;
      /* longest accepted prefix */
      int q = 0; long pre = a - 1; for (long u = a; u <= b; u++) { q = L.d[q][t[u]]; if (L.acc[q]) pre = u; }
      /* longest suffix accepted by R, scanning start positions from the left end of the remainder */
      long suf = b + 1;
      for (long st2 = pre + 1; st2 <= b; st2++) { int r = 0; for (long u = st2; u <= b; u++) r = R.d[r][t[u]]; if (R.acc[r]) { suf = st2; break; } }
      int len = 0; long u = pre + 1;
      while (u < suf) {
        long e = u; int k = 0;
        #define REP(pat, pl) { k = 0; e = u; while (e + pl <= suf && !memcmp(t + e, pat, pl)) { e += pl; k++; } }
        static const unsigned char p10[] = {1,0}, p100[] = {1,0,0}, p110[] = {1,1,0};
        REP(p10, 2); if (k >= 4) { len += sprintf(buf + len, "(10)+"); u = e; continue; }
        REP(p100, 3); if (k >= 3) { len += sprintf(buf + len, "(100)+"); u = e; continue; }
        REP(p110, 3); if (k >= 3) { len += sprintf(buf + len, "(110)+"); u = e; continue; }
        e = u; while (e < suf && t[e] == t[u]) e++;
        if (t[u] == 1 && e - u >= 6) len += sprintf(buf + len, "1+"); else for (long w = u; w < e; w++) buf[len++] = '0' + t[w];
        u = e; if (len > 60000) break;
      }
      buf[len] = 0;
      int j; for (j = 0; j < ns; j++) if (!strcmp(shapes[j], buf)) break;
      if (j == ns && ns < MAXS) { shapes[ns] = strdup(buf); counts[ns++] = 0; }
      if (j < MAXS) counts[j]++;
    }
    if (i == N) break;
    int x = t[p]; if (H[st][x]) { printf("HALT\n"); return 1; }
    t[p] = W[st][x]; p += M[st][x]; st = X[st][x]; if (p < lo) lo = p; if (p > hi) hi = p;
  }
  for (int j = 0; j < ns; j++) printf("%8ld %s\n", counts[j], shapes[j]);
  return 0;
}
