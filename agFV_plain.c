/* agFV_plain.c (agent FV, 2027-01-01): independent plain Turing-machine run of F06 from a dumped tape.
 * Machine F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC.
 * Input (stdin): a "MUT" line of agFV_seg (FVDUMP=1): "MUT t=.. lo=L b=.. z=.. m=.. d=.. H=h S=X : cells" with '[' before the head cell.
 * Usage: agFV_plain NSTEPS [ZB]   runs NSTEPS steps (or stops at a halt), prints the final tape in the same format as dump_tape
 * ("PLAIN lo=.. H=.. S=X : cells", cells from the leftmost to the rightmost visited cell). With ZB (cell index, same coordinates
 * as lo/H) it also counts the right moves onto ZB in state E reading 0 ("calls into Z at ZB") and prints the step of each. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TS (1<<24)
static unsigned char tp[TS];
int main(int argc,char**argv){
  if(argc<2){ fprintf(stderr,"usage\n"); return 1; }
  uint64_t N=strtoull(argv[1],0,10); long ZB=argc>2?atol(argv[2]):-(1L<<40);
  static char line[1<<22]; if(!fgets(line,sizeof line,stdin)){ fprintf(stderr,"no input\n"); return 1; }
  char*p=strstr(line," lo="); long lo=atol(p+4); p=strstr(line," H="); long Hh=atol(p+3); p=strstr(line," S="); int S=p[3]-'A';
  p=strstr(line," : "); p+=3; long org=TS/2; long x=lo; long H=-1;
  for(;*p&&*p!='\n';p++){ if(*p=='['){ H=x; continue; } tp[org+x]=(unsigned char)(*p-'0'); x++; }
  if(H!=Hh){ fprintf(stderr,"head mismatch %ld %ld\n",H,Hh); return 1; }
  long mn=lo, mx=x-1, h=org+H;
  /* table: state A..F (0..5), symbol 0/1 -> write, move (+1 R, -1 L), next (-1 halt) */
  static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
  static const int MVv[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
  static const int NXt[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
  uint64_t i; long ncall=0;
  for(i=0;i<N;i++){ int r=tp[h]; if(NXt[S][r]<0){ printf("PLAIN HALT at step %llu\n",(unsigned long long)i); break; }
    int ps=S; tp[h]=(unsigned char)WR[S][r]; h+=MVv[S][r]; S=NXt[S][r];
    if(h-org<mn) mn=h-org; if(h-org>mx) mx=h-org; if(h<16||h>TS-16){ fprintf(stderr,"tape out\n"); return 1; }
    if(h-org==ZB && MVv[ps][r]==1 && S==4 && tp[h]==0){ ncall++; printf("PLAIN ZCALL %ld step %llu\n",ncall,(unsigned long long)(i+1)); }
  }
  printf("PLAIN steps=%llu lo=%ld H=%ld S=%c : ",(unsigned long long)i,mn,h-org,'A'+S);
  for(long y=mn;y<=mx;y++){ if(org+y==h) putchar('['); putchar('0'+tp[org+y]); } putchar('\n');
  return 0; }
