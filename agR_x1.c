/* agR_x1.c (agent R, 2026-12-19): candidate 4 after "all digits odd": run the real machine from
     syn J d0 d1 ...        $ 11 (01)^J [B0] 1^3 0^(5d0+3) 1 0^(5d1+4) 1 ... $   (the overflow form of an all-odd U_end)
     x1 A x0 x1 ...         $ 1^(2A) [B0] 1^3 0^(5x0+4) 1 0^(5x1+4) 1 ... $        (the (x1) form: left run only, S frame, no defect)
   and classify every sweep start (state B reads 0, previous state not A):
     N  = normal frame form  $ 1^(2a) (0 1^odd)* [B0] 1^2 0^(5p) 1 (0^(5d+4) 1)* $
     S  = shifted frame form $ 1^(2a) (0 1^odd)* [B0] 1^3 gaps = 4 mod 5 except at most one = 3 mod 5
     X1 = an S form whose left is only 1^(2a)
     other = anything else
   Prints the first PR sweep starts that are X1 or other (RLE), the first N after an "other" (= back in the model), HALT.
   usage: agR_x1 MAXSTEPS PR syn|x1 ...   (env QUIET=1: only the summary line) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define S (1L<<25)
static unsigned char *t; static long lo,hi;
static int W[6][2],M[6][2],X[6][2],H[6][2];
static void rle(long p,int st){ long a=lo,b2=hi; while(a<p&&!t[a])a++; while(b2>p&&!t[b2])b2--; long u=a; int k=0;
  while(u<=b2 && k<400){ if(u==p){printf("[%c%d] ",'A'+st,t[u]);u++;k++;continue;} int bit=t[u]; long c=0; while(u<=b2&&u!=p&&t[u]==bit){c++;u++;} if(c==1)printf("%d ",bit); else printf("%d^%ld ",bit,c); k++; }
  if(u<=b2) printf("..."); printf("\n"); }
/* classify: 0 other, 1 N, 2 S, 3 X1 */
static int classify(long p){
  { long k0=p+1; int r0=0; while(t[k0]){r0++;k0++;} if(r0!=2&&r0!=3) return 4; }
  long a=lo; while(a<p&&!t[a]) a++;
  /* left runs */
  long u=a; int nr=0; long first=0; int ok=1;
  while(u<p){ long l=0; while(u<p&&t[u]){l++;u++;} if(nr==0) first=l; else if(l%2==0) ok=0; nr++; long z=0; while(u<p&&!t[u]){z++;u++;} if(u<p && z!=1) ok=0; if(u>=p && z>0 && nr>0){ /* zero run touching head */ if(z!=0) ok=0; } }
  if(nr==0||first%2||first==0) ok=0; if(!ok) return 0;
  long k=p+1; int r=0; while(t[k]){r++;k++;}
  long gaps[4096]; int ng=0; long b2=hi; while(b2>k&&!t[b2]) b2--;
  while(k<=b2){ long l=0; while(k<=b2&&!t[k]){l++;k++;} if(k>b2) break; if(ng<4096) gaps[ng++]=l; long o=0; while(k<=b2&&t[k]){o++;k++;} if(o!=1) return 0; }
  if(r!=2&&r!=3) return 4;
  if(r==2){ if(ng>0 && (gaps[0]%5!=0||gaps[0]==0)) return 0; for(int i=1;i<ng;i++) if(gaps[i]%5!=4) return 0; if(ng==0) return 0; return 1; }
  if(r==3){ int n3=0; for(int i=0;i<ng;i++){ if(gaps[i]%5==3) n3++; else if(gaps[i]%5!=4) return 0; } if(n3>1) return 0; return nr==1? 3 : 2; }
  return 0; }
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
  for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
  t=calloc(2*S,1); long long MAX=atoll(v[1]); int PR=atoi(v[2]); int quiet=getenv("QUIET")!=0;
  long p=S; lo=S; hi=S;
  if(!strcmp(v[3],"syn")){ long J=atol(v[4]); long q=S; t[--q]=1; t[--q]=1; for(long i=0;i<J;i++){ /* 11 (01)^J : write left to right */ }
    /* build left: 11 (01)^J ending just left of head */ long len=2+2*J; long st0=S-len; t[st0]=1; t[st0+1]=1; for(long i=0;i<J;i++){ t[st0+2+2*i]=0; t[st0+3+2*i]=1; } lo=st0;
    long r=S; t[r++]=0; t[r++]=1; t[r++]=1; t[r++]=1; for(int i=5;i<c;i++){ long d=atol(v[i]); long z= i==5? 5*d+3 : 5*d+4; r+=z; t[r++]=1; } hi=r; }
  else if(!strcmp(v[3],"x1u")){ unsigned long long Xn=strtoull(v[4],0,10); int bl=0; while(bl<64 && (Xn>>bl)) bl++; long A=1+bl; long st0=S-2*A; for(long i=st0;i<S;i++) t[i]=1; lo=st0; long r=S; t[r++]=0; t[r++]=1; t[r++]=1; t[r++]=1;
    long prevb=-1; for(int i=0;i<bl;i++) if(Xn>>i&1){ long d=i-prevb-1; prevb=i; r+=5*d+4; t[r++]=1; } hi=r; }
  else { long A=atol(v[4]); long st0=S-2*A; for(long i=st0;i<S;i++) t[i]=1; lo=st0; long r=S; t[r++]=0; t[r++]=1; t[r++]=1; t[r++]=1; for(int i=5;i<c;i++){ long d=atol(v[i]); r+=5*d+4; t[r++]=1; } hi=r; }
  int st=1, prev=-1; int nocl=getenv("NOCLASS")!=0; int printed=0; int sawother=0; long long firstother=-1, firstx1=-1, backN=-1; long nx1=0;
  for(long long i=0;i<MAX;i++){ int x=t[p];
    if(!nocl && st==1 && x==0 && prev!=0){ int cl=classify(p);
      if(cl==3){ nx1++; if(firstx1<0) firstx1=i; }
      if(cl==0){ if(firstother<0) firstother=i; sawother=1; }
      if(firstx1>=0 && printed<PR && !quiet){ printed++; printf("%lld %s: ",i, cl==3?"X1":"other"); rle(p,st); }
      if(cl==1 && sawother && backN<0){ backN=i; if(getenv("STOPN")){ printf("BACK TO N at %lld (first X1 %lld)\n",i,firstx1); if(!quiet) rle(p,st); return 0; } if(!quiet){ printf("%lld back to N: ",i); rle(p,st);} }
    }
    if(H[st][x]){ printf("HALT at %lld (first X1 %lld, first other %lld, back to N %lld)\n",i,firstx1,firstother,backN); return 0; }
    prev=st; t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi)hi=p;
    if(p<10||p>2*S-10){ printf("TAPE LIMIT at %lld (first X1 %lld, first other %lld, back to N %lld)\n",i,firstx1,firstother,backN); return 0; }
  }
  printf("no halt in %lld (first X1 %lld, first other %lld, back to N %lld)\n",MAX,firstx1,firstother,backN); return 0; }
