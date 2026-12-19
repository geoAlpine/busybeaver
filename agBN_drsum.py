"""agBN_drsum.py META OUT (agent BN): pairs agBN_drive.py's expected Q with agBN_sim's result; counts Q-matches, BAD, event lists."""
import sys, collections
cnt = collections.Counter(); allev = collections.Counter(); badq = []
for a, b in zip(open(sys.argv[1]), open(sys.argv[2])):
    nm, par, qs, qt = a.split(); f = b.split(); d = dict(x.split('=', 1) for x in f[1:] if '=' in x)
    ok = f[0] == 'OK' and d['state'] == qs and d['tape'] == (qt if qt else '-')
    cnt[(nm, ok, d['BAD'])] += 1; allev[d['ev']] += 1
    if not ok and len(badq) < 5: badq.append((nm, par))
tot = sum(cnt.values()); okn = sum(v for k, v in cnt.items() if k[1]); bad = sum(v for k, v in cnt.items() if k[2] != '0')
print('lives', tot, 'Q-match', okn, 'BAD', bad, 'rules', len(set(k[0] for k in cnt)))
for e, v in allev.most_common(): print(' ', v, e)
if badq: print('mismatch', badq)
