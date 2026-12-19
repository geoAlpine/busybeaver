/* agBE_births.c -- agent BE. Machine #1 from blank, T steps (env T).  At every pair birth of Lemma C type (ii)
 * (A0 at c with T[c-1] = 1 and T[c+1] = 1) it records cells c+4, c+5 and, if they are 11, the return state of the E1 sweep
 * (the excursion from c+5 started by E1@c+5; found with a stack of open excursions, which are properly nested).
 * For each birth it tokenizes R = T[c+6..] (C(y), H(x), E1(x), E0(x) as in AGAD) and keeps counts per
 * (cells 4,5 ; return state ; shape of the first two tokens).  Lives whose E1 sweep returns A are printed with the
 * full token list (up to 12 tokens) and the 12 cells left of c.  Env T, PRINTALL (print every birth). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2]={{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2]={{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2]={{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<24)
static unsigned char tp[NT];
static long hi;
static int tok(long p, char *out, int maxtok){ /* tokenize tp[p..hi], return number of tokens written */
  int nt=0; out[0]=0;
  while(nt<maxtok){
    long x=0; while(p+2<=hi+3 && tp[p]==0&&tp[p+1]==1&&tp[p+2]==1){ x++; p+=3; }
    int rest0=1; for(long q=p;q<=hi;q++) if(tp[q]){ rest0=0; break; }
    if(rest0){ sprintf(out+strlen(out),"E0(%ld) ",x); return nt+1; }
    int r01=(tp[p]==0&&tp[p+1]==1); if(r01){ for(long q=p+2;q<=hi;q++) if(tp[q]){ r01=0; break; } }
    if(r01){ sprintf(out+strlen(out),"E1(%ld) ",x); return nt+1; }
    if(tp[p]==1){ sprintf(out+strlen(out),"C(%ld) ",x-1); p++; }
    else { sprintf(out+strlen(out),"H(%ld) ",x); p++; }
    nt++; }
  strcat(out,"... "); return nt; }
static long stk[1<<20]; static long sbirth[1<<20]; static int ns;
typedef struct { char key[96]; long n; } KV; static KV kv[4096]; static int nkv;
static void bump(const char*k){ for(int i=0;i<nkv;i++) if(!strcmp(kv[i].key,k)){ kv[i].n++; return; } if(nkv<4096){ strcpy(kv[nkv].key,k); kv[nkv].n=1; nkv++; } }
static char rtok[1<<20][48];
int main(void){ long long T=atoll(getenv("T")?getenv("T"):"1000000"); int pall=getenv("PRINTALL")!=NULL;
  long h=NT/2; hi=h; int q=0; long nb=0, n10=0, n0x=0, n11=0;
  static char buf[1<<16];
  for(long long t=0;t<T;t++){
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT %lld\n",t); return 2; }
    if(q==0&&r==0&&tp[h-1]==1&&tp[h+1]==1){ /* birth, type (ii) */
      long c=h; nb++; int a=tp[c+4], b=tp[c+5];
      if(a==1&&b==1){ n11++; tok(c+6,buf,2); }
      else if(a==1&&b==0) n10++; else n0x++;
      if(pall){ tok(c+6,buf,12); printf("t=%lld c45=%d%d R=%s\n",t,a,b,buf); }
    }
    /* E1 at h = c+5 with T[c-1..c] = 11 and T[c+1..c+4] = 0010 after the prelude: open an excursion */
    if(q==4&&r==1&&tp[h-6]&&tp[h-5]&&!tp[h-4]&&!tp[h-3]&&tp[h-2]&&!tp[h-1]){
      stk[ns]=h; sbirth[ns]=t; char b2[400]; tok(h+1,b2,2); strncpy(rtok[ns],b2,47); rtok[ns][47]=0; ns++; }
    tp[h]=W[q][r]; int mv=M[q][r]; h+=mv; q=Nx[q][r];
    if(h>hi) hi=h;
    if(mv<0 && ns>0 && stk[ns-1]==h){ ns--; char k[96]; snprintf(k,96,"E1ret=%c R=%s","ABCDEF"[q],rtok[ns]); 
      /* keep the token shape: replace numbers by parity */
      char s2[96]; int j=0; for(char*p=k;*p&&j<94;p++){ if(*p>='0'&&*p<='9'){ long v=strtol(p,&p,10); p--; s2[j++]= v%2?'o':'e'; } else if(*p=='-'){ s2[j++]='-'; } else s2[j++]=*p; } s2[j]=0; bump(s2);
      if(q==0){ long c=h-5; char b3[1<<12]; tok(c+6,b3,12); printf("A-return t=%lld (sweep started %ld) left:",t,sbirth[ns]); for(long u=c-12;u<=c;u++) putchar('0'+tp[u]); printf(" R now=%s\n",b3); }
    }
  }
  printf("births(ii)=%ld c45=11:%ld c45=10:%ld c4=0:%ld\n",nb,n11,n10,n0x);
  for(int i=0;i<nkv;i++) printf("%8ld %s\n",kv[i].n,kv[i].key);
  return 0; }
