/* agCK_pds.c: exact post* of the pushdown abstraction "left side = DFA state, right side = exact stack".
 * usage: agCK_pds SPEC LEFTDFA [CERTOUT]
 * LEFTDFA: n, then n rows "d0 d1" (start 0, must have d(0,0)=0).
 * Control (q,f); stack = cells from the head rightwards, then BOT (= 0^inf).
 * Rules: (f,b) write c move R -> (dL(q,c), g) pop b;  move L -> for each (q',y) with dL(q',y)=q: replace b by y c, control (q',g).
 *        BOT on top: replace BOT by 0 BOT (padding; same machine configuration).
 * Environment: START=t  start from the configuration after t steps of the blank-tape run (the certificate then carries "START t",
 *              which cert_check re-runs itself);  TRIPLES=file  write the reachable (left state, machine state, head symbol).
 * Output: HALTREACH (a reachable control with a halting (state, head symbol) on top) or NOHALT and, if CERTOUT is given, a cert_check
 * certificate: DFA = left DFA, then per head letter h(f,b) the subset construction of the post* automaton over {0,1}, accepting
 * {v : v 0^k BOT in post* for some k} . 0*.  Nothing here is trusted: cert_check checks C1-C5 itself.
 * post* is the standard saturation (Schwoon 2002) for pushdown systems with rules of length <= 2. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static int Wm[6][2],Mv[6][2],Nx[6][2],Hl[6][2];
static int n,*d0,*d1; static int NC,NS,SF;
/* predecessor lists */
static int *pst,*pq,*py; /* pst[q]..pst[q+1] */
/* hash set of transitions */
typedef unsigned long long u64;
static u64 *ht; static size_t hcap,hcnt;
static u64 key(int s,int a,int t){return ((u64)s*4+a)*(u64)NS+t+1;}
static int hins(u64 k){size_t h=(k*0x9E3779B97F4A7C15ULL)>>20; h&=hcap-1; while(ht[h]){if(ht[h]==k)return 0;h=(h+1)&(hcap-1);} ht[h]=k;hcnt++;
 if(hcnt*2>hcap){size_t oc=hcap;u64*o=ht;hcap*=2;ht=calloc(hcap,8);hcnt=0;for(size_t i=0;i<oc;i++)if(o[i]){u64 kk=o[i];size_t hh=(kk*0x9E3779B97F4A7C15ULL>>20)&(hcap-1);while(ht[hh])hh=(hh+1)&(hcap-1);ht[hh]=kk;hcnt++;}free(o);}
 return 1;}
static int hhas(u64 k){size_t h=(k*0x9E3779B97F4A7C15ULL>>20)&(hcap-1);while(ht[h]){if(ht[h]==k)return 1;h=(h+1)&(hcap-1);}return 0;}
/* dynamic int lists */
typedef struct{int *v,n,c;}IL;
static void ilp(IL*l,int x){if(l->n==l->c){l->c=l->c?2*l->c:4;l->v=realloc(l->v,sizeof(int)*l->c);}l->v[l->n++]=x;}
static IL *out; /* out[s]: encoded a*NS+t, for all s */
static IL *epsin; /* epsin[t]: sources p with (p,eps,t) */
static int *wk; static size_t wn,wc;
static void add(int s,int a,int t){ if(wn==wc){wc=wc?2*wc:1<<20;wk=realloc(wk,sizeof(int)*3*wc);} wk[3*wn]=s;wk[3*wn+1]=a;wk[3*wn+2]=t;wn++; }
static int M(int ctl,int y){return NC+ctl*2+y;}
int main(int argc,char**argv){
 const char*s=argv[1];
 for(int f=0;f<6;f++)for(int b=0;b<2;b++){const char*t=s+7*f+3*b;if(t[0]=='-'){Hl[f][b]=1;continue;}Wm[f][b]=t[0]-'0';Mv[f][b]=t[1]=='R'?1:-1;Nx[f][b]=t[2]-'A';}
 FILE*F=fopen(argv[2],"r"); if(fscanf(F,"%d",&n)!=1)return 2; d0=malloc(4*n);d1=malloc(4*n);
 for(int i=0;i<n;i++) if(fscanf(F,"%d %d",&d0[i],&d1[i])!=2) return 2; fclose(F);
 if(d0[0]!=0){printf("left dfa: d(0,0)!=0\n");return 2;}
 /* reachable left states */
 char*rc=calloc(n,1);int*st=malloc(4*n),sp=0;rc[0]=1;st[sp++]=0;while(sp){int q=st[--sp];int a=d0[q],b=d1[q];if(!rc[a]){rc[a]=1;st[sp++]=a;}if(!rc[b]){rc[b]=1;st[sp++]=b;}}
 pst=calloc(n+1,4); for(int q=0;q<n;q++)if(rc[q]){pst[d0[q]+1]++;pst[d1[q]+1]++;}
 for(int q=0;q<n;q++)pst[q+1]+=pst[q]; pq=malloc(4*pst[n]);py=malloc(4*pst[n]); int*fill=calloc(n,4);
 for(int q=0;q<n;q++)if(rc[q]){int a=d0[q];pq[pst[a]+fill[a]]=q;py[pst[a]+fill[a]]=0;fill[a]++;a=d1[q];pq[pst[a]+fill[a]]=q;py[pst[a]+fill[a]]=1;fill[a]++;}
 NC=6*n; SF=3*NC; NS=SF+1;
 long long startT=getenv("START")?atoll(getenv("START")):0; unsigned char *rstk=0; long rlen=0; int ictl=0;
 if(startT){ long S=1L<<24; unsigned char*tp=calloc(2*S,1); long p=S,lo=S,hi=S; int stt=0;
   for(long long i=0;i<startT;i++){int b=tp[p]; if(Hl[stt][b]){printf("halts before START\n");return 1;} tp[p]=Wm[stt][b];p+=Mv[stt][b];stt=Nx[stt][b];if(p<lo)lo=p;if(p>hi)hi=p;}
   long a=lo,b=hi; while(a<p&&!tp[a])a++; while(b>p&&!tp[b])b--; int q=0; for(long u=a;u<p;u++) q=(tp[u]?d1:d0)[q];
   ictl=q*6+stt; rlen=b-p+1; rstk=malloc(rlen); for(long u=p;u<=b;u++) rstk[u-p]=tp[u]; free(tp); NS=SF+1+rlen; }
 hcap=1<<22; ht=calloc(hcap,8); out=calloc(NS,sizeof(IL)); epsin=calloc(NS,sizeof(IL));
 if(!startT) add(0,2,SF);
 else { /* chain: ictl -r0-> SF+1 -r1-> SF+2 ... -r_{len-1}-> SF+rlen -BOT-> SF */
   int prev=ictl; for(long i=0;i<rlen;i++){ add(prev,rstk[i],SF+1+i); prev=SF+1+i; } add(prev,2,SF); }
 for(int c=0;c<NC;c++) if(rc[c/6]) for(int y=0;y<2;y++) add(c,y,M(c,y));
 long long proc=0;
 while(wn){wn--;int p=wk[3*wn],a=wk[3*wn+1],q=wk[3*wn+2];
  if(!hins(key(p,a,q)))continue; proc++;
  ilp(&out[p],a*NS+q);
  if(a==3){ ilp(&epsin[q],p); for(int i=0;i<out[q].n;i++){int e=out[q].v[i];int aa=e/NS,qq=e%NS; if(aa!=3) add(p,aa,qq);} continue; }
  if(p>=NC){ /* transition from m-state or other: combine with eps into p */
    for(int i=0;i<epsin[p].n;i++) add(epsin[p].v[i],a,q); continue; }
  int ql=p/6,f=p%6;
  if(a==2){ add(M(p,0),2,q); for(int i=0;i<epsin[M(p,0)].n;i++) add(epsin[M(p,0)].v[i],2,q); continue; }
  if(Hl[f][a]) continue;
  int c=Wm[f][a],g=Nx[f][a];
  if(Mv[f][a]>0){ int qn=(c?d1:d0)[ql]; add(qn*6+g,3,q); }
  else for(int i=pst[ql];i<pst[ql+1];i++){int qp=pq[i],y=py[i]; int m=M(qp*6+g,y); add(m,c,q); for(int j=0;j<epsin[m].n;j++) add(epsin[m].v[j],c,q);}
 }
 fprintf(stderr,"transitions %zu processed %lld\n",hcnt,proc);
 /* live: states that reach SF */
 char*live=calloc(NS,1); live[SF]=1; for(int ch=1;ch;){ch=0;for(int x=0;x<NS;x++)if(!live[x])for(int i=0;i<out[x].n;i++){if(live[out[x].v[i]%NS]){live[x]=1;ch=1;break;}}}
 long nh=0; for(int q=0;q<n;q++)for(int f=0;f<6;f++)for(int hb=0;hb<2;hb++){ if(!Hl[f][hb])continue; int p=q*6+f; for(int i=0;i<out[p].n;i++){int e=out[p].v[i];int a=e/NS,t=e%NS; if(live[t]&&(a==hb)) {nh++; if(nh<5)printf("HALT control q=%d %c top %d\n",q,'A'+f,hb);} if(a==3&&live[t]) for(int j=0;j<out[t].n;j++){int e2=out[t].v[j]; if(e2/NS==hb&&live[e2%NS]){nh++;if(nh<5)printf("HALT control q=%d %c%d (eps)\n",q,'A'+f,hb);}}}}
 /* reachable controls count */
 long rcn=0; for(int p=0;p<NC;p++){int ok=0;for(int i=0;i<out[p].n;i++)if(live[out[p].v[i]%NS]&&out[p].v[i]/NS!=3){ok=1;} for(int i=0;i<out[p].n&&!ok;i++){int e=out[p].v[i]; if(e/NS==3){int t=e%NS; for(int j=0;j<out[t].n;j++) if(live[out[t].v[j]%NS]) ok=1;}} rcn+=ok;}
 printf("reachable controls %ld of %d\n",rcn,NC);
 if(getenv("TRIPLES")){FILE*T=fopen(getenv("TRIPLES"),"w"); for(int p=0;p<NC;p++)for(int b=0;b<2;b++){int ok=0; for(int i=0;i<out[p].n;i++){int e=out[p].v[i]; if(e/NS==b&&live[e%NS])ok=1; if(e/NS==2&&b==0&&live[e%NS])ok=1; if(e/NS==3){int t=e%NS; for(int j=0;j<out[t].n;j++){int e2=out[t].v[j]; if((e2/NS==b||(b==0&&e2/NS==2))&&live[e2%NS]) ok=1;}}} if(ok)fprintf(T,"%d %c%d\n",p/6,'A'+p%6,b);} fclose(T);}
 if(nh){printf("HALTREACH %ld\n",nh);return 1;}
 printf("NOHALT\n");
 if(argc<4) return 0;
 /* subset construction over {0,1} with BOT acceptance */
 /* sets as sorted int arrays, hashed */
 int maxd=1<<22; int **sets=malloc(sizeof(int*)*maxd); int *ssz=malloc(4*maxd); int nd=0;
 int *tr0=malloc(4*maxd),*tr1=malloc(4*maxd); char*accb=malloc(maxd);
 size_t shc=1<<23; int*sh=malloc(4*shc); memset(sh,-1,4*shc);
 int *buf=malloc(4*NS); char*mark=calloc(NS,1);
 #define HSET(a,k) ({u64 h=1469598103934665603ULL; for(int _i=0;_i<(k);_i++){h^=(a)[_i]; h*=1099511628211ULL;} h;})
 int getset(int*a,int k){ /* a sorted */ u64 h=HSET(a,k); size_t i=h&(shc-1); while(sh[i]>=0){int id=sh[i]; if(ssz[id]==k&&!memcmp(sets[id],a,4*k))return id; i=(i+1)&(shc-1);} if(nd>=maxd){printf("too many subsets\n");exit(3);} sets[nd]=malloc(4*k+1);memcpy(sets[nd],a,4*k);ssz[nd]=k;sh[i]=nd; tr0[nd]=tr1[nd]=-1; return nd++; }
 int cmpi(const void*x,const void*y){return *(int*)x-*(int*)y;}
 int step(int id,int a){int k=0; for(int i=0;i<ssz[id];i++){int x=sets[id][i]; for(int j=0;j<out[x].n;j++){int e=out[x].v[j]; if(e/NS==a){int t=e%NS; if(live[t]&&!mark[t]){mark[t]=1;buf[k++]=t;}}}} for(int i=0;i<k;i++)mark[buf[i]]=0; qsort(buf,k,4,cmpi); return getset(buf,k);}
 /* start sets per (q,f,b) */
 int *hs=malloc(4*n*12);
 for(int q=0;q<n;q++)for(int f=0;f<6;f++)for(int b=0;b<2;b++){int p=q*6+f;int k=0; if(!rc[q]){hs[(q*6+f)*2+b]=-1;continue;}
   for(int i=0;i<out[p].n;i++){int e=out[p].v[i];int a=e/NS,t=e%NS; if(a==b&&live[t]&&!mark[t]){mark[t]=1;buf[k++]=t;} if(a==3) for(int j=0;j<out[t].n;j++){int e2=out[t].v[j]; if(e2/NS==b&&live[e2%NS]&&!mark[e2%NS]){mark[e2%NS]=1;buf[k++]=e2%NS;}}}
   for(int i=0;i<k;i++)mark[buf[i]]=0; qsort(buf,k,4,cmpi); hs[(q*6+f)*2+b]=getset(buf,k);}
 for(int i=0;i<nd;i++){ tr0[i]=step(i,0); tr1[i]=step(i,1); }
 for(int i=0;i<nd;i++){accb[i]=0; for(int j=0;j<ssz[i];j++){int x=sets[i][j]; for(int k=0;k<out[x].n;k++) if(out[x].v[k]==2*NS+SF) accb[i]=1;}}
 char*a1=malloc(nd); memcpy(a1,accb,nd); for(int ch=1;ch;){ch=0;for(int i=0;i<nd;i++)if(!a1[i]&&a1[tr0[i]]){a1[i]=1;ch=1;}}
 /* DFA states: left 0..n-1, then (set,z) pairs 2*id+z offset n, then dead */
 int dead=n+2*nd; int tot=dead+1;
 FILE*O=fopen(argv[3],"w"); fprintf(O,"%s\n%d\n",s,tot); if(startT) fprintf(O,"START %lld\n",startT);
 for(int q=0;q<n;q++){fprintf(O,"0 %d %d",d0[q],d1[q]); for(int f=0;f<6;f++)for(int b=0;b<2;b++){int id=hs[(q*6+f)*2+b]; if(id<0)fprintf(O," %d",dead); else fprintf(O," %d",n+2*id+a1[id]);} fprintf(O,"\n");}
 for(int i=0;i<nd;i++)for(int z=0;z<2;z++){ int t0=tr0[i],t1=tr1[i]; int z0=a1[t0]||z, z1=a1[t1];
   fprintf(O,"%d %d %d",z,n+2*t0+z0,n+2*t1+z1); for(int k=0;k<12;k++)fprintf(O," %d",dead); fprintf(O,"\n"); }
 fprintf(O,"0"); for(int k=0;k<14;k++)fprintf(O," %d",dead); fprintf(O,"\n"); fclose(O);
 printf("cert written: %d states (%d subsets)\n",tot,nd);
 return 0;
}
