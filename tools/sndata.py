#!/usr/bin/env python3
"""Read the SN Systems ProDG .sndata symbol section of a PS2 ELF.

    tools/.venv/Scripts/python.exe -I tools/sndata.py <elf> [--all]

Some ProDG builds (Full Spectrum Warrior, TOCA Race Driver 3 and Okami demos,
Resident Evil 4) ship an empty .symtab and keep their names in .sndata
instead. The layout, after kiwidoggie's IDA SnDebugPlugin and the files we
have:

    0x00  magic 'SNR1' / 'SNR2'
    0x04  address of table A        0x08  entries in table A
    0x0C  address of table B        0x10  entries in table B
    ...   (0x24: end of the tables)

Each table entry is 12 bytes: the address of the name (a NUL-terminated
string inside .sndata), the symbol's address, and a third word. Both tables
are read; a symbol is a function when its address lies in an executable
section. Sizes come from the next symbol's address in the same section
(the third word is not a size), so a function followed by unnamed code gets
that code too: donor_symbols.py only names byte-identical bodies, so an
oversized range just fails to match.

Used by tools/donor_symbols.py as a fallback when .symtab is empty.
"""
import bisect
import struct
import sys

from elftools.elf.elffile import ELFFile


def symbols(path):
    """[(name, address)] from both tables of .sndata (empty if none)."""
    e = ELFFile(open(path, "rb"))
    sec = e.get_section_by_name(".sndata")
    if sec is None:
        return []
    d = sec.data()
    base = sec["sh_addr"]
    if d[:4] not in (b"SNR1", b"SNR2"):
        return []
    a_addr, a_n, b_addr, b_n = struct.unpack_from("<4I", d, 4)

    def name_at(va):
        o = va - base
        if not 0 <= o < len(d):
            return None
        end = d.find(b"\0", o)
        return d[o:end].decode("latin-1") if end > o else None

    out = []
    for t_addr, n in ((a_addr, a_n), (b_addr, b_n)):
        o = t_addr - base
        if not n or not 0 <= o <= len(d) - 12 * n:
            continue
        for i in range(n):
            nva, target, _ = struct.unpack_from("<3I", d, o + 12 * i)
            name = name_at(nva)
            if name:
                out.append((name, target))
    return out


def functions(path):
    """[(name, lo, hi, is_global)] for symbols inside executable sections."""
    e = ELFFile(open(path, "rb"))
    code = [(s["sh_addr"], s["sh_addr"] + s["sh_size"]) for s in e.iter_sections()
            if s["sh_flags"] & 0x4 and s["sh_size"]]
    syms = symbols(path)
    funcs = []
    for lo, hi in code:
        here = sorted({a for _, a in syms if lo <= a < hi})
        for name, a in syms:
            if not lo <= a < hi or a % 4 or name.startswith("STR"):
                continue
            k = bisect.bisect_right(here, a)
            end = here[k] if k < len(here) else hi
            funcs.append((name, a, a + (end - a) // 4 * 4, True))
    # one name per address (the tables can list one twice)
    seen, out = set(), []
    for f in sorted(funcs, key=lambda f: (f[1], f[0])):
        if f[1] not in seen:
            seen.add(f[1])
            out.append(f)
    return out


def main():
    fs = functions(sys.argv[1])
    print(f"{len(symbols(sys.argv[1]))} symbols, {len(fs)} functions")
    for name, lo, hi, _ in (fs if "--all" in sys.argv else fs[:15]):
        print(f"{lo:08X} {hi - lo:6X} {name}")


if __name__ == "__main__":
    main()
