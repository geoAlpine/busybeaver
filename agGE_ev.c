/* agGE_ev.c (agent GE, 2027-01-01): M08 base rules only (no CK), from a raw tape; prints rule code and raw tape at each event. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NW 100000
static unsigned char c[NW]; long lo,hi;
static void setc(long i,int v){c[i]=v; if(i<lo)lo=i; if(i>hi)hi=i;}
static int CMP=0;
static void prc(char code,int st,long h,long t){ printf("%c %c t=%ld ",code,"ABC??F"[st],t); long i=lo; while(i<=hi+1){ long j=i; while(j<=hi+1&&c[j]==c[i]) j++; int mk=(h>=i&&h<j);
  if(c[i]) { if(mk) printf("@%ld/%ld ",j-i,h-i); else printf("%ld ",j-i);} else if(j-i>1||mk){ if(mk) printf("@z%ld/%ld ",j-i,h-i); else printf("z%ld ",j-i);} i=j; } putchar('\n'); }
static void pr(char code,int st,long h,long t){ if(CMP){prc(code,st,h,t);return;} printf("%c %c t=%ld ",code,"ABC??F"[st],t); for(long i=lo;i<=hi+1;i++){ if(i==h) putchar('['); putchar('0'+c[i]); if(i==h) putchar(']'); } putchar('\n'); }
int main(int argc,char**argv){ const char*TS=argv[1]; int st= argv[2][0]=='A'?0: argv[2][0]=='B'?1: argv[2][0]=='F'?5:2; long N=atol(argv[3]); CMP=getenv("CMP")!=0;
 long O=NW/2,k=0,h=O; lo=hi=O; for(const char*q=TS;*q;q++){ if(*q=='['){h=O+k;continue;} if(*q==']')continue; if(*q==' ')continue; setc(O+k,*q-'0'); k++; }
 long t=0; pr('-',st,h,t);
 for(long e=0;e<N;e++){ char code='?';
  switch(st){
  case 2: if(c[h]){ long k=h; while(c[k]) k--; t+=h-k; h=k; code='W'; break; }
   if(!c[h+1]){ printf("X08\n"); return 0; }
   if(c[h+2]){ setc(h,1); h+=3; st=5; t+=3; code='D'; break; }
   if(c[h+3]){ setc(h,1); h+=2; t+=4; code='S'; break; }
   setc(h,1); h+=3; t+=3; code='K'; break;
  case 5: if(!c[h]){ setc(h,1); h++; st=0; t++; code='f'; break; }
   { long k=h; while(c[k]) k--; long L=h-k; for(long i=h;i>k;i-=2) setc(i,0); t+=L; h=k; if(L&1){st=1;code='1';} else {st=5;code='2';} } break;
  case 0: if(c[h]&&!c[h+1]){ while(c[h]&&!c[h+1]){ setc(h,0); setc(h+1,1); h+=2; t+=2; } code='P'; break; }
   if(c[h]){ setc(h,0); h++; st=5; t++; code='a'; } else { setc(h,1); h++; st=1; t++; code='o'; } break;
  case 1: if(!c[h]){ int z=!c[h-1]; setc(h,1); h--; st=2; t++; code=z?'z':'O'; break; }
   { long k=h; while(c[k]) k--; long L=h-k; for(long i=h-1;i>k;i-=2) setc(i,0); t+=L; h=k; if(L&1){st=5;code='b';} else {st=1;code='c';} } break;
  }
  pr(code,st,h,t);
 }
 return 0; }
