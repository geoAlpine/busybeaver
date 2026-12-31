/* agEF_chk.c (agent EF): plain F06 from blank (or from its own saved state); reads sorted checkpoint lines
   "CK t hash why" on stdin and compares the tape hash (same definition as agEF_acc.c) at each t.
   Usage: agEF_chk STATEFILE MAXSTEPS_THIS_RUN < ck.txt
   If STATEFILE exists, resume from it (it is written only by this program); at the end the state is saved again,
   so a long check is split into runs of bounded length without using anything from the simulator. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ];
static const int WT[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
int main(int argc,char**argv){ int H=ORG,S=0,lo=ORG,hi=ORG; unsigned long long t=0,want,hh; char why[64]; long n=0,bad=0,skip=0;
  unsigned long long maxst=strtoull(argv[2],0,10);
  FILE*f=fopen(argv[1],"rb"); if(f){ if(fread(&t,8,1,f)!=1||fread(&H,4,1,f)!=1||fread(&S,4,1,f)!=1||fread(&lo,4,1,f)!=1||fread(&hi,4,1,f)!=1||fread(tp,1,TSZ,f)!=TSZ){printf("bad state\n");return 2;} fclose(f); }
  unsigned long long t0=t, stop=t0+maxst;
  while(scanf(" CK %llu %llx %63s",&want,&hh,why)==3){
    if(want<t){ skip++; continue; } if(want>stop){ while(t<stop){ int r=tp[H]; if(S==5&&r==0){printf("HALT\n");return 1;} tp[H]=WT[S][r]; H+=MV[S][r]; S=NX[S][r]; t++; if(H<lo)lo=H; if(H>hi)hi=H; } break; }
    while(t<want){ int r=tp[H]; if(S==5&&r==0){printf("HALT\n");return 1;} tp[H]=WT[S][r]; H+=MV[S][r]; S=NX[S][r]; t++; if(H<lo)lo=H; if(H>hi)hi=H; }
    uint64_t h=1469598103934665603ULL; int a=lo-5,e=hi+5; while(a<e&&!tp[a]) a++; while(e>a&&!tp[e]) e--;
    h^=(uint64_t)(a-ORG)+1000000; h*=1099511628211ULL; for(int y=a;y<=e;y++){ h^=tp[y]; h*=1099511628211ULL; }
    h^=(uint64_t)(H-ORG)+7777777; h*=1099511628211ULL; h^=(uint64_t)S; h*=1099511628211ULL;
    n++; if(h!=hh){ bad++; if(bad<20) printf("MISMATCH t=%llu %s\n",want,why); } }
  f=fopen(argv[1],"wb"); fwrite(&t,8,1,f); fwrite(&H,4,1,f); fwrite(&S,4,1,f); fwrite(&lo,4,1,f); fwrite(&hi,4,1,f); fwrite(tp,1,TSZ,f); fclose(f);
  printf("CHECKED %ld mismatches %ld from_t=%llu to_t=%llu skipped=%ld\n",n,bad,t0,t,skip); return 0; }
