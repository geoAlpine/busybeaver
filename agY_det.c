/* agY_det.c (agent Y, 2026-12-19): run a machine on a DETACHED tape window until the head leaves it.
 *   ./_build/agY_det SPEC LEFT STATE RIGHT [MAXSTEPS]
 * LEFT, RIGHT: cell strings ("-" = empty); the head reads the first cell of RIGHT.  Prints
 *   EXIT-L|EXIT-R|HALT|MAX steps  then the final window as LEFT STATE RIGHT (head reads first cell of RIGHT;
 *   on EXIT-L the head is on the unknown cell left of the window, shown as "?").
 * Strings may use the shorthand  (w)^k  e.g. "(001)^5" (no nesting); "." and " " are separators (ignored).  Any other character is a sentinel: reading it stops the run (SENTINEL).  env TRACE=1 prints every step. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *expand(const char *s) { static char buf[4][1 << 20]; static int u; char *o = buf[u++ & 3]; int n = 0;
  if (!strcmp(s, "-")) { o[0] = 0; return o; }
  for (int i = 0; s[i];) { if (s[i] == '(') { int j = i + 1; while (s[j] != ')') j++; int k = atoi(s + j + 2); for (int r = 0; r < k; r++) for (int q = i + 1; q < j; q++) o[n++] = s[q];
      i = j + 2; while (s[i] >= '0' && s[i] <= '9') i++; } else if (s[i] == '.' || s[i] == ' ') i++; else o[n++] = s[i++]; }
  o[n] = 0; return o; }
int main(int c, char **v) { const char *line = v[1]; char *L = expand(v[2]); int st = v[3][0] - 'A'; char *R = expand(v[4]); long long MX = c > 5 ? atoll(v[5]) : 100000000;
  int W[6][2], D[6][2], S[6][2], H[6][2];
  for (int s = 0; s < 6; s++) for (int k = 0; k < 2; k++) { const char *f = line + s * 7 + 3 * k; H[s][k] = f[0] == '-'; W[s][k] = H[s][k] ? 0 : f[0] - '0'; D[s][k] = f[1] == 'R' ? 1 : -1; S[s][k] = H[s][k] ? 0 : f[2] - 'A'; }
  int nl = strlen(L), nr = strlen(R), n = nl + nr; char *t = malloc(n + 1); memcpy(t, L, nl); memcpy(t + nl, R, nr);
  long p = nl; long long i; const char *why = "MAX";
  for (i = 0; i < MX; i++) { if (p < 0) { why = "EXIT-L"; break; } if (p >= n) { why = "EXIT-R"; break; }
    if (getenv("TRACE")) printf("%5lld %.*s %c %.*s\n", i, (int)p, t, 'A' + st, (int)(n - p), t + p);
    int x = t[p] - '0'; if (x < 0 || x > 1) { why = "SENTINEL"; break; } if (H[st][x]) { why = "HALT"; break; } t[p] = '0' + W[st][x]; p += D[st][x]; st = S[st][x]; }
  printf("%s %lld  ", why, i);
  if (p < 0) { printf("? %c %.*s\n", 'A' + st, n, t); }
  else if (p >= n) { printf("%.*s %c ?\n", n, t, 'A' + st); }
  else printf("%.*s %c %.*s\n", (int)p, t, 'A' + st, (int)(n - p), t + p);
}
