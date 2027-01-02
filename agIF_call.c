/* agIF_call.c (agent IF, 2027-01-02): the ISOLATED suffix under E-calls, plain TM of F06.
 * usage: agIF_call MAXCALLS VERB CUTS... < SUFFIX   (SUFFIX: one line of 0/1 cells starting at cell u=0; blank beyond)
 *   Each call: head on cell 0 in state E (cell -1 = 1, never read); run the plain TM until the head is on cell -1.
 *   Stops after the first call that returns in a state other than D, or after MAXCALLS calls.
 *   CUTS: extra cut positions c>0; for each call we count entries (c-1 -> c) into [c,oo) and their entry states.
 *   VERB=1: one line per call "CALL i st=X steps=.. ext=.. : IN -> OUT" (IN/OUT over [0,ext), ext = max cell read+1)
 *   VERB=2: also, per call, the entry states at each cut in order ("X c: EEC..")
 *   Always: summary "SUM calls=.. lastexit=X" and per cut "CUT c entries=.. E=.. C=.. B=.. other=..", and the final suffix. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TS (1<<22)
static unsigned char tp[TS+64];
static const int WR[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
#define O 32
int main(int argc,char**argv){
  if(argc<3) return 1;
  long maxc=atol(argv[1]); int verb=atoi(argv[2]); int nc=argc-3; long cut[64]; for(int j=0;j<nc;j++) cut[j]=atol(argv[3+j]);
  static char line[TS]; if(!fgets(line,sizeof line,stdin)) return 1;
  long n=0; for(char*p=line;*p=='0'||*p=='1';p++) tp[O+(n++)]=*p-'0';
  long hi=n; long cnt[64][7]; memset(cnt,0,sizeof cnt);
  static char buf[TS]; static char ein[64][4096]; int en[64];
  long c; int last=3; long long tot=0; long FW=getenv("FW")?atol(getenv("FW")):-1; int fr=0; long frc=0, frmx=-1, frstep=0;
  for(c=0;c<maxc;c++){
    long h=0; int S=4; long mx=0; long long st=0; tp[O-1]=1;
    if(verb){ for(long y=0;y<hi+2;y++) buf[y]='0'+tp[O+y]; }
    for(int j=0;j<nc;j++) en[j]=0;
    while(h>=0){ int r=tp[O+h]; if(NX[S][r]<0){ printf("HALT call %ld\n",c+1); return 0; }
      long hp=h; tp[O+h]=WR[S][r]; h+=MV[S][r]; S=NX[S][r]; st++;
      if(h>mx) mx=h; if(h+2>hi) hi=h+2; if(h>=TS-8){ fprintf(stderr,"tape out\n"); return 1; }
      if(FW>0){ if(!fr && hp==FW && h==FW-1 && S!=3){ fr=1; frc=c+1; } else if(fr && h>frmx) frmx=h; if(fr) frstep++; }
      for(int j=0;j<nc;j++) if(hp==cut[j]-1 && h==cut[j]){ int k="ABCDEF"[S]-'A'; cnt[j][k]++; cnt[j][6]++; if(verb>=2 && en[j]<4000) ein[j][en[j]++]='A'+S; }
    }
    tot+=st; last=S;
    if(verb){ long ex=mx+1; printf("CALL %ld st=%c steps=%lld ext=%ld : %.*s -> ",c+1,'A'+S,st,ex,(int)ex,buf); for(long y=0;y<ex;y++) putchar('0'+tp[O+y]); putchar('\n');
      if(verb>=2) for(int j=0;j<nc;j++){ ein[j][en[j]]=0; if(en[j]) printf("  X %ld: %s\n",cut[j],ein[j]); } }
    if(S!=3){ c++; break; }
  }
  if(FW>0) printf("FRONT w=%ld: suffix [w,oo) first returned non-D during call %ld; afterwards max cell read %ld (= w+%ld), %ld steps\n",FW,frc,frmx,frmx-FW,frstep);
  printf("SUM calls=%ld lastexit=%c steps=%lld\n",c,'A'+last,tot);
  for(int j=0;j<nc;j++) printf("CUT %ld entries=%ld E=%ld C=%ld B=%ld other=%ld\n",cut[j],cnt[j][6],cnt[j][4],cnt[j][2],cnt[j][1],cnt[j][6]-cnt[j][4]-cnt[j][2]-cnt[j][1]);
  printf("FINAL "); long e=hi; while(e>0&&tp[O+e-1]==0) e--; for(long y=0;y<e;y++) putchar('0'+tp[O+y]); putchar('\n');
  return 0; }
