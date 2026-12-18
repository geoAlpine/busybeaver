/* runcfg SPEC "STATE" "LEFT tokens" "RIGHT tokens" N [EV]: tokens like 1^5 0 1 0^4 ; head on first cell of RIGHT.
   runs N steps, reports halt; if EV given (e.g. B0), print RLE at those events (max 200) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static long S=1<<24; static unsigned char *t; static long lo,hi;
static long load(const char *s,long p){ char buf[100000]; strcpy(buf,s); for(char*q=strtok(buf," ");q;q=strtok(0," ")){int b=q[0]-'0'; long k=1; char*h=strchr(q,'^'); if(h)k=atol(h+1); for(long i=0;i<k;i++)t[p++]=b;} return p;}
int main(int c,char**v){ const char*s=v[1]; int W[6][2],M[6][2],X[6][2],H[6][2];
 for (int f = 0; f < 6; f++) for (int b = 0; b < 2; b++) { const char *tt = s + 7 * f + 3 * b; H[f][b] = tt[0] == '-'; if (!H[f][b]) { W[f][b] = tt[0] - '0'; M[f][b] = tt[1] == 'R' ? 1 : -1; X[f][b] = tt[2] - 'A'; } }
 t=calloc(2*S,1); int st=v[2][0]-'A';
 /* left tokens: count length first */
 long Lb=S; long e=load(v[3],0); memset(t,0,e); long p=S; load(v[3],S-e); lo=S-e; p=S; hi=load(v[4],S);
 long long N=atoll(v[5]); int es=-1,eb=0; if(c>6){es=v[6][0]-'A';eb=v[6][1]-'0';} int np=0; long minp=p;
 for(long long i=0;i<N;i++){ int x=t[p];
  if(es>=0 && st==es && x==eb && np<200){ np++; long a=lo,b=hi; while(a<p&&!t[a])a++; while(b>p&&!t[b])b--; printf("%lld ",i);
   long u=a; while(u<=b){ if(u==p){printf("[%c%d] ",'A'+st,t[u]);u++;continue;} int bit=t[u]; long k=0; while(u<=b&&u!=p&&t[u]==bit){k++;u++;} if(k==1)printf("%d ",bit); else printf("%d^%ld ",bit,k);} printf("\n"); }
  if(H[st][x]){printf("HALT at %lld\n",i);return 0;}
  t[p]=W[st][x]; p+=M[st][x]; st=X[st][x]; if(p<lo)lo=p; if(p>hi)hi=p; if(p<minp)minp=p;
  if(p<10||p>2*S-10){printf("tape out\n");return 0;}
 }
 printf("no halt in %lld (min pos rel %ld)\n",N,minp-S); (void)Lb; return 0;}
