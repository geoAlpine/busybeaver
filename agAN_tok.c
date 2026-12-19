/* agAN_tok.c (agent AN, 2026-12-19): exact explorer of the TOKEN abstraction of the B4 stack system (#6/#7,
 * rules of agAL_b4.c).  A configuration is a word  L(bottom..top) MODE R(top..bottom)  with
 *   L letters  z o t P O T   (0, 1, 2, >=3 =0, >=4 =1, >=5 =2 mod 3; exact bump and pop classes),
 *   R letters  digits '0'+d (d != 1 written as a digit; a single 1 is '1') and '+' = 1^j for some j>=1.
 * Adjacent run letters ('1','+') are merged to '+' (an over-approximation: 1^(>=2) is put into 1^+).
 * Every abstract successor is generated (a '+' can be exactly one 1 or more).  This is the abstraction in
 * which run lengths are only known to be 0 or positive; a regular invariant built from 1^+ must contain all of
 * its reachable words (up to this merge).
 * usage: agAN_tok MACH MAXL MAXR MAXSTATES [PRIO]     PRIO=1: explore larger max digit first
 *   env START="zB" etc.  Prints halts (with the path), the digit histogram, and counts.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 160
static int MACH, MAXL, MAXR; static long MAXS; static int PRIO;
static const char *LC="zotPOT";
static int cls(char c){ return (int)(strchr(LC,c)-LC); }
static char bumpc(char c){ return c=='z'?'o':c=='o'?'t':c=='t'?'P':c=='P'?'O':c=='O'?'T':'P'; }
static int mod3(char c){ return (c=='z'||c=='P')?0:(c=='o'||c=='O')?1:2; }
static int kpos(char c){ return c=='P'||c=='O'||c=='T'; }
typedef struct { char l[W]; int nl; char r[W]; int nr; int m; } C;   /* l[nl-1]=top ; r[nr-1]=top */
/* hash set */
#define HS (1<<26)
static char **tab; static long nst=0; static char **qq; static long *par; static long qh=0,qt=0;
static long *bk[40]; static long bn[40], bc[40];
static void path(long i);
static unsigned long hs(const char*s){ unsigned long h=1469598103934665603ul; while(*s){ h^=(unsigned char)*s++; h*=1099511628211ul;} return h; }
static long curidx=-1, halts=0, dropped=0; static long dh[64];
static void enc(const C*c,char*b){ int p=0; for(int i=0;i<c->nl;i++) b[p++]=c->l[i]; b[p++]='A'+c->m; for(int i=c->nr-1;i>=0;i--) b[p++]=c->r[i]; b[p]=0; }
static int maxd(const char*s){ int m=0; const char*x=strpbrk(s,"ABCDE")+1; for(;*x;x++) if(*x!='+'){ int d=*x-'0'; if(d>m) m=d; } return m; }
static void norm(C*c){ /* merge adjacent run letters */
  int p=0; for(int i=0;i<c->nr;i++){ char x=c->r[i]; if((x=='+'||x=='1') && p>0 && (c->r[p-1]=='+'||c->r[p-1]=='1')){ c->r[p-1]='+'; continue; } c->r[p++]=x; } c->nr=p; }
static void add(C*c){
  norm(c); if(c->nl>MAXL || c->nr>MAXR){ dropped++; return; }
  { static int nonp=-2; if(nonp==-2){ nonp=getenv("NONP")?atoi(getenv("NONP")):-1; } if(nonp>=0){ int k=0; for(int i=0;i<c->nl;i++) if(c->l[i]!='P') k++; if(k>nonp){ dropped++; return; } } }
  for(int i=0;i<c->nr;i++) if(c->r[i]!='+' && c->r[i]-'0'>60){ dropped++; return; }
  char b[2*W+2]; enc(c,b); unsigned long h=hs(b)&(HS-1);
  while(tab[h]){ if(!strcmp(tab[h],b)) return; h=(h+1)&(HS-1); }
  if(qt>=MAXS){ dropped++; return; }
  char *s=strdup(b); tab[h]=s; qq[qt]=s; par[qt]=curidx; int md=maxd(s); dh[md]++;
  if(PRIO){ int k=md<39?md:39; if(bn[k]==bc[k]){ bc[k]=bc[k]?2*bc[k]:1024; bk[k]=realloc(bk[k],bc[k]*sizeof(long)); } bk[k][bn[k]++]=qt; }
  qt++; nst++;
  { static const char *pt=0; static int init=0; if(!init){ pt=getenv("PATHTO"); init=1; } if(pt && !strcmp(pt,s)){ printf("PATH to %s\n",s); path(qt-1); if(getenv("STOPPATH")) exit(0); } } }
static void dec(const char*s,C*c){ const char*m=strpbrk(s,"ABCDE"); c->nl=(int)(m-s); memcpy(c->l,s,c->nl); c->m=*m-'A'; int n=strlen(m+1); c->nr=n; for(int i=0;i<n;i++) c->r[n-1-i]=m[1+i]; }
static void path(long i){ int d=0; while(i>=0 && d<1000000){ printf("   <- %s\n",qq[i]); i=par[i]; d++; } }
static void halt(const C*c,const char*why){ halts++; if(halts<=3){ char b[2*W]; enc(c,b); printf("HALT %s at %s\n",why,b); path(curidx); } }
/* R primitives producing branch lists */
typedef struct { C c; int d; } Br;   /* configuration after popping digit d from R */
static int popR(const C*c, Br*out){ /* returns number of branches; d=-1 means R empty (not produced) */
  if(c->nr==0) return 0; char t=c->r[c->nr-1]; int n=0;
  if(t=='+'){ out[n].c=*c; out[n].d=1; n++; out[n].c=*c; out[n].c.nr--; out[n].d=1; n++; return n; } /* keep '+' (>=2) or remove (exactly 1) */
  out[0].c=*c; out[0].c.nr--; out[0].d=(t=='1')?1:t-'0'; return 1; }
static void pushd(C*c,int d){ c->r[c->nr++]=(d==1)?'1':'0'+d; }
static void ones(C*c,int kp,int extra){ for(int e=0;e<extra;e++) c->r[c->nr++]='1'; if(kp) c->r[c->nr++]='+'; }
static int bumpR(const C*c, C*out){ if(c->nr==0){ out[0]=*c; pushd(&out[0],0); return 1; } Br b[2]; int n=popR(c,b); for(int i=0;i<n;i++){ out[i]=b[i].c; pushd(&out[i],b[i].d+1);} return n; }
static void bumpL(C*c){ if(c->nl==0) c->l[c->nl++]='z'; else c->l[c->nl-1]=bumpc(c->l[c->nl-1]); }
static void go(C c,int m){ c.m=m; add(&c); }
static void step(const C*c0){
  C c=*c0; Br b[2], b2[2]; C o[2]; int n,n2;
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
      if(d==0){ if(x.nl==0) go(x,3); else { x.l[x.nl++]='z'; go(x,0);} }
      else if(d==1 && x.nr==0){ if(x.nl==0) go(x,0); else { x.l[x.nl++]='z'; go(x,1);} }
      else if(d==1){ n2=bumpR(&x,o); for(int j=0;j<n2;j++){ C y=o[j]; y.l[y.nl++]='z'; go(y,3);} }
      else { pushd(&x,d-2); x.l[x.nl++]='z'; go(x,1); } }
    return;
  case 2:
    if(c.nl==0){ n=bumpR(&c,o); for(int j=0;j<n;j++) go(o[j],3); return; }
    { char a=c.l[--c.nl];
      if(mod3(a)==1){ c.l[c.nl++]=a; halt(&c,"C1"); return; }
      if(mod3(a)==0){ bumpL(&c); n=bumpR(&c,o); for(int j=0;j<n;j++){ ones(&o[j],kpos(a),0); go(o[j],1);} }
      else { n=bumpR(&c,o); for(int j=0;j<n;j++){ ones(&o[j],kpos(a),1); go(o[j],3);} } }
    return;
  case 3:
    if(c.nr==0 && c.nl==0){ go(c,4); return; }
    if(c.nr==0){ char a=c.l[--c.nl];
      if(MACH==6){ if(a=='z') go(c,1); else { const char *pre="?zo"; if(a=='o'||a=='t'){ c.l[c.nl++]=pre[cls(a)]; go(c,2);} else if(a=='P'){ C y=c; y.l[y.nl++]='t'; go(y,2); c.l[c.nl++]='T'; go(c,2);} else if(a=='O'){ c.l[c.nl++]='P'; go(c,2);} else { c.l[c.nl++]='O'; go(c,2);} } }
      else { if(mod3(a)==2){ c.l[c.nl++]=a; halt(&c,"D7"); return; } pushd(&c,0); if(mod3(a)==0){ ones(&c,kpos(a),0); go(c,3);} else { bumpL(&c); ones(&c,kpos(a),0); go(c,1);} }
      return; }
    if(c.nl==0){ c.l[c.nl++]='z'; go(c,0); return; }
    { char a=c.l[--c.nl];
      if(mod3(a)==2){ c.l[c.nl++]=a; halt(&c,"D2"); return; }
      pushd(&c,0); if(mod3(a)==0){ ones(&c,kpos(a),0); go(c,3);} else { bumpL(&c); ones(&c,kpos(a),0); go(c,1);} }
    return;
  case 4:
    if(c.nr==0){ bumpL(&c); go(c,0); return; }
    if(c.nl==0){ n=bumpR(&c,o); for(int j=0;j<n;j++) go(o[j],3); return; }
    { char a=c.l[--c.nl];
      if(mod3(a)==1){ c.l[c.nl++]=a; halt(&c,"E1"); return; }
      if(mod3(a)==0){ bumpL(&c); n=bumpR(&c,o); for(int j=0;j<n;j++){ ones(&o[j],kpos(a),0); go(o[j],1);} }
      else { n=bumpR(&c,o); for(int j=0;j<n;j++){ ones(&o[j],kpos(a),1); go(o[j],3);} } }
    return; }
}
int main(int argc,char**argv){
  if(argc<5){ fprintf(stderr,"usage\n"); return 2; }
  MACH=atoi(argv[1]); MAXL=atoi(argv[2]); MAXR=atoi(argv[3]); MAXS=atol(argv[4]); PRIO=argc>5?atoi(argv[5]):0;
  tab=calloc(HS,sizeof(char*)); qq=malloc(sizeof(char*)*MAXS); par=malloc(sizeof(long)*MAXS);
  C c; memset(&c,0,sizeof c);
  if(getenv("START")){ dec(getenv("START"),&c); } else { c.l[0]='z'; c.nl=1; c.m=(MACH==6)?1:0; }
  add(&c);
  while(1){ long i=-1;
    if(PRIO){ for(int k=39;k>=0;k--) if(bn[k]){ i=bk[k][--bn[k]]; break; } } else if(qh<qt) i=qh++;
    if(i<0) break; curidx=i; C x; dec(qq[i],&x); step(&x);
    if(getenv("STOPHALT") && halts) break; }
  printf("MACH %d MAXL %d MAXR %d: states %ld dropped %ld halts %ld\nmax-digit histogram:",MACH,MAXL,MAXR,nst,dropped,halts);
  for(int k=0;k<64;k++) if(dh[k]) printf(" %d:%ld",k,dh[k]); printf("\n");
  if(getenv("DUMP")){ FILE*f=fopen(getenv("DUMP"),"w"); for(long i=0;i<qt;i++) fprintf(f,"%s\n",qq[i]); fclose(f); }
  return 0; }
