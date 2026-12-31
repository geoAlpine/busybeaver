import sys
# parse lines "rec tape" into k0 d:k ... (summary of C output only)
for line in sys.stdin:
    r,t=line.split(); out=[]; i=0; n=len(t); first=True
    while True:
        k=0
        while i+1<n and t[i]=='0' and t[i+1]=='1': k+=1; i+=2
        out.append(str(k) if first else ':'+str(k)); first=False
        if i>=n: break
        out.append(' '+t[i]); i+=1
    print(r,''.join(out))
