#!/usr/bin/env python3
"""Does a near miss do what the game does? Run both on random inputs and compare.

    tools/.venv/Scripts/python.exe tools/oracle.py                       # every eligible NON_MATCHING attempt
    tools/.venv/Scripts/python.exe tools/oracle.py mw/i3d func_0021C140  # one
    tools/.venv/Scripts/python.exe tools/oracle.py --trials 200

A near miss differs from the game in a few instructions (order, registers),
which matters for the matching build but often not for the port: what the PC
and Vita versions need is the same behaviour. For a NON_MATCHING attempt this
runs the game's bytes and ours (compiled with -DNON_MATCHING) in an emulated
MIPS64 CPU (unicorn; the EE is a MIPS III/IV core with extensions) on the
same random inputs: arguments pointing into random memory, random floats in
$f12-$f15, and compares what comes out: $v0/$v1, $f0/$f1 and every byte of
that memory.

Only self-contained functions qualify: no call (jal/jalr), no global address
(%hi/%lo, $gp) and no relocation in our object, so that each runs alone. An
EE-only instruction the emulator does not know (MMI, lq/sq, VU0) makes it
"unsupported". Results: build/oracle.tsv (same / different / unsupported /
skipped and why); 'same' over all trials is evidence, not proof.
"""
import argparse
import random
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from unicorn import Uc, UcError, UC_ARCH_MIPS, UC_MODE_MIPS64, UC_MODE_LITTLE_ENDIAN, UC_PROT_ALL
from unicorn import mips_const as M

sys.path.insert(0, str(Path(__file__).resolve().parent))
import match  # noqa: E402
import permute_queue  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/oracle.tsv"
OURS = 0x00800000                     # where our version runs
BUF, NBUF, BUFSZ = 0x01000000, 8, 0x4000
STACK = 0x02000000
RA = 0x03000000
ARGS = [M.UC_MIPS_REG_4, M.UC_MIPS_REG_5, M.UC_MIPS_REG_6, M.UC_MIPS_REG_7,
        M.UC_MIPS_REG_8, M.UC_MIPS_REG_9, M.UC_MIPS_REG_10, M.UC_MIPS_REG_11]
FARGS = [getattr(M, f"UC_MIPS_REG_F{n}") for n in (12, 13, 14, 15)]
RESULTS = [M.UC_MIPS_REG_2, M.UC_MIPS_REG_3, M.UC_MIPS_REG_F0, M.UC_MIPS_REG_F1]


def original(name, fn):
    """(address, bytes, asm text) of the game's function, or None."""
    s = ROOT / "asm/nonmatchings" / name / f"{fn}.s"
    if not s.exists():
        return None
    text = s.read_text(encoding="utf8", errors="replace")
    m = re.search(r"/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]{8} \*/", text)
    sz = re.search(rf"^nonmatching {re.escape(fn)}, (0x[0-9A-Fa-f]+)", text, re.M)
    if not m or not sz:
        return None
    addr, size = int(m.group(1), 16), int(sz.group(1), 16)
    rom = (ROOT / "build/SLUS_214.48.rom").read_bytes()
    return addr, rom[addr - match.BASE:addr - match.BASE + size], text


def ours(obj, fn):
    """(bytes, relocations in it) of our compiled function, or None."""
    with open(obj, "rb") as f:
        elf = ELFFile(f)
        text = elf.get_section_by_name(".text")
        sym = None
        for sec in elf.iter_sections():
            if sec.name == ".symtab":
                sym = next((y for y in sec.iter_symbols() if y.name == fn and y["st_info"]["type"] == "STT_FUNC"),
                           None)
        if sym is None or not sym["st_size"]:
            return None
        lo, hi = sym["st_value"], sym["st_value"] + sym["st_size"]
        rel = 0
        for sec in elf.iter_sections():
            if isinstance(sec, RelocationSection) and sec.name in (".rel.text", ".rela.text"):
                rel += sum(1 for r in sec.iter_relocations() if lo <= r["r_offset"] < hi)
        return text.data()[lo:hi], rel


def run_once(code, at, seed, limit=200000):
    """{'regs': [...], 'mem': bytes} after running code at address at, or an
    error string."""
    rng = random.Random(seed)
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS64 + UC_MODE_LITTLE_ENDIAN)
    page = at & ~0xFFF
    mu.mem_map(page, ((at + len(code) - page) | 0xFFF) + 1, UC_PROT_ALL)
    mu.mem_write(at, code)
    mu.mem_map(BUF, NBUF * BUFSZ, UC_PROT_ALL)
    # four kinds of input in turn: random memory; every argument at one
    # buffer; small values (0-3, many zeros); buffers that are copies of each
    # other. Random bytes alone never take an "equal" or "zero" path (a
    # mutation in one went unseen, 2026-12-06)
    kind = seed % 4
    if kind == 2:
        one = bytes(rng.choice((0, 0, 0, 1, 2, 3)) for _ in range(BUFSZ))
    else:
        one = bytes(rng.getrandbits(8) for _ in range(BUFSZ))
    if kind in (2, 3):
        mem = one * NBUF
    else:
        mem = one + bytes(rng.getrandbits(8) for _ in range((NBUF - 1) * BUFSZ))
    mu.mem_write(BUF, mem)
    mu.mem_map(STACK, 0x10000, UC_PROT_ALL)
    mu.mem_map(RA, 0x1000, UC_PROT_ALL)
    mu.reg_write(M.UC_MIPS_REG_29, STACK + 0x8000)
    mu.reg_write(M.UC_MIPS_REG_31, RA)
    for i, r in enumerate(ARGS):           # pointers into the middle of a buffer
        mu.reg_write(r, BUF + (0 if kind == 1 else i) * BUFSZ + BUFSZ // 2)
    for r in FARGS:
        bits = rng.choice((0, 0x3F800000, 0xBF800000, rng.getrandbits(32), rng.getrandbits(32)))
        try:
            mu.reg_write(r, bits)
        except UcError:
            pass
    try:
        mu.emu_start(at, RA, count=limit)
    except UcError as e:
        return f"emulator: {e}"
    if mu.reg_read(M.UC_MIPS_REG_PC) != RA:
        return "did not return (loop or limit)"
    regs = []
    for r in RESULTS:
        try:
            regs.append(mu.reg_read(r))
        except UcError:
            regs.append(None)
    return {"regs": regs, "mem": bytes(mu.mem_read(BUF, NBUF * BUFSZ))}


def returns(name, fn):
    """What our attempt returns: 'void', 'float', 'wide' (64-bit) or 'int'.
    A void function's $v0 is whatever was left there (a false 'different'
    on MagLifeFader__vfunc_02, 2026-12-06)."""
    import work
    text = (ROOT / "src" / f"{name}.cpp").read_text(encoding="utf8", errors="replace")
    m = work.nm_block(text, name, fn)
    head = re.search(r"^([^\n;{}]*)\b\w+\s*\([^;{]*\)\s*\{", m.group(1), re.M) if m else None
    h = re.sub(r'extern\s+"C"|static|inline', "", head.group(1)).strip() if head else ""
    if re.fullmatch(r"void", h):
        return "void"
    if re.search(r"\b(float|double)\b", h) and "*" not in h:
        return "float"
    if re.search(r"long\s+long|u?int64|u_long128", h) and "*" not in h:
        return "wide"
    return "int"


def check(name, fn, obj, trials):
    o = original(name, fn)
    if o is None:
        return "skipped", "no original"
    addr, game, asm = o
    if re.search(r"\b(jal|jalr)\b|%hi|%lo|\$gp|\$28", asm):
        return "skipped", "calls or globals (not self-contained)"
    mine = ours(obj, fn)
    if mine is None:
        return "skipped", "not in our object"
    code, rel = mine
    if rel:
        return "skipped", f"{rel} relocations in ours"
    ret = returns(name, fn)
    keep = {"void": [], "int": [0], "wide": [0, 1], "float": [2]}[ret]
    for t in range(trials):
        a, b = run_once(game, addr, t), run_once(code, OURS, t)
        if isinstance(a, str) or isinstance(b, str):
            return "unsupported", (a if isinstance(a, str) else b)[:80]
        if a["mem"] != b["mem"]:
            return "different", f"trial {t}: memory differs"
        if any(a["regs"][k] != b["regs"][k] for k in keep):
            return "different", f"trial {t}: return value differs ({ret})"
    return "same", f"{trials} trials"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("name", nargs="?")
    ap.add_argument("function", nargs="?")
    ap.add_argument("--trials", type=int, default=50)
    a = ap.parse_args()
    jobs = [(a.name, a.function)] if a.function else \
        [(n, f) for _, n, f, _ in permute_queue.near_misses(10 ** 6, set())]
    objs, rows = {}, []
    for name, fn in jobs:
        if name not in objs:
            try:
                objs[name] = match.compile_file(name, extra="-DNON_MATCHING")[0]
            except Exception as e:
                objs[name] = None
                print(f"{name}: does not compile with -DNON_MATCHING ({str(e)[:80]})")
        if objs[name] is None:
            rows.append((name, fn, "skipped", "file does not compile"))
            continue
        st, why = check(name, fn, objs[name], a.trials)
        rows.append((name, fn, st, why))
        if a.function or st in ("same", "different"):
            print(f"{st:11} {name} {fn}  ({why})")
    if not a.function:
        OUT.parent.mkdir(parents=True, exist_ok=True)
        with open(OUT, "w", encoding="utf8", newline="\n") as f:
            f.write("# file\tfunction\tresult\tdetail  (tools/oracle.py)\n")
            for r in rows:
                f.write("\t".join(r) + "\n")
        from collections import Counter
        c = Counter(r[2] for r in rows)
        print(f"{len(rows)} NON_MATCHING attempts: " + ", ".join(f"{k} {v}" for k, v in c.most_common())
              + f" -> {OUT.relative_to(ROOT).as_posix()}")


if __name__ == "__main__":
    main()
