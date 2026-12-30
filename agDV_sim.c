/* agDV_sim.c -- agent DV, 2026-12-31.  Plain-TM cross-check of rule REAL (agDV_real.rule) for n <= NMAX, m in 0..3,
 * with random cells as left and right context.  Start P(REAL,n,m) = E on b;  L = (00)^(n+m) 11 ;
 * R = 0 1111111 0101 0111 0 1 (1101)^(n+m).  Run the TM and count returns "E on b reading 0 with c(b+1..b+7)=1^7";
 * after 2^n - 1 such core cycles the tape must equal Q(REAL,n,m) with the contexts unchanged, and the head must stay
 * inside the window.  Usage: agDV_sim NMAX SEED */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
int M[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define T 4096
unsigned char tp[T], ex[T];
int put(unsigned char*a,int p,const char*w){ for(;*w;w++) a[p++]=*w-'0'; return p; }
int main(int argc,char**argv){
  int nmax=atoi(argv[1]); srand(atoi(argv[2])); int fails=0;
  for(int n=0;n<=nmax;n++) for(int m=0;m<=3;m++){
    for(int i=0;i<T;i++) tp[i]=ex[i]=rand()&1;
    int b=1200, p;
    p=b-2*(n+m)-2; for(int i=0;i<n+m;i++) p=put(tp,p,"00"); put(tp,p,"11");
    p=b; p=put(tp,p,"0111111101010111"); p=put(tp,p,"01"); for(int i=0;i<n+m;i++) p=put(tp,p,"1101");
    int wl=b-2*(n+m)-2, wr=p-1;
    memcpy(ex,tp,T);
    p=b-2*(n+m)-2; for(int i=0;i<m;i++) p=put(ex,p,"00"); for(int i=0;i<n;i++) p=put(ex,p,"11"); put(ex,p,"11");
    p=b; p=put(ex,p,"0111111101010111"); p=put(ex,p,"01"); for(int i=0;i<n;i++) p=put(ex,p,"0101"); for(int i=0;i<m;i++) p=put(ex,p,"1101");
    long need=(1L<<n)-1, got=0, t=0; int h=b,s=4, out=0;
    while(got<need){
      int r=tp[h]; tp[h]=W[s][r]; h+=M[s][r]; s=N[s][r]; t++;
      if(h<wl||h>wr){out=1;break;}
      if(s==4&&h==b&&tp[b]==0){ int ok=1; for(int i=1;i<=7;i++) if(!tp[b+i]) ok=0; if(ok) got++; }
    }
    int eq = !out && memcmp(tp,ex,T)==0 && h==b && s==4;
    if(!eq) fails++;
    printf("n=%2d m=%d cycles=%ld steps=%ld %s\n",n,m,got,t,eq?"OK":"FAIL");
  }
  printf("%s\n",fails?"SOME FAIL":"all OK");
  return fails!=0;
}
