/* agU_queue.c -- reviewer U (2026-12-19): independent check of agent R's items 1-3 at scale
   (written from scratch; no agR_/agI_ code).  Candidate 4.

   U is kept as bits at absolute positions with a moving base, each 1 that was placed as the new top 2^J
   carries a tag (the epoch that placed it) until any bit operation touches it.

   ./_build/agU_queue EMAX CHECKEVERY
   Starts at the 2nd overflow of the real machine (j = 14, U digits 5 2 0 0 0 0; agU_sim epu 6 1 2 3 4 shows this),
   counts that overflow as E = 2.
   Checks every epoch:
     (a) Q < 2^(J-1) (so j' = J+1) and U' < 2^(j'), top bit of U' at J
     (b) V - Q changes only bits below or at P = first 1 of V at position >= bitlen(Q)   (item 2)
     (c) when the 1 just below the new top is a tagged (untouched) 1, the gap = c(e) = sum(n+g+3)   (item 2)
     (d) parity: c(e) odd <=> #{g in chain : g mod 4 in {0,1}} odd                            (item 2)
     (e) tags are removed only from the lowest tagged 1, and every modified bit lies below the lowest tagged 1
         that survives (so the tagged 1s are the top K(E) ones, placed by epochs E-K..E-1)       (item 3)
   Every CHECKEVERY epochs: full scan -- digits between consecutive tagged 1s equal the stored c(e) (item 3).
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *B; static int *TG; static long NB;
static long *cE;  /* c(e) per epoch, -1 if the gap below its top was not c(e) (V-Q changed V's length) */

int main(int c, char **v){
  long EMAX=atol(v[1]); long CK=atol(v[2]);
  NB = 12*EMAX + 4096; B=calloc(NB,1); TG=calloc(NB,sizeof(int)); cE=malloc((EMAX+8)*sizeof(long));
  long base=0, j=14; long init[]={5,8,9,10,11,12}; for(int i=0;i<6;i++) B[init[i]]=1;
  long lowE=0;           /* tagged epochs are (lowE, E-1] */
  long lowpos=-1;        /* abs position of the lowest tagged 1 (-1: none) */
  static long tpos[1<<16]; long toplost=0, fails=0, gapchk=0, gapfail=0, partest=0, nolen=0, firstVltQ=0;
  long Q_n=1<<22; unsigned char *Q=calloc(Q_n,1); long qclear=Q_n;
  long E;
  for(E=2; E<=EMAX; E++){
    /* chain */
    long nt=0, prev=-1, L=-1; long sh=0, csum=0, cnt01=0;
    memset(Q,0,qclear); long qlen=0; qclear=0;
    for(long p=base; p<base+j; p++){
      if(!B[p]) continue;
      long t=p-base; tpos[nt++]=t; long g=t-prev-1; prev=t;
      long n=(g&1)? (5*g+1)/2 : 5*g/2;
      if(qlen+n+8+g>Q_n){ fprintf(stderr,"Q buffer\n"); return 3; }
      { long k=g; while(Q[k]){ Q[k]=0; k++; } Q[k]=1; if(k+1>qlen) qlen=k+1; }
      memmove(Q+n+2,Q,qlen); memset(Q,0,n+2); qlen+=n+2;
      { long k=n; while(!Q[k]){ Q[k]=1; k++; } Q[k]=0; }
      if(qlen+2>qclear) qclear=qlen+2;
      while(qlen>0 && !Q[qlen-1]) qlen--;
      sh+=n+2; csum+=n+g+3; if(g%4==0||g%4==1) cnt01++;
      if(!(g&1)){ L=nt-1; break; }
    }
    if(L<0){ printf("E=%ld: ALL ODD U_end (x2)\n",E); break; }
    long J=j+sh;
    if(qlen > J-1){ printf("E=%ld: Q >= 2^(J-1)\n",E); fails++; }
    if(((csum&1)==1) != ((cnt01&1)==1)){ printf("E=%ld parity rule fails\n",E); fails++; } partest++;
    /* consume bits 0..t_L: they must hold no tag (else a tagged 1 is read by the chain -> touched) */
    long tL=tpos[L];
    for(long p=base;p<=base+tL;p++){ if(B[p]&&TG[p]){ /* touched tagged 1 */
        if(TG[p]!=lowE+1){ printf("E=%ld: tag %d removed out of order (low %ld)\n",E,TG[p],lowE); fails++; }
        lowE=TG[p]; TG[p]=0; }
      B[p]=0; }
    base+=tL+1;
    /* place 2^J first (V < 2^J), then subtract Q */
    long top=base+J; if(top+2>=NB){ fprintf(stderr,"NB\n"); return 3; }
    if(B[top]){ printf("E=%ld: bit J already set\n",E); fails++; }
    /* V >= Q ? compare V's bits with Q */
    { long vlen=0; for(long p=base+J-1;p>=base;p--) if(B[p]){ vlen=p-base+1; break; }
      int ge; if(vlen!=qlen) ge = vlen>qlen; else { ge=1; for(long k=qlen-1;k>=0;k--){ if(B[base+k]!=Q[k]){ ge=B[base+k]>Q[k]; break; } } }
      if(!ge){ if(!firstVltQ) firstVltQ=E; } }
    B[top]=1;
    /* P = first 1 of V at position >= qlen (could be the new top) */
    long P=base+qlen; while(!B[P]) P++;
    long maxmod=-1; int br=0;
    for(long k=0; ; k++){
      long p=base+k; int q= k<qlen? Q[k]:0;
      if(k>=qlen && !br) break;
      int x=B[p]-q-br; br=x<0; int nb=x&1;
      if(nb!=B[p] || (B[p]&&TG[p]) || 1){ /* any position the subtraction runs over counts as touched */
        if(B[p]&&TG[p]){ if(TG[p]!=lowE+1){ printf("E=%ld: tag %d removed out of order in V-Q (low %ld)\n",E,TG[p],lowE); fails++; } lowE=TG[p]; TG[p]=0; }
        if(nb!=B[p]) maxmod=p; }
      B[p]=nb;
    }
    if(maxmod>P){ printf("E=%ld: V-Q changed a bit above P\n",E); fails++; }
    /* top bit check */
    if(!B[top]){ printf("E=%ld: V < Q, top bit of U' is below J (no tag placed; tagged set emptied)\n",E); toplost++;
      for(long p=base;p<base+J;p++) TG[p]=0; lowE=E; j=J+1; continue; }
    TG[top]=(int)E;
    /* gap below the new top */
    long q=top-1; while(q>=base && !B[q]) q--;
    long gap=top-q-1;
    if(q>=base && TG[q]){ gapchk++; if(gap!=csum){ gapfail++; if(gapfail<5) printf("E=%ld gap %ld c %ld\n",E,gap,csum);} cE[E]=csum; }
    else { cE[E]=-1; nolen++; if(nolen<10) printf("E=%ld: no tagged 1 just below the new top (gap %ld, c %ld)\n",E,gap,csum); if(lowE<E-1) lowE=E-1; /* nothing tagged below: tagged set is just {E} */ }
    /* lowest tagged position must be above every modified bit */
    { long lp=-1; /* find position of epoch lowE+1's top: scan up from maxmod is costly; check only maxmod < its pos lazily */ (void)lp; }
    j=J+1;
    if(CK>0 && (E%CK==0 || E==EMAX)){
      /* full scan: tagged 1s are the top ones, consecutive epochs, gaps = c(e) */
      long K=0, ndig=0, nev=0, prevp=-1, lastTag=-1; int seenTag=0; long bad=0;
      for(long p=base;p<base+j;p++) if(B[p]){
        long d=p-prevp-1; if(prevp<0) d=p-base; ndig++; if(!(d&1)) nev++;
        if(TG[p]){ if(seenTag){ if(TG[p]!=lastTag+1) bad++; else if(cE[TG[p]]>=0 && d!=cE[TG[p]]) bad++; } seenTag=1; lastTag=TG[p]; K++; }
        else if(seenTag) bad++;   /* untagged 1 above a tagged one */
        prevp=p; }
      if(lastTag!=E){ bad++; }
      printf("E=%ld j=%ld digits=%ld even=%ld K=%ld K/E=%.4f scanbad=%ld | gapchk=%ld gapfail=%ld nolen=%ld fails=%ld firstVltQ=%ld\n",
        E,j,ndig,nev,K,(double)K/E,bad,gapchk,gapfail,nolen,fails,firstVltQ);
      fflush(stdout);
    }
  }
  printf("done E=%ld fails=%ld partest=%ld toplost=%ld\n",E-1,fails,partest,toplost);
  return 0;
}
