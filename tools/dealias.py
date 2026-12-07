#!/usr/bin/env python3
"""Pay alias debt mechanically: X_name(...) asm("name") -> name(...).

CLAUDE.md wants one declaration per symbol, under its own name. Many matched
files still call through aliases such as

    extern "C" int X_func_00177E9C(EffMan *) asm("func_00177E9C");
    extern "C" void *X_memcpy(void *, const void *, unsigned int) asm("memcpy");

For each alias in matched code (rules_check.py's definition) whose target is
a plain C symbol (func_XXXXXXXX, D_XXXXXXXX, or a libc name), this:

  - libc names that sdk/string.h declares: drops the alias and includes it;
  - anything else: declares it under its own name, same types;
  - renames the uses in the file;

then compiles. A declaration the compiler says conflicts with another one
(a header already declares that symbol with other types) goes back to its
alias, and it compiles again. At the end tools/match.py must still say the
object matches, or the file is left as it was. C++ mangled targets
(__10FileReader, free__9BedMemoryPv) are skipped: those want calls through
their class, by hand.

    tools/dealias.py unk/EffMan [more files]   # then rules_check.py --update
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PY = sys.executable
sys.path.insert(0, str(ROOT / "tools"))
import rules_check  # noqa: E402

STRING_H = {"memset", "memcpy", "strcmp", "strcpy", "strncpy", "strlen", "strchr", "strrchr", "strstr"}
# libc names only when sdk/string.h has them (their types are known); a
# guessed prototype of another (snprintf(void *, int, ...)) breaks the PC build
# also vtables (_vt$<n><Class>: g++ takes $ in names), the C++ runtime's
# __builtin_new/__builtin_delete, and the project's ror_assert (2026-12-07)
PLAIN = re.compile(r"^(?:func_[0-9A-Fa-f]{8}|D_[0-9A-Fa-f]{8}|_vt\$\w+|__builtin_(?:new|delete)|ror_assert)$")
LINE = re.compile(r'^(\s*extern\b[^;]*?\b)(\w+)(\s*(?:\([^;]*\))?\s*(?:\[[^\]]*\])?\s*)asm\("([^"]+)"\)\s*;')


def compile_ok(name, host=False):
    """(matches, output); with host, also no more errors than its baseline in
    tools/host_check.py (the PC build compiles the NON_MATCHING bodies too,
    where a conflicting declaration hides from the PS2 build)."""
    r = subprocess.run([PY, "tools/match.py", name], cwd=ROOT, capture_output=True, text=True,
                       errors="replace")
    out = r.stdout + r.stderr
    last = r.stdout.strip().splitlines()      # the verdict is stdout's last line (warnings go to stderr)
    ok = bool(last) and last[-1].startswith("OK:")
    if ok and host:
        h = subprocess.run([PY, "tools/host_check.py", name], cwd=ROOT, capture_output=True, text=True,
                           errors="replace")
        hout = h.stdout + h.stderr
        if "WORSE" in hout:
            return False, out + "\n" + hout.replace("conflicting declaration of C function", "conflict error")
    return ok, out


def apply(text, aliases, skip):
    """text with the aliases (local -> target) not in skip replaced."""
    lines = text.splitlines(keepends=True)
    need_string = False
    for i, l in enumerate(lines):
        m = LINE.match(l)
        if not m or m.group(2) not in aliases or m.group(2) in skip:
            continue
        local, target = m.group(2), m.group(4)
        if target in STRING_H:
            lines[i] = ""
            need_string = True
        else:
            lines[i] = f"{m.group(1)}{target}{m.group(3).rstrip()};\n"
    out = "".join(lines)
    for local, target in aliases.items():
        if local not in skip:
            out = re.sub(rf"\b{re.escape(local)}\b", target, out)
    if need_string and '#include "sdk/string.h"' not in out:
        incs = list(re.finditer(r'^#include [^\n]*\n', out, re.M))
        k = 0
        while k + 1 < len(incs) and incs[k + 1].start() == incs[k].end():
            k += 1
        at = incs[k].end() if incs else 0
        out = out[:at] + '#include "sdk/string.h"\n' + out[at:]
    return out


def dealias(name):
    src = ROOT / "src" / f"{name}.cpp"
    orig = src.read_text(encoding="utf8")
    ok, _ = compile_ok(name)
    if not ok:
        return f"{name}: does not match before; skipped"
    found = {}
    for _, s in rules_check.scan(name)[1]:
        m = LINE.match(s)
        if m and (PLAIN.match(m.group(4)) or m.group(4) in STRING_H):
            found[m.group(2)] = m.group(4)
    # one local name per target and one target per local name, or leave both
    targets = {}
    for loc, t in found.items():
        targets.setdefault(t, []).append(loc)
    aliases = {loc: t for loc, t in found.items() if len(targets[t]) == 1}
    if not aliases:
        return f"{name}: no plain aliases"
    skip = set()
    base = Path(name).name + ".cpp:"
    for _ in range(8):
        text = apply(orig, aliases, skip)
        src.write_text(text, encoding="utf8", newline="\n")
        ok, out = compile_ok(name, host=True)
        if ok:
            n = len(aliases) - len(skip)
            return f"{name}: {n} aliases paid ({len(skip)} kept: {', '.join(sorted(skip)) or '-'})"
        # the line declaring each target now: some errors give only a line
        # ("type mismatch with previous external decl" for a vtable)
        decl_at = {}
        for i, l in enumerate(text.splitlines(), 1):
            m = re.match(r"^\s*extern\b.*?([\w$]+)\s*(?:\(|\[|;)", l)
            if m:
                for loc, t in aliases.items():
                    if m.group(1) == t and loc not in skip:
                        decl_at[i] = loc
        # gcc's message spans lines: every word of an error line and the next
        # one that names an alias target marks that alias
        bad = set()
        lines = out.splitlines()
        for i, l in enumerate(lines):
            if "warning" in l or not re.search(r"conflict|previous|error|undeclared|cannot convert|mismatch", l):
                continue
            m = re.search(re.escape(base) + r"(\d+):", l)
            if m and int(m.group(1)) in decl_at:
                bad.add(decl_at[int(m.group(1))])
            words = set(re.findall(r"[\w$]+", l + " " + (lines[i + 1] if i + 1 < len(lines) else "")))
            for loc, t in aliases.items():
                if t in words or loc in words:
                    bad.add(loc)
        if not bad - skip:
            break
        skip |= bad
    # it compiles but no longer matches, or an error names no alias: one alias
    # at a time, keeping those the object still matches with
    good = set()
    for loc in sorted(set(aliases) - skip):
        trial = set(aliases) - good - {loc}
        src.write_text(apply(orig, aliases, trial), encoding="utf8", newline="\n")
        if compile_ok(name, host=True)[0]:
            good.add(loc)
    kept = set(aliases) - good
    src.write_text(apply(orig, aliases, kept), encoding="utf8", newline="\n")
    if good and compile_ok(name, host=True)[0]:
        return f"{name}: {len(good)} aliases paid one by one ({len(kept)} kept: {', '.join(sorted(kept)) or '-'})"
    src.write_text(orig, encoding="utf8", newline="\n")
    return f"{name}: left as it was (would not compile or match: {out.strip().splitlines()[-1][:80]})"


def main():
    names = sys.argv[1:]
    if not names:
        sys.exit(__doc__)
    for n in names:
        print(dealias(n), flush=True)


if __name__ == "__main__":
    main()
