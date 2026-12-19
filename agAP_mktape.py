# agAP_mktape.py (agent AP, 2026-12-19): expand a rule_check form (one line, variables m, n) for given m, n into the plain
# tape string "<L>[S]<R>" read by agAP_scan.  String processing only (no machine steps).
import sys, re
def expand(line, vals):
    toks = line.split(); st = toks[0]; out = []
    for t in toks[1:]:
        if t == '$': continue
        if t == '|': out.append('[' + st + ']'); continue
        if '^' in t:
            w, e = t.split('^'); k = 0
            for term in e.split('+'):
                m = re.match(r'(\d*)([nmp]?)$', term); c = int(m.group(1)) if m.group(1) else 1
                k += c * vals[m.group(2)] if m.group(2) else c
            out.append(w * k)
        else: out.append(t)
    return ''.join(out)
if __name__ == '__main__':
    s = expand(open(sys.argv[1]).read().strip(), {'m': int(sys.argv[2]), 'n': int(sys.argv[3]), 'p': 0})
    h = s.index('['); print(s[:h].lstrip('0') + s[h:h + 3] + s[h + 3:].rstrip('0'))
