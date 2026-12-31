/* sides.c (agent EY): print "t state L R" (L = left side from first written cell, R = head cell .. hi) at sampled steps */
#include <stdio.h>
#include <stdlib.h>
#define TS (1<<20)
int tw[8][2], tdir[8][2], tto[8][2];
int main(int argc,char**argv){ const char*tm="1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC";
 {const char*p=tm;int s=0;while(*p){for(int r=0;r<2;r++){if(p[0]=='-')tto[s][r]=-1;else{tw[s][r]=p[0]-'0';tdir[s][r]=p[1]=='R'?1:-1;tto[s][r]=p[2]-'A';}p+=3;}s++;if(*p=='_')p++;}}
 long T1=atol(argv[1]),K=atol(argv[2]); long E=argc>3?atol(argv[3]):0; /* all steps for t<E */
 unsigned char*tp=calloc(TS,1);int h=TS/2,st=0,lo=h,hi=h;
 for(long t=0;t<=T1;t++){ if(t<E||t%K==0){int a=lo; while(a<h&&!tp[a])a++; int b=hi; while(b>h&&!tp[b])b--; printf("%ld %c ",t,'A'+st);
   if(a==h)putchar('-'); for(int y=a;y<h;y++)putchar('0'+tp[y]); putchar(' '); for(int y=h;y<=b;y++)putchar('0'+tp[y]); putchar('\n');}
  int c=tp[h]; if(tto[st][c]<0){printf("HALT %ld\n",t);return 0;} tp[h]=tw[st][c]; h+=tdir[st][c]; st=tto[st][c]; if(h<lo)lo=h;if(h>hi)hi=h; }
 return 0;}
