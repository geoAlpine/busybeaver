#include <math.h>
/* agIB_seg.c (agent IB, 2027-01-02): agHR_seg.c + IB print lines (env IB) only: IBX = per explicit segment, the crossings of
 * its watched edge (kind 1 bottom call: g0 = z0+|h|, the left end of the created word; kind 2/3: b0, the left edge of token 1)
 * as a list of (direction, new state, cell read); IBD (env IBD) = the same at every pair boundary of the token eaten at a bottom call;
 * IBT = token-mode tile classes (width k, odd, state, parity of X); IBF = every explicit F step (after a C0), by place and the cell F reads (cumulative; IBFE at every change of the epoch count). Otherwise unchanged.
 * agHR_seg.c (agent HR, 2027-01-02): agFZ_seg.c + HR lines (env HR; see hr_snap). Otherwise unchanged.
 * agFZ_seg.c (agent FZ, 2027-01-01): agFV_seg.c with larger limits (NL 128, MAXT 40000; TSZ kept at 2^21: 2^23 gives a spurious bn underflow in epoch 19, cause not traced) and env FZLAST: with SAVE, save the state at the boundary a = MAXEPOCH+1 and stop there (one epoch per run from a LOAD). Otherwise unchanged.
 * agFV_seg.c (agent FV, 2027-01-01): agFU_seg.c + FV dumps (FVW: whole word at epoch ends; FVU: U at the first START; FUVS W0: first 8 tokens of W). Base: agFR_seg.c + FU instrumentation. FU AL: alignment check of every explicit E-call onto a 0 cell x < b of each tracked region (trailing 01-run parity, AGFU Lemma FU-1). FU IN: calls inside the trailing 01-run. FUCNT: calls per cell per epoch. FUVAL: right-anchored value V = n_Z + sum_{G0} c_i of the word at each epoch boundary. FURV: remaining R-node value at calls 2..10 into Z. FUVS (env): V at every explicit bottom-call segment start. FUPH: leading G0(4) chains at fresh calls. FUBOT/FURE (env): dumps. See AGFU_2027-01-01.md. */
/* agFR_seg.c (agent FR, 2027-01-01): agFQ_seg.c + FR instrumentation of the right-end region Z_a = [f_a+7, oo) of each epoch
   (f_a = the k'=6 START at hi-16). Every crossing of the edge (b-1,b) of a tracked region must be a token call (E onto b, c(b)=0)
   or a token return (A1 at b); after the k-th return [b,hi] must equal S_{k+1} of AGFR. Histograms of the call index k by segment
   kind and head; the index at every epoch end. See AGFR_2027-01-01.md. */
/* agFQ_seg.c (agent FQ, 2027-01-01): agFN_seg.c + FQ instrumentation: TRSEG/TR traces (env FQA,FQB), grid crossings of B at bottom calls (FQ GRID), per-segment signatures (env FQSIG: SIG lines h, end, eaten token width/state, out = [z',z0+|h|), Bnew), the gadget-level (LW) check for h=010/01011 segments (FQ LW), front uniqueness at bottom calls and L2 stops (FQ FU, FQ L2STOP). Usage as agEF_acc. See AGFQ_2026-12-31.md. */
/* agFN_seg.c (agent FN, 2026-12-31): agFK_acc.c + a classification of every explicit segment (start kind: bottom call / C overflow; end kind; head extent relative to b, z and open k=2 windows; k2 ENDs not at a bottom call) and the C-overflow shapes. FN lines. Usage as agEF_acc.
 * agFK_acc.c (agent FK, 2026-12-31): agFH_acc.c + classification of every k=2 window: first switch after the END (1 = contract return at z = xp, 2 = return at another z, 3 = dissolution, 4 = return into C at b = xp), z/b at the entry, explicit steps near xp while the window is open (FK near), dissolutions and overflows while open. Usage as agEF_acc. */
/* agFH_acc.c (agent FH, 2026-12-31): agEF_acc.c (agent EF) with AGFH's R-event checks added in the explicit steps
 *   (FH lines: k=2 ENDs and condition (K2), first entries of k=2 windows, END-A at xp-4, R1..R5 windows, zero-run-3 TURNs).
 *   Token-mode steps are not checked: there the R events are excluded by AGFH Theorem FH-T.  Original header:
 * agEF_acc.c (agent EF, 2026-12-31): accelerated simulator for F06 = 1RB0LD_1LC1RE_1LF0RA_1LA1LD_1RC0RE_---1LC.
 *
 * The tape is kept explicitly (a few thousand cells), the time T is a big integer.  Two kinds of segments:
 *  - EXPLICIT: plain table steps.  Every E0 is checked against the H' pattern 1101?0 (and F0 = halt).
 *  - TOKEN: the region [cL,b) is the counter C (aligned 00/11 pairs, LSB at (b-2,b-1)) and [b,z) is a word of
 *    even tokens tau_1..tau_m (widths 4..10, AGDV §3.1: G(0)=0 1 0 1^{2k+1}, G(1)=0 1^{2k+3}, R-nodes 1011+k pairs).
 *    The head moves between them only through the certified interfaces (call = E onto u_j, return = D onto z_j-1
 *    with c(z_j)=0).  The token automata (agDV_tokens.rule, RULES OK 23) and Lemma CI (CID) give, per edge:
 *       L0 left call -> exit R, w steps;  R ctr r<P-1 return -> exit R, 4*t1(r)+3;  R ctr P-1 return -> exit L, w;
 *       L1 left call -> exit L, 5 steps;  C return at value c<2^d-1 -> CI, 4*t1(c)+3 steps, E onto b.
 *    These are applied in batches (closed forms with popcounts), so 2^k loops cost O(k) work.
 *  Switches: a token segment ends at a bottom call (head onto z in E; L-words found at z are first absorbed) or at
 *  a C overflow (return into C when C is all 11).  An explicit segment hands back at a contract return
 *  (left move z->z-1 in D with c(z)=0); a non-contract left move off z dissolves tau_m into explicit cells;
 *  a right move onto b in E (C invalid, head left of U) is a core start; with no U and no C, any right move in E
 *  onto x with c(x)=0, a pair at (x-2,x-1) and an L-word at x starts a new C|U.
 *  Token cells never extend beyond hi-13, so AGDS's tail window [hi-12,hi] is always explicit.
 *
 * Usage: agEF_acc MAXEPOCH LIMIT_EXPLICIT CKLIMIT CKEVERY [flags]
 *   stops after the prefix count a reaches MAXEPOCH+1 (or the explicit-step budget is used up)
 *   CK lines (time, hash) for every CKEVERY-th segment switch with T <= CKLIMIT (for agEF_chk).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

/* ---------------- big integers (unsigned) ---------------- */
#define NL 128
typedef struct { uint64_t w[NL]; } bn;
static int NLU=NL; /* limbs in use; every operation checks for carry out of limb NLU-1 and aborts */
static void bz(bn*a){ memset(a,0,sizeof *a); }
static void bset(bn*a,uint64_t v){ bz(a); a->w[0]=v; }
static int bisz(const bn*a){ for(int i=0;i<NLU;i++) if(a->w[i]) return 0; return 1; }
static int bncmp(const bn*a,const bn*b){ for(int i=NLU-1;i>=0;i--){ if(a->w[i]!=b->w[i]) return a->w[i]<b->w[i]?-1:1; } return 0; }
static void badd(bn*a,const bn*b){ unsigned __int128 c=0; for(int i=0;i<NLU;i++){ c+=(unsigned __int128)a->w[i]+b->w[i]; a->w[i]=(uint64_t)c; c>>=64; } if(c){fprintf(stderr,"bn overflow\n");exit(3);} }
static void baddu(bn*a,uint64_t v){ bn t; bset(&t,v); badd(a,&t); }
static void bsub(bn*a,const bn*b){ unsigned __int128 br=0; for(int i=0;i<NLU;i++){ unsigned __int128 x=(unsigned __int128)a->w[i]-b->w[i]-br; a->w[i]=(uint64_t)x; br=(x>>64)?1:0; } if(br){fprintf(stderr,"bn underflow\n");exit(3);} }
static void bsubu(bn*a,uint64_t v){ bn t; bset(&t,v); bsub(a,&t); }
static void bshl(bn*a,int k){ if(!k) return; if(a->w[NLU-1]>>(64-k)){fprintf(stderr,"bn shl overflow\n");exit(3);} for(int i=NLU-1;i>0;i--) a->w[i]=(a->w[i]<<k)|(a->w[i-1]>>(64-k)); a->w[0]<<=k; }
static void bshr(bn*a,int k){ if(!k) return; for(int i=0;i<NLU-1;i++) a->w[i]=(a->w[i]>>k)|(a->w[i+1]<<(64-k)); a->w[NLU-1]>>=k; }
static void bmulu(bn*a,uint64_t v){ unsigned __int128 c=0; for(int i=0;i<NLU;i++){ c+=(unsigned __int128)a->w[i]*v; a->w[i]=(uint64_t)c; c>>=64; } if(c){fprintf(stderr,"bn mul overflow\n");exit(3);} }
static int bpop(const bn*a){ int p=0; for(int i=0;i<NLU;i++) p+=__builtin_popcountll(a->w[i]); return p; }
static int bbit(const bn*a,int i){ return (a->w[i>>6]>>(i&63))&1; }
static void bpow2(bn*a,int d){ bz(a); if(d>=NLU*64){fprintf(stderr,"bn pow2 overflow\n");exit(3);} a->w[d>>6]=1ULL<<(d&63); }
static int bt1(const bn*a){ int r=0; for(int i=0;i<NLU;i++){ if(a->w[i]==~0ULL){ r+=64; continue; } r+=__builtin_ctzll(~a->w[i]); break; } return r; }
static int bbits(const bn*a){ for(int i=NLU-1;i>=0;i--) if(a->w[i]) return i*64+64-__builtin_clzll(a->w[i]); return 0; }
static void bstr(const bn*a,char*out){ bn t=*a; char buf[12000]; int n=0; if(bisz(&t)){strcpy(out,"0");return;}
  while(!bisz(&t)){ unsigned __int128 r=0; for(int i=NLU-1;i>=0;i--){ r=(r<<64)|t.w[i]; t.w[i]=(uint64_t)(r/10000000000000000000ULL); r%=10000000000000000000ULL; }
    uint64_t rr=(uint64_t)r; for(int j=0;j<19;j++){ buf[n++]='0'+rr%10; rr/=10; } }
  while(n>1&&buf[n-1]=='0') n--; for(int i=0;i<n;i++) out[i]=buf[n-1-i]; out[n]=0; }
static uint64_t blow(const bn*a){ return a->w[0]; }
static int bfits(const bn*a){ for(int i=1;i<NLU;i++) if(a->w[i]) return 0; return 1; }
/* T += k*v */
static void baddmul(bn*T,const bn*k,uint64_t v){ bn t=*k; bmulu(&t,v); badd(T,&t); }
/* sum_{x=c}^{c+n-1} (4 t1(x)+3) = 7n + 4pop(c) - 4pop(c+n) */
static void ci_cost(bn*T,const bn*c,const bn*n){ bn e=*c; badd(&e,n); baddmul(T,n,7); baddu(T,4ULL*bpop(c)); bn p; bset(&p,4ULL*bpop(&e)); bsub(T,&p); }

/* ---------------- machine ---------------- */
static const int WT[6][2]={{1,0},{1,1},{1,0},{1,1},{1,0},{-1,1}};
static const int MV[6][2]={{1,-1},{-1,1},{-1,1},{-1,-1},{1,1},{0,-1}};
static const int NX[6][2]={{1,3},{2,4},{5,0},{0,3},{2,4},{-1,2}};
enum{SA,SB,SC,SD,SE,SF};
#define TSZ (1<<21)
#define ORG (TSZ/2)
static unsigned char tp[TSZ];
static int H=ORG,S=SA; static int lo=ORG,hi=ORG;
static bn T;                   /* exact time */
static long fh_k2=0,fh_k2bad=0,fh_r[6]={0},fh_z3[2]={0},fh_endA4=0,fh_ent[5]={0},fh_r4near=0,fh_unres=0,fh_ch0=0,fh_ch1=0;
static int pend_x[256],pend_n=0,pend_s[256]; static long pend_e[256]; static int pend_mx[256], pend_dis[256], pend_ovf0[256]; static long fk_mxhist[64], fk_dis_tot=0, fk_ovf_tot=0; static long fk_cls[8][4]; static long fk_emax=0;
static void fh_print(const char*tag){ printf("FH %s k2=%ld k2_with_a0_c2one=%ld entries(l=-2..2)=%ld,%ld,%ld,%ld,%ld unresolved=%ld pending=%d endA_at_xp-4=%ld R1even=%ld R1odd=%ld R2=%ld R3=%ld R4=%ld R5=%ld z3TURN(even,odd)=%ld,%ld endA_run4=%ld CH0=%ld CH1=%ld\n",
  tag,fh_k2,fh_k2bad,fh_ent[0],fh_ent[1],fh_ent[2],fh_ent[3],fh_ent[4],fh_unres,pend_n,fh_endA4,fh_r[0],fh_r[1],fh_r[2],fh_r[3],fh_r[4],fh_r[5],fh_z3[0],fh_z3[1],fh_r4near,fh_ch0,fh_ch1); }
static uint64_t texp=0;        /* explicit steps not yet added to T */
static uint64_t nexp_total=0;  /* total explicit steps */

/* C */
static int Cvalid=0,b=0,d=0; static bn cval;
/* tokens 1..m */
#define MAXT 40000
static int m=0,z=0; static int tu[MAXT+2],tk[MAXT+2],todd[MAXT+2]; static uint64_t ts[MAXT+2];
/* even token (todd=0): width 2k+4, P=2^k, L-states 0=0 1 0 1^{2k+1}, 1=0 1^{2k+3}; R: 1011+k pairs.
   odd token (todd=1, k>=2): width 2k+3, P=2^{k-1}, L-states 0=0 1 0 1^{2k}, 1=0 1^{2k+2}, 2=0 1 1 0 1^{2k-1} (a call into state 2 = stop);
   R: 10110+(k-1) pairs. */
#define KMAX 40
static bn Aa[MAXT+3];

static int tw(int i){ return todd[i]?2*tk[i]+3:2*tk[i]+4; }
static int tlg(int i){ return todd[i]?tk[i]-1:tk[i]; }
static uint64_t tP(int i){ return 1ULL<<tlg(i); }
static int ODD=1;
static int parse_L(int x,int*k,int*bit,int*odd){
  if(tp[x]!=0||tp[x+1]!=1) return 0;
  if(tp[x+2]==0){ int r=0; while(r<2*KMAX+5&&tp[x+3+r]) r++; if(r>2*KMAX+1) return 0;
    if(r&1){ *k=(r-1)/2; *bit=0; *odd=0; return r+3; }
    if(ODD&&r>=4){ *k=r/2; *bit=0; *odd=1; return r+3; } return 0; }
  int r=0; while(r<2*KMAX+7&&tp[x+1+r]) r++; if(r>2*KMAX+3) return 0;
  if(r&1){ if(r<3) return 0; *k=(r-3)/2; *bit=1; *odd=0; return r+1; }
  if(ODD&&r>=6){ *k=(r-2)/2; *bit=1; *odd=1; return r+1; } return 0; }
static void parse_C(void){ d=0; bz(&cval);
  while(d<NL*64-200){ int p=b-2*d-2; if(p<2||p<lo) break; if(tp[p]!=tp[p+1]) break; if(tp[p]) cval.w[d>>6]|=1ULL<<(d&63); d++; } }
static void write_token(int i,int Rside){ int u=tu[i],w=tw(i),q=tlg(i);
  if(!Rside){ for(int y=u;y<u+w;y++) tp[y]=1; tp[u]=0;
    if(ts[i]==0) tp[u+2]=0; else if(ts[i]==2) tp[u+3]=0; }
  else { tp[u]=1;tp[u+1]=0;tp[u+2]=1;tp[u+3]=1; int o=u+4; if(todd[i]) tp[o++]=0;
    for(int j=0;j<q;j++){ int bit=(int)((ts[i]>>(q-1-j))&1); tp[o+2*j]=bit; tp[o+1+2*j]=bit; } } }
static void materialize(int lev){ /* tokens < lev are R-side */
  if(Cvalid) for(int i=0;i<d;i++){ int bit=bbit(&cval,i); tp[b-2*i-2]=bit; tp[b-2*i-1]=bit; }
  for(int i=1;i<=m;i++) write_token(i,i<lev); }

/* ---------------- logging ---------------- */
static uint64_t CKLIMIT=0; static long CKEVERY=1; static long nswitch=0;
static uint64_t hash_tape(void){ uint64_t h=1469598103934665603ULL; int a=lo-5,e=hi+5; while(a<e&&!tp[a]) a++; while(e>a&&!tp[e]) e--;
  h^=(uint64_t)(a-ORG)+1000000; h*=1099511628211ULL; for(int y=a;y<=e;y++){ h^=tp[y]; h*=1099511628211ULL; }
  h^=(uint64_t)(H-ORG)+7777777; h*=1099511628211ULL; h^=(uint64_t)S; h*=1099511628211ULL; return h; }
static void ck(const char*why){ nswitch++; if(CKEVERY<=0||nswitch%CKEVERY) return; bn tt=T; baddu(&tt,texp); if(!bfits(&tt)||blow(&tt)>CKLIMIT) return;
  printf("CK %llu %016llx %s\n",(unsigned long long)blow(&tt),(unsigned long long)hash_tape(),why); }
static char sbuf[12000];
static const char* tstr(void){ bn tt=T; baddu(&tt,texp); bstr(&tt,sbuf); return sbuf; }

/* statistics per epoch */
static int epoch_a=0; static int invisit=0,vw=0; /* prefix count at the last overflow */
static long n_stop=0,n_batch=0,n_aops=0; static long n_lext=0,n_ovf=0,n_diss=0,n_core=0,n_gen=0,n_bot=0,n_ret=0,n_start=0,n_k2=0,n_visit=0,n_es_bad=0,n_e0=0,n_cdiss=0,n_absorb=0;

/* AGDS tail-visit table */
static const char* TVW[10]={"1111010110101","1110111010101","0111011110101","0101011110101","0111010110101",
  "0101010110101","1101101010101","0101101010101","1101001010101","0101001010101"};
static const int TVS[10]={SE,SE,SE,SE,SE,SE,SA,SA,SA,SA};

static int count_prefix(void){ /* number of 11010 blocks right after the left junk, read from the left end */
  int y=lo; while(y<hi&&!tp[y]) y++; /* first 1 */
  /* observed left end: 1 0 1 0 (11010)^a ...; count from y */
  int a=0; int p=y; if(tp[p]==1&&tp[p+1]==0&&tp[p+2]==1&&tp[p+3]==0) p+=4;
  while(tp[p]==1&&tp[p+1]==1&&tp[p+2]==0&&tp[p+3]==1&&tp[p+4]==0){ a++; p+=5; } return a; }

static bn fv_t0; static int fv_t0set=0;
static void dump_tape(const char*tag){ if(fv_t0set){ bn tt=T; baddu(&tt,texp); bsub(&tt,&fv_t0); char q[12000]; bstr(&tt,q); printf("FVDT %s dt=%s\n",tag,q); } printf("%s t=%s lo=%d b=%d z=%d m=%d d=%d H=%d S=%c : ",tag,tstr(),lo-ORG,b-ORG,z-ORG,m,d,H-ORG,'A'+S);
  int a=lo, e=hi; for(int y=a;y<=e;y++){ if(y==H) putchar('['); putchar('0'+tp[y]); } putchar('\n'); }

/* ---------------- token mode ---------------- */
enum{EV_CALL,EV_RET};
static int ngram(int x); static long fq_l2h[8];
/* returns: 0 = went explicit */
static int verbose=0;
static uint64_t S0i(int i){ uint64_t P=tP(i), w=tw(i); return 2*w+7*(P-1)-4*tlg(i); }

/* X complete calls into the single token i (no stop inside); returns the number of calls it makes to the right */
static double fu_cnt[1<<22]; static double bnd(const bn*a){ double r=0; for(int q=NL-1;q>=0;q--) r=r*18446744073709551616.0+(double)a->w[q]; return r; }
static long ib_tc[KMAX+2][2][3][2];
static void tok_calls(int i,bn*X){ if(bisz(X)) return; fu_cnt[tu[i]]+=bnd(X); ib_tc[tk[i]<=KMAX?tk[i]:KMAX+1][todd[i]][ts[i]<3?ts[i]:2][X->w[0]&1]++;
  if(!todd[i]){ bn n0=*X; if(ts[i]==0){ baddu(&n0,1); } bshr(&n0,1); bn n1=*X; bsub(&n1,&n0);
    baddmul(&T,&n0,S0i(i)); baddmul(&T,&n1,5); ts[i]^=(X->w[0]&1); *X=n0; bshl(X,tk[i]); return; }
  if(!bfits(X)||blow(X)>2){ fprintf(stderr,"odd token over-called\n"); exit(4);} uint64_t x=blow(X);
  if(ts[i]==1){ baddu(&T,5); ts[i]=0; x--; } else if(ts[i]==2){ fprintf(stderr,"odd L2 called\n"); exit(4);} 
  if(x==0){ bz(X); return; } if(x>1||ts[i]!=0){ fprintf(stderr,"odd token over-called 2\n"); exit(4);} 
  baddu(&T,S0i(i)); ts[i]=2; bset(X,tP(i)); }
static void complete_batch(int j,const bn*Xin){ bn X=*Xin;
  for(int i=j;i<=m;i++){ if(bisz(&X)) return; tok_calls(i,&X); }
  if(!bisz(&X)){ fprintf(stderr,"complete_batch reached bottom\n"); exit(4);} }

static int hr_wide(void){ static int w=-1; if(w<0) w=getenv("HRWIDE")!=0; return w; } /* HR: env HRWIDE widens the limb bound (needed for K = 1568 over s14) */
static long n_iter=0; static int Avalid=0; static long n_desc=0;
static void fA(int i){
  if(!todd[i]){ bn g=Aa[i+1]; baddu(&g,(1ULL<<tk[i])-1); bshr(&g,tk[i]); bshl(&g,1); if(ts[i]==0) bsubu(&g,1); Aa[i]=g; return; }
  if(ts[i]==2){ bset(&Aa[i],1); return; }
  bn Pp; bset(&Pp,tP(i)); int fits = bncmp(&Aa[i+1],&Pp)<=0;  /* stop below within the first round, or at this token's L2 */
  bset(&Aa[i], (fits?1:2) + (ts[i]==1?1:0)); }
static int bnlimbs(const bn*a){ for(int i=NL-1;i>=0;i--) if(a->w[i]) return i+1; return 0; }
static void token_mode(int ev,int j){
  Avalid=m+2;
  { int L=2*bnlimbs(&T)+d/64+6+(hr_wide()?(m+64)/32+(hi-z)/200+2:0); NLU = L<NL?L:NL; } /* HR: + (m+64)/32 + (hi-z)/200 + 2 limbs, room for the stop indices A_i <= 2^(tokens+1) of a long word over a small T (K = 1568 over the s14 context) */
  for(;;){ if(verbose&&++n_iter%300000==0){ printf("ITER ev=%d j=%d m=%d d=%d T=%s ts:",ev,j,m,d,tstr()); for(int i=1;i<=m;i++) printf(" %d/%llu",tk[i],(unsigned long long)ts[i]); printf("\n"); fflush(stdout);} 
    if(ev==EV_CALL){
      if(j==m+1){ int ab=0; for(;;){ int k,bit,w,od; if(m>=MAXT) break; w=parse_L(z,&k,&bit,&od); if(!w) break; if(z+w-1>hi-13) break; m++; tu[m]=z; tk[m]=k; ts[m]=bit; todd[m]=od; z+=w; ab++; }
        if(!ab){ n_bot++; materialize(m+1); H=z; S=SE; ck("bot"); return; } n_absorb+=ab; Avalid=m+2; }
      n_batch++; n_aops+=m-j+1;
      /* A_j = index of the call into j (from now) that contains the next stop; kept incrementally (Avalid) */
      if(Avalid>m+1||Avalid<j){ Avalid=m+1; }
      bset(&Aa[m+1],1);
      for(int i=Avalid-1;i>=j;i--) fA(i);
      Avalid=j;
      bn Cap=Aa[j]; bsubu(&Cap,1);
      bn rem; if(j==1){ bpow2(&rem,d); bsub(&rem,&cval); } else bset(&rem,tP(j-1)-ts[j-1]);
      if(bncmp(&rem,&Cap)<=0){
        complete_batch(j,&rem); bsub(&Aa[j],&rem);
        bn n=rem; bsubu(&n,1);
        if(j==1){ ci_cost(&T,&cval,&n); badd(&cval,&n); }
        else { bn c; bset(&c,ts[j-1]); ci_cost(&T,&c,&n); ts[j-1]+=blow(&n); }
        ev=EV_RET; j=j-1; continue;
      } else {
        bn n=Cap;
        if(j==1){ ci_cost(&T,&cval,&n); badd(&cval,&n); }
        else { bn c; bset(&c,ts[j-1]); ci_cost(&T,&c,&n); ts[j-1]+=blow(&n); }
        { bn keep=Aa[j]; bset(&Aa[m+1],1); for(int i=m;i>=j;i--) fA(i); if(bncmp(&keep,&Aa[j])){ fprintf(stderr,"incremental A mismatch\n"); exit(4);} n_desc++; }
        Avalid=m+2;
        int stop=m+1;
        for(int i=j;i<=m;i++){ bn nc=Aa[i]; bsubu(&nc,1); bn X=nc; uint64_t ts0=ts[i]; fu_cnt[tu[i]]+=1; tok_calls(i,&X); /* complete calls first */
          if(todd[i]&&ts[i]==2){ stop=i; if(!bisz(&X)) complete_batch(i+1,&X); break; }
          if(ts[i]!=0){ fprintf(stderr,"descent parity\n"); exit(4);} 
          bn n0; if(!todd[i]){ n0=nc; if(ts0==0) baddu(&n0,1); bshr(&n0,1); bshl(&n0,tk[i]); } else bz(&n0);  /* calls already made to the right */
          bn rr=Aa[i+1]; bsub(&rr,&n0); if(!bfits(&rr)||blow(&rr)<1||blow(&rr)>tP(i)){ fprintf(stderr,"descent r\n"); exit(4);} 
          uint64_t rv=blow(&rr); baddu(&T,(uint64_t)tw(i)+7*(rv-1)); bsubu(&T,4ULL*__builtin_popcountll(rv-1)); ts[i]=rv-1; }
        if(stop<=m){ n_stop++; { int g=ngram(z); int hh = g<0?7:(g/16>4?6:g/16); fq_l2h[hh]++; int no=0; for(int i=1;i<=m;i++) no+=todd[i]; if(no!=1) fq_l2h[5]++; } materialize(stop); m=stop-1; z=tu[stop]; }
        ev=EV_CALL; j=m+1; continue;
      }
    } else { /* RET into level j */
      if(j==0){ bn full; bpow2(&full,d); bsubu(&full,1);
        if(bncmp(&cval,&full)==0&&d>=1&&d-1<=KMAX&&m<MAXT&&tp[b-2*d-2]==1&&tp[b-2*d-1]==0){
          /* left extension: [b-2d-2,b) = 1 0 (11)^d is an R-node of width 2d+2 in its last counter state */
          for(int i=m;i>=1;i--){ tu[i+1]=tu[i]; tk[i+1]=tk[i]; ts[i+1]=ts[i]; todd[i+1]=todd[i]; } m++;
          tu[1]=b-2*d-2; tk[1]=d-1; todd[1]=0; ts[1]=(1ULL<<(d-1))-1; b=tu[1]; parse_C(); n_lext++; Avalid=m+2; ev=EV_RET; j=1; continue; }
        if(bncmp(&cval,&full)==0){ n_ovf++; materialize(1); H=b-1; S=SD; Cvalid=0; ck("ovf"); return; }
        int r=bt1(&cval); baddu(&T,4ULL*r+3); baddu(&cval,1); ev=EV_CALL; j=1; continue; }
      uint64_t P=tP(j);
      if(ts[j]<P-1){ baddu(&T,4ULL*__builtin_ctzll(~ts[j])+3); ts[j]++; ev=EV_CALL; j=j+1; continue; }
      baddu(&T,tw(j)); ts[j]=todd[j]?2:1; ev=EV_RET; j=j-1; continue;
    }
  }
}

static char segdump[20000]; static int seg_reset=1; static uint64_t seg0=0; static int segH=0,segS=0; static uint64_t SEGMIN=1000000;
#define SEG(w) do{ fn_segend(w);  uint64_t L=nexp_total-seg0; if(L>=SEGMIN){ printf("SEG len=%llu from H-b=%d S=%c to H-b=%d (%s) m=%d d=%d z-b=%d hi-b=%d t=%.3e\n",(unsigned long long)L,segH-b,'A'+segS,H-b,w,m,d,z-b,hi-b,0.0); dump_tape("SEGT"); printf("TOKS"); for(int i=1;i<=m;i++) printf(" %d:%d/%llu",tu[i]-b,tk[i],(unsigned long long)ts[i]); printf("\n"); printf("SEGSTART %s\n",segdump); } }while(0)
static void flushT(void){ baddu(&T,texp); texp=0; }
/* ---- FN instrumentation ---- */

static const char *FR_S[14]={"0111010101","0101010101","0111011110101","0101011110101","0111010110101","0101010110101","011101101010101","010101101010101","011101001010101","010101001010101","01111110111010101","01011110111010101","01101110111011110101","01001110111011110101"};
static long fr_b[4]; static int fr_k[4], fr_n=0; static long fr_bad=0, fr_cont=0, fr_calls=0, fr_hist[16][4][8], fr_newr=0, fr_eat=0;
static void ib_start(void); static void fr_new(long b); static void fr_segcall(void); static void fu_rval(int kk,long bb); static void fu_vseg(void);
static int fs_kind=0,fs_minH,fs_maxH,fs_b0,fs_z0,fs_hi0,fs_m0,fs_d0,fs_nwin,fs_wx,fs_l2; static long fs_nstop_prev=0; static uint64_t fs_seg0;
static long fn_cnt[4][6]; static int fn_maxb[4][6],fn_minb[4][6],fn_maxz[4][6],fn_minz[4][6]; static uint64_t fn_maxst[4][6];
static long fn_win_cnt[4][6]; static int fn_win_maxrel[4][6]; static long fn_l2win=0,fn_l2=0,fn_k2bz=0,fn_k2tail=0,fn_k2oth=0,fn_ovfshape=0,fn_k2bzpos[3];
static int fn_endcode(const char*w){ if(!strcmp(w,"ret")) return 0; if(!strcmp(w,"ret0")) return 1; if(!strcmp(w,"core")) return 2; if(!strcmp(w,"gen")) return 3; return 4; }
static int FNOVF=0; static int fs_arr=-1; static int fs_tu[4],fs_tw[4],fs_ts[4],fs_tod[4],fs_nt; static long fn_ovfprint=0;
#define NNH 8
static long fn_r4[3],fn_r4p=0,fn_z3[3][2],fn_z3pos[64],fn_z3n[32];
static long fn_k2l2[2][8]; static int fn_hb_last=0; static long fn_hb[2][8][6];
static const char* NH[NNH]={"","011","010","01111","01011","0111111","011111111","0 1^{2j},j>=5"};
static long fn_ng[2][NNH+1], fn_ngbad_print=0, fn_tl[2][11];
static int body_ok(int a,int e){ /* [a,e) is (0 1^{odd})* */ int y=a; while(y<e){ if(tp[y]!=0) return 0; y++; int r=0; while(y<e&&tp[y]){ r++; y++; } if(!(r&1)) return 0; } return 1; }
static int ngram(int x){ /* returns head index or -1: tape [x,hi] = NH[h] (0 1^odd)* TVwindow */
  int ts=hi-12; if(ts<x) return -2; char wb[14]; for(int i=0;i<13;i++) wb[i]='0'+tp[ts+i]; wb[13]=0; int tv=-1; for(int v=0;v<10;v++) if(!strcmp(wb,TVW[v])) tv=v; if(tv<0) return -3;
  if(tp[x]==0){ int r=0; while(x+1+r<ts&&tp[x+1+r]) r++; if(r>=6&&!(r&1)&&body_ok(x+1+r,ts)) return (r==6?5:(r==8?6:7))*16+tv; }
  for(int h=0;h<5;h++){ int L=strlen(NH[h]); if(x+L>ts) continue; int ok=1; for(int i=0;i<L;i++) if(tp[x+i]!='0'-'0'+NH[h][i]-'0') ok=0; if(ok&&body_ok(x+L,ts)){ int y=x+L,nb=0,r1=0; while(y<ts){ y++; int r=0; while(y<ts&&tp[y]){r++;y++;} if(nb==0) r1=r; nb++; } fn_hb_last=(nb>2?2:nb)*2+(r1==1); return h*16+tv; } }
  return -1; }
static void fn_ngcheck(int which,int x){ int g=ngram(x); if(g<0){ fn_ng[which][NNH]++; if(fn_ngbad_print++<40){ printf("FN NGBAD which=%d code=%d m=%d hi-x=%d N=",which,g,m,hi-x); for(int y=x;y<=hi&&y<x+300;y++) putchar('0'+tp[y]); printf("\n"); } } else { fn_ng[which][g/16]++; fn_tl[which][g%16]++; if(g/16<5) fn_hb[which][g/16][fn_hb_last]++; } }
static long fq_nbot=0; static int fq_tr=0; static long FQA=-1,FQB=-1; static int fq_prevS=-1;

static int lw_on=0,lw_o=0,lw_open=0; static long lw_calls=0,lw_viol[4],lw_segs=0,lw_vprint=0; static long lw_tailcalls=0;
static int lw_blocks(int a,int e){ int y=a; while(y<e){ if(tp[y]!=0) return 0; y++; int q=0; while(y<e&&tp[y]){q++;y++;} if(!(q&1)) return 0; } return 1; }
static void lw_step(int ph,int nh){ if(!lw_on) return;
  if(lw_open){ if(ph==lw_o&&nh==lw_o-1){ lw_open=0; if(!(S==SD&&tp[lw_o]==0)){ lw_viol[0]++; if(lw_vprint++<20) printf("LWV return S=%c c=%d hi-o=%d\n",'A'+S,tp[lw_o],hi-lw_o); lw_on=0; } } return; }
  if(nh>ph&&nh>=lw_o-0&&nh>=fs_z0){ /* entering >= o ? */ }
  if(nh>ph){ /* right move: a call if E onto x<=o with [x,o) blocks and c(x)=0 */
    if(nh>=lw_o){ if(S==SE&&tp[nh]==0&&nh==lw_o){ lw_open=1; lw_calls++; if(hi-nh<=13) lw_tailcalls++; return; } lw_viol[1]++; if(lw_vprint++<20) printf("LWV enter S=%c nh-o=%d hi-o=%d\n",'A'+S,nh-lw_o,hi-lw_o); lw_on=0; return; } }
}
static long fu_ph[4][8][8]; /* [kind][j0][next type] */
static void fu_fresh(int x,int kind){ /* kind 0: lw_e with [x,o)=01 ; 1: lw_e other prepend ; 2: h=010 start (x=z+3) ; 3: h=01011 start (x=z+5) */
  int y=x, j0=0, nt=7; for(int q=0;q<64;q++){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w){ nt=6; break; } if(od){ nt=5; break; } if(w==4&&bit==0){ j0++; y+=w; continue; } nt = (bit==1)? (w==4?0:1) : (w==6?2:3); break; }
  if(j0>7) j0=7; fu_ph[kind][j0][nt]++; }
static void fu_phrep(void){ const char*KN[4]={"lw01","lwrun","h010","h01011"}; const char*NT[8]={"G1w4","G1w>=6","G0w6","G0w>=8","-","odd","noparse","?"};
  for(int a=0;a<4;a++) for(int j=0;j<8;j++) for(int t=0;t<8;t++) if(fu_ph[a][j][t]) printf("FUPH %s leadingG0w4=%d then=%s : %ld\n",KN[a],j,NT[t],fu_ph[a][j][t]); }
static void lw_e(void){ /* called at E-events (S==SE, c(H)=0) when no call is open: eager call at x<o */
  if(!lw_on||lw_open) return; int x=H; if(x<lw_o&&x>=fs_z0-100000&&lw_blocks(x,lw_o)){ fu_fresh(x,(lw_o-x==2)?0:1); lw_o=x; lw_open=1; lw_calls++; if(hi-x<=13) lw_tailcalls++; } }
static int fq_gp[4000],fq_ng=0,fq_h=-1,fq_lastpart=0,fq_on=0; static long fq_viol[6][8][2], fq_nseg[6]; static long fq_vprint=0; static int fq_first[4000];
static long fq_vkind[6][3][64];
static int fq_tw0[8],fq_ts0[8],fq_to0[8],fq_nt0,fq_m0; static unsigned char fq_old[400000]; static int fq_z0,fq_ts_; static long fq_sig_n=0;
static long fq_fu[6][4];
static void fq_gridstart(void){ fq_m0=m; fq_nt0=0; for(int i=m;i>=1&&fq_nt0<8;i--){ fq_tw0[fq_nt0]=tw(i); fq_ts0[fq_nt0]=(int)ts[i]; fq_to0[fq_nt0]=todd[i]; fq_nt0++; } fq_z0=z; fq_ts_=hi-12; for(int y=z;y<=hi&&y-z<400000;y++) fq_old[y-z]=tp[y]; fq_on=0; int g=ngram(z); if(g<0) { fq_h=5; return; } int h=g/16; if(h>4){ fq_h=5; return;} fq_h=h; fq_nseg[h]++; int L=strlen(NH[h]); int ts=hi-12; int y=z+L; fq_ng=0; fq_gp[fq_ng++]=y; fq_lastpart=0;
  while(y<ts){ int r=0; while(y+1+r<ts&&tp[y+1+r]) r++; if(r==1){ int y2=y+2; if(y2>=ts){ fq_lastpart=1; y=ts; break;} int r2=0; while(y2+1+r2<ts&&tp[y2+1+r2]) r2++; y=y2+1+r2; } else y=y+1+r; fq_gp[fq_ng++]=y; }
  if(fq_gp[fq_ng-1]!=ts) fq_gp[fq_ng++]=ts; for(int i=0;i<fq_ng;i++) fq_first[i]=0; fq_on=1; }
static void fq_cross(int ph,int nh){ if(!fq_on) return; int dir = nh>ph; int g = dir? nh : ph; /* grid point crossed */
  for(int i=0;i<fq_ng;i++) if(fq_gp[i]==g){ int ok; if(dir) ok=(S==SE&&tp[nh]==0); else ok=(S==SD&&tp[ph]==0);
      if(!ok&&!fq_first[i]){ fq_first[i]=1; int idx = (i==fq_ng-1)?7:(i>5?6:i); fq_viol[fq_h][idx][dir]++; int code=(dir?1:0)*32+S*2+tp[dir?nh:ph]; fq_vkind[fq_h][idx==0?0:(idx==7?2:1)][code]++;
        if(idx>=1&&idx<=6&&fq_vprint++<30){ printf("FQV h=%d idx=%d/%d dir=%d S=%c v=%d m=%d z=%d N=",fq_h,i,fq_ng,dir,'A'+S,tp[dir?nh:ph],m,z-fs_z0); for(int y=fs_z0-10;y<=hi;y++){ if(y==fs_z0) putchar('#'); if(y==nh) putchar('['); putchar('0'+tp[y]); } printf("\n"); } }
      break; } }

static void fq_sig(const char*w){ if(!fq_on||!getenv("FQSIG")) return; int L=strlen(NH[fq_h]); int g0=fq_z0+L; 
  printf("SIG h=%s end=%s eaten=",fq_h==0?"e":NH[fq_h],w); int dz=fq_z0-z; int acc=0; for(int i=0;i<fq_nt0&&acc<dz;i++){ printf("%d%s/%d,",fq_tw0[i],fq_to0[i]?"o":"",fq_ts0[i]); acc+=fq_tw0[i]; }
  printf(" out="); for(int y=z;y<g0;y++) putchar('0'+tp[y]); printf(" | Bold="); for(int y=g0;y<fq_ts_;y++) putchar('0'+fq_old[y-fq_z0]); printf(" Bnew="); for(int y=g0;y<fq_ts_;y++) putchar('0'+tp[y]); printf(" T="); for(int y=fq_ts_;y<=hi;y++) putchar('0'+tp[y]); printf("\n"); }

static void fr_new(long b){ if(fr_n==4){ for(int i=1;i<4;i++){fr_b[i-1]=fr_b[i];fr_k[i-1]=fr_k[i];} fr_n=3; }
  fr_b[fr_n]=b; fr_k[fr_n]=0; fr_n++; fr_newr++; int L=strlen(FR_S[0]); int ok=(hi-b+1==L); for(int i=0;ok&&i<L;i++) if(tp[b+i]!=FR_S[0][i]-'0') ok=0;
  if(!ok){ fr_cont++; printf("FR NEWREGION content mismatch t=%s\n",tstr()); } }
static int g_last_a=0;
static long fu_ev=0, fu_in=0, fu_mis=0, fu_misL=0, fu_th[16], fu_inth[16];
static int fu_tb(long b){ int t=0; while(tp[b-2*t-2]==0&&tp[b-2*t-1]==1&&t<1000) t++; return t; }
static int fu_isL(long x,long b){ /* [x,b) in (0 1^odd)* */ long y=x; while(y<b){ if(tp[y]!=0) return 0; long e=y+1; while(e<b&&tp[e]==1) e++; if(e==y+1) return 0; if(((e-y-1)&1)==0) return 0; y=e; } return 1; }
static void fu_check(long ph){ if(!(S==SE&&tp[H]==0&&ph==H-1)) return; fu_cnt[H]+=1; for(int i=0;i<fr_n;i++){ long b=fr_b[i]; if(fr_k[i]<0||H>=b||b-H>4000) continue;
    int t=fu_tb(b); fu_ev++; fu_th[t>15?15:t]++; int ok; if(H<b-2*t) ok=!(t&1); else { fu_in++; fu_inth[t>15?15:t]++; { printf("FU IN a=%d k=%d b-x=%ld t=%d h=%d z-b=%ld cells[x-20,b+2]=",g_last_a,fr_k[i],b-H,t,fq_h,z-b); for(long y=H-20;y<b+2&&y<=hi;y++) { if(y==H) putchar('|'); putchar('0'+tp[y]);} printf("\n"); } ok=!(((b-H)/2)&1); }
    if(!ok){ fu_mis++; if(fu_isL(H,b)){ fu_misL++; if(fu_misL<30){ printf("FU MISALIGN a=%d k=%d b-x=%ld t=%d cells=",-1,fr_k[i],b-H,t); for(long y=H-6;y<b+4&&y<=hi;y++) putchar('0'+tp[y]); printf("\n"); } } } } }
static void fu_cntrep(void){ int bi=-1; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_k[i]<10) bi=i; if(bi<0) return; long bb=fr_b[bi]; printf("FUCNT k=%d :",fr_k[bi]); for(long y=bb+30;y>=bb-400;y--) if(fu_cnt[y]>0) printf(" %ld:%.3g",y-bb,fu_cnt[y]); printf("\n"); for(long y=0;y<(1<<22);y++) fu_cnt[y]=0; }
static void hr_end(const int*ks,const int*bs,int n,int kz);
static void fu_val(void){ int bi=-1; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_k[i]<10) bi=i; if(bi<0) return; long bb=fr_b[bi];
  /* maximal block word ending at bb */ long x=bb; for(;;){ long y=x-1; if(tp[y]!=1) break; while(tp[y]==1) y--; if(tp[y]!=0) break; if(((x-y-1)&1)==0) break; x=y; }
  static int ks[100000], bs[100000], ws[100000]; int n=0; long y=x; int ok=1;
  while(y<bb){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w||od){ ok=0; break; } ks[n]=k; bs[n]=bit; ws[n]=w; n++; y+=w; }
  if(!ok||y!=bb){ printf("FUVAL k=%d parse-fail ok=%d y-bb=%ld x-bb=%ld\n",fr_k[bi],ok,y-bb,x-bb); return; }
  hr_end(ks,bs,n,fr_k[bi]);
  long double S=0, L=0, Smax=0; double Lmax=-1e9, Lmin=1e9; int n4=0,n6=0,nw=0;
  for(int i=n-1;i>=0;i--){ L+=ks[i]-1; if(L>Lmax)Lmax=L; if(L<Lmin)Lmin=L; long double c=exp2l(L); Smax+=c; if(bs[i]==0) S+=c; if(ks[i]==0)n4++; else if(ks[i]==1)n6++; else nw++; }
  printf("FUVAL k=%d ntok=%d n4=%d n6=%d nwide=%d stored=%.6Lf maxstored=%.6Lf V=%.6Lf Lmax=%.1f Lmin=%.1f last8:",fr_k[bi],n,n4,n6,nw,S,Smax,S+fr_k[bi],Lmax,Lmin);
  for(int i=(n>8?n-8:0);i<n;i++) printf(" %d%s",ws[i],bs[i]?"G1":"G0"); printf("\n"); if(getenv("FVW")){ printf("FVW a=%d n=%d nz=%d :",g_last_a,n,fr_k[bi]); for(int i=0;i<n;i++) printf(" %d%c",ws[i],bs[i]?'L':'H'); printf("\n"); } }
static void fu_vseg(void){ /* at a bottom call with explicit head h: V of W=[z+|h|,b) w.r.t. the newest region with 2<=k<=9 */
  int bi=-1; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_k[i]<10) bi=i; if(bi<0) return; long bb=fr_b[bi]; if(z>=bb) return;
  static const int HL[5]={0,3,3,5,5}; if(fq_h<1||fq_h>4) return; long y=z+HL[fq_h];
  static int ks[100000], bs[100000]; int n=0; while(y<bb){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w||od){ printf("FUVS parsefail h=%d y-b=%ld\n",fq_h,y-bb); return; } ks[n]=k; bs[n]=bit; n++; y+=w; }
  if(y!=bb){ printf("FUVS misalign h=%d\n",fq_h); return; }
  long double S=0,L=0,c1=1; static unsigned char bits[20000]; int Lmn=0; long Li=0; memset(bits,0,sizeof bits); int ovf=0;
  for(int i=n-1;i>=0;i--){ L+=ks[i]-1; Li+=ks[i]-1; long double c=exp2l(L); if(bs[i]==0) S+=c; c1=c; if(Li>0||-Li>=19990){ ovf=1; continue; } if(-Li>Lmn) Lmn=-Li;
    if(bs[i]==0){ int p=-Li; while(p>=0&&bits[p]){ bits[p]=0; p--; } if(p>=0) bits[p]=1; else ovf=1; } }
  printf("FUVS a=%d h=%d zb=%ld k=%d V=%.12Lf Lc1=%ld ovf=%d Vb=%d.",g_last_a,fq_h,(long)(z-bb),fr_k[bi],S+fr_k[bi],n?Li:0,ovf,fr_k[bi]+bits[0]); for(int p=1;p<=Lmn;p++) putchar('0'+bits[p]);
  if(fq_h==2&&m>=1) printf(" eat k=%d c=%llu w=%d%s",tk[m],(unsigned long long)ts[m],tw(m),todd[m]?"o":""); { printf(" W0:"); long yy=z+HL[fq_h]; for(int q=0;q<8&&yy<bb;q++){ int k2,bit2,od2; int w2=parse_L(yy,&k2,&bit2,&od2); if(!w2) break; printf(" %d%c",w2,bit2?'L':'H'); yy+=w2; } } printf(" mU=%d\n",m); }
/* ---- HR instrumentation (agent HR, 2027-01-02), env HR: at every bottom call (fs_kind==1, head h=1..4) the exact value
   V = n_Z + sum_{G0} c_i of the created word W=[z+|h|,bb) (bb = newest region with k<10) as a fixed-point bit array;
   line HRS: a m h n Lc1 dn D=(V-Vprev)/2^{Lc1prev} and the token tau_m about to be processed (k, counter, width);
   line HRL: the first 48 tokens of the created word (its left end o).
   Snapshots with m<=HRDEEP or m%HRSTEP==0 (first bottom call with that m) also print HRW (the created word) and keep V;
   at the epoch end (fu_val) HRG lines give G = V_end - V_snap exactly (sign, log2), V_end from the whole parsed word. */
#define HRNB 30000
#define HROFF 256
static int hr_on=-1, hr_prevLc1=0, hr_prevn=0, hr_have=0, hr_lastm=-1, hr_deep=60, hr_step=20;
static unsigned char hr_cur[HRNB], hr_prev[HRNB];
#define HRMAXS 4000
static unsigned char *hr_sb[HRMAXS]; static int hr_sm[HRMAXS], hr_sn[HRMAXS], hr_ns=0;
static int hr_add(unsigned char*B,int idx){ if(idx>=HRNB||idx<0) return 1; int p=idx; while(p>=0&&B[p]){ B[p]=0; p--; } if(p<0) return 1; B[p]=1; return 0; }
/* bits of n_Z + sum_{G0} 2^{L_i}, L accumulated from the right; B[HROFF] is the 2^0 bit */
static int hr_bits(unsigned char*B,const int*ks,const int*bs,int n,int kz,long*Lc1){ memset(B,0,HRNB); int ovf=0; long L=0;
  for(int i=n-1;i>=0;i--){ L+=ks[i]-1; if(bs[i]==0) ovf|=hr_add(B,HROFF-(int)L); }
  for(int q=0;q<8;q++) if((kz>>q)&1) ovf|=hr_add(B,HROFF-q); *Lc1=L; return ovf; }
/* D = A-B (exact), returned as sign and long double value D*2^{-sh} */
static long double hr_diff(const unsigned char*A,const unsigned char*Bv,long sh,int*sgn){ int c=0; for(int i=0;i<HRNB;i++) if(A[i]!=Bv[i]){ c=i; break; } else if(i==HRNB-1) { *sgn=0; return 0; }
  const unsigned char*X=A,*Y=Bv; *sgn=1; if(A[c]<Bv[c]){ X=Bv; Y=A; *sgn=-1; }
  static unsigned char D[HRNB]; int br=0; for(int i=HRNB-1;i>=0;i--){ int v=X[i]-Y[i]-br; br=v<0; D[i]=(unsigned char)(v&1); }
  int lead=-1; for(int i=0;i<HRNB;i++) if(D[i]){ lead=i; break; } if(lead<0){ *sgn=0; return 0; }
  unsigned long long mant=0; for(int i=0;i<64;i++){ mant<<=1; if(lead+i<HRNB) mant|=D[lead+i]; }
  return ldexpl((long double)mant,(HROFF-lead)-63-(int)sh); }
static void hr_snap(void){ if(hr_on<0){ hr_on=getenv("HR")!=0; if(getenv("HRDEEP")) hr_deep=atoi(getenv("HRDEEP")); if(getenv("HRSTEP")) hr_step=atoi(getenv("HRSTEP")); } if(!hr_on) return;
  int bi=-1; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_k[i]<10) bi=i; if(bi<0) return; long bb=fr_b[bi]; if(z>=bb) return;
  static const int HL[5]={0,3,3,5,5}; if(fq_h<1||fq_h>4) return; long y=z+HL[fq_h];
  static int ks[100000], bs[100000], ws[100000]; int n=0; while(y<bb){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w||od){ printf("HRS parsefail\n"); return; } ks[n]=k; bs[n]=bit; ws[n]=w; n++; y+=w; }
  if(y!=bb){ printf("HRS misalign\n"); return; }
  long Lc1; int ovf=hr_bits(hr_cur,ks,bs,n,fr_k[bi],&Lc1); int sg=0; long double D=0; if(hr_have) D=hr_diff(hr_cur,hr_prev,hr_prevLc1,&sg); else sg=9;
  printf("HRS a=%d m=%d h=%d n=%d Lc1=%ld dn=%d sg=%d D=%.10Lg ovf=%d k=%d nz=%d tm=%d/%llu/%d\n",g_last_a,m,fq_h,n,Lc1,n-hr_prevn,sg,D*(sg<0?-1:1),ovf,fr_k[bi],fr_k[bi],m>=1?tk[m]:-1,m>=1?(unsigned long long)ts[m]:0ULL,m>=1?tw(m):0);
  { int q=n<48?n:48; printf("HRL a=%d m=%d n=%d :",g_last_a,m,n); for(int i=0;i<q;i++) printf(" %d%c",ws[i],bs[i]?'L':'H'); printf("\n"); }
  memcpy(hr_prev,hr_cur,HRNB); hr_prevLc1=(int)Lc1; hr_prevn=n; hr_have=1;
  if((m<=hr_deep||m%hr_step==0)&&m!=hr_lastm&&hr_ns<HRMAXS){ hr_lastm=m; if(!hr_sb[hr_ns]) hr_sb[hr_ns]=malloc(HRNB); memcpy(hr_sb[hr_ns],hr_cur,HRNB); hr_sm[hr_ns]=m; hr_sn[hr_ns]=n; hr_ns++;
    printf("HRW a=%d m=%d n=%d nz=%d :",g_last_a,m,n,fr_k[bi]); for(int i=0;i<n;i++) printf(" %d%c",ws[i],bs[i]?'L':'H'); printf("\n"); } }
static void hr_end(const int*ks,const int*bs,int n,int kz){ if(hr_on<=0) return; static unsigned char E[HRNB]; long Lc1; int ovf=hr_bits(E,ks,bs,n,kz,&Lc1);
  for(int s=0;s<hr_ns;s++){ int sg; long double g=hr_diff(E,hr_sb[s],0,&sg); printf("HRG a=%d m=%d n=%d sg=%d log2G=%.6f ovf=%d\n",g_last_a,hr_sm[s],hr_sn[s],sg,sg?(double)log2l(g):-1e9,ovf); }
  printf("HRE a=%d n=%d nz=%d Lc1=%ld nsnap=%d\n",g_last_a,n,kz,Lc1,hr_ns); hr_ns=0; hr_lastm=-1; hr_have=0; }
static void fu_report(void){ printf("FU AL events=%ld inside-run=%ld misaligned=%ld misaligned-Lword=%ld | t hist:",fu_ev,fu_in,fu_mis,fu_misL); for(int q=0;q<16;q++) if(fu_th[q]) printf(" %d:%ld",q,fu_th[q]); printf(" | inside t hist:"); for(int q=0;q<16;q++) if(fu_inth[q]) printf(" %d:%ld",q,fu_inth[q]); printf("\n"); }
static void fu_rval(int kk,long bb){ long double R=0, c=1, Rst=0; for(int i=m;i>=1;i--){ if(todd[i]){ printf("FURV odd token\n"); return; } long double P=exp2l(tk[i]); R+=(P-1-(long double)ts[i])*c; c=c*P/2; }
  long double cv=0; { for(int q=NL-1;q>=0;q--) cv=cv*18446744073709551616.0L+(long double)cval.w[q]; }
  printf("FURV k=%d z-b=%ld m=%d Rrem=%.9Lf c1=%.3Le d=%d Crem*c1=%.9Lf tsLast:",kk,(long)(z-bb),m,R,c,d,(exp2l(d)-1-cv)*c); for(int i=(m>6?m-6:1);i<=m;i++) printf(" %d/%llu",tw(i),(unsigned long long)ts[i]); printf("\n"); }
static void fr_step(long ph,int ps,int r){ fu_check(ph); for(int i=0;i<fr_n;i++){ long b=fr_b[i]; if(fr_k[i]<0) continue;
    if(H==b&&ph==b-1){ if(S==SE&&tp[b]==0){ int k=fr_k[i]; if(k>15)k=15; int hh=(fs_kind==1)?(fq_h<0?7:fq_h):(fs_kind==0?6:7); if(hh>7)hh=7; fr_hist[k][fs_kind&3][hh]++; fr_calls++; }
      else { fr_bad++; if(fr_bad<20) printf("FR BADCALL t=%s k=%d S=%c c=%d\n",tstr(),fr_k[i],'A'+S,tp[b]); fr_k[i]=-1; } }
    else if(ph==b&&H==b-1){ if(ps==SA&&r==1){ int k=++fr_k[i]; if(k<14){ int L=strlen(FR_S[k]); int ok=(hi-b+1==L); for(int j=0;ok&&j<L;j++) if(tp[b+j]!=FR_S[k][j]-'0') ok=0;
          if(!ok){ fr_cont++; if(fr_cont<20){ printf("FR CONTENT t=%s k=%d [b,hi]=",tstr(),k); for(long y=b;y<=hi;y++) putchar('0'+tp[y]); printf("\n"); } } } }
      else { if(fr_k[i]==13){ fr_eat++; fr_k[i]=-1; } else { fr_bad++; if(fr_bad<20) printf("FR BADRET t=%s k=%d %c%d\n",tstr(),fr_k[i],'A'+ps,r); fr_k[i]=-1; } } } } }
static void fr_report(const char*w){ printf("FR %s regions=%ld calls=%ld bad=%ld contentbad=%ld eats=%ld curk:",w,fr_newr,fr_calls,fr_bad,fr_cont,fr_eat); for(int i=0;i<fr_n;i++) printf(" %d",fr_k[i]); printf("\n"); }
static void fr_hists(void){ const char*hn[8]={"e","011","010","01111","01011","bad","tok","oth"}; for(int k=0;k<16;k++) for(int a=0;a<4;a++) for(int h=0;h<8;h++) if(fr_hist[k][a][h]) printf("FR CALL k=%d segkind=%d h=%s : %ld\n",k,a,hn[h],fr_hist[k][a][h]); }

static long fr_segcalls=0;
static void fr_segcall(void){ if(fs_kind!=1) return; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_b[i]==H){ if(fr_k[i]>=2&&fr_k[i]<=10) fu_rval(fr_k[i],H); int k=fr_k[i]; if(k>15)k=15; fr_hist[k][3][7]++; fr_calls++; fr_segcalls++; } }
static void fq_report(void){ printf("FQ LW segs=%ld calls=%ld tailcalls=%ld viol(return,enter)=%ld,%ld\n",lw_segs,lw_calls,lw_tailcalls,lw_viol[0],lw_viol[1]); printf("FQ FU (odd tokens in word at bottom calls: 0,1,2,>2) by h:"); for(int h=0;h<6;h++) printf(" h%d=%ld/%ld/%ld/%ld",h,fq_fu[h][0],fq_fu[h][1],fq_fu[h][2],fq_fu[h][3]); printf("\nFQ L2STOP N-head before stop: e=%ld 011=%ld 010=%ld 01111=%ld 01011=%ld oddcount!=1:%ld other=%ld bad=%ld\n",fq_l2h[0],fq_l2h[1],fq_l2h[2],fq_l2h[3],fq_l2h[4],fq_l2h[5],fq_l2h[6],fq_l2h[7]); const char*hn[6]={"e","011","010","01111","01011","bad"}; for(int h=0;h<6;h++){ printf("FQ GRID h=%s nseg=%ld firstviol idx0..5,>5,T (L/R):",hn[h],fq_nseg[h]); for(int i=0;i<8;i++) printf(" %ld/%ld",fq_viol[h][i][0],fq_viol[h][i][1]); printf("\n");
   for(int c=0;c<3;c++){ printf("   kinds %s:",c==0?"g0":(c==1?"mid":"T")); for(int q=0;q<64;q++) if(fq_vkind[h][c][q]) printf(" %s%c%d=%ld",q>=32?"R":"L",'A'+(q%32)/2,q%2,fq_vkind[h][c][q]); printf("\n"); } } }

static void fn_segstart(void){ fs_seg0=nexp_total; fs_minH=fs_maxH=H; fs_b0=b; fs_z0=z; fs_hi0=hi; fs_m0=m; fs_d0=d;
  fs_kind=0; if(S==SE&&H==z&&tp[H]==0) fs_kind=1; else if(S==SD&&H==b-1) fs_kind=2; else fs_kind=3; fr_segcall();
  fs_l2=(int)(n_stop-fs_nstop_prev); fs_nstop_prev=n_stop; fn_l2+=fs_l2;
  fs_nwin=0; fs_wx=1<<30; for(int i=0;i<pend_n;i++) if((pend_s[i]==1||pend_s[i]==4)&&pend_x[i]!=H&&hi-pend_x[i]>12){ fs_nwin++; if(pend_x[i]<fs_wx) fs_wx=pend_x[i]; }
  if(fs_nwin&&fs_l2) fn_l2win++;
  if(fs_kind==1) fn_ngcheck(0,z);
  lw_on=0; lw_open=0; fq_on=0; if(fs_kind==1){ fq_gridstart(); if(fq_h==2||fq_h==4){ lw_on=1; lw_segs++; lw_o=z+(fq_h==2?3:5); } int no=0; for(int i=1;i<=m;i++) no+=todd[i]; fq_fu[fq_h][no>2?3:no]++; }
  fq_tr=0; if(fs_kind==1){ fq_nbot++; if(fq_nbot>=FQA&&fq_nbot<=FQB){ fq_tr=1; printf("TRSEG %ld m=%d toks:",fq_nbot,m); for(int i=(m>4?m-4:1);i<=m;i++) printf(" [%d]w%d%s/s%llu",tu[i]-z,tw(i),todd[i]?"o":"",(unsigned long long)ts[i]); printf("\n"); } }
  if(fs_kind==1&&(fq_h==2||fq_h==4)) fu_fresh(z+(fq_h==2?3:5),fq_h==2?2:3);
  if(fs_kind==1&&getenv("FUVS")) fu_vseg();
  if(fs_kind==1) hr_snap();
  ib_start();
  if(fs_kind==1&&getenv("FURE")){ for(int i=0;i<fr_n;i++) if(fr_k[i]>=2&&fr_k[i]<=13){ long bb=fr_b[i]; printf("FURE a=%d k=%d zb=%ld h=%d R=",g_last_a,fr_k[i],z-bb,fq_h); for(long y=bb-40;y<bb;y++) putchar('0'+tp[y]); printf("\n"); } }
  if(fs_kind==1&&getenv("FUBOT")){ printf("FUB a=%d h=%d m=%d z=%d hi-z=%d R:",g_last_a,fq_h,m,z,hi-z); for(int i=0;i<fr_n;i++) printf(" %ld/%d",fr_b[i]-z,fr_k[i]); printf(" T:"); for(int i=(m>12?m-12:1);i<=m;i++) printf(" %d:%d%s/%llu",tu[i]-z,tw(i),todd[i]?"o":"",(unsigned long long)ts[i]); printf(" N="); for(int y=z;y<=hi;y++) putchar('0'+tp[y]); printf("\n"); }
  if(fs_kind==1&&getenv("FNBOT")){ printf("FN BOT m=%d hi-z=%d N=",m,hi-z); for(int y=z;y<=hi;y++) putchar('0'+tp[y]); printf("\n"); }
  fs_arr=-1; fs_nt=0; if(fs_kind==2){ for(int i=1;i<=m&&i<=4;i++){ fs_tu[i-1]=tu[i]-b; fs_tw[i-1]=tw(i); fs_ts[i-1]=(int)ts[i]; fs_tod[i-1]=todd[i]; fs_nt=i; } }
  if(fs_kind==2&&FNOVF&&fn_ovfprint<FNOVF){ fn_ovfprint++; int c0=b-2*d; printf("FN OVFSTART d=%d m=%d nwin=%d full=",d,m,fs_nwin); if(getenv("FNFULL")){ for(int y=lo;y<b;y++) putchar('0'+tp[y]); printf(" "); } printf("left24="); for(int y=c0-24;y<c0;y++) putchar('0'+tp[y]); printf(" C="); for(int y=c0;y<b;y++) putchar('0'+tp[y]); printf(" right8="); for(int y=b;y<b+8;y++) putchar('0'+tp[y]); printf("\n"); } }

/* ---- IB (print only) ---- */
/* a crossing record: blocks = one crossing event ('>' or '<', new state, cell read) up to the next '>' event;
   (exception: a block >E1<A0 is joined with the next one); equal consecutive blocks are run-length compressed as blk*count; items separated by ','; '!' marks an overflow of the buffer */
#define IBNI 4000
static char ib_dict[128][64]; static int ib_nd=0;
static int ib_id(const char*x){ for(int i=0;i<ib_nd;i++) if(!strcmp(ib_dict[i],x)) return i; if(ib_nd>=128) return -1; strcpy(ib_dict[ib_nd],x); return ib_nd++; }
typedef struct { char cur[64]; int cl; short id[IBNI]; long cnt[IBNI]; int ni; int ovf; char out[6000]; } ibrec;
static void ibr_reset(ibrec*r){ r->cl=0; r->ni=0; r->ovf=0; }
static void ibr_flushcur(ibrec*r){ if(!r->cl) return; r->cur[r->cl]=0; r->cl=0; int d=ib_id(r->cur); if(d<0){ r->ovf=1; return; }
  if(r->ni>0&&r->id[r->ni-1]==d) { r->cnt[r->ni-1]++; return; } if(r->ni>=IBNI){ r->ovf=1; return; } r->id[r->ni]=(short)d; r->cnt[r->ni]=1; r->ni++; }
static void ibr_ev(ibrec*r,int c,int st,int cell){ if(c=='>'&&!(r->cl==6&&!memcmp(r->cur,">E1<A0",6))) ibr_flushcur(r); /* >E1<A0 is kept together with the next block (>B1<D1 on the orbit) */
  if(r->cl>60){ r->ovf=1; return; } r->cur[r->cl++]=(char)c; r->cur[r->cl++]=(char)('A'+st); r->cur[r->cl++]=(char)('0'+cell); }
/* print: items blk or blk*cnt; a repeated pair of single blocks is printed (blk1;blk2)*r */
static const char* ibr_str(ibrec*r){ ibr_flushcur(r); int ol=0; r->out[0]=0;
  for(int i=0;i<r->ni;){ char t[200]; int n;
    int rep=0; if(i+1<r->ni&&r->cnt[i]==1&&r->cnt[i+1]==1){ rep=1; while(i+2*rep+1<r->ni&&r->id[i+2*rep]==r->id[i]&&r->id[i+2*rep+1]==r->id[i+1]&&r->cnt[i+2*rep]==1&&r->cnt[i+2*rep+1]==1) rep++; }
    if(rep>=2){ n=snprintf(t,sizeof t,"%s(%s;%s)*%d",ol?",":"",ib_dict[r->id[i]],ib_dict[r->id[i+1]],rep); i+=2*rep; }
    else { n = r->cnt[i]==1 ? snprintf(t,sizeof t,"%s%s",ol?",":"",ib_dict[r->id[i]]) : snprintf(t,sizeof t,"%s%s*%ld",ol?",":"",ib_dict[r->id[i]],r->cnt[i]); i++; }
    if(ol+n>=(int)sizeof(r->out)-3){ r->ovf=1; break; } memcpy(r->out+ol,t,n); ol+=n; r->out[ol]=0; }
  if(r->ovf){ r->out[ol++]='!'; r->out[ol]=0; } return ol?r->out:"."; }
#define IBDB 48
static int ib_dn=0, ib_dx[IBDB]; static ibrec ib_dr[IBDB]; static ibrec ib_pr;
static int ib_on=-1, ib_g=0, ib_kind=0, ib_h=-1, ib_m0=0, ib_w0=0, ib_o0=0, ib_z0=0, ib_a0=0; static unsigned long long ib_s0=0;
static void ib_fprint(const char*tag,int a);
static int ib_lasta=-1;
static void ib_start(void){ if(ib_on<0) ib_on=getenv("IB")!=0; if(!ib_on) return; if(g_last_a!=ib_lasta){ if(ib_lasta>=0) ib_fprint("IBFE",ib_lasta); ib_lasta=g_last_a; } static const int HL[6]={0,3,3,5,5,0};
  ib_kind=fs_kind; ib_h=fq_h; ib_m0=m; ib_z0=z; ibr_reset(&ib_pr); ib_a0=g_last_a;
  if(fs_kind==1){ ib_g=z+HL[(fq_h>=0&&fq_h<=5)?fq_h:5]; if(m>=1){ ib_w0=tw(m); ib_o0=todd[m]; ib_s0=ts[m]; } else { ib_w0=0; ib_o0=0; ib_s0=0; } }
  else { ib_g=b; if(m>=1){ ib_w0=tw(1); ib_o0=todd[1]; ib_s0=ts[1]; } else { ib_w0=0; ib_o0=0; ib_s0=0; } }
  ib_dn=0; if(fs_kind==1&&m>=1&&getenv("IBD")){ int u=tu[m], o=u+4+(todd[m]?1:0), q=tlg(m); ib_dx[ib_dn++]=u; for(int j=0;j<=q&&ib_dn<IBDB-1;j++) ib_dx[ib_dn++]=o+2*j; ib_dx[ib_dn++]=ib_g; for(int i=0;i<ib_dn;i++) ibr_reset(&ib_dr[i]); } }
static long ib_f[4][3][130][2]; /* F entries (the step before was C0 at nh+1): [segment kind][tail/front/left][offset+64][cell F reads] */
static void ib_fcount(int nh){ int cls,off; if(hi-nh<=16){ cls=0; off=hi-nh; } else if(fs_kind==1){ cls=1; off=nh-fs_z0; } else { cls=2; off=nh-b; } off+=64; if(off<0) off=0; if(off>129) off=129; ib_f[fs_kind&3][cls][off][tp[nh]&1]++; }
static void ib_cross(int ph,int nh){ if(ib_on<=0) return; if(S==SF) ib_fcount(nh);
  for(int i=0;i<ib_dn;i++){ int g=ib_dx[i]; if(ph==g-1&&nh==g) ibr_ev(&ib_dr[i],'>',S,tp[nh]); else if(ph==g&&nh==g-1) ibr_ev(&ib_dr[i],'<',S,tp[nh]); }
  if(ph==ib_g-1&&nh==ib_g) ibr_ev(&ib_pr,'>',S,tp[nh]); else if(ph==ib_g&&nh==ib_g-1) ibr_ev(&ib_pr,'<',S,tp[nh]); }
static void ib_end(const char*w){ if(ib_on<=0) return;
  printf("IBX a=%d k=%d h=%d m0=%d tok=%d%s/%llu end=%s dm=%d dz=%d steps=%llu out=",ib_a0,ib_kind,ib_h,ib_m0,ib_w0,ib_o0?"o":"",ib_s0,w,ib_m0-m,ib_z0-z,(unsigned long long)(nexp_total-fs_seg0));
  if(ib_kind==1){ for(int y=z;y<ib_g&&y<z+200;y++) putchar('0'+tp[y]); } else putchar('-');
  printf(" pat=%s\n",ibr_str(&ib_pr));
  if(ib_dn){ printf("IBD a=%d h=%d tok=%d%s/%llu end=%s z0-u=%d :",ib_a0,ib_h,ib_w0,ib_o0?"o":"",ib_s0,w,ib_z0-ib_dx[0]); for(int i=0;i<ib_dn;i++) printf(" %d=%s",ib_dx[i]-ib_dx[0],ibr_str(&ib_dr[i])); printf("\n"); ib_dn=0; } }
static void ib_fprint(const char*tag,int a){ const char*CN[3]={"tail(hi-x)","front(x-z0)","left(x-b)"}; for(int k=0;k<4;k++) for(int c=0;c<3;c++) for(int o=0;o<130;o++) for(int v=0;v<2;v++) if(ib_f[k][c][o][v]) printf("%s upto_a=%d kind=%d %s=%d Freads=%d : %ld\n",tag,a,k,CN[c],o-64,v,ib_f[k][c][o][v]); }
static void ib_report(void){ if(ib_on<=0) return; ib_fprint("IBF",g_last_a); for(int k=0;k<KMAX+2;k++) for(int o=0;o<2;o++) for(int s=0;s<3;s++) for(int p=0;p<2;p++) if(ib_tc[k][o][s][p]) printf("IBT k=%d odd=%d s=%d Xpar=%d : %ld\n",k,o,s,p,ib_tc[k][o][s][p]); }
static void fq_sig(const char*w);
static void fn_segend(const char*w){ int e=fn_endcode(w), k=fs_kind; ib_end(w); if(k==1) fq_sig(w); fn_cnt[k][e]++; uint64_t st=nexp_total-fs_seg0;
  if(fn_cnt[k][e]==1){ fn_maxb[k][e]=-1<<30; fn_minb[k][e]=1<<30; fn_maxz[k][e]=-1<<30; fn_minz[k][e]=1<<30; fn_win_maxrel[k][e]=-1<<30; }
  if(fs_maxH-fs_b0>fn_maxb[k][e]) fn_maxb[k][e]=fs_maxH-fs_b0; if(fs_minH-fs_b0<fn_minb[k][e]) fn_minb[k][e]=fs_minH-fs_b0;
  if(fs_maxH-fs_z0>fn_maxz[k][e]) fn_maxz[k][e]=fs_maxH-fs_z0; if(fs_minH-fs_z0<fn_minz[k][e]) fn_minz[k][e]=fs_minH-fs_z0; if(st>fn_maxst[k][e]) fn_maxst[k][e]=st;
  if(fs_nwin){ fn_win_cnt[k][e]++; if(fs_maxH-fs_wx>fn_win_maxrel[k][e]) fn_win_maxrel[k][e]=fs_maxH-fs_wx; }
  if(k==1&&e==0) fn_ngcheck(1,z);
  if(k==1&&getenv("FNBOT")){ printf("FN BOTEND end=%s steps=%llu dz=%d minH-z0=%d maxH-z0=%d N'=",w,(unsigned long long)st,z-fs_z0,fs_minH-fs_z0,fs_maxH-fs_z0); for(int y=z;y<=hi;y++) putchar('0'+tp[y]); printf("\n"); }
  if(k==2&&getenv("FNOVF2")){ printf("FN OVF2 d=%d m=%d arr=%c end=%s nb-b0=%d maxH-b0=%d minH-c0=%d steps=%llu nwin=%d xwin-b0=%d toks:",fs_d0,fs_m0,fs_arr<0?'-':'A'+fs_arr,w,b-fs_b0,fs_maxH-fs_b0,fs_minH-(fs_b0-2*fs_d0),(unsigned long long)st,fs_nwin,fs_nwin?fs_wx-fs_b0:0); for(int i=0;i<fs_nt;i++) printf(" %d:%d%s/%d",fs_tu[i],fs_tw[i],fs_tod[i]?"o":"",fs_ts[i]); printf("\n"); }
  if(k==2&&FNOVF&&fn_ovfprint<=FNOVF){ printf("FN OVFEND steps=%llu minH-c0=%d maxH-b=%d end=%s b'-b=%d d'=%d\n",(unsigned long long)st,fs_minH-(fs_b0-2*fs_d0),fs_maxH-fs_b0,w,b-fs_b0,d); } }
static void fn_print(void){ const char*KN[4]={"other","bot","ovf","init"}; const char*EN[5]={"ret","ret0","core","gen","?"};
  for(int k=0;k<4;k++) for(int e=0;e<5;e++) if(fn_cnt[k][e]) printf("FN SEGS start=%s end=%s n=%ld maxH-b0=%d minH-b0=%d maxH-z0=%d minH-z0=%d maxsteps=%llu | with open window: n=%ld max(maxH-xwin)=%d\n",KN[k],EN[e],fn_cnt[k][e],fn_maxb[k][e],fn_minb[k][e],fn_maxz[k][e],fn_minz[k][e],(unsigned long long)fn_maxst[k][e],fn_win_cnt[k][e],fn_win_cnt[k][e]?fn_win_maxrel[k][e]:0);
  for(int wh=0;wh<2;wh++){ printf("FN NGRAM %s heads:",wh?"at-ret":"at-bot"); for(int h=0;h<NNH;h++) printf(" '%s'=%ld",NH[h],fn_ng[wh][h]); printf(" BAD=%ld tails:",fn_ng[wh][NNH]); for(int v=0;v<10;v++) printf(" TV%d=%ld",v+1,fn_tl[wh][v]); printf("\n"); }
  printf("FN R4NEAR (END-A on run 4): bot-first-event=%ld tail=%ld other=%ld\n",fn_r4[0],fn_r4[1],fn_r4[2]);
  printf("FN Z3TURN (even,odd): bot-interior-nontail=%ld,%ld tail=%ld,%ld ovf/other=%ld,%ld | y-z hist:",fn_z3[0][0],fn_z3[0][1],fn_z3[1][0],fn_z3[1][1],fn_z3[2][0],fn_z3[2][1]); for(int q=0;q<64;q++) if(fn_z3pos[q]) printf(" %d:%ld",q-1,fn_z3pos[q]); printf(" | nT hist:"); for(int q=0;q<32;q++) if(fn_z3n[q]) printf(" %d:%ld",q,fn_z3n[q]); printf("\n");
  for(int wh=0;wh<2;wh++) for(int h=0;h<5;h++){ printf("FN NGB %s head='%s' blocks(0,1,>=2) x (r1!=1, r1==1):",wh?"at-ret":"at-bot",NH[h]); for(int q=0;q<6;q++) printf(" %ld",fn_hb[wh][h][q]); printf("\n"); }
  for(int a=0;a<2;a++){ printf("FN K2BZ preceded_by_L2stop=%d run_from_x+4 hist:",a); for(int r=0;r<8;r++) if(fn_k2l2[a][r]) printf(" %d:%ld",r,fn_k2l2[a][r]); printf("\n"); }
  printf("FN L2stops=%ld L2stops_with_open_window=%ld k2: at_bottom_call=%ld (m>0 z=x %ld, m=0 b=x %ld) tail=%ld other=%ld\n",fn_l2,fn_l2win,fn_k2bz,fn_k2bzpos[0],fn_k2bzpos[1],fn_k2tail,fn_k2oth); }



#ifdef UNIT
/* unit test of the token-mode jumps against plain table steps on random configurations:
   C (d random pairs) | tokens (random widths 4..2*UK+4) with tokens < j R-side (random counters), >= j L-side,
   head at a call into j (E at u_j) or at a return into j (D at z_j - 1); zeros right of z.
   token_mode() runs until the bottom call or a C overflow; the plain machine runs the same number of steps
   from a copy of the start tape; tape, head and state must agree. */
static unsigned char cp0[TSZ];
static uint64_t rs=88172645463325252ULL; static uint64_t rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs; }
int main(int argc,char**argv){ CKEVERY=0; if(getenv("NOODD")) ODD=0; long N=atol(argv[1]); int UK=atoi(argv[2]); int MM=atoi(argv[3]); rs+=atol(argv[4]); long bad=0,nb=0,no=0; uint64_t totsteps=0;
  for(long it=0;it<N;it++){
    memset(tp+ORG-4000,0,12000);
    b=ORG; d=1+rnd()%8; bz(&cval); for(int i=0;i<d;i++) if(rnd()&1) cval.w[0]|=1ULL<<i; Cvalid=1;
    m=1+rnd()%MM; int u=b; int j=1+rnd()%(m+1); if(j>m) j=m+1;
    for(int i=1;i<=m;i++){ tu[i]=u; tk[i]=(rnd()%4==0)? rnd()%(UK+1) : 0; if(tk[i]>UK) tk[i]=UK; todd[i]=0; if(ODD&&rnd()%5==0){ todd[i]=1; if(tk[i]<2) tk[i]=2; } u+=tw(i);
      if(i<j) ts[i]=rnd()%tP(i); else ts[i]=todd[i]? rnd()%3 : (rnd()&1); }
    z=u; lo=b-2*d-60; hi=z+40; materialize(j);
    if(rnd()&1){ int p=b-2*d-2; tp[p]=1; tp[p+1]=0; int d2=rnd()%10; for(int i=0;i<d2;i++){ int bit=rnd()&1; tp[p-2-2*i]=bit; tp[p-1-2*i]=bit; } if(rnd()&1){ tp[p-2-2*d2]=1; tp[p-1-2*d2]=0; tp[p-3-2*d2]=1; tp[p-4-2*d2]=1; } }
    int ev; int jj;
    if(rnd()&1 || j==1){ ev=EV_CALL; jj=j; H=(j<=m)?tu[j]:z; S=SE; if(j==m+1){ /* bottom call: start as return instead */ ev=EV_RET; jj=m; H=z-1; S=SD; materialize(m+1); } }
    else { ev=EV_RET; jj=j-1; H=(j<=m?tu[j]:z)-1; S=SD; }
    if(ev==EV_RET && jj>=1){ /* a return into an R-side token: its counter must be the state it is in */ }
    memcpy(cp0+ORG-4000,tp+ORG-4000,12000); int H0=H,S0s=S;
    bz(&T); texp=0; token_mode(ev,jj); if(!bfits(&T)){ continue; }
    uint64_t steps=blow(&T); if(steps>20000000ULL){ continue; }
    if(H==z) nb++; else no++;
    /* plain run */
    static unsigned char tq[TSZ]; memcpy(tq+ORG-4000,cp0+ORG-4000,12000); int h=H0,s=S0s; int halted=0;
    for(uint64_t t=0;t<steps;t++){ int r=tq[h]; if(s==SF&&r==0){halted=1;break;} tq[h]=WT[s][r]; h+=MV[s][r]; s=NX[s][r]; if(h<ORG-3900||h>ORG+7900){halted=2;break;} }
    totsteps+=steps;
    if(halted||h!=H||s!=S||memcmp(tq+ORG-4000,tp+ORG-4000,12000)){ bad++; if(bad<5) printf("BAD it=%ld ev=%d j=%d m=%d d=%d steps=%llu halted=%d h=%d/%d s=%d/%d\n",it,ev,jj,m,d,(unsigned long long)steps,halted,h-ORG,H-ORG,s,S); }
  }
  printf("UNIT N=%ld bad=%ld bottomcalls=%ld overflows=%ld plainsteps=%llu\n",N,bad,nb,no,(unsigned long long)totsteps); return 0; }
#else
int main(int argc,char**argv){
  if(getenv("FQA")){FQA=atol(getenv("FQA"));FQB=atol(getenv("FQB"));} if(getenv("NOODD")) ODD=0; if(getenv("FNOVF")) FNOVF=atoi(getenv("FNOVF"));
  int MAXEPOCH=atoi(argv[1]); uint64_t LIMX=strtoull(argv[2],0,10); CKLIMIT=strtoull(argv[3],0,10); CKEVERY=atol(argv[4]);
  int DUMPSTART = argc>5 ? atoi(argv[5]) : 0;
  bz(&T);
  int last_a=0; int seen_start_this_epoch=0;
  const char*SAVE=argc>6?argv[6]:NULL; const char*LOAD=argc>7?argv[7]:NULL; int resumed=0;
  #define SV(x) fwrite(&(x),sizeof(x),1,f)
  #define LD(x) if(fread(&(x),sizeof(x),1,f)!=1){printf("bad state file\n");return 2;}
  if(LOAD){ FILE*f=fopen(LOAD,"rb"); if(!f){printf("no state file\n");return 2;}
    if(fread(tp,1,TSZ,f)!=TSZ){printf("bad state file\n");return 2;} LD(lo);LD(hi);LD(H);LD(S);LD(T);LD(nexp_total);LD(last_a);LD(seen_start_this_epoch);LD(invisit);LD(vw);LD(b);LD(d);LD(cval);LD(Cvalid);LD(m);LD(z);
    LD(n_ovf);LD(n_diss);LD(n_cdiss);LD(n_core);LD(n_gen);LD(n_bot);LD(n_ret);LD(n_absorb);LD(n_start);LD(n_k2);LD(n_visit);LD(n_es_bad);LD(n_e0);LD(n_lext);LD(n_stop);LD(n_batch);LD(n_aops); if((fread(tu,sizeof tu,1,f)!=1||fread(tk,sizeof tk,1,f)!=1||fread(todd,sizeof todd,1,f)!=1||fread(ts,sizeof ts,1,f)!=1)&&m>0){printf("bad state file\n");return 2;}
    fclose(f); resumed=1; printf("RESUMED a=%d t=%s\n",last_a,tstr()); }
  int resumed_now=0, epoch_just=0; double lastsave=0, saveint=getenv("SAVEINT")?atof(getenv("SAVEINT")):60;
  if(resumed&&getenv("FVMUT")){ /* FV: replace the L-word [b, bb) by the token list in file FVMUT (one line "4L 4H 6H ..."), keep the tail S_k */
    int kz=-1,L=0; for(int k=5;k<=8;k++){ int l=strlen(FR_S[k]); int ok=1; for(int j=0;j<l;j++) if(tp[hi-l+1+j]!=FR_S[k][j]-'0') ok=0; if(ok&&tp[hi-l]==1){ kz=k; L=l; } }
    if(kz<0||m!=0||H!=b){ printf("FVMUT: no S_k tail or not at a gen (m=%d H-b=%d)\n",m,H-b); return 2; }
    FILE*g=fopen(getenv("FVMUT"),"r"); if(!g){ printf("FVMUT: no file\n"); return 2; }
    static unsigned char nw[200000]; int n=0; char tok[64]; int nt=0;
    while(fscanf(g,"%63s",tok)==1){ int w=atoi(tok); char st=tok[strlen(tok)-1]; if(w<4||(w&1)||(st!='L'&&st!='H')){ printf("FVMUT: bad token %s\n",tok); return 2; }
      nw[n++]=0; if(st=='L'){ for(int j=1;j<w;j++) nw[n++]=1; } else { nw[n++]=1; nw[n++]=0; for(int j=3;j<w;j++) nw[n++]=1; } nt++; }
    fclose(g);
    int oldW=hi-L+1-b; static unsigned char tl[64]; for(int j=0;j<L;j++) tl[j]=tp[hi-L+1+j]; if(getenv("FVMUTK")){ kz=atoi(getenv("FVMUTK")); if(kz<5||kz>8){ printf("FVMUTK out of range\n"); return 2; } L=strlen(FR_S[kz]); for(int j=0;j<L;j++) tl[j]=FR_S[kz][j]-'0'; }
    for(int y=b;y<=hi+8;y++) tp[y]=0; for(int j=0;j<n;j++) tp[b+j]=nw[j]; for(int j=0;j<L;j++) tp[b+n+j]=tl[j]; hi=b+n+L-1;
    printf("FVMUT: replaced word of %d cells by %d tokens (%d cells), tail S%d kept, hi-b=%d\n",oldW,nt,n,kz,hi-b);  if(getenv("FVDUMP")){ flushT(); fv_t0=T; fv_t0set=1; dump_tape("MUT"); } }
  if(resumed){ resumed_now=1; flushT(); token_mode(EV_CALL,1); seg_reset=1; }
  for(;;){
    if(seg_reset){ fn_segstart(); seg0=nexp_total; segH=H; segS=S; seg_reset=0; { int n=0; for(int y=b-20;y<=hi&&n<19990;y++){ if(y==H) segdump[n++]='|'; if(y==z) segdump[n++]='#'; segdump[n++]='0'+tp[y]; } segdump[n]=0; } }
    /* explicit step */
    int r=tp[H];
    if(S==SF&&r==0){ flushT(); printf("HALT t=%s\n",tstr()); return 0; }
    if(S==SE&&r==0){ int x=H;
      for(int i=0;i<pend_n;i++) if(x>=pend_x[i]-2&&x<=pend_x[i]+2){ fh_ent[x-pend_x[i]+2]++; { int zc = (m>0 && z==x)?0:((m>0)?1:((b==x)?2:3)); fk_cls[pend_s[i]][zc]++; if(pend_e[i]>fk_emax) fk_emax=pend_e[i]; { int mx=pend_mx[i]; int bin = mx< -60 ? 0 : mx+61; if(bin>63) bin=63; fk_mxhist[bin]++; fk_dis_tot+=pend_dis[i]; fk_ovf_tot+=(n_ovf-pend_ovf0[i]); if(pend_dis[i]||mx>-4){ flushT(); printf("FK near t=%s s=%d mx=%d dis=%d ovf=%ld hi-x=%d l=%d\n",tstr(),pend_s[i],mx,pend_dis[i],n_ovf-pend_ovf0[i],hi-x,x-pend_x[i]); } } if(pend_s[i]!=1||zc!=0){ flushT(); printf("FK odd entry t=%s s=%d zc=%d l=%d e=%ld hi-x=%d z-x=%d b-x=%d m=%d\n",tstr(),pend_s[i],zc,x-pend_x[i],pend_e[i],hi-x,z-x,b-x,m); } } pend_x[i]=pend_x[pend_n-1]; pend_s[i]=pend_s[pend_n-1]; pend_e[i]=pend_e[pend_n-1]; pend_mx[i]=pend_mx[pend_n-1]; pend_dis[i]=pend_dis[pend_n-1]; pend_ovf0[i]=pend_ovf0[pend_n-1]; pend_n--; i--; }
      if(tp[x+1]&&tp[x+2]){ if(tp[x+3]==0){ fh_k2++; if((fs_kind==1)&&nexp_total==fs_seg0&&x==fs_z0){ fn_k2bz++; fn_k2bzpos[fs_m0>0?0:1]++; { int r=0; while(tp[x+4+r]) r++; int rc=r>7?7:r; fn_k2l2[fs_l2>0][rc]++; } } else if(hi-x<=12) fn_k2tail++; else { fn_k2oth++; flushT(); printf("FN K2OTHER t=%s kind=%d step=%llu x-z=%d x-b=%d hi-x=%d m=%d\n",tstr(),fs_kind,(unsigned long long)(nexp_total-fs_seg0),x-z,x-b,hi-x,m); } if(tp[x-1]==0&&tp[x-2]==1){ fh_k2bad++; flushT(); printf("FH K2-ZIG t=%s\n",tstr()); } if(pend_n<256){ pend_s[pend_n]=0; pend_e[pend_n]=0; pend_mx[pend_n]=-1000000; pend_dis[pend_n]=0; pend_ovf0[pend_n]=(int)n_ovf; pend_x[pend_n++]=x; } }
        else { for(int i=0;i<pend_n;i++) if(pend_x[i]==x+4) fh_endA4++;
          int k=0; while(tp[x+1+k]) k++; if(k==4){ fh_r4near++; { int c = (fs_kind==1&&nexp_total==fs_seg0&&x==fs_z0)?0:(hi-x<=12?1:2); fn_r4[c]++; if(c==2&&fn_r4p++<20){ flushT(); printf("FN R4NEAR-OTHER t=%s kind=%d x-z=%d hi-x=%d right=%d%d%d%d\n",tstr(),fs_kind,x-z,hi-x,tp[x+5],tp[x+6],tp[x+7],tp[x+8]); } } if(tp[x+6]&&!tp[x+8]){ fh_r[4]++; flushT(); printf("FH R4 t=%s\n",tstr()); } } } }
      if(tp[x+1]==0){ if(tp[x-1]){ fh_ch0++; if(tp[x+2]&&!tp[x+3]&&tp[x+4]&&!tp[x+6]){ fh_r[2]++; flushT(); printf("FH R2 t=%s\n",tstr()); }
          if(!tp[x-7]&&tp[x-6]&&tp[x-5]&&!tp[x-4]&&tp[x-3]&&tp[x-2]){ fh_r[3]++; flushT(); printf("FH R3 t=%s\n",tstr()); } }
        else { int n=0; while(tp[x-2-2*n]==1&&tp[x-1-2*n]==0) n++; if(n>=1&&tp[x-1-2*n]==1){ int bb=x-1-2*n; fh_ch1++;
            if(!tp[bb-6]&&tp[bb-5]&&tp[bb-4]&&!tp[bb-3]&&tp[bb-2]&&tp[bb-1]){ fh_r[5]++; flushT(); printf("FH R5 t=%s\n",tstr()); } } } } }
    if(S==SD&&r==0&&tp[H-1]==0){ int y=H,n=0; while(tp[y+1+n]) n++;
      if(!tp[y-2]&&tp[y-3]){ fh_z3[n&1]++; int c = hi-y<=12 ? 1 : (fs_kind==1?0:2); fn_z3[c][n&1]++; if(c==0){ int dz=y-z; fn_z3pos[dz<0?0:(dz>62?63:dz+1)]++; fn_z3n[n>30?31:n]++; } }
      if(n>=1&&!tp[y-5]&&tp[y-4]&&tp[y-3]&&!tp[y-2]){ fh_r[n&1]++; if(n&1){ flushT(); printf("FH R1odd t=%s\n",tstr()); } } }
    if(S==SE&&r==0){ n_e0++;
      if(tp[H+1]==1&&tp[H+2]==1&&tp[H+3]==0&&tp[H+4]==1&&tp[H+6]==0){ flushT(); printf("HPRIME-VIOLATION t=%s e=%d\n",tstr(),H-ORG); dump_tape("HV"); return 0; }
      if(tp[H+1]&&tp[H+2]){ int k=0; while(tp[H+1+k]) k++;
        if(!(k&1)){ if(k==2) n_k2++;
          if((k==4||k==6||k==8)&&hi-H>12){ if(k==6&&hi-H==16) fr_new(H+7); n_start++; if(!seen_start_this_epoch){ seen_start_this_epoch=1; flushT(); printf("FIRSTSTART a=%d k=%d t=%s f-b=%d m=%d d=%d hi-f=%d\n",last_a,k,tstr(),H-b,m,d,hi-H); if(DUMPSTART) dump_tape("ST"); if(getenv("FVU")){ printf("FVU a=%d m=%d d=%d :",last_a,m,d); for(int i=1;i<=m;i++) printf(" %d%s/%llu",tw(i),todd[i]?"o":"",(unsigned long long)ts[i]); printf(" | N="); for(int y=H;y<=hi;y++) putchar('0'+tp[y]); printf("\n"); } } } } } }
    if(fs_kind==2&&fs_arr<0&&H>=fs_b0) fs_arr=S;
    if(H<fs_minH) fs_minH=H; if(H>fs_maxH) fs_maxH=H;
    if(fq_tr&&((S==SE&&r==0)||(S==SD&&fq_prevS!=SD))){ printf("TR %c z=%d H-z0=%+d ",'A'+S,z-fs_z0,H-fs_z0); for(int y=fs_z0-24;y<=hi;y++){ if(y==fs_z0) putchar('#'); if(y==H) putchar('['); putchar('0'+tp[y]); } printf("\n"); }
    fq_prevS=S;
    int ph=H, w=WT[S][r]; int fr_ps=S, fr_r=r;
    tp[H]=(unsigned char)w; H+=MV[S][r]; S=NX[S][r]; if(fr_n) fr_step(ph,fr_ps,fr_r); texp++; nexp_total++; fq_cross(ph,H); ib_cross(ph,H); if(lw_on&&nexp_total-fs_seg0>(fq_h==2?8:4)) { if(S==SE&&tp[H]==0&&H<lw_o&&!lw_open&&H>ph) lw_e(); else lw_step(ph,H); } else if(lw_on&&H==lw_o&&S==SE&&tp[H]==0&&H>ph){ lw_open=1; lw_calls++; }
    if(w) for(int i=0;i<pend_n;i++) if(ph==pend_x[i]+2||ph==pend_x[i]+3){ fh_unres++; pend_x[i]=pend_x[pend_n-1]; pend_s[i]=pend_s[pend_n-1]; pend_e[i]=pend_e[pend_n-1]; pend_mx[i]=pend_mx[pend_n-1]; pend_dis[i]=pend_dis[pend_n-1]; pend_ovf0[i]=pend_ovf0[pend_n-1]; pend_n--; i--; }
    for(int i=0;i<pend_n;i++){ pend_e[i]++; if(pend_e[i]>5 && ph-pend_x[i]>pend_mx[i]) pend_mx[i]=ph-pend_x[i]; }
    if(H<lo){ lo=H; if(lo<100){printf("tape left\n");return 1;} }
    if(H>hi){ hi=H; if(hi>TSZ-100){printf("tape right\n");return 1;} }
    if(nexp_total>LIMX){ flushT(); printf("EXPLICIT BUDGET t=%s\n",tstr()); break; }
    /* tail visit */
    if(invisit&&ph==vw&&H==vw-1) invisit=0;
    if(!invisit&&H==ph+1&&H==hi-12){ invisit=1; vw=H; n_visit++; char wbuf[14]; for(int i=0;i<13;i++) wbuf[i]='0'+tp[H+i]; wbuf[13]=0; int ok=0;
      for(int v=0;v<10;v++) if(!strcmp(wbuf,TVW[v])){ ok=(TVS[v]==S)?v+1:-(v+1); break; }
      if(ok<=0){ n_es_bad++; flushT(); printf("VISIT-NOT-ES t=%s state=%c window=%s code=%d\n",tstr(),'A'+S,wbuf,ok); }
      else if(verbose) { flushT(); printf("VISIT TV%d t=%s\n",ok,tstr()); } }
    /* switches */
    if(m>0&&ph==z&&H==z-1){
      if(S==SD&&tp[z]==0){ for(int i=0;i<pend_n;i++) if(!pend_s[i]) pend_s[i]=(z==pend_x[i])?1:2; if(!Cvalid){fprintf(stderr,"RET with C invalid\n");return 5;} flushT(); n_ret++; ck("ret"); SEG("ret"); token_mode(EV_RET,m); seg_reset=1; continue; }
      for(int i=0;i<pend_n;i++){ if(!pend_s[i]) pend_s[i]=3; pend_dis[i]++; } n_diss++; m--; z=tu[m+1]; continue; }
    if(m==0&&Cvalid&&ph==b&&H==b-1){
      if(S==SD&&tp[b]==0){ for(int i=0;i<pend_n;i++) if(!pend_s[i]) pend_s[i]=(b==pend_x[i])?4:5; flushT(); n_ret++; ck("ret0"); SEG("ret0"); token_mode(EV_RET,0); seg_reset=1; continue; }
      Cvalid=0; n_cdiss++; continue; }
    if(!Cvalid&&m>0&&ph==b-1&&H==b){
      if(S==SE&&tp[b]==0){ parse_C(); Cvalid=1; n_core++; flushT();
        int a=count_prefix(); if(a==last_a+1){ printf("EPOCH a=%d t=%s m=%d d=%d width=%d ovf=%ld diss=%ld bot=%ld start=%ld k2=%ld visits=%ld esbad=%ld explicit=%llu batch=%ld aops=%ld cpu=%.1f\n",a,tstr(),m,d,hi-lo,n_ovf,n_diss,n_bot,n_start,n_k2,n_visit,n_es_bad,(unsigned long long)nexp_total,n_batch,n_aops,(double)clock()/CLOCKS_PER_SEC); last_a=a; g_last_a=a; seen_start_this_epoch=0; fh_print("EPOCH"); fn_print(); fq_report(); fr_report("EPOCH"); fu_report(); fu_cntrep(); fu_val(); if(DUMPSTART) dump_tape("EP"); fflush(stdout); if(a>MAXEPOCH && !(SAVE&&getenv("FZLAST"))) break; }
        if(DUMPSTART>1 && n_core%DUMPSTART==0) dump_tape("CORE");
        if(SAVE&&!resumed_now&&((double)clock()/CLOCKS_PER_SEC>lastsave+saveint||(getenv("FZLAST")&&last_a>MAXEPOCH))){ lastsave=(double)clock()/CLOCKS_PER_SEC; printf("SAVED core t=%s\n",tstr()); fflush(stdout); FILE*f=fopen(SAVE,"wb"); fwrite(tp,1,TSZ,f); SV(lo);SV(hi);SV(H);SV(S);SV(T);SV(nexp_total);SV(last_a);SV(seen_start_this_epoch);SV(invisit);SV(vw);SV(b);SV(d);SV(cval);SV(Cvalid);SV(m);SV(z);
          SV(n_ovf);SV(n_diss);SV(n_cdiss);SV(n_core);SV(n_gen);SV(n_bot);SV(n_ret);SV(n_absorb);SV(n_start);SV(n_k2);SV(n_visit);SV(n_es_bad);SV(n_e0);SV(n_lext);SV(n_stop);SV(n_batch);SV(n_aops); fwrite(tu,sizeof tu,1,f); fwrite(tk,sizeof tk,1,f); fwrite(todd,sizeof todd,1,f); fwrite(ts,sizeof ts,1,f); fclose(f); } if(getenv("FZLAST")&&last_a>MAXEPOCH) break;
        resumed_now=0;
        ck("core"); SEG("core"); token_mode(EV_CALL,1); seg_reset=1; continue; }
      m=0; z=b; continue; }
    if(!Cvalid&&m==0&&H==ph+1&&S==SE&&tp[H]==0&&H-2>lo&&tp[H-1]==tp[H-2]){ int k,bit,od; int w=parse_L(H,&k,&bit,&od);
      if(w&&H+w-1<=hi-13){ b=H; z=b; m=0; parse_C(); Cvalid=1; n_gen++; flushT();
        int a=count_prefix(); if(a==last_a+1){ epoch_just=1; printf("EPOCH a=%d t=%s m=%d d=%d width=%d ovf=%ld diss=%ld bot=%ld start=%ld k2=%ld visits=%ld esbad=%ld explicit=%llu batch=%ld aops=%ld cpu=%.1f (gen)\n",a,tstr(),m,d,hi-lo,n_ovf,n_diss,n_bot,n_start,n_k2,n_visit,n_es_bad,(unsigned long long)nexp_total,n_batch,n_aops,(double)clock()/CLOCKS_PER_SEC); last_a=a; g_last_a=a; seen_start_this_epoch=0; fh_print("EPOCH"); fn_print(); fq_report(); fr_report("EPOCH"); fu_report(); fu_cntrep(); fu_val(); if(DUMPSTART) dump_tape("EP"); fflush(stdout); if(a>MAXEPOCH && !(SAVE&&getenv("FZLAST"))) break; }
        if(DUMPSTART>1) dump_tape("GEN");
        if(SAVE&&!resumed_now&&epoch_just){ FILE*f=fopen(SAVE,"wb"); fwrite(tp,1,TSZ,f); SV(lo);SV(hi);SV(H);SV(S);SV(T);SV(nexp_total);SV(last_a);SV(seen_start_this_epoch);SV(invisit);SV(vw);SV(b);SV(d);SV(cval);SV(Cvalid);SV(m);SV(z);
          SV(n_ovf);SV(n_diss);SV(n_cdiss);SV(n_core);SV(n_gen);SV(n_bot);SV(n_ret);SV(n_absorb);SV(n_start);SV(n_k2);SV(n_visit);SV(n_es_bad);SV(n_e0);SV(n_lext);SV(n_stop);SV(n_batch);SV(n_aops); fwrite(tu,sizeof tu,1,f); fwrite(tk,sizeof tk,1,f); fwrite(todd,sizeof todd,1,f); fwrite(ts,sizeof ts,1,f); fclose(f); } if(getenv("FZLAST")&&last_a>MAXEPOCH) break;
        resumed_now=0; epoch_just=0;
        ck("gen"); SEG("gen"); token_mode(EV_CALL,1); seg_reset=1; continue; } }
  }
  ib_report(); fh_print("FINAL"); fn_print(); fq_report(); fr_report("FINAL"); fu_report(); fu_phrep(); fr_hists(); for(int a=0;a<5;a++) for(int c=0;c<4;c++) if(fk_cls[a][c]) printf("FK firstswitch=%d entry_zclass=%d : %ld\n",a,c,fk_cls[a][c]); printf("FK max explicit steps END->entry %ld ; diss during pending %ld ; ovf during pending %ld\n",fk_emax,fk_dis_tot,fk_ovf_tot); for(int q=0;q<64;q++) if(fk_mxhist[q]) printf("FK maxH-xp bin %d : %ld\n",q==0?-999:q-61,fk_mxhist[q]); flushT(); printf("FINAL lext=%ld t=%s explicit=%llu ovf=%ld diss=%ld cdiss=%ld core=%ld gen=%ld bot=%ld ret=%ld absorb=%ld start=%ld k2=%ld visits=%ld esbad=%ld E0explicit=%ld m=%d d=%d width=%d\n",
    n_lext,tstr(),(unsigned long long)nexp_total,n_ovf,n_diss,n_cdiss,n_core,n_gen,n_bot,n_ret,n_absorb,n_start,n_k2,n_visit,n_es_bad,n_e0,m,d,hi-lo);
  return 0; }
#endif
