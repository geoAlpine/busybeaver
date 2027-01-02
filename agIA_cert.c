/* agIA_cert.c (agent IA, 2027-01-02): top-block certificate generator for #13 (1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC).
 *
 * Input: a DUMP of the real Sigma state (agIA_real.c): epoch E, phase, the clock t (lower bound), and kappa of the
 * top N+1 gaps by depth d = 0..N. The block is the top N gaps (depth 0..N-1); depth N is the "ghost" (the gap just below).
 * Closing-time form (AGGF §2, re-checked AGHA G1-G10): K = E + kappa*eps_d, eps_d = 2^-(d+1). All values are kept
 * exactly as K*2^W in __int128 (W = N+4), with overflow checks.
 *
 * Abstract dynamics (pessimistic for the unknown lower region; AGIA §2):
 *   - block closing at depth i >= 1 at time t = K_i: A if kappa odd, C0 if even (closed forms AGGF/AGHA);
 *     A needs i >= 2-ph, C0 needs i-2-v2(h) >= 1-ph (else whole visit -> ESCAPE); t integer (RZZ) or t = E-1/2 (tie with T) -> ESCAPE;
 *     two block candidates at the same time -> ESCAPE.
 *   - depth 0: K_0 integer -> lone T at K_0 - 1/4 (drop top, K -> E + 2(K-E), depths -1); K_0 half-integer -> ESCAPE (top tie).
 *   - ghost G = lower bound on the closing time of the gap just below the known segment. If G <= next block event:
 *     EAT: the deepest known gap becomes unknown, G := its K. (Rule justified in AGIA §2; assumes H_tie.)
 *   - G is carried by the same monotone maps as a lower gap.
 *   - D_FA is tested at every block event on all known gaps (+ the transient top in ph = 1), clause by clause as agFI_fast;
 *     a clause that needs the unknown gap below is UNVERIFIED.
 * Output (stdout): the certificate: one line per event, then END.
 * usage: agIA_cert DUMPFILE EMAX MAXEV [STE1,STE2,...]   (ST lines: known segment as kappa relative to epoch STEk, at time STEk-1)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 L;
#define MAXN 200
static int W; static L S;
static L K[MAXN]; static int nk; static L G; static int hasG=1; static L now;
static long nev=0;
static void pl(L v){ char b[64]; int n=0; int neg=v<0; unsigned __int128 u=neg?-(unsigned __int128)v:(unsigned __int128)v; if(u==0) b[n++]='0'; while(u){ b[n++]='0'+(int)(u%10); u/=10; } if(neg) putchar('-'); while(n) putchar(b[--n]); }
static L pr(const char*s){ L v=0; int neg=0; if(*s=='-'){neg=1;s++;} while(*s>='0'&&*s<='9'){ L o=v; v=v*10+(*s-'0'); if(v/10!=o){ fprintf(stderr,"parse overflow\n"); exit(3);} s++; } return neg?-v:v; }
static void ovf(const char*w){ printf("END OVERFLOW %s\n",w); exit(4); }
static L mul(L a,L b){ L r; if(__builtin_mul_overflow(a,b,&r)) ovf("mul"); return r; }
static L add(L a,L b){ L r; if(__builtin_add_overflow(a,b,&r)) ovf("add"); return r; }
static L sub(L a,L b){ L r; if(__builtin_sub_overflow(a,b,&r)) ovf("sub"); return r; }
static L eps(int d){ return ((L)1)<<(W-d-1); }     /* eps_d * 2^W, d >= -1 */
static L fdiv(L a,L b){ L q=a/b; if((a%b!=0)&&((a<0)!=(b<0))) q--; return q; } /* floor, b > 0 */
static L ceildiv(L a,L b){ return -fdiv(-a,b); }

/* D_FA at the event state at time t (epoch E, phase ph). Gaps listed from the top. Returns 0 ok, 1 unverified, 2 violation.
 * Also returns k of depth i-1, i, i+1 for the closing depth ci (or -1). */
static int dfa(L t,L E,int ph,int ci,L*kb,L*kc,L*ka,int*nclause){
  int n=0; L kap[MAXN+2]; int dep[MAXN+2]; L kk[MAXN+2]; int bi[MAXN+2], bi1[MAXN+2];
  if(ph==1){ kap[n]=0; dep[n]=-1; n++; }
  for(int d=0; d<nk; d++){ L r=sub(K[d],mul(E,S)); if(r%eps(d)!=0){ printf("END BUG kappa non-integral depth %d\n",d); exit(5); } kap[n]=r/eps(d); dep[n]=d; n++; }
  L num=sub(mul(E,S),t); /* (E - t) * 2^W, in (0, S) */
  for(int a=0;a<n;a++){ L den=eps(dep[a]); L F=fdiv(add(num,den),2*den); kk[a]=add(kap[a],2*F);
    bi[a]=(int)(fdiv(2*num,den)&1); bi1[a]=(int)(fdiv(num,den)&1); } /* bi = d_i (own lower defect), bi1 = d_{i+1} */
  /* exempt: top is gap a=0; d_m = bit of defect m = bi1 of the gap just below the top (a=1) */
  int exempt = (n>=2 && bi1[1]==1 && kap[0]==0);
  int st=0; *nclause=0;
  for(int a=0;a<n;a++){ if(kk[a]>1) continue; int top=(a==0);
    if(a+1<n){ (*nclause)++; if(kk[a+1]<2 && !(top&&exempt)) st=2; } else { if(st<1) st=1; }
    if(!top){ (*nclause)++; if(kk[a-1]<2 && !(a-1==0&&exempt)) st=2; }
    if(kk[a]==0 && !top){ (*nclause)++; if(bi1[a]==1) st=2; } }
  *kb=*kc=*ka=-1;
  if(ci>=0){ int off=(ph==1); *kc=kk[ci+off]; if(ci+1<nk) *kb=kk[ci+1+off]; if(ci+off-1>=0) *ka=kk[ci+off-1]; }
  return st;
}
static void escdfa(L t,L E,int ph,int ci){ L kb,kc,ka; int nc; int st=dfa(t,E,ph,ci,&kb,&kc,&ka,&nc);
  printf("ESCDFA status=%s E=",st==0?"CERT":st==1?"UNVER":"VIOL"); pl(E); printf(" ph=%d depth=%d kb=",ph,ci); pl(kb); printf(" kc="); pl(kc); printf(" ka="); pl(ka); printf(" (D_FA at the escaping event state; the visit itself is not modelled)\n"); }
static int v2(L h){ int v=0; while(((h>>v)&1)==0) v++; return v; }
static void state(const char*tag){ printf("%s nk=%d G=",tag,nk); if(hasG) pl(G); else printf("none"); printf(" K="); for(int d=0;d<nk;d++){ pl(K[d]); putchar(d+1<nk?',':'\n'); } if(nk==0) putchar('\n'); }
int main(int argc,char**argv){
  if(argc<4){ fprintf(stderr,"usage\n"); return 1; }
  FILE*f=fopen(argv[1],"r"); if(!f){ perror("dump"); return 1; }
  long Emax=atol(argv[2]); long maxev=atol(argv[3]);
  long ste[64]; int nste=0, iste=0; if(argc>4){ char*s=argv[4]; while(*s&&nste<64){ ste[nste++]=strtol(s,&s,10); if(*s==',') s++; } }
  char line[4096]; long E0=0; int ph0=0, N=-1, Wd=80; char tnum[256]="0"; L kapin[MAXN+1]; int nin=0;
  while(fgets(line,sizeof line,f)){
    if(!strncmp(line,"DUMP",4)){ char*p=strstr(line,"E="); E0=atol(p+2); p=strstr(line,"ph="); ph0=atoi(p+3); p=strstr(line,"W="); Wd=atoi(p+2); p=strstr(line,"tnum="); sscanf(p+5,"%255s",tnum); p=strstr(line," N="); N=atoi(p+3); }
    else if(!strncmp(line,"DG ",3)){ int d; char ks[512]; sscanf(line+3,"%d %511s",&d,ks); if(d!=nin){ fprintf(stderr,"DG order\n"); return 1; } kapin[nin++]=pr(ks); } }
  fclose(f);
  if(argc>5) N=atoi(argv[5]); /* optional smaller block */
  if(N<1||nin<N+1){ fprintf(stderr,"need N+1 DG lines (N=%d nin=%d)\n",N,nin); return 1; }
  W=N+4; S=((L)1)<<W; nk=N;
  for(int d=0; d<N; d++) K[d]=add(mul(E0,S),mul(kapin[d],eps(d)));
  G=add(mul(E0,S),mul(kapin[N],eps(N)));
  /* now: lower bound on the clock, t >= E0 - (tnum+1)/2^Wd */
  { L tn=pr(tnum); L sh=(L)1<<(Wd-W); now=sub(mul(E0,S),add(fdiv(tn,sh),1)); }
  printf("CERT13 v1 machine=1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC dumpE=%ld ph=%d N=%d W=%d now=",E0,ph0,N,W); pl(now); printf("\n");
  state("INIT");
  long ncert=0,nunv=0,nviol=0,neat=0,nlt=0;
  while(1){
    if(nk==0){ printf("END EXHAUSTED at now="); pl(now); printf("\n"); break; }
    /* next block candidate */
    L tb=0; int kind=-1, who=-1, tie=0;   /* kind 0 closing, 1 lone T, 2 top full visit */
    for(int d=0; d<nk; d++){ L tc; int kd;
      if(d==0){ if(K[0]%S==0){ tc=K[0]-S/4; kd=1; } else if(K[0]%(S/2)==0){ tc=K[0]; kd=2; } else { printf("END BUG depth0 grid\n"); return 5; } }
      else { tc=K[d]; kd=0; }
      if(tc<=now){ printf("END BUG candidate in the past depth %d\n",d); return 5; }
      if(kind<0||tc<tb){ tb=tc; kind=kd; who=d; tie=0; } else if(tc==tb) tie=1; }
    while(nste>iste && ste[iste]<=E0) iste++;
    if(nste>iste){ L lim=mul(ste[iste]-1,S); if(tb>lim && (!hasG||G>lim)){ /* snapshot at time STE-1 */
        printf("ST E=%ld nk=%d",ste[iste],nk); for(int d=0;d<nk;d++){ L r=sub(K[d],mul(ste[iste],S)); printf(" "); pl(r/eps(d)); if(r%eps(d)) printf("(frac)"); } printf("\n"); iste++; continue; } }
    if(hasG && G<=tb){ /* pessimistic EAT */
      if(G>now) now=G;
      neat++; printf("EAT n=%ld t=",nev); pl(now); printf(" depth=%d\n",nk-1); G=K[nk-1]; nk--; nev++; continue; }
    if(tb>mul(Emax,S)){ printf("END HORIZON Emax=%ld next=",Emax); pl(tb); printf("\n"); break; }
    if(nev>=maxev){ printf("END MAXEV\n"); break; }
    if(tie){ printf("END ESCAPE tie between block candidates at t="); pl(tb); printf(" depth=%d\n",who); state("ESCSTATE"); break; }
    L t=tb; now=t; L E=ceildiv(t,S); int ph;
    if(kind==2){ printf("END ESCAPE top gap half-integer (whole visit, top tie) t="); pl(t); printf("\n"); escdfa(t,E,1,0); state("ESCSTATE"); break; }
    if(kind==1){ /* lone T at E-1/4 */
      E=K[0]/S; L kb,kc,ka; int nc; int st=dfa(t,E,0,-1,&kb,&kc,&ka,&nc);
      printf("LT n=%ld E=",nev); pl(E); printf(" status=%s clauses=%d\n",st==0?"CERT":st==1?"UNVER":"VIOL",nc);
      if(st==2){ nviol++; state("VIOLSTATE"); }
      for(int d=1; d<nk; d++) K[d-1]=add(mul(E,S),mul(2,sub(K[d],mul(E,S)))); nk--;
      if(hasG) G=add(mul(E,S),mul(2,sub(G,mul(E,S))));
      nlt++; nev++; continue; }
    int i=who; L rel=sub(mul(E,S),t);
    if(rel==0){ printf("END ESCAPE closing at an integer time (RZZ) depth=%d t=",i); pl(t); printf("\n"); escdfa(t,E,0,i); state("ESCSTATE"); break; }
    if(rel==S/2){ printf("END ESCAPE closing ties with T(ph=1) depth=%d t=",i); pl(t); printf("\n"); escdfa(t,E,1,i); state("ESCSTATE"); break; }
    ph=(rel>S/2)?1:0;
    L kap=sub(t,mul(E,S))/eps(i); int odd=(int)(kap&1);
    if(odd){ if(i<2-ph){ printf("END ESCAPE top A (whole visit) depth=%d ph=%d t=",i,ph); pl(t); printf("\n"); escdfa(t,E,ph,i); state("ESCSTATE"); break; } }
    else { L h=-kap/2; int vv=v2(h); if(i-2-vv<1-ph){ printf("END ESCAPE C0 with bounce at the top (whole visit) depth=%d ph=%d t=",i,ph); pl(t); printf("\n"); escdfa(t,E,ph,i); state("ESCSTATE"); break; } }
    L kb,kc,ka; int nc; int st=dfa(t,E,ph,i,&kb,&kc,&ka,&nc);
    printf("EV n=%ld E=",nev); pl(E); printf(" depth=%d type=%s kappa=",i,odd?"A":"C0"); pl(kap); printf(" kb="); if(kb>=0) pl(kb); else printf("?"); printf(" kc="); pl(kc); printf(" ka="); pl(ka);
    printf(" status=%s t=",st==0?"CERT":st==1?"UNVER":"VIOL"); pl(t); printf("\n");
    if(st==0) ncert++; else if(st==1) nunv++; else { nviol++; state("VIOLSTATE"); }
    L e=eps(i);
    if(odd){ /* A at depth i */
      if(i+1<nk){ L merged=add(K[i-1],mul(4,sub(K[i+1],t)));
        L nK[MAXN]; int n2=0; for(int d=0; d<=i-2; d++) nK[n2++]=K[d]; nK[n2++]=merged;
        for(int d=i+2; d<nk; d++) nK[n2++]=sub(add(t,mul(4,sub(K[d],t))),e);
        for(int d=0; d<n2; d++) K[d]=nK[d]; nk=n2;
        if(hasG) G=sub(add(t,mul(4,sub(G,t))),e);
      } else { /* the gap below is unknown: the merged gap is unknown, with K > K[i-1] */
        G=K[i-1]; nk=i-1; }
    } else { /* C0 at depth i */
      for(int d=i+2; d<nk; d++) K[d]=add(K[d],e);
      if(i+1<nk){ K[i+1]=add(K[i+1],e/2); if(hasG) G=add(G,e); } else { if(hasG) G=add(G,e/2); }
      K[i]=add(t,3*e); K[i-1]=add(K[i-1],2*e); }
    nev++;
  }
  printf("SUMMARY events=%ld cert=%ld unverified=%ld violations=%ld eats=%ld loneT=%ld\n",nev,ncert,nunv,nviol,neat,nlt);
  state("FINALSTATE");
  return nviol?2:0;
}
