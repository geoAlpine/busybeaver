/* agHW_probe.c (agent HW, 2027-01-02): plain F08 TM from a start tape (cells, [x] = head, state C).
 * Logs every crossing of the head over the cell boundaries A|A+1 and B|B+1 (positions relative to the start string),
 * with time and state, and stops at the first step s >= 1 with state C, head at position H, reading 0, s >= SMIN.
 * env DUMP=s1,s2,...: print the tape after those steps (D lines).
 * usage: probe START A B H SMIN MAXSTEPS     prints X <t> <state> <from> <to> lines, then STOP <t> and the final tape. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 400000
static unsigned char c[N]; static long dumps[64]; static int nd=0;
int main(int argc,char**argv){ long B0=N/2,k=0,hs=-1; for(const char*q=argv[1];*q;q++){ if(*q=='['){hs=B0+k;continue;} if(*q==']'||*q==' ')continue; c[B0+k++]=*q-'0'; }
  long A=atol(argv[2]),Bb=atol(argv[3]),H=atol(argv[4]); long smin=atol(argv[5]); long mx=atol(argv[6]);
  int W[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}}; int M[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}}; int S[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};
  int st=2; long h=hs; long lo=h,hi=h; if(getenv("DUMP")){ char*e=getenv("DUMP"); while(*e&&nd<64){ dumps[nd++]=atol(e); while(*e&&*e!=',')e++; if(*e)e++; } }
  for(long s=1;s<=mx;s++){ int r=c[h]; if(st==3&&r==0){ printf("HALT %ld\n",s); return 0; } long ph=h-B0; c[h]=W[st][r]; h+=M[st][r]; int ps=st; st=S[st][r];
    if(h<5||h>N-5){ printf("OOB\n"); return 0; } if(h<lo)lo=h; if(h>hi)hi=h; long nh=h-B0;
    if((ph<=A&&nh>A)||(ph>A&&nh<=A)||(ph<=Bb&&nh>Bb)||(ph>Bb&&nh<=Bb)) printf("X %ld %c %ld %ld\n",s,"ABCDEF"[st],ph,nh);
    for(int d=0;d<nd;d++) if(dumps[d]==s){ printf("D %ld %c ",s,"ABCDEF"[st]); for(long i=B0-4;i<B0+k+12;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); }
    if(st==2&&nh==H&&c[h]==0&&s>=smin){ printf("STOP %ld lo %ld hi %ld\n",s,lo-B0,hi-B0); for(long i=B0-4;i<B0+k+40;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); return 0; } }
  printf("NOSTOP\n"); return 0; }
