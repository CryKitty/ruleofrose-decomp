#!/usr/bin/env python3
"""Before a commit: every file including a header you changed must still match.

    tools/.venv/Scripts/python.exe tools/includers_check.py          # headers changed vs the main branch
    tools/.venv/Scripts/python.exe tools/includers_check.py src/mag/magscene.h ...

The merge (tools/merge_worker.sh) checks every .cpp that includes a touched
header, directly or through other headers, and refuses the batch when one
no longer matches. On 2026-12-01 a worker's change to mag/magscene.h broke
unk/DisplayMessage and the whole batch came back: this runs the same check
in the worker's worktree before it commits (tools/work.py --done runs it
when a header changed). Exit status 1 when a file does not match.
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True).stdout


def changed_headers():
    """src/ and include/ headers changed in the working tree or in commits
    not yet on the main checkout's branch."""
    main = git("rev-parse", "--path-format=absolute", "--git-common-dir").strip()
    base_branch = subprocess.run(["git", "-C", str(Path(main).parent), "branch", "--show-current"],
                                 capture_output=True, text=True).stdout.strip() or "HEAD"
    base = git("merge-base", "HEAD", base_branch).strip() or "HEAD"
    names = set(git("diff", "--name-only", base).split()) | set(git("diff", "--name-only").split())
    return sorted(n for n in names if re.match(r"^(src|include)/.*\.h$", n))


def includers(headers):
    """.cpp files under src/ including any of the headers, through other headers too."""
    hdrs = {re.sub(r"^(src|include)/", "", h) for h in headers}
    seen, todo = set(hdrs), list(hdrs)
    all_h = [p for d in ("src", "include") for p in (ROOT / d).rglob("*.h")]
    while todo:
        h = todo.pop()
        for p in all_h:
            rel = p.relative_to(ROOT / p.relative_to(ROOT).parts[0]).as_posix()
            if rel not in seen and f'#include "{h}"' in p.read_text(encoding="utf8", errors="replace"):
                seen.add(rel)
                todo.append(rel)
    users = set()
    for cpp in (ROOT / "src").rglob("*.cpp"):
        text = cpp.read_text(encoding="utf8", errors="replace")
        if any(f'#include "{h}"' in text for h in seen):
            users.add(cpp.relative_to(ROOT / "src").with_suffix("").as_posix())
    return sorted(users)


def main():
    headers = sys.argv[1:] or changed_headers()
    if not headers:
        print("no header changed")
        return 0
    users = includers(headers)
    print(f"{len(headers)} header(s) changed: {', '.join(headers)}; {len(users)} file(s) include them")
    bad = []
    for name in users:
        r = subprocess.run([sys.executable, str(ROOT / "tools/match.py"), name], cwd=ROOT,
                           capture_output=True, text=True)
        last = (r.stdout + r.stderr).strip().splitlines()[-1:] or ["?"]
        ok = last[0].startswith("OK")
        print(f"  {name}: {'OK' if ok else 'MISMATCH: ' + last[0][:100]}")
        if not ok:
            bad.append(name)
    if bad:
        print(f"NOT READY: {len(bad)} file(s) no longer match: {', '.join(bad)} (the merge would refuse the batch)")
        return 1
    print("all match")
    return 0


if __name__ == "__main__":
    sys.exit(main())
