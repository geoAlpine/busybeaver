/* agCD_turnchk.c (2026-12-20, agent CD): random check of the general tau1 turn (AGCD):
   A 1000 | H(2e) H(0) C(2f+1) t_1..t_j E1(0)$  ->  A | 111 (011)^(2f+2) 101 img(t_1)..img(t_j) (1101)^(2e+1) $
   with the head never left of the 1000's first cell before; img(C(2k)) = (101)^(2k) 1101.  argv: trials seed maxe maxf maxj maxk [tau2]; tau2=1: A 1000 | H(2e) H(0) H(2f+2) C(2q+1) t_1..t_j E1(0)$ -> A | 111 (011)^(2f+4) 101 img(C(2q)) img(t_1)..img(t_j) (1101)^(2e) $ (e >= 1) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *tbl="1RB0LC1LA0RD1LB1LF0LA0RE1RD0RA1LD---";
#define N (1<<22)
static char t[N], ex[N];
static unsigned long long rs; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return (unsigned)(rs>>11); }
static int put(char *b,int p,const char *w,int r){ for(int i=0;i<r;i++){ memcpy(b+p,w,strlen(w)); p+=strlen(w);} return p; }
int main(int c,char**v){ long T=atol(v[1]); rs=atoll(v[2])*2654435761ULL+1; int me=atoi(v[3]),mf=atoi(v[4]),mj=atoi(v[5]),mk=atoi(v[6]);
 long ok=0,bad=0; int base=N/4; int t2 = c>7 ? atoi(v[7]) : 0;
 for(long tr=0;tr<T;tr++){ int e=rnd()%(me+1); if(t2&&e==0)e=1; int q2=rnd()%(mk+1); int f=rnd()%(mf+1), j=rnd()%(mj+1); int ks[64]; for(int i=0;i<j;i++) ks[i]=(rnd()%3==0)?0:rnd()%(mk+1);
  memset(t,'0',N); memset(ex,'0',N); int p=base-4; memcpy(t+p,"1000",4); p=base;
  p=put(t,p,"011",2*e); p=put(t,p,"0",1); p=put(t,p,"0",1);
  if(t2){ p=put(t,p,"011",2*f+2); p=put(t,p,"0",1); p=put(t,p,"011",2*q2+1); p=put(t,p,"0111",1);} else { p=put(t,p,"011",2*f+1); p=put(t,p,"0111",1);}
  for(int i=0;i<j;i++){ p=put(t,p,"011",2*ks[i]); p=put(t,p,"0111",1);} p=put(t,p,"01",1); int tend=p;
  int q=base-4; q=put(ex,q,"111",1); q=put(ex,q,"011",2*f+2+2*t2); q=put(ex,q,"101",1);
  if(t2){ q=put(ex,q,"101",2*q2); q=put(ex,q,"1101",1);}
  for(int i=0;i<j;i++){ q=put(ex,q,"101",2*ks[i]); q=put(ex,q,"1101",1);} q=put(ex,q,"1101",2*e+1-t2); int eend=q;
  int h=base, st=0; long s=0; int good=0;
  while(s<200000000){ if(h==base-4 && st==0){ good=1; break; } if(h<base-4) break;
   int b=t[h]-'0'; const char*E=tbl+st*6+b*3; if(E[0]=='-') break; t[h]=E[0]; h+=E[1]=='R'?1:-1; st=E[2]-'A'; s++; }
  int hi = tend>eend?tend:eend; hi+=16;
  if(good && !memcmp(t+base-4,ex+base-4,hi-(base-4))) ok++; else { bad++; if(bad<5){ printf("MISMATCH e=%d f=%d j=%d:",e,f,j); for(int i=0;i<j;i++)printf(" %d",ks[i]); printf(" good=%d s=%ld\n",good,s);} }
 }
 printf("trials %ld  match %ld  mismatch %ld\n",T,ok,bad); return 0; }
