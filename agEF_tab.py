# agEF_tab.py (agent EF): text only. Per-epoch table from agEF_acc output: python3 agEF_tab.py out.txt
import re,math,sys
# text: per-epoch table from agEF_acc output (last EPOCH line per a, FIRSTSTART per a), cumulative counters -> per epoch
ep={}; fs={}
for l in open(sys.argv[1]):
    if l.startswith('EPOCH '):
        a=int(re.search(r'a=(\d+)',l).group(1)); kv=dict(re.findall(r'(\w+)=(\d+)',l)); ep[a]=kv
    if l.startswith('FIRSTSTART'):
        a=int(re.search(r'a=(\d+)',l).group(1)); kv=dict(re.findall(r'(\w+)=(-?\d+)',l)); fs[a]=kv
lg=lambda t: math.log10(int(t))
print('| a | log10 t (epoch start) | log10 t (first START) | U tokens m | C digits d | ovf | front steps | STARTs | k=2 ENDs | tail visits | ES bad | explicit steps |')
print('|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
keys=['ovf','diss','start','k2','visits','esbad','explicit']
A=sorted(ep)
for i,a in enumerate(A):
    if a+1 not in ep: break
    nxt=ep[a+1]; cur=ep[a]
    d={k:int(nxt[k])-int(cur[k]) for k in keys}
    f=fs.get(a)
    print('| %d | %.2f | %s | %s | %s | %d | %d | %d | %d | %d | %d | %d |'%(a,lg(cur['t']),'%.2f'%lg(f['t']) if f else '-',f['m'] if f else '-',f['d'] if f else '-',d['ovf'],d['diss'],d['start'],d['k2'],d['visits'],d['esbad'],d['explicit']))
