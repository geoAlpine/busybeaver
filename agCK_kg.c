/* agCK_kg SPEC K T NTR MAXLEN TR_STEPS SEED RECSTATE SUFFIX : collect left/right K-windows next to the head at every step.
 * Runs: blank tape for T steps; then NTR random starts "random x11 digits + SUFFIX, head in RECSTATE on blank" for TR_STEPS each.
 * Output lines: "L <w>" / "R <w>": w = up to K cells adjacent to the head (L: far end first, '^' marks the blank left end;
 * R: near end first, '$' marks the blank right end).  Deduplicated with a hash table. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64;
static int W[6][2],Mv[6][2],Nx[6][2],H[6][2];
static u64 *ht; static size_t hc=1<<24;
static int ins(u64 k){size_t h=(k*0x9E3779B97F4A7C15ULL>>17)&(hc-1);while(ht[h]){if(ht[h]==k)return 0;h=(h+1)&(hc-1);}ht[h]=k;return 1;}
static int K;
static void emit(int side,int len,int anch,u64 bits){u64 k=((u64)side<<62)|((u64)anch<<61)|((u64)len<<54)|bits|(1ULL<<60); if(!ins(k))return;
 putchar(side?'R':'L');putchar(' '); if(!side){ if(anch)putchar('^'); for(int i=len-1;i>=0;i--)putchar('0'+((bits>>i)&1)); }
 else { for(int i=0;i<len;i++)putchar('0'+((bits>>i)&1)); if(anch)putchar('$'); } putchar('\n');}
static unsigned char *tp; static long S;
static void run(long p,int st,long long steps,long lo1,long hi1){
 for(long long i=0;i<steps;i++){
  /* left window cells p-K..p-1 */
  long a=p-K; int anch=0; if(a<=lo1){anch=1;a=lo1; if(a>p)a=p;} u64 bits=0;int len=0; for(long u=a;u<p;u++){bits=(bits<<1)|tp[u];len++;}
  if(lo1>p-1){len=0;bits=0;anch=1;}
  emit(0,len,anch,bits);
  { u64 k2=(3ULL<<62)|((u64)anch<<61)|((u64)len<<54)|((u64)(st*2+tp[p])<<40)|bits; if(ins(k2)){ printf("S %c%d ",'A'+st,tp[p]); if(anch)putchar('^'); for(int i=len-1;i>=0;i--)putchar('0'+((bits>>i)&1)); putchar('\n');} }
  long b=p+K; anch=0; if(b>=hi1){anch=1;b=hi1; if(b<p)b=p;} bits=0;len=0; for(long u=p+1;u<=b;u++){bits|=(u64)tp[u]<<len;len++;}
  if(hi1<p+1){len=0;bits=0;anch=1;}
  emit(1,len,anch,bits);
  int x=tp[p]; if(H[st][x]){fprintf(stderr,"HALT\n");return;}
  tp[p]=W[st][x]; if(tp[p]){if(p<lo1)lo1=p;if(p>hi1)hi1=p;} else { if(p==lo1&&lo1<=hi1){while(lo1<=hi1&&!tp[lo1])lo1++;} if(p==hi1&&hi1>=lo1){while(hi1>=lo1&&!tp[hi1])hi1--;} if(lo1>hi1){lo1=S*3;hi1=-1;} }
  p+=Mv[st][x]; st=Nx[st][x]; if(p<100||p>2*S-100){fprintf(stderr,"OOB\n");return;}
 }}
int main(int c,char**v){const char*s=v[1];K=atoi(v[2]);long long T=atoll(v[3]);int ntr=atoi(v[4]),ml=atoi(v[5]);long long ts=atoll(v[6]);srand(atoi(v[7]));int rq=v[8][0]-'A';const char*sf=v[9];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}W[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 ht=calloc(hc,8); S=1L<<25; tp=calloc(2*S,1);
 if(T) run(S,0,T,S*3,-1);
 for(int tr=0;tr<ntr;tr++){memset(tp,0,2*S);int n=1+rand()%ml;long r=S;for(int k=0;k<n;k++){tp[r++]=rand()&1;tp[r++]=1;tp[r++]=1;}for(int k=0;sf[k];k++)tp[r++]=sf[k]-'0';
  long lo1=S*3,hi1=-1;for(long u=S-5;u<r+5;u++)if(tp[u]){if(u<lo1)lo1=u;if(u>hi1)hi1=u;} run(r,rq,ts,lo1,hi1);}
}
