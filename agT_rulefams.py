# agT_rulefams.py (agent T, 2026-12-19): read the agT_ev EVW=1 census and make one P template per event family.
# usage: python3 agT_rulefams.py <evw census> <out.json>
# fams.py: turn the EVW census (agT_ev, EVW=1) into P templates for gen.py
import re,sys,collections,json,math
def expand(s): return re.sub(r'([01])\{(\d+)\}',lambda m:m.group(1)*int(m.group(2)),s)
def comp(s,units,minr=2):
    out=[];ks=[];i=0
    while i<len(s):
        best=None
        for u in units:
            k=0
            while s.startswith(u,i+k*len(u)): k+=1
            if k>=minr and (best is None or k*len(u)>best[1]*len(best[0])): best=(u,k)
        if best: out.append(('R',best[0])); ks.append(best[1]); i+=best[1]*len(best[0])
        else: out.append(('C',s[i])); i+=1
    return out,ks
def load(fn):
    fams=collections.defaultdict(list)
    for line in open(fn):
        if not line.startswith('EVW dh'): continue
        m=re.match(r'EVW dh=(-?\d+) dt=(\d+) F=(\d+) pre=(\S+) post=(\S+) lo=(\d)',line)
        dh,dt,F,pre,post,lo=m.groups()
        pre=expand(pre);post=expand(post)
        i=pre.index('|'); L=pre[:i]; R=pre[i+3:]
        Lt,lk=comp(L[::-1],['11','10','01']); Rt,rk=comp(R,['100','010','001'])
        key=(lo,tuple(Lt),tuple(Rt))
        fams[key].append(dict(lk=lk,rk=rk,dh=int(dh),dt=int(dt),F=int(F),pre=pre,post=post))
    return fams
def template(key,evs,lnames=('n',),rnames=('m','p')):
    lo,Lt,Rt=key
    def build(toks,ks,names,rev):
        out=[];idx=0;nv=0
        for t in toks:
            if t[0]=='C': out.append(t[1]); continue
            cs=[e[ks][idx] for e in evs]; idx+=1; g=0
            for c in cs: g=math.gcd(g,c-min(cs))
            u=t[1][::-1] if rev else t[1]
            if g==0 and ks=='lk' and cs[0]>=4: g=1
            if g==0: out.append(u*cs[0]); continue
            if nv>=len(names): return None
            kmin=min(cs)
            while kmin-g>=0 and kmin>3: kmin-=g
            out.append((u,names[nv],kmin,g)); nv+=1
        return out
    ltoks=build(Lt,'lk',lnames,True); rtoks=build(Rt,'rk',rnames,False)
    if ltoks is None or rtoks is None: return None
    def tok(t):
        if isinstance(t,str): return t
        w,v,k,g=t; return '%s^%s%s%s'%(w,('%d'%g if g>1 else ''),v,('+%d'%k) if k else '')
    L=' '.join(tok(t) for t in ltoks[::-1]); R=' '.join(['0']+[tok(t) for t in rtoks])
    P='A '+('$ ' if lo=='1' else '')+L+' | '+R
    return re.sub(r'(?<=\s[01]) (?=[01](?:\s|$))','',re.sub(r'(?<=\s[01]) (?=[01](?:\s|$))','',P))
if __name__=='__main__':
    fams=load(sys.argv[1])
    out=[]
    for key,evs in sorted(fams.items(),key=lambda kv:-len(kv[1])):
        P=template(key,evs)
        out.append(dict(P=P,count=len(evs),key=[key[0],list(map(list,key[1])),list(map(list,key[2]))]))
    json.dump(out,open(sys.argv[2],'w'),indent=0)
    for o in out: print(o['count'],o['P'])
