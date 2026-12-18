/* fast.c: list model of candidate 4 at cycle level (agent I).
   State: frame 0 (normal, point P0 = after XO: [B0] 1^2 0^(5(D0+1)) 1 gaps D1..) or
          frame 1 (shifted, point P1: 0 1^b [B0] 1^3 gaps D0 D1 ..., the defect gap is 5*v+3).
   L[0] = raw length of the leftmost run (even), L[i] = value of run 2v+1.  D = digits, def = index of the defect or -1.
   mode "check T1": cycle by cycle, compare with the real machine at every P0/P1 event (time + runs + gaps) up to T1.
   mode "run": accelerated; prints every overflow (j, d) and the step count.  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef __int128 I;
static void pI(I x){ char b[64]; int n=0; if(x==0){printf("0");return;} int neg=x<0; if(neg)x=-x; while(x){b[n++]='0'+(int)(x%10);x/=10;} if(neg)putchar('-'); while(n)putchar(b[--n]); }
#define MX (1<<26)
static long *L; static int nL;            /* L[0] raw leftmost */
static long *Dr; static int nD;           /* D stored REVERSED: front = Dr[nD-1] */
static int defr=-1;                       /* defect position in Dr (reversed index) or -1 */
static int frame=0; static I steps=0, cyc=0;
#define DF(i) Dr[nD-1-(i)]
static void Lbump(long v){ if(nL==1) L[0]+=2*v; else L[nL-1]+=v; }
/* one R-step: (0^k, e, rest) -> (k, e-1, rest); returns k; sets *meet if e is the defect with value 0 (then nothing changed) */
static long Rstep(int *meet){
  *meet=0; long k=0; int i=nD-1;
  while(i>=0 && Dr[i]==0 && i!=defr){ k++; i--; }
  if(i>=0 && i==defr && Dr[i]==0){ *meet=1; return k; }
  /* remove k zeros, decrement e (if exists), push k */
  nD-=k; if(nD>0) Dr[nD-1]--; Dr[nD++]=k; /* defect index unchanged (it is below) */
  return k; }
static int popL(long *x){ if(nL==1) return 0; *x=L[--nL]; Lbump(1); for(long q=0;q<*x;q++) L[nL++]=0; return 1; }
/* one macro transition from P0/P1; returns 0 ok, 1 normal overflow handled, 2 shifted overflow (stop), 3 MT handled */
static int cycle(void){
  if(frame==0){
    long x; if(!popL(&x)){ /* overflow: R2 at $ then XE */
      long b=L[0]; steps+=b+7; steps+=b+8; nL=1; L[0]=2; for(long q=0;q<b/2;q++) L[nL++]=0;
      if(defr>=0){ printf("overflow with a defect in normal frame?\n"); exit(1);} defr=nD-1; frame=1; cyc++; return 1; }
    int meet; long k=Rstep(&meet); if(meet){ printf("meet in normal frame\n"); exit(1);} steps+=4*x+10*k+26; cyc++; return 0; }
  else {
    /* look ahead: is this an MT? */
    long k=0; int i=nD-1; while(i>=0 && Dr[i]==0 && i!=defr){k++;i--;}
    if(i>=0 && i==defr && Dr[i]==0){ /* MT */
      steps+=10*k+12; Lbump(1);
      nD = i; /* drop the k zeros and the defect */ defr=-1;
      if(k%2==1){ long n=(5*k+1)/2; steps+=2*n+8; Lbump(1); for(long q=0;q<n;q++) L[nL++]=0;
        if(nD>0) defr=nD-1; /* next gap becomes the defect (value unchanged: 5e+4-1 = 5e+3) */
        cyc++; return 3; }
      else { long n=5*k/2; Lbump(1); for(long q=0;q<n;q++) L[nL++]=0;
        int meet; long k2=Rstep(&meet); if(meet){printf("meet after MT?\n");exit(1);} steps+=2*n+10*k2+18; frame=0; cyc++; return 3; } }
    long x; if(!popL(&x)) return 2;
    int meet; long kk=Rstep(&meet); steps+=4*x+10*kk+26; cyc++; return 0; }
}

/* ---------- acceleration ---------- */
static int big=0;
static I P2(long x){ if(x>=120){ big=1; return (I)1<<120; } return (I)1<<x; }
/* advance L by N cycles (or until overflow is due); returns cycles done, adds popped sum to *sx */
static I Ladv(I N, I *sx, int *ovf){
  I done=0; *ovf=0;
  while(N>0){ if(nL==1){ *ovf=1; return done; } long x=L[nL-1];
    I c=P2(x); if(big) return done;
    if(c<=N){ N-=c; done+=c; *sx+=c-1; nL--; Lbump(x+1); }
    else { long y; popL(&y); *sx+=y; N--; done++; } }
  if(nL==1) *ovf=1;
  return done; }
/* advance R by N cycles or until an MT is due (stopmt); returns cycles done; *mt=1 if stopped at an MT */
static I Radv(I N, I *sk, int *mt){
  I done=0; *mt=0;
  while(N>0){
    if(nD>0 && Dr[nD-1]>0 && nD-1!=defr){ long a=Dr[nD-1]; I F=P2(a)-1; if(big) return done;
      if(F<=N){ nD--; for(long q=0;q<=a;q++) Dr[nD++]=0; N-=F; done+=F; *sk+=F-a; }
      else { long x=0; while(((I)2<<x)<=N) x++; nD--; Dr[nD++]=a-x-1; Dr[nD++]=x; N-=(I)1<<x; done+=(I)1<<x; *sk+=((I)1<<x)-1; }
      continue; }
    { long k=0; int i=nD-1; while(i>=0 && Dr[i]==0 && i!=defr){k++;i--;} if(i>=0 && i==defr && Dr[i]==0){ *mt=1; return done; } }
    int meet; long k=Rstep(&meet); *sk+=k; N--; done++; }
  return done; }
static long *Lc,*Dc; static int nLc,nDc;
static void saveL(void){ memcpy(Lc,L,sizeof(long)*nL); nLc=nL; }
static void loadL(void){ memcpy(L,Lc,sizeof(long)*nLc); nL=nLc; }
static void saveD(void){ memcpy(Dc,Dr,sizeof(long)*nD); nDc=nD; }
static void loadD(void){ memcpy(Dr,Dc,sizeof(long)*nDc); nD=nDc; }
static void runfast(int maxev){
  I INF=(I)1<<122; int nov=0;
  for(int ev=0; ev<maxev; ev++){
    I sx=0, sk=0; int ovf, mt;
    if(frame==0){
      if(getenv("BITS")){ /* T bits s_i (L, without leftmost), U bits t_i (D) */
        printf("  T bits:"); long acc=0; for(int q=nL-1;q>=1;q--){ long sbit=acc+L[q]; printf(" %ld",sbit); acc=sbit+1; } 
        printf(" | U bits:"); acc=0; for(int q=0;q<nD;q++){ long tb=acc+DF(q); printf(" %ld",tb); acc=tb+1; } printf("\n"); }
      if(getenv("DUMP")){ printf("  epoch start L:"); for(int q=0;q<nL;q++) printf(" %ld",L[q]); printf(" | D(front first):"); for(int q=0;q<nD;q++) printf(" %ld",DF(q)); printf("\n"); }
      I n=Ladv(INF,&sx,&ovf); if(big){ printf("numbers too big (L)\n"); return; }
      I n2=Radv(n,&sk,&mt); if(big){ printf("numbers too big (R)\n"); return; } if(mt||n2!=n){ printf("R stopped in normal frame?\n"); return; }
      steps+=4*sx+10*sk+26*n; cyc+=n;
      long b=L[0]; long d= nD>0? DF(0) : -1; I st0=steps;
      if(getenv("DUMP")){ printf("  at overflow D:"); for(int q=0;q<nD;q++) printf(" %ld",DF(q)); printf("\n"); }
      cycle(); nov++;
      printf("overflow %d: j=%ld d=%ld  (P1 at step ",nov,b/2,d); pI(st0+2*b+15); printf(", cycles "); pI(cyc); printf(")  nD=%d\n",nD);
    } else {
      saveL(); saveD();
      I nl=Ladv(INF,&sx,&ovf); if(big){ printf("numbers too big (L, shifted)\n"); return; }
      loadL(); sx=0;
      I nm=Radv(nl+1,&sk,&mt);
      if(big){ printf("numbers too big (R, shifted)\n"); return; }
      if(mt && nm<=nl){ /* MT first */
        Ladv(nm,&sx,&ovf); steps+=4*sx+10*sk+26*nm; cyc+=nm;
        int dpos=defr; long kk=0; { int i=nD-1; while(i>=0&&Dr[i]==0&&i!=defr){kk++;i--;} }
        I st0=steps; cycle();
        printf("   MT (k=%ld, %s) at step ",kk, kk%2?"defect moves":"defect gone"); pI(st0); printf(" ; nL=%d L0=%ld", nL, L[0]);
        if(frame==1) printf(" new defect %ld at index %d", defr>=0?Dr[defr]:-1, defr>=0? nD-1-defr:-1);
        printf("\n"); (void)dpos;
      } else { /* shifted overflow first */
        loadD(); sk=0; I n2=Radv(nl,&sk,&mt); (void)n2; Ladv(nl,&sx,&ovf); steps+=4*sx+10*sk+26*nl; cyc+=nl;
        printf("SHIFTED OVERFLOW due at step "); pI(steps); printf(": L0=%ld, defect value %ld at index %d, nD=%d\n",L[0], defr>=0?Dr[defr]:-1, defr>=0?nD-1-defr:-1, nD);
        return; }
    }
  }
}

static void unittest(int trials){
  srand(7); int bad=0;
  for(int tr=0;tr<trials;tr++){
    /* random L */
    nL=1; L[0]=2*(rand()%5+1); int n=rand()%6; for(int q=0;q<n;q++) L[nL++]=rand()%5;
    nD=0; defr=-1; int m=rand()%7; for(int q=0;q<m;q++) Dr[nD++]=rand()%5; if(rand()%2 && nD>1){ defr=rand()%(nD-1); Dr[defr]=rand()%3+1; }
    I N=rand()%3000+1;
    saveL(); saveD(); int sdef=defr;
    I sx=0,sk=0; int ovf,mt; I dl=Ladv(N,&sx,&ovf); I dr=Radv(N,&sk,&mt);
    static long L2[1<<16],D2[1<<16]; int nL2=nL,nD2=nD; memcpy(L2,L,sizeof(long)*nL); memcpy(D2,Dr,sizeof(long)*nD);
    loadL(); loadD(); defr=sdef;
    /* slow */
    I sx2=0,sk2=0,dl2=0,dr2=0; int stopL=0,stopR=0;
    for(I i=0;i<N;i++){ if(!stopL){ long x; if(!popL(&x)) stopL=1; else { sx2+=x; dl2++; } } }
    for(I i=0;i<N;i++){ long k=0; int j=nD-1; while(j>=0&&Dr[j]==0&&j!=defr){k++;j--;} if(j>=0&&j==defr&&Dr[j]==0) break; int meet; k=Rstep(&meet); sk2+=k; dr2++; }
    int ok = dl==dl2 && sx==sx2 && nL==nL2 && !memcmp(L,L2,sizeof(long)*nL) && dr==dr2 && sk==sk2 && nD==nD2 && !memcmp(Dr,D2,sizeof(long)*nD);
    if(!ok){ bad++; if(bad<5) printf("unit test %d differs\n",tr); }
  }
  printf("unit test: %d trials, %d differ\n",trials,bad);
}
/* ---------- real machine ---------- */
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define S (1L<<24)
static unsigned char *t;
static int cmp(long p,long lo,long hi,long long i){
  /* events: P0 r==2, P1 r==3 */
  long a=lo; while(!t[a]) a++; long u=a; static long runs[1<<20]; int nr=0;
  while(u<p){ long l=0; while(u<p&&t[u]){l++;u++;} runs[nr++]=l; while(u<p&&!t[u]) u++; }
  if(nr!=nL) return 0; if(runs[0]!=L[0]) return 0; for(int q=1;q<nr;q++) if(runs[q]!=2*L[q]+1) return 0;
  long k=p+1; int r=0; while(t[k]){r++;k++;}
  if(frame==0 && r!=2) return 0; if(frame==1 && r!=3) return 0;
  static long gaps[1<<20]; int ng=0; while(k<=hi){ long l=0; while(k<=hi&&!t[k]){l++;k++;} if(k>hi) break; gaps[ng++]=l; k++; }
  if(frame==0){ if(ng!=nD) return 0; if(gaps[0]!=5*(DF(0)+1)) return 0; for(int q=1;q<ng;q++) if(gaps[q]!=5*DF(q)+4) return 0; }
  else { if(ng!=nD) return 0; for(int q=0;q<ng;q++){ long want = (nD-1-q==defr)? 5*DF(q)+3 : 5*DF(q)+4; if(gaps[q]!=want) return 0; } }
  (void)i; return 1; }
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 L=malloc(sizeof(long)*MX); Lc=malloc(sizeof(long)*MX); Dc=malloc(sizeof(long)*MX); Dr=malloc(sizeof(long)*MX); if(!strcmp(v[1],"unit")){ unittest(atoi(v[2])); return 0; } t=calloc(2*S,1);
 long long T1=atoll(v[2]); long long T0=c>3?atoll(v[3]):1000;
 /* run real machine to the first P0 event after step 100, initialize the model from it */
 long p=S; int st=0; long lo=S,hi=S; int prevst=-1; int init=0; long long nmatch=0;
 for(long long i=0;i<T1;i++){ int x=t[p];
  if(i>=T0 && st==1 && x==0 && prevst!=0){
    long k=p+1; int r=0; while(t[k]){r++;k++;}
    if(!init && r==2){ init=1; /* parse */
      long a=lo; while(!t[a]) a++; long u=a; nL=0; while(u<p){ long l=0; while(u<p&&t[u]){l++;u++;} L[nL++]= nL==0? l : (l-1)/2; while(u<p&&!t[u]) u++; }
      static long g[1<<20]; int ng=0; while(k<=hi){ long l=0; while(k<=hi&&!t[k]){l++;k++;} if(k>hi) break; g[ng++]=l; k++; }
      nD=0; for(int q=ng-1;q>=0;q--) Dr[nD++]= q==0? g[0]/5-1 : (g[q]-4)/5;
      steps=i; frame=0; printf("init at step %lld: nL=%d nD=%d\n",i,nL,nD);
      if(!strcmp(v[1],"slow")){ int nov=0; for(;;){ long b=L[0]; long d=nD>0?DF(0):-1; int f0=frame; int fl=nL; int rc=cycle(); if(rc==2){printf("slow: shifted overflow\n");return 0;} if(rc==1){ nov++; printf("slow overflow %d: j=%ld d=%ld P1 at step ",nov,b/2,d); pI(steps); printf(" cycles "); pI(cyc); printf("\n"); fflush(stdout); if(nov>=atoi(v[4])) return 0;} (void)f0;(void)fl; } }
      if(!strcmp(v[1],"run")){ Lc=malloc(sizeof(long)*MX); Dc=malloc(sizeof(long)*MX); runfast(c>4?atoi(v[4]):20); return 0; }
    } else if(init && (r==2||r==3)){
      /* advance model one transition and compare */
      int rc=cycle(); if(rc==2){ printf("model: shifted overflow\n"); return 0; }
      if((long long)steps!=i || !cmp(p,lo,hi,i)){ printf("MISMATCH at real step %lld, model steps ",i); pI(steps); printf(" frame %d rc %d\n",frame,rc); return 1; }
      if(rc==1){ printf("overflow before step %lld matched (P1 at %lld)\n",i,i); }
      if(rc==3){ printf("MT before step %lld matched\n",i); }
      nmatch++;
    }
  }
  if(H[st][x]){printf("halt\n");return 0;}
  prevst=st; t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi){hi=p;}
 }
 if(!strcmp(v[1],"check")){ printf("check: %lld events matched (time and tape) up to step %lld\n",nmatch,T1); return 0; }
 return 0; }
