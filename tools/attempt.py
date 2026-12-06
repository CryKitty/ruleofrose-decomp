#!/usr/bin/env python3
"""One try at a function, compactly: tools/work.py's check with a try budget,
refusal of repeated code, and a short report.

    tools/.venv/Scripts/python.exe tools/attempt.py <file> <func>          # check the scratch file
    tools/.venv/Scripts/python.exe tools/attempt.py <file> <func> --status # history only, no compile
    tools/.venv/Scripts/python.exe tools/attempt.py <file> <func> --reset  # forget the history

Edit build/work/<file>/<func>.cpp as with work.py (the first call writes
it). Each call:

- hashes the scratch file from its "// ---- declarations" line down
  (comments and spacing ignored) and refuses, without compiling, code that
  was already tried, naming the try it repeats;
- runs work.py's check and prints at most --lines lines of it, under one
  header line: try number, edits now, best so far, tries without gain;
- after --stall tries in a row without lowering the best edits count, or
  --max tries in all, says STOP and refuses further tries; the function
  goes into the coordinator's hard list (build/workers/hard.tsv in the main
  checkout; tools/hard.py turns it into notes/HARD.md). Then keep the best
  try: work.py <file> <func> --keep, and commit it with its Blocker line.

History: build/work/<file>/<func>.attempts.tsv (try, hash, edits, time).
Exit status: 0 checked, 1 compile error, 2 STOP, 3 repeated code, 4 MATCH.
"""
import argparse
import hashlib
import re
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import work  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
NO_SCORE = 1 << 30


def main_checkout():
    common = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"],
                            cwd=ROOT, capture_output=True, text=True).stdout.strip()
    return Path(common).parent if common else ROOT


def normalized(text):
    """The code that matters: from the declarations marker down, without
    comments, with spacing collapsed (a reformat is not a new try)."""
    i = text.find(work.DECL)
    text = text[i:] if i >= 0 else text
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    return re.sub(r"\s+", " ", text).strip()


def load(hist):
    rows = []
    if hist.exists():
        for ln in hist.read_text(encoding="utf8").splitlines():
            p = ln.split("\t")
            if len(p) >= 3 and p[0].isdigit():
                rows.append((int(p[0]), p[1], int(p[2])))
    return rows


def summary(rows):
    """(best edits, try of the best, tries in a row without lowering it)."""
    best, best_at, stall = NO_SCORE, 0, 0
    for n, _, s in rows:
        if s < best:
            best, best_at, stall = s, n, 0
        else:
            stall += 1
    return best, best_at, stall


def fmt(s):
    return "none" if s >= NO_SCORE else ("MATCH" if s == 0 else f"{s} edits")


def log_hard(name, fn, rows, why, last):
    """One line in the main checkout's build/workers/hard.tsv, and the last
    diff next to it, for the coordinator's notes/HARD.md."""
    main = main_checkout()
    best, best_at, _ = summary(rows)
    worker = ROOT.name.removeprefix("ror-wt-") if ROOT != main else "main"
    d = main / "build/workers"
    d.mkdir(parents=True, exist_ok=True)
    with open(d / "hard.tsv", "a", encoding="utf8", newline="\n") as f:
        f.write(f"{time.strftime('%Y-%m-%d %H:%M')}\t{name}\t{fn}\t{worker}\t{len(rows)}\t{best}\t{why}\n")
    diff = main / "build/hard" / name / f"{fn}.txt"
    diff.parent.mkdir(parents=True, exist_ok=True)
    diff.write_text(f"# {name} {fn}: {why}; best {fmt(best)} at try {best_at} ({worker})\n" + last,
                    encoding="utf8", newline="\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("name")
    ap.add_argument("function")
    ap.add_argument("--max", type=int, default=25, help="tries in all (default 25)")
    ap.add_argument("--stall", type=int, default=4, help="tries in a row without a better best (default 4)")
    ap.add_argument("--lines", type=int, default=25, help="lines of work.py output to show (default 25; R36)")
    ap.add_argument("--status", action="store_true")
    ap.add_argument("--reset", action="store_true")
    a = ap.parse_args()
    name = a.name.removeprefix("src/").removesuffix(".cpp")
    fn = a.function
    scratch = work.WORK / name / f"{fn}.cpp"
    hist = work.WORK / name / f"{fn}.attempts.tsv"
    if a.reset:
        hist.unlink(missing_ok=True)
        print("history cleared")
        return 0
    rows = load(hist)
    best, best_at, stall = summary(rows)
    if a.status:
        print(f"{name} {fn}: {len(rows)} tries, best {fmt(best)} (try {best_at}), {stall} without gain")
        return 0
    if not scratch.exists():
        # the first call: work.py writes the scratch file and checks the draft
        r = subprocess.run([sys.executable, str(ROOT / "tools/work.py"), name, fn],
                           cwd=ROOT, capture_output=True, text=True)
        print("\n".join((r.stdout + r.stderr).strip().splitlines()[:a.lines]))
        print(f"scratch file: {scratch.relative_to(ROOT).as_posix()} (edit under '{work.FUNC}', then run attempt.py again)")
        return 0
    if len(rows) >= a.max or (rows and stall >= a.stall and best > 0):
        print(f"STOP: {fn} already used {len(rows)} tries (best {fmt(best)} at try {best_at}). "
              f"Keep the best: work.py {name} {fn} --keep, commit with a Blocker line, move on.")
        return 2
    h = hashlib.sha256(normalized(scratch.read_text(encoding="utf8", errors="replace")).encode()).hexdigest()[:16]
    for n, hh, s in rows:
        if hh == h:
            print(f"REPEAT: this code is try {n} again ({fmt(s)}); not compiled. Change something real.")
            return 3
    r = subprocess.run([sys.executable, str(ROOT / "tools/work.py"), name, fn],
                       cwd=ROOT, capture_output=True, text=True)
    out = (r.stdout + r.stderr).rstrip()
    lines = out.splitlines()
    status = re.compile(rf"^\s*0x[0-9A-F]+ {re.escape(fn)}\s+0x[0-9a-f]+\s+(.*)$")
    st = next((m.group(1).strip() for m in map(status.match, lines) if m), None)
    score = work.score(st) if st else NO_SCORE
    n = len(rows) + 1
    with open(hist, "a", encoding="utf8", newline="\n") as f:
        f.write(f"{n}\t{h}\t{score}\t{time.strftime('%H:%M:%S')}\n")
    rows.append((n, h, score))
    best, best_at, stall = summary(rows)
    gain = "new best" if best_at == n and score < NO_SCORE else f"{stall} without gain"
    head = f"try {n}/{a.max}: {fmt(score) if st else 'does not compile'}; best {fmt(best)} (try {best_at}); {gain}"
    print(head)
    shown = lines[:a.lines]
    print("\n".join(shown))
    if len(lines) > a.lines:
        print(f"... {len(lines) - a.lines} more lines (work.py {name} {fn} shows them)")
    if st and score == 0:
        whole = "object matches too" if "not the whole object" not in out else "but NOT the whole object"
        print(f"MATCH ({whole}): work.py {name} {fn} --done, then commit with a Technique line")
        return 4
    if n >= a.max or stall >= a.stall:
        why = f"{n} tries" if n >= a.max else f"{stall} tries without gain"
        log_hard(name, fn, rows, why, "\n".join(lines[:120]) + "\n")
        print(f"STOP ({why}): work.py {name} {fn} --keep, commit as NON_MATCHING with "
              f"-m \"Blocker: <kind>: <what differs>\", next function. Logged for notes/HARD.md.")
        return 2
    if stall == a.stall - 1:
        print("one more try without gain stops this function: change approach (see docs/WORKER_CHEATSHEET.md)")
    return 0 if st else 1


if __name__ == "__main__":
    sys.exit(main())
