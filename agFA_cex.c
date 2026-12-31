/* fa_cex.c (agent FA): run G and Ms side by side (Ms on cells rebuilt from G each visit) from a given state; stop at STUCK.
 * usage: fa_cex MAXV k0 d1:k1 d2:k2 ...   Prints each visit's (k,d) list and the min over consecutive gap pairs of the larger. */
#define main inv_main
#include "agFA_inv.c"
#undef main
int main(int argc,char**argv){
  long V=atol(argv[1]); k[0]=atol(argv[2]); m=argc-3; for(int i=1;i<=m;i++){ d[i]=argv[i+2][0]-'0'; k[i]=atol(argv[i+2]+2); }
  T=0; TR=1;
  for(long v=1; v<=V; v++){
    long mn=1L<<60; for(int i=0;i<m;i++){ if(i+1==m&&d[m]==1&&k[m]==0) continue; long mx=k[i]>k[i+1]?k[i]:k[i+1]; if(mx<mn) mn=mx; }
    printf("%ld J0=%d J1=%d iso=%ld | %ld",v,J0(),J1(),mn,k[0]); for(int i=1;i<=m;i++) printf(" %d:%ld",d[i],k[i]); printf("\n");
    static char s[N]; int n=0; for(long t=0;t<k[0];t++){s[n++]='0';s[n++]='1';}
    for(int i=1;i<=m;i++){ s[n++]='0'+d[i]; for(long t=0;t<k[i];t++){s[n++]='0';s[n++]='1';} } s[n]=0;
    memset(tp,0,N); lo=hi=20000; h=20000; put(20000,s); lo=20000;
    printf("  rules:"); int r1=msvisit(); printf("\n"); const char*w1=why; int r2=gvisit(); const char*w2=why;
    if(r1||r2){ printf("STOP at visit %ld: Ms %s, G %s\n",v,r1?w1:"ok",r2?w2:"ok"); return 0; }
    static char b[N]; int q=0; for(long t=0;t<k[0];t++){b[q++]='0';b[q++]='1';} for(int i=1;i<=m;i++){ b[q++]='0'+d[i]; for(long t=0;t<k[i];t++){b[q++]='0';b[q++]='1';} } b[q]=0;
    long e=last1(); if(e-lo+1!=q){ printf("G!=Ms length\n"); return 1; } for(long y=lo;y<=e;y++) if(tp[y]!=b[y-lo]-'0'){ printf("G!=Ms\n"); return 1; }
  }
  return 0;
}
