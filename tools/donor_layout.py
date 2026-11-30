#!/usr/bin/env python3
"""Name more SDK functions from Suikoden Tactics by object layout (R31).

    tools/.venv/Scripts/python.exe tools/donor_layout.py          # writes symbols/donor_layout.tsv
    tools/.venv/Scripts/python.exe tools/donor_layout.py --report # also lists what it skipped

tools/donor_symbols.py names one of our functions when a donor function's
masked bytes equal ours anywhere, and leaves out functions with fewer than
256 free bits (too short to be told apart by bytes alone: the 138 syscall
stubs of libkernl's klib.o, small accessors...). An object file keeps its
internal layout when linked, so inside one object ours - theirs is one
constant: once one function of a Suikoden object is matched in our code
(a donor_symbols.tsv row of donor suikot), every other function of that
object sits at its address + that constant. Each of those is accepted only
when the bytes there are equal to the donor's, relocation fields masked the
way donor_symbols does it (heuristic: jump targets, lui immediates and the
%lo that follows), over the donor function's whole size, and when the
address is a function start of ours with no name yet.

Objects and their .text ranges come from the donor's GNU ld map
(disc/suikot_sym/MAIN.MAP, next to MAIN.ALL); names and sizes from
MAIN.ALL's .symtab. Output rows: addr, donor (suikot-layout), name, size,
object.
"""
import collections
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import donor_symbols as ds  # noqa: E402
import sce_symbols as ss  # noqa: E402

ELF = ROOT / "disc/suikot_sym/MAIN.ALL"
MAP = ROOT / "disc/suikot_sym/MAIN.MAP"
OUT = ROOT / "symbols/donor_layout.tsv"


def objects():
    """[(lo, hi, object)] of .text pieces in the map."""
    out = []
    for m in re.finditer(rb"^ \.text\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S+)$", MAP.read_bytes(), re.M):
        lo, size = int(m.group(1), 16), int(m.group(2), 16)
        if size:
            out.append((lo, lo + size, m.group(3).decode("latin1")))
    return out


def named_ours():
    named = {}
    for p in ("symbols/symbol_addrs.txt", "config/symbol_addrs_manual.txt"):
        for ln in (ROOT / p).read_text(encoding="utf-8").splitlines():
            m = re.match(r"\s*(\S+)\s*=\s*0x([0-9A-Fa-f]+)", ln)
            if m:
                named[int(m.group(2), 16)] = m.group(1)
    return named


def main():
    report = "--report" in sys.argv
    e = ELFFile(open(ELF, "rb"))
    text = e.get_section_by_name(".text")
    base, body = text["sh_addr"], text.data()
    funcs = sorted((s["st_value"], s["st_size"], s.name) for s in e.get_section_by_name(".symtab").iter_symbols()
                   if s["st_info"]["type"] == "STT_FUNC" and s["st_size"] and base <= s["st_value"] < base + len(body))
    objs = objects()

    def obj_of(a):
        for lo, hi, o in objs:
            if lo <= a < hi:
                return lo, hi, o
        return None

    by_name = collections.defaultdict(list)
    for a, size, n in funcs:
        by_name[n].append(a)
    # anchors: our address of a donor_symbols suikot row -> the object's delta
    deltas = collections.defaultdict(set)
    for ln in (ROOT / "symbols/donor_symbols.tsv").read_text(encoding="utf-8").splitlines():
        p = ln.split("\t")
        if len(p) < 3 or p[1] != "suikot":
            continue
        ours, name = int(p[0], 16), p[2]
        if len(by_name.get(name, ())) != 1:
            continue
        theirs = by_name[name][0]
        ob = obj_of(theirs)
        if ob:
            deltas[ob].add(ours - theirs)
    rom = (ROOT / "build/SLUS_214.48.rom").read_bytes()
    starts = set(ss.function_starts())
    named = named_ours()
    generic = lambda n: n is None or re.match(r"(func|FUN|D)_", n) or "vfunc" in n
    rows, skipped = [], collections.Counter()
    for ob, ds_ in sorted(deltas.items()):
        if len(ds_) != 1:
            skipped["object with several deltas"] += 1
            continue
        delta = next(iter(ds_))
        lo, hi, name_o = ob
        for a, size, n in funcs:
            if not lo <= a < hi:
                continue
            ours = a + delta
            if ours not in starts:
                skipped["not one of our function starts"] += 1
                continue
            if not generic(named.get(ours)):
                skipped["already named"] += 1
                continue
            fb = body[a - base:a - base + size]
            mk = list(ds.heuristic_masks(fb, a).items())
            mk = [(o - a, m) for o, m in mk]
            mine = rom[ours - ss.BASE:ours - ss.BASE + size]
            if len(mine) != size or ss.masked_sha1(fb, 0, size, mk) != ss.masked_sha1(mine, 0, size, mk):
                skipped["bytes differ"] += 1
                if report:
                    print(f"  differ: 0x{ours:08X} {n} ({name_o})")
                continue
            rows.append((ours, n, size, name_o))
    # one name per address, and a global name at one address only
    count = collections.Counter(n for _, n, _, _ in rows)
    rows = [r for r in rows if count[r[1]] == 1]
    OUT.write_text("# Generated by tools/donor_layout.py (names only; donor: the owner's Suikoden Tactics MAIN.ALL)\n"
                   "addr\tdonor\tname\tsize\tobject\n"
                   + "".join(f"{a:08x}\tsuikot-layout\t{n}\t{s:x}\t{o}\n" for a, n, s, o in sorted(rows)),
                   encoding="utf-8", newline="\n")
    libs = collections.Counter(re.sub(r".*/([^/(]+)\(.*", r"\1", o) for _, _, _, o in rows)
    print(f"{len(deltas)} anchored objects, {len(rows)} new names -> {OUT.relative_to(ROOT)}")
    print("by library:", dict(libs.most_common(12)))
    print("skipped:", dict(skipped))


if __name__ == "__main__":
    main()
