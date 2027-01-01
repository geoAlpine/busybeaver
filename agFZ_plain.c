/* agFZ_plain.c (agent FZ, 2027-01-01): independent plain Turing-machine run of F06 from a dumped tape (written from the
 * machine table, not from agFV_plain.c; same input format).
 * Machine F06 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC.
 * Input (stdin): one dump line "<TAG> t=.. lo=L ... H=h S=X : cells" with '[' before the head cell (agFV/agFZ_seg dump_tape).
 * Usage: agFZ_plain N1 [N2 ...]   (N1 < N2 < ... cumulative step counts). At each Ni prints
 *   "PLAIN steps=Ni H=.. S=X ones=.. : cells" with cells trimmed to [first 1 .. last 1] and the head offset given separately,
 *   then stops after the last Ni (or at a halt).
 * Near-halt statistics over the whole run (Theorem CZ / (H'): halting needs an E0 step at e with c(e+1..e+6) = 1 1 0 1 ? 0):
 *   E0 steps, histogram of the number of matching cells among e+1,e+2,e+3,e+4,e+6 (pattern 1,1,0,1,0), the first step with
 *   5 matches (an (H') violation), F steps (F1; F0 is the halt); cumulative, printed as PLAINSTAT at every Ni;
 *   at the end, for the E0 steps with 4 of 5 matches, which cell is the wrong one (PLAINMISS4).  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TS (1<<25)
static unsigned char tp[TS];
static char line[1<<23];
int main(int argc,char**argv){
  if(argc<2){ fprintf(stderr,"usage: agFZ_plain N1 [N2 ...] < dump\n"); return 1; }
  if(!fgets(line,sizeof line,stdin)){ fprintf(stderr,"no input\n"); return 1; }
  char*p=strstr(line," lo="); if(!p) return 1; long lo=atol(p+4);
  p=strstr(line," H="); long Hd=atol(p+3); p=strstr(line," S="); int S=p[3]-'A';
  p=strstr(line," : "); p+=3; const long org=TS/2; long x=lo, h=-1;
  for(;*p&&*p!='\n';p++){ if(*p=='['){ h=org+x; continue; } tp[org+x]=(unsigned char)(*p-'0'); x++; }
  if(h!=org+Hd){ fprintf(stderr,"head mismatch\n"); return 1; }
  /* F06: A0 1RB A1 0LD B0 1LC B1 1RE C0 1LF C1 0RA D0 1LA D1 1LD E0 1RC E1 0RE F0 halt F1 1LC  (A..F = 0..5) */
  static const int W[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{0,1}};
  static const int M[6][2]={{+1,-1},{-1,+1},{-1,+1},{-1,-1},{+1,+1},{0,-1}};
  static const int N[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
  uint64_t t=0, nE0=0, nF=0, first5=0; uint64_t hist[6]={0}, miss4[5]={0}; long mn=h, mx=h;
  for(int ai=1; ai<argc; ai++){
    uint64_t goal=strtoull(argv[ai],0,10);
    while(t<goal){
      int r=tp[h];
      if(S==5){ if(r==0){ printf("PLAIN HALT at step %llu head %ld\n",(unsigned long long)t,h-org); goto out; } nF++; }
      if(S==4&&r==0){ nE0++; int k=(tp[h+1]==1)+(tp[h+2]==1)+(tp[h+3]==0)+(tp[h+4]==1)+(tp[h+6]==0); hist[k]++; if(k==5&&!first5) first5=t+1;
        if(k==4){ int q[5]={tp[h+1]==1,tp[h+2]==1,tp[h+3]==0,tp[h+4]==1,tp[h+6]==0}; for(int j=0;j<5;j++) if(!q[j]) miss4[j]++; } }
      int s=S; tp[h]=(unsigned char)W[s][r]; h+=M[s][r]; S=N[s][r]; t++;
      if(h<mn) mn=h; if(h>mx) mx=h; if(h<16||h>TS-16){ fprintf(stderr,"tape out\n"); return 1; }
    }
    long a=mn, b=mx; while(a<=b&&!tp[a]) a++; while(b>=a&&!tp[b]) b--; long ones=0; for(long y=a;y<=b;y++) ones+=tp[y];
    printf("PLAIN steps=%llu H=%ld S=%c ones=%ld first1=%ld : ",(unsigned long long)t,h-org,'A'+S,ones,a-org);
    for(long y=a;y<=b;y++) putchar('0'+tp[y]); putchar('\n');
    printf("PLAINSTAT steps=%llu E0=%llu match(0..5)=%llu,%llu,%llu,%llu,%llu,%llu Hprime_first=%llu Fsteps=%llu visited=[%ld,%ld]\n",
    (unsigned long long)t,(unsigned long long)nE0,(unsigned long long)hist[0],(unsigned long long)hist[1],(unsigned long long)hist[2],
    (unsigned long long)hist[3],(unsigned long long)hist[4],(unsigned long long)hist[5],(unsigned long long)first5,(unsigned long long)nF,mn-org,mx-org); fflush(stdout);
  }
out:
  printf("PLAINMISS4 (E0 with 4 of 5 matching: the wrong cell is e+1,e+2,e+3,e+4,e+6) = %llu,%llu,%llu,%llu,%llu\n",(unsigned long long)miss4[0],(unsigned long long)miss4[1],(unsigned long long)miss4[2],(unsigned long long)miss4[3],(unsigned long long)miss4[4]);
  printf("PLAINSTAT(end) steps=%llu E0=%llu match(0..5)=%llu,%llu,%llu,%llu,%llu,%llu Hprime_first=%llu Fsteps=%llu visited=[%ld,%ld]\n",
    (unsigned long long)t,(unsigned long long)nE0,(unsigned long long)hist[0],(unsigned long long)hist[1],(unsigned long long)hist[2],
    (unsigned long long)hist[3],(unsigned long long)hist[4],(unsigned long long)hist[5],(unsigned long long)first5,(unsigned long long)nF,mn-org,mx-org);
  return 0; }
