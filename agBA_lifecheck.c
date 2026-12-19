/* agBA_lifecheck.c -- soundness check of the life automaton against the real machine #1 from the blank tape.
 * At every step, for every d in 1..5 with T[h-d-1] = T[h-d] = 1 (a live pair at c = h-d), the relative configuration
 * (state, d, T[c+1..c+5]) must be covered by a configuration of the automaton (file from agBA_lifeaut DUMP=..), i.e. same
 * state and offset, and equal cells wherever the automaton cell is not U.  Also counts 111 in the 7-cell window below the head,
 * env HOME="a:k1,..:r" starts from a HOME instead of the blank tape.
 * and every excursion return (left move from c+6 to c+5 while T[c-1]T[c]=11) by state.  env T (steps), AUT (dump file). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const int W[6][2] = {{1,0},{1,0},{1,1},{0,0},{1,0},{1,-1}};
static const int M[6][2] = {{+1,-1},{-1,+1},{-1,-1},{-1,+1},{+1,+1},{-1,0}};
static const int Nx[6][2] = {{1,2},{0,3},{1,5},{0,4},{3,0},{3,-1}};
#define NT (1<<26)
static unsigned char tp[NT]; static long long born[NT];
static int aq[2000],ah[2000]; static char ac[2000][6]; static int na;
static long long covered[6][6][32]; static char cov[6][6][32];
int main(void){
  long long T=atoll(getenv("T")?getenv("T"):"1000000");
  FILE*f=fopen(getenv("AUT"),"r"); char buf[16];
  while(fscanf(f,"%d %d %15s",&aq[na],&ah[na],buf)==3){ memcpy(ac[na],buf,5); na++; } fclose(f);
  for(int q=0;q<6;q++) for(int h=1;h<=5;h++) for(int w=0;w<32;w++){
    for(int i=0;i<na;i++){ if(aq[i]!=q||ah[i]!=h) continue; int ok=1;
      for(int j=0;j<5;j++){ int v=(w>>(4-j))&1; if(ac[i][j]!='U' && ac[i][j]-'0'!=v){ok=0;break;} } if(ok){cov[q][h][w]=1;break;} } }
  long h=NT/2; int q=0;
  if(getenv("HOME")){ /* HOME(a,k,r) = 1 (001)^a 01 [(001)^k_i 0001]_i (0001)^r, state D, head two right of the last 1 */
    int a,m=0,r,k[64]; sscanf(getenv("HOME"),"%d",&a); const char*z=strchr(getenv("HOME"),':')+1; while(*z&&*z!=':'){ k[m++]=atoi(z); while(*z&&*z!=','&&*z!=':') z++; if(*z==',') z++; } r=atoi(z+1);
    long p=NT/2; tp[p++]=1; for(int i=0;i<a;i++){p+=2;tp[p++]=1;} p++; tp[p++]=1; for(int i=0;i<m;i++){ for(int j=0;j<k[i];j++){p+=2;tp[p++]=1;} p+=3; tp[p++]=1; } for(int i=0;i<r;i++){p+=3;tp[p++]=1;} h=p+1; q=3; } long long prel=0, prelbad=0, bad=0, chk=0, t111=0, ret[6]={0};
  for(long long t=0;t<T;t++){
    for(int d=1;d<=5;d++){ long c=h-d; if(tp[c-1]&&tp[c]){ long long age=t-born[c];
        if(age>=0&&age<=2){ /* Lemma C prelude: B@1 (age 0), D1@2 (age 1), E0@3 (age 2) */
          int ok = (age==0&&q==1&&d==1) || (age==1&&q==3&&d==2&&tp[h]==1&&tp[c+1]==0) || (age==2&&q==4&&d==3&&tp[h]==0&&tp[c+1]==0&&tp[c+2]==0);
          prel++; if(!ok){ prelbad++; if(prelbad<10) printf("PRELUDE MISMATCH t=%lld age=%lld q=%d d=%d\n",t,age,q,d);} continue; }
        int w=0; for(int j=1;j<=5;j++) w=w*2+tp[c+j]; chk++;
        if(!cov[q][d][w]){ if(bad<10) printf("UNCOVERED t=%lld q=%c d=%d cells=%d%d%d%d%d\n",t,"ABCDEF"[q],d,(w>>4)&1,(w>>3)&1,(w>>2)&1,(w>>1)&1,w&1); bad++; }
        covered[q][d][w]++; if(tp[c-2]) t111++; } }
    int r=tp[h]; if(Nx[q][r]<0){ printf("HALT t=%lld\n",t); break; }
    if(q==0&&r==0&&tp[h-1]) born[h]=t+1;
    int mv=M[q][r]; tp[h]=W[q][r]; h+=mv; q=Nx[q][r];
    if(mv<0 && tp[h-6]&&tp[h-5]) ret[q]++;
    if(h<16||h>NT-16){ printf("OOB\n"); return 1; }
  }
  int ncfg=0; for(int a=0;a<6;a++)for(int d=0;d<6;d++)for(int w=0;w<32;w++) if(covered[a][d][w]) ncfg++;
  printf("steps=%lld pair-checks=%lld uncovered=%lld distinct real configs=%d pairs-with-1-below=%lld\n",T,chk,bad,ncfg,t111);
  printf("prelude checks=%lld mismatches=%lld\n",prel,prelbad);
  printf("returns to c+5: A=%lld B=%lld C=%lld D=%lld F=%lld\n",ret[0],ret[1],ret[2],ret[3],ret[5]);
  return 0;
}
