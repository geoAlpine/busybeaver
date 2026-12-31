/* agEX_tm.c (agent EX): plain TM for #13; at every new left record in state E print  #record  last1-lo  hash(lo..last1)  (MODE 0)
 * or the tape (MODE 1).  usage: agEX_tm STEPS MODE */
#include <stdio.h>
#include <stdlib.h>
static const char*M="1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC";
static int W[6][2],MV[6][2],NX[6][2];
#define N (1L<<25)
int main(int c,char**v){unsigned char*tp=calloc(N,1);for(int q=0;q<6;q++)for(int r=0;r<2;r++){const char*p=M+q*7+r*3;if(*p=='-'){NX[q][r]=-1;continue;}W[q][r]=p[0]-'0';MV[q][r]=p[1]=='R'?1:-1;NX[q][r]=p[2]-'A';}
 long n=atol(v[1]);int mode=atoi(v[2]);long S=c>3?atol(v[3]):1;long h=N/2,lo=h,hi=h;int q=0;long cnt=0;
 for(long t=0;t<n;t++){int r=tp[h];if(NX[q][r]<0){printf("halt %ld\n",t);return 0;}tp[h]=W[q][r];h+=MV[q][r];q=NX[q][r];
  if(h>hi)hi=h; if(h<lo){lo=h; if(q!=4)continue; cnt++; if(mode==4&&cnt%S) continue; long e=hi; while(e>=lo&&!tp[e])e--;
   if(mode==0||mode==4){unsigned long long H=1469598103934665603ULL; for(long x=lo;x<=e;x++){H^=tp[x]+1;H*=1099511628211ULL;} printf("%ld %ld %016llx\n",cnt,e-lo,H);}
   else {printf("%ld ",cnt); for(long x=lo;x<=e;x++)putchar('0'+tp[x]); putchar('\n');}
   if(h<1000||hi>N-1000){fprintf(stderr,"tape full\n");return 1;}}}
 fprintf(stderr,"steps %ld records %ld\n",n,cnt);
}
