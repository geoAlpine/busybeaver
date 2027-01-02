/* agIF_pa.c (agent IF, 2027-01-02): a prefix P (w cells) as a call transducer, with the suffix right of it as an ORACLE.
 * usage: agIF_pa P NCALLS     P = string of 0/1 (cells 0..w-1); cell -1 = 1 (never read).
 *   Each input call: head on cell 0, state E; run the plain TM on P. When the head moves from cell w-1 onto cell w in state E
 *   (any c(w-1): a visit never reads it), that is one OUT-CALL: the oracle answers "returns D" (head back on cell w-1, state D; cells of P unchanged).
 *   Any other move onto cell w (state != E, or c(w-1)=0) is printed as ANOMALY and stops.  The input call ends when the head
 *   is on cell -1.  Prints one line per input call: "IN i outs=.. exit=X steps=.. P=<content after>" and the first repeat of
 *   the content at call boundaries (CYCLE start/length), and the cumulative out-call count. Steps count P's own steps. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
static char seen[4096][256];
int main(int argc,char**argv){
  if(argc<3) return 1; const char*P=argv[1]; int w=strlen(P); long N=atol(argv[2]);
  unsigned char t[300]; t[0]=1; for(int i=0;i<w;i++) t[1+i]=P[i]-'0';
  long tot=0; int ns=0; strcpy(seen[ns++],P);
  for(long c=1;c<=N;c++){
    int h=0,S=4; long st=0; int outs=0;
    while(h>=0){ int r=t[1+h]; if(NX[S][r]<0){ printf("HALT\n"); return 0; }
      t[1+h]=WR[S][r]; int hn=h+MV[S][r]; S=NX[S][r]; st++;
      if(hn==w){ if(S==4){ outs++; S=3; hn=w-1; } else { printf("ANOMALY call %ld state %c c(w-1)=%d\n",c,'A'+S,t[1+w-1]); return 0; } }
      h=hn; if(st>1000000){ printf("LOOP\n"); return 0; } }
    tot+=outs; char b[256]; for(int i=0;i<w;i++) b[i]='0'+t[1+i]; b[w]=0;
    printf("IN %ld outs=%d cum=%ld exit=%c steps=%ld P=%s\n",c,outs,tot,'A'+S,st,b);
    int f=-1; for(int i=0;i<ns;i++) if(!strcmp(seen[i],b)) f=i;
    if(f>=0){ printf("CYCLE content after call %ld = content after call %d (length %ld)\n",c,f,c-f); return 0; }
    strcpy(seen[ns++],b);
  }
  return 0; }
