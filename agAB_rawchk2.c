/* agAB_rawchk2.c (agent AB, 2026-12-19): check that a list of expected configurations is a subsequence of the
 * real machine's run from the blank tape. Generic: each expected configuration is given as a raw tape.
 *   ./_build/agAB_rawchk2 SPEC MAXSTEPS < configs
 * configs: one per line "S w h": state letter S, w = the 0/1 word from min(first 1, head) to max(last 1, head),
 * h = head index in w (0-based). A line "HALT" is matched by a real halt.
 * We compare only when the state equals S, the number of 1s on the tape equals that of w, and the head cell
 * equals w[h]. Output: number matched, raw step of the last match, or where it stopped. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
#define SPAN (1L<<24)
static unsigned char t[2*SPAN];
static char *ew; static long elen, eh; static int est; static ll eones;
static char buf[1<<23];
static int readcfg(void){ if(!fgets(buf,sizeof buf,stdin)) return 0;
  if(!strncmp(buf,"HALT",4)){ est=-1; return 1; }
  est=buf[0]-'A'; char*p=buf+2; char*q=strchr(p,' '); *q=0; elen=q-p; ew=p; eh=atol(q+1);
  eones=0; for(long k=0;k<elen;k++) eones+=ew[k]=='1'; return 1; }
int main(int c,char**v){ const char*line=v[1]; ll N=atoll(v[2]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long p=SPAN,lo=p,hi=p; int st=0; ll matched=0,lastt=0,ones=0;
  if(!readcfg()){ printf("no configs\n"); return 1; }
  for(ll i=0;i<=N;i++){
    if(est==st && ones==eones && t[p]==ew[eh]-'0'){
      long a=lo,b=hi; while(a<p&&t[a]==0)a++; while(b>p&&t[b]==0)b--;
      if(b-a+1==elen && p-a==eh){ int ok=1; for(long k=0;k<elen;k++) if(t[a+k]!=ew[k]-'0'){ok=0;break;}
        if(ok){ matched++; lastt=i; if(!readcfg()){ printf("ALL %lld configurations matched; last at raw step %lld\n",matched,lastt); return 0; } } } }
    if(i==N) break;
    int x=t[p]; if(H[st][x]){ if(est==-1){ printf("ALL %lld matched + HALT at raw step %lld\n",matched,i+1); return 0;} printf("RAW HALT at %lld; %lld matched\n",i+1,matched); return 1; }
    ones+=W[st][x]-x; t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    if(p>hi)hi=p; if(p<lo)lo=p; if(lo<2||hi>2*SPAN-2){ printf("OVF\n"); return 1; } }
  printf("STOPPED at %lld raw steps: %lld configurations matched, next not found\n",N,matched); return 1; }
