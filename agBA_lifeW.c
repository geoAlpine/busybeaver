/* agBA_lifeW.c -- the life automaton of agBA_lifeaut.c with a window of WN cells above the pair (cells 1..WN exact, 0/1/U)
 * instead of 5.  Excursions start at a right move from h = WN and return to WN in any state of ALLOWED (default ABCDF),
 * cells <= WN unchanged.  Danger offsets as before (Z at h=2, P3 at h=3, P1 at h=4 with cells 2,3 = 00).  Start: Lemma C (ii),
 * D at h = 4, cells 1..3 = 001, rest U.  Hash set of configurations.  env WN (5..20), ALLOWED, PATH=1 (print one path to danger). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static const char*SN="ABCDEF";
typedef unsigned long long u64;
static int WN; static int allowed[6];
/* encode: q (3 bits) h (5 bits) cells 2 bits each */
static u64 enc(int q,int h,const int*c){ u64 k=q; k=k*32+h; for(int i=1;i<=WN;i++) k=k*4+c[i]; return k; }
static void dec(u64 k,int*q,int*h,int*c){ for(int i=WN;i>=1;i--){ c[i]=k&3; k>>=2; } *h=k&31; k>>=5; *q=k; }
#define HS (1<<24)
static u64 *keys; static int *par; static char *used; static u64 *qu; static int *qidx; static long nq;
static long find(u64 k){ u64 x=k*0x9E3779B97F4A7C15ULL; long i=(x>>40)&(HS-1); while(used[i]&&keys[i]!=k) i=(i+1)&(HS-1); return i; }
static void add(u64 k,int parent){ long i=find(k); if(used[i]) return; used[i]=1; keys[i]=k; par[nq]=parent; qu[nq++]=k; }
int main(void){
  WN=atoi(getenv("WN")?getenv("WN"):"5"); const char*al=getenv("ALLOWED")?getenv("ALLOWED"):"ABCDF"; for(const char*p=al;*p;p++) allowed[strchr(SN,*p)-SN]=1;
  keys=malloc(sizeof(u64)*HS); used=calloc(HS,1); qu=malloc(sizeof(u64)*HS); par=malloc(sizeof(int)*HS);
  int c[32]; memset(c,0,sizeof c); for(int i=1;i<=WN;i++) c[i]=2; c[1]=0;c[2]=0;c[3]=1;
  add(enc(3,4,c),-1);
  long nZ=0,nP1=0,nP3=0,nH=0,nE=0,nX=0; long firstdanger=-1;
  for(long qi=0;qi<nq;qi++){
    int q,h; dec(qu[qi],&q,&h,c);
    for(int r=0;r<2;r++){ if(c[h]!=2&&c[h]!=r) continue;
      int d[32]; memcpy(d,c,sizeof d); d[h]=r;
      int dz=0;
      if((q==1||q==3)&&h==2&&r==0){nZ++;dz=1;}
      if(q==4&&h==3&&r==1){nP3++;dz=1;}
      if((q==0||q==4)&&h==4&&r==0&&d[2]==0&&d[3]==0){nP1++;dz=1;}
      if(dz){ if(firstdanger<0) firstdanger=qi; continue; }
      if(Nx[q][r]<0){nH++;continue;}
      d[h]=W[q][r]; int nh=h+M[q][r], nqs=Nx[q][r];
      if(nh==0){nE++;continue;}
      if(nh==WN+1){ nX++; for(int Y=0;Y<6;Y++) if(Y!=4&&allowed[Y]) add(enc(Y,WN,d),qi); continue; }
      add(enc(nqs,nh,d),qi);
    } }
  printf("WN=%d ALLOWED=%s: configs=%ld Z=%ld P1=%ld P3=%ld halts=%ld lifeEnds=%ld excursion-starts=%ld\n",WN,al,nq,nZ,nP1,nP3,nH,nE,nX);
  if(getenv("PATH_")&&firstdanger>=0){ long z=firstdanger; while(z>=0){ int q,h; dec(qu[z],&q,&h,c); printf("  %c h=%d ",SN[q],h); for(int i=1;i<=WN;i++) putchar("01U"[c[i]]); putchar('\n'); z=par[z]; } }
  return 0;
}
