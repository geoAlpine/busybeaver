/* agCX_lstar.c (agent CX, 2026-12-20): check the left-side invariant L* = WALK & FAR & G2 of AGCX_2026-12-20.md on a run of
 * F09's table (cluster alpha), at every step.
 *   WALK: at every B0 step at q whose left is `1 0^z 1^k` with k >= 1 (the 1 exists), (z mod 4, k) is in the allowed set
 *         (3,odd) (0,even) (3,even>=4) (0,odd>=3) (2,k=1) (1,k=2).
 *   FAR : at every KK_j step (C reads 0 at p with cells p-j-1..p-1 = 1 0^j, j >= 1), the rightmost counted 0-run whose right
 *         1 is at or left of x = p-j-1 (if any) has length = 3 (mod 4).
 * PAIR lines also say whether u's window is still intact and counted at t ("counted") or not ("gone").
 *   G2  : every KK_2 step is the end of a walk (previous step D1) of length >= 4.
 * It also checks (H2), (H3), (S) directly, records the first step of each failure, and tallies consecutive KK steps (u,t)
 * where u created a window of length != 3 (mod 4): "PAIR route_u j_u%4 k_u -> route_t".
 * Routes: a = after D1 (walk ended with C), b = D0,B0,C0 (walk ended with D), g = F0,B0,C0, o = other.
 * STOPFIRST=2: stop at the first failure other than FAR.
 * usage: START_STATE=X [TAPE='..[0]..'] agCX_lstar N [STOPFIRST]
 * The table is fixed (F09). Output: counts, first failure steps, and STOP line if STOPFIRST=1 and some check fails. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2]={{1,1},{1,1},{1,1},{0,0},{1,0},{1,0}};
static const int MV[6][2]={{1,1},{-1,-1},{1,-1},{-1,-1},{-1,1},{-1,0}};
static const int NS[6][2]={{1,0},{2,4},{0,3},{1,2},{5,4},{1,-1}};
#define S (1L<<27)
static unsigned char *tp; static long lo;
static long long first[8]; static const char*NM[8]={"WALK","FAR","G2","H2","H3","S","HALT",""};
static long long cntW[4][4]; static long long nKK[4], nKK2[4];
#define PK 64
static char pk[PK][40]; static long long pc[PK]; static int npk=0;
static void pair(const char*s){ for(int i=0;i<npk;i++) if(!strcmp(pk[i],s)){pc[i]++;return;} if(npk<PK){strcpy(pk[npk],s);pc[npk++]=1;} }
int main(int c,char**v){ long long N=atoll(v[1]); int STOP=c>2?atoi(v[2]):0;
 tp=calloc(2*S,1); long p=S; lo=S; const char*ss=getenv("START_STATE"); int st=ss?ss[0]-'A':0;
 const char*T=getenv("TAPE"); if(T){ long x=S; for(const char*q=T;*q;q++){ if(*q=='['){p=x;continue;} if(*q==']')continue; tp[x++]=*q-'0'; } }
 for(int i=0;i<8;i++)first[i]=-1;
 int h1=-1,h2=-1; long long walk=0,walkD0=0; long long i;
 long lastX=0; int lastBad=0; char lastRoute=0; int lastJ=0; long long lastK=-1; int havelast=0;
 long long nB=0; int nfar=0; int SHOWF=getenv("SHOWF")?atoi(getenv("SHOWF")):0;
 for(i=0;i<N;i++){ int b=tp[p]; if(p<lo)lo=p; int bad=-1;
  /* WALK, H3 */
  if(st==1&&b==0){ long y=p-1; long k=0; while(y>=lo&&tp[y]==1){k++;y--;} long z=0; while(y>=lo&&tp[y]==0){z++;y--;}
   if(k>=1&&y>=lo&&z>=1){ nB++; int zm=z&3; int ok= (zm==3&&(k&1)) || (zm==0&&!(k&1)) || (zm==3&&!(k&1)&&k>=4) || (zm==0&&(k&1)&&k>=3) || (zm==2&&k==1) || (zm==1&&k==2);
     cntW[zm][k>3?3:k]++; if(!ok){ if(first[0]<0)first[0]=i; bad=0; }
     if(z==5&&!(k&1)&&k>=4){ if(first[4]<0)first[4]=i; bad=4; } } }
  /* KK steps: FAR, G2, H2, S */
  if(st==2&&b==0&&tp[p-1]==0){ long y=p-1; int j=0; while(y>=lo&&tp[y]==0){j++;y--;}
   if(y>=lo){ long x=y; char rt; long long kk=-1;
    if(h1==3*2+1){rt='a';kk=walk;} else if(h1==1*2+0&&h2==3*2+0){rt='b';kk=walkD0;} else if(h1==1*2+0&&h2==5*2+0) rt='g'; else rt='o';
    int ri=rt=='a'?0:rt=='b'?1:rt=='g'?2:3; nKK[ri]++;
    /* FAR */
    long w=x; while(w>=lo&&tp[w]==1)w--; long m=0; while(w>=lo&&tp[w]==0){m++;w--;}
    if(w>=lo&&m>=1&&(m&3)!=3){ if(first[1]<0)first[1]=i; bad=1; if(nfar++<SHOWF){ printf("FARFAIL step %lld route %c j=%d m=%ld:",i,rt,j,m); for(long q=w-3;q<=p+6;q++){ if(q==p)putchar('['); putchar(tp[q]?'1':'.'); if(q==p)putchar(']'); } printf("\n"); } }
    /* pairs */
    if(havelast&&lastBad){ int intact=(tp[lastX]==1&&tp[lastX+lastJ+1]==1&&lastX+lastJ+1<=p-1); for(long q=lastX+1;q<=lastX+lastJ&&intact;q++) if(tp[q]) intact=0;
      char s[40]; sprintf(s,"%c j%%4=%d k=%lld -> %c %s",lastRoute,lastJ&3,lastK>5?-1:lastK,rt,intact?"counted":"gone"); pair(s); }
    havelast=1; lastX=x; lastBad=((j&3)!=3); lastRoute=rt; lastJ=j; lastK=kk;
    if(j==2){ nKK2[ri]++; if(!(rt=='a'&&kk>=4)){ if(first[2]<0)first[2]=i; bad=2; }
      int stdR=(tp[p+1]==0&&tp[p+2]==1&&tp[p+3]==0); int lft=(tp[p-8]==1&&tp[p-7]==0&&tp[p-6]==0&&tp[p-5]==0&&tp[p-4]==0);
      if(!stdR||lft){ if(first[3]<0)first[3]=i; bad=3; } }
    if(j==1){ if(!(tp[p+1]==1&&tp[p+2]==0&&tp[p+3]==1&&tp[p+4]==0)){ if(first[5]<0)first[5]=i; bad=5; } }
   } }
  if(bad>=0&&STOP&&!(STOP==2&&bad==1)){ printf("STOP %s at step %lld\n",NM[bad],i); break; }
  int code=st*2+b;
  if(code==2*2+1||code==3*2+1){ if(!(h1==2*2+1||h1==3*2+1)) walk=0; walk++; }
  if(code==3*2+0) walkD0=walk;
  if(NS[st][b]<0){ if(first[6]<0)first[6]=i; printf("HALT at %lld\n",i); break; }
  tp[p]=WR[st][b]; p+=MV[st][b]; h2=h1; h1=code; st=NS[st][b];
  if(p<16||p>2*S-16){ printf("OUT\n"); break; } }
 printf("steps %lld walkstarts %lld KK routes a/b/g/o %lld %lld %lld %lld KK2 routes %lld %lld %lld %lld\n",i,nB,nKK[0],nKK[1],nKK[2],nKK[3],nKK2[0],nKK2[1],nKK2[2],nKK2[3]);
 printf("first failures:"); for(int q=0;q<7;q++) printf(" %s %lld",NM[q],first[q]); printf("\n");
 printf("walk classes (z%%4: k=1/2/>=3):"); for(int a=0;a<4;a++){ printf(" z%d:",a); for(int b=1;b<4;b++) printf("%s%lld",b>1?"/":"",cntW[a][b]); } printf("\n");
 for(int q=0;q<npk;q++) printf("PAIR %s : %lld\n",pk[q],pc[q]);
 return 0; }
