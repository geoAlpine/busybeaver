# agT_ruleverify.py (agent T, 2026-12-19): collect the generated rules into one rule_check file and match every census
# event (pre window, post window, dh, dt) against them.  usage: python3 agT_ruleverify.py fams.json outdir census.txt out.rule
# verify.py: assemble the generated rules into one rule_check file, and match every census event against them
import json,sys,re,os,subprocess,collections
sys.path.insert(0,'.')
import agT_rulefams as F
famfile,outdir,census,rulefile=sys.argv[1:5]
fams=json.load(open(famfile))
STEPS={'SWA':(3,0),'SWB':(3,0),'SWE':(3,0),'SWA2':(3,0),'SWA1':(3,0),'SWB1':(3,0),'SWE1':(3,0),'CL':(1,1),'DS':(3,3),'DSB':(3,3),'BE':(2,0),'EB':(2,0),'DR':(1,0),'CDS':(3,4),'BCL':(1,2)}
def ev(expr,vals):
    tot=0
    for t in expr.split('+'):
        m=re.match(r'^(\d*)([mnp]?)$',t); c=int(m.group(1)) if m.group(1) else 1
        tot+= c*vals.get(m.group(2),0) if m.group(2) else c
    return tot
def expand_side(toks,vals):
    s=''
    for t in toks:
        if t=='$': continue
        if '^' in t: w,e=t.split('^'); s+=w*ev(e,vals)
        else: s+=t
    return s
def split_form(f):
    st,rest=f.split(' ',1); L,R=rest.split('|'); return st,L.split(),R.split()
def match(P,Q,lines,name,e):
    _,PL,PR=split_form(P)
    opts={}
    for side,toks in (('lk',PL),('rk',PR)):
        for t in toks:
            if '^' in t and re.search('[mnp]',t):
                w,ex=t.split('^'); m=re.match(r'^(\d*)([mnp])(?:\+(\d+))?$',ex)
                g=int(m.group(1)) if m.group(1) else 1; k=int(m.group(3)) if m.group(3) else 0
                opts[m.group(2)]=sorted(set((c-k)//g for c in e[side] if c>=k and (c-k)%g==0))
    import itertools
    names=sorted(opts)
    pre=e['pre'].replace('|','')
    vals=None
    for combo in itertools.product(*[opts[v] for v in names]):
        cand=dict(zip(names,combo))
        if expand_side(PL,cand)+expand_side(PR,cand)==pre: vals=cand; break
    if vals is None: return 'P differs (template)'
    pre=e['pre'].replace('|',''); post=e['post'].replace('|','')
    Ps=expand_side(PL,vals)+expand_side(PR,vals)
    _,QL,QR=split_form(Q); Qls=expand_side(QL,vals); Qrs=expand_side(QR,vals)
    Qs=Qls+Qrs
    while len(Qs)>len(post) and Qs[0]=='0': Qs=Qs[1:]; Qls=Qls[1:]
    dt=0
    for l in lines:
        a=l.split()
        if a[0]=='STEP': dt+=int(a[1])
        else: r=a[1]; x=ev(a[2].split(':=')[1],vals); dt+=STEPS[r][0]*x+STEPS[r][1]
    dh=len(Qls)-len(expand_side(PL,vals))
    if Ps!=pre: return 'P differs (template)'
    return 'match' if (Qs==post and dt==e['dt'] and dh==e['dh']) else 'MISMATCH'
rules=[];okfam=collections.defaultdict(list)
lib=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'agT_lib.rule')).read()
import glob
for i,fm in enumerate(fams):
    cands=[]
    d=os.path.join(outdir,'w%03d'%i,'out.txt')
    if fm['P'] is not None and os.path.exists(d): cands.append(('',fm['P'],open(d).read().strip().split('\n')))
    for dd in sorted(glob.glob(os.path.join(outdir,'w%03d[a-z]'%i))):
        if not os.path.exists(os.path.join(dd,'out.txt')): continue
        t=open(os.path.join(dd,'out.txt')).read().strip().split('\n'); cands.append((dd[-1],t[0],t[1:]))
    for tag,P,out in cands:
        if not out or not out[0].startswith('Q '): continue
        Q=out[0][2:].strip(); lines=out[1:]
        Q=re.sub(r'\^1([mnp])',r'^\1',Q)
        if ' $ ' in ' '+Q: Q=re.sub(r'\$ (0 )+', '$ ', Q)
        name='EV%02d%s'%(i,tag)
        rules.append('# family %d (%d census events)\nRULE %s DIRECT\nP %s\nQ %s\n%s\nEND\n'%(i,fm['count'],name,P,Q,'\n'.join(lines)))
        okfam[i].append((P,Q,lines,name))
txt=lib.strip()+'\n'+''.join(rules)
open(rulefile,'w').write(txt)
print(subprocess.run(['/home/bear/busybeaver/_build/rule_check',rulefile],capture_output=True,text=True).stdout.strip())
# census match
cen=F.load(census)
keyidx={}
for i,fm in enumerate(fams):
    k=fm['key']; keyidx[(k[0],tuple(map(tuple,k[1])),tuple(map(tuple,k[2])))]=i
stat=collections.Counter(); bad=[]
for key,evs in cen.items():
    i=keyidx.get(key)
    if i is None or i not in okfam: stat['no rule']+=len(evs); continue
    for e in evs:
        res=None
        for (P,Q,lines,name) in okfam[i]:
            r=match(P,Q,lines,name,e)
            if r=='match': res='match'; break
            if r=='MISMATCH': res='MISMATCH'
            elif res is None: res=r
        stat[res]+=1
print(dict(stat)); print(bad)
