#!/usr/bin/env python3
"""agIJ_patch.py (agent IJ, 2027-01-02): text patch only. Writes agIJ_seg.c = agHR_seg.c + IJ lines (env IJ).
IJ counts, for every cell y, the calls onto y AFTER y has become part of the created word:
  variant A: from the first bottom call at which y >= o (o = z + |h|, the created word's left end);
  variant B: from the first bottom call at which y >= y_rob(o) (the right end of the first width>=6 token of the parse
             from o, GC-1's robust cut).
The counts are taken at exactly the places where agHR_seg adds to its FU call counter fu_cnt (token batches, descent,
explicit E-calls), as long doubles. At each epoch boundary (before fu_cntrep) line
  IJN a=<a> n=<n> nz=<k> : w s cA cB | w s cA cB | ...
lists the new word W_a (left to right) with the counts of the epoch a-1 -> a (cA/cB = -1: never flagged).
Variant C: from the first bottom call at which the created word has >= 50 tokens left of y; per token also the bottom-call
index (counted in the epoch) at flagging, at the first and at the last call after flagging (0 = none); NBOT = total.
Nothing else changes. Usage: python3 agIJ_patch.py agHR_seg.c agIJ_seg.c"""
import sys
src, dst = sys.argv[1], sys.argv[2]
out = open(src).read()
decl = ('static long double ij_cA[1<<22], ij_cB[1<<22], ij_cC[1<<22]; static unsigned char ij_onA[1<<22], ij_onB[1<<22], ij_onC[1<<22]; static int ij_fC[1<<22], ij_lC[1<<22], ij_f1C[1<<22]; static int ij_nbot=0; static long ij_minC=-1; '
        'static int ij_on=-1; static long ij_minA=-1, ij_minB=-1; '
        'static long double bndl(const bn*a){ long double r=0; for(int q=NL-1;q>=0;q--) r=r*18446744073709551616.0L+(long double)a->w[q]; return r; }\n'
        '#define IJADD(y,v) do{ if(ij_onA[y]) ij_cA[y]+=(v); if(ij_onB[y]) ij_cB[y]+=(v); if(ij_onC[y]){ ij_cC[y]+=(v); if(!ij_f1C[y]) ij_f1C[y]=ij_nbot; ij_lC[y]=ij_nbot; } }while(0)\n')
bot = ('static void ij_bot(void){ if(ij_on<0) ij_on=getenv("IJ")!=0; if(!ij_on) return; static const int HL[5]={0,3,3,5,5}; '
       'if(fq_h<1||fq_h>4) return; ij_nbot++; long o=z+HL[fq_h]; long top=hi+20; '
       'if(ij_minA<0) ij_minA=top; for(long y=o;y<ij_minA;y++) ij_onA[y]=1; if(o<ij_minA) ij_minA=o; '
       'long y=o, yr=-1; for(int q=0;q<4000;q++){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w) break; y+=w; if(w>=6){ yr=y; break; } } '
       'if(yr>0){ if(ij_minB<0) ij_minB=top; for(long u=yr;u<ij_minB;u++) ij_onB[u]=1; if(yr<ij_minB) ij_minB=yr; } '
       'y=o; int nq=0; for(;nq<50;nq++){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w) break; y+=w; } '
       'if(nq==50){ if(ij_minC<0) ij_minC=top; for(long u=y;u<ij_minC;u++){ ij_onC[u]=1; ij_fC[u]=ij_nbot; } if(y<ij_minC) ij_minC=y; } }\n'
       'static void ij_rep(void){ if(ij_on<=0) return; int bi=-1; for(int i=0;i<fr_n;i++) if(fr_k[i]>=0&&fr_k[i]<10) bi=i; '
       'if(bi>=0){ long bb=fr_b[bi]; long x=bb; for(;;){ long y=x-1; if(tp[y]!=1) break; while(tp[y]==1) y--; if(tp[y]!=0) break; if(((x-y-1)&1)==0) break; x=y; } '
       'static long us[100000]; static int ws[100000], bs[100000]; int n=0; long y=x; int ok=1; '
       'while(y<bb&&n<100000){ int k,bit,od; int w=parse_L(y,&k,&bit,&od); if(!w||od){ ok=0; break; } us[n]=y; ws[n]=w; bs[n]=bit; n++; y+=w; } '
       'if(!ok||y!=bb) printf("IJN a=%d parse-fail\\n",g_last_a); '
       'else { printf("IJN a=%d n=%d nz=%d :",g_last_a,n,fr_k[bi]); for(int i=0;i<n;i++){ long u=us[i]; '
       'printf(" %d%c %.21Lg %.21Lg %.21Lg %d %d %d |",ws[i],bs[i]?\'L\':\'H\',ij_onA[u]?ij_cA[u]:-1.0L,ij_onB[u]?ij_cB[u]:-1.0L,ij_onC[u]?ij_cC[u]:-1.0L,ij_onC[u]?ij_fC[u]:-1,ij_f1C[u],ij_lC[u]); } printf(" NBOT=%d\\n",ij_nbot); } } '
       'long lo2 = ij_minA<0?0:ij_minA; if(ij_minB>=0&&ij_minB<lo2) lo2=ij_minB; if(ij_minC>=0&&ij_minC<lo2) lo2=ij_minC; if(ij_minA>=0||ij_minB>=0||ij_minC>=0){ for(long y=lo2;y<TSZ*2-1&&y<=hi+40;y++){ ij_onA[y]=ij_onB[y]=ij_onC[y]=0; ij_cA[y]=ij_cB[y]=ij_cC[y]=0; ij_fC[y]=ij_f1C[y]=ij_lC[y]=0; } } '
       'ij_minA=ij_minB=ij_minC=-1; ij_nbot=0; }\n')
reps = [('static void tok_calls(int i,bn*X){ if(bisz(X)) return; fu_cnt[tu[i]]+=bnd(X);',
         decl + 'static void tok_calls(int i,bn*X){ if(bisz(X)) return; fu_cnt[tu[i]]+=bnd(X); IJADD(tu[i],bndl(X));'),
        ('fu_cnt[tu[i]]+=1;', 'fu_cnt[tu[i]]+=1; IJADD(tu[i],1);'),
        ('fu_cnt[H]+=1;', 'fu_cnt[H]+=1; IJADD(H,1);'),
        ('static void fn_segstart(void){', bot + 'static void fn_segstart(void){'),
        ('if(fs_kind==1) hr_snap();', 'if(fs_kind==1){ hr_snap(); ij_bot(); }')]
for a, b in reps:
    assert out.count(a) == 1, a
    out = out.replace(a, b, 1)
a = 'fu_report(); fu_cntrep(); fu_val();'
assert out.count(a) == 2
out = out.replace(a, 'fu_report(); ij_rep(); fu_cntrep(); fu_val();')
out = out.replace('/* agHR_seg.c (agent HR', '/* agIJ_seg.c (agent IJ, 2027-01-02): agHR_seg.c + IJ lines (env IJ), see agIJ_patch.py.\n * agHR_seg.c (agent HR', 1)
open(dst, 'w').write(out)
