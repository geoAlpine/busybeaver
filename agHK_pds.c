/* agHK_pds.c (agent HK, 2027-01-02): exact right-side closure of F08 with the left part abstracted by a DFA.
 *
 * Model.  A configuration is (TM state q, left word u, head symbol a, right word v).  The left word is replaced by its
 * state d = delta*(u) in a left DFA (window of the last K cells x Lemma-L tracker x optional trailing-run parity).
 * The pair (head symbol, right word) is a pushdown stack (top = head cell, bottom = BOT = blank forever).
 *   right move  (q,a) -> (w,R,q'):  (q,d | a)  ->  (q', delta(d,w) | eps)              (pop)
 *   left  move  (q,a) -> (w,L,q'):  (q,d | a)  ->  (q', d'' | b w)   for every (d'',b) with delta(d'',b) = d  (push)
 *   blank:      (p | BOT) -> (p | 0 BOT)
 * Lemma L [PROVEN, AGFM §2] says no reachable left word contains 00 after a 1; so DFA states that violate it are dropped
 * (sound: every real step maps to an abstract step between non-dead states).
 * Optionally (CTX=1) the control state also keeps the previous TM state (to see event-level entries such as B entered by A0).
 * The reachable set is computed EXACTLY for this abstraction by post* saturation (Schwoon 2002, Alg. 2 of Esparza et al.),
 * so it is the least closed set of this shape.  Targets checked in the result:
 *   HALT : state D reading 0 (the only undefined transition is D0);
 *   BCH2 : (CTX=1, PAR=1) state B reading 1, entered from A (an A0 step), with the 1-run through the head of even length.
 * Witnesses are produced by the independent explicit BFS agHK_wit.c.
 *
 *   R1A  : (CTX=1, K>=5) state A entered from F, left window ending 1 0 1 0 1, reading 0 1 1 0 1 (AGFM's R1A base).
 * VALIDATE (5th argument N): the real TM is run N steps from the blank tape and every sampled real configuration must be accepted.
 *   agHK_pds K LEML MM CTX [N]     (env JJ = number of earlier runs tracked mod MM; MM even also gives the BCH2 parity)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* F08 = 1RB0RF_1LC1LF_1RD1LC_---1RE_0RC1RF_1RA0LB ; states A..F = 0..5 ; D=3 halts on 0 */
static const int TW[6][2]={{1,0},{1,1},{1,1},{-1,1},{0,1},{1,0}};
static const int TM[6][2]={{1,1},{-1,-1},{1,-1},{0,1},{1,1},{1,-1}};   /* +1 = R, -1 = L */
static const int TN[6][2]={{1,5},{2,5},{3,2},{-1,4},{2,5},{0,1}};

static int K, LEML, PAR, CTX, PLANT, MM, JJ;
/* left DFA (built on the reachable part only): raw state = (window w of the last K cells, has1 = the left word has a 1,
 * run tracker: cur = length of the trailing 1-run mod MM, hist[0..JJ-1] = lengths mod MM of the previous JJ complete runs
 * (value MM = no such run)).  MM = 0: no run tracker.  Lemma L (LEML=1): appending 0 after a 0 when a 1 exists is dead. */
typedef unsigned long long u64;
static u64 renc(int w,int h1,int cur,const int*hist){ u64 x=0; for(int j=JJ-1;j>=0;j--) x=x*(MM+1)+hist[j]; x=x*(MM?MM:1)+cur; x=x*2+h1; x=(x<<K)|w; return x; }
static void rdec(u64 x,int*w,int*h1,int*cur,int*hist){ *w=x&((1<<K)-1); x>>=K; *h1=x&1; x>>=1; int m=MM?MM:1; *cur=x%m; x/=m; for(int j=0;j<JJ;j++){ hist[j]=x%(MM+1); x/=(MM+1); } }
static long rstep(u64 x,int b){ int w,h1,cur,hist[16]; rdec(x,&w,&h1,&cur,hist);
  if(LEML && !(w&1) && h1 && !b) return -1;
  int nw=((w<<1)|b)&((1<<K)-1);
  if(MM){ if(b){ cur = (w&1)? (cur+1)%MM : 1%MM; } else if(w&1){ for(int j=JJ-1;j>0;j--) hist[j]=hist[j-1]; if(JJ) hist[0]=cur; cur=0; } }
  return (long)renc(nw,h1|b,cur,hist); }
static int NDS;
static u64 *raw; static int (*stp)[2];
#define DH (1<<22)
static u64 *dhk; static int *dhv;
static int did(u64 x){ u64 h=(x*0x9E3779B97F4A7C15ull)>>42; while(dhv[h]>=0){ if(dhk[h]==x) return dhv[h]; h=(h+1)&(DH-1); } return -1; }
static int dnew(u64 x){ u64 h=(x*0x9E3779B97F4A7C15ull)>>42; while(dhv[h]>=0){ if(dhk[h]==x) return dhv[h]; h=(h+1)&(DH-1); } dhk[h]=x; dhv[h]=NDS; raw[NDS]=x; return NDS++; }
static int dstep(int d,int b){ return stp[d][b]; }
static int rw(int d){ return raw[d]&((1<<K)-1); }
static int rcur(int d){ int w,h1,cur,hist[16]; rdec(raw[d],&w,&h1,&cur,hist); return cur; }
static int dfa_id0(void){ int hist[16]; for(int j=0;j<16;j++) hist[j]=MM; return did(renc(0,0,0,hist)); }
static int *predn, (*pred)[2][64];   /* pred[d][b][i] = d'' with dstep(d'',b)=d */
static void build_dfa(void){ raw=malloc(8*4000000); stp=malloc(sizeof(*stp)*4000000); dhk=malloc(8*DH); dhv=malloc(4*DH); memset(dhv,-1,4*DH);
  int hist[16]; for(int j=0;j<16;j++) hist[j]=MM; dnew(renc(0,0,0,hist));
  for(int d=0; d<NDS; d++) for(int b=0;b<2;b++){ long e=rstep(raw[d],b); if(e<0){ stp[d][b]=-1; continue; } if(NDS>=3999999){ fprintf(stderr,"DFA too big\n"); exit(2);} stp[d][b]=dnew((u64)e); }
  predn=calloc(NDS*2,sizeof(int)); pred=malloc(sizeof(*pred)*NDS);
  for(int d=0;d<NDS;d++) for(int b=0;b<2;b++){ int e=stp[d][b]; if(e<0) continue; if(predn[e*2+b]>=64){ fprintf(stderr,"pred overflow\n"); exit(2);} pred[e][b][predn[e*2+b]++]=d; }
  fprintf(stderr,"DFA states %d (K=%d MM=%d JJ=%d)\n",NDS,K,MM,JJ); }

/* control state p = (q, d, prev) ; prev = previous TM state or 6 (none) when CTX */
static int NP; static int NPV;
static int pid(int q,int d,int pv){ return (q*NDS+d)*NPV+pv; }
/* stack symbols 0,1,2=BOT */
/* automaton states: 0..NP-1 control, NP..NP+2*NP-1 mid states q_{p,g} (g in {0,1}), FIN = last */
static int NQ, FIN;
static int mid(int p,int g){ return NP+2*p+g; }

/* transition sets: rel as hash set of (src,sym,dst) ; adjacency by src */
typedef struct { int s,g,t; } Tr;
static Tr *wl; static long wn=0, wcap=0;
#define HB 25
#define HS (1L<<HB)
static uint64_t *hset; static long hcnt=0;
static int hadd(int s,int g,int t){ uint64_t k=((uint64_t)s*4+g)*(uint64_t)NQ+t+1; uint64_t h=(k*0x9E3779B97F4A7C15ull)>>(64-HB);
  while(hset[h]){ if(hset[h]==k) return 0; h=(h+1)&(HS-1); } hset[h]=k; hcnt++; if(hcnt>HS*0.7){ fprintf(stderr,"hash full\n"); exit(3);} return 1; }
static int hhas(int s,int g,int t){ uint64_t k=((uint64_t)s*4+g)*(uint64_t)NQ+t+1; uint64_t h=(k*0x9E3779B97F4A7C15ull)>>(64-HB);
  while(hset[h]){ if(hset[h]==k) return 1; h=(h+1)&(HS-1); } return 0; }
/* adjacency lists of rel by source (for eps propagation) and eps-in lists of mid states */
typedef struct { int *g,*t; int n,cap; } Adj;
static Adj *out, *epsin;
static void adjpush(Adj*a,int g,int t){ if(a->n==a->cap){ a->cap=a->cap?2*a->cap:4; a->g=realloc(a->g,a->cap*sizeof(int)); a->t=realloc(a->t,a->cap*sizeof(int)); } a->g[a->n]=g; a->t[a->n]=t; a->n++; }
static void push(int s,int g,int t){ if(wn==wcap){ wcap=wcap?2*wcap:1<<20; wl=realloc(wl,wcap*sizeof(Tr)); } wl[wn].s=s; wl[wn].g=g; wl[wn].t=t; wn++; }
/* pending set to avoid pushing duplicates endlessly: we use the rel hash with g+... simply check rel membership on pop */

/* PDS rules applying to (p, g): generated on the fly */
static void apply(int p,int g,int t){   /* transition (p,g,t) with p a control state, g a stack symbol */
  int pv=p%NPV, d=(p/NPV)%NDS, q=p/NPV/NDS; (void)pv;
  if(g==2){ /* BOT -> 0 BOT */  int m=mid(p,0); /* (p,BOT)->(p,0 BOT) */
    push(p,0,m); if(hadd(m,2,t)){ adjpush(&out[m],2,t); for(int i=0;i<epsin[m].n;i++) push(epsin[m].t[i],2,t); }
    return; }
  int a=g; if(q==3 && a==0) return;      /* halt: no successor */
  if(PLANT && q==4 && a==1) return;        /* planted error (env PLANT): drop the rule E1 -> 1RF */
  int w=TW[q][a], mv=TM[q][a], q2=TN[q][a]; int npv = CTX? q : 0;
  if(mv>0){ int d2=dstep(d,w); if(d2<0) return; push(pid(q2,d2,npv),3,t); /* 3 = eps */ }
  else { for(int b=0;b<2;b++) for(int i=0;i<predn[d*2+b];i++){ int d2=pred[d][b][i]; int p2=pid(q2,d2,npv); int m=mid(p2,b);
        push(p2,b,m); if(hadd(m,w,t)){ adjpush(&out[m],w,t); for(int j=0;j<epsin[m].n;j++) push(epsin[m].t[j],w,t); } } }
}
/* is the stack word w[0..n-1] (then BOT if full) readable from control p?  full=1: the whole stack w BOT must be accepted */
static int readable(int p,const int*w,int n,int full){ static int *S=0,*S2=0; static char*mark=0; if(!S){ S=malloc(sizeof(int)*NQ); S2=malloc(sizeof(int)*NQ); mark=calloc(NQ,1); }
  int ns=1; S[0]=p;
  for(int k=0;k<=n;k++){ int g; if(k<n) g=w[k]; else { if(!full) return ns>0; g=2; }
    int n2=0; for(int i=0;i<ns;i++){ Adj*a=&out[S[i]]; for(int j=0;j<a->n;j++) if(a->g[j]==g && !mark[a->t[j]]){ mark[a->t[j]]=1; S2[n2++]=a->t[j]; } }
    for(int i=0;i<n2;i++) mark[S2[i]]=0; int*tt=S; S=S2; S2=tt; ns=n2; if(!ns) return 0; }
  for(int i=0;i<ns;i++) if(S[i]==FIN) return 1; return 0; }
int main(int argc,char**argv){
  if(argc<5){ fprintf(stderr,"usage: K LEML PAR CTX\n"); return 1; }
  PLANT=getenv("PLANT")?1:0;
  K=atoi(argv[1]); LEML=atoi(argv[2]); MM=atoi(argv[3]); CTX=atoi(argv[4]); JJ=getenv("JJ")?atoi(getenv("JJ")):0; PAR=(MM>=2&&MM%2==0);
  build_dfa(); NPV=CTX?7:1; NP=6*NDS*NPV; NQ=NP+2*NP+1; FIN=NQ-1;
  int st0=dfa_id0();
  hset=calloc(HS,8); out=calloc(NQ,sizeof(Adj)); epsin=calloc(NQ,sizeof(Adj));
  /* initial configuration: (A, blank, prev none) with stack BOT.  INIT rule of M08 not used: the TM itself from the blank tape. */
  int p0=pid(0,st0,CTX?6:0); push(p0,2,FIN);
  long steps=0;
  while(wn>0){ Tr x=wl[--wn]; steps++;
    if(x.g==3){ /* eps transition (p, eps, t): record; combine with rel out of t */
      if(!hadd(x.s,3,x.t)) continue; if(x.t>=NP && x.t<FIN) adjpush(&epsin[x.t],0,x.s);
      for(int i=0;i<out[x.t].n;i++) push(x.s,out[x.t].g[i],out[x.t].t[i]); continue; }
    if(x.s<NP){ if(!hadd(x.s,x.g,x.t)) continue; adjpush(&out[x.s],x.g,x.t); apply(x.s,x.g,x.t); }
    else { if(hadd(x.s,x.g,x.t)){ adjpush(&out[x.s],x.g,x.t); for(int i=0;i<epsin[x.s].n;i++) push(epsin[x.s].t[i],x.g,x.t); } }
  }
  /* report */
  long nhalt=0, nb2=0, nctl=0;
  for(int p=0;p<NP;p++){ int q=p/NPV/NDS, d=(p/NPV)%NDS, pv=p%NPV; for(int i=0;i<out[p].n;i++){ int g=out[p].g[i]; nctl++;
      if(q==3 && (g==0||g==2)){ if(!nhalt){ printf("HALT reachable: q=D d=%d (window=",d); for(int j=K-1;j>=0;j--) putchar('0'+((rw(d)>>j)&1)); printf(" cur=%d) top=%d\n",rcur(d),g);} nhalt++; }
      if(CTX&&PAR && q==1 && g==1 && pv==0){ int w=rw(d); int runodd = (w&1)? (rcur(d)&1) : 0; /* left trailing run parity (0 if last cell 0) */
        if((w&1) && runodd){ if(!nb2) printf("BCH2 reachable: B entered by A0 reading 1, left run odd (total even) d=%d\n",d); nb2++; } } } }
  /* R1A target (CTX): A entered from F, left window ends 1 0 1 0 1, stack prefix 0 1 1 0 1 */
  long nr1a=0;
  if(CTX && K>=5) for(int d=0;d<NDS;d++){ if((rw(d)&31)!=21) continue; int p=pid(0,d,5); static const int wd[5]={0,1,1,0,1};
    if(readable(p,wd,5,0)){ if(!nr1a) printf("R1A reachable (A after F, left ...10101, reads 01101) d=%d\n",d); nr1a++; } }
  printf("R1A control states %ld\n",nr1a);
  /* validation against the real TM from the blank tape: every real configuration must be accepted */
  if(argc>5){ long NST=atol(argv[5]); static unsigned char tp[1<<16]; long h=1<<15, lo=h, hi=h; int q=0, pv=CTX?6:0; long bad=0, chk=0;
    for(long st=0; st<NST; st++){
      if(st%((NST/200000)+1)==0){ int d=st0; for(long i=lo;i<h;i++){ d=dstep(d,tp[i]); if(d<0){ printf("LemmaL violated at step %ld\n",st); return 4; } }
        int wv[4096]; int n=0; long e=hi; while(e>=h && !tp[e]) e--; for(long i=h;i<=e && n<4000;i++) wv[n++]=tp[i];
        int ok=0; for(int j=0;j<4&&!ok;j++){ ok=readable(pid(q,d,pv),wv,n,1); wv[n++]=0; } chk++; if(!ok){ bad++; if(bad<5) printf("NOT ACCEPTED at step %ld q=%c\n",st,'A'+q); } }
      int a=tp[h]; if(q==3&&a==0){ printf("real halt?\n"); break; } int w=TW[q][a], mv=TM[q][a], q2=TN[q][a];
      tp[h]=w; if(h<lo) lo=h; if(h>hi) hi=h; h+=mv; if(h<lo) lo=h; if(h>hi) hi=h; if(CTX) pv=q; q=q2; if(h<10||h>(1<<16)-10){ printf("tape edge\n"); break; } }
    printf("VALID checked %ld configurations, not accepted %ld\n",chk,bad); }
  printf("K=%d LEML=%d PAR=%d CTX=%d  worklist steps %ld  rel %ld  control transitions %ld  HALT-trans %ld  BCH2-trans %ld\n",K,LEML,PAR,CTX,steps,hcnt,nctl,nhalt,nb2);
  return 0;
}
