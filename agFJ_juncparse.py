# agFJ_juncparse.py (agent FJ): text check only (no TM step). For every generated FJ_FE_B_* rule of agFJ_junc.rule,
# instantiate the variables with small values, expand Q (= Q of FE_B_* + context) to cells, parse it as an E record
# (greedy (01)-background parse, valid under NF) and compare with: G(s) from agFE's comment line, with k_j added to its
# last gap, followed by the carried defects of the context.  Prints the number of rules and instances checked.
import re, sys, itertools
L=open(sys.argv[1]).read().split('\n')
gs={}
for i,l in enumerate(L):
    m=re.match(r'# (FE_B\S*): .*G\(s\) = (.*)$',l)
    if m: gs[m.group(1)]=m.group(2).split()
def ev(e,val):
    return eval(e,{},val)
def expand(toks,val):
    s=''
    for t in toks:
        m=re.match(r'01\^(.+)$',t)
        if m: s+='01'*ev(m.group(1),val)
        else: s+=t
    return s
def parse(s):
    k=[0]; d=[]; p=0
    while p<len(s):
        if s[p:p+2]=='01': k[-1]+=1; p+=2
        else: d.append(int(s[p])); k.append(0); p+=1
    return k,d
nr=ni=bad=0
for i,l in enumerate(L):
    m=re.match(r'RULE FJ_(FE_B\S*)_(c[012]) DIRECT',l)
    if not m: continue
    name,tag=m.group(1),m.group(2); Q=L[i+2].split()[4:]
    vars_=sorted(set(re.findall(r'\^([a-z])',L[i+1]+' '+L[i+2])))
    nr+=1
    for vals in itertools.product(range(3),repeat=len(vars_)):
        val=dict(zip(vars_,vals))
        g=gs[name]; k=[ev(g[0],val)]; d=[]
        for t in g[1:]:
            b,e=t.split(':'); d.append(int(b)); k.append(ev(e,val))
        ctx=L[i+1].split()[-{'c0':3,'c1':2,'c2':4}[tag]:]
        cw=[ev(re.match(r'01\^(.+)$',t).group(1),val) for t in ctx if t.startswith('01^')]
        if tag=='c0': d+= [0,1]; k+= [cw[0],0]
        elif tag=='c1': k[-1]+=cw[0]; d+=[1]; k+=[0]
        else: k[-1]+=cw[0]; d+=[0,1]; k+=[cw[1],0]
        kk,dd=parse(expand(Q,val)); ni+=1
        if (kk,dd)!=(k,d):
            bad+=1
            if bad<5: print('MISMATCH',name,tag,val,kk,dd,k,d)
print('rules',nr,'instances',ni,'mismatches',bad)
