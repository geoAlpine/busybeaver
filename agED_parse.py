import sys,re
RN=["1011","101100","101111","10110000","10110011","10111100","10111111","1011000000","1011000011","1011001100","1011001111","1011110000","1011110011","1011111100","1011111111"]
def rparse(s):
    # all parses of s into R-node-like tokens 1011 (00|11)^k, any k
    out=[];i=0
    while i<len(s):
        if s.startswith('1011',i):
            j=i+4
            while j+2<=len(s) and s[j:j+2] in('00','11') : j+=2
            out.append(s[i:j]); i=j
        else: return out, s[i:]
    return out,''
for line in open(sys.argv[1]):
    if not line.startswith('FULLTAPE'): continue
    t=line.split()[1]; s=line.split(': ')[1].strip(); L,R=s.split('[')
    a=0
    while L.startswith('11010'): L=L[5:]; a+=1
    # C: pairs; U is greedy 1011(00|11)* tokens; find split point so that the rest parses fully as U tokens
    best=None
    for c in range(0,len(L)+1,2):
        C=L[:c]
        if not all(C[i:i+2] in('00','11') for i in range(0,len(C),2)): break
        toks,rest=rparse(L[c:])
        if rest=='' : best=(C,toks)
    print(t,'prefix a=',a,'C=',best[0] if best else None,'U=',' '.join(best[1]) if best else L,'| front+N:',R)
    if best: print('   U widths',sorted(set(len(x) for x in best[1])), 'max',max(len(x) for x in best[1]))
