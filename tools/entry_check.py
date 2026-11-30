#!/usr/bin/env python3
"""Cross-check our function starts against the entries code and data point at.

    tools/.venv/Scripts/python.exe tools/entry_check.py            # summary + list
    tools/.venv/Scripts/python.exe tools/entry_check.py --all      # every difference

The idea comes from rule-of-rose-recomp's recomp/gen.py (MIT, Pedro Pinho),
which finds the function entries of the game to recompile them: the ELF
entry, every jal target, every word of the data sections that points into
.text, and every address built in code with lui + addiu/ori. An address
reached that way but not a function start of ours (tools/sce_symbols.py's
function_starts: splat's split) is a candidate for a missed split: two
functions merged into one, which can never match. A start of ours that
nothing points at is normal (tail calls, jump tables, dead code) and only
listed with --all.
"""
import collections
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import sce_symbols as ss  # noqa: E402
from elftools.elf.elffile import ELFFile  # noqa: E402


def main():
    e = ELFFile(open(ROOT / "disc/SLUS_214.48", "rb"))
    text = e.get_section_by_name(".text")
    lo, data = text["sh_addr"], text.data()
    hi = lo + len(data)
    why = collections.defaultdict(set)

    def add(a, w):
        if lo <= a < hi and a % 4 == 0:
            why[a].add(w)

    add(e["e_entry"], "entry")
    for s in e.iter_sections():
        if s.name.startswith(".gnu.linkonce.t."):
            add(s["sh_addr"], "linkonce")
    words = struct.unpack(f"<{len(data) // 4}I", data[:len(data) // 4 * 4])
    hi16 = {}
    for k, w in enumerate(words):
        pc = lo + 4 * k
        op = w >> 26
        if op == 3:                                            # jal
            add(((pc + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2), "jal")
        rs, rt, imm = (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
        if op == 0x0F:                                         # lui
            hi16[rt] = (imm << 16, k)
        elif op in (0x09, 0x0D) and rs in hi16 and k - hi16[rs][1] < 8:   # addiu / ori
            v = hi16[rs][0] + (imm - 0x10000 if op == 0x09 and imm & 0x8000 else imm)
            add(v & 0xFFFFFFFF, "lui+addiu")
        if op in (2, 3) or (op == 0 and (w & 0x3F) in (8, 9)):  # j/jal/jr/jalr end a span
            hi16.clear()
    for s in e.iter_sections():
        if s.name in (".data", ".rodata", ".sdata") and s["sh_size"]:
            d = s.data()
            for (v,) in struct.iter_unpack("<I", d[:len(d) // 4 * 4]):
                add(v, "data")
    ours = set(ss.function_starts())
    missing = sorted(a for a in why if a not in ours)
    # a pointer into the middle of one of our functions, not at an
    # instruction after a jump table label: show the function it falls in
    starts = sorted(ours)
    import bisect
    print(f"{len(why)} entries pointed at; {len(ours)} function starts of ours; "
          f"{len(missing)} entries that are not a start of ours")
    by = collections.Counter(next(iter(sorted(why[a]))) for a in missing)
    print("  by kind:", dict(by))
    strong = [a for a in missing if why[a] & {"jal", "linkonce", "entry"}]
    print(f"  {len(strong)} of them are jal targets or linkonce sections (a missed split is likely):")
    for a in strong[:60]:
        i = bisect.bisect_right(starts, a) - 1
        f = starts[i] if i >= 0 else None
        print(f"    0x{a:08X} ({', '.join(sorted(why[a]))}) inside the function at 0x{f:08X} (+0x{a - f:X})")
    if "--all" in sys.argv:
        for a in missing:
            if a not in strong:
                print(f"    0x{a:08X} ({', '.join(sorted(why[a]))})")


if __name__ == "__main__":
    main()
