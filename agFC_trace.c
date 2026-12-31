/* agFC_trace.c (agent FC, 2026-12-31): run F08 (plain TM) on a given tape "xxx[y]zzz" from a state until it is again in state C on the start cell reading 0
   (or MAX steps). Prints steps, final tape, and the compressed transition word
   (upper case = reading 1, lower case = reading 0).  usage: agFC_trace STATE 'tape[with head]tape' MAX */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 100000
static unsigned char c[W];
static const int WR[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}};
static const int MV[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}};
static const int NX[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
static char buf[1<<20]; int bl;
int main(int argc,char**argv){
  int st=argv[1][0]-'A'; char*s=argv[2]; long MAX=atol(argv[3]); int mode=argc>4?atoi(argv[4]):0;
  long base=W/2, h=0, n=strlen(s), k=0, start;
  for(long i=0;i<n;i++){ if(s[i]=='['){ h=base+k; continue;} if(s[i]==']') continue; c[base+k]=s[i]-'0'; k++; }
  start=h; long t=0; long lo=base, hi=base+k-1;
  while(t<MAX){
    int r=c[h];
    if(t>0 && st==2 && r==0 && (mode==0? h==start : 1)) break;
    if(NX[st][r]<0){ printf("HALT t=%ld\n",t); break; }
    if(bl<(1<<20)-1) buf[bl++]= r?('A'+st):('a'+st);
    c[h]=WR[st][r]; h+=MV[st][r]; st=NX[st][r]; t++;
    if(h<lo) lo=h; if(h>hi) hi=h;
  }
  printf("steps %ld state %c head %ld\n",t,'A'+st,h-base);
  for(long i=lo;i<=hi;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n');
  if(mode<2){ buf[bl]=0;
    /* compress */
    int i=0; while(i<bl){ int done=0; for(int p=1;p<=8&&!done;p++){ if(i+2*p>bl) continue; int kk=1; while(i+(kk+1)*p<=bl && !memcmp(buf+i,buf+i+kk*p,p)) kk++;
        if(kk>=2&&kk*p>=3){ printf("(%.*s)^%d ",p,buf+i,kk); i+=kk*p; done=1; } } if(!done){ putchar(buf[i]); i++; } }
    putchar('\n'); }
  return 0;
}
