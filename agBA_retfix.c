/* agBA_retfix.c -- sound least-fixpoint over-approximation of excursion outcomes for machine #1, with the right tape
 * abstracted by a DFA read from the far end towards the head (class(v.w) = delta(class(w), v), class(0^inf) = k0, a state
 * with delta(k0,0) = k0).
 *
 * An excursion: the head enters cell 1 in state S with tape x = v.w (cells 1, 2..).  It ends at the first move to cell 0;
 * the outcome is (Y, class of the new x).  Proof of soundness (induction on the duration): the head at cell 1 performs the
 * "cell-1 process": in state q reading val, a left move ends the excursion with outcome (N(q,val), delta(class(w),W(q,val)));
 * a right move writes W(q,val) and starts a sub-excursion on w in state N(q,val), which is strictly shorter, so its outcome
 * (Y', class(w')) lies in exc(N(q,val), class(w)) by induction; the head is then at cell 1 in state Y' reading W(q,val).
 * Hence exc(S, K) := union over (k, v) with delta(k,v) = K, k reachable, of the outcomes of that process is a fixpoint
 * containing every real outcome.  Halts (F1) are dropped (reported separately as HALT reachable).
 *
 * DFA modes: PREFIX=n : class = first n cells of the tape (2^n states, k0 = 0^n).
 * Output: for each entering state S, the union over all reachable K of the return states; with REL=1 per class.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static int NK; static int *dl; /* dl[k*2+v] */
static unsigned char *ex; /* ex[(S*NK+K)*6*NK... ] too big; use bitsets: ex[S][K] = bitset over (Y,K') */
static unsigned long long **exb; static int WORDS;
#define BIT(S,K,Y,K2) ((exb[(S)*NK+(K)][((Y)*NK+(K2))>>6]>>(((Y)*NK+(K2))&63))&1)
static int setbit(int S,int K,int Y,int K2){ unsigned long long *p=&exb[S*NK+K][(Y*NK+K2)>>6]; unsigned long long m=1ULL<<((Y*NK+K2)&63); if(*p&m) return 0; *p|=m; return 1; }
static char *reach; static long halts;
int main(void){
  int n=atoi(getenv("PREFIX")?getenv("PREFIX"):"4");
  NK=1<<n; dl=malloc(sizeof(int)*NK*2);
  for(int k=0;k<NK;k++) for(int v=0;v<2;v++) dl[k*2+v]=((v<<(n-1))|(k>>1))&(NK-1); /* class bits: bit n-1 = cell 1 */
  if(n==0){ NK=1; dl[0]=dl[1]=0; }
  reach=calloc(NK,1); { int st[1<<20],sp=0; reach[0]=1; st[sp++]=0; while(sp){int k=st[--sp]; for(int v=0;v<2;v++){int k2=dl[k*2+v]; if(!reach[k2]){reach[k2]=1;st[sp++]=k2;}}} }
  WORDS=(6*NK+63)/64; exb=malloc(sizeof(void*)*6*NK); for(int i=0;i<6*NK;i++) exb[i]=calloc(WORDS,8);
  /* process states: (q, val, kcur) */
  int PS=6*2*NK; char *seen=malloc(PS); int *queue=malloc(sizeof(int)*PS);
  int changed=1, iter=0;
  while(changed){ changed=0; iter++;
    for(int S=0;S<6;S++){ if(S==2||S==5) continue; /* C, F are never entered by a right move */
      for(int k=0;k<NK;k++) if(reach[k]) for(int v=0;v<2;v++){
        int K=dl[k*2+v];
        memset(seen,0,PS); int qh=0,qt=0; int s0=(S*2+v)*NK+k; seen[s0]=1; queue[qt++]=s0;
        while(qh<qt){ int e=queue[qh++]; int kc=e%NK; int qv=e/NK; int q=qv/2, val=qv%2;
          if(Nx[q][val]<0){ halts++; continue; }
          int w=W[q][val], nq=Nx[q][val];
          if(M[q][val]<0){ if(setbit(S,K,nq,dl[kc*2+w])) changed=1; continue; }
          for(int Y=0;Y<6;Y++) for(int K2=0;K2<NK;K2++) if(BIT(nq,kc,Y,K2)){ int e2=(Y*2+w)*NK+K2; if(!seen[e2]){seen[e2]=1;queue[qt++]=e2;} }
        }
      } }
  }
  printf("PREFIX=%d classes=%d iterations=%d\n",n,NK,iter);
  for(int S=0;S<6;S++){ if(S==2||S==5) continue; int ys[6]={0};
    for(int K=0;K<NK;K++) if(reach[K]) for(int Y=0;Y<6;Y++) for(int K2=0;K2<NK;K2++) if(BIT(S,K,Y,K2)) ys[Y]=1;
    printf("  entered %c: returns {",'A'+S); for(int Y=0;Y<6;Y++) if(ys[Y]) printf(" %c","ABCDEF"[Y]); printf(" }\n"); }
  if(getenv("REL")) for(int S=0;S<6;S++){ if(S==2||S==5) continue; for(int K=0;K<NK;K++){ printf("  %c K=",'A'+S); for(int i=n-1;i>=0;i--) putchar('0'+((K>>i)&1)); printf(" :");
      for(int Y=0;Y<6;Y++){ int any=0; for(int K2=0;K2<NK;K2++) if(BIT(S,K,Y,K2)) any=1; if(any) printf(" %c","ABCDEF"[Y]); } printf("\n"); } }
  return 0;
}
