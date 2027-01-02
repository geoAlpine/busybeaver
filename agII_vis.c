/* agII_vis.c (agent II, 2027-01-02): ISOLATED suffix under E-calls (plain TM of F06, cell -1 = 1), like agIF_call,
 * logging the VISITS of the inner suffix [c, oo) after the first time [c2, oo) returns non-D (the front passes c2).
 * usage: agII_vis MAXCALLS c c2 < SUFFIX
 * Output per logged visit of [c,oo): "V i call=.. in=X out=Y steps=.. ext=.. : IN -> OUT" (cells [c, c+ext), ext = max cell read+1-c).
 * Also "SUM calls=.. last=X" and "FINAL <suffix>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<22)
#define O 32
static unsigned char tp[TS+64]; static char line[TS]; static char bin[1<<16], bout[1<<16];
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(int argc,char**argv){
  if(argc<4) return 1; long maxc=atol(argv[1]); long c=atol(argv[2]), c2=atol(argv[3]);
  if(!fgets(line,sizeof line,stdin)) return 1; long n=0; for(char*p=line;*p=='0'||*p=='1';p++) tp[O+(n++)]=*p-'0';
  long hi=n+2; int log=0; long vi=0; int last=3; long k;
  for(k=0;k<maxc;k++){ long h=0; int S=4; tp[O-1]=1;
    int inv=0; long vst=0, vmx=0; int vin=0;
    while(h>=0){ int r=tp[O+h]; if(NX[S][r]<0){ printf("HALT call %ld\n",k+1); return 0; }
      long hp=h; tp[O+h]=WR[S][r]; h+=MV[S][r]; S=NX[S][r];
      if(h+2>hi) hi=h+2; if(h>=TS-8) return 1;
      if(inv){ vst++; if(h>vmx) vmx=h; }
      if(!log && hp==c2 && h==c2-1 && S!=3) log=1;
      if(log && hp==c-1 && h==c){ inv=1; vin=S; vst=0; vmx=h; long e=hi-c; if(e>60000) e=60000; for(long y=0;y<e;y++) bin[y]='0'+tp[O+c+y]; bin[e]=0; }
      else if(inv && hp==c && h==c-1){ inv=0; long ext=vmx+1-c; if(ext<0) ext=0; vi++;
        printf("V %ld call=%ld in=%c out=%c steps=%ld ext=%ld : %.*s -> ",vi,k+1,'A'+vin,'A'+S,vst,ext,(int)ext,bin); for(long y=0;y<ext;y++) putchar('0'+tp[O+c+y]); putchar('\n'); }
    }
    last=S; if(S!=3){ k++; break; } }
  printf("SUM calls=%ld last=%c\nFINAL ",k,'A'+last); long e=hi; while(e>0&&tp[O+e-1]==0) e--; for(long y=0;y<e;y++) putchar('0'+tp[O+y]); putchar('\n'); return 0; }
