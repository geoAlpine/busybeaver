/* agAZ_dump.c: machine #1 from the blank tape; prints the configuration (Lt | state read | Rt) at sampled times.
 * env T (steps), EVERY (sample period), FROM (first step to print).  Output: t state lt rt (lt bottom..top, rt top..bottom). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *SPEC="1RB0LC_1LA0RD_1LB1LF_0LA0RE_1RD0RA_1LD---";
#define N (1<<24)
static unsigned char tp[N];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"100000"), EV=atoll(getenv("EVERY")?getenv("EVERY"):"1000"), FR=atoll(getenv("FROM")?getenv("FROM"):"0");
  int W[6][2],M[6][2],X[6][2],Hh[6][2];
  for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*s=SPEC+7*f+3*b; if(s[0]=='-'){Hh[f][b]=1;continue;} Hh[f][b]=0;W[f][b]=s[0]-'0';M[f][b]=s[1]=='R'?1:-1;X[f][b]=s[2]-'A';}
  long h=N/2, lo=h, hi=h; int st=0;
  for(long long t=0;t<T;t++){
    if(t>=FR && t%EV==0){
      long a=lo,b=hi; while(a<h && !tp[a]) a++; while(b>h && !tp[b]) b--;
      printf("%lld %c%d ",t,'A'+st,tp[h]);
      for(long i=a;i<h;i++) putchar('0'+tp[i]); putchar(' '); putchar('|');
      for(long i=h+1;i<=b;i++) putchar('0'+tp[i]); putchar('\n');
    }
    int r=tp[h]; if(Hh[st][r]){printf("HALT %lld\n",t);return 0;}
    tp[h]=W[st][r]; h+=M[st][r]; st=X[st][r]; if(h<lo)lo=h; if(h>hi)hi=h;
    if(h<2||h>N-2){printf("OOB\n");return 1;}
  }
  return 0;
}
