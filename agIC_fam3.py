# text only (agent IC): appends to agIC_fam.rule the 4-run carry rules CH1/CH0 and one concrete rule K* per cluster-cut visit that is not a
# family member (reads fam1.json and the cluster-cut traces c_*.txt, C output of agIC_trace).
import json,glob
J=json.load(open('fam1.json')); mem=set((m['s'],m['IN']) for m in J['members'])
vis={}
for f in sorted(glob.glob('c_*.txt')):
    for l in open(f):
        if l.startswith('SEG'):
            x=l.split(); IN=x[10].ljust(len(x[12]),'0'); vis.setdefault((x[4][3],x[7][-1],IN),(x[6][3],x[12],int(x[8][6:])))
sp=lambda w:' '.join(w)
o=open('agIC_fam.rule','a')
o.write('# CH1/CH0: a call into (4H)^n 4L (window after the first 3 cells of the 4L) with left cell 1/0: every 4H passes the carry, the 4L absorbs.\n')
o.write('RULE CH1 INDUCTION n\nP E 1 | 0101^n 0 1 1\nQ D | 1 0111^n 0 1 0\nBASE\nSTEP 5\nINDSTEP\nSTEP 4\nAPPLY CH1\nSTEP 4\nEND\n')
o.write('RULE CH0 INDUCTION n\nP E 0 | 0101^n 0 1 1\nQ D | 0 0111^n 0 1 0\nBASE\nSTEP 5\nINDSTEP\nSTEP 4\nAPPLY CH1 n:=n\nSTEP 4\nEND\n')
o.write('# K*: the remaining distinct cluster-cut visits of the traced epochs (no cluster block in them), as concrete rules.\n')
n=0
for (s,c,IN),(t,OUT,k) in vis.items():
    if (s,IN) in mem: continue
    o.write('RULE K%d DIRECT\nP %s %s | %s\nQ %s | %s %s\nSTEP %d\nEND\n'%(n,s,c,sp(IN),t,c,sp(OUT),k)); n+=1
print('K rules',n)
