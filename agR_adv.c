/* agR_adv.c (agent R, 2026-12-19): candidate 4 epoch map on adversarial inputs.
   Same map as agR_queue.c. Start from U with a chosen digit list (bottom first) and j = bitlen(U) + 8.
   Runs while the head (the bits it reads or changes) stays inside the starting digits (so the result depends only on them),
   and reports the longest run of consecutive epochs whose appended top digit is odd, counted from the first epoch.
   usage: agR_adv rand TRIALS LEN MAXDIG SEED      random digit lists, prints the best run and its list
          agR_adv list d0 d1 d2 ...                 one list, prints the epochs
          agR_adv climb ITER LEN MAXDIG SEED        hill climbing on the run length */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NB (1<<22)
static unsigned char b[NB], qb[1<<16];
static int verbose=0; static long used=NB-9;
/* returns the odd run from the start; *epochs = epochs simulated inside the input */
static long run(const int *D, int nd, long maxep, long *epochs){
  memset(b,0,used+8); used=0; long pos=0, top=-1; for(int i=0;i<nd;i++){ pos+=D[i]; b[pos]=1; top=pos; pos++; } used=pos;
  long base=0; long j=top+1+8; long limit=top; /* the head must stay below the original top bit */
  long oddrun=0; int broken=0; *epochs=0;
  for(long e=0;e<maxep;e++){
    long p=base, prev=base-1; int L=-1, nl=0; long g[4096];
    for(;;){ while(p<=top&&!b[p]) p++; if(p>top) break; g[nl++]=p-prev-1; prev=p; p++; if(g[nl-1]%2==0){L=nl-1;break;} if(nl>4000) return oddrun; }
    if(L<0){ if(verbose) printf("all odd at epoch %ld\n",e); return oddrun; }
    if(prev>=limit) return oddrun;
    long qn=0, sh=0; memset(qb,0,sizeof qb);
    for(int l=0;l<=L;l++){ long gg=g[l]; long n= gg%2? (5*gg+1)/2 : 5*gg/2; long i=gg; while(i<qn&&qb[i]){qb[i]=0;i++;} qb[i]=1; if(i+1>qn)qn=i+1;
      if(qn+n+2>=(1<<16)) return oddrun; memmove(qb+n+2,qb,qn); memset(qb,0,n+2); qn+=n+2; i=n; while(!qb[i]){qb[i]=1;i++;} qb[i]=0; while(qn>0&&!qb[qn-1]) qn--; sh+=n+2; }
    base=prev+1; long vlen= top>=base? top-base+1:0;
    if(vlen<=qn+1) return oddrun;
    long P=base+qn; while(!b[P]) P++; if(P>=limit) return oddrun; /* the change reaches the original top: stop */
    long br=0; for(long i=0;i<=P-base;i++){ int x=b[base+i]-(i<qn?qb[i]:0)-br; br=x<0; b[base+i]=x&1; }
    long ot=top; long nt=base+j+sh; if(nt+4>=NB) return oddrun; b[nt]=1; top=nt; if(nt>used) used=nt; long gnew=top-ot-1; j=j+sh+1;
    if(verbose) printf("epoch %ld: stop chain",e), ({for(int l=0;l<=L;l++) printf(" %ld",g[l]);}), printf("  new top digit %ld\n",gnew);
    (*epochs)++;
    if(!broken){ if(gnew%2) oddrun++; else broken=1; }
    if(base>=limit) return oddrun;
  }
  return oddrun; }
int main(int c,char**v){
  static int D[200000]; long ep;
  if(!strcmp(v[1],"list")){ int nd=0; for(int i=2;i<c;i++) D[nd++]=atoi(v[i]); verbose=1; long r=run(D,nd,1000000,&ep); printf("odd run %ld, epochs inside input %ld\n",r,ep); return 0; }
  long T=atol(v[2]); int LEN=atoi(v[3]), MD=atoi(v[4]); srand(atoi(v[5]));
  if(!strcmp(v[1],"rand")){ long best=-1; static int B[200000];
    for(long t=0;t<T;t++){ for(int i=0;i<LEN;i++) D[i]=rand()%(MD+1); long r=run(D,LEN,1000000,&ep); if(r>best){best=r; memcpy(B,D,sizeof(int)*LEN); printf("trial %ld: odd run %ld (epochs inside %ld)\n",t,r,ep); fflush(stdout);} }
    printf("best %ld:",best); for(int i=0;i<LEN&&i<80;i++) printf(" %d",B[i]); printf("\n"); return 0; }
  if(!strcmp(v[1],"climb")){ for(int i=0;i<LEN;i++) D[i]=rand()%(MD+1); long cur=run(D,LEN,1000000,&ep);
    for(long t=0;t<T;t++){ int k=rand()%LEN, old=D[k]; D[k]=rand()%(MD+1); long r=run(D,LEN,1000000,&ep); if(r>=cur){ if(r>cur){printf("iter %ld: odd run %ld\n",t,r); fflush(stdout);} cur=r; } else D[k]=old; }
    printf("final %ld:",cur); for(int i=0;i<LEN&&i<120;i++) printf(" %d",D[i]); printf("\n"); return 0; }
  return 0; }
