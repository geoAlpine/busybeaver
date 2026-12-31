/* agFE_gen.c (agent FE, 2026-12-31): generates whole-visit rules for #13 (machine 1RB0RE_0RC1RE_1RD1LE_0LE---_1RA1LF_1RF0LC)
 * for EVERY segment sequence of length r <= 4 below the bounce (or below the right end, R) that D_FA allows,
 * with all gaps symbolic:  k0 = n+1,  Z(1) = a 0-defect with gap 1,  Z(g) with g = v+2,  ZZ(g) (a 00 pair) with g = v+2.
 * Each rule's proof is ONLY the junction-table rows of AGFA §1.2 (right pass SR/ZR/ZZR, then the left-pass rows chosen by
 * the table), and each rule's Q is the E record of G(s) computed here from the displacement table of AGFA §1.1
 * (Z +4 in SL / +2 in DL, ZZ in SL: lower +0 -> 1, upper +2; ZZ in DL removed; bounce -> 0; left end -2 / -3 with a new 0;
 * R: a new 1 at b+2; then the re-parse "0 at x, 1 at x+1 vanish").  rule_check then certifies TM-visit = G for all these
 * shapes.  The program also compares the displacement output with the gap-form table of AGFA §1.1 (V, A, C0, R) and
 * prints TABLE lines.  No TM step is executed here (this is a text generator).
 * usage: agFE_gen MAXR > rules ;  summary on stderr */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NV 5
typedef struct { long c[NV], k; } Ex;
static const char VN[NV]={'n','m','p','q','s'};
static Ex ek(long k){ Ex e; memset(&e,0,sizeof e); e.k=k; return e; }
static Ex ev(int v,long k){ Ex e=ek(k); e.c[v]=1; return e; }
static Ex add(Ex a,Ex b){ for(int i=0;i<NV;i++) a.c[i]+=b.c[i]; a.k+=b.k; return a; }
static Ex sub(Ex a,Ex b){ for(int i=0;i<NV;i++) a.c[i]-=b.c[i]; a.k-=b.k; return a; }
static Ex addk(Ex a,long k){ a.k+=k; return a; }
static int isconst(Ex a){ for(int i=0;i<NV;i++) if(a.c[i]) return 0; return 1; }
static int eq(Ex a,Ex b){ return isconst(sub(a,b)) && sub(a,b).k==0; }
static int fails=0;
static void die(const char*w,const char*name){ fprintf(stderr,"GENERR %s in %s\n",w,name); fails++; }
static char*exs(Ex e,char*buf){ /* natural-coefficient exponent text */
  char*p=buf; *p=0; int any=0;
  for(int i=0;i<NV;i++){ if(e.c[i]<0) return NULL; if(e.c[i]){ if(any) *p++='+'; if(e.c[i]>1) p+=sprintf(p,"%ld",e.c[i]); *p++=VN[i]; any=1; } }
  if(e.k<0) return NULL;
  if(e.k>0||!any){ if(any) *p++='+'; p+=sprintf(p,"%ld",e.k); }
  *p=0; return buf; }
static Ex half(Ex e,int*ok){ for(int i=0;i<NV;i++){ if(e.c[i]&1) *ok=0; e.c[i]/=2; } if(e.k&1) *ok=0; e.k/=2; return e; }
/* gap-vector form: k0 + list of (bit, gap); the last gap in the bounce case is the WINDOW PART (the true gap adds old k_j) */
typedef struct { Ex k0; int n; int b[16]; Ex g[16]; } GV;
static int gveq(GV*a,GV*b){ if(!eq(a->k0,b->k0)||a->n!=b->n) return 0; for(int i=0;i<a->n;i++) if(a->b[i]!=b->b[i]||!eq(a->g[i],b->g[i])) return 0; return 1; }
static void gvpr(FILE*f,GV*a){ char bb[64]; fprintf(f,"%s",exs(a->k0,bb)?bb:"NEG"); for(int i=0;i<a->n;i++) fprintf(f," %d:%s",a->b[i],exs(a->g[i],bb)?bb:"NEG"); }
static long nrule=0, ntab=0, ntabskip=0;
int main(int argc,char**argv){
  int MAXR=atoi(argv[1]);
  int seq[8];
  for(int r=0;r<=MAXR;r++){
    long tot=1; for(int i=0;i<r;i++) tot*=3;
    for(long code=0;code<tot;code++){
      long cc=code; for(int i=0;i<r;i++){ seq[i]=cc%3; cc/=3; }
      int okd=1; /* D_FA: no Z1 Z1, no Z1 directly below ZZ */
      for(int i=0;i+1<r;i++){ if(seq[i]==0&&seq[i+1]==0) okd=0; if(seq[i]==0&&seq[i+1]==2) okd=0; }
      if(!okd) continue;
      for(int R=0;R<=1;R++){
        char name[64]; char*np=name; np+=sprintf(np,"FE_%s",R?"R":"B"); for(int i=0;i<r;i++) np+=sprintf(np,"_%s",seq[i]==0?"Z1":seq[i]==1?"Zg":"ZZ");
        Ex g[8]; for(int i=0;i<r;i++) g[i]= seq[i]==0? ek(1) : ev(i+1,2);
        Ex k0=ev(0,1);
        char b1[64],b2[64];
        /* ---- P ---- */
        char P[1024]; char*pp=P; pp+=sprintf(pp,"P E $ | 01^%s",exs(k0,b1));
        for(int i=0;i<r;i++){ pp+=sprintf(pp," %s 01^%s", seq[i]==2?"0 0":"0", exs(g[i],b1)); }
        pp+=sprintf(pp, R?" $":" 1");
        /* ---- modes (top-down) ---- */
        int mode[8]; int md=R?1:0; for(int i=r-1;i>=0;i--){ mode[i]=md; if(seq[i]==2) md^=1; } int mbot=md;
        /* ---- proof: right pass ---- */
        char PR[4096]; char*pr=PR; *pr=0;
        int x0 = (r==0)? (R?0:1) : 0;
        pr+=sprintf(pr,"APPLY SR%d n:=%s\n",x0,exs(k0,b1));
        for(int i=0;i<r;i++){ int x = (i+1<r)?0:(R?0:1);
          pr+=sprintf(pr,"APPLY %s%d n:=%s\n", seq[i]==2?"ZZR":"ZR", x, exs(addk(g[i],-1),b1)); }
        /* ---- proof: left pass, junction table rows ---- */
        int s=r, m2; int rows[16], nrows=0;
        if(!R){ m2=0; rows[nrows++]=8; }
        else if(r>=1&&seq[r-1]==0){ pr+=sprintf(pr,"APPLY RB0\n"); s=r-1; m2=1; rows[nrows++]=10; }
        else { pr+=sprintf(pr,"APPLY RB\n"); m2=1; rows[nrows++]=9; }
        for(;;){
          if(s==0){ if(!m2){ pr+=sprintf(pr,"APPLY SL n:=%s\nAPPLY LEND\n",exs(k0,b1)); rows[nrows++]=3; }
                    else { pr+=sprintf(pr,"APPLY DLC n:=%s\nAPPLY DLEND\n",exs(addk(k0,-1),b1)); rows[nrows++]=7; } break; }
          int t=s-1; if(mode[t]!=m2) die("mode mismatch",name);
          if(!m2){ if(seq[t]!=2){ pr+=sprintf(pr,"APPLY ZL n:=%s\n",exs(addk(g[t],-1),b1)); rows[nrows++]=1; s--; }
                   else { if(t>=1&&seq[t-1]==0) die("row2 cond",name); pr+=sprintf(pr,"APPLY ZZL n:=%s\n",exs(addk(g[t],-1),b1)); rows[nrows++]=2; s--; m2=1; } }
          else { if(seq[t]==0){ die("row11 (DL on Z1)",name); break; }
                 if(seq[t]==1){ if(t>=1&&seq[t-1]==0){ if(t>=2&&seq[t-2]==0) die("row5 cond",name); pr+=sprintf(pr,"APPLY DZ1 n:=%s\n",exs(addk(g[t],-2),b1)); rows[nrows++]=5; s-=2; }
                                else { pr+=sprintf(pr,"APPLY DZ0 n:=%s\n",exs(addk(g[t],-2),b1)); rows[nrows++]=4; s--; } }
                 else { pr+=sprintf(pr,"APPLY DZZ n:=%s\n",exs(addk(g[t],-1),b1)); rows[nrows++]=6; s--; m2=0; } }
        }
        /* ---- G by displacements ---- */
        Ex a[9]; a[0]=ek(0); a[0].c[0]=2; a[0].k=2; /* a_1 = 2 k0 */
        for(int i=0;i<r;i++) a[i+1]=addk(add(a[i],add(g[i],g[i])), seq[i]==2?2:1);
        Ex b=a[r];
        Ex cp[20]; int cb[20]; int nc=0;
        Ex lo2 = ek(mbot? -3 : -2);
        if(mbot){ cp[nc]=ek(-1); cb[nc]=0; nc++; }
        for(int i=0;i<r;i++){
          if(seq[i]!=2){ cp[nc]=addk(a[i], mode[i]?2:4); cb[nc]=1; nc++; }
          else if(!mode[i]){ cp[nc]=a[i]; cb[nc]=1; nc++; cp[nc]=addk(a[i],3); cb[nc]=0; nc++; } }
        if(!R){ cp[nc]=b; cb[nc]=0; nc++; } else { cp[nc]=addk(b,2); cb[nc]=1; nc++; }
        int nann=0;
        for(int i=1;i<nc;i++){ Ex d=sub(cp[i],cp[i-1]);
          if(isconst(d)){ if(d.k==-1&&cb[i]==0&&cb[i-1]==1){ Ex t=cp[i]; cp[i]=cp[i-1]; cp[i-1]=t; cb[i]=1; cb[i-1]=0; } else if(d.k<=0) die("order",name); }
          else { int pos=1; for(int v=0;v<NV;v++) if(d.c[v]<0) pos=0; if(!pos||d.k<1) die("order?",name); } }
        Ex qp[20]; int qb[20]; int nq=0;
        for(int i=0;i<nc;i++){ if(i+1<nc&&cb[i]==0&&cb[i+1]==1&&isconst(sub(cp[i+1],cp[i]))&&sub(cp[i+1],cp[i]).k==1){ i++; nann++; continue; } qp[nq]=cp[i]; qb[nq]=cb[i]; nq++; }
        /* ---- Q from the record of G(s) ---- */
        char Q[1024]; char*qq=Q; qq+=sprintf(qq,"Q E $ |");
        GV disp; memset(&disp,0,sizeof disp);
        Ex prev=addk(lo2,-1); int ok=1;
        for(int i=0;i<nq;i++){ Ex gg=half(addk(sub(qp[i],prev),-1),&ok); if(!exs(gg,b1)) die("neg gap",name);
          if(!(isconst(gg)&&gg.k==0)) qq+=sprintf(qq," 01^%s",exs(gg,b1)); qq+=sprintf(qq," %d",qb[i]);
          if(i==0) disp.k0=gg; else disp.g[disp.n-1]=gg; disp.b[disp.n]=qb[i]; disp.n++; prev=qp[i]; }
        if(!R){ if(!eq(prev,b)){ Ex L=sub(b,prev); Ex gg=half(L,&ok); if(!exs(gg,b1)) die("neg tail",name); qq+=sprintf(qq," 01^%s",exs(gg,b1));
                   if(disp.n==0) disp.k0=gg; else disp.g[disp.n-1]=gg; }
                 else { if(disp.n>0) disp.g[disp.n-1]=ek(0); } }
        else { qq+=sprintf(qq," $"); disp.g[disp.n-1]=ek(0); }
        if(!ok) die("parity",name);
        /* ---- gap-form table of AGFA §1.1 ---- */
        int npair=0, tp=-1; for(int i=0;i<r;i++) if(seq[i]==2){ npair++; tp=i; }
        GV tab; memset(&tab,0,sizeof tab); const char*typ="none";
        if(!R && npair==0 && (r==0||seq[r-1]!=0)){ typ="V"; tab.k0= addk(k0, r==0?1:3);
          for(int i=0;i<r;i++){ tab.b[tab.n]=1; tab.g[tab.n]= (i==r-1)? addk(g[i],-2):g[i]; tab.n++; } tab.b[tab.n]=0; tab.g[tab.n]=ek(0); tab.n++; }
        else if(!R && npair==0 && r>=1 && seq[r-1]==0){ typ="A";
          if(r==1){ tab.k0=addk(k0,3); }
          else { tab.k0=addk(k0,3); for(int i=0;i<r-1;i++){ tab.b[tab.n]=1; tab.g[tab.n]=g[i]; tab.n++; } } }
        else if(!R && npair==1){ int p=tp+1; int j=r+2; /* defect indices: segments below the pair are defects 1..p-1 */
          if(j-1>=p+2 && seq[r-1]==0){ typ="C0+A(skip)"; }
          else { typ="C0"; tab.k0=ek(1); tab.b[tab.n]=0; tab.g[tab.n]= (p>1)? addk(k0,1):k0; tab.n++;
            for(int l=1;l<=p-1;l++){ tab.b[tab.n]=1; tab.g[tab.n]= (l<=p-2)? g[l-1] : addk(g[l-1],-1); tab.n++; }
            tab.b[tab.n]=1; tab.g[tab.n]=ek(1); tab.n++;
            tab.b[tab.n]=0; tab.g[tab.n]= (p+2<j)? addk(g[tp],1) : addk(g[tp],-1); tab.n++;
            for(int l=p+2;l<=j-1;l++){ int si=l-2; tab.b[tab.n]=1; tab.g[tab.n]= (l==j-1)? addk(g[si],-2) : g[si]; tab.n++; }
            tab.b[tab.n]=0; tab.g[tab.n]=ek(0); tab.n++; } }
        else if(R && npair==0){ typ="R"; tab.k0=ek(1); tab.b[tab.n]=0; tab.g[tab.n]=addk(k0,1); tab.n++;
          for(int i=0;i<r;i++){ tab.b[tab.n]=1; tab.g[tab.n]=g[i]; tab.n++; } tab.b[tab.n]=1; tab.g[tab.n]=ek(0); tab.n++; }
        if(strcmp(typ,"V")&&strcmp(typ,"A")&&strcmp(typ,"C0")&&strcmp(typ,"R")) ntabskip++;
        else { ntab++; if(!gveq(&tab,&disp)){ fprintf(stderr,"TABLE MISMATCH %s %s: table ",name,typ); gvpr(stderr,&tab); fprintf(stderr," | disp "); gvpr(stderr,&disp); fprintf(stderr,"\n"); fails++; } }
        /* ---- emit ---- */
        printf("# %s: type %s, rows",name,typ); for(int i=0;i<nrows;i++) printf(" %d",rows[i]); printf(", annihilations %d; G(s) = ",nann); gvpr(stdout,&disp); printf("\n");
        printf("RULE %s DIRECT\n%s\n%s\n%sEND\n",name,P,Q,PR); nrule++;
        (void)b2;
      }
    }
  }
  fprintf(stderr,"generated %ld rules; gap-table compared %ld (V/A/C0/R), not in table %ld; generator errors %d\n",nrule,ntab,ntabskip,fails);
  return fails?1:0;
}
