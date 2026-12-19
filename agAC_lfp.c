/* agAC_lfp.c (agent AC, 2026-12-19): least-fixpoint pattern abstraction of the T1 system (both stacks as windows + factor sets,
 * R digits tagged with their parity from the bottom).  Result so far: HALTREACH at P=F=3 (AGAC_2026-12-19.md section 4). */
/* lfp3 P F WL WR V DM : least fixpoint of a two-stack pattern abstraction of the T1 system.
   State (mode, l, R): l = left digits (top first), R = right digits (top first, values capped at V meaning ">= V").
   Abstract set = { (m,l,R) : (m, top-P of l, top-P of R) in SP,  every depth>=1 F-factor of l in SL,  of R in SR }.
   Windows of WL / WR top digits (open = continues with a word consistent with the factor set).
   No R-invariant is assumed: everything about R comes from the fixpoint.  Start: env SEED (1|5), START macro steps. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); } s->v[s->n++]=x; }
static St Ls,Rs; static int Ms;
#define TOP(s,k) ((s).v[(s).n-1-(k)])
static void push0L(void){ if(Ls.n) TOP(Ls,0)++; }
static void incR(void){ if(Rs.n) TOP(Rs,0)++; else push(&Rs,0); }
static int stepm(void){
  if(Ms==0){
    if(Rs.n==0){ push(&Rs,0); Ms=1; return 0; }
    ll d=TOP(Rs,0);
    if(d==0){ if(Rs.n==1){ TOP(Rs,0)=1; Ms=1; return 0; }
      Rs.n--; ll c=TOP(Rs,0); Rs.n--; for(ll k=0;k<c;k++) push(&Ls,1); push0L(); push0L(); Ms=0; return 0; }
    TOP(Rs,0)=d-1; push0L(); push(&Ls,0); Ms=0; return 0;
  }
  if(Ls.n==0){ push(&Ls,1); Ms=0; return 0; }
  ll a=TOP(Ls,0);
  if(a==0){
    if(Ls.n==1){ Ls.n--; incR(); return 0; }
    ll b=TOP(Ls,1);
    if(b==0){ if(Ls.n==2){ Ls.n-=2; incR(); push(&Rs,0); return 0; }
      ll z=TOP(Ls,2); if(z==0) return 1;
      Ls.n-=2; TOP(Ls,0)=z-1; incR(); push(&Rs,0); return 0; }
    Ls.n-=1; TOP(Ls,0)=b-1; incR(); return 0;
  }
  if(a==1){
    if(Ls.n==1){ Ls.n--; push(&Rs,1); return 0; }
    ll b=TOP(Ls,1);
    if(b==0){ Ls.n-=2; push0L(); push(&Ls,0);
      if(Rs.n==0){ push(&Rs,1); return 0; }
      ll c=TOP(Rs,0); Rs.n--; for(ll k=0;k<c;k++) push(&Ls,1); push0L(); push0L(); Ms=0; return 0; }
    Ls.n-=1; TOP(Ls,0)=b-1; push(&Rs,1); return 0;
  }
  TOP(Ls,0)=a-2; push(&Ls,1); Ms=0; return 0;
}
/* ---------------- abstraction ---------------- */
static int P,F,WL,WR,V,DM; static int AL, AR;   /* alphabet sizes incl. END: AL = 11 (0..9,END=10), AR = V+2 (0..V, END=V+1) */
static int tracing=0; static char *SP, *SL, *SR; static int changed, halt; static ll nadd;
static int capL(int d){ return d>9?9:d; }
static int capR(int d){ int v=d>>1, p=d&1; return (v>V?V:v)*2+p; }
static int codeL(const int*w,int n,int from,int len){ int c=0; for(int j=0;j<len;j++){ int i=from+j; c=c*AL+(i<n?capL(w[i]):AL-1);} return c; }
static int codeR(const int*w,int n,int from,int len){ int c=0; for(int j=0;j<len;j++){ int i=from+j; c=c*AR+(i<n?capR(w[i]):AR-1);} return c; }
static int pwL, pwR;
static size_t spidx(int m,int cl,int cr){ return ((size_t)m*pwL+cl)*pwR+cr; }
typedef struct { int w[256]; int n; int open; } Win;
static const char *crule; static const Win *cl0,*cr0; static int cm0;
static void showw(const Win*a,int isR){ printf("["); for(int i=0;i<a->n&&i<24;i++) printf("%d%s",a->w[i],i<a->n-1?",":""); printf("%s%s]",a->n>24?"...":"",a->open?",..":""); (void)isR; }
static int nlf=0;
static void trace(const char*what,int m,const Win*l,const Win*r){
  if(getenv("LFONLY")){ if(strcmp(what,"Lfactor")) return; if(!tracing || nlf++>=atoi(getenv("LFONLY"))) return; }
  else if(!(tracing && getenv("TRACE") && nadd<=atoi(getenv("TRACE")))) return;
  if(1){ printf("new %s by %s: %s ",what,crule,cm0?"DL":"CR"); showw(cl0,0); printf(" | "); showw(cr0,1); printf("  ->  %s ",m?"DL":"CR"); showw(l,0); printf(" | "); showw(r,1); printf("\n"); } }
static void addst(int m,const Win*l,const Win*r){
  if((l->open && l->n<P) || (r->open && r->n<P)){ fprintf(stderr,"window too short (%s)\n",crule); exit(3); }
  size_t k=spidx(m,codeL(l->w,l->n,0,P),codeR(r->w,r->n,0,P)); if(!SP[k]){ SP[k]=1; changed=1; nadd++; trace("top",m,l,r); }
  for(int q=1;q<l->n;q++){ if(l->open && q+F>l->n) break; int c=codeL(l->w,l->n,q,F); if(!SL[c]){ SL[c]=1; changed=1; nadd++; trace("Lfactor",m,l,r);} }
  for(int q=1;q<r->n;q++){ if(r->open && q+F>r->n) break; int c=codeR(r->w,r->n,q,F); if(!SR[c]){ SR[c]=1; changed=1; nadd++; trace("Rfactor",m,l,r);} }
}
/* helpers on windows */
static void wpop(Win*a,int k){ memmove(a->w,a->w+k,sizeof(int)*(a->n-k)); a->n-=k; }
static void wpush(Win*a,int d){ memmove(a->w+1,a->w,sizeof(int)*a->n); a->w[0]=d; a->n++; }
static void upL(Win*a){ if(a->n) a->w[0]++; }          /* the left top can only be unknown if open and n==0: never (WL>=...) */
static void Rplus(Win*a){ if(a->n){ if((a->w[0]>>1)<V) a->w[0]+=2; } else wpush(a,0); }
static void Rpush(Win*a,int v){ int p= a->n? 1-(a->w[0]&1) : 0; if(a->open && a->n==0){ fprintf(stderr,"Rpush on unknown\n"); exit(4);} wpush(a,v*2+p); }
/* c values for a capped digit */
static int cvals(int c,int*out){ c>>=1; if(c<V){ out[0]=c; return 1; } int n=0; for(int x=V;x<=V+F+1;x++) out[n++]=x; return n; }
static void push1s_upup(Win*l,int c){ for(int k=0;k<c;k++) wpush(l,1); upL(l); upL(l); }
static void succ(int m,const Win*l,const Win*r){
  Win L2,R2; int cs[64],nc; cl0=l; cr0=r; cm0=m;
  if(m==0){
    if(r->n==0 && !r->open){ crule="C1"; L2=*l; R2=*r; Rpush(&R2,0); addst(1,&L2,&R2); return; }
    int d=r->w[0]>>1; int dp=r->w[0]&1;
    if(d==0){
      if(r->n==1 && !r->open){ crule="C2"; L2=*l; R2=*r; R2.w[0]=2+dp; addst(1,&L2,&R2); return; }
      crule="C3"; nc=cvals(r->w[1],cs);
      for(int i=0;i<nc;i++){ L2=*l; R2=*r; wpop(&R2,2); push1s_upup(&L2,cs[i]); addst(0,&L2,&R2); }
      return; }
    crule="C4"; int ds[2]={d-1,d}; int nd= d<V?1:2;
    for(int i=0;i<nd;i++){ L2=*l; R2=*r; R2.w[0]=ds[i]*2+dp; upL(&L2); wpush(&L2,0); addst(0,&L2,&R2); }
    return;
  }
  if(l->n==0 && !l->open){ crule="D0"; L2=*l; R2=*r; wpush(&L2,1); addst(0,&L2,&R2); return; }
  int a=l->w[0];
  if(a>=2){ crule="D1"; L2=*l; R2=*r; L2.w[0]=a-2; wpush(&L2,1); addst(0,&L2,&R2); return; }
  if(a==0){
    if(l->n==1 && !l->open){ crule="D2a"; L2=*l; R2=*r; wpop(&L2,1); Rplus(&R2); addst(1,&L2,&R2); return; }
    int b=l->w[1];
    if(b==0){
      if(l->n==2 && !l->open){ crule="D2b"; L2=*l; R2=*r; wpop(&L2,2); Rplus(&R2); Rpush(&R2,0); addst(1,&L2,&R2); return; }
      int z=l->w[2]; if(z==0){ if(halt++<5){ printf("HALT pattern: DL "); showw(l,0); printf(" | "); showw(r,1); printf("\n"); } return; }
      crule="D2c"; L2=*l; R2=*r; wpop(&L2,2); L2.w[0]=z-1; Rplus(&R2); Rpush(&R2,0); addst(1,&L2,&R2); return; }
    crule="D2d"; L2=*l; R2=*r; wpop(&L2,1); L2.w[0]=b-1; Rplus(&R2); addst(1,&L2,&R2); return;
  }
  /* a==1 */
  if(l->n==1 && !l->open){ crule="D3a"; L2=*l; R2=*r; wpop(&L2,1); Rpush(&R2,1); addst(1,&L2,&R2); return; }
  int b=l->w[1];
  if(b==0){
    if(r->n==0 && !r->open){ crule="D4e"; L2=*l; R2=*r; wpop(&L2,2); upL(&L2); wpush(&L2,0); Rpush(&R2,1); addst(1,&L2,&R2); return; }
    crule="D4"; nc=cvals(r->w[0],cs);
    for(int i=0;i<nc;i++){ L2=*l; R2=*r; wpop(&L2,2); upL(&L2); wpush(&L2,0); wpop(&R2,1); push1s_upup(&L2,cs[i]); addst(0,&L2,&R2); }
    return; }
  crule="D3b"; L2=*l; R2=*r; wpop(&L2,1); L2.w[0]=b-1; Rpush(&R2,1); addst(1,&L2,&R2);
}
/* extendability of an open window's tail through the factor graph */
static char *extL,*extR; static int pL1,pR1;
static void compute_ext(char*ext,char*S,int A,int pw1){
  memset(ext,0,pw1);
  for(int ch=1;ch;){ ch=0;
    for(int x=0;x<pw1;x++){ if(ext[x]) continue;
      if(x%A==A-1){ ext[x]=1; ch=1; continue; }
      for(int d=0;d<A;d++){ int f=x*A+d; if(S[f] && ext[f%pw1]){ ext[x]=1; ch=1; break; } } } }
}
/* enumerate windows for one side into a list */
static Win *lw,*rw; static int nlw,nrw,caplw,caprw;
static void addwin(Win**arr,int*n,int*cap,const int*w,int len,int open){ if(*n==*cap){ *cap=*cap?*cap*2:1024; *arr=realloc(*arr,sizeof(Win)*(*cap)); } Win*x=&(*arr)[(*n)++]; memcpy(x->w,w,sizeof(int)*len); x->n=len; x->open=open; }
static int Wb[64];
static void dfsw(int side,int n){
  int A= side?AR:AL; char*S= side?SR:SL; char*ext= side?extR:extL; int W= side?WR:WL; int dmax= side?2*V+1:DM; int pw1= side?pR1:pL1;
  int (*code)(const int*,int,int,int) = side?codeR:codeL;
  /* closed at n */
  { int ok=1; for(int q=1;q<n&&ok;q++) if(!S[code(Wb,n,q,F)]) ok=0; if(ok){ if(side) addwin(&rw,&nrw,&caprw,Wb,n,0); else addwin(&lw,&nlw,&caplw,Wb,n,0); } }
  if(n==W){ for(int q=1;q+F<=n;q++) if(!S[code(Wb,n,q,F)]) return;
    int c=0; for(int j=n-(F-1);j<n;j++) c=c*A+Wb[j];
    if(F>1 && !ext[c]) return;
    if(side) addwin(&rw,&nrw,&caprw,Wb,n,1); else addwin(&lw,&nlw,&caplw,Wb,n,1); return; }
  for(int d=0;d<=dmax;d++){ Wb[n]=d; int q=n+1-F; if(q>=1 && !S[code(Wb,n+1,q,F)]) continue; dfsw(side,n+1); }
  (void)pw1;
}
static void pr(void){
  printf("SL"); { int w=1; for(int j=0;j<F;j++) w*=AL; for(int x=0;x<w;x++) if(SL[x]){ printf(" "); int y=x; char s[32]; for(int t=F-1;t>=0;t--){ int d=y%AL; y/=AL; s[t]= d==AL-1?'$':'0'+d; } s[F]=0; printf("%s",s);} printf("\n"); }
  printf("SR"); { int w=1; for(int j=0;j<F;j++) w*=AR; for(int x=0;x<w;x++) if(SR[x]){ printf(" "); int y=x; int s[32]; for(int t=F-1;t>=0;t--){ s[t]=y%AR; y/=AR; } for(int t=0;t<F;t++){ if(s[t]==AR-1) printf("$"); else if(s[t]==V) printf("V"); else printf("%c","0123456789abcdefghijklmnop"[s[t]]); if(t<F-1) printf(".");} } printf("\n"); }
  for(int m=0;m<2;m++){ printf("SP%d",m); for(int cl=0;cl<pwL;cl++) for(int cr=0;cr<pwR;cr++) if(SP[spidx(m,cl,cr)]){ printf(" "); int y=cl; char s[32]; for(int t=P-1;t>=0;t--){ int d=y%AL; y/=AL; s[t]= d==AL-1?'$':'0'+d;} s[P]=0; printf("%s|",s); y=cr; int u[32]; for(int t=P-1;t>=0;t--){ u[t]=y%AR; y/=AR;} for(int t=0;t<P;t++){ if(u[t]==AR-1) printf("$"); else if(u[t]==V) printf("V"); else printf("%c","0123456789abcdefghijklmnop"[u[t]]); if(t<P-1) printf(".");} } printf("\n"); }
}
int main(int argc,char**argv){ P=atoi(argv[1]); F=atoi(argv[2]); WL=atoi(argv[3]); WR=atoi(argv[4]); V=atoi(argv[5]); DM=atoi(argv[6]);
  if(WL<P+3 || WR<P+2 || WL<F+3 || WR<F+2){ fprintf(stderr,"need WL>=max(P,F)+3, WR>=max(P,F)+2\n"); return 2; }
  AL=11; AR=2*(V+1)+1; pwL=1; pwR=1; for(int j=0;j<P;j++){ pwL*=AL; pwR*=AR; }
  int fL=1,fR=1; for(int j=0;j<F;j++){ fL*=AL; fR*=AR; } pL1=fL/AL; pR1=fR/AR;
  SP=calloc((size_t)2*pwL*pwR,1); SL=calloc(fL,1); SR=calloc(fR,1); extL=calloc(pL1+1,1); extR=calloc(pR1+1,1);
  { int seed=getenv("SEED")?atoi(getenv("SEED")):1; ll S=getenv("START")?atoll(getenv("START")):0;
    Ms=0; if(seed==5) push(&Ls,1); else { push(&Ls,0); push(&Ls,0); }
    for(ll i=0;i<S;i++) if(stepm()){ printf("halt\n"); return 1; }
    static Win l,r; l.n=(int)Ls.n; r.n=(int)Rs.n; if(l.n>250||r.n>250){ fprintf(stderr,"start too long\n"); return 2; }
    for(int i=0;i<l.n;i++) l.w[i]=(int)TOP(Ls,i); for(int i=0;i<r.n;i++){ ll v=TOP(Rs,i); r.w[i]=(int)((v>V?V:v)*2+((Rs.n-1-i)&1)); } l.open=r.open=0;
    crule="start"; cl0=&l; cr0=&r; addst(Ms,&l,&r);
    ll NS=getenv("SEEDN")?atoll(getenv("SEEDN")):0;   /* also seed with all patterns of the next NS exact configurations */
    for(ll i=0;i<NS;i++){
      if(stepm()){ printf("halt in seeding\n"); return 1; }
      int full=((i&4095)==0);
      static Win a,b; int na= full? (int)Ls.n : (int)(Ls.n<WL?Ls.n:WL); int nb= full? (int)Rs.n : (int)(Rs.n<WR?Rs.n:WR);
      if(full && (na>250||nb>250)){ /* scan factors directly */
        for(ll q=1;q<Ls.n;q++){ int c=0; for(int j=0;j<F;j++){ ll t=q+j; c=c*AL+(t<Ls.n?capL((int)TOP(Ls,t)):AL-1);} SL[c]=1; }
        for(ll q=1;q<Rs.n;q++){ int c=0; for(int j=0;j<F;j++){ ll t=q+j; c=c*AR+(t<Rs.n?(int)((TOP(Rs,t)>V?V:TOP(Rs,t))*2+((Rs.n-1-t)&1)):AR-1);} SR[c]=1; }
        na=(int)(Ls.n<WL?Ls.n:WL); nb=(int)(Rs.n<WR?Rs.n:WR); }
      a.n=na; b.n=nb; for(int k=0;k<na;k++) a.w[k]=(int)TOP(Ls,k); for(int k=0;k<nb;k++){ ll v=TOP(Rs,k); b.w[k]=(int)((v>V?V:v)*2+((Rs.n-1-k)&1)); } a.open= Ls.n>na; b.open= Rs.n>nb;
      addst(Ms,&a,&b); }
    nadd=0; tracing=1; fprintf(stderr,"seeded with %lld exact configurations\n",NS);
    fprintf(stderr,"start: mode %d |l|=%d |R|=%d\n",Ms,l.n,r.n); }
  int it=0; ll pairs=0;
  do { changed=0; it++; compute_ext(extL,SL,AL,pL1); compute_ext(extR,SR,AR,pR1);
    nlw=nrw=0; dfsw(0,0); dfsw(1,0); pairs=0;
    { /* group windows by prefix code */
      int *hl=calloc(pwL+1,sizeof(int)), *hr=calloc(pwR+1,sizeof(int)); int *ol=malloc(sizeof(int)*(nlw+1)), *orr=malloc(sizeof(int)*(nrw+1));
      for(int i=0;i<nlw;i++) hl[codeL(lw[i].w,lw[i].n,0,P)+1]++; for(int i=0;i<pwL;i++) hl[i+1]+=hl[i];
      for(int j=0;j<nrw;j++) hr[codeR(rw[j].w,rw[j].n,0,P)+1]++; for(int j=0;j<pwR;j++) hr[j+1]+=hr[j];
      { int *f=calloc(pwL,sizeof(int)); for(int i=0;i<nlw;i++){ int c=codeL(lw[i].w,lw[i].n,0,P); ol[hl[c]+f[c]++]=i; } free(f); }
      { int *f=calloc(pwR,sizeof(int)); for(int j=0;j<nrw;j++){ int c=codeR(rw[j].w,rw[j].n,0,P); orr[hr[c]+f[c]++]=j; } free(f); }
      for(int m=0;m<2;m++) for(int cl=0;cl<pwL;cl++) for(int cr=0;cr<pwR;cr++){ if(!SP[spidx(m,cl,cr)]) continue;
        for(int a=hl[cl];a<hl[cl+1];a++) for(int b=hr[cr];b<hr[cr+1];b++){ pairs++; succ(m,&lw[ol[a]],&rw[orr[b]]); } }
      free(hl); free(hr); free(ol); free(orr); }
    fprintf(stderr,"iteration %d: l-windows %d R-windows %d pairs %lld changed %d halt %d\n",it,nlw,nrw,pairs,changed,halt);
  } while(changed && !halt && it<300);
  pr();
  printf("%s after %d iterations\n", halt?"HALTREACH":"CLOSED", it);
}
