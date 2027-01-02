# agHZ_walk.py (agent HZ). text only: reads the right-end lists of existing C runs and tests the gap-parity walk law.
from agHZ_load import *
r=real(); f=fwd800(); it,E=it300()
seqs=[]
seqs.append(('real',[(a,r[a][0],word_right(r[a][1],80)) for a in sorted(r)]))
seqs.append(('K800',[(a,f[a][0],f[a][2]) for a in sorted(f)]))
seqs.append(('K300',[(a,it[a][0],it[a][1]) for a in sorted(it)]))
def cluster(nz,lst):
    if nz not in (6,7): return None
    t0=0 if nz==6 else 1
    d=dict(lst); k=0
    if nz==6:
        while (t0+3*k) in d and d[t0+3*k]=='6H': k+=1
    else:
        while (t0+3*k) in d and d[t0+3*k]=='6H': k+=1
        if (t0+3*k) in d and d[t0+3*k]=='6L': k+=1
        else: return ('BADODD',lst)
    top=t0+3*(k-1)
    conv=sorted(p for p,t in lst if p>top)
    return k,top,conv
for lab,S in seqs:
    print('==',lab)
    prev=None; events=[]; anomalies=[]
    for a,nz,lst in S:
        c=cluster(nz,lst)
        if c and c[0]=='BADODD': anomalies.append((a,'odd without 6L top',lst[:4])); c=None
        desc='nz=%d'%nz
        if c:
            k,top,conv=c
            desc+=' k=%d top=%d conv=%s'%(k,top,conv[:4])
            if nz==7 and conv:
                d=conv[0]-top
                if d in (2,3):
                    g=conv[1]-conv[0] if len(conv)>1 else None
                    events.append((a,'J' if d==3 else 'C',k,g))
                elif d<2: anomalies.append((a,'d=%d'%d))
        else:
            desc+=' (no cluster shape: collapse/block/restart)'
        prev=c
    # check rule: next event type J iff gap odd; k bookkeeping
    ok=bad=0
    for i in range(len(events)-1):
        a,t,k,g=events[i]; a2,t2,k2,g2=events[i+1]
        if g is None: continue
        pred='J' if g%2 else 'C'
        if k==1 and t=='C': note='(after failure: restart)'
        else: note=''
        if note: continue   # across a failure the next unit is consumed by the restart (rule R of AGHZ); not a walk step
        if t2==pred: ok+=1
        else: bad+=1; print('  MISMATCH at event',events[i],'->',events[i+1],note)
    print('  events:',len(events),' rule ok',ok,'bad',bad,' anomalies',anomalies[:5])
    print('  ', ' '.join('%d%s%d/g%s'%(a,t,k,g) for a,t,k,g in events))
