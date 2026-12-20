/* agCM_sim.c (agent CM): simulator for 1RB1RF_1LC0RB_1RD0LC_1LE1RA_0RC1LB_---1RE (or any SPEC).
 * ./_build/agCM_sim SPEC T NSNAP   : run T steps from blank, print the tape (bounded nonzero span)
 * at NSNAP geometrically spaced times and at the end.  Format: "t head_offset state width TAPE". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define N (1<<26)
static unsigned char tp[N];
int main(int c,char**v){
  if(c<4){fprintf(stderr,"usage\n");return 2;}
  const char*s=v[1]; int nw[6][2],mv[6][2],ns[6][2];
  for(int q=0;q<6;q++)for(int b=0;b<2;b++){const char*p=s+q*7+b*3;
    if(p[0]=='-'){ns[q][b]=-1;nw[q][b]=1;mv[q][b]=1;}else{nw[q][b]=p[0]-'0';mv[q][b]=p[1]=='R'?1:-1;ns[q][b]=p[2]-'A';}}
  long long T=atoll(v[2]); int ns_=atoi(v[3]);
  long long pos=N/2,lo=pos,hi=pos; int st=0; double nxt=1000; long long t;
  for(t=0;t<T;t++){
    if(ns_>0 && t>=(long long)nxt){ nxt*=pow((double)T/1000.0,1.0/ns_);
      long long a=lo,b=hi; while(a<b&&!tp[a])a++; while(b>a&&!tp[b])b--;
      printf("%lld %lld %c %lld ",t,pos-a,'A'+st,b-a+1); for(long long i=a;i<=b;i++)putchar('0'+tp[i]); putchar('\n');}
    int b=tp[pos]; int q=ns[st][b]; if(q<0){printf("HALT %lld\n",t);return 0;}
    tp[pos]=nw[st][b]; pos+=mv[st][b]; st=q; if(pos<lo)lo=pos; if(pos>hi)hi=pos;
    if(pos<2||pos>N-3){printf("OVF %lld\n",t);return 1;}
  }
  long long a=lo,b=hi; while(a<b&&!tp[a])a++; while(b>a&&!tp[b])b--;
  printf("%lld %lld %c %lld ",t,pos-a,'A'+st,b-a+1); for(long long i=a;i<=b;i++)putchar('0'+tp[i]); putchar('\n');
  return 0;}
