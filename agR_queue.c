/* agR_queue.c (agent R, 2026-12-19): candidate 4 epoch map as a digit queue, pushed far.
   Overflow state (U, j): U = U_end (< 2^j), j = the left length at the overflow.
   Map (CAND4_REDUCTION §3, rewritten):
     digits g_0, g_1, ... of U from the bottom (g_0 = v2(U), g_i = gap between consecutive 1-bits);
     L = first index with g_L even (none: ALL ODD -> (x2));
     Q = 0, sh = 0; for l = 0..L: n = g odd ? (5g+1)/2 : 5g/2;  Q = (Q + 2^g) 2^(n+2) - 2^n;  sh += n+2;
     V = U >> (t_L + 1);   U' = V + 2^(j+sh) - Q;   j' = bitlen(2^(j+sh) - Q - 1) + 1.
   (Derivation: S = T+1 obeys S <- (S - 2^g) 2^(n+2) + 2^n from S = 2^j; S_final = 2^(j+sh) - Q; U_s' = V+1, T_s' = S_final-1.)
   Bits: byte array with a moving base. Even-digit counts kept incrementally (local recount), full recount every R epochs.
   usage: agR_queue E [PRINTEVERY] [FULLEVERY] [check]   ("check": print the agI_epoch-style line for every epoch) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char *b; static long NB, base, top; /* U bits b[base..top], b[top]=1 */
static long j;
static long ndig, neven;
static long off=0; /* virtual position = off + array index */
static void need(long rel){ if(base+rel+8<NB) return; long len=top-base+1; memmove(b,b+base,len); memset(b+len,0,NB-len); off+=base; top-=base; base=0; if(rel+8>=NB){ fprintf(stderr,"buffer too small\n"); exit(1);} }
/* count digits/evens over 1-bits at abs positions in [base, upto] */
static void count(long upto, long *nd, long *ne){ long prev=base-1; *nd=0; *ne=0; for(long p=base;p<=upto;p++) if(b[p]){ long g=p-prev-1; (*nd)++; if(g%2==0)(*ne)++; prev=p; } }
int main(int c,char**v){ long E=atol(v[1]); long PE=c>2?atol(v[2]):10000; long FE=c>3?atol(v[3]):100000; int chk=c>4&&!strcmp(v[4],"check"); long dumpA=getenv("DUMPA")?atol(getenv("DUMPA")):0, dumpB=getenv("DUMPB")?atol(getenv("DUMPB")):0;
  NB=1L<<30; b=calloc(NB,1);
  /* epoch 2 start: T bits {2,3,4,8..12}, U bits {2}; U_end = U+T, j = bitlen(T)+1 */
  { long T=(1<<2)|(1<<3)|(1<<4); for(int i=8;i<=12;i++) T|=1L<<i; long U=4; long Ue=U+T; j=13+1; base=0; top=-1; for(int i=0;i<40;i++) if(Ue>>i&1){ b[i]=1; top=i; } }
  count(top,&ndig,&neven);
  static long hd[64], hL[256], hnew[64][2]; long maxL=0, maxd=0; long minEvenAfter=1L<<60, minEvenAt=0; double minfrac=1; long minfracAt=0;
  static long gq[1<<16]; static unsigned char qb[1<<16];
  long fallback=0, fullbad=0; long oddrun=0, maxoddrun=0, maxoddrunAt=0; static long *topv; topv=malloc(sizeof(long)*(E+8)); long ntopv=0; static long hage[21]; long nprov=0, nnotop=0; long maxqrun=0; long touchV=-1; long cfbad=0;
  long hsecond[64]={0}; /* number of odd digits between the 1st and 2nd even digit */
  for(long e=2;e<E;e++){
    /* read digits */
    long p=base, prev=base-1; int L=-1; int nl=0; long tL=0;
    for(;;){ while(p<=top && !b[p]) p++; if(p>top) break; long g=p-prev-1; gq[nl++]=g; prev=p; p++; if(g%2==0){ L=nl-1; tL=prev-base; break; } if(nl>=(1<<16)-1){fprintf(stderr,"chain too long\n");return 1;} }
    if(L<0){ printf("epoch %ld: ALL DIGITS ODD, j=%ld digits=%d\n",e,j,nl); return 0; }
    { long vp=off+prev; long lo2=0,hi2=ntopv-1; long f=-1; while(lo2<=hi2){ long m=(lo2+hi2)/2; if(topv[m]==vp){f=m;break;} if(topv[m]<vp) lo2=m+1; else hi2=m-1; } if(f>=0){ nprov++; long born=f+2; int bk=(int)(20.0*born/e); if(bk>20)bk=20; hage[bk]++; } else nnotop++; }
    long d=gq[0]; if(d>maxd) maxd=d; if(d<64) hd[d]++; if(L+1>maxL) maxL=L+1; if(L<256) hL[L]++;
    /* odd digits between 1st and 2nd even (how close the rest is to all odd) */
    { long pp=p, pr=prev; long k=0; int found=0; while(1){ while(pp<=top && !b[pp]) pp++; if(pp>top) break; long g=pp-pr-1; pr=pp; pp++; if(g%2==0){found=1;break;} k++; if(k>60) break; } if(!found && k<=60) { /* only one even digit in U */ } hsecond[k<63?k:63]++; }
    /* Q, sh */
    long qn=0, sh=0; memset(qb,0,sizeof qb);
    for(int l=0;l<=L;l++){ long g=gq[l]; long n= g%2? (5*g+1)/2 : 5*g/2;
      /* Q += 2^g */ long i=g; while(i<qn && qb[i]){ qb[i]=0; i++; } qb[i]=1; if(i+1>qn) qn=i+1;
      /* Q <<= n+2 */ if(qn+n+2>=(1<<16)){fprintf(stderr,"Q too long\n");return 1;} memmove(qb+n+2,qb,qn); memset(qb,0,n+2); qn+=n+2;
      /* Q -= 2^n */ i=n; while(!qb[i]){ qb[i]=1; i++; } qb[i]=0; while(qn>0&&!qb[qn-1]) qn--;
      sh+=n+2; }
    ndig-= nl; neven-=1;
    base += tL+1;            /* V */
    long vlen = top>=base? top-base+1 : 0;
    long newtop_rel = j+sh;  /* top bit of U' (relative) */
    need(newtop_rel+2);
    if(vlen > qn+1){
      /* V - Q locally. region: up to P = first 1 of V at rel >= qn, anchor A = next 1 above P */
      long P=base+qn; while(!b[P]) P++; long A=P+1; while(A<=top && !b[A]) A++; if(off+P>touchV) touchV=off+P;
      if(A>top){ fallback++; goto full; }
      long nd0,ne0; count(A,&nd0,&ne0);
      long br=0; for(long i=0;i<=P-base;i++){ int x=b[base+i]-(i<qn?qb[i]:0)-br; br= x<0; b[base+i]= x&1; } if(br){fprintf(stderr,"borrow escaped\n");return 1;}
      long nd1,ne1; count(A,&nd1,&ne1); ndig+=nd1-nd0; neven+=ne1-ne0;
      /* new top bit */
      long ot=top; b[base+newtop_rel]=1; top=base+newtop_rel; long gnew=top-ot-1; { long cf=0; for(int l=0;l<=L;l++){ long gg=gq[l]; long nn= gg%2? (5*gg+1)/2 : 5*gg/2; cf+=nn+gg+3; } if(cf!=gnew) cfbad++; } topv[ntopv++]=off+top; if(dumpA && e>=dumpA && e<=dumpB){ printf("E %ld chain",e); for(int l=0;l<=L;l++) printf(" %ld",gq[l]); printf(" new %ld next:",gnew); { long pp=base,pr=base-1; for(int q=0;q<12;q++){ while(pp<=top&&!b[pp])pp++; if(pp>top)break; printf(" %ld",pp-pr-1); pr=pp; pp++; } } printf("\n"); }
      if(gnew%2){ oddrun++; if(oddrun>maxoddrun){maxoddrun=oddrun;maxoddrunAt=e;} } else oddrun=0; ndig++; if(gnew%2==0) neven++; if(gnew<64) hnew[gnew][0]++;
      (void)hnew;
    } else {
    full:;
      /* general: U' = V + 2^(j+sh) - Q, small V: do it on a scratch copy */
      long W=newtop_rel+2; static unsigned char *sc; if(!sc) sc=calloc(1<<20,1); if(W>=(1<<20)){fprintf(stderr,"fallback too wide\n");return 1;}
      memset(sc,0,W+1); for(long i=0;i<vlen && i<W;i++) sc[i]=b[base+i];
      int cy=0; /* + 2^(j+sh) */ { long i=newtop_rel; while(sc[i]){ sc[i]=0; i++; } sc[i]=1; }
      long br=0; for(long i=0;i<W;i++){ int x=sc[i]-(i<qn?qb[i]:0)-br; br=x<0; sc[i]=x&1; } if(br){fprintf(stderr,"negative\n");return 1;} (void)cy;
      for(long i=0;i<W;i++) b[base+i]=sc[i]; for(long i=W;i<=top-base+2;i++) b[base+i]=0;
      top=base+W; while(top>=base && !b[top]) top--;
      count(top,&ndig,&neven);
    }
    /* j' = bitlen(S_final - 1) + 1, S_final = 2^(j+sh) - Q.  bitlen = j+sh unless S_final-1 < 2^(j+sh-1) */
    { long jn=j+sh+1; if(qn>=j+sh-1){ fprintf(stderr,"epoch %ld: Q close to 2^(j+sh): check j' by hand\n",e); } j=jn; }
    if(top-base+1>j){ printf("epoch %ld: bitlen(U)=%ld > j=%ld (violates U<2^j)\n",e,top-base+1,j); return 1; }
    if(FE && e%FE==0){ long nd,ne; count(top,&nd,&ne); { long lo2=0,hi2=ntopv; while(lo2<hi2){ long m=(lo2+hi2)/2; if(topv[m]<=touchV) lo2=m+1; else hi2=m; } long mxd=0, prv0=base-1; for(long q=base;q<=top;q++) if(b[q]){ if(q-prv0-1>mxd) mxd=q-prv0-1; prv0=q; } printf("  recount at %ld: untouched top bits K=%ld (K/E=%.4f), digits %ld, max digit in U %ld\n",e,ntopv-lo2,(double)(ntopv-lo2)/e,nd,mxd); } { long prv=base-1, run=0; for(long q=base;q<=top;q++) if(b[q]){ if((q-prv-1)%2){run++; if(run>maxqrun)maxqrun=run;} else run=0; prv=q; } } if(nd!=ndig||ne!=neven){ fullbad++; printf("recount mismatch at %ld: %ld/%ld vs %ld/%ld\n",e,nd,ne,ndig,neven); ndig=nd; neven=ne; } }
    if(e>=1000){ if(neven<minEvenAfter){minEvenAfter=neven;minEvenAt=e;} double f=(double)neven/ndig; if(f<minfrac){minfrac=f;minfracAt=e;} }
    if(chk) { printf("overflow %ld: j=%ld d=%ld chain=%d digits(next U_end)=%ld even=%ld\n",e,j,d,L+1,ndig,neven); }
    else if(e%PE==0){ printf("epoch %ld: j=%ld digits=%ld even=%ld frac=%.4f maxd=%ld maxchain=%ld\n",e,j,ndig,neven,(double)neven/ndig,maxd,maxL); fflush(stdout); }
  }
  printf("done %ld epochs. j=%ld digits=%ld even=%ld; maxd=%ld maxchain=%ld; min even (e>=1000) %ld at %ld; min frac %.4f at %ld; fallbacks %ld; recount mismatches %ld\n",E,j,ndig,neven,maxd,maxL,minEvenAfter,minEvenAt,minfrac,minfracAt,fallback,fullbad);
  printf("top digit = sum(n_l+g_l+3) failed %ld times\n",cfbad); printf("max run of odd new top digits %ld (ending at epoch %ld); max run of consecutive odd digits inside U at recounts %ld\n",maxoddrun,maxoddrunAt,maxqrun);
  printf("stop digit ends at an original top bit: %ld, not: %ld; birth epoch / current epoch (20 bins):",nprov,nnotop); for(int i=0;i<21;i++) printf(" %ld",hage[i]); printf("\n");
  printf("d hist:"); for(int i=0;i<30;i++) printf(" %ld",hd[i]); printf("\nchain hist:"); for(int i=0;i<32;i++) printf(" %ld",hL[i]); printf("\n");
  printf("odd digits between 1st and 2nd even:"); for(int i=0;i<40;i++) printf(" %ld",hsecond[i]); printf("\n");
  printf("new top digit hist:"); for(int i=0;i<64;i++) if(hnew[i][0]) printf(" %d:%ld",i,hnew[i][0]); printf("\n");
  return 0; }
