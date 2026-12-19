/* agBH_back.c -- agent BH. Backward induction search for machine #1.
 * Claim to prove: no configuration reachable from blank matches a target event E (head-relative pattern).
 * Proof by minimal counterexample: let t be the first time an event occurs.  Search all histories backward from the
 * event (partial tapes, cells 0/1/unknown).  A branch dies when (i) no transition can lead to it, or (ii) its
 * predecessor configuration surely matches an event (IH: no event before t).  If every branch dies within depth D,
 * the claim is [PROVEN] (finite exhaustive search; the initial blank configuration is checked: a branch whose state is A
 * with every known cell 0 is reported as "may be the start" and the claim is NOT proved).
 * Env EV = list of event numbers (e.g. "123"), D = depth.  Prints the number of open branches per depth. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define SZ 512
typedef struct { int q; int h; signed char c[SZ]; } Cfg;   /* c: -1 unknown */
/* events: state, offsets lo..hi relative to head, pattern string */
typedef struct { int q; int lo; const char *pat; } Ev;
static Ev evs[]={ {0,0,""}, {4,0,"011111"}, {1,0,"11111"}, {1,-1,"1111000"} };
static int use[8]; static long open_[4096]; static long starts=0, nodes=0; static int D; static long maxnodes;
static int surely(const Cfg *x, int e){ if(x->q!=evs[e].q) return 0; const char*p=evs[e].pat; int n=strlen(p);
  for(int i=0;i<n;i++){ int v=x->c[x->h+evs[e].lo+i]; if(v<0||v!=p[i]-'0') return 0; } return 1; }
static void dfs(Cfg *x, int depth){ nodes++; if(nodes>maxnodes) return;
  if(x->q==0){ int z=1; for(int i=0;i<SZ;i++) if(x->c[i]==1){ z=0; break; } if(z){ starts++; } }
  if(depth==D){ open_[depth]++; return; }
  int any=0;
  for(int p=0;p<6;p++) for(int a=0;a<2;a++){ if(Nx[p][a]!=x->q) continue; int d=M[p][a]; int h2=x->h-d;
    if(h2<2||h2>SZ-3){ open_[depth]++; continue; }
    int cur=x->c[h2]; if(cur>=0 && cur!=W[p][a]) continue;
    Cfg y=*x; y.q=p; y.h=h2; y.c[h2]=a;
    int bad=0; for(int e=1;e<4;e++) if(use[e]&&surely(&y,e)){ bad=1; break; } if(bad) continue;
    any=1; dfs(&y,depth+1); }
  (void)any; }
int main(void){ const char*ev=getenv("EV")?getenv("EV"):"123"; for(const char*s=ev;*s;s++) use[*s-'0']=1;
  D=getenv("D")?atoi(getenv("D")):40; maxnodes=getenv("MAXN")?atol(getenv("MAXN")):200000000L;
  for(int e=1;e<4;e++) if(use[e]){ memset(open_,0,sizeof open_); starts=0; nodes=0;
    Cfg x; x.q=evs[e].q; x.h=SZ/2; memset(x.c,-1,SZ); const char*p=evs[e].pat; for(int i=0;p[i];i++) x.c[x.h+evs[e].lo+i]=p[i]-'0';
    dfs(&x,0); long tot=0; for(int i=0;i<=D;i++) tot+=open_[i];
    printf("EV%d D=%d nodes %ld open-at-depth-D %ld (open incl. edge %ld) maybe-start %ld %s\n",e,D,nodes,open_[D],tot,starts,
      (tot==0&&starts==0&&nodes<=maxnodes)?"=> PROVEN (all branches die)":""); }
  return 0; }
