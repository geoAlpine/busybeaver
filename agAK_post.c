/* agAK_post.c (agent AK): post-death study.  Runs the orbit of `seed` to round R0, sets the K-th pure level from the bottom
 * (as agAH_mod) to V, then runs ROUNDS more rounds and prints, whenever it changes (at r=1 round starts), the junction count,
 * the pure-level list (h, u/d, c, inner flag) and the bottom part (raw tokens below the junction NB-th from the top, at most 30)
 * and K exception counters.  At the end prints the full raw L (compressed groups) if FULL=1.
 * usage: agAK_post seed R0 K V ROUNDS     cc -O2 -o _build/agAK_post agAK_post.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static ll S_[1<<20], Rn[1<<20], Sidx[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; Sidx[ns]=i; ns++; Rn[ns]=0; } } }
static int jp[1<<16], jq[1<<16], jt[1<<16]; static int nj; static const char *JN[]={"?","3","20","02"};
static void junc(void){ nj=0; for(int i=0;i<ns;i++){ if(S_[i]==3){ jp[nj]=jq[nj]=i; jt[nj]=1; nj++; }
      else if(i+1<ns && Rn[i+1]==0 && ((S_[i]==2&&S_[i+1]==0)||(S_[i]==0&&S_[i+1]==2))){ jp[nj]=i; jq[nj]=i+1; jt[nj]=(S_[i]==2)?2:3; nj++; i++; } } }
static int phi(int d){ return d==1?1:(d==2?2:0); }
static char cur[1<<16], prv[1<<16];
static void desc(char*o){ o+=sprintf(o,"nj=%d",nj);
  for(int t=nj-2;t>=0;t--) if(jp[t+1]==jq[t]+1){ ll h=Rn[jq[t]+1]; int u=jt[t], d=jt[t+1]; o+=sprintf(o," [h=%lld %s/%s c=%lld%s]",h,JN[u],JN[d],(h+phi(d)+(u==3))%3,t+1<nj-1?"":" bot"); }
    else o+=sprintf(o," [nonpure %d seps]",jp[t+1]-jq[t]-1);
  /* raw below first junction, at most 30 sep */
  o+=sprintf(o," || below J1:"); if(nj){ int s=jp[0]; for(int k=s;k<ns && k<s+30;k++){ if(Rn[k]&&k>s) o+=sprintf(o," 1^%lld",Rn[k]); o+=sprintf(o," %lld",S_[k]); } if(ns<s+30 && Rn[ns]) o+=sprintf(o," 1^%lld",Rn[ns]); }
  /* counter: number of separators above J1 */
  o+=sprintf(o," || seps above J1 %d", nj?jp[0]:ns); }
int main(int argc,char**argv){ int seed=atoi(argv[1]); ll R0=atoll(argv[2]); int K=atoi(argv[3]); ll V=atoll(argv[4]); ll NR=atoll(argv[5]);
  qinit(seed); ll rounds=0; while(rounds<R0){ if(qstep()){ printf("HALT early\n"); return 0; } if(qev) rounds++; }
  int n=ltok(tv,tc,1<<20); build(n); junc();
  if(K>0){ int cnt=0, done=0; for(int t=nj-2;t>=0 && !done;t--){ if(jp[t+1]==jq[t]+1){ cnt++; if(cnt==K){ int ti=Sidx[jq[t]]+1; ll old=Rn[jq[t]+1];
        printf("set level %d (h=%lld %s/%s) to %lld\n",K,old,JN[jt[t]],JN[jt[t+1]],V); tc[ti]=V; setL(tv,tc,n); done=1; } } }
    if(!done){ printf("no such level\n"); return 1; } }
  ll r2=0; ll ka=Ka,kb=Kb,kc=Kc;
  while(r2<NR){ if(qstep()){ printf("HALT after %lld rounds (K-a %lld K-b %lld K-c %lld)\n",r2,Ka-ka,Kb-kb,Kc-kc); return 0; }
    if(qev){ r2++; if(qev==2){ n=ltok(tv,tc,1<<20); build(n); junc(); desc(cur); if(strcmp(cur,prv)){ printf("%lld Ka%lld Kb%lld Kc%lld %s\n",r2,Ka-ka,Kb-kb,Kc-kc,cur); strcpy(prv,cur);} } } }
  printf("OK %lld rounds, no halt (exceptions K-a %lld K-b %lld K-c %lld)\n",NR,Ka-ka,Kb-kb,Kc-kc);
  if(getenv("FULL")){ n=ltok(tv,tc,1<<20); printL(stdout,tv,tc,n); printf("\n"); } return 0; }
