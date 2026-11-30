#!/usr/bin/env python3
"""Functions (name, low_pc, high_pc) from DWARF version 1 `.debug` sections,
which pyelftools does not read. Sakura Taisen 3 (SLPM-65900) and Steamboy
(SLPS-25502, demo SLPM-60265) ship their retail executables stripped of
.symtab but with DWARF 1 `.debug` and `.line`: names and address ranges of
every function, enough to use them as symbol donors (tools/donor_symbols.py).

    tools/.venv/Scripts/python.exe tools/dwarf1.py disc/sakura3/SLPM_659.00   # summary

DWARF 1 (Unix International, 1992): `.debug` is a chain of entries, each a
4-byte length (including itself; under 8 means padding), a 2-byte tag, then
attributes until the entry ends, each a 2-byte code (name << 4 | form) and a
value whose size the form gives.
"""
import struct
import sys

from elftools.elf.elffile import ELFFile

TAG_GLOBAL_SUBROUTINE, TAG_SUBROUTINE = 0x0006, 0x0014
AT_NAME, AT_LOW_PC, AT_HIGH_PC = 0x0038, 0x0111, 0x0121
# AT_MIPS-style vendor attribute some GCC 2.9x builds use for the mangled name
AT_MANGLED_CANDIDATES = (0x2000 >> 4, 0x8000 >> 4)
FORM_SIZE = {0x1: 4, 0x2: 4, 0x5: 2, 0x6: 4, 0x7: 8}


def entries(debug):
    """(offset, tag, {attr_name: value}) for every entry."""
    o, n = 0, len(debug)
    while o + 4 <= n:
        length, = struct.unpack_from("<I", debug, o)
        if length < 8:
            o += max(length, 4)
            continue
        end = min(o + length, n)
        tag, = struct.unpack_from("<H", debug, o + 4)
        p, attrs = o + 6, {}
        while p + 2 <= end:
            code, = struct.unpack_from("<H", debug, p)
            p += 2
            name, form = code >> 4, code & 0xF
            if form == 0x8:                       # string
                z = debug.find(b"\0", p, end)
                if z < 0:
                    break
                attrs[name] = debug[p:z].decode("latin1")
                p = z + 1
            elif form == 0x3:                     # block2
                ln, = struct.unpack_from("<H", debug, p)
                p += 2 + ln
            elif form == 0x4:                     # block4
                ln, = struct.unpack_from("<I", debug, p)
                p += 4 + ln
            elif form in FORM_SIZE:
                sz = FORM_SIZE[form]
                if p + sz > end:
                    break
                attrs[name] = int.from_bytes(debug[p:p + sz], "little")
                p += sz
            else:
                break                             # unknown form: skip the rest
        yield o, tag, attrs
        o += length


def functions(path):
    """[(name, low_pc, high_pc, is_global)] from the ELF's DWARF 1 .debug."""
    e = ELFFile(open(path, "rb"))
    sec = e.get_section_by_name(".debug")
    if sec is None:
        return []
    out = []
    for _, tag, a in entries(sec.data()):
        if tag not in (TAG_GLOBAL_SUBROUTINE, TAG_SUBROUTINE):
            continue
        name = a.get(AT_NAME >> 4)
        lo, hi = a.get(AT_LOW_PC >> 4), a.get(AT_HIGH_PC >> 4)
        if name and lo is not None and hi is not None and hi > lo:
            out.append((name, lo, hi, tag == TAG_GLOBAL_SUBROUTINE))
    return out


if __name__ == "__main__":
    fs = functions(sys.argv[1])
    print(f"{len(fs)} functions with a name and a range "
          f"({sum(1 for f in fs if f[3])} global)")
    for f in fs[:15]:
        print(f"  0x{f[1]:08X}-0x{f[2]:08X} {'G' if f[3] else 'L'} {f[0]}")
    sce = [f for f in fs if f[0].startswith(("sce", "_sce"))]
    print(f"{len(sce)} named sce*; e.g. {[f[0] for f in sce[:8]]}")
