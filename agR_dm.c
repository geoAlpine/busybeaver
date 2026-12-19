/* agR_dm.c (agent R, 2026-12-19): candidate 4, a C transcription of the word-run macro system of
   google-deepmind/cryptids (Apache-2.0), file BusyBeaver/BB6/Accelerations/WordRunReduction/
   M_1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RAHHH.lean (commit b4d84c3): modes A0 C DL BL C1, tokens, encodings,
   resolveA1 / resolvePad3 / resolveC1R0 / stepMacro.  Written from reading the definitions (their code was not run).
   Our own check: every macro step s -> s' is replayed on the real machine (evalCfg s, step by step, until the
   configuration equals evalCfg s'), so the transcription is tested against the machine, not trusted.
   usage:
     agR_dm orbit NMACRO MAXSTEPS        from their s0: replay NMACRO macro steps on the machine (prints mismatches)
     agR_dm syn J d0 d1 ... -- NMACRO MAXSTEPS
         run the machine from our overflow form $ 11 (01)^J [B0] 1^3 0^(5d0+3) 1 0^(5d1+4) 1 ... $,
         stop at the first configuration that parses as a valid-shaped Sys of their system, then follow stepMacro
         (replaying each step on the machine while it is cheap, MAXSTEPS per step) and report HALT (none) or the
         first C-mode Sys with an all-normal right side.                                                     */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned char *a; long n; } BLs;           /* bool list, a[0] = front */
typedef struct { int t; long n; } Tk;
typedef struct { Tk *a; long n; } TLs;                       /* token list, a[0] = front */
enum { A0, MC, DL, BL, C1 };
enum { L0, L1, L5, Lz0, Lz1 };
enum { R0, R1, R2, Rz4 };
typedef struct { int m; TLs L, R; } Sys;
static const char *MN[]={"A0","C","DL","BL","C1"}, *LN[]={"L0","L1","L5","Lz0","Lz1"}, *RN[]={"R0","R1","R2","Rz4"};
/* ---- bool lists ---- */
static BLs bnew(long n){ BLs x; x.a=calloc(n+1,1); x.n=n; return x; }
static BLs brep(long n,int v){ BLs x=bnew(n); memset(x.a,v,n); return x; }
static BLs bcat(BLs x,BLs y){ BLs z=bnew(x.n+y.n); memcpy(z.a,x.a,x.n); memcpy(z.a+x.n,y.a,y.n); return z; }
static BLs bcons(int v,BLs x){ BLs z=bnew(x.n+1); z.a[0]=v; memcpy(z.a+1,x.a,x.n); return z; }
static BLs bdrop(BLs x,long k){ if(k>x.n)k=x.n; BLs z=bnew(x.n-k); memcpy(z.a,x.a+k,x.n-k); return z; }
static BLs btrim(BLs x){ long n=x.n; while(n>0&&!x.a[n-1]) n--; BLs z=bnew(n); memcpy(z.a,x.a,n); return z; }
static int ballF(BLs x){ for(long i=0;i<x.n;i++) if(x.a[i]) return 0; return 1; }
static long splitLF(BLs z,BLs *rest){ long i=0; while(i<z.n&&!z.a[i]) i++; if(i>=z.n){ *rest=bnew(0); return i; } *rest=bdrop(z,i+1); return i; }
static long splitLT(BLs z,BLs *rest){ long i=0; while(i<z.n&&z.a[i]) i++; *rest=bdrop(z,i); return i; }
/* iterInc N u = (val u + N) mod 2^len u, N given as a bool list (LSB first) */
static BLs iterInc(BLs N,BLs u){ BLs z=bnew(u.n); int c=0; for(long i=0;i<u.n;i++){ int s=u.a[i]+(i<N.n?N.a[i]:0)+c; z.a[i]=s&1; c=s>>1; } return z; }
static BLs pow2m1(long k){ return brep(k,1); }                 /* 2^k - 1 */
static BLs pow2m2(long k){ BLs x=brep(k,1); if(k>0) x.a[0]=0; return x; } /* 2^k - 2 (k>=1) */
static BLs remBl(BLs u){ BLs z=bnew(u.n); for(long i=0;i<u.n;i++) z.a[i]=!u.a[i]; return z; }
/* ---- token lists ---- */
static TLs tnew(long n){ TLs x; x.a=calloc(n+1,sizeof(Tk)); x.n=n; return x; }
static TLs tcons(int t,long d,TLs x){ TLs z=tnew(x.n+1); z.a[0].t=t; z.a[0].n=d; memcpy(z.a+1,x.a,x.n*sizeof(Tk)); return z; }
static TLs tdrop(TLs x,long k){ TLs z=tnew(x.n-k); memcpy(z.a,x.a+k,(x.n-k)*sizeof(Tk)); return z; }
static TLs tcat(TLs x,TLs y){ TLs z=tnew(x.n+y.n); memcpy(z.a,x.a,x.n*sizeof(Tk)); memcpy(z.a+x.n,y.a,y.n*sizeof(Tk)); return z; }
static TLs pushRun(int t,long k,TLs x){ if(x.n>0&&x.a[0].t==t){ TLs z=tdrop(x,0); z.a[0].n=x.a[0].n+k+1; return z; } return tcons(t,k,x); }
static TLs one(int t,long d){ return tcons(t,d,tnew(0)); }
static int teq(TLs x,TLs y){ if(x.n!=y.n) return 0; for(long i=0;i<x.n;i++) if(x.a[i].t!=y.a[i].t||x.a[i].n!=y.a[i].n) return 0; return 1; }
static TLs encDataL(BLs w){ TLs r=one(L1,0); for(long i=w.n-1;i>=0;i--) r=pushRun(w.a[i]?L1:L0,0,r); return r; }
static TLs encZDataL(BLs w){ if(w.n==0) return one(Lz1,0); return tcons(w.a[0]?Lz1:Lz0,0,encDataL(bdrop(w,1))); }
static BLs decDataL(TLs L){ BLs out=bnew(0); long i=0;
  while(i<L.n){ Tk f=L.a[i];
    if(L.n-i==1 && f.t==L1){ if(f.n==0) return out; out=bcat(out,brep(f.n,1)); return out; }
    if(f.t==L0){ out=bcat(out,brep(f.n+1,0)); i++; continue; }
    if(f.t==L1){ out=bcat(out,brep(f.n+1,1)); i++; continue; }
    i++; }
  return out; }
static BLs decZDataL(TLs L){ if(L.n==1&&L.a[0].t==Lz1&&L.a[0].n==0) return bnew(0);
  if(L.n>=1&&L.a[0].n==0&&(L.a[0].t==Lz0||L.a[0].t==Lz1)) return bcons(L.a[0].t==Lz1,decDataL(tdrop(L,1)));
  return bnew(0); }
static TLs encRDataR(BLs z){ TLs r=tnew(0); for(long i=z.n-1;i>=0;i--){ if(z.a[i]) r=pushRun(R1,0,r); else { if(r.n>0) r=tcons(R0,0,r); } } return r; }
static BLs decRDataR(TLs R){ BLs out=bnew(0); for(long i=0;i<R.n;i++){ if(R.a[i].t==R0) out=bcat(out,brep(1,0)); else if(R.a[i].t==R1) out=bcat(out,brep(R.a[i].n+1,1)); } return out; }
static Sys mk(int m,TLs L,TLs R){ Sys s; s.m=m; s.L=L; s.R=R; return s; }
/* ---- resolve functions ---- */
static Sys resolveA1(long fuel,BLs w,BLs z){
  for(;;){
    if(fuel==0) return mk(A0,encZDataL(w),one(R1,0));
    fuel--;
    BLs t=btrim(z);
    if(t.n==0) return mk(A0,encZDataL(w),one(R1,0));
    if(t.a[0]){ TLs rt=encRDataR(bdrop(t,1)); if(rt.n==0) return mk(A0,encZDataL(w),one(R2,0)); return mk(A0,encZDataL(w),tcons(R2,0,tcons(Rz4,0,rt))); }
    if(t.n>=2 && t.a[1]){ unsigned char p[5]={0,0,1,1,1}; BLs pp=bnew(5); memcpy(pp.a,p,5); w=bcat(pp,w); z=bdrop(t,2); continue; }
    if(t.n>=3 && !t.a[1] && t.a[2]){ unsigned char p[7]={1,1,0,1,1,1,1}; BLs pp=bnew(7); memcpy(pp.a,p,7); return mk(MC,encZDataL(bcat(pp,w)),encRDataR(bdrop(t,2))); }
    if(t.n>=4 && !t.a[1] && !t.a[2] && t.a[3]){ BLs tail=bdrop(t,4), rest; long r0=splitLT(tail,&rest)+1; BLs zr=bdrop(rest,1);
      unsigned char p[8]={0,1,1,1,1,1,1,1}; BLs pp=bnew(8); memcpy(pp.a,p,8); BLs wm=bcat(pp,w); BLs wf=iterInc(pow2m1(r0+1),wm);
      if(r0%2==0){ long q=r0/2; w=bcons(1,bcat(brep(5*q,0),bcons(1,wf))); z=zr; continue; }
      long q=r0/2; return mk(C1,encZDataL(bcons(0,bcons(1,bcat(brep(5*q+3,0),bcons(1,wf))))),encRDataR(zr)); }
    if(t.n>=4 && !t.a[1] && !t.a[2] && !t.a[3]){ w=bcat(brep(10,1),w); z=bdrop(t,4); continue; }
    return mk(A0,encZDataL(w),one(R1,0)); } }
static Sys resolvePad3(BLs w,long r0,BLs zr){ BLs wf=iterInc(pow2m1(r0+1),w);
  if(r0%2==0){ long q=r0/2; return resolveA1(zr.n+1,bcons(1,bcat(brep(5*q,0),bcons(1,wf))),zr); }
  long q=r0/2; return mk(C1,encZDataL(bcons(0,bcons(1,bcat(brep(5*q+3,0),bcons(1,wf))))),encRDataR(zr)); }
static int verbose=0;
static Sys resolveC1R0(BLs w,long k0,BLs z3){ BLs z3t=btrim(z3); long d=k0+1;
  if(verbose) printf("    resolveC1R0: d=%ld |w|=%ld z3t=%ld bits\n",d,w.n,z3t.n);
  if(z3t.n==0 && ballF(w) && d==w.n){ BLs wi=iterInc(pow2m1(d),brep(d+1,0));
    if((d-1)%2==0){ long q=(d-1)/2; return mk(MC,encZDataL(bcat(brep(5*q+2,0),bcons(1,wi))),tnew(0)); }
    long q=(d-1)/2; return mk(C1,encZDataL(bcat(brep(5*q+4,0),bcons(1,wi))),tnew(0)); }
  BLs wi=iterInc(pow2m2(k0+2),w);
  if(d%2==0){ long q=d/2; BLs wn=bcat(brep(5*q,1),bcons(0,wi)); TLs r3=encRDataR(z3t); if(r3.n==0) return mk(MC,encZDataL(wn),tnew(0)); return mk(MC,encZDataL(wn),tcons(Rz4,0,r3)); }
  long p=(d-1)/2; BLs wn=bcat(brep(5*p+3,0),bcons(1,wi));
  if(z3t.n==0) return mk(MC,encZDataL(wn),tnew(0));
  BLs rest; long r0=splitLF(z3t,&rest); if(verbose) printf("    resolvePad3: r0=%ld\n",r0); return resolvePad3(wn,r0,rest); }
/* returns 0 for none */
static int stepMacro(Sys s,Sys *o){
  switch(s.m){
  case A0:
    if(s.R.n==0){ *o=mk(BL,encDataL(decZDataL(s.L)),tcons(R0,0,one(R1,0))); return 1; }
    if(s.R.n==1&&s.R.a[0].t==R1&&s.R.a[0].n==0){ *o=mk(A0,encZDataL(bcons(1,bcons(1,decZDataL(s.L)))),one(R1,0)); return 1; }
    return 0;
  case MC:
    if(s.L.n>0&&s.L.a[0].t==L5){ long d=s.L.a[0].n; TLs lr=tdrop(s.L,1); TLs reps=tnew(d+1); for(long i=0;i<=d;i++){reps.a[i].t=R0;reps.a[i].n=0;}
      if(s.R.n==0){ *o=mk(DL,lr,tcat(reps,one(R1,0))); return 1; }
      if(s.R.a[0].t==R0){ *o=mk(DL,lr,tcat(reps,pushRun(R1,0,tdrop(s.R,1)))); return 1; }
      return 0; }
    if(s.R.n==0){ *o=mk(DL,s.L,one(R1,0)); return 1; }
    { Tk f=s.R.a[0]; TLs rr=tdrop(s.R,1);
      if(f.t==Rz4){ BLs w=decZDataL(s.L), z=decRDataR(rr), st; long k=splitLF(z,&st); BLs wi=iterInc(pow2m1(k+1),w);
        if(verbose) printf("    C/Rz4: k=%ld |w|=%ld rest bits %ld\n",k,w.n,st.n);
        if(k%2==0){ long m=k/2; BLs wn=bcat(brep(5*m+1,0),bcons(1,wi)); *o=mk(MC,encZDataL(wn),encRDataR(bcons(1,st))); return 1; }
        long m=(k-1)/2; BLs wn=bcat(brep(5*m+4,0),bcons(1,wi)); TLs rs=encRDataR(st);
        if(rs.n==0){ long a=5*m+4; long Lp=wn.n; BLs z3=iterInc(remBl(wi),brep(w.n,0)); *o=resolveC1R0(brep(Lp,0),a-1,z3); return 1; }
        *o=mk(MC,encZDataL(wn),tcons(Rz4,0,rs)); return 1; }
      if(f.t==R2){ BLs w=decZDataL(s.L); *o=mk(MC,encZDataL(bcat(brep(f.n+1,0),w)),rr); return 1; }
      if(f.t==R1){ *o=mk(MC,tcons(L5,f.n,s.L),rr); return 1; }
      if(f.t==R0){ *o=mk(DL,s.L,pushRun(R1,0,rr)); return 1; } }
    return 0;
  case DL:
    if(s.L.n==0) return 0;
    if(s.L.a[0].t==Lz0){ TLs l=tdrop(s.L,1); *o=mk(MC,tcons(Lz1,0,l),s.R); return 1; }
    if(s.L.a[0].t==Lz1&&s.L.n==1){ *o=mk(C1,one(Lz1,0),s.R); return 1; }
    if(s.L.a[0].t==Lz1){ *o=mk(BL,tdrop(s.L,1),pushRun(R2,0,s.R)); return 1; }
    return 0;
  case BL:
    if(s.L.n==1&&s.L.a[0].t==L1&&s.L.a[0].n==0){ *o=mk(C1,one(Lz1,0),s.R); return 1; }
    if(s.L.n>=1&&s.L.a[0].t==L0&&s.L.a[0].n==0){ *o=mk(MC,tcons(Lz1,0,tdrop(s.L,1)),s.R); return 1; }
    if(s.L.n>=1&&s.L.a[0].t==L0){ TLs l=tdrop(s.L,1); *o=mk(MC,tcons(Lz1,0,tcons(L0,s.L.a[0].n-1,l)),s.R); return 1; }
    if(s.L.n==1&&s.L.a[0].t==L1){ *o=mk(C1,one(Lz1,0),pushRun(R2,s.L.a[0].n-1,s.R)); return 1; }
    if(s.L.n>=1&&s.L.a[0].t==L1){ *o=mk(BL,tdrop(s.L,1),pushRun(R2,s.L.a[0].n,s.R)); return 1; }
    return 0;
  case C1:
    if(s.R.n==0){ *o=mk(MC,tcons(L5,0,s.L),tnew(0)); return 1; }
    { Tk f=s.R.a[0]; TLs rr=tdrop(s.R,1); BLs w=decZDataL(s.L);
      if(f.t==R2){ *o=mk(C1,encZDataL(bcat(brep(f.n+1,0),w)),rr); return 1; }
      if(f.t==R1&&f.n==0&&s.R.n==1){ *o=mk(DL,encZDataL(bcons(0,w)),one(R1,0)); return 1; }
      if(f.t==R1&&f.n==0){ *o=mk(MC,encZDataL(bcons(0,w)),tcons(Rz4,0,rr)); return 1; }
      if(f.t==R1){ *o=mk(MC,encZDataL(bcons(0,w)),tcons(Rz4,0,tcons(R1,f.n-1,rr))); return 1; }
      if(f.t==R0){ BLs z=decRDataR(s.R), rest; long k=splitLF(z,&rest); *o=resolveC1R0(w,k-1,rest); return 1; } }
    return 0; }
  return 0; }
/* ---- tapes ---- */
static const int WL[5][5]={{1,0},{1,1},{1,1,1,1,1},{0,1,0},{0,1,1}}; static const int WLn[5]={2,2,5,3,3}, SL[5]={1,1,1,0,0};
static const int WR[4][5]={{0,0,0,0,0},{1,0,0,0,0},{1,1},{0,0,0,0}}; static const int WRn[4]={5,5,2,4}, SR[4]={0,1,1,0};
static const int QM[5]={0,2,3,1,2};
typedef struct { unsigned char *c; long n; } Half;   /* c[0] = cell next to the head side */
static Half halfL(Sys s){ long n=0; for(long i=0;i<s.L.n;i++) n+=WLn[s.L.a[i].t]*(SL[s.L.a[i].t]*s.L.a[i].n+1); Half h; h.c=calloc(n+8,1); h.n=0;
  if(s.m==A0){ h.c[h.n++]=1; h.c[h.n++]=1; h.c[h.n++]=1; }
  for(long i=0;i<s.L.n;i++){ int t=s.L.a[i].t; long r=SL[t]*s.L.a[i].n+1; for(long k=0;k<r;k++) for(int q=0;q<WLn[t];q++) h.c[h.n++]=WL[t][q]; } return h; }
static Half halfR(Sys s){ long n=0; for(long i=0;i<s.R.n;i++) n+=WRn[s.R.a[i].t]*(SR[s.R.a[i].t]*s.R.a[i].n+1); Half h; h.c=calloc(n+8,1); h.n=0;
  if(s.m==BL||s.m==C1) h.c[h.n++]=1;
  for(long i=0;i<s.R.n;i++){ int t=s.R.a[i].t; long r=SR[t]*s.R.a[i].n+1; for(long k=0;k<r;k++) for(int q=0;q<WRn[t];q++) h.c[h.n++]=WR[t][q]; } return h; }
/* machine */
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define TS (1L<<24)
static unsigned char *tp; static long hp; static int hst; static long tlo,thi;
static void load(Sys s){ memset(tp+tlo-2,0,thi-tlo+5); Half l=halfL(s), r=halfR(s); hp=TS; hst=QM[s.m];
  if(s.m==DL||s.m==BL){ /* head on first cell of the left half */ for(long i=0;i<l.n;i++) tp[hp-i]=l.c[i]; for(long i=0;i<r.n;i++) tp[hp+1+i]=r.c[i]; tlo=hp-l.n; thi=hp+1+r.n; }
  else { for(long i=0;i<l.n;i++) tp[hp-1-i]=l.c[i]; for(long i=0;i<r.n;i++) tp[hp+i]=r.c[i]; tlo=hp-1-l.n; thi=hp+r.n; }
  free(l.c); free(r.c); }
/* does the current machine configuration equal evalCfg(s)? (blank-insensitive) */
static int same(Sys s){ if(hst!=QM[s.m]) return 0; Half l=halfL(s), r=halfR(s); int ok=1; long h0= (s.m==DL||s.m==BL)? hp : hp-1; long r0=(s.m==DL||s.m==BL)? hp+1 : hp;
  for(long i=0;ok && (h0-i>=tlo-1 || i<l.n);i++){ int want= i<l.n? l.c[i]:0; if(tp[h0-i]!=want) ok=0; }
  for(long i=0;ok && (r0+i<=thi+1 || i<r.n);i++){ int want= i<r.n? r.c[i]:0; if(tp[r0+i]!=want) ok=0; }
  if(ok && h0-l.n+1<tlo-1){} free(l.c); free(r.c); return ok; }
static long long steprun(Sys to,long long max){ for(long long i=1;i<=max;i++){ int x=tp[hp]; if(H[hst][x]) return -2; tp[hp]=W[hst][x]; hp+=M[hst][x]; hst=X[hst][x]; if(hp<tlo)tlo=hp; if(hp>thi)thi=hp; if(hp<100||hp>2*TS-100) return -3; if(hst==QM[to.m] && same(to)) return i; } return -1; }

/* ---- parse a machine configuration as a Sys of the given mode (shape only; then checked with same()) ---- */
static int getL(long i){ return tp[i]; }
static int parseLeft(int m,long h0,TLs *out){ /* cells h0, h0-1, ... */
  long i=h0; if(m==A0){ if(!(getL(i)==1&&getL(i-1)==1&&getL(i-2)==1)) return 0; i-=3; }
  long lend=tlo-1; /* everything left of lend is blank */
  long d=-1; if(m==MC && getL(i)==1){ long k=0; while(i-k>=lend && getL(i-k)==1) k++; if(k%5) return 0; d=k/5-1; i-=k; }
  int z = (m!=BL); BLs w=bnew(0);
  if(z){ if(getL(i)!=0) return 0; i--; }
  /* pairs (1,x) until blank; last pair (1,1) */
  BLs bits=bnew(0); while(i>=lend){ if(getL(i)==0 && getL(i-1)==0){ /* blank? */ int allb=1; for(long q=i;q>=lend;q--) if(getL(q)){allb=0;break;} if(allb) break; return 0; } if(getL(i)!=1) return 0; bits=bcat(bits,brep(1,getL(i-1))); i-=2; }
  if(bits.n==0 || !bits.a[bits.n-1]) return 0; w=bits; w.n--; 
  TLs L= z? encZDataL(w) : encDataL(w); if(d>=0) L=tcons(L5,d,L); *out=L; return 1; }
static int parseRight(int m,long r0,TLs *out){ long i=r0; long rend=thi+1; if(m==BL||m==C1){ if(tp[i]!=1) return 0; i++; }
  long last=-1; for(long q=rend;q>=i;q--) if(tp[q]){ last=q; break; }
  TLs R=tnew(0); TLs pre=tnew(0);
  long a=-1; while(i+1<=last && tp[i]==1 && tp[i+1]==1){ a++; i+=2; } if(a>=0) pre=tcat(pre,one(R2,a));
  if(last<i){ *out=pre; return 1; }
  long Lr=last-i+1; if(Lr%5==0){ if(tp[i]||tp[i+1]||tp[i+2]||tp[i+3]) return 0; pre=tcat(pre,one(Rz4,0)); i+=4; Lr-=4; }
  if(Lr%5!=1) return 0; BLs z=bnew(0); while(i<=last){ if(tp[i+1]||tp[i+2]||tp[i+3]||tp[i+4]) return 0; z=bcat(z,brep(1,tp[i])); i+=5; }
  R=tcat(pre,encRDataR(z)); *out=R; return 1; }

static int encOnly(TLs R,long from){ for(long i=from;i<R.n;i++) if(R.a[i].t!=R0&&R.a[i].t!=R1) return 0; return 1; }
static int shapeOK(Sys s){ int Lz = s.L.n>0 && (s.L.a[0].t==Lz0||s.L.a[0].t==Lz1); int L5h = s.L.n>1 && s.L.a[0].t==L5 && (s.L.a[1].t==Lz0||s.L.a[1].t==Lz1);
  int Ld = s.L.n>0 && (s.L.a[0].t==L0||s.L.a[0].t==L1); TLs R=s.R; int R2h = R.n>0&&R.a[0].t==R2; int Rz4h=R.n>0&&R.a[0].t==Rz4;
  switch(s.m){
  case A0: return Lz && (R.n==0 || (R.n==1&&R.a[0].t==R1&&R.a[0].n==0) || (R.n==1&&R.a[0].t==R2&&R.a[0].n==0) || (R.n>2&&R2h&&R.a[0].n==0&&R.a[1].t==Rz4&&encOnly(R,2)));
  case MC: if(L5h) return encOnly(R,0) && (R.n==0||R.a[0].t==R0); if(!Lz) return 0; if(Rz4h) return R.n>1&&encOnly(R,1); if(R2h) return R.n>1&&encOnly(R,1); return encOnly(R,0);
  case DL: return Lz && R.n>0 && encOnly(R,0);
  case BL: return Ld && ((R2h&&R.n>1&&encOnly(R,1)) || (R.n>0&&encOnly(R,0)));
  case C1: return Lz && ((R2h&&encOnly(R,1)) || encOnly(R,0)); }
  return 0; }
static int parseSys(Sys *s){ for(int m=0;m<5;m++){ if(QM[m]!=hst) continue; long h0=(m==DL||m==BL)? hp : hp-1; long r0=(m==DL||m==BL)? hp+1 : hp; TLs L,R;
    if(!parseLeft(m,h0,&L)) continue; if(!parseRight(m,r0,&R)) continue; Sys t=mk(m,L,R); if(shapeOK(t) && same(t)){ *s=t; return 1; } } return 0; }
static void pr(Sys s){ printf("%s L:",MN[s.m]); for(long i=0;i<s.L.n&&i<12;i++) printf(" %s^%ld",LN[s.L.a[i].t],s.L.a[i].n); if(s.L.n>12) printf(" ...(%ld)",s.L.n); printf(" | R:"); for(long i=0;i<s.R.n&&i<12;i++) printf(" %s^%ld",RN[s.R.a[i].t],s.R.a[i].n); if(s.R.n>12) printf(" ...(%ld)",s.R.n); printf("\n"); }
int main(int c,char**v){ const char*spec="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
  for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = spec + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
  tp=calloc(2*TS,1); tlo=TS; thi=TS; verbose=getenv("V")!=0;
  if(!strcmp(v[1],"orbit")){ long NM=atol(v[2]); long long MX=atoll(v[3]);
    /* s0 = A0 [(Lz0,0),(L1,0),(L0,0),(L1,0)] []; first check: blank tape reaches evalCfg s0 */
    TLs L=tnew(4); int tk[4]={Lz0,L1,L0,L1}; for(int i=0;i<4;i++){L.a[i].t=tk[i];L.a[i].n=0;} Sys s=mk(A0,L,tnew(0));
    hp=TS; hst=0; tlo=thi=TS; long long n0=steprun(s,100000); printf("blank tape -> s0 in %lld steps\n",n0);
    long long tot=n0; long bad=0, skipped=0;
    for(long k=0;k<NM;k++){ Sys o; if(!stepMacro(s,&o)){ printf("macro %ld: none (halt predicted)\n",k); break; }
      long long r=steprun(o,MX); if(r<0){ if(r==-1){ skipped++; load(o); } else { bad++; printf("macro %ld: machine %s\n",k,r==-2?"HALTS":"tape limit"); pr(s); pr(o); load(o);} } else tot+=r;
      if(verbose) { printf("%ld (+%lld): ",k,r); pr(o); }
      s=o; }
    printf("orbit: %ld macro steps, %ld replayed on the machine (%lld machine steps), %ld too long (reloaded), %ld bad\n",NM,NM-skipped-bad,tot,skipped,bad); return 0; }

  if(!strcmp(v[1],"syn")){ int i=2; long J=atol(v[i++]); long dg[256]; int nd=0; while(i<c && strcmp(v[i],"--")) dg[nd++]=atol(v[i++]); i++; long NM=atol(v[i]); long long MX=atoll(v[i+1]);
    long len=2+2*J; long st0=TS-len; tp[st0]=1; tp[st0+1]=1; for(long q=0;q<J;q++){ tp[st0+3+2*q]=1; } long r=TS; tp[r++]=0; tp[r++]=1; tp[r++]=1; tp[r++]=1; for(int q=0;q<nd;q++){ r+= q==0? 5*dg[q]+3 : 5*dg[q]+4; tp[r++]=1; } hp=TS; hst=1; tlo=st0; thi=r;
    Sys s; long long t=0; int got=0; for(t=0;t<200000000;t++){ if(parseSys(&s)){ got=1; break; } int x=tp[hp]; if(H[hst][x]){ printf("machine halts at %lld before any parse\n",t); return 0; } tp[hp]=W[hst][x]; hp+=M[hst][x]; hst=X[hst][x]; if(hp<tlo)tlo=hp; if(hp>thi)thi=hp; }
    if(!got){ printf("no parse\n"); return 0; } printf("parsed at machine step %lld: ",t); pr(s);
    long long tot=t; int replay=1;
    for(long k=0;k<NM;k++){ Sys o; if(!stepMacro(s,&o)){ printf("macro %ld: stepMacro = none -> machine halts within 32 steps (their lemma). ",k); pr(s);
        if(replay){ long long q; for(q=0;q<64;q++){ int x=tp[hp]; if(H[hst][x]) break; tp[hp]=W[hst][x]; hp+=M[hst][x]; hst=X[hst][x]; } printf("  replay: machine %s at step %lld\n", q<64?"HALTS":"does not halt within 64 steps", tot+q); } return 0; }
      if(verbose){ printf("%ld: ",k); pr(o); }
      if(replay){ long long rr=steprun(o,MX); if(rr<0){ if(rr==-2){ printf("MISMATCH: machine halts during macro %ld\n",k); return 1; } printf("macro %ld: replay longer than %lld steps, replay switched off from here\n",k,MX); replay=0; } else tot+=rr; }
      s=o; }
    printf("no none in %ld macro steps (replayed up to machine step %lld%s). last: ",NM,tot,replay?"":", replay off"); pr(s); return 0; }

  if(!strcmp(v[1],"odd")){ /* odd J g0 g1 ... -- NMACRO MAXSTEPS: all-odd U_end with digits g0.. at overflow length J */
    int i=2; long J=atol(v[i++]); long g[256]; int ng=0; while(i<c && strcmp(v[i],"--")) g[ng++]=atol(v[i++]); i++; long NM=atol(v[i]); long long MX=atoll(v[i+1]);
    long SH=0; for(int l=0;l<ng;l++){ long n= g[l]%2? (5*g[l]+1)/2 : 5*g[l]/2; SH+=n+2; }
    long NBt=J+SH+8; unsigned char *Q=calloc(NBt+8,1); long sh=0; long Qp_nu=-1;
    for(int l=0;l<ng;l++){ long gg=g[l]; long n= gg%2? (5*gg+1)/2 : 5*gg/2;
      { long k=gg; while(Q[k]){Q[k]=0;k++;} Q[k]=1; } /* Q += 2^g */
      if(l==ng-1){ Qp_nu=0; while(!Q[Qp_nu]) Qp_nu++; }   /* nu2(Q_prev + 2^g_last) */
      if(l==ng-1){ /* prediction from the arithmetic (agent R): W = Q' >> (nu+1), read by the resolveA1 automaton on NOT W */
        static unsigned char Wb[1<<16]; long nW=0; for(long k=Qp_nu+1;k<NBt;k++) Wb[nW++]=Q[k]; while(nW>0&&!Wb[nW-1]) nW--;
        const char *pred;
        if(gg%4==1) pred="C (g_last = 1 mod 4: continues)";
        else if((Qp_nu+1)%2==1) pred="C1 (r0 odd: continues)";
        else { long i2=0; pred=0; for(int guard=0;guard<100000 && !pred;guard++){
            int b0= i2<nW? Wb[i2]:0, b1= i2+1<nW? Wb[i2+1]:0, b2= i2+2<nW? Wb[i2+2]:0, b3= i2+3<nW? Wb[i2+3]:0;
            if(!b0){ pred="HALT (A0 reads R2)"; break; }
            if(!b1){ i2+=2; continue; }
            if(!b2){ pred="C (reads 110 in W)"; break; }
            if(b3){ i2+=4; continue; }
            { long r=0; long q=i2+3; while(q<nW && !Wb[q]) { r++; q++; } if(q>=nW){ pred="HALT (A0 reads R2)"; break; } /* r zeros then a 1 */
              if(r%2==0){ i2=q+1; continue; } pred="C1 (odd run after 1110)"; break; } }
          if(!pred) pred="?"; }
        printf("prediction (arithmetic): %s; nu2(Q')=%ld, bits of W=%ld\n",pred,Qp_nu,nW); }
      memmove(Q+n+2,Q,NBt-n-2); memset(Q,0,n+2); { long k=n; while(!Q[k]){Q[k]=1;k++;} Q[k]=0; } sh+=n+2; }
    /* X+1 = 2^(J+sh) - Q */
    long T=J+sh; unsigned char *X1=calloc(T+8,1); int br=0; for(long k=0;k<T;k++){ int x=(0)-Q[k]-br; br=x<0; X1[k]=x&1; } /* 2^T - Q mod 2^T, Q<2^T */
    long bl=T; /* X = X1 - 1 has bitlen T (Q>0 small) */ long A=bl+1;
    BLs z=bnew(T+1); z.a[0]=0; for(long k=0;k<T;k++) z.a[k+1]=X1[k];
    printf("all-odd U_end digits"); for(int l=0;l<ng;l++) printf(" %ld",g[l]); printf(", J=%ld: sh=%ld, A=%ld, nu2(Q_prev+2^g_last)=%ld, g_last mod 4=%ld\n",J,sh,A,Qp_nu,g[ng-1]%4);
    Sys s=mk(C1,encZDataL(brep(A,0)),encRDataR(btrim(z))); pr(s);
    load(s); long long tot=0; int replay=MX>0;
    for(long k=0;k<NM;k++){ Sys o; if(!stepMacro(s,&o)){ printf("macro %ld: none. ",k); pr(s); if(replay){ long long q; for(q=0;q<64;q++){ int x=tp[hp]; if(H[hst][x]) break; tp[hp]=W[hst][x]; hp+=M[hst][x]; hst=X[hst][x]; } printf("  replay: machine %s at %lld steps from the C1 state\n", q<64?"HALTS":"does not halt in 64 steps", tot+q); } return 0; }
      if(verbose||k<3){ printf("%ld: ",k); pr(o); }
      if(replay){ long long rr=steprun(o,MX); if(rr<0){ if(rr==-2){ printf("MISMATCH: machine halts in macro %ld\n",k); return 1;} printf("replay off at macro %ld\n",k); replay=0; } else tot+=rr; }
      s=o; }
    printf("no none in %ld macro steps (replay %s, %lld machine steps)\n",NM,replay?"on":"off",tot); return 0; }
  return 0; }
