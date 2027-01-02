# text only: compares the plain-TM tape at the end of the epoch (agIC_trace ENDTAPE) with the accelerated simulator's next word (FVW) + tail S_nz
import re,sys,glob
S={}
for l in open('/home/bear/busybeaver/agFR_tail.rule'):
    pass
txt=open('/home/bear/busybeaver/agFR_tail.rule').read()
for m in re.finditer(r'RULE ZC(\d+)_0 DIRECT\nP E 0 \| ([01 ]+)\$',txt): S[int(m.group(1))]=m.group(2).replace(' ','')
ok=bad=0
for f in sorted(glob.glob('e_*.txt')):
    tag=f[2:-4]
    try: o=open('o_%s.txt'%tag,errors='replace').read()
    except: continue
    m=re.findall(r'^FVW a=(\d+) n=\d+ nz=(\d+) :(.*)$',o,re.M)
    et=[l for l in open(f) if l.startswith('ENDTAPE')]
    if not m or not et: continue
    a,nz,w=m[-1]; a=int(a)
    if a!=15: continue
    cells=''.join(('01'+'0'+'1'*(int(t[:-1])-3)) if t[-1]=='H' else ('0'+'1'*(int(t[:-1])-1)) for t in w.split())
    want=(cells+S[int(nz)]).rstrip('0'); tape=et[0].split(' : ')[1].strip().replace('[','').rstrip('0')
    r=tape.endswith(want); ok+=r; bad+=not r
    print(tag,'W_next+S%s matches plain tape end:'%nz,r,len(want))
print('ok',ok,'bad',bad)
