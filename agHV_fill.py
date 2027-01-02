# agHV_fill.py (agent HV, 2027-01-02): builds a start V line for agHV_trace from a real V line: val's bits at heights
# [KEEP, top) are replaced, where top = eV - T for a GEN fill (agHV_gen digits, depth T+1.. of R, height eV - depth)
# and top = 2nu - T for a periodic fill.  String work only; no machine steps.
# usage: python3 -I agHV_fill.py <Vline file> <Rline file> <GEN file | p100 | p1000 | p1110 | p01> <T> <KEEP> [BOTPAT:B]
# optional BOTPAT:B overwrites heights [0, B) with the periodic BOTPAT read top-down (an adversarial non-fossil bottom).
import sys, re
vl = open(sys.argv[1]).read().strip(); rl = open(sys.argv[2]).read().split(); src = sys.argv[3]; T = int(sys.argv[4]); KEEP = int(sys.argv[5])
m = re.search(r'nu=(\d+) val=([0-9a-f]+)', vl); nu = int(m.group(1)); hexv = m.group(2); nb = 2 * nu
bits = list(bin(int(hexv, 16))[2:].zfill(nb))        # bits[0] = height nb-1
eV = int(rl[2])
if src.startswith('p') and not src.endswith('.txt'):
    pat = src[1:]; top = nb - T
    for i, h in enumerate(range(top - 1, KEEP - 1, -1)): bits[nb - 1 - h] = pat[i % len(pat)]
else:
    g = [l.split()[1] for l in open(src) if l.startswith('GEN ')][0]
    for k, d in enumerate(g):
        h = eV - T - 1 - k
        if h < KEEP: break
        if h < nb: bits[nb - 1 - h] = d
if len(sys.argv) > 6:
    bp, B = sys.argv[6].split(':'); B = int(B)
    for i, h in enumerate(range(B - 1, -1, -1)): bits[nb - 1 - h] = bp[i % len(bp)]
nv = hex(int(''.join(bits), 2))[2:].rjust(len(hexv), '0')
print(vl.replace('val=' + hexv, 'val=' + nv))
