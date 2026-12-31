# agFE_junc.py (agent FE): summary only. Reads the comment lines of agFE_rules.rule and lists the (lower block, upper block) junction types
# that occur in the generated whole-visit rules.  usage: python3 agFE_junc.py agFE_rules.rule
import re,sys,collections
pairs=collections.Counter()
for L in open(sys.argv[1]):
    m=re.match(r'# (FE_\S+): type (\S+), rows ([\d ]+),',L)
    if not m: continue
    name,typ,rows=m.group(1),m.group(2),list(map(int,m.group(3).split()))
    segs=name.split('_')[2:]
    end=name.split('_')[1]
    # label blocks top->bottom
    lab=[]; s=len(segs)
    for rw in rows:
        if rw==8: lab.append('bounce')
        elif rw==9: lab.append('R9')
        elif rw==10: lab.append('R10'); s-=1
        elif rw==3: lab.append('B_SL')
        elif rw==7: lab.append('B_DL')
        elif rw==5: lab.append('R5'); s-=2
        elif rw==1: lab.append('R1(%s)'%('1' if segs[s-1]=='Z1' else 'g')); s-=1
        else: lab.append('R%d'%rw); s-=1
    assert s==0,(name,rows)
    for u,l in zip(lab,lab[1:]): pairs[(l,u)]+=1
for (l,u),c in sorted(pairs.items()): print('lower %-7s upper %-7s  %d rules'%(l,u,c))
print(len(pairs),'junction types')
