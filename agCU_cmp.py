"""agCU_cmp.py (agent CU, 2026-12-20).  Text only.  Reads configurations of CN's phase-2 forms and reduces each to
(form, d = left counter digits [x11 cells: 111 -> 1, 011 -> 0, form literal stripped], P = passed words head first
[z = 001010, o = 101010], X = remnant, r = remaining right words after X).
  python3 agCU_cmp.py feat  < lines      lines: 'MEMBER form step left|right' (agCU_formhit) or '  HALT form step N: S left | right' (agCU_mem)
"""
import sys
LIT = {'A': '1', 'B': '01'}
def feat(form, state, L, R):
    lit = LIT.get(state, '')
    if lit and L.endswith(lit): L = L[:len(L) - len(lit)]
    L = L.lstrip('0')
    while len(L) % 3: L = '0' + L
    d = ''.join({'111': '1', '011': '0'}.get(L[i:i+3], '?') for i in range(0, len(L), 3))
    R = R.rstrip('0')
    k = 7 if R[:7] in ('0101010', '0001010') else (4 if R.startswith('1010') and state == 'E' else 0)
    head = R[:k]; P = R[k:]; ws = ''
    while P[:6] in ('001010', '101010'): ws += 'z' if P[:6] == '001010' else 'o'; P = P[6:]
    for X in ('00100010', '00101010', '00101', '001'):
        if P.startswith(X): break
    else: X = '?'
    rest = P[len(X):]
    return form, state, head, d, ws, X, (len(rest) + 5) // 6
def parse(line):
    a = line.split()
    if 'MEMBER' in a:
        i = a.index('MEMBER'); form = a[i + 1]; L, R = a[i + 3].split('|'); return a[:i], feat(form, None or form[2], L, R)
    if 'HALT' in a:
        i = a.index('HALT'); form = a[i + 1]; st = a[i + 4]; L = a[i + 5]; j = a.index('|'); R = a[j + 1]
        if j == i + 5: L = ''
        return ['HALT', a[i + 3].rstrip(':')], feat(form, st, L, R)
    return None, None
if __name__ == '__main__':
    for line in sys.stdin:
        pre, f = parse(line)
        if f: print(' '.join(pre), *[x if x != '' else '-' for x in map(str, f)])
