"""What made functions match, from the workers' commit messages.

    tools/.venv/Scripts/python.exe tools/techniques.py              # summary
    tools/.venv/Scripts/python.exe tools/techniques.py --list       # every tagged commit
    tools/.venv/Scripts/python.exe tools/techniques.py --digest     # most repeated phrases
    tools/.venv/Scripts/python.exe tools/techniques.py --since 2026-11-24

Workers add a line to each commit (docs/WORKER_BRIEF.md):
  "Technique: <the change that closed the last difference>" on a MATCH,
  "Blocker: <kind>: <what still differs>" on a NON_MATCHING attempt, kind
  one of BLOCKER_KINDS (older Blockers have no kind: guessed from words).
This groups them into families (by keywords, see FAMILIES) and by model.
The model comes from the git note tools/merge_worker.sh writes on every
commit it merges (refs/notes/worker: "<worker> <model>"); older commits
fall back to build/workers/stats.tsv (the batch of the same file whose
merge was logged closest after the commit landed). The point is to see
which techniques pay off, for which models, and to move the ones that keep
working into docs/EE_GCC_TECHNIQUES.md and the briefs.

"Only data alignment left" lists NON_MATCHING attempts that already compile
to identical code and only wait for a .rodata alignment, from Blocker lines
(kind align, or the words) and from the "// NON_MATCHING:" notes in src/.
"""
import argparse
import bisect
import collections
import glob
import os
import re
import subprocess
import time
from datetime import datetime

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STATS = os.path.join(ROOT, "build", "workers", "stats.tsv")
TAG = re.compile(r"^(Technique|Blocker):\s*(.+)$", re.M | re.I)
SUBJECT = re.compile(r"^([\w./]+): (\S+)( \(NON_MATCHING\))?$")
BLOCKER_KINDS = ("sched", "regs", "bnel", "hi16", "align", "size", "other")
KIND = re.compile(r"^(%s)\s*:\s*" % "|".join(BLOCKER_KINDS), re.I)
# First family whose pattern matches wins; order matters (the specific ones
# first: "inline helper" must not fall into "calls", a switch not into loops).
FAMILIES = [
    ("first draft / twin", r"first draft|as drafted|m2c draft|\btwin\b"),
    ("data alignment", r"\.align|rodata_align|aligned rodata|alignment of"),
    ("inline helper", r"inline|helper|getter|\bget[A-Z]\w*\b|accessor|wrapper"),
    ("nothrow", r"nothrow|ASM_NOTHROW|__builtin_delete|operator delete"),
    ("switch shape", r"switch|jump table|\bcase\b|fallthrough"),
    ("early return / shared exit", r"early return|return early|shared (exit|return)|goto|final label"),
    ("loop shape", r"\bloop|\bfor\b|while|counter|\bi--|do-while|do/while"),
    ("branch likely / condition", r"bnel|beql|likely|invert(ed)?|condition|\bif\b|else|branch"),
    ("register hint", r"PS2_REG|register|\breg\b|\$[asvtf][0-9]|f2[0-9]\b"),
    ("global address anchor", r"%hi|\bhi16\b|address of|&D_|anchor|hoist(ed)? .*D_"),
    ("locals / temps", r"local|temp|variable|split|reuse"),
    ("declaration order", r"declar\w* order|order of (the )?declar|decl"),
    ("statement order", r"order|swap|reorder|mov(ed|e)|before|after|hoist|sched"),
    ("width / type", r"type|signed|unsigned|cast|short|char|float|int\b|bool|u_long128|pointer|width"),
    ("class layout / header", r"member|header|struct|class|vtable|constructor|field|layout|offset|array"),
    ("data / constants", r"rodata|const|static|literal|string|table"),
]
# Blocker words -> kind, for Blockers written before the kinds existed.
GUESS = [("align", r"\.align|rodata_align|fn matches|function matches|alignment"),
         ("bnel", r"bnel|beql|likely"),
         ("hi16", r"%hi|hoist(ed)? .*(to|into) s\d|lui"),
         ("size", r"size|extra instruction|missing instruction|bigger|smaller"),
         ("regs", r"register|\$?[asvtf]\d\b|\bs\d/s\d|regalloc|rotation"),
         ("sched", r"order|schedul|swap|before|after|delay slot")]


def git_log(since):
    args = ["git", "-C", ROOT, "log", "--notes=worker", "--format=%x1e%H%x1f%ct%x1f%s%x1f%b%x1f%N"]
    if since:
        args.append(f"--since={since}")
    out = subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace").stdout
    for rec in out.split("\x1e")[1:]:
        h, ct, subj, body, note = (rec.split("\x1f") + ["", "", "", "", ""])[:5]
        m = SUBJECT.match(subj.strip())
        if not m:
            continue
        tags = TAG.findall(body)
        yield dict(hash=h[:8], time=int(ct), file=m.group(1), func=m.group(2), nm=bool(m.group(3)),
                   tags=[(k.capitalize(), v.strip()) for k, v in tags], note=note.strip())


def load_stats():
    """file -> sorted [(merge time, model)]"""
    by = collections.defaultdict(list)
    try:
        lines = open(STATS, encoding="utf-8").read().splitlines()[1:]
    except OSError:
        return by
    for ln in lines:
        p = ln.split("\t")
        if len(p) < 4:
            continue
        try:
            t = int(datetime.strptime(p[0], "%Y-%m-%d %H:%M").timestamp())
        except ValueError:
            continue
        model = p[2].removeprefix("auto · ")
        for f in p[3].split(","):
            by[f.strip()].append((t, model))
    for v in by.values():
        v.sort()
    return by


def model_of(stats, c):
    if c["note"]:                         # "<worker> <model...>" from merge_worker.sh
        parts = c["note"].split(None, 1)
        return (parts[1] if len(parts) > 1 else parts[0]).removeprefix("auto · ")
    rows = stats.get(c["file"], [])
    i = bisect.bisect_left(rows, (c["time"] - 120, ""))   # logged after the merge, 2 min skew
    if i < len(rows) and rows[i][0] - c["time"] < 6 * 3600:
        return rows[i][1]
    return "?"


def family(text):
    for name, pat in FAMILIES:
        if re.search(pat, text, re.I):
            return name
    return "other"


def blocker_kind(text):
    m = KIND.match(text)
    if m:
        return m.group(1).lower()
    for kind, pat in GUESS:
        if re.search(pat, text, re.I):
            return kind + "?"             # guessed, not written by the worker
    return "other?"


def still_nonmatching(file, func):
    try:
        text = open(os.path.join(ROOT, "src", file + ".cpp"), encoding="utf-8", errors="replace").read()
    except OSError:
        return False
    return bool(re.search(rf"INCLUDE_ASM\([^)]*\b{re.escape(func)}\)", text))


def align_notes():
    """(file, func, note) for "// NON_MATCHING: ... .align ..." comments in
    src/ right above an attempt still linked from asm."""
    out = []
    for path in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
        rel = os.path.relpath(path, os.path.join(ROOT, "src")).replace(os.sep, "/")[:-4]
        for i, ln in enumerate(lines):
            if not re.match(r"\s*//\s*NON_MATCHING:", ln) or not re.search(
                    r"\.align|rodata_align|fn match|function match", ln, re.I):
                continue
            # the INCLUDE_ASM of this attempt follows its #else
            for j in range(i + 1, min(len(lines), i + 400)):
                m = re.match(r'\s*INCLUDE_ASM\("[^"]+",\s*([\w$]+)\)', lines[j])
                if m:
                    out.append((rel, m.group(1), ln.strip()))
                    break
                if lines[j].startswith("// NON_MATCHING:"):
                    break
    return out


def digest(tagged, kind="Technique", top=25):
    """The phrases (2-4 words) repeated most across lines, with an example."""
    stop = set("a an the of to in on and or for with by from at as is it its into than".split())
    grams, example = collections.Counter(), {}
    for c in tagged:
        for k, text in c["tags"]:
            if k != kind:
                continue
            words = [w for w in re.findall(r"[A-Za-z_$][\w$]*", text.lower())]
            seen = set()
            for n in (4, 3, 2):
                for i in range(len(words) - n + 1):
                    g = words[i:i + n]
                    if g[0] in stop or g[-1] in stop:
                        continue
                    key = " ".join(g)
                    if key not in seen:
                        seen.add(key)
                        grams[key] += 1
                        example.setdefault(key, f"{c['hash']} {c['file']} {c['func']}: {text[:70]}")
    print(f"\nMost repeated {kind} phrases:")
    shown = []
    for key, n in grams.most_common(200):
        if n < 2 or any(key in s for s in shown):
            continue
        shown.append(key)
        print(f"  {n:3}  {key:<34} e.g. {example[key]}")
        if len(shown) >= top:
            break


BEGIN, END = "<!-- techniques:begin (tools/techniques.py --refresh-docs) -->", "<!-- techniques:end -->"


def recent_block(tagged, prefix=None, days=14, top=6, title="Last 14 days"):
    """A short section from the Technique lines of the last days: the
    families that closed functions, with one real example each (the shortest
    line of the family), and the commonest Blocker kinds. Kept small: every
    worker reads it at the start of a session."""
    cut = time.time() - days * 86400
    rows = [c for c in tagged if c["time"] >= cut and (prefix is None or c["file"].startswith(prefix))]
    fams, ex, blk = collections.Counter(), {}, collections.Counter()
    for c in rows:
        for kind, text in c["tags"]:
            if kind == "Technique":
                f = family(text)
                fams[f] += 1
                # an example that teaches: the newest one of 30-110 characters
                # ("first draft" alone says nothing); git_log is newest first
                if 30 <= len(text) <= 110 and (f not in ex or ex[f][1] == "short"):
                    ex[f] = (text, "ok")
                elif f not in ex:
                    ex[f] = (text[:107] + "..." if len(text) > 110 else text, "short")
            else:
                blk[blocker_kind(text).rstrip("?")] += 1
    if not fams:
        return ""
    out = [f"{title} ({sum(fams.values())} matches{', ' + prefix if prefix else ''}; regenerated nightly):"]
    for f, n in fams.most_common(top):
        out.append(f"- {f} ({n}): e.g. \"{ex[f][0]}\"")
    if blk:
        out.append("Still blocking: " + ", ".join(f"{k} {n}" for k, n in blk.most_common(4)) + ".")
    return "\n".join(out)


def replace_block(path, block):
    """Put block between BEGIN/END in path (appended the first time)."""
    text = open(path, encoding="utf-8").read()
    new = f"{BEGIN}\n{block}\n{END}"
    if BEGIN in text and END in text:
        a, b = text.index(BEGIN), text.index(END) + len(END)
        text = text[:a] + new + text[b:]
    else:
        text = text.rstrip("\n") + "\n\n" + new + "\n"
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def refresh_docs(tagged):
    """docs/WORKER_CHEATSHEET.md and docs/briefs/files/mw/i3d.txt: their
    automatic section from the recent Technique/Blocker lines (2026-12-06:
    the hand-written digest was 12 days old and the i3d note still said
    "55 matches")."""
    done = []
    blk = recent_block(tagged, None, title="### Last 14 days, all files")
    if blk:
        replace_block(os.path.join(ROOT, "docs", "WORKER_CHEATSHEET.md"), blk)
        done.append("docs/WORKER_CHEATSHEET.md")
    blk = recent_block(tagged, "mw/", top=5, title="Recent mw/i3d")
    if blk:
        replace_block(os.path.join(ROOT, "docs", "briefs", "files", "mw", "i3d.txt"), blk)
        done.append("docs/briefs/files/mw/i3d.txt")
    print("refreshed: " + (", ".join(done) or "nothing (no recent Technique lines)"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--since", help="git --since value, e.g. 2026-11-24")
    ap.add_argument("--list", action="store_true", help="print every tagged commit")
    ap.add_argument("--digest", action="store_true", help="most repeated Technique/Blocker phrases")
    ap.add_argument("--refresh-docs", action="store_true",
                    help="rewrite the automatic sections of the cheat sheet and the mw/i3d note")
    a = ap.parse_args()
    stats = load_stats()
    commits = list(git_log(a.since))
    tagged = [c for c in commits if c["tags"]]
    if a.refresh_docs:
        refresh_docs(tagged)
        return
    print(f"{len(commits)} function commits, {len(tagged)} with a Technique/Blocker line"
          + (f" (since {a.since})" if a.since else ""))
    fam = {"Technique": collections.Counter(), "Blocker": collections.Counter()}
    by_model = collections.defaultdict(collections.Counter)
    for c in tagged:
        c["model"] = model_of(stats, c)
        for kind, text in c["tags"]:
            if kind == "Technique":
                f = family(text)
                fam[kind][f] += 1
                by_model[c["model"]][f] += 1
            else:
                fam[kind][blocker_kind(text)] += 1
    for kind, title in (("Technique", "What closed the last difference (MATCH)"),
                        ("Blocker", "What still differs (NON_MATCHING; kind? = guessed from words)")):
        if fam[kind]:
            print(f"\n{title}:")
            for f, n in fam[kind].most_common():
                print(f"  {n:4}  {f}")
    if by_model:
        print("\nBy model (MATCH techniques):")
        for m, cnt in sorted(by_model.items(), key=lambda kv: -sum(kv[1].values())):
            top = ", ".join(f"{f} {n}" for f, n in cnt.most_common(4))
            print(f"  {sum(cnt.values()):4}  {m}: {top}")
    # Attempts that only wait for a .rodata alignment and are still
    # NON_MATCHING in src/: ready for config/rodata_align_manual.tsv.
    ready, seen = [], set()
    for c in tagged:
        if not c["nm"]:
            continue
        for kind, text in c["tags"]:
            if kind == "Blocker" and blocker_kind(text) in ("align", "align?") \
                    and still_nonmatching(c["file"], c["func"]) and (c["file"], c["func"]) not in seen:
                seen.add((c["file"], c["func"]))
                ready.append(f"  {c['file']} {c['func']}  ({c['hash']}: {text})")
    for file, func, note in align_notes():
        if (file, func) not in seen:
            seen.add((file, func))
            ready.append(f"  {file} {func}  (src note: {note[:90]})")
    if ready:
        print("\nOnly data alignment left (finish with tools/rodata_align_fix.py):")
        print("\n".join(ready))
    if a.digest:
        digest(tagged, "Technique")
        digest(tagged, "Blocker", 15)
    if a.list:
        print()
        for c in tagged:
            for kind, text in c["tags"]:
                f = family(text) if kind == "Technique" else blocker_kind(text)
                print(f"{c['hash']}  {kind[0]}  {f:<26} {c['file']} {c['func']}  [{c['model']}]  {text}")


if __name__ == "__main__":
    main()
