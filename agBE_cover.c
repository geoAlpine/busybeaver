/* agBE_cover.c -- agent BE. Machine #1 from blank, T steps (env T).  Classifies every pair birth of Lemma C type (ii)
 * (A0 at c, T[c-1] = 1, T[c+1] = 1; then T[c+2..c+3] = 10 by Lemma C) by the right tape w = T[c+4..] into the classes
 * covered by the life rules of agBE_rules.rule (greedy tokens of R = T[c+6..], as in AGAD):
 *   0*      w starts with 0                       BELIFE00
 *   10      w starts with 10                      (N2; not covered)
 *   He      R = H(even) ...                       BELIFESW / BELIFE0
 *   Ho      R = H(odd) t2, t2 != C(-1), or E0(odd) BELIFEHO
 *   Co      R = C(odd or -1) ...                  BELIFEC
 *   E1      R = E1(n)                             BELIFE0 / BELIFE1
 *   Ee0     R = E0(even)                          BELIFESW
 *   F0      R = H(odd) C(-1) E1(0)                BELIFEH0
 *   FA      R = H(2k+1) C(-1) C(0)^m E1(0), m >= k+3   BELIFEH
 *   FB      same, 1 <= m <= k+2                   finite check only (k <= 300)
 *   Ce      R = C(even) ...                       not covered
 *   Hx      R = H(odd) C(-1) other tail           not covered
 * Prints the counts and every uncovered birth (first 50).  Env LEFT=1: also a histogram of the left context (number v of
 * 001 blocks ending at c-1, its parity, and the 7 cells before them) per class. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT]; static long hi;
/* read one greedy token at p: returns type 0 C,1 H,2 E1,3 E0 and value; advances *p */
static int tok1(long *p, long *val){ long q=*p, x=0; while(tp[q]==0&&tp[q+1]==1&&tp[q+2]==1){ x++; q+=3; }
  int z=1; for(long u=q;u<=hi;u++) if(tp[u]){ z=0; break; } if(z){ *val=x; *p=q; return 3; }
  if(tp[q]==0&&tp[q+1]==1){ int z2=1; for(long u=q+2;u<=hi;u++) if(tp[u]){ z2=0; break; } if(z2){ *val=x; *p=q+2; return 2; } }
  if(tp[q]==1){ *val=x-1; *p=q+1; return 0; } *val=x; *p=q+1; return 1; }
typedef struct { char key[64]; long n; } KV; static KV kv[8192]; static int nkv;
static void bump(const char*k){ for(int i=0;i<nkv;i++) if(!strcmp(kv[i].key,k)){ kv[i].n++; return; } if(nkv<8192){ strcpy(kv[nkv].key,k); kv[nkv].n=1; nkv++; } }
static const char *cls[]={"0*","10","He","Ho","Co","E1","Ee0","F0","FA","FB","Ce","Hx"};
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); long cnt[12]={0}; int nun=0;
  long h=NT/2; hi=h; int q=0;
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    if(q==0&&r==0&&tp[h-1]==1&&tp[h+1]==1){ long c=h; int k=-1;
      if(tp[c+4]==0) k=0; else if(tp[c+5]==0) k=1;
      else { long p=c+6, v1, v2; int t1=tok1(&p,&v1);
        if(t1==1 && v1%2==0) k=2;
        else if(t1==3) k = v1%2 ? 3 : 6;
        else if(t1==2) k=5;
        else if(t1==0) k = (v1%2!=0) ? 4 : 10;   /* v1 odd or -1 -> Co ; even >= 0 -> Ce */
        else { long p2=p; int t2=tok1(&p2,&v2);
          if(!(t2==0&&v2==-1)) k=3;
          else { long m=0, vv; int tt; long p3=p2; for(;;){ tt=tok1(&p3,&vv); if(tt==0&&vv==0) m++; else break; }
            if(tt==2&&vv==0){ long kk=(v1-1)/2; k = m==0 ? 7 : (m>=kk+3 ? 8 : 9); } else k=11; } } }
      cnt[k]++;
      if(getenv("LEFT")){ long u=c-1, v=0; while(tp[u]==1&&tp[u-1]==0&&tp[u-2]==0){ v++; u-=3; } char kk[64]; int j=sprintf(kk,"%s v=%s pre=",cls[k], v==0?"0":v%2?"odd":"even"); for(long z=u-6;z<=u;z++) kk[j++]='0'+tp[z]; kk[j]=0; bump(kk); }
      if((k==1||k==10||k==11) && nun<50){ nun++; printf("uncovered t=%lld class %s w=",t,cls[k]); for(long u=c+4;u<c+60&&u<=hi;u++) putchar('0'+tp[u]); puts(""); }
      if(k==9){ long p=c+6,v; tok1(&p,&v); if((v-1)/2>300 && nun<50){ nun++; printf("FB beyond the finite check t=%lld n=%ld\n",t,v); } }
    }
    tp[h]=W[q][r]; h+=M[q][r]; q=Nx[q][r]; if(h>hi) hi=h; if(h<2||h>NT-3){ puts("tape"); return 3; }
  }
  for(int i=0;i<12;i++) printf("%-4s %ld\n",cls[i],cnt[i]);
  for(int i=0;i<nkv;i++) printf("L %8ld %s\n",kv[i].n,kv[i].key);
  return 0; }
