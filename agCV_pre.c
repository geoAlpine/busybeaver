/* agCV_pre.c (agent CV, 2026-12-20): precursor events of non-standard KK0 steps (AGCV §1), F09 table.
 *   KK0  : C reads 0 at p with (p-2,p-1)=(1,0).  standard iff cells p+1..p+4 = 1 0 1 0 (Theorem S of AGCT).
 *   PA   : B reads 0 at q with cells q-6..q-1 = 1 0 0 0 0 1            (walk of length 1 ending with D on a 0-run of length 4)
 *   PC   : B reads 0 at q with cells q-k-3..q-1 = 1 0 0 1^k, k even >= 2 (walk ending with C on a 0-run of length 2)
 *   PB   : A reads 0 at e with cells e+1..e+4 = 1 1 1 0                 (E erases exactly 4 cells after A0, B1)
 *   K    : C reads 1 at p with (p-2,p-1)=(1,0).
 * Mode RUN: one machine run (blank tape, START_STATE) for N steps; prints every event of these kinds (first MAXP of each).
 * Mode ENUM: AGCT's C-configuration family (see agCT_enum.c) with LP/WP; for each start runs until the first non-standard KK0,
 *   K event or halt (LIMIT steps) and checks that the first non-standard KK0 comes exactly at the step predicted by a precursor
 *   (PA: 4 steps later, PB: 9, PC: k+1), and that every precursor is followed by its predicted non-standard KK0 (else 'mismatch'); counts precursor types.
 * usage: agCV_pre run N MAXP      |  agCV_pre enum NL NW LIMIT LP WP ZMODE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*SPEC="1RB1RA_1LC1LE_1RA1LD_0LB0LC_1LF0RE_1LB---";
static int Wt[6][2],Mv[6][2],Nx[6][2],H[6][2];
static long pdelay;
static int pre(unsigned char*tp,long p,int st){ /* 0 none, 1 PA, 2 PB, 3 PC; sets pdelay = steps until the predicted KK0 */
 int b=tp[p];
 if(st==1&&b==0){ if(tp[p-1]==1&&tp[p-2]==0&&tp[p-3]==0&&tp[p-4]==0&&tp[p-5]==0&&tp[p-6]==1){ pdelay=4; return 1;}
   long x=p-1; int k=0; while(tp[x]==1&&k<100000){k++;x--;} if(k>=2&&k%2==0&&tp[x]==0&&tp[x-1]==0&&tp[x-2]==1){ pdelay=k+1; return 3;} }
 if(st==0&&b==0&&tp[p+1]==1&&tp[p+2]==1&&tp[p+3]==1&&tp[p+4]==0){ pdelay=9; return 2;}
 return 0; }
static int kk(unsigned char*tp,long p,int st){ /* 0 none, 1 std KK0, 2 nonstd KK0, 3 K */
 if(st!=2||tp[p-2]!=1||tp[p-1]!=0) return 0; if(tp[p]==1) return 3;
 return (tp[p+1]==1&&tp[p+2]==0&&tp[p+3]==1&&tp[p+4]==0)?1:2; }
static int lp_ok(int len,unsigned v,int LP){
 if(len==0) return 1; if(!(v&1)) return 0; if(LP==3) return 1;
 for(int i=1;i+1<len;i++) if(((v>>(i-1))&1)&&!((v>>i)&1)&&((v>>(i+1))&1)) return 0;
 if(len>=2&&((v>>(len-2))&1)&&!((v>>(len-1))&1)) return 0;
 if(LP==0) return 1;
 { int k=0; while(k<len&&!((v>>(len-1-k))&1)) k++; if(k%4!=0) return 0; }
 int i=0; int runidx=0; while(i<len){ int b=(v>>i)&1; int j=i; while(j<len&&(((v>>j)&1)==b)) j++; int r=j-i;
   if(b==0&&j<len&&r%4!=3) return 0; if(LP>=2&&b==1&&runidx==0&&r!=2) return 0; if(LP==4&&b==1&&runidx>0&&r%4!=1) return 0; runidx++; i=j; }
 return 1; }
static int w_ok(int len,unsigned w,int WP){ if(WP) return 1; int i=0; while(i<len){ if((w>>i)&1){int j=i;while(j<len&&((w>>j)&1))j++; if((j-i)&1) return 0; i=j;} else i++; } return 1; }
int main(int c,char**v){
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=SPEC+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}Wt[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 const char*nm[4]={"-","PA","PB","PC"};
 if(!strcmp(v[1],"run")){ long long N=atoll(v[2]); int MX=atoi(v[3]); long S=1L<<27; unsigned char*tp=calloc(2*S,1); long p=S;
  int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0; long long cnt[8]={0};
  for(long long i=0;i<N;i++){ int q=pre(tp,p,st), k=kk(tp,p,st);
   if(q){cnt[q]++; if(cnt[q]<=MX) printf("%s at step %lld\n",nm[q],i);}
   if(k){cnt[3+k]++; if(k>=2&&cnt[3+k]<=MX) printf("%s at step %lld\n",k==2?"NONSTD_KK0":"K",i);}
   int b=tp[p]; if(H[st][b]){printf("HALT %lld\n",i);break;} tp[p]=Wt[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
  printf("steps %lld PA %lld PB %lld PC %lld stdKK0 %lld nonstdKK0 %lld K %lld\n",N,cnt[1],cnt[2],cnt[3],cnt[4],cnt[5],cnt[6]); return 0; }
 int NL=atoi(v[2]),NW=atoi(v[3]); long LIMIT=atol(v[4]); int LP=atoi(v[5]),WP=atoi(v[6]),ZM=atoi(v[7]);
 long S=1L<<20; unsigned char*tp=malloc(2*S); long long tested=0,ty[4]={0},kfirst=0,halts=0,clean=0,mism=0,stdcnt=0; int shown=0;
 for(int tot=0;tot<=NL+NW;tot++) for(int ll=0;ll<=NL&&ll<=tot;ll++){ int wl=tot-ll; if(wl>NW) continue;
  for(unsigned lv=0;lv<(1u<<ll);lv++){ if(!lp_ok(ll,lv,LP)) continue;
   for(unsigned wv=0;wv<(1u<<wl);wv++){ if(!w_ok(wl,wv,WP)) continue;
    for(int z=0;z<2;z++){ if(ZM==0&&z) continue; if(ZM==1&&!z) continue;
     memset(tp,0,2*S); long base=S-ll; for(int i=0;i<ll;i++) tp[base+i]=(lv>>i)&1; long p=S; long x=p+1+z;
     for(int i=0;i<wl;i++){tp[x++]=1; tp[x++]=(wv>>i)&1;} tp[x++]=1; tp[x++]=1;
     int st=2; tested++; long t; int lastq=0; long due=-1; int res=0;
     for(t=0;t<LIMIT;t++){ int q=pre(tp,p,st), k=kk(tp,p,st);
       if(q){ if(due>=0) mism++; lastq=q; due=t+pdelay; }
       if(k==1) stdcnt++;
       if(k==3){res=3;break;}
       if(k==2){ res=2; if(due!=t){ mism++; lastq=0; } break; }
       if(due>=0&&t>=due){ mism++; due=-1; }
       int b=tp[p]; if(H[st][b]){res=4;break;} tp[p]=Wt[st][b]; p+=Mv[st][b]; st=Nx[st][b]; if(p<8||p>2*S-8){res=5;break;} }
     if(res==2){ ty[lastq]++; }
     else if(res==3) kfirst++; else if(res==4) halts++; else clean++;
     if(res==2&&(shown<10||(!lastq&&shown<25))){shown++; printf("NONSTD at %ld after %s: L=",t,lastq?nm[lastq]:"none"); for(int i=0;i<ll;i++)putchar('0'+((lv>>i)&1)); printf(" Z=%d W=",z); for(int i=0;i<wl;i++)putchar(((wv>>i)&1)?'1':'.'); printf("\n");}
 }}}}
 printf("tested %lld nonstd-first: PA %lld PB %lld PC %lld unexplained %lld | K-first %lld halt-first %lld clean %lld | mismatches %lld stdKK0 %lld\n",tested,ty[1],ty[2],ty[3],ty[0],kfirst,halts,clean,mism,stdcnt); return 0; }
