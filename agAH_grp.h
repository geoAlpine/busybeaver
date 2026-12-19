/* agAH_grp.h (agent AH, 2026-12-19): the GROUP representation of L at a round start.
 *   L = P  G_1 G_2 ... G_m        (top first)
 *   prefix P:  PF_NONE (L starts with 0), PF_3 (L = 3 1^c 0 ...), PF_1 (L = 1^c 0 ...)   [c stored in pc]
 *   group G = [0] 1^a X 1^b      X in {2,4}: a >= 0, b >= 0;   X = 3: "[0] 1^a 3" (no b; the NEXT group has no leading 0)
 *             X = 0: the last, partial group "[0] 1^a" at the bottom of L (no X).
 *   The leading 0 is present iff the previous group's X is not 3 (for G_1: iff P = NONE, or P != NONE (the 0 after the prefix)).
 * parse() returns 0 if L does not have this form (any other adjacency, e.g. "0 0", "2 2", "4 3", digit >= 5).  */
typedef struct { ll a; int X; ll b; } G;
enum { PF_NONE=0, PF_3=1, PF_1=2 };
typedef struct { int pf; ll pc; int m; G g[4096]; } GW;
static int parse_tok(const ll *tv, const ll *tc, int n, GW *w){
  int i=0; w->pf=PF_NONE; w->pc=0; w->m=0;
  if(n==0) return 1;   /* empty L */
  if(tv[0]==3){ w->pf=PF_3; i=1; if(i<n&&tv[i]==1){ w->pc=tc[i]; i++; } if(i>=n) return 1; if(tv[i]!=0) return 0; }
  else if(tv[0]==1){ w->pf=PF_1; w->pc=tc[0]; i=1; if(i>=n) return 1; if(tv[i]!=0) return 0; }
  else if(tv[0]!=0) return 0;
  int lead=1;
  while(i<n){
    if(w->m>=4096) return 0;
    G *g=&w->g[w->m];
    if(lead){ if(tv[i]!=0) return 0; i++; }
    g->a=0; if(i<n&&tv[i]==1){ g->a=tc[i]; i++; }
    if(i>=n){ g->X=0; g->b=0; w->m++; return 1; }
    ll X=tv[i]; if(X!=2&&X!=3&&X!=4) return 0; g->X=(int)X; i++;
    g->b=0; if(X==3){ w->m++; lead=0; if(i>=n) return 1; continue; }
    if(i<n&&tv[i]==1){ g->b=tc[i]; i++; }
    w->m++; lead=1;
  }
  return 1; }
static void print_gw(FILE*f,const GW*w,int maxg){
  if(w->pf==PF_3) fprintf(f,"P3^%lld ",w->pc); else if(w->pf==PF_1) fprintf(f,"P1^%lld ",w->pc);
  for(int i=0;i<w->m && i<maxg;i++){ const G*g=&w->g[i];
    if(g->X==3) fprintf(f,"(%lld 3)",g->a); else if(g->X==0) fprintf(f,"(%lld .)",g->a); else fprintf(f,"(%lld %d %lld)",g->a,g->X,g->b); }
  if(w->m>maxg) fprintf(f,"...");
}
/* back to tokens (top first) */
static int gw_tok(const GW*w, ll*tv, ll*tc){ int n=0;
  #define PT(v,c) do{ if((v)==1){ if((c)>0){ if(n&&tv[n-1]==1) tc[n-1]+=(c); else { tv[n]=1; tc[n]=(c); n++; } } } else { tv[n]=(v); tc[n]=1; n++; } }while(0)
  if(w->pf==PF_3){ PT(3,1); PT(1,w->pc); } else if(w->pf==PF_1){ PT(1,w->pc); }
  int lead=1; if(w->pf!=PF_NONE && w->m==0) lead=0;
  for(int i=0;i<w->m;i++){ const G*g=&w->g[i]; if(lead) PT(0,1); PT(1,g->a); if(g->X==0) break; PT(g->X,1); if(g->X==3){ lead=0; continue; } PT(1,g->b); lead=1; }
  return n; }
