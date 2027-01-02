#!/usr/bin/env python3
# agHQ_sum.py (agent HQ, 2027-01-02): summaries of agHQ_shape output only (QSIG / QTR lines; no machine steps).
#   agHQ_sum.py shapes FILE...      coarse shapes (left blocks over {D,J,M} merged to W, marker count kept), counts, first/last t
#   agHQ_sum.py trans FILE...       coarse transitions (shape after a macro, stretch word family, shape before the next macro)
import sys,re,collections
def comp(w):
    w=re.sub(r'S{2,}','S*',w)
    changed=True
    while changed:
        changed=False; best=None
        for L in range(2,12):
            for i in range(0,len(w)-2*L+1):
                u=w[i:i+L]
                if '*' in u or '(' in u or ')' in u: continue
                j=i+L; k=1
                while w[j:j+L]==u: j+=L; k+=1
                if k>=2:
                    gain=(k-1)*L
                    if best is None or gain>best[0]: best=(gain,i,L,k,u)
        if best:
            g,i,L,k,u=best; w=w[:i]+'('+u+')*'+w[i+L*k:]; changed=True
    return w
def coarse(sig):
    head,rest=sig.split(' ',1)
    left,right=rest.split('[',1)
    toks=[x for x in left.split('.') if x]
    out=[]; i=0
    while i<len(toks):
        if toks[i] in ('D','J','M'):
            j=i; nm=0
            while j<len(toks) and toks[j] in ('D','J','M'):
                nm+= toks[j]=='M'; j+=1
            out.append('W' if nm==0 else 'W<M%d>'%nm); i=j
        else: out.append(toks[i]); i+=1
    return head[1:]+' '+'.'.join(out)+'.['+right   # drop the pre/post mark
def load(files):
    sig={}; cnt=collections.Counter(); t0={}; t1={}; trs=[]
    for f in files:
        ids={}
        for l in open(f):
            if l.startswith('QSIG '):
                p=l.split(' ',7); n=int(p[1]); j=p[2][3:]; a=int(p[3][3:]); b=int(p[4][3:]); s=p[7].strip()
                c=coarse(s); ids[j]=c; cnt[c]+=n; t0[c]=min(t0.get(c,a),a); t1[c]=max(t1.get(c,b),b)
        for l in open(f):
            if l.startswith('QTR '):
                p=l.split(); n=int(p[1]); t=int(p[2][3:]); k=p[3].split('>',2)
                trs.append((ids.get(k[0],'?'+k[0]), ids.get(k[1],'?'+k[1]), k[2] if len(k)>2 else '', n, t, f))
    return cnt,t0,t1,trs
if __name__=='__main__':
    mode=sys.argv[1]; files=sys.argv[2:]
    cnt,t0,t1,trs=load(files)
    if mode=='shapes':
        print('coarse shapes',len(cnt),'hooks',sum(cnt.values()))
        for c in sorted(cnt,key=lambda c:t0[c]): print(f"{cnt[c]:>11d} {t0[c]:>20d} {t1[c]:>20d} {c}")
    if mode=='trans':
        agg=collections.Counter(); ft={}
        for a,b,w,n,t,f in trs:
            k=(a,comp(w),b); agg[k]+=n; ft[k]=min(ft.get(k,t),t)
        print('coarse transitions',len(agg))
        for k in sorted(agg,key=lambda k:ft[k]):
            print(f"{agg[k]:>10d} {ft[k]:>20d} | {k[0]} | {k[1] or '(none)'} | {k[2]}")
