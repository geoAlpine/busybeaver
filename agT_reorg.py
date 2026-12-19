#!/usr/bin/env python3
"""agT_reorg.py (agent T, 2026-12-19): candidate 1, tests of the reorganisation (overflow -> next clean epoch).
Python only builds tapes and reads the output of the C program _build/agT_ev (the machine runs in C):
  START=<tape> STOPCLEAN=<N> ZSTART=<z> agT_ev ...   runs from a clean overflow home (z, N, Y) and stops at the
  first clean home (no misaligned 1 on the right) whose (N, z) differs, printing CLEAN z N X Y (or HALT).
Subcommands:
  exh  z N1,N2,...        every Y < 2^(N+1) (exhaustive), prints z' N' D'=Y-X and checks D'<2^N', D'=0
  rnd  seed trials        random N in 2..40, z, Y with N-12..N+1 bits
  loc  seed P N LB z      locality: P random low parts u (LB bits) x 4 random high parts; finds s with
                          D' - floor(Y/2^s) constant over the high parts
"""
import sys, random, subprocess, os, collections
EV = os.path.join(os.path.dirname(os.path.abspath(__file__)), '_build', 'agT_ev')
def tape(N, z, Ybits):   # clean overflow home: $ 11 (11)^N z 1011 [A]0 (y00)...
    return '11' + '11' * N + str(z) + '1011' + 'a' + ''.join('100' if b else '000' for b in Ybits) + '0' * 12
def val(b): return int(b[::-1], 2) if b else 0
def run(N, z, Yv, timeout=300):
    Y = [(Yv >> i) & 1 for i in range(Yv.bit_length())]
    env = dict(os.environ, START=tape(N, z, Y), STOPCLEAN=str(N), ZSTART=str(z))
    out = subprocess.run([EV, '400000000', '100000'], env=env, capture_output=True, text=True, timeout=timeout).stdout
    p = out.strip().split('\n')[-1].split()
    if p and p[0] == 'CLEAN': return ('CLEAN', int(p[1][2:]), int(p[2][2:]), val(p[4][2:]) - val(p[3][2:]))
    return ('OTHER', ' '.join(p))
def t1(v):
    k = 0
    while (v >> k) & 1: k += 1
    return k
if __name__ == '__main__':
    cmd = sys.argv[1]
    if cmd == 'exh':
        z = int(sys.argv[2])
        for N in map(int, sys.argv[3].split(',')):
            for Yv in range(2 ** (N + 1)):
                r = run(N, z, Yv)
                if r[0] == 'CLEAN': print(N, z, Yv, t1(Yv), 'CLEAN', r[1], r[2], r[3], int(r[3] < 2 ** r[2]), int(r[3] == 0), flush=True)
                else: print(N, z, Yv, t1(Yv), r[1][:80], flush=True)
    elif cmd == 'rnd':
        random.seed(int(sys.argv[2]))
        for t in range(int(sys.argv[3])):
            N = random.randint(2, 40); z = random.randint(0, 1); L = random.randint(max(1, N - 12), N + 1)
            Yv = random.getrandbits(L)
            r = run(N, z, Yv)
            print(N, z, Yv, t1(Yv), *r, flush=True)
    elif cmd == 'loc':
        random.seed(int(sys.argv[2])); NP, N, LB, z = map(int, sys.argv[3:7]); res = collections.Counter()
        for t in range(NP):
            u = random.getrandbits(LB); outs = []
            for h in range(4):
                Yv = ((random.getrandbits(N + 1 - LB) | (1 << (N - LB))) << LB) | u
                r = run(N, z, Yv); outs.append(None if r[0] != 'CLEAN' else (r[1], r[2], Yv, r[3]))
            if None in outs: res['halt/other'] += 1; continue
            if len(set(o[:2] for o in outs)) > 1: res["z',N' depend on high bits"] += 1; continue
            found = None
            for s in range(LB + 1):
                cs = set(o[3] - (o[2] >> s) for o in outs)
                if len(cs) == 1: found = (s, cs.pop()); break
            if found: res['local'] += 1; print("u=%s z'=%d dN=%d s=%d c=%d" % (bin(u)[2:].zfill(LB)[::-1], outs[0][0], outs[0][1] - N, found[0], found[1]), flush=True)
            else: res['no s <= LB'] += 1
        print(dict(res))
