# agFG_state.py (agent FG, 2026-12-31): print an agFC_m08 / agFG_casc state file (t, state, head, tape). Reads bytes only; no machine steps.
import sys, struct
b=open(sys.argv[1],'rb').read()
st,=struct.unpack_from('<i',b,0); h,=struct.unpack_from('<q',b,4); tlo,thi=struct.unpack_from('<QQ',b,12)
lo,hi=struct.unpack_from('<qq',b,28); off=28+16+8+8+4+4+4+19*8
cells=b[off:off+hi-lo+1]; t=tlo+(thi<<64)
s=''.join('[%d]'%x if lo+i==h else str(x) for i,x in enumerate(cells))
print('t=',t,'state=','ABCDEF'[st],'h-lo=',h-lo,'width=',hi-lo+1)
print(s)
