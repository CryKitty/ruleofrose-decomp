#!/usr/bin/env python3
"""Near-identical functions in other PS2 games, by coddog (compare2).

donor_symbols.py takes names from other games' symbol tables for functions
whose code is the same as ours byte for byte (masked). coddog
(https://github.com/ethteck/coddog, Apache-2.0) also finds functions that are
only *similar* (default 90 %): the same SDK or library function from another
version, a few instructions apart. For each ELF under disc/ that has a symbol
table, this writes a minimal GNU ld map and decomp.yaml under build/coddog/
(coddog reads its symbols from a map), runs

    coddog compare2 -t <threshold> decomp.yaml us <donor>/decomp.yaml d

and keeps the pairs where our function has no name yet (func_XXXXXXXX) and
the donor's has one. Output: build/coddog_names.tsv (our function, donor
name, similarity, donor game), best match per function. These are leads,
not names to apply blindly: a 90 % match can be a sibling function.

coddog: CODDOG env var, or ../tools-ext/coddog/coddog.exe next to the repo.
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "build/coddog"
OUT = ROOT / "build/coddog_names.tsv"
CODDOG = Path(os.environ.get("CODDOG", ROOT.parent / "tools-ext/coddog/coddog.exe"))
LINE = re.compile(r"^(\S+?)(?: \(decompiled\))? - (\S+?)(?: \(decompiled\))? \(([\d.]+)%\)")
UNNAMED = re.compile(r"^func_[0-9A-Fa-f]{8}$")


def elf_functions(path):
    """[(address, size, name)] of the named functions in an ELF, or []."""
    try:
        with open(path, "rb") as f:
            elf = ELFFile(f)
            sym = elf.get_section_by_name(".symtab")
            if sym is None:
                return [], None
            text = elf.get_section_by_name(".text")
            out = []
            for s in sym.iter_symbols():
                if s["st_info"]["type"] == "STT_FUNC" and s.name and s["st_value"]:
                    out.append((s["st_value"], s["st_size"], s.name))
            out = sorted(set(out))
            if text is not None and text["sh_size"]:
                span = (text["sh_addr"], text["sh_size"])
            elif out:      # no section named .text (some builds): the functions' span
                span = (out[0][0], out[-1][0] + max(out[-1][1], 4) - out[0][0])
            else:
                span = None
            return out, span
    except Exception:
        return [], None


def flat_image(elf_path):
    """(base address, bytes): the ELF's loadable segments laid out from the
    lowest address, as coddog reads a target (offset = address - base)."""
    with open(elf_path, "rb") as f:
        elf = ELFFile(f)
        segs = [(sg["p_vaddr"], sg.data()) for sg in elf.iter_segments()
                if sg["p_type"] == "PT_LOAD" and sg["p_filesz"]]
    base = min(a for a, _ in segs)
    img = bytearray(max(a + len(b) for a, b in segs) - base)
    for a, b in segs:
        img[a - base:a - base + len(b)] = b
    return base, bytes(img)


def write_donor(name, elf_path, funcs, span):
    d = OUT_DIR / name
    d.mkdir(parents=True, exist_ok=True)
    lo, size = span
    try:
        base, img = flat_image(elf_path)
    except ValueError:                 # no loadable segment (a DLL): the code's span
        base, img = lo, bytes(size)
    lines = ["Linker script and memory map", "", f"LOAD {name}.o", "",
             f".main           0x{base:08x} 0x{len(img):x} load address 0x00000000",
             f" .text          0x{lo:08x} 0x{size:x} {name}.o"]
    lines += [f"                0x{a:08x}                {n}" for a, _, n in funcs if lo <= a < lo + size]
    (d / f"{name}.map").write_text("\n".join(lines) + "\n", encoding="utf8")
    rel = f"{name}.bin"
    elf_rel = os.path.relpath(elf_path, d).replace(os.sep, "/")  # relative: coddog fails on the non-ASCII absolute path
    (d / "decomp.yaml").write_text(f"""name: {name}
platform: ps2
versions:
- name: d
  fullname: {name}
  sha1: "0000000000000000000000000000000000000000"
  paths:
    target: "{elf_rel}"
    elf: "{elf_rel}"
    compiled_target: "{elf_rel}"
    map: "{name}.map"
    build_dir: "."
""", encoding="utf8")
    return d / "decomp.yaml"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("-t", "--threshold", default="0.9")
    ap.add_argument("--only", help="one disc/ directory name")
    a = ap.parse_args()
    if not CODDOG.exists():
        sys.exit(f"coddog not found at {CODDOG} (set CODDOG)")
    # our ELF and map, copied: a merge rebuilding build/ mid-run empties them
    import shutil
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    shutil.copy(ROOT / "build/SLUS_214.48.elf", OUT_DIR / "ours.elf")
    shutil.copy(ROOT / "build/SLUS_214.48.map", OUT_DIR / "ours.map")
    best = {}
    for d in sorted((ROOT / "disc").iterdir()):
        if not d.is_dir() or (a.only and d.name != a.only) or d.name.startswith("ror_"):
            continue
        for elf_path in sorted(p for p in d.iterdir() if p.is_file()):
            funcs, span = elf_functions(elf_path)
            if len(funcs) < 50 or span is None:
                continue
            tag = f"{d.name}-{re.sub(r'[^A-Za-z0-9]+', '_', elf_path.name)}"
            y = write_donor(tag, elf_path, funcs, span)
            r = subprocess.run([str(CODDOG), "compare2", "-t", a.threshold, "--sort-by", "similarity",
                                "decomp.yaml", "us", str(y), "d"], cwd=ROOT, capture_output=True,
                               text=True, errors="replace")
            n = 0
            for line in r.stdout.splitlines():
                m = LINE.match(line.strip())
                if not m:
                    continue
                ours, theirs, pct = m.group(1), m.group(2), float(m.group(3))
                ours = ours.removesuffix(".NON_MATCHING")
                if not UNNAMED.match(ours) or UNNAMED.match(theirs) or theirs.startswith(("FUN_", "sub_")):
                    continue
                n += 1
                if ours not in best or pct > best[ours][1]:
                    best[ours] = (theirs, pct, tag)
            print(f"{tag:20} {len(funcs):6} named functions, {n} leads"
                  + (f"  (coddog: {r.stderr.strip().splitlines()[-1][:80]})" if r.returncode else ""))
    with open(OUT, "w", encoding="utf8", newline="\n") as f:
        f.write("# our function\tdonor name\tsimilarity %\tdonor  (tools/coddog_donors.py; leads, check before naming)\n")
        for ours, (theirs, pct, tag) in sorted(best.items(), key=lambda kv: -kv[1][1]):
            f.write(f"{ours}\t{theirs}\t{pct:.2f}\t{tag}\n")
    print(f"{len(best)} unnamed functions with a named near twin -> {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
