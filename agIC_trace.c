/* agIC_trace.c (agent IC): plain TM of F06 from a MUT/PLAIN dump line; logs every crossing of the cut between cells U-1 and U.
 * usage: agIC_trace NSTEPS U [W]   prints, per visit of [U,oo): "SEG i in=step st=X out=step st=Y exitcell=c(U-1) steps=.. : IN -> OUT"
 * where IN/OUT are the contents of [U, U+W) at entry/exit (W default: up to rightmost visited cell + 2). Also prints ENDSTATE. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TS (1<<24)
static unsigned char tp[TS];
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MVv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NXt[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static long org=TS/2, mx, smx;
static void dump(long U,long W,char*buf){ long e=W>0?U+W:mx+2; long j=0; for(long y=U;y<e;y++) buf[j++]='0'+tp[org+y]; buf[j]=0; }
int main(int argc,char**argv){
  if(argc<3) return 1;
  uint64_t N=strtoull(argv[1],0,10); long U=atol(argv[2]); long W=argc>3?atol(argv[3]):0;
  static char line[1<<22]; if(!fgets(line,sizeof line,stdin)) return 1;
  char*p=strstr(line," lo="); long lo=atol(p+4); p=strstr(line," S="); int S=p[3]-'A';
  p=strstr(line," : "); p+=3; long x=lo, H=0;
  for(;*p&&*p!='\n';p++){ if(*p=='['){ H=x; continue; } tp[org+x]=(unsigned char)(*p-'0'); x++; }
  mx=x-1; long mn=lo; long h=org+H;
  static char bin[1<<20], bout[1<<20]; long seg=0; uint64_t tin=0; int sin=-1; int inside=(H>=U);
  if(inside){ dump(U,W,bin); tin=0; sin=S; }
  uint64_t i;
  for(i=0;i<N;i++){ int r=tp[h]; if(NXt[S][r]<0){ printf("HALT step %llu\n",(unsigned long long)i); break; }
    long hp=h-org; tp[h]=(unsigned char)WR[S][r]; h+=MVv[S][r]; S=NXt[S][r]; long hn=h-org;
    if(hn<mn) mn=hn; if(hn>mx) mx=hn; if(h<16||h>TS-16){ fprintf(stderr,"tape out\n"); return 1; }
    if(hn>smx) smx=hn;
    if(hp==U-1 && hn==U){ inside=1; tin=i+1; sin=S; smx=hn; dump(U,W,bin); }
    else if(hp==U && hn==U-1){ inside=0; seg++; dump(U,W,bout);
      long ex=smx-U+1; if(getenv("EXT")){ bin[ex]=0; bout[ex]=0; }
      printf("SEG %ld ext=%ld in=%llu st=%c out=%llu st=%c c(U-1)=%d steps=%llu : %s -> %s\n",seg,ex,(unsigned long long)tin,'A'+sin,(unsigned long long)(i+1),'A'+S,tp[h],(unsigned long long)(i+1-tin),bin,bout); }
  }
  dump(U,W,bout);
  printf("END steps=%llu inside=%d H=%ld S=%c : %s\n",(unsigned long long)i,inside,h-org,'A'+S,bout);
  printf("ENDTAPE lo=%ld H=%ld S=%c : ",mn,h-org,'A'+S);
  for(long y=mn;y<=mx;y++){ if(org+y==h) putchar('['); putchar('0'+tp[org+y]); } putchar('\n');
  return 0; }
