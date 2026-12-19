#!/usr/bin/env python3
"""agAA_rinst: expands the P/Q of every RULE in a rule file into concrete 0/1 instances for small
parameter values (stdout, input of _build/agAA_rcheck).  Text only; it does not run the machine."""
import sys, re, itertools
def side(tokens, env):
    out=[]
    for tk in tokens:
        if tk=='$': continue
        if '^' in tk:
            blk,e=tk.split('^'); k=eval(e.replace('2n','2*n').replace('2p','2*p').replace('2m','2*m'),{},env)
            out.append(blk*k)
        else: out.append(tk)
    return ''.join(out) or '-'
def parse(form):
    tk=form.split(); st=tk[0]; i=tk.index('|'); L=tk[1:i]; R=tk[i+1:]
    return st,L,R,(1 if L and L[0]=='$' else 0),(1 if R and R[-1]=='$' else 0)
rules=[]; cur=None
for line in open(sys.argv[1]):
    s=line.strip()
    if s.startswith('RULE '): cur={'name':s.split()[1]}; rules.append(cur)
    elif cur is not None and s.startswith('P ') and 'P' not in cur: cur['P']=s[2:]
    elif cur is not None and s.startswith('Q ') and 'Q' not in cur: cur['Q']=s[2:]
top=int(sys.argv[2]) if len(sys.argv)>2 else 3
for r in rules:
    vs=sorted(set(re.findall(r'\^2?([nmp])', r['P']+' '+r['Q'])))
    for vals in itertools.product(range(top+1), repeat=len(vs)):
        env=dict(zip(vs,vals)); ps,PL,PR,ld,rd=parse(r['P']); qs,QL,QR,_,_=parse(r['Q'])
        tag=r['name']+''.join(f',{k}={v}' for k,v in env.items())
        print(tag, ps, side(PL,env), side(PR,env), qs, side(QL,env), side(QR,env), ld, rd)
