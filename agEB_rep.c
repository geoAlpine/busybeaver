/* agEB_rep.c (EB): plain F06 run on a fixed tape; report the first E0 whose right 6 cells match 1101?0, and whether the
   head ever left [lo,hi) (lo = start of U, hi = end of the upper region).  Usage: rep U REGION TAIL */
#include <stdio.h>
#include <string.h>
int Wr[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}}; int Mv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}}; int Nx[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(int c,char**v){ static char t[4000]; memset(t,'0',4000); int lo=1000; int p=lo; strcpy(t+p,v[1]); p+=strlen(v[1]); int rs=p; memcpy(t+p,v[2],strlen(v[2])); p+=strlen(v[2]); int hi=p; memcpy(t+p,v[3],strlen(v[3]));
  t[p+strlen(v[3])]='0'; int h=rs, st=4;
  for(long s=0;s<100000;s++){ if(h<lo||h>=hi){ printf("head left [U,region] at step %ld pos %d state %c\n",s,h-rs,"ABCDEF"[st]); return 0; }
    int r=t[h]-'0'; if(st==4&&r==0){ char*w=t+h+1; if(w[0]=='1'&&w[1]=='1'&&w[2]=='0'&&w[3]=='1'&&w[5]=='0'){ printf("H' pattern: E0 at region cell %d (step %ld), cells %.6s, region end at cell %d\n",h-rs,s,w,hi-rs); printf("tape U|region|tail: %.*s | %.*s | %.12s\n",rs-lo,t+lo,hi-rs,t+rs,t+hi); return 0; } }
    if(st==5&&r==0){printf("halt\n");return 0;} t[h]='0'+Wr[st][r]; h+=Mv[st][r]; st=Nx[st][r]; } printf("none\n"); }
