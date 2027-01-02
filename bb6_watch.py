#!/usr/bin/env python3
"""bb6_watch.py -- keep our work independent of the community's, but never duplicate it.

Read-only. It downloads nothing but public files and sends nothing about us
(plain HTTPS GET / git fetch with a generic client name).

What it does:
  1. Updates a shallow clone of BusyCoq (branch BB6) in _bbdata/busycoq (gitignored).
  2. Reads verify/BB6Holdouts.v (the maintained BB(6) holdout list) and canonicalises it
     (TNF + left-right reversal, bb6_holdouts.canonical).
  3. For every machine in bb6_targets.txt: is it still a holdout?  Which BusyCoq files
     mention it (any isomorphic form), and by which commit were they last changed?
  4. Lists BusyCoq commits since the last run (titles only).
  5. Writes _bbdata/watch_latest.txt and appends one line to _bbdata/watch_log.txt.

Exit status: 0 = every active target is still a holdout; 2 = an active target left the list
(stop work on it and read the proof); 1 = the check itself failed (network etc.).

Usage:  python3 bb6_watch.py            (before starting any agent on a machine)
        python3 bb6_watch.py M          (check one extra machine string M as well)
"""
import os, re, subprocess, sys, datetime

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from bb6_holdouts import canonical  # noqa: E402

DATA = os.path.join(HERE, "_bbdata")
CLONE = os.path.join(DATA, "busycoq")
URL = "https://github.com/ccz181078/busycoq.git"
BRANCH = "BB6"
LIST = os.path.join(CLONE, "verify", "BB6Holdouts.v")
STATE = os.path.join(DATA, "watch_lastcommit.txt")
TM_RE = re.compile(r"(?:[01-][RL-][A-F-]){2}(?:_(?:[01-][RL-][A-F-]){2}){5}")


def git(*args, cwd=CLONE):
    env = dict(os.environ, GIT_TERMINAL_PROMPT="0")
    return subprocess.run(["git", *args], cwd=cwd, env=env, check=True,
                          capture_output=True, text=True, timeout=600).stdout


def update_clone():
    os.makedirs(DATA, exist_ok=True)
    if not os.path.isdir(os.path.join(CLONE, ".git")):
        git("clone", "-q", "--depth", "200", "-b", BRANCH, URL, CLONE, cwd=DATA)
    else:
        git("fetch", "-q", "--depth", "200", "origin", BRANCH)
        git("reset", "-q", "--hard", "FETCH_HEAD")   # a private read-only mirror: nothing of ours lives here


def load_targets(extra):
    out = []
    for line in open(os.path.join(HERE, "bb6_targets.txt")):
        f = line.split()
        if len(f) >= 2 and TM_RE.fullmatch(f[1]):
            out.append((f[0], f[1], f[2] if len(f) > 2 else "active"))
    for m in extra:
        out.append(("arg", m, "active"))
    return out


def mentions(targets):
    """canonical form -> list of (file, last commit) for every .v file naming an isomorphic machine."""
    want = {canonical(m): name for name, m, _ in targets}
    hits = {name: [] for name, _, _ in targets}
    vdir = os.path.join(CLONE, "verify")
    for fn in sorted(os.listdir(vdir)):
        if not fn.endswith(".v") or fn in ("BB6Holdouts.v",) or fn.startswith("Enumerate"):
            continue
        txt = open(os.path.join(vdir, fn), errors="replace").read()
        found = set()
        for s in set(TM_RE.findall(txt)):
            try:
                c = canonical(s)
            except Exception:
                continue
            if c in want:
                found.add(want[c])
        for name in found:
            last = git("log", "-1", "--format=%h %ad %s", "--date=short", "--", "verify/" + fn).strip()
            hits[name].append((fn, last))
    return hits


def main():
    extra = sys.argv[1:]
    try:
        update_clone()
        holdouts = {canonical(s) for s in TM_RE.findall(open(LIST).read())}
    except Exception as e:
        print("WATCH FAILED:", e)
        return 1
    head = git("log", "-1", "--format=%h %ad", "--date=iso").strip()
    prev = open(STATE).read().strip() if os.path.exists(STATE) else ""
    new = git("log", "--format=%h %ad %s", "--date=short", f"{prev}..HEAD").strip() if prev else ""
    targets = load_targets(extra)
    hits = mentions(targets)

    now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
    lines = [f"bb6_watch {now}  BusyCoq BB6 @ {head}  holdouts in BB6Holdouts.v: {len(holdouts)}"]
    gone = []
    for name, m, st in targets:
        alive = canonical(m) in holdouts
        if not alive and st == "active":
            gone.append(name)
        lines.append(f"  {name:4s} {st:6s} {'HOLDOUT' if alive else 'DECIDED (not in list)':22s} {m}")
        for fn, last in hits[name]:
            lines.append(f"         mentioned in verify/{fn}  (last change {last})")
    if prev:
        lines.append(f"BusyCoq commits since last run ({prev}):" + ("" if new else " none"))
        lines += ["  " + l for l in new.splitlines()[:40]]
    if gone:
        lines.append("!! ACTIVE TARGET DECIDED ELSEWHERE: " + ", ".join(gone)
                     + " -- stop work on it, read the proof, mark it closed in bb6_targets.txt")
    report = "\n".join(lines)
    print(report)
    open(os.path.join(DATA, "watch_latest.txt"), "w").write(report + "\n")
    with open(os.path.join(DATA, "watch_log.txt"), "a") as f:
        f.write(f"{now} {head} holdouts={len(holdouts)} gone={','.join(gone) or '-'}\n")
    open(STATE, "w").write(git("rev-parse", "--short", "HEAD").strip())
    return 2 if gone else 0


if __name__ == "__main__":
    sys.exit(main())
