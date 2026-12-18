/* screen_detach.c (2026-12-18, bear, agent 3): epoch map on a detached tape.
 * Tape at a left-record epoch = HEADSTATE on the cell left of  U^n R   (U a unit word repeated n times, R a word).
 * Run until the next left record whose tape again has the form  U^n' R'  (longest U-prefix), with time > MINT;
 * print n, n', R'.     ./screen_detach SPEC STATE U R n0 n1 MINT CAP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char**v){ const char*s=v[1]; int st0=v[2][0]-'A'; const char*U=v[3],*R=v[4]; int n0=atoi(v[5]),n1=atoi(v[6]); long long MINT=atoll(v[7]),CAP=atoll(v[8]);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=s+st*7+3*k;H[st][k]=f[0]=='-';W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  long M=1L<<22; unsigned char*t=malloc(M); int lu=strlen(U), lr=strlen(R);
  for(int n=n0;n<=n1;n++){ memset(t,0,M); long b=M/2, q=b; for(int i=0;i<n;i++) for(int j=0;j<lu;j++) t[q++]=U[j]-'0'; for(int j=0;j<lr;j++) t[q++]=R[j]-'0';
    long p=b-1, lo=p, hi=q-1; int st=st0; long long i; const char*status="CAP";
    for(i=1;i<=CAP;i++){ int x=t[p]; if(H[st][x]){status="HALT";break;} t[p]=W[st][x]; p+=D[st][x]; st=S[st][x];
      if(p>hi)hi=p; if(p<lo){ lo=p; if(i>MINT && st==st0){ status="EPOCH"; break; } } if(p<2||p>M-2){status="OVF";break;} }
    printf("n=%d %s t=%lld",n,status,i);
    if(!strcmp(status,"EPOCH")){ long q2=lo+1; int k=0; while(q2+lu<=hi+1 && !memcmp(t+q2,U,0) ){ int ok=1; for(int j=0;j<lu;j++) if(t[q2+j]!=U[j]-'0'){ok=0;break;} if(!ok)break; q2+=lu; k++; }
      printf(" n'=%d R'=",k); for(long r=q2;r<=hi;r++) putchar('0'+t[r]); }
    printf("\n"); fflush(stdout); }
}
