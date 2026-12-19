/* agAK_birth.c (agent AK): census of BIRTHS of levels.  At every r=1 round start, L is parsed as in agAH_pure (separators, runs,
 * junctions 3 / 20 / 02).  A birth = the number of junctions grew by exactly 1 since the previous r=1 round start.  The new level is
 * the part between the new top junction u and the old top junction d (the old J1).  If it is a single run h (pure) we record
 * c = (h + phi(d) + [u=02]) mod 3, phi(3)=1 phi(20)=2 phi(02)=0; otherwise "nonpure" with the number of separators in between.
 * Also records the deep unit (last 4 tokens above the old J1) in the round before.
 * modes: orbit ROUNDS seed  |  synth N K AMAX BLO BHI NLEV ROUNDS rngseed
 *   synth: level-1 counter of K groups 0 1^a X 1^b with a in 1..AMAX, b in BLO..BHI, X in {2,4}; J1 in {3,20,02} (attached as in
 *   agAH_death); NLEV pure levels h in [10^6, 10^6+999] with random junctions; bottom phase random of the 7; run ROUNDS rounds.
 *   cc -O2 -o _build/agAK_birth agAK_birth.c */
#include "agAH_core.h"
static ll tv[1<<20], tc[1<<20]; static ll S_[1<<20], Rn[1<<20]; static int ns;
static void build(int n){ ns=0; Rn[0]=0; for(int i=0;i<n;i++){ if(tv[i]==1) Rn[ns]+=tc[i]; else { S_[ns]=tv[i]; ns++; Rn[ns]=0; } } }
static int jp[1<<16], jq[1<<16], jt[1<<16]; static int nj;
static void junc(void){ nj=0; for(int i=0;i<ns;i++){ if(S_[i]==3){ jp[nj]=jq[nj]=i; jt[nj]=1; nj++; }
      else if(i+1<ns && Rn[i+1]==0 && ((S_[i]==2&&S_[i+1]==0)||(S_[i]==0&&S_[i+1]==2))){ jp[nj]=i; jq[nj]=i+1; jt[nj]=(S_[i]==2)?2:3; nj++; i++; } } }
static int phi(int d){ return d==1?1:(d==2?2:0); }
static const char *JN[]={"?","3","20","02"};
static ll bottomb; static ll cnt[4][4][3], nonpure, births, halts, exK; static int verbose;
static char prevdeep[512];
static void deepstr(char*o){ /* tokens just above first junction */ o[0]=0; if(nj==0) return; int s=jp[0]; int st=s-3<0?0:s-3; char*p=o;
  for(int k=st;k<s;k++){ p+=sprintf(p," [%lld]%lld",Rn[k],S_[k]); } p+=sprintf(p," [%lld]%s",Rn[s],JN[jt[0]]); }
static int pnj=-1, pJ1=0;
static void observe(ll round, int tag){ int n=ltok(tv,tc,1<<20); build(n); junc();
  if(pnj>=0 && nj==pnj+1){ births++;
    if(jp[1]==jq[0]+1){ ll h=Rn[jq[0]+1]; int u=jt[0], d=jt[1]; int c=(int)((h+phi(d)+(u==3))%3); if(nj>=3) cnt[u][d][c]++; else bottomb++;
      if(verbose) printf("BIRTH round %lld tag %d: h=%lld %s/%s c=%d nj=%d (old J1 %s) prev deep:%s\n",round,tag,h,JN[u],JN[d],c,nj,JN[pJ1],prevdeep); }
    else { nonpure++; if(verbose) printf("BIRTH round %lld tag %d: nonpure (%d separators) prev deep:%s\n",round,tag,jp[1]-jq[0]-1,prevdeep); } }
  pnj=nj; pJ1=nj?jt[0]:0; deepstr(prevdeep); }
static void report(void){ printf("births %lld (pure %lld [born touching the bottom %lld], nonpure %lld); halts %lld; runs with K exception %lld\n",births,births-nonpure,bottomb,nonpure,halts,exK);
  for(int u=1;u<4;u++) for(int d=1;d<4;d++) if(cnt[u][d][0]+cnt[u][d][1]+cnt[u][d][2]) printf("  u=%s d=%s: c0 %lld c1 %lld c2 %lld\n",JN[u],JN[d],cnt[u][d][0],cnt[u][d][1],cnt[u][d][2]);
  ll t[3]={0}; for(int u=1;u<4;u++) for(int d=1;d<4;d++) for(int c=0;c<3;c++) t[c]+=cnt[u][d][c]; printf("  total: c0 %lld c1 %lld c2 %lld\n",t[0],t[1],t[2]); }
int main(int argc,char**argv){ verbose=getenv("V")!=NULL;
  if(!strcmp(argv[1],"orbit")){ ll N=atoll(argv[2]); int seed=atoi(argv[3]); qinit(seed); init_from_env(); ll r=0;
    while(r<N){ if(qstep()){ printf("HALT %lld\n",r); halts++; break; } if(qev){ r++; if(qev==2) observe(r,0); } } report(); return 0; }
  ll N=atoll(argv[2]); int K=atoi(argv[3]); int AMAX=atoi(argv[4]); ll BLO=atoll(argv[5]), BHI=atoll(argv[6]); int NL=atoi(argv[7]); ll RD=atoll(argv[8]); srand(atoi(argv[9]));
  static const char *betas[]={"32","202","03","0","","2","02"};
  for(ll it=0;it<N;it++){ static ll v[1<<16], c[1<<16]; int n=0;
    #define PP(d,k) do{ ll _k=(k); if(_k>0){ if((d)==1 && n && v[n-1]==1) c[n-1]+=_k; else { v[n]=(d); c[n]=_k; n++; } } }while(0)
    PP(0,1); for(int i=0;i<K;i++){ if(i) PP(0,1); PP(1,1+rand()%AMAX); PP(rand()%2?4:2,1); PP(1,BLO+rand()%(BHI-BLO+1)); }
    int j=rand()%3; ll h1=BLO+rand()%(BHI-BLO+1); if(j==0){ PP(0,1); PP(1,h1); PP(3,1); } else if(j==1){ PP(0,1); PP(1,h1); PP(2,1); PP(0,1); } else { PP(1,h1); PP(0,1); PP(2,1); }
    for(int l=0;l<NL;l++){ PP(1,1000000+rand()%1000); if(l==NL-1) break; int jj=rand()%3; if(jj==0) PP(3,1); else if(jj==1){ PP(2,1); PP(0,1); } else { PP(0,1); PP(2,1); } }
    for(const char*p=betas[rand()%7];*p;p++) PP(*p-'0',1);
    qn=0; QL=0; sn=0; setL(v,c,n); spush(1); QM=1; ll ka=Ka,kb=Kb,kc=Kc; pnj=-1;
    ll rd=0; while(rd<RD){ if(qstep()){ halts++; break; } if(qev){ rd++; if(qev==2) observe(rd,(int)it); } }
    if(Ka!=ka||Kb!=kb||Kc!=kc) exK++; }
  report(); return 0; }
