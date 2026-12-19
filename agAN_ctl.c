/* agAN_ctl.c (agent AN, 2026-12-19): closed regular language search for the B4 stack system of #6/#7
 * (the system of agAL_b4.c, tied to the real machines by agAL_m6.rule / agAL_m7.rule).
 *
 * Abstraction (sound, see AGAN_2026-12-19.md):
 *   L entries are mapped to 6 classes  z=0  o=1  t=2  P=(>=3, =0 mod 3)  O=(>=4, =1 mod 3)  T=(>=5, =2 mod 3).
 *   bump:  z->o->t->P->O->T->P (exact on classes).  mod 3 and "k = a div 3 is 0 / >=1" are exact on classes.
 *   R entries are exact digits 0..DM-1 (a digit >= DM is reported as OVER = outside the language).
 *   1^k pushed with k>=1 unknown is abstracted to 1^+ (every k>=1).
 * The language: two complete-on-their-alphabet DFAs, DL reading L from bottom to top and DR reading R from
 * bottom to top (their start states have no incoming transitions, so "stack empty" <=> "state = start"),
 * and a set S of triples (pL, mode, pR).  Concretisation: { (L,m,R) : (DL*(L), m, DR*(R)) in S }.
 * A dead state (-1) of a DFA = outside the language.
 * The program computes the least S containing the start triple and closed under the abstract step
 * (pops go to every predecessor state), and reports HALT (a halting rule applies to some triple of S),
 * DEAD (a push leaves a DFA's language), OVER (digit >= DM) or CLOSED.  With CLOSED, the concretisation is
 * closed under the real stack system and contains the start, and no halting rule applies to it.
 *
 * usage: agAN_ctl MACH L.dfa R.dfa [OUT.S]      (MACH 6 or 7)
 * DFA file: "n a start" then n lines of a successor states (-1 = dead).
 * env WITNESS=1: print the abstract path to the failure.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { Z, O1, T2, P, O, T };
static const char *LN = "zotPOT";
static int nL, aL, sL, *dL; static int nR, aR, sR, *dR; static int DM;
static int **predL, *npredL, **predR, *npredR;  /* pred[q*a+x] */
static int MACH;
static int *seen; static int *par; static char *why; static int *queue; static int qh, qt;
static long nS;
#define IDX(p,m,q) (((long)(p)*5+(m))*nR+(q))
static int failed=0;
static void readdfa(const char *fn, int *n, int *a, int *s, int **d){
  FILE *f=fopen(fn,"r"); if(!f){perror(fn);exit(2);} if(fscanf(f,"%d %d %d",n,a,s)!=3) exit(2);
  *d=malloc(sizeof(int)*(*n)*(*a)); for(int i=0;i<(*n)*(*a);i++) if(fscanf(f,"%d",&(*d)[i])!=1){fprintf(stderr,"short %s\n",fn);exit(2);} fclose(f);
  for(int i=0;i<(*n)*(*a);i++) if((*d)[i]==*s){ fprintf(stderr,"%s: start state has an incoming edge\n",fn); exit(2);} }
static void mkpred(int n,int a,int *d,int ***pr,int **np){
  *np=calloc(n*a,sizeof(int)); *pr=malloc(sizeof(int*)*n*a);
  for(int i=0;i<n*a;i++) if(d[i]>=0) (*np)[d[i]*a+i%a]++;
  for(int i=0;i<n*a;i++){ (*pr)[i]=malloc(sizeof(int)*((*np)[i]+1)); (*np)[i]=0; }
  for(int i=0;i<n*a;i++) if(d[i]>=0){ int q=d[i], x=i%a; (*pr)[q*a+x][(*np)[q*a+x]++]=i/a; } }
static void report(long cur, const char *what);
static long curS;
static void add(int p,int m,int q,const char *rule){
  if(failed) return;
  if(p<0){ report(curS,"DEAD-L"); return; } if(q<0){ report(curS,"DEAD-R"); return; }
  long i=IDX(p,m,q); if(seen[i]) return; seen[i]=1; par[i]=curS; why[i]=rule?rule[0]:'?'; queue[qt++]=i; nS++; }
/* ---- stack helpers on DFA states ---- */
static int pushL(int p,int x){ return p<0?-1:dL[p*aL+x]; }
static int pushR(int q,int x){ if(q<0) return -1; if(x>=DM){ return -2; } return dR[q*aR+x]; }
static int bumpc(int x){ return x==Z?O1:x==O1?T2:x==T2?P:x==P?O:x==O?T:P; }
static int mod3(int x){ return x==Z||x==P?0:(x==O1||x==O?1:2); }
static int kpos(int x){ return x==P||x==O||x==T; } /* a div 3 >= 1 */
/* sets of states, small fixed capacity via callback style */
typedef void (*kL)(int p, void *ctx);
/* push 1^k: k exact 0 (kp=0), or k>=1 (kp=1); extra adds 'extra' ones first (for 1^(k+1)) */
#define MAXSET 65536
static int setbuf_[64][MAXSET]; static int setn[64]; static int depth=0;
static int *ones_set(int q, int kp, int extra, int *cnt){ /* states after pushing 1^(k+extra) */
  int *s=setbuf_[depth]; int n=0; int cur=q;
  for(int e=0;e<extra;e++) cur=pushR(cur,1);
  if(!kp){ s[n++]=cur; *cnt=n; return s; }
  /* k>=1: closure of one more 1 */
  if(cur<0){ s[n++]=cur; *cnt=n; return s; }
  static char *mark=0; static int markn=0; if(!mark){ mark=calloc(nR,1); markn=nR; }
  int c=pushR(cur,1); while(c>=0 && !mark[c]){ mark[c]=1; s[n++]=c; c=pushR(c,1); }
  if(c<0) s[n++]=c;
  for(int i=0;i<n;i++) if(s[i]>=0) mark[s[i]]=0;
  *cnt=n; return s; }
/* bump of R top: R empty -> push 0; else pop d, push d+1 */
static void each_bumpR(int q, void (*f)(int q2, void*), void *ctx){
  if(q==sR){ f(pushR(q,0),ctx); }
  for(int x=0;x<aR;x++) for(int j=0;j<npredR[q*aR+x];j++) f(pushR(predR[q*aR+x][j],x+1),ctx); }
static void each_bumpL(int p, void (*f)(int p2, void*), void *ctx){
  if(p==sL){ f(pushL(p,Z),ctx); }
  for(int x=0;x<aL;x++) for(int j=0;j<npredL[p*aL+x];j++) f(pushL(predL[p*aL+x][j],bumpc(x)),ctx); }
/* ------- the abstract step -------- */
static int CM, CQ;  /* context */
static int g_m; static const char *g_rule; static int g_q; static int g_p;
static void addq_cb(int q2, void *ctx){ if(q2==-2){ report(curS,"OVER"); return; } add(*(int*)ctx, g_m, q2, g_rule); }
static void addp_cb(int p2, void *ctx){ add(p2, g_m, *(int*)ctx, g_rule); }
static void addpq(int p2, int m, int q2, const char *r){ if(q2==-2){ report(curS,"OVER"); return; } g_m=m; g_rule=r; add(p2,m,q2,r); }
/* bump L k times then add with given m and R-state */
static void bumpLn(int p, int n, int m, int q, const char *r){
  if(n==0){ addpq(p,m,q,r); return; }
  if(p<0){ addpq(-1,m,q,r); return; }
  if(p==sL) bumpLn(pushL(p,Z),n-1,m,q,r);
  for(int x=0;x<aL;x++) for(int j=0;j<npredL[p*aL+x];j++) bumpLn(pushL(predL[p*aL+x][j],bumpc(x)),n-1,m,q,r); }
/* R top bump then add */
static void bumpR_then(int p, int m, int q, const char *r){
  if(q==sR) addpq(p,m,pushR(q,0),r);
  for(int x=0;x<aR;x++) for(int j=0;j<npredR[q*aR+x];j++) addpq(p,m,pushR(predR[q*aR+x][j],x+1),r); }
/* push 1^k (kp) +extra onto R-state q, then add */
static void ones_then(int p,int m,int q,int kp,int extra,const char*r){
  if(q==-2){ report(curS,"OVER"); return; }
  int cnt; depth++; int *s=ones_set(q,kp,extra,&cnt); for(int i=0;i<cnt;i++){ if(s[i]==-2){report(curS,"OVER");break;} addpq(p,m,s[i],r);} depth--; }
/* bump R then push ones */
static void bumpR_ones(int p,int m,int q,int kp,int extra,const char*r){
  if(q==sR) ones_then(p,m,pushR(q,0),kp,extra,r);
  for(int x=0;x<aR;x++) for(int j=0;j<npredR[q*aR+x];j++) ones_then(p,m,pushR(predR[q*aR+x][j],x+1),kp,extra,r); }
/* bump L then (bump R then ones) */
static void bumpL_bumpR_ones(int p,int m,int q,int kp,int extra,const char*r){
  if(p==sL) bumpR_ones(pushL(p,Z),m,q,kp,extra,r);
  for(int x=0;x<aL;x++) for(int j=0;j<npredL[p*aL+x];j++) bumpR_ones(pushL(predL[p*aL+x][j],bumpc(x)),m,q,kp,extra,r); }
static void bumpL_ones(int p,int m,int q,int kp,int extra,const char*r){
  if(p==sL) ones_then(pushL(p,Z),m,q,kp,extra,r);
  for(int x=0;x<aL;x++) for(int j=0;j<npredL[p*aL+x];j++) ones_then(pushL(predL[p*aL+x][j],bumpc(x)),m,q,kp,extra,r); }
static long haltcount=0;
static void halt(const char *r){ report(curS, r); }
static void step(int p,int m,int q){
  /* enumerate R top (and second) and L top */
  int Lempty=(p==sL), Rempty=(q==sR);
  switch(m){
  case 0: /* A */
    if(Rempty) bumpLn(p,1,1,q,"a0");
    for(int d=0;d<aR;d++) for(int j=0;j<npredR[q*aR+d];j++){ int q1=predR[q*aR+d][j];
      if(d==0) bumpLn(p,2,2,q1,"a1");
      else if(d==1){ if(q1==sR) bumpLn(p,2,4,q1,"a2"); else bumpLn(p,3,0,q1,"a3"); }
      else if(d==2){ if(q1==sR) bumpLn(p,2,0,q1,"a4");
        else for(int e=0;e<aR;e++) for(int i=0;i<npredR[q1*aR+e];i++){ int q2=predR[q1*aR+e][i]; int qq=pushR(q2,e+1); bumpLn(p,3,3,qq,"a5"); } }
      else { int qq=pushR(q1,d-3); bumpLn(p,3,1,qq,"a6"); } }
    break;
  case 1: /* B */
    if(Rempty){ if(Lempty) addpq(p,2,q,"b7"); else addpq(p,3,pushR(q,0),"b8"); }
    for(int d=0;d<aR;d++) for(int j=0;j<npredR[q*aR+d];j++){ int q1=predR[q*aR+d][j];
      if(d==0){ if(Lempty) addpq(p,3,q1,"b9"); else addpq(pushL(p,Z),0,q1,"bA"); }
      else if(d==1 && q1==sR){ if(Lempty) addpq(p,0,q1,"bB"); else addpq(pushL(p,Z),1,q1,"bC"); }
      else if(d==1){ for(int e=0;e<aR;e++) for(int i=0;i<npredR[q1*aR+e];i++){ int q2=predR[q1*aR+e][i]; addpq(pushL(p,Z),3,pushR(q2,e+1),"bD"); } }
      else addpq(pushL(p,Z),1,pushR(q1,d-2),"bE"); }
    break;
  case 2: /* C */
    if(Lempty) bumpR_then(p,3,q,"cF");
    for(int a=0;a<aL;a++) for(int j=0;j<npredL[p*aL+a];j++){ int p1=predL[p*aL+a][j];
      if(mod3(a)==0) bumpL_bumpR_ones(p1,1,q,kpos(a),0,"cG");
      else if(mod3(a)==1) halt("HALT-C1");
      else bumpR_ones(p1,3,q,kpos(a),1,"cH"); }
    break;
  case 3: /* D */
    if(Rempty && Lempty) addpq(p,4,q,"dI");
    if(Rempty && !Lempty){
      for(int a=0;a<aL;a++) for(int j=0;j<npredL[p*aL+a];j++){ int p1=predL[p*aL+a][j];
        if(MACH==6){ if(a==Z) addpq(p1,1,q,"dJ");
          else if(a==O1) addpq(pushL(p1,Z),2,q,"dK"); else if(a==T2) addpq(pushL(p1,O1),2,q,"dK");
          else if(a==P){ addpq(pushL(p1,T2),2,q,"dK"); addpq(pushL(p1,T),2,q,"dK"); }
          else if(a==O) addpq(pushL(p1,P),2,q,"dK"); else addpq(pushL(p1,O),2,q,"dK"); }
        else { int q0=pushR(q,0);
          if(mod3(a)==0) ones_then(p1,3,q0,kpos(a),0,"dL");
          else if(mod3(a)==1) bumpL_ones(p1,1,q0,kpos(a),0,"dM");
          else halt("HALT-D7"); } } }
    if(!Rempty){
      if(Lempty) addpq(pushL(p,Z),0,q,"dN");
      for(int a=0;a<aL;a++) for(int j=0;j<npredL[p*aL+a];j++){ int p1=predL[p*aL+a][j]; int q0=pushR(q,0);
        if(mod3(a)==0) ones_then(p1,3,q0,kpos(a),0,"dO");
        else if(mod3(a)==1) bumpL_ones(p1,1,q0,kpos(a),0,"dP");
        else halt("HALT-D2"); } }
    break;
  case 4: /* E */
    if(Rempty) bumpLn(p,1,0,q,"eQ");
    if(!Rempty){
      if(Lempty) bumpR_then(p,3,q,"eR");
      for(int a=0;a<aL;a++) for(int j=0;j<npredL[p*aL+a];j++){ int p1=predL[p*aL+a][j];
        if(mod3(a)==0) bumpL_bumpR_ones(p1,1,q,kpos(a),0,"eS");   /* E: TOP(R)++ (R nonempty) */
        else if(mod3(a)==1) halt("HALT-E1");
        else bumpR_ones(p1,3,q,kpos(a),1,"eT"); } }
    break; }
}
/* witness: print chain of triples; to show a concrete-ish word we print sample words of each state */
static char **sampL, **sampR;
static void samples(int n,int a,int s,int *d,char ***out,const char *alpha){
  *out=calloc(n,sizeof(char*)); int *qu=malloc(sizeof(int)*n); int h=0,t=0; (*out)[s]=strdup(""); qu[t++]=s;
  while(h<t){ int x=qu[h++]; for(int c=0;c<a;c++){ int y=d[x*a+c]; if(y>=0 && !(*out)[y]){ size_t l=strlen((*out)[x]); char *w=malloc(l+2); memcpy(w,(*out)[x],l); w[l]=alpha[c]; w[l+1]=0; (*out)[y]=w; qu[t++]=y; } } } }
static void pr(long i){ int q=i%nR; long r=i/nR; int m=r%5; int p=r/5;
  printf("  %c  L(bottom..top)=%-10s [pL=%d]   R(bottom..top)=%-14s [pR=%d]\n","ABCDE"[m], sampL[p]?sampL[p]:"?", p, sampR[q]?sampR[q]:"?", q); }
static void report(long cur, const char *what){
  if(failed) return; failed=1; printf("FAIL %s from triple:\n",what); pr(cur);
  if(getenv("WITNESS")){ printf("path (latest first):\n"); long i=cur; int c=0; while(i>=0 && c<200){ pr(i); printf("      via rule %c\n", why[i]); i=par[i]; c++; } } }
int main(int c,char**v){
  if(c<4){ fprintf(stderr,"usage: agAN_ctl MACH L.dfa R.dfa [OUT]\n"); return 2; }
  MACH=atoi(v[1]); readdfa(v[2],&nL,&aL,&sL,&dL); readdfa(v[3],&nR,&aR,&sR,&dR); DM=aR;
  if(aL!=6){ fprintf(stderr,"L alphabet must be 6\n"); return 2; }
  mkpred(nL,aL,dL,&predL,&npredL); mkpred(nR,aR,dR,&predR,&npredR);
  samples(nL,aL,sL,dL,&sampL,LN); samples(nR,aR,sR,dR,&sampR,"0123456789abcdefghij");
  long tot=(long)nL*5*nR; seen=calloc(tot,sizeof(int)); par=malloc(sizeof(int)*tot); why=malloc(tot); queue=malloc(sizeof(int)*tot);
  int p0=pushL(sL,Z); if(p0<0){ printf("FAIL start not in L language\n"); return 1; }
  curS=-1; add(p0, MACH==6?1:0, sR, "S");
  while(qh<qt && !failed){ long i=queue[qh++]; curS=i; int q=i%nR; long r=i/nR; int m=r%5; int p=r/5; step(p,m,q); }
  if(failed) return 1;
  printf("CLOSED MACH %d: |DL|=%d |DR|=%d triples=%ld (of %ld)\n",MACH,nL,nR,nS,tot);
  if(c>4){ FILE *f=fopen(v[4],"w"); for(long i=0;i<tot;i++) if(seen[i]){ int q=i%nR; long r=i/nR; fprintf(f,"%ld %ld %d\n",r/5,r%5,q);} fclose(f); }
  return 0; }
