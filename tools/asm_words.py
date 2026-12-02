#!/usr/bin/env python3
"""The asm pieces of a file built with ee-gcc 3.2, as raw words.

    tools/.venv/Scripts/python.exe tools/asm_words.py mw/i3d     # (configure.py runs it)

A file of configure.FILE_TOOLCHAIN is compiled and assembled by its own
toolchain, as the game was (mw/i3d: ee-gcc 3.2 and its assembler). That
assembler pads EE short loops with nops and treats `.set reorder`/`.align`
around inline asm its own way, so it would change the game's instructions
in our INCLUDE_ASM pieces. Here each asm/nonmatchings/<file>/<func>.s gets a
<func>.words.s beside it where every instruction is the `.word` of its game
bytes (same labels, alignment and data): no assembler can change those.
include/include_asm.h includes the .words.s when INCLUDE_ASM_WORDS is
defined (configure.py's flags for those files). The bytes are final: the
build links at fixed addresses, so absolute jal targets and %hi/%lo halves
are already what the game has.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INSN = re.compile(r"^(\s*)/\* ([0-9A-F]+) ([0-9A-F]{8}) ([0-9A-F]{8}) \*/\s+(.*)$")


def words(text):
    out = []
    for ln in text.split("\n"):
        m = INSN.match(ln)
        if m:
            value = int.from_bytes(bytes.fromhex(m.group(4)), "little")
            insn = re.sub(r"/\*.*?\*/", "", m.group(5)).strip()   # no nested comments
            out.append(f"{m.group(1)}/* {m.group(2)} {m.group(3)} */ .word 0x{value:08X} /* {insn} */")
        else:
            out.append(ln)
    return "\n".join(out)


def convert(name, root=ROOT):
    d = Path(root) / "asm/nonmatchings" / name
    n = 0
    for s in sorted(d.glob("*.s")):
        if s.name.endswith(".words.s"):
            continue
        w = s.with_name(s.stem + ".words.s")
        text = words(s.read_text(encoding="utf8", errors="replace"))
        if not w.exists() or w.read_text(encoding="utf8", errors="replace") != text:
            w.write_text(text, encoding="utf8", newline="\n")
            n += 1
    return n


if __name__ == "__main__":
    # --root <checkout>: another worktree's asm/ (asm/ is not in git: each
    # worktree has its own, and needs the .words.s before it builds)
    args, root = sys.argv[1:], ROOT
    if args[:1] == ["--root"]:
        root, args = Path(args[1]), args[2:]
    for name in args:
        print(f"{name}: {convert(name, root)} .words.s written")
