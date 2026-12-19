/* agAL_b4.c (agent AL, 2026-12-19): the 5-mode two-stack system of DeepMind's StackReduction files for
 *   #6 1RB1LF_0RC1RC_1LD0RD_0LE0LA_1RA0LB_---1LD   (M_1RB1LF_..._HHH1LD.lean, start B([0],[]))
 *   #7 1RB1LE_1RC1LF_0RD1RD_1LE0RE_0LA0LB_---1LE   (M_1RB1LE_..._HHH1LE.lean, relabelled to #6's modes:
 *        #7 state B,C,D,E,A = #6 mode A,B,C,D,E; start A([0],[]) in #6 labels)
 * Typed independently from the theorem statements (not from agAB_b4odo.c). Digits are naturals; L,R head-first.
 * The two machines differ only in mode D (#6 labels) with R=[] and L nonempty:
 *   #6: D(0::L,[]) -> B(L,[]);  D((a+1)::L,[]) -> C(a::L,[])
 *   #7: D(3k::L,[]) -> D(L,1^k++[0]);  D(3k+1::L,[]) -> B(bump L,1^k++[0]);  D(3k+2::L,[]) -> HALT
 * usage: agAL_b4 MACH N MODE
 *   MODE 0: statistics; MODE 1: raw tapes of the first N configurations for agAB_rawchk2 (state letters of MACH)
 *   MODE 2: print first N configurations (stack form)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
typedef struct { ll *v; ll n, cap; } St;
static void push(St*s, ll x){ if(s->n==s->cap){ s->cap=s->cap?2*s->cap:1024; s->v=realloc(s->v,s->cap*sizeof(ll)); if(!s->v){fprintf(stderr,"oom\n");exit(2);} } s->v[s->n++]=x; }
static void bump(St*s){ if(s->n==0) push(s,0); else s->v[s->n-1]++; }
static void ones(St*s, ll k){ for(ll i=0;i<k;i++) push(s,1); }
static ll pop(St*s){ return s->v[--s->n]; }
static ll zh7[16], dh7[16], nsw7=0;
static St L,R; static int M, MACH; static ll lastanil=-1; static ll used7=0, rulecnt[64];
#define TOP(s) ((s).v[(s).n-1])
/* rule ids for statistics */
static int stepm(void){
  ll a,d,k;
  switch(M){
  case 0: /* A */
    if(R.n==0){ bump(&L); M=1; rulecnt[0]++; return 0; }
    d=TOP(R);
    if(d==0){ pop(&R); bump(&L); bump(&L); M=2; rulecnt[1]++; return 0; }
    if(d==1 && R.n==1){ pop(&R); bump(&L); bump(&L); M=4; rulecnt[2]++; return 0; }
    if(d==1){ pop(&R); bump(&L); bump(&L); bump(&L); rulecnt[3]++; return 0; }
    if(d==2 && R.n==1){ pop(&R); bump(&L); bump(&L); rulecnt[4]++; return 0; }
    if(d==2){ pop(&R); TOP(R)++; bump(&L); bump(&L); bump(&L); M=3; rulecnt[5]++; return 0; }
    TOP(R)=d-3; bump(&L); bump(&L); bump(&L); M=1; rulecnt[6]++; return 0;
  case 1: /* B */
    if(R.n==0 && L.n==0){ M=2; rulecnt[7]++; return 0; }
    if(R.n==0){ push(&R,0); M=3; rulecnt[8]++; return 0; }
    d=TOP(R);
    if(d==0 && L.n==0){ pop(&R); M=3; rulecnt[9]++; return 0; }
    if(d==0){ pop(&R); push(&L,0); M=0; rulecnt[10]++; return 0; }
    if(d==1 && R.n==1 && L.n==0){ pop(&R); M=0; rulecnt[11]++; return 0; }
    if(d==1 && R.n==1){ pop(&R); push(&L,0); rulecnt[12]++; return 0; }
    if(d==1){ pop(&R); TOP(R)++; push(&L,0); M=3; rulecnt[13]++; return 0; }
    TOP(R)=d-2; push(&L,0); rulecnt[14]++; return 0;
  case 2: /* C */
    if(L.n==0){ bump(&R); M=3; rulecnt[15]++; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); bump(&R); ones(&R,k); M=1; rulecnt[16]++; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    bump(&R); ones(&R,k+1); M=3; rulecnt[17]++; return 0;
  case 3: /* D */
    if(R.n==0 && L.n==0){ M=4; rulecnt[18]++; return 0; }
    if(R.n==0){
      if(MACH==6){ a=pop(&L); if(a==0){ M=1; rulecnt[19]++; return 0; } push(&L,a-1); M=2; rulecnt[20]++; return 0; }
      used7++; a=pop(&L); k=a/3;
      if(a%3==0){ push(&R,0); ones(&R,k); rulecnt[21]++; return 0; }
      if(a%3==1){ bump(&L); push(&R,0); ones(&R,k); M=1; rulecnt[22]++; return 0; }
      push(&L,a); return 1;
    }
    if(L.n==0){ push(&L,0); M=0; rulecnt[23]++; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ push(&R,0); ones(&R,k); rulecnt[24]++; return 0; }
    if(a%3==1){ bump(&L); push(&R,0); ones(&R,k); M=1; rulecnt[25]++; return 0; }
    push(&L,a); return 1;
  case 4: /* E */
    if(R.n==0){ bump(&L); M=0; rulecnt[26]++; return 0; }
    if(L.n==0){ TOP(R)++; M=3; rulecnt[27]++; return 0; }
    a=pop(&L); k=a/3;
    if(a%3==0){ bump(&L); TOP(R)++; ones(&R,k); M=1; rulecnt[28]++; return 0; }
    if(a%3==1){ push(&L,a); return 1; }
    TOP(R)++; ones(&R,k+1); M=3; rulecnt[29]++; return 0;
  }
  return 1;
}
static const char *L6="ABCDE", *L7="BCDEA";
static void raw(FILE*f){ /* word from far left to far right, head index */
  ll len=0; for(ll i=0;i<L.n;i++) len+=L.v[i]+2; ll h=len; for(ll i=0;i<R.n;i++) len+=R.v[i]+2; len+=1;
  char *w=malloc(len+4); ll p=0;
  for(ll i=0;i<L.n;i++){ w[p++]='0'; for(ll j=0;j<=L.v[i];j++) w[p++]='1'; }  /* L.v[0] is farthest */
  /* L.v[0] is bottom (far) - its separator beyond is blank */
  h=p; w[p++]='0';
  for(ll i=R.n-1;i>=0;i--){ for(ll j=0;j<=R.v[i];j++) w[p++]='1'; w[p++]='0'; }
  /* trim: leading zeros up to head, trailing zeros after head */
  ll a=0,b=p-1; while(a<h && w[a]=='0') a++; while(b>h && w[b]=='0') b--;
  fprintf(f,"%c ",(MACH==6?L6:L7)[M]); fwrite(w+a,1,b-a+1,f); fprintf(f," %lld\n",h-a); free(w);
}
static void show(FILE*f){ fprintf(f,"%c",L6[M]); for(ll i=L.n-1;i>=0;i--) fprintf(f," %lld",L.v[i]); fprintf(f," |"); for(ll i=R.n-1;i>=0;i--) fprintf(f," %lld",R.v[i]); fprintf(f,"\n"); }
int main(int c,char**v){
  if(c<4){ fprintf(stderr,"usage\n"); return 2; }
  MACH=atoi(v[1]); ll N=atoll(v[2]); int mode=atoi(v[3]);
  if(getenv("START")){ /* "M l_bottom .. l_top | r_top .. r_bottom" */
    char *s=strdup(getenv("START")); M=s[0]-'A'; char *bar=strchr(s,'|'); *bar=0; char*t=strtok(s+1," "); while(t){ push(&L,atoll(t)); t=strtok(NULL," "); }
    ll tmp[4096]; int nt=0; t=strtok(bar+1," "); while(t){ tmp[nt++]=atoll(t); t=strtok(NULL," "); } for(int j=nt-1;j>=0;j--) push(&R,tmp[j]); }
  else { push(&L,0); M=(MACH==6)?1:0; }
  ll maxL=0,maxRd=0,res[3]={0}, tailnon0=0;
  for(ll i=0;i<N;i++){
    if(mode==1) raw(stdout); else if(mode==2) show(stdout);
    else if(mode==3 && !(M==0 && R.n>1 && TOP(R)==1)){ char b[256]; int p=0; b[p++]="ABCDE"[M]; b[p++]=' ';
      for(ll j=L.n-1;j>=0;j--){ ll x=L.v[j]; b[p++]= x==0?'z':(x%3==0?'0':(x%3==1?'1':'2')); } b[p++]='|';
      for(ll j=R.n-1;j>=0 && j>=R.n-4;j--){ ll x=R.v[j]; b[p++]= x>9?'X':'0'+x; } if(R.n>4) b[p++]='+'; b[p]=0; puts(b); }
    if(mode==4 && M==3 && L.n==0 && R.n && TOP(R)==1){ static ll cnt=0; cnt++; if((cnt&(cnt-1))==0 || cnt%100000==0){ printf("t=%lld visit=%lld |R|=%lld seps:",i,cnt,R.n); ll hist[8]={0}; for(ll j=R.n-1;j>=0;j--){ ll x=R.v[j]; if(x!=1){ hist[x<7?x:7]++; } } for(int h=0;h<8;h++) printf(" %d:%lld",h,hist[h]); printf("\n  "); ll run=0; int shown=0; for(ll j=R.n-1;j>=0 && shown<60;j--){ if(R.v[j]==1){run++;continue;} printf("%lld.%lld ",run,R.v[j]); run=0; shown++; } printf("\n"); } }
    if(mode==5 && !(M==0 && R.n>1 && TOP(R)==1)){ putchar("ABCDE"[M]); putchar(' ');
      for(ll j=L.n-1;j>=0;j--){ ll x=L.v[j]; putchar(x==0?'z':(x%3==0?'P':(x%3==1?'1':'2'))); } putchar('|');
      ll run=0; for(ll j=R.n-1;j>=0;j--){ if(R.v[j]==1){run++;continue;} if(run) putchar('+'); run=0; putchar(R.v[j]>9?'X':'0'+R.v[j]); } if(run) putchar('+'); putchar('\n'); }
    if(mode==6 && M==0 && R.n==0){ printf("t=%lld A_nil L:",i); for(ll j=L.n-1;j>=0;j--) printf(" %lld",L.v[j]); printf("\n"); }
    if(mode==6 && M==3 && L.n==0 && R.n){ static ll last=-1; static int prevend=0; /* print R after each A_nil */ if(lastanil>last){ last=lastanil; printf("   R:"); ll run=0; for(ll j=R.n-1;j>=0;j--){ if(R.v[j]==1){run++;continue;} printf(" %lld.%lld",run,R.v[j]); run=0;} if(run) printf(" %lld.$",run); printf("\n"); } }
    if(M==0 && R.n==0) lastanil=i;
    if(mode==7 && M==3 && L.n==0 && R.n){ nsw7++; int z=0, dm=0; for(ll j=R.n-1;j>0;j--){ ll x=R.v[j], y=R.v[j-1]; if(x!=1 && y!=1 && j-1!=0) z++; if(x!=1 && x>dm) dm=x; } if(z>15) z=15; if(dm>15) dm=15; zh7[z]++; dh7[dm]++; }
    if(L.n>maxL) maxL=L.n;
    if(mode==0){ if(R.n && TOP(R)>maxRd) maxRd=TOP(R); if(M==3 && R.n && L.n) res[TOP(L)%3]++; }
    if(stepm()){ if(mode==1) printf("HALT\n"); else { printf("HALT at %lld: ",i); show(stdout);} return 0; }
  }
  if(mode==7){ printf("sweeps %lld; zero-run pairs (excluding the bottom pair):",nsw7); for(int h=0;h<16;h++) printf(" %d:%lld",h,zh7[h]); printf("\nmax separator digit:"); for(int h=0;h<16;h++) printf(" %d:%lld",h,dh7[h]); printf("\n"); }
  if(mode==0){ printf("MACH %d N %lld maxL %lld maxRtop %lld usedR0branch7 %lld D-res %lld %lld %lld\nrules:",MACH,N,maxL,maxRd,used7,res[0],res[1],res[2]); for(int r=0;r<30;r++) printf(" %d:%lld",r,rulecnt[r]); printf("\n"); }
  return 0;
}
