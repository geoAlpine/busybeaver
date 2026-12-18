/* macro T1: check that every sweep start -> next sweep start transition is one of the macro rules
   R2:  0 1^b [B0] 1^2 0^g            -> [B0] 1^(b+4) 0^(g-1)                       (g>=1)
   R3:  0 1^b [B0] 1^3 (0^4 1)^k 0^g  -> [B0] 1^(b+3) 0^(5k+5) 1 0^(g-5)           (g>=5)
   XE:  1^a [B0] 1^(2s+4) 0^g         -> 1^(a+2) (01)^s [B0] 1^3 0^(g-1)            (s>=0, g>=1)
   XO:  1^a [B0] 1^(2s+5) (0^4 1)^k 0^g -> 1^(a+2) (01)^s [B0] 1^2 0^(5k+5) 1 0^(g-5) (g>=5)
   MT:  1^a [B0] 1^(2s+3) (0^4 1)^k 0^3 1 -> 1^(a+2) (01)^s [B0] 1^(5k+5)        (guess)
   (blank end of tape counts as an infinite run of 0s.)  Prints counts, first mismatch. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int W[6][2],M[6][2],X[6][2],H[6][2];
#define S (1L<<24)
static unsigned char t[2*S], pr[2*S];
static long lo,hi;
int main(int c,char**v){ const char*s="1RB0RF_1RC1LB_1LD1RE_1LB0LD_1RF0RC_1RA---";
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 long long T1=atoll(v[1]); long long T0=c>2?atoll(v[2]):0;
 long p=S; int st=0; lo=S; hi=S; int prevst=-1; long pp=-1; long long cnt[6]={0}; long long nev=0;
 for(long long i=0;i<T1;i++){ int x=t[p];
  if(st==1 && x==0 && prevst!=0){
    if(pp>=0 && i>=T0){
      /* predict from pr at pp */
      memcpy(pr+lo-8, pr+lo-8, 0);
      long q=pp; int r=0; while(pr[q+1+r]) r++;
      long e=q+1+r; /* first gap cell */
      int rule=-1; long np=-1;
      if(r==2){ /* R2 */ long g=0; while(g<6 && !pr[e+g]) g++; long a=q-1; long b=0; while(pr[a]) {b++;a--;}
          if(g>=1 && b>=1){ rule=0; pr[q]=1; pr[e]=1; np=a; } }
      else if(r==3){ long u=e; long k=0; while(!pr[u]&&!pr[u+1]&&!pr[u+2]&&!pr[u+3]&&pr[u+4]) {u+=5;k++;} long g=0; while(g<6 && !pr[u+g] && u+g<=hi+10) g++;
          long a=q-1; long b=0; while(pr[a]){b++;a--;}
          if(g>=5 && b>=1){ rule=1; /* result: [B0 at a] 1^(b+3) 0^(5k+5) 1 */ long w=a+1; for(long z=0;z<b+3;z++) pr[w++]=1; for(long z=0;z<5*k+5;z++) pr[w++]=0; pr[w++]=1; np=a; }
          else if(g==3){ rule=-2; } }
      else if(r>=4 && r%2==0){ long g=0; while(g<6 && !pr[e+g]) g++; int sx=(r-4)/2;
          if(g>=1){ rule=2; long w=q; pr[w++]=1; pr[w++]=1; for(int z=0;z<sx;z++){pr[w++]=0;pr[w++]=1;} np=w; pr[w++]=0; pr[w++]=1; pr[w++]=1; pr[w++]=1; pr[w++]=0; /* g-1 zeros remain: we consumed 1 gap cell */ } }
      else if(r>=5 && r%2==1){ long u=e; long k=0; while(!pr[u]&&!pr[u+1]&&!pr[u+2]&&!pr[u+3]&&pr[u+4]) {u+=5;k++;} long g=0; while(g<6 && !pr[u+g] && u+g<=hi+10) g++; int sx=(r-5)/2;
          if(g>=5){ rule=3; long w=q; pr[w++]=1; pr[w++]=1; for(int z=0;z<sx;z++){pr[w++]=0;pr[w++]=1;} np=w; pr[w++]=0; pr[w++]=1; pr[w++]=1; for(long z=0;z<5*k+5;z++) pr[w++]=0; pr[w++]=1; }
          else if(g==3){ rule=4; int sx2=(r-3)/2; long w=q; pr[w++]=1; pr[w++]=1; for(int z=0;z<sx2-1;z++){pr[w++]=0;pr[w++]=1;} np=w; pr[w++]=0; for(long z=0;z<5*k+5;z++) pr[w++]=1; /* u+3 was the closing 1 */ } }
      if(r==3){ long u=e; long k=0; while(!pr[u]&&!pr[u+1]&&!pr[u+2]&&!pr[u+3]&&pr[u+4]) {u+=5;k++;} long g=0; while(g<6&&!pr[u+g]) g++; if(g==3 && rule<0){ rule=4; long w=q; pr[w++]=1; pr[w++]=1; np=w; pr[w++]=0; for(long z=0;z<5*k+5;z++) pr[w++]=1; } }
      int ok = rule>=0 && np==p; if(ok){ long a=lo-4,b=hi+4; for(long z=a;z<=b;z++) if(pr[z]!=t[z]){ok=0;break;} }
      if(!ok){ printf("MISMATCH at %lld rule %d r=%d (np-p=%ld)\n",i,rule,r,np-p); return 1; }
      cnt[rule]++; nev++;
    }
    memcpy(pr+lo-8,t+lo-8,hi-lo+17); pp=p;
  }
  if(H[st][x]){printf("halt\n");return 0;}
  prevst=st; t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi){hi=p;} if(lo<20||hi>2*S-20){printf("tape\n");return 1;}
 }
 printf("all %lld transitions ok: R2 %lld R3 %lld XE %lld XO %lld MT %lld\n",nev,cnt[0],cnt[1],cnt[2],cnt[3],cnt[4]); return 0; }
