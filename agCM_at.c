/* agCM_at.c (agent CM): ./_build/agCM_at SPEC < times  : prints "t state headpos_abs lo_abs TAPE[lo..hi]"
 * at every time read from stdin (sorted).  Positions are absolute (start cell = 0); lo/hi = visited span. */
#include <stdio.h>
#include <stdlib.h>
#define N (1<<26)
static unsigned char tp[N];
int main(int c,char**v){
  const char*s=v[1]; int nw[6][2],mv[6][2],ns[6][2];
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*p=s+q*7+b*3;
    if(p[0]=='-'){ns[q][b]=-1;}else{nw[q][b]=p[0]-'0';mv[q][b]=p[1]=='R'?1:-1;ns[q][b]=p[2]-'A';}}
  long long pos=N/2,lo=pos,hi=pos,t=0,want; int st=0;
  while(scanf("%lld",&want)==1){
    while(t<want){int b=tp[pos]; int q=ns[st][b]; if(q<0){printf("HALT %lld\n",t);return 0;}
      tp[pos]=nw[st][b]; pos+=mv[st][b]; st=q; if(pos<lo)lo=pos; if(pos>hi)hi=pos; t++;}
    printf("%lld %c %lld %lld ",t,'A'+st,pos-N/2,lo-N/2); for(long long i=lo;i<=hi;i++)putchar('0'+tp[i]); putchar('\n');}
  return 0;}
