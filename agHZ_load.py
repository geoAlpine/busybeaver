# text only: parse existing C outputs into records (a, nz, right-list of (pos,tok) for non-4 tokens, src)
import re,gzip,sys
S='/tmp/claude-1000/s/446330069410/scratchpad'
def parse_right(s):
    out=[]
    for m in re.finditer(r'(\d+):(\d+[HL])',s): out.append((int(m.group(1)),m.group(2)))
    return out
def word_right(toks,D=80):
    n=len(toks); return [(n-1-i,toks[i]) for i in range(n-1,max(-1,n-1-D),-1) if not toks[i].startswith('4')]
def real():
    R={}
    def fvw(lines):
        for l in lines:
            if l.startswith('FVW a='):
                p=l.split(); a=int(p[1][2:]); nz=int(p[3][3:]); toks=[x for x in p[4:] if x!=':']
                yield a,nz,toks
    for a,nz,t in fvw(open(S+'/ht/h22.txt',errors='replace')): R[a]=(nz,t)
    for a,nz,t in fvw(l.decode(errors='replace') for l in gzip.open(S+'/fz/ck/r24.txt.gz')): R[a]=(nz,t)
    # whole-word runs from real W_25, W_26 reproduce real W_26, W_27 (AGHR); their FVW a=15 is W_{a+1}
    for k in (25,26,27,28):
        for a,nz,t in fvw(open(S+'/hr/r%d.txt'%k,errors='replace')): R[a]=(nz,t)
    return R
def fwd800():
    R={}
    for l in open(S+'/fv/fwd_800.txt'):
        m=re.match(r'e=(\d+) nz=(\d+) V=([\d.]+) .*right: (.*)',l)
        if m: R[23+int(m.group(1))]=(int(m.group(2)),float(m.group(3)),parse_right(m.group(4)))
    return R
def it300():
    R={};E={}
    for l in open(S+'/fz/it300.txt'):
        m=re.match(r'\s+W_(\d+) nz=(\d+) right: (.*)',l)
        if m: R[int(m.group(1))]=(int(m.group(2)),parse_right(m.group(3))); continue
        m=re.match(r'a=(\d+) blk=(\d+)/(\d+) end:\[(.*?)\] curk=\[(.*?)\] first:\[(.*?)\]',l)
        if m: E[int(m.group(1))]=(m.group(2)+'/'+m.group(3),m.group(4),m.group(5).split(),m.group(6))
    return R,E
def w300():
    R={}
    for l in open(S+'/gc/w_k300.txt'):
        p=l.split(); R[int(p[0][2:])]=p[1:]
    return R
