"""agEE_sum.py (agent EE): summarizer of agEE_fast MODE 1 output (no machine loops).
For every D'1 RA: root call index and n, r, face, owner z (below0), the root word at the previous root return
(digits; V = last maximal block of D3 digits; feeder = digit before V; s = state of V's first digit), the cascade
(RB types with the tick count dV to V since the D'1), N_act = dV at the last RB of the cascade - 1 (the D'1's own tick
that sets V to D3.1 is excluded, as in AGEC), clock = 4^(r+1)-1, the next root return (n drop => the root call returned
early), other RAs before the next root return, and h_root = number of D_p digits strictly left of V at the previous root
return (the depth of the root level in EC's level numbering)."""
import sys, re
lines = open(sys.argv[1]).read().split('\n')
def digits(line):
    s = line.split(' : ', 1)[1] if ' : ' in line else ''
    toks = s.split('|')[0].split()
    return toks
out = []; prevret = None; cur = None; nd1 = 0
for ln in lines:
    if ln.startswith('RET'):
        m = re.match(r'RET #(\d+) n=(-?\d+)', ln); k, n = int(m.group(1)), int(m.group(2))
        if cur is not None:
            cur['next_n'] = n; cur['next_digits'] = digits(ln); out.append(cur); cur = None
        prevret = (k, n, digits(ln), ln)
    elif ln.startswith('RA DP1'):
        if cur is not None: cur['other_ra'].append('DP1')
        m = re.search(r'r=(\d+) face=(\d+) face%3=(\d+) below0=(-?\d+)', ln)
        r, face, fm, b0 = map(int, m.groups())
        d = prevret[2]
        k = len(d)
        while k > 0 and d[k - 1].startswith('3.'): k -= 1
        V = d[k:]; feeder = d[k - 1] if k > 0 else 'root'
        hroot = sum(1 for x in d[:k] if x.startswith('D'))
        cur = dict(idx=nd1, root=prevret[0], n=prevret[1], r=r, face=face, fm=fm, z=b0, V=len(V), s=(V[0] if V else '-'),
                   feeder=feeder, pre=d, rbs=[], other_ra=[], hroot=hroot)
        nd1 += 1
    elif ln.startswith('RA ') and cur is not None:
        t = ln.split()[1]
        cur['other_ra'].append(t + ('' if t != 'CUT' else re.search(r'r=(\d+)', ln).group(0)))
    elif ln.startswith('RB') and cur is not None:
        f = ln.split(); dv = int(re.search(r'dV=(\d+)', ln).group(1))
        if f[1] == 'DW3': tag = 'W' + re.search(r'face=(\d+)', ln).group(1)
        else:
            ex = re.search(r'exit=(\w+)', ln).group(1); tag = ex[0]
            if ex == 'S': tag += re.search(r' f=(\d+)', ln).group(1)
            if ex == 'C': tag += re.search(r' e=(\d+)', ln).group(1)
        cur['rbs'].append((tag, dv))
    elif ln.startswith('G1') or ln.startswith('G2') or ln.startswith('HALT'):
        print('!!!', ln)
print('#  root   n    r  face z  |V| s    feeder hroot  cascade(RB:dV)                         N_act  log2clock  next_n  drop  otherRA')
viol = 0
for c in out:
    nact = (c['rbs'][-1][1] - 1) if c['rbs'] else 0
    clock = 4 ** (c['r'] + 1) - 1
    if nact >= clock: viol += 1
    casc = ' '.join('%s:%d' % x for x in c['rbs'])
    drop = c['n'] + 3 - c['next_n']
    print('%-3d %-5d %-4d %-3d %-4d %-2d %-3d %-4s %-6s %-5d %-40s %-6d %-9d %-7d %-5d %s' % (c['idx'], c['root'], c['n'], c['r'], c['face'], c['z'], c['V'], c['s'], c['feeder'], c['hroot'], casc, nact, 2 * (c['r'] + 1), c['next_n'], drop, ','.join(c['other_ra'])))
import math
mg=[(2*(c['r']+1)-math.log2((c['rbs'][-1][1] if c['rbs'] else 1)), c['idx']) for c in out]
print('D1 events', len(out), 'N_act >= clock:', viol, ' min margin log2(clock/(N_act+1)) = %.1f at event %d' % min(mg) if mg else '')
print('root-level resets (next_n < n+3):', sum(1 for c in out if c.get('next_n',0) < c['n']+3), ' root-fed D1 (feeder=root):', sum(1 for c in out if c['feeder']=='root'))
print('other RAs before next RET:', sum(1 for c in out if c['other_ra']))
if len(sys.argv) > 2:
    for c in out: print('PRE', c['idx'], ' '.join(c['pre'])); print('NXT', c['idx'], ' '.join(c['next_digits']))
