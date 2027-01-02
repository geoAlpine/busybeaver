# agHU_fill.py (agent HU, 2027-01-02): builds a start val (hex) for agHO_trace from a real V line value: real top T bits, a periodic fill, real low KEEP bits.
# usage: python3 -I agHU_fill.py <hex val> <p100|p1000|p110|p1110|rnd|cyc|run2|cycinv> <KEEP> <T>. String work only; no machine steps.
import sys
V=sys.argv[1].rjust(494,'0'); mode=sys.argv[2]; keep=int(sys.argv[3])
cyc='111001010010100011111101001110100111'; run2w='1111111001010010100010101010010101000101001110'
nb=494*4
pat={'p100':'100','p1000':'1000','p1110':'1110','p110':'110','rnd':None,'cyc':cyc,'run2':run2w,'cycinv':''.join('1' if c=='0' else '0' for c in cyc)}[mode]
import random
random.seed(7)
if pat is None: pat=''.join(random.choice('01') for _ in range(4000))
top=(pat*(nb//len(pat)+2))[:nb]          # top-down bits
real=bin(int(V,16))[2:].zfill(nb)
T=int(sys.argv[4]) if len(sys.argv)>4 else 0
bits=real[:T]+top[T:nb-keep]+(real[nb-keep:] if keep else "")
print(hex(int(bits,2))[2:].rjust(494,'0'))
