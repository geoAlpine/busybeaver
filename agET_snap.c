/* agET_snap.c (agent ET, 2026-12-31): print the visited tape with [head] at every new right-end (MODE 1) or left-end (MODE 2) record. Usage: agET_snap MACHINE STEPS MODE */
#include <stdio.h>
#include <stdlib.h>
static int W[6][2],MV[6][2],NX[6][2];
static unsigned char tp[1<<22];
int main(int c,char**v){const char*s=v[1];for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=s+q*7+r*3;if(*p=='-'){NX[q][r]=-1;continue;}W[q][r]=p[0]-'0';MV[q][r]=p[1]=='R'?1:-1;NX[q][r]=p[2]-'A';}
 long n=atol(v[2]);int mode=atoi(v[3]);long h=1<<21,lo=h,hi=h;int q=0;
 for(long t=0;t<n;t++){int r=tp[h];if(NX[q][r]<0){printf("halt\n");return 0;}tp[h]=W[q][r];h+=MV[q][r];q=NX[q][r];
  int rec=0; if(h>hi){hi=h;rec=1;} if(h<lo){lo=h;rec=2;}
  if(rec==mode){printf("%10ld %c %5ld ",t+1,'A'+q,h-lo);for(long i=lo;i<=hi;i++){if(i==h)putchar('[');putchar('0'+tp[i]);if(i==h)putchar(']');}putchar('\n');}}
}
