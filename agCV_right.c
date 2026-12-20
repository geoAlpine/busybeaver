/* agCV_right.c (agent CV, 2026-12-20): check of the right-side lemmas of AGCV §2 on the F09 table.
 *   RZ2 : no cells (y,y+1,y+2) = 0 0 1 with y >= p+1 (strictly right of the head).
 *   R3  : no cells y..y+r+1 = 0 1^r 0 with y >= p+1 and r = 3 mod 4.
 *   R0  : a window 0 1^r 0 with y >= p+1, r = 0 mod 4, r >= 4, has only 0s to its right.
 * The checker looks for CREATIONS: at every left move writing 0 at p (the only steps that can make a new window strictly
 * right of the head, AGCV §2) it inspects the windows starting at p; RZ2 is also counted incrementally.
 * mode run  : blank tape, N steps (env START_STATE).
 * mode rand : T random configurations (random state, random tape of width 2*Wd around the head, blank outside) that satisfy
 *             RZ2, R3, R0 right of the head at every one of the first 6 configurations; each is run for N steps; a creation
 *             at a step >= 6 is a counterexample to the inductive step (the proof looks at most 5 steps back).
 * env FACTI=1: stop a run at the first B1 step whose left cell is 0 (fact (i) of AGCT Lemma R', which holds on the orbit
 *             as long as (K3) does; R3 and R0 use it, RZ2 does not).
 * usage: agCV_right run N | agCV_right rand T N Wd SEED */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char*SPEC="1RB1RA_1LC1LE_1RA1LD_0LB0LC_1LF0RE_1LB---";
static int Wt[6][2],Mv[6][2],Nx[6][2],H[6][2];
static long hi;
static int bad_from(unsigned char*tp,long y){ /* window starting at y (tp[y]==0): returns 1 RZ2, 2 R3, 3 R0 violation */
 if(tp[y]!=0) return 0; if(tp[y+1]==0&&tp[y+2]==1) return 1;
 long x=y+1; long r=0; while(tp[x]==1){r++;x++;} if(r==0) return 0; /* tp[x]==0 */
 if(r%4==3) return 2;
 if(r%4==0){ for(long u=x+1;u<=hi+2;u++) if(tp[u]) return 3; }
 return 0; }
static int okright(unsigned char*tp,long p){ for(long y=p+1;y<=hi;y++) if(tp[y]==0&&bad_from(tp,y)) return 0; return 1; }
int main(int c,char**v){
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=SPEC+7*f+3*b;if(t[0]=='-'){H[f][b]=1;continue;}Wt[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 if(!strcmp(v[1],"run")){ long long N=atoll(v[2]); long S=1L<<28; unsigned char*tp=calloc(2*S,1); long p=S; hi=p; int st=getenv("START_STATE")?getenv("START_STATE")[0]-'A':0;
  long long cr[4]={0}; long long i;
  for(i=0;i<N;i++){ int b=tp[p]; if(H[st][b]){printf("HALT\n");break;} int w=Wt[st][b]; tp[p]=w;
   if(Mv[st][b]<0&&w==0){ int k=bad_from(tp,p); if(k){ cr[k]++; if(cr[k]<4) printf("creation type %d at step %lld\n",k,i);} }
   p+=Mv[st][b]; if(p>hi)hi=p; st=Nx[st][b]; if(p<8||p>2*S-8){printf("OUT\n");return 1;} }
  printf("steps %lld creations RZ2 %lld R3 %lld R0 %lld; final right side ok=%d\n",i,cr[1],cr[2],cr[3],okright(tp,p)); return 0; }
 long T=atol(v[2]); long N=atol(v[3]); int Wd=atoi(v[4]); srand(atoi(v[5]));
 long S=1L<<16; unsigned char*tp=malloc(2*S); long long tested=0,cr[4]={0},early=0,fdrop=0; int FI=getenv("FACTI")?1:0;
 while(tested<T){ memset(tp,0,2*S); long p=S; for(long x=p-Wd;x<=p+Wd;x++) tp[x]=rand()%3?1:0; hi=p+Wd; int st=rand()%6;
  if(!okright(tp,p)) continue; tested++;
  for(long i=0;i<N;i++){ int b=tp[p]; if(H[st][b]) break; if(FI&&st==1&&b==1&&tp[p-1]==0){ fdrop++; break; } int w=Wt[st][b]; tp[p]=w;
   if(i<6){ p+=Mv[st][b]; if(p>hi)hi=p; st=Nx[st][b]; if(!okright(tp,p)){ early++; break; } continue; }
   if(Mv[st][b]<0&&w==0){ int k=bad_from(tp,p); if(k){ cr[k]++; if(cr[1]+cr[2]+cr[3]<6){ printf("creation type %d at step %ld\n",k,i);} } }
   p+=Mv[st][b]; if(p>hi)hi=p; st=Nx[st][b]; if(p<8||p>2*S-8) break; } }
 printf("tested %lld creations at step>=6: RZ2 %lld R3 %lld R0 %lld (runs dropped because the right side was bad at some step <= 6: %lld; runs stopped at a B1 step with a 0 on its left [env FACTI]: %lld)\n",tested,cr[1],cr[2],cr[3],early,fdrop); return 0; }
