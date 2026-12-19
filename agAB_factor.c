/* agAB_factor.c (agent AB, 2026-12-19): count the occurrences of a word P on the whole tape at every step.
 *   ./_build/agAB_factor SPEC N P1 [P2 ...]      (each P a 0/1 string, length <= 16)
 * The count is updated after each write (only windows through the written cell change), so the cost is O(|P|)
 * per step. For each P: max count over the run, number of steps with count > 0, first step with count > 0,
 * and the count at the end. Cells outside the visited range are 0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef long long ll;
#define SPAN (1L<<27)
static unsigned char *t;
int main(int c,char**v){ const char*line=v[1]; ll N=atoll(v[2]); int np=c-3; if(np>8) np=8;
  t=calloc(2*SPAN,1);
  int W[6][2],D[6][2],S[6][2],H[6][2];
  for(int st=0;st<6;st++)for(int k=0;k<2;k++){const char*f=line+st*7+3*k;H[st][k]=f[0]=='-';
    W[st][k]=H[st][k]?0:f[0]-'0';D[st][k]=f[1]=='R'?1:-1;S[st][k]=H[st][k]?0:f[2]-'A';}
  int pl[8]; unsigned char pat[8][16]; ll cnt[8]={0},mx[8]={0},pos[8]={0},first[8]; 
  for(int j=0;j<np;j++){ pl[j]=strlen(v[3+j]); for(int q=0;q<pl[j];q++) pat[j][q]=v[3+j][q]-'0'; first[j]=-1;
    int allz=1; for(int q=0;q<pl[j];q++) if(pat[j][q]) allz=0; if(allz){ fprintf(stderr,"all-zero pattern not supported\n"); return 1; } }
  long p=SPAN; int st=0; const char*res="RUN"; ll i;
  for(i=1;i<=N;i++){ int x=t[p]; if(H[st][x]){ res="HALT"; break; }
    int w=W[st][x];
    if(w!=x){ for(int j=0;j<np;j++){ int L=pl[j];
        for(long s=p-L+1;s<=p;s++){ int m=1; for(int q=0;q<L;q++) if(t[s+q]!=pat[j][q]){m=0;break;} if(m) cnt[j]--; }
      }
      t[p]=w;
      for(int j=0;j<np;j++){ int L=pl[j];
        for(long s=p-L+1;s<=p;s++){ int m=1; for(int q=0;q<L;q++) if(t[s+q]!=pat[j][q]){m=0;break;} if(m) cnt[j]++; }
        if(cnt[j]>mx[j]) mx[j]=cnt[j]; if(cnt[j]>0 && first[j]<0) first[j]=i; }
    }
    for(int j=0;j<np;j++) if(cnt[j]>0) pos[j]++;
    p+=D[st][x]; st=S[st][x]; if(p<20||p>2*SPAN-20){ res="OVF"; break; } }
  printf("%s steps=%lld result=%s",line,i>N?N:i,res);
  for(int j=0;j<np;j++) printf(" | %s: max=%lld steps_present=%lld first=%lld end=%lld",v[3+j],mx[j],pos[j],first[j],cnt[j]);
  printf("\n"); return 0; }
