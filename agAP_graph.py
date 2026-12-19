# agAP_graph.py (agent AP, 2026-12-19): explore the graph of phase templates of machine #9 (OBSERVED only).
# A template is identified by agAP_tpl's canonical shape hash.  For a template with period change dx (< 0) and its REF tape,
# the phase ends are the tapes REF with U count C0 + k (k = 0..|dx|-1) and V count N0 + par (par = 0, 1); for each, agAP_tpl
# (C, plain simulation) finds the template of the next phase.  New templates are added and explored in turn.
# This script only starts the C program and keeps tables (no machine steps here).
#   python3 agAP_graph.py OUTDIR N0 [MAXSTEPS] [JOBS]
import sys, os, subprocess, json
from concurrent.futures import ThreadPoolExecutor
OUT = sys.argv[1]; N0 = int(sys.argv[2]); MAX = sys.argv[3] if len(sys.argv) > 3 else '3e10'; JOBS = int(sys.argv[4]) if len(sys.argv) > 4 else 2
C0 = 20
os.makedirs(OUT, exist_ok=True)
TF = os.path.join(OUT, 'templates.json'); GF = os.path.join(OUT, 'graph.tsv')

def run_tpl(tape, minx, tag):
    fn = os.path.join(OUT, 'tape_%s.txt' % tag)
    open(fn, 'w').write(tape + '\n')
    env = dict(os.environ, MINX=str(minx))
    r = subprocess.run(['nice', '-n', '19', './_build/agAP_tpl', fn, MAX], capture_output=True, text=True, env=env)
    os.remove(fn)
    res = {'out': r.stdout.strip().split('\n')}
    for l in res['out']:
        if l.startswith('TPL'):
            f = l.split(); res['hash'] = f[1]; res['dev'] = int(f[3]); res['dx'] = int(f[5]); res['dy'] = int(f[7]); res['x'] = int(f[9]); res['y'] = int(f[11]); res['t'] = int(f[13])
        if l.startswith('REF'): res['ref'] = l.split()[1:]
    return res

def tape_of(ref, u, v):   # ref = [state, headcell, tokens...]
    st = ref[0]; s = []
    for t in ref[1:]:
        if '^' in t:
            w, k = t.split('^'); s.append(w * (u if len(w) == 20 else v))
        else: s.append(t)
    s = ''.join(s)
    return '[%s]%s' % (st, s)

def main():
    tpls = json.load(open(TF)) if os.path.exists(TF) else {}
    done = set()
    if os.path.exists(GF):
        for l in open(GF):
            f = l.split('\t'); done.add((f[0], int(f[1]), int(f[2])))
    if not tpls:   # seeds: the four base types from AJ's templates (tapes with m = 3000)
        for X in 'ABCD':
            tape = subprocess.run(['python3', 'agAP_mktape.py', 'agAJ_T_%s.txt' % X, '3000', '0'], capture_output=True, text=True).stdout.strip()
            r = run_tpl(tape, 0, 'seed' + X)
            tpls[r['hash']] = {'name': X, 'dx': r['dx'], 'dy': r['dy'], 'dev': r['dev'], 'ref': r['ref']}
        json.dump(tpls, open(TF, 'w'), indent=0)
    gf = open(GF, 'a')
    while True:
        todo = []
        for h, T in tpls.items():
            for k in range(-T['dx']):
                for par in (0, 1):
                    if (T['name'], k, par) not in done: todo.append((h, k, par))
        if not todo: break
        def job(a):
            h, k, par = a; T = tpls[h]; N = N0 + par
            r = run_tpl(tape_of(T['ref'], C0 + k, N), N // 4, '%s_%d_%d' % (T['name'], k, par))
            return a, r
        with ThreadPoolExecutor(JOBS) as ex:
            for (h, k, par), r in ex.map(job, todo):
                T = tpls[h]
                if 'hash' in r:
                    if r['hash'] not in tpls:
                        nm = 'V%d' % (sum(1 for x in tpls.values() if x['name'].startswith('V')) + 1)
                        tpls[r['hash']] = {'name': nm, 'dx': r['dx'], 'dy': r['dy'], 'dev': r['dev'], 'ref': r['ref']}
                        json.dump(tpls, open(TF, 'w'), indent=0)
                    nxt = tpls[r['hash']]['name']; info = 'x=%d y=%d t=%d' % (r['x'], r['y'], r['t'])
                else:
                    nxt = 'NONE'; info = ' / '.join(r['out'])[:200]
                gf.write('%s\t%d\t%d\t%s\t%s\n' % (T['name'], k, par, nxt, info)); gf.flush()
                done.add((T['name'], k, par))
main()
