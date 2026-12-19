# agT_rulegen.py (agent T, 2026-12-19): proof search for one event family.  usage: python3 agT_rulegen.py "<P form>"
# (run it in a scratch directory: it writes _t.rule there).  It never steps the machine: rule_check (C) does every
# symbolic step (RULE_DEBUG=1 prints the form before each proof line); Python only proposes STEP 1 / APPLY lines.
# gen.py (agent T): proof search driver.  It never steps the machine itself: every symbolic step is done by
# rule_check (C, RULE_DEBUG=1 prints the form before each proof line).  Python only proposes lines.
import subprocess,re,sys,os,itertools
RC='/home/bear/busybeaver/_build/rule_check'
LIB=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'agT_lib.rule')).read()
LIBRULES=['SWA','SWB','SWE','SWA2','SWA1','SWB1','SWE1','CL','DS','DSB','BE','EB','DR','CDS','BCL']
def check(P,lines,Q=None,extra=''):
    if Q is None: Q=('A $ ' if ' $ ' in P else 'A ')+'| 0 0 0 0 0 0 0 1 1 1 1 1 0 1 0 1'
    txt=LIB+extra+'RULE T DIRECT\nP '+P+'\nQ '+Q+'\n'+'\n'.join(lines+['STEP 0'])+'\nEND\n'
    open('_t.rule','w').write(txt)
    out=subprocess.run([RC,'_t.rule'],capture_output=True,text=True,env=dict(os.environ,RULE_DEBUG='1')).stdout
    befores=[l for l in out.split('\n') if l.strip().startswith('[before]')]
    fail=[l for l in out.split('\n') if l.startswith('FAIL') or l.startswith('RULES OK')]
    nlib=txt[:txt.index('RULE T DIRECT')].count('\n')
    return out,(befores[-1].strip()[9:] if befores else None),(fail[-1] if fail else out[-300:]),nlib
def lastcells(form,k,side):
    st,rest=form.split(' ',1); L,R=rest.split('|')
    toks=(L.split()[::-1] if side=='L' else R.split())
    cells=[]
    for t in toks:
        if t=='$': break
        if '^' in t:
            w,e=t.split('^')
            if not e.isdigit(): break
            seq=w*int(e)
        else: seq=t
        cells+= (list(seq[::-1]) if side=='L' else list(seq))
        if len(cells)>=k: break
    return ''.join(cells[:k])
def exprs(form):
    es=set(re.findall(r'\^([0-9a-z+]+)',form))
    return [e for e in es if re.search('[mnp]',e)]
def lin(e):
    d={'k':0}
    for t in e.split('+'):
        m=re.match(r'^(\d*)([mnp]?)$',t)
        c=int(m.group(1)) if m.group(1) else 1
        if m.group(2): d[m.group(2)]=d.get(m.group(2),0)+c
        else: d['k']+=c
    return d
def fmt(d):
    s=[]
    for v in 'mnp':
        if d.get(v): s.append((str(d[v]) if d[v]!=1 else '')+v)
    if d['k'] or not s: s.append(str(d['k']))
    return '+'.join(s)
def cands(form):
    out=set()
    for e in exprs(form):
        d=lin(e)
        bases=[d]
        for q in (2,3):
            if all(c%q==0 for v,c in d.items() if v!='k'): bases.append({v:(c//q if v!='k' else c//q) for v,c in d.items()})
        for b0,k in itertools.product(bases,(1,2,3)):
            for dl in (range(-6,17) if k==1 else range(-6,7)):
                nd={v:c*k for v,c in b0.items()}; nd['k']=b0['k']*k+dl
                if nd['k']<0: continue
                out.add(fmt(nd))
    return sorted(out)
def val(e,m=10): d=lin(e); return d['k']+sum(c*m for v,c in d.items() if v!='k')
RSTATE={'CDS':'C','BCL':'B','SWA1':'A','SWB1':'B','SWE1':'E','SWA':'A','SWB':'B','SWE':'E','SWA2':'A','CL':'C','DS':'D','DSB':'D','BE':'B','EB':'E','DR':'D'}
def search(P,maxlines=400,verbose=False,stop=None,extra='',lines=None,depth=0):
    lines=list(lines or [])
    for it in range(maxlines):
        out,form,fail,nlib=check(P,lines,extra=extra)
        if form is None: return None,'no form: '+fail
        if lines and stop(form): return lines,form
        st=form.split()[0]
        near=len(lastcells(form,4,'L'))<4 or len(lastcells(form,4,'R'))<4
        good=[]
        if near:
            for r in LIBRULES+EXTRA_RULES:
                if RSTATE.get(r)!=st: continue
                for c in cands(form):
                    o3,f3,fl3,_=check(P,lines+['APPLY %s n:=%s'%(r,c)],extra=extra)
                    if 'does not end at Q' in fl3: good.append((val(c),'APPLY %s n:=%s'%(r,c)))
        good.sort(reverse=True)
        out2,form2,fail2,_=check(P,lines+['STEP 1'],extra=extra)
        stepok='does not end at Q' in fail2
        if good:
            opts=[g[1] for g in good[:4]]+(['STEP 1'] if stepok else [])
            last=None
            for o in opts:
                if verbose: print('  '*depth+o, file=sys.stderr)
                res=search(P,maxlines-it-1,verbose,stop,extra,lines+[o],depth+1)
                if res[0] is not None: return res
                last=res
            return None,last[1] if last else 'dead end'
        if stepok:
            if lines and lines[-1].startswith('STEP '): lines[-1]='STEP %d'%(int(lines[-1].split()[1])+1)
            else: lines.append('STEP 1')
            continue
        return None,'stuck: '+fail2+' at form '+form
    return None,'too long'
EXTRA_RULES=[]
def is_home(form):
    st=form.split()[0]
    return st=='A' and lastcells(form,4,'L')=='1101' and lastcells(form,1,'R')=='0'
if __name__=='__main__':
    P=sys.argv[1]
    lines,form=search(P,verbose=True,stop=is_home)
    if lines is None: print('FAILED',form); sys.exit(1)
    print('Q',form); print('\n'.join(lines))
