/* agAN_tokN.c (agent AN, 2026-12-19): explorer of the (N,VL)-abstraction of the B4 stack system (#6/#7,
 * rules of agAL_b4.c).  This refines agAN_tok.c (which is the case N=1, VL=3):
 *   R: digits d != 1 exact; a maximal run of 1s is kept EXACTLY if its length is < N, else as "length >= N".
 *   L: an entry is kept exactly if < VL (VL a multiple of 3, VL >= 3N), else as (>= VL, value mod 3).
 * Every abstract successor is generated (a run ">= N" popped is ">= N" again or exactly N-1).
 * A regular language over the unary tape can only see each long run up to its length class and a residue;
 * this tool measures how much exactness on SMALL values buys (residues are not modelled).
 * Word: L(bottom..top) MODE R(top..bottom); L letters: 'a'+v exact, 'U','V','W' = class with residue 0,1,2;
 * R letters: '0'+d digit, 'a'+j-1 exact run of length j (< N), '+' run >= N.
 * usage: agAN_tokN MACH N VL MAXL MAXR MAXSTATES      env START, PATHTO, STOPPATH, STOPHALT, NONP (max non-class L letters)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 200
static int MACH, N, VL, MAXL, MAXR; static long MAXS;
typedef struct { int l[W]; int nl; int r[W]; int nr; int m; } C; /* l: value code (0..VL-1 exact, VL+res class); r: >=0 digit, <0: run -j (j<N exact), -N = >=N */
#define HS (1<<27)
static char **tab; static char **qq; static long *par; static long qh=0,qt=0, curidx=-1, halts=0, dropped=0, nst=0; static long dh[64];
static void path(long i){ int d=0; while(i>=0 && d<2000000){ printf("   <- %s\n",qq[i]); i=par[i]; d++; } }
static unsigned long hs(const char*s){ unsigned long h=1469598103934665603ul; while(*s){ h^=(unsigned char)*s++; h*=1099511628211ul;} return h; }
static void enc(const C*c,char*b){ int p=0; for(int i=0;i<c->nl;i++){ int v=c->l[i]; b[p++]= v<VL ? 'a'+v : 'U'+(v-VL); }
  b[p++]='A'+c->m; for(int i=c->nr-1;i>=0;i--){ int x=c->r[i]; b[p++]= x>=0 ? '0'+x : (x==-N ? '+' : 'a'+(-x)-1); } b[p]=0; }
static void dec(const char*s,C*c){ int i=0; c->nl=0; while(!(s[i]>='A'&&s[i]<='E')){ char x=s[i++]; c->l[c->nl++]= (x>='U'&&x<='W') ? VL+(x-'U') : x-'a'; }
  c->m=s[i++]-'A'; int n=strlen(s+i); c->nr=n; for(int j=0;j<n;j++){ char x=s[i+j]; int v= x=='+' ? -N : (x>='a' ? -(x-'a'+1) : x-'0'); c->r[n-1-j]=v; } }
static int lmod(int v){ return v<VL ? v%3 : v-VL; }
static int lk_class(int v){ return v>=VL; }   /* k = v div 3 is >= VL/3 >= N */
static int lk(int v){ return v/3; }
static int lbump(int v){ if(v<VL-1) return v+1; if(v==VL-1) return VL+0; return VL+((v-VL+1)%3); }
static void norm(C*c){ int p=0; for(int i=0;i<c->nr;i++){ int x=c->r[i]; if(x<0 && p>0 && c->r[p-1]<0){ int s=(-c->r[p-1])+(-x); if(s>N) s=N; c->r[p-1]=-s; continue; } c->r[p++]=x; } c->nr=p; }
static int maxd(const C*c){ int m=0; for(int i=0;i<c->nr;i++) if(c->r[i]>m) m=c->r[i]; return m; }
static void add(C*c){
  norm(c); if(c->nl>MAXL || c->nr>MAXR){ dropped++; return; }
  { static int nonp=-2; if(nonp==-2) nonp=getenv("NONP")?atoi(getenv("NONP")):-1; if(nonp>=0){ int k=0; for(int i=0;i<c->nl;i++) if(c->l[i]<VL) k++; if(k>nonp){ dropped++; return; } } }
  for(int i=0;i<c->nr;i++) if(c->r[i]>70){ dropped++; return; }
  char b[2*W+2]; enc(c,b); unsigned long h=hs(b)&(HS-1);
  while(tab[h]){ if(!strcmp(tab[h],b)) return; h=(h+1)&(HS-1); }
  if(qt>=MAXS){ dropped++; return; }
  char *s=strdup(b); tab[h]=s; qq[qt]=s; par[qt]=curidx; int md=maxd(c); dh[md<63?md:63]++; qt++; nst++;
  { static const char *pt=0; static int init=0; if(!init){ pt=getenv("PATHTO"); init=1; } if(pt && !strcmp(pt,s)){ printf("PATH to %s\n",s); path(qt-1); if(getenv("STOPPATH")) exit(0); } } }
static void halt(const C*c,const char*why){ halts++; if(halts<=2){ char b[2*W]; enc(c,b); printf("HALT %s at %s\n",why,b); path(curidx); } }
/* pop one R entry; returns branches */
typedef struct { C c; int d; } Br;
static int popR(const C*c, Br*o){ if(c->nr==0) return 0; int t=c->r[c->nr-1];
  if(t>=0){ o[0].c=*c; o[0].c.nr--; o[0].d=t; return 1; }
  int j=-t;
  if(j<N){ o[0].c=*c; o[0].d=1; if(j==1) o[0].c.nr--; else o[0].c.r[c->nr-1]=-(j-1); return 1; }
  /* >= N */ int n=0; o[n].c=*c; o[n].d=1; n++;            /* length >= N+1: still >= N */
  o[n].c=*c; o[n].d=1; if(N==1) o[n].c.nr--; else o[n].c.r[c->nr-1]=-(N-1); n++; return n; }
static void pushd(C*c,int d){ if(d==1){ if(c->nr && c->r[c->nr-1]<0){ int j=-c->r[c->nr-1]+1; if(j>N) j=N; c->r[c->nr-1]=-j; } else c->r[c->nr++]=-1; } else c->r[c->nr++]=d; }
static void onesv(C*c,int v,int extra){ /* push 1^(k+extra), k = v div 3 */
  int k; if(lk_class(v)) k=N; else k=lk(v); k+=extra; if(k==0) return; if(k>N) k=N;
  if(c->nr && c->r[c->nr-1]<0){ int j=-c->r[c->nr-1]+k; if(j>N) j=N; c->r[c->nr-1]=-j; } else c->r[c->nr++]=-k; }
static int bumpR(const C*c, C*o){ if(c->nr==0){ o[0]=*c; o[0].r[o[0].nr++]=0; return 1; } Br b[2]; int n=popR(c,b); for(int i=0;i<n;i++){ o[i]=b[i].c; pushd(&o[i],b[i].d+1);} return n; }
static void bumpL(C*c){ if(c->nl==0) c->l[c->nl++]=0; else c->l[c->nl-1]=lbump(c->l[c->nl-1]); }
static void go(C c,int m){ c.m=m; add(&c); }
static void step(const C*c0){
  C c=*c0; Br b[2]; C o[2]; int n,n2;
  switch(c.m){
  case 0:
    if(c.nr==0){ bumpL(&c); go(c,1); return; }
    n=popR(&c,b);
    for(int i=0;i<n;i++){ C x=b[i].c; int d=b[i].d;
      if(d==0){ bumpL(&x); bumpL(&x); go(x,2); }
      else if(d==1){ if(x.nr==0){ bumpL(&x); bumpL(&x); go(x,4);} else { bumpL(&x); bumpL(&x); bumpL(&x); go(x,0);} }
      else if(d==2){ if(x.nr==0){ bumpL(&x); bumpL(&x); go(x,0);} else { n2=bumpR(&x,o); for(int j=0;j<n2;j++){ C y=o[j]; bumpL(&y); bumpL(&y); bumpL(&y); go(y,3);} } }
      else { pushd(&x,d-3); bumpL(&x); bumpL(&x); bumpL(&x); go(x,1); } }
    return;
  case 1:
    if(c.nr==0){ if(c.nl==0) go(c,2); else { pushd(&c,0); go(c,3);} return; }
    n=popR(&c,b);
    for(int i=0;i<n;i++){ C x=b[i].c; int d=b[i].d;
      if(d==0){ if(x.nl==0) go(x,3); else { x.l[x.nl++]=0; go(x,0);} }
      else if(d==1 && x.nr==0){ if(x.nl==0) go(x,0); else { x.l[x.nl++]=0; go(x,1);} }
      else if(d==1){ n2=bumpR(&x,o); for(int j=0;j<n2;j++){ C y=o[j]; y.l[y.nl++]=0; go(y,3);} }
      else { pushd(&x,d-2); x.l[x.nl++]=0; go(x,1); } }
    return;
  case 2:
    if(c.nl==0){ n=bumpR(&c,o); for(int j=0;j<n;j++) go(o[j],3); return; }
    { int a=c.l[--c.nl];
      if(lmod(a)==1){ c.l[c.nl++]=a; halt(&c,"C1"); return; }
      if(lmod(a)==0){ bumpL(&c); n=bumpR(&c,o); for(int j=0;j<n;j++){ onesv(&o[j],a,0); go(o[j],1);} }
      else { n=bumpR(&c,o); for(int j=0;j<n;j++){ onesv(&o[j],a,1); go(o[j],3);} } }
    return;
  case 3:
    if(c.nr==0 && c.nl==0){ go(c,4); return; }
    if(c.nr==0){ int a=c.l[--c.nl];
      if(MACH==6){ if(a==0){ go(c,1); return; }
        if(a<VL){ c.l[c.nl++]=a-1; go(c,2); return; }
        { int r=a-VL; if(r==0){ C y=c; y.l[y.nl++]=VL-1; go(y,2); } c.l[c.nl++]=VL+((r+2)%3); go(c,2); } return; }
      if(lmod(a)==2){ c.l[c.nl++]=a; halt(&c,"D7"); return; }
      pushd(&c,0); if(lmod(a)==0){ onesv(&c,a,0); go(c,3);} else { bumpL(&c); onesv(&c,a,0); go(c,1);} return; }
    if(c.nl==0){ c.l[c.nl++]=0; go(c,0); return; }
    { int a=c.l[--c.nl];
      if(lmod(a)==2){ c.l[c.nl++]=a; halt(&c,"D2"); return; }
      pushd(&c,0); if(lmod(a)==0){ onesv(&c,a,0); go(c,3);} else { bumpL(&c); onesv(&c,a,0); go(c,1);} }
    return;
  case 4:
    if(c.nr==0){ bumpL(&c); go(c,0); return; }
    if(c.nl==0){ n=bumpR(&c,o); for(int j=0;j<n;j++) go(o[j],3); return; }
    { int a=c.l[--c.nl];
      if(lmod(a)==1){ c.l[c.nl++]=a; halt(&c,"E1"); return; }
      if(lmod(a)==0){ bumpL(&c); n=bumpR(&c,o); for(int j=0;j<n;j++){ onesv(&o[j],a,0); go(o[j],1);} }
      else { n=bumpR(&c,o); for(int j=0;j<n;j++){ onesv(&o[j],a,1); go(o[j],3);} } }
    return; }
}
int main(int argc,char**argv){
  if(argc<7){ fprintf(stderr,"usage: agAN_tokN MACH N VL MAXL MAXR MAXSTATES\n"); return 2; }
  MACH=atoi(argv[1]); N=atoi(argv[2]); VL=atoi(argv[3]); MAXL=atoi(argv[4]); MAXR=atoi(argv[5]); MAXS=atol(argv[6]);
  if(VL%3 || VL<3*N || VL>20 || N>20){ fprintf(stderr,"need VL multiple of 3, 3N <= VL <= 20\n"); return 2; }
  tab=calloc(HS,sizeof(char*)); qq=malloc(sizeof(char*)*MAXS); par=malloc(sizeof(long)*MAXS);
  C c; memset(&c,0,sizeof c);
  if(getenv("START")) dec(getenv("START"),&c); else { c.l[0]=0; c.nl=1; c.m=(MACH==6)?1:0; }
  add(&c);
  while(qh<qt){ curidx=qh; C x; dec(qq[qh++],&x); step(&x); if(getenv("STOPHALT") && halts) break; }
  printf("MACH %d N %d VL %d MAXL %d MAXR %d: states %ld dropped %ld halts %ld %s\nmax-digit histogram:",MACH,N,VL,MAXL,MAXR,nst,dropped,halts, qt>=MAXS?"(STATE LIMIT HIT: incomplete)":"(complete within bounds)");
  for(int k=0;k<64;k++) if(dh[k]) printf(" %d:%ld",k,dh[k]); printf("\n");
  if(getenv("DUMP")){ FILE*f=fopen(getenv("DUMP"),"w"); for(long i=0;i<qt;i++) fprintf(f,"%s\n",qq[i]); fclose(f); }
  return 0; }
