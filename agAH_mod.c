/* agAH_mod.c (agent AH): run the orbit of `seed` to round R0, then set the run of the K-th pure-run level counted from the
 * bottom (as agAH_pure) to V, and continue for ROUNDS more rounds (or until HALT / K-a/K-b/K-c).  Prints the pure-level list
 * when it changes (with PRINT=1) and the final outcome.  usage: agAH_mod seed R0 K V ROUNDS */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static ll S_[1<<20], Rn[1<<20], Sidx[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; Sidx[ns]=i; ns++; Rn[ns]=0; } } }
static int jp[1<<16], jq[1<<16], jt[1<<16]; static int nj; static const char *JN[]={"?","3","20","02"};
static void junc(void){ nj=0; for(int i=0;i<ns;i++){ if(S_[i]==3){ jp[nj]=jq[nj]=i; jt[nj]=1; nj++; }
      else if(i+1<ns && Rn[i+1]==0 && ((S_[i]==2&&S_[i+1]==0)||(S_[i]==0&&S_[i+1]==2))){ jp[nj]=i; jq[nj]=i+1; jt[nj]=(S_[i]==2)?2:3; nj++; i++; } } }
static char cur[1<<16], prv[1<<16];
int main(int argc,char**argv){ int seed=atoi(argv[1]); ll R0=atoll(argv[2]); int K=atoi(argv[3]); ll V=atoll(argv[4]); ll NR=atoll(argv[5]); int pr=getenv("PRINT")!=NULL;
  qinit(seed); ll rounds=0; while(rounds<R0){ if(qstep()){ printf("HALT early\n"); return 0; } if(qev) rounds++; }
  int n=ltok(tv,tc,1<<20); build(n); junc();
  int cnt=0, done=0; for(int t=nj-2;t>=0 && !done;t--){ if(jp[t+1]==jq[t]+1){ cnt++; if(cnt==K){ /* run between sep jq[t] and jp[t+1] */
        int ti=Sidx[jq[t]]+1; ll old=Rn[jq[t]+1]; int u=jt[t], d=jt[t+1];
        printf("set level %d (h=%lld %s/%s) to %lld; c old %lld new %lld\n",K,old,JN[u],JN[d],V,(old+(d==1?1:d==2?2:0)+(u==3))%3,(V+(d==1?1:d==2?2:0)+(u==3))%3);
        if(old==0||V==0){ printf("refuse zero\n"); return 1; }
        tc[ti]=V; setL(tv,tc,n); done=1; } } }
  if(!done){ printf("no such level\n"); return 1; }
  ll r2=0; ll ka=Ka,kb=Kb,kc=Kc;
  while(r2<NR){ if(qstep()){ printf("HALT after %lld rounds\n",r2); return 0; } if(!getenv("NOEXC") && (Ka!=ka||Kb!=kb||Kc!=kc)){ printf("EXCEPTION K-a %lld K-b %lld K-c %lld after %lld rounds\n",Ka-ka,Kb-kb,Kc-kc,r2); return 0; }
    if(qev){ r2++; if(pr){ n=ltok(tv,tc,1<<20); build(n); junc(); char*o=cur; o+=sprintf(o,"nj=%d",nj);
        for(int t=nj-2;t>=0;t--) if(jp[t+1]==jq[t]+1){ ll h=Rn[jq[t]+1]; int u=jt[t], d=jt[t+1]; o+=sprintf(o," [h=%lld %s/%s]",h,JN[u],JN[d]); }
        if(strcmp(cur,prv)||getenv("RAW")){ printf("%lld r=%d %s",r2,qev-1,cur); if(getenv("RAW")){ int st=n>40?n-40:0; printf(" ::"); printL(stdout,tv+st,tc+st,n-st);} printf("\n"); strcpy(prv,cur);} } } }
  printf("OK %lld rounds, no halt (exceptions K-a %lld K-b %lld K-c %lld)\n",NR,Ka-ka,Kb-kb,Kc-kc); return 0; }
