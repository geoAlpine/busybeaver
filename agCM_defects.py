# agCM_defects.py (agent CM): reads agCM_at output, prints the tape with aligned (11100)^k runs as .k (no machine steps).
# summarise agCM_at output: show tape as background-relative defects. Background = 11100 with phase chosen per segment.
import sys,re
def comp(tape):
    out=[];i=0;n=len(tape)
    while i<n:
        if tape.startswith('11100',i):
            j=i
            while tape.startswith('11100',j): j+=5
            k=(j-i)//5
            out.append('.' if k==1 else f'.{k}' ) ; i=j
        else:
            out.append(tape[i]); i+=1
    s=' '.join(out)
    return re.sub(r'(?<=[01]) (?=[01])','',s)
for line in sys.stdin:
    p=line.split()
    if p[0]=='HALT': print(line);continue
    t,st,h,lo,tape=p; h=int(h)-int(lo)
    print(t,st,'head',h, len(tape)); print('  ',comp(tape))
