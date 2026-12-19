/* agBH_kloc.c -- agent BH. A k-local over-approximation of the reachable configurations of machine #1 from blank.
 * Abstract configuration: (state q, window of 2r+1 cells centred on the head).  F = set of k-factors (k <= r+1).
 * Invariant (proved by induction on time, see AGBH §3): every k-factor of the real tape is in F, and the real
 * (state, window) is in W.  Step: write at the centre, add every k-factor of the new window to F, shift; the newly
 * visible cell may be 0 or 1 if the k-factor ending (or starting) at it is in F.  Iterated to a fixed point.
 * Then reports whether forbidden local events are in W:
 *   EV1: state E reading 0 with the next five cells 11111          (c1 turn with S starting 11)
 *   EV2: state B reading 1 with the next four cells 1111           (c2 chain with w starting 1)
 *   EV3: state B reading 1, left cell 1, next five cells 11000     (a1, n = 1, w = 10...)
 * Env R (radius), K (factor length).  Output: sizes, halting reachable (F reading 1), events. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W_[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M_[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
static int R,K,L; static unsigned char *Wset; static unsigned char Fset[1<<16];
/* window bit i = cell (head - R + i) */
#define IDX(q,w) (((long)(q)<<L)|(w))
static int factors_ok(unsigned w){ return 1; }
int main(void){ R=getenv("R")?atoi(getenv("R")):6; K=getenv("K")?atoi(getenv("K")):R+1; L=2*R+1;
  if(K>R+1||L>26){ puts("bad params"); return 1; }
  long NS=6L<<L; Wset=calloc(NS,1); unsigned KM=(1u<<K)-1;
  Wset[IDX(0,0)]=1; Fset[0]=1; long nW=1; int changed=1, sweeps=0; int halt=0;
  while(changed){ changed=0; sweeps++;
    for(long s=0;s<NS;s++) if(Wset[s]){ int q=s>>L; unsigned w=s&((1u<<L)-1); int r=(w>>R)&1;
      if(Nx[q][r]<0){ halt=1; continue; }
      unsigned w2 = r==W_[q][r] ? w : (w ^ (1u<<R));
      for(int i=0;i+K<=L;i++){ unsigned f=(w2>>i)&KM; if(!Fset[f]){ Fset[f]=1; changed=1; } }
      int q2=Nx[q][r];
      for(int c=0;c<2;c++){ unsigned w3; unsigned f;
        if(M_[q][r]>0){ w3=(w2>>1)|((unsigned)c<<(L-1)); f=(w3>>(L-K))&KM; }
        else { w3=((w2<<1)&((1u<<L)-1))|c; f=w3&KM; }
        if(!Fset[f]) continue;
        long s3=IDX(q2,w3); if(!Wset[s3]){ Wset[s3]=1; nW++; changed=1; } } } }
  int nF=0; for(unsigned f=0;f<=KM;f++) nF+=Fset[f];
  printf("R=%d K=%d sweeps %d |W| %ld |F| %d halt-reachable %d\n",R,K,sweeps,nW,nF,halt);
  long ev[4]={0};
  for(long s=0;s<NS;s++) if(Wset[s]){ int q=s>>L; unsigned w=s&((1u<<L)-1);
    #define C(i) ((w>>(R+(i)))&1)
    if(q==4 && C(0)==0 && C(1)&&C(2)&&C(3)&&C(4)&&C(5)) ev[1]++;
    if(q==1 && C(0)==1 && C(1)&&C(2)&&C(3)&&C(4)) ev[2]++;
    if(q==1 && C(-1)==1 && C(0)==1 && C(1)==1&&C(2)==1&&C(3)==0&&C(4)==0&&C(5)==0) ev[3]++; }
  printf("EV1 %ld  EV2 %ld  EV3 %ld\n",ev[1],ev[2],ev[3]);
  /* max run of 1s in F */
  int mr=0; for(unsigned f=0;f<=KM;f++) if(Fset[f]){ int run=0; for(int i=0;i<K;i++){ if((f>>i)&1){ run++; if(run>mr) mr=run; } else run=0; } }
  printf("max run of 1s inside F: %d\n",mr);
  return 0; }
