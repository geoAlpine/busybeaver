/* agAB_rawchk.c (agent AB, 2026-12-19): check that a list of reduced configurations is a subsequence
 * of the real machine's run from the blank tape.
 *   ./_build/agAB_rawchk SPEC ENC MAXSTEPS < configs
 * configs: one per line "S l1 l2 .. | r1 r2 ..", head-first digit lists, S = state letter; a line "HALT" is
 * matched by a real halt.
 * ENC: 1 = blocks 1^(x+1) separated by single 0 on both sides, head on a separator 0
 *      (DeepMind encLeft1/encRight1 of StackReduction, digit x <-> 1^(x+1)).
 * We decode the tape only when the state equals the next expected state and the head reads 0.
 * Output: number of configurations matched and the raw step of the last match; first failure if any. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
#define SPAN (1L<<22)
static unsigned char t[2*SPAN];
static ll ex[1<<16], nl, nr; static int exst; static ll el[1<<16], er[1<<16];
static int readcfg(void){ char buf[1<<20]; if(!fgets(buf,sizeof buf,stdin)) return 0;
  if(!strncmp(buf,"HALT",4)){ exst=-1; return 1; }
  exst=buf[0]-'A'; nl=nr=0; char*p=buf+1; int side=0;
  while(*p){ while(*p==' ')p++; if(*p=='|'){side=1;p++;continue;} if(*p=='\n'||!*p)break;
    ll x=strtoll(p,&p,10); if(side) er[nr++]=x; else el[nl++]=x; }
  return 1; }
int main(int c,char**v){ const char*line=v[1]; int enc=atoi(v[2]); ll N=atoll(v[3]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  (void)enc;
  long p=SPAN,lo=p,hi=p; int st=0; ll matched=0, lastt=0;
  if(!readcfg()){ printf("no configs\n"); return 1; }
  for(ll i=0;i<=N;i++){
    /* test the current configuration (before step i+1) */
    if(exst==st && t[p]==0){
      /* decode left */
      ll dl[1<<16]; ll ndl=0; long q=p-1; int ok=1;
      while(1){ if(q<lo){ break; } if(t[q]==0){ /* must be blank to lo */ long z=q; while(z>=lo&&t[z]==0) z--; if(z<lo) break; ok=0; break; }
        ll n=0; while(q>=lo&&t[q]==1){n++;q--;} if(ndl>=(1<<16)){ok=0;break;} dl[ndl++]=n-1;
        if(q<lo) break; /* t[q]==0 : separator */ q--; }
      ll dr[1<<16]; ll ndr=0;
      if(ok){ q=p+1; while(1){ if(q>hi) break; if(t[q]==0){ long z=q; while(z<=hi&&t[z]==0) z++; if(z>hi) break; ok=0; break; }
        ll n=0; while(q<=hi&&t[q]==1){n++;q++;} if(ndr>=(1<<16)){ok=0;break;} dr[ndr++]=n-1; if(q>hi) break; q++; } }
      if(ok && ndl==nl && ndr==nr && !memcmp(dl,el,nl*sizeof(ll)) && !memcmp(dr,er,nr*sizeof(ll))){
        matched++; lastt=i; if(!readcfg()){ printf("ALL %lld configurations matched; last at raw step %lld\n",matched,lastt); return 0; } }
    }
    if(i==N) break;
    int x=t[p]; if(H[st][x]){ if(exst==-1){ matched++; printf("ALL %lld matched incl. HALT at raw step %lld\n",matched,i+1); return 0;} printf("RAW HALT at %lld before expected cfg %lld\n",i+1,matched); return 1; }
    t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
    if(p>hi)hi=p; if(p<lo)lo=p; if(lo<2||hi>2*SPAN-2){ printf("OVF\n"); return 1; }
  }
  printf("STOPPED at %lld raw steps: %lld configurations matched (next expected not found)\n",N,matched); return 1;
}
