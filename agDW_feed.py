# agDW_feed.py (agent DW): summarizer only. Reads agDU_ra RET lines ("RET t=.. L: | R: .1 aN .1 X..."), parses X with
# agDU_parse.parse, and prints: t, n, the digit list, the end segment, the feeding digit of the last D3 block and the
# state s of that block's first D3 (AGDU Corollary DU-4').
import sys, importlib.util
spec = importlib.util.spec_from_file_location('p', __file__.replace('agDW_feed.py', 'agDU_parse.py'))
src = open(spec.origin).read().split('for line in open')[0]
ns = {}; exec(src, ns)
for line in open(sys.argv[1]):
    if not line.startswith('RET'): continue
    f = line.split(); t = int(f[1][2:])
    if t < int(sys.argv[2]): continue
    toks = f[f.index('R:') + 1:]
    if toks[0] != '.1': continue
    n = int(toks[1][1:]); X = toks[3:] if len(toks) > 3 else []
    d, e = ns['parse'](ns['cells'](X) + '0' * 8)
    i = len(d)
    while i > 0 and d[i - 1].startswith('3.'): i -= 1
    feed = d[i - 1] if i > 0 else 'root'
    s = d[i][2] if i < len(d) else '-'
    print(t, 'n=%d' % n, 'feed=%s' % feed, 's=%s' % s, 'blocklen=%d' % (len(d) - i), '|', ' '.join(d), '|', e)
