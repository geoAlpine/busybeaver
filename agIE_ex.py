# agIE_ex.py (agent IE, 2027-01-02): text only.  Usage: python3 agIE_ex.py HEADINDEX IBD_FILES... > lines for agIE_sig cmp
# text only: expand the IBD records of agIB_seg output into plain crossing strings, one eat per line: "k c rec_0 .. rec_k"
import sys,re
want=sys.argv[1]  # head index to keep, e.g. 2
def expand(p):
    if p=='.': return '.'
    out=[]
    for it in p.split(','):
        if it.endswith('!'): raise ValueError
        m=re.match(r'^\((.*);(.*)\)\*(\d+)$',it)
        if m: out.append((m.group(1)+m.group(2))*int(m.group(3))); continue
        m=re.match(r'^(.*)\*(\d+)$',it)
        if m: out.append(m.group(1)*int(m.group(2))); continue
        out.append(it)
    return ''.join(out)
sk=0
for fn in sys.argv[2:]:
    for line in open(fn,errors='replace'):
        if not line.startswith('IBD '): continue
        head,rest=line.rstrip('\n').split(' : '); f=dict(kv.split('=',1) for kv in head.split()[1:])
        if f['h']!=want: continue
        w,c=f['tok'].split('/')
        if w.endswith('o'): sk+=1; continue
        k=(int(w)-4)//2; bd=[x.split('=',1)[1] for x in rest.split()]
        try: recs=[expand(p) for p in bd[1:k+2]]
        except ValueError: sk+=1; continue
        print(k,c,' '.join(recs))
print('skipped',sk,file=sys.stderr)
