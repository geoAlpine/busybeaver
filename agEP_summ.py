# agEP_summ.py (agent EP): summarize agEP_track census output (CEN lines); no machine loop.
import sys,re,collections
for f in sys.argv[1:]:
    T=collections.Counter(); bad=collections.Counter(); c2=collections.Counter(); ii0=collections.Counter()
    res=collections.Counter()
    for line in open(f):
        if line.startswith('T '):
            m=re.search(r'RES=(\w+)',line); res[m.group(1) if m else '?']+=1
        if line.startswith('SUM'): print(f, line.strip())
        if not line.startswith('CEN'): continue
        n=int(re.search(r'n=(\d+)',line).group(1)); k=line.split(' ',2)[2].strip()
        if k.startswith('CUTZ') or k.startswith('RBSSZ'):
            cm=k.split('cm=')[1]
            T[(k.split()[0],'cm='+cm)]+=n
            if cm=='2': bad[k]+=n
        elif k.startswith('II0'):
            d=dict(x.split('=') for x in k.split()[1:])
            j=d['j']; jc= 'j0' if j=='0' else ('j2m' if (j.startswith('B') and j[1]=='2') or (j.isdigit() and int(j)%3==2) else 'jOTHER:'+j)
            key=(('z3' if d['z']=='3' else 'z'+d['z']), jc, d['next'] if d['z']=='3' and j=='0' else '')
            ii0[key]+=n
        elif k.startswith('C2'):
            d=dict(x.split('=') for x in k.split()[2:]); c2[('a='+d['a'],)]+=n
    print(f, 'trials', dict(res)); print('  chain stops', dict(T)); print('  chain over =2:', dict(bad))
    print('  II0 over =2:', dict(ii0)); print('  =2 run contexts (above 0-run):', dict(c2))
