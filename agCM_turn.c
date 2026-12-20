/* agCM_turn.c (agent CM): macroscopic turning points of the head (hysteresis H cells).
 * ./_build/agCM_turn SPEC T0 T1 H : prints "t pos(rel. to leftmost visited) state width" at each macro turn in [T0,T1]. */
#include <stdio.h>
#include <stdlib.h>
#define N (1<<26)
static unsigned char tp[N];
int main(int c,char**v){
  const char*s=v[1]; int nw[6][2],mv[6][2],ns[6][2];
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*p=s+q*7+b*3;
    if(p[0]=='-'){ns[q][b]=-1;}else{nw[q][b]=p[0]-'0';mv[q][b]=p[1]=='R'?1:-1;ns[q][b]=p[2]-'A';}}
  long long T0=atoll(v[2]),T1=atoll(v[3]); int H=atoi(v[4]);
  long long pos=N/2,lo=pos,hi=pos; int st=0; int dir=1; long long ext=pos,extt=0; int exts=0;
  for(long long t=0;t<=T1;t++){
    int b=tp[pos]; int q=ns[st][b]; if(q<0){printf("HALT %lld\n",t);return 0;}
    tp[pos]=nw[st][b]; pos+=mv[st][b]; st=q; if(pos<lo)lo=pos; if(pos>hi)hi=pos;
    if(dir>0){ if(pos>ext){ext=pos;extt=t;exts=st;} else if(pos<ext-H){ if(t>=T0)printf("%lld R %lld %c %lld\n",extt,ext-lo,'A'+exts,hi-lo+1); dir=-1; ext=pos;extt=t;exts=st;} }
    else { if(pos<ext){ext=pos;extt=t;exts=st;} else if(pos>ext+H){ if(t>=T0)printf("%lld L %lld %c %lld\n",extt,ext-lo,'A'+exts,hi-lo+1); dir=1; ext=pos;extt=t;exts=st;} }
  }
  return 0;}
