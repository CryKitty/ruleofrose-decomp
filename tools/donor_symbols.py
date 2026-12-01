#!/usr/bin/env python3
"""Name functions shared with other games whose executables kept symbols.

    tools/.venv/bin/python tools/donor_symbols.py      # writes symbols/donor_symbols.tsv

A donor is an executable of another game, extracted from the owner's own
disc into disc/<dir>/ (never committed), that still has its .symtab and the
relocations of its code. Today: PoPoLoCrois - Tsuki no Okite no Bouken
(SCPS-15063, Japan, 2004; build with .symtab, .relmain, DWARF 1 .debug and
.line; its own code built with Metrowerks, Sony's RX library with GCC).
Both games link SCE Japan's RX library (RX_SCE_LIBRARY_VERSION:4: our
rx/, formerly mw/sound: rxSnd*/rxFile*/rxTh*/rxSys*/rxGs*) and much of the same SDK.

Arc the Lad: Twilight of the Spirits's hidden 2002 disc (inside ARC.000 on
the US retail SCUS-97231, found by tools/disc_scan.py --deep) keeps two
debug builds, DATAIMG/KOGA/MAIN.ELF and MAIN_OLD.ELF (.symtab, .mdebug,
.stab, RX library version 4) without relocations: for those the masks come
from the instructions themselves (see heuristic_masks).

A donor function names one of ours when the donor's bytes, with its own
relocation fields masked (R_MIPS_26 keeps the opcode, HI16/LO16 the upper
half, R_MIPS_32 the whole word), equal ours at one of our function starts
with the same mask. As in tools/sce_symbols.py: functions with fewer than
256 non-relocated bits are ignored; an address that matches several names
is dropped, and so is a global name that matches several addresses. Only
the names (and sizes) are written; nothing of the donor's code.

Precedence (tools/ror_symbols.py): linkonce and sce-sdb names win; a donor
name never replaces one, nor takes a name already used elsewhere.
"""
import collections
import hashlib
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import sce_symbols as ss  # noqa: E402

DONORS = [
    # (id, path, sha256, code section, its relocation section)
    ("popolo", "disc/popolo/SCPS_150.63",
     "f97b7bc048d6ca3d833579ab05b20d3f223d9c2768a989f6d54361183b1a2e4b", "main", ".relmain"),
    # relocation section None: linked executables, masks from the instructions
    ("arc2002", "disc/arc_koga/DATAIMG_KOGA_MAIN.ELF",
     "bda0381c685b6c183a4799e255aee64928e3457c1bd64dc2f1ebb15d2e04a580", ".text", None),
    ("arc2002old", "disc/arc_koga/DATAIMG_KOGA_MAIN_OLD.ELF",
     "e6885b4b6e722ac54a1008b55bcce6cb2a23c99bc2c827b8ed0773d748600b1b", ".text", None),
    # Suikoden Tactics (USA) SLUS-21245, Konami 2005: the retail SLUS_212.45 is
    # stripped, but the unstripped MAIN.ALL of the 2005-08-08 build (.symtab,
    # 16,335 functions, .mdebug; the owner's copy, extracted to
    # disc/suikot_sym/) names the 2005 SDK and GCC runtime.
    ("suikot", "disc/suikot_sym/MAIN.ALL",
     "06b6a953943a5f537ffd62614d9a92f37b13bcb78be3484631cd7dd549c53dc7", ".text", None),
    # Uo: 7-tsu no Mizu to Densetsu no Nushi (SCPS-15069, SCEJ / Sega WOW,
    # 2004-01-27 build from debugging.games; owner's copy in disc/uo_sym/):
    # .symtab + .relmain like PoPoLoCrois (own code Metrowerks, libraries GCC).
    ("uo", "disc/uo_sym/SCPS_150.69",
     "1d06d87b58dbd2b6aed5105d55058ef14735b33e44bcef7b26e387d771cf309b", "main", ".relmain"),
    # Driver: Parallel Lines (Reflections, GCC, .symtab + .mdebug): Europe
    # 2006-02-06 and USA (the 2004-11-03 and 2006-01-06 archives hold the same
    # ELF). Chicken Little (Avalanche, SLUS-21088, 2005-08-19, .symtab +
    # .mdebug + MAP). From debugging.games, owner's copies in disc/.
    ("drivereu", "disc/driver_eu_sym/SLES_535.56",
     "024b78b2ed45ecebfe094fb17ea5a20f1ec1e0b40d2c7dcf20c8cd2565a71b7c", ".text", None),
    ("driverus", "disc/driver_us06_sym/SLUS_212.71",
     "42f04b421a923baab266b8e9e02aead8f7e96c7f3282306b458655a77d0eb9eb", ".text", None),
    ("chicken", "disc/chicken_sym/CHICK.ELF",
     "5d5448aa0cb39b5f74914231a6713ab16523f2ee995bdf098f0e2b9dee4a49db", ".text", None),
    # Full Spectrum Warrior (SCED-52196, OPS2M Special Edition 20 demo, 2004)
    # and TOCA Race Driver 3 (SCUS-97454, OPM 102 demo): SN ProDG builds with
    # an empty .symtab and their names in .sndata (tools/sndata.py). Okami's
    # demo (SCED-54407) has .sndata too, but its names are scrambled.
    ("fsw", "disc/fsw_sym/FSW.ELF",
     "e9060f4957b61e1b9790b141e446460e1b8877fc1f22f5c6603337d4ff147727", ".text", None),
    ("toca3", "disc/toca3_sym/RD3.ELF",
     "337e6dee1ec640ae96b5fbe2791a73e8103cab4ee9f1b78997a35c22a0ca1449", ".text", None),
    # Ka 2: Let's Go Hawaii (SCPS-15045, SCEJ, retail disc mastered
    # 2003-06-08): the shipped SCPS_150.45 keeps .symtab, .relmain and DWARF 1
    # like PoPoLoCrois. Arc the Lad: End of Darkness prototype (2005-01-11,
    # "For Print Preview Only 1-28-2005", Hidden Palace): the main ELF is
    # stripped, but DATAIMG/NTGUI/NTGUI.ELF (.symtab + .mdebug) and the
    # relocatable DLL/DO_DNAS.DLL (.symtab + .rel.text) keep their names.
    ("ka2", "disc/ka2/SCPS_150.45",
     "b46c7cf9bd951eeb043e5595bc1eab90f6626212c9facc1bc96c6f7e946dd0cc", "main", ".relmain"),
    ("arceodgui", "disc/arceod_0111/DATAIMG_NTGUI_NTGUI.ELF",
     "d028e4e084a52e400a9dff14df1c8027fb5827e7f0a5ab29925d4178a831ee0e", ".text", None),
    ("arceoddnas", "disc/arceod_0111/DLL_DO_DNAS.DLL",
     "57fdd2d6e789ad61eedac0cff84a459fdbeb1e28da3f76d086f368c48104cd65", ".text", ".rel.text"),
    # Fatal Frame II / Project Zero 2 (Tecmo, GCC, .symtab + .mdebug, from
    # debugging.games): the 2004-02-06 prototype SLES-52384 (with ZERO2.MAP),
    # USA SLUS-20766, the 2003-08-18 European build and Korea SCKA-20023.
    ("ff2proto", "disc/ff2_proto/SLES_523.84",
     "5bc47cb1de6004118cec3f2c614b576351196293f634caa9af1ff2500a0ea475", ".text", None),
    ("ff2us", "disc/ff2_us/SLUS_207.66",
     "a841842ebc16aec2c70da12415b0063e77d7c9ea534f2ed9ce7125a2fd74960d", ".text", None),
    ("ff2eu", "disc/ff2_eu/SLPS_999.99",
     "95ebb46b079f3f0c3ba1ece75397188cda26c7b23db4133e5c9b7ff935f897c8", ".text", None),
    ("ff2kr", "disc/ff2_kr/SCKA_200.23",
     "44b0e7e947f0f17452f64281d3fb5e05e1d7929ba611995b9a27386a0ae560d7", ".text", None),
    # Resident Evil 4 review debug build (SLPS_000.00 on the "RE4 Review" disc,
    # mastered 2005-06-30; Capcom, SN ProDG GCC, .symtab + .mdebug): SDK 3.0.
    ("re4review", "disc/re4review/SLPS_000.00",
     "8dd10fbdcc506ee9534dbfd3ab1376a766e4db6fe052b793f13693e73e7b58f7", ".text", None),
    # Tried 2026-11-29 and left out: Sakura Taisen 3 (SLPM-65900) and Steamboy
    # (SLPS-25502, demo SLPM-60265) keep DWARF 1 names (tools/dwarf1.py reads
    # them) but are Metrowerks builds: 0 and 3 matches, and those 3 are the
    # games' own copies of libvu0 code under other names.
]
# I-type opcodes whose immediate can be the %lo of an address: addiu, ori
# and the loads/stores (lb..sw, lwc1/swc1, ld/sd, lq/sq, ldl/ldr/sdl/sdr...)
LO_OPS = {0x09, 0x0D, 0x1A, 0x1B, 0x1E, 0x1F} | set(range(0x20, 0x30)) | {0x31, 0x37, 0x39, 0x3F}
OUT = ROOT / "symbols/donor_symbols.tsv"
RELOC_MASK = {2: 0, 4: 0xFC000000, 5: 0xFFFF0000, 6: 0xFFFF0000, 7: 0xFFFF0000}   # R_MIPS_32/26/HI16/LO16/GPREL16
FREE_BITS = {0: 32, 0xFC000000: 26, 0xFFFF0000: 16}


def heuristic_masks(body, base):
    """Masks for a linked executable without relocations, per function the
    caller slices: j/jal targets (R_MIPS_26), every lui immediate (HI16),
    and the immediate of an addiu/ori/load/store whose base register a lui
    set earlier in the same function (LO16). Over-masking only costs
    matches (the 256-bit floor), it never names a wrong function."""
    masks, lui_regs = {}, set()
    for o in range(0, len(body) - 3, 4):
        w = int.from_bytes(body[o:o + 4], "little")
        op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        if op in (2, 3):
            masks[base + o] = 0xFC000000
        elif op == 0x0F:
            masks[base + o] = 0xFFFF0000
            lui_regs.add(rt)
        elif op in LO_OPS and rs in lui_regs:
            masks[base + o] = 0xFFFF0000
    return masks


def donor_functions(path, sha, code, relsec):
    data = (ROOT / path).read_bytes()
    if hashlib.sha256(data).hexdigest() != sha:
        raise SystemExit(f"{path}: not the expected build (sha256 differs)")
    e = ELFFile(open(ROOT / path, "rb"))
    secs = list(e.iter_sections())
    idx = next((i for i, s in enumerate(secs) if s.name == code), None)
    if idx is None:
        # unnamed sections (Sakura Taisen 3, Steamboy: Metrowerks-style
        # headers): the largest executable one holds the code
        idx = max((i for i, s in enumerate(secs) if s["sh_flags"] & 0x4 and s["sh_size"]),
                  key=lambda i: secs[i]["sh_size"])
    sec = secs[idx]
    base = sec["sh_addr"]
    body = sec.data()
    masks = {}
    if relsec:
        for r in e.get_section_by_name(relsec).iter_relocations():
            m = RELOC_MASK.get(r["r_info_type"])
            if m is not None:
                masks[r["r_offset"]] = m
    symtab = e.get_section_by_name(".symtab")
    if symtab is not None and symtab.num_symbols():
        funcs = [(s.name, s["st_value"], s["st_size"], s["st_info"]["bind"]) for s in symtab.iter_symbols()
                 if s["st_info"]["type"] == "STT_FUNC" and s["st_shndx"] == idx]
    elif e.get_section_by_name(".sndata") is not None:
        # empty .symtab, SN Systems ProDG names in .sndata (Full Spectrum
        # Warrior, TOCA Race Driver 3 demos: tools/sndata.py)
        import sndata
        funcs = [(n, lo, hi - lo, "STB_GLOBAL") for n, lo, hi, _ in sndata.functions(ROOT / path)
                 if base <= lo and hi <= base + len(body)]
    else:
        # no .symtab: the DWARF 1 .debug names every function and its range
        # (Sakura Taisen 3, Steamboy: tools/dwarf1.py)
        import dwarf1
        funcs = [(n, lo, hi - lo, "STB_GLOBAL" if g else "STB_LOCAL") for n, lo, hi, g in dwarf1.functions(ROOT / path)
                 if base <= lo and hi <= base + len(body)]
    for name, a, size, bind in funcs:
        if size < 32:
            continue
        if not relsec:
            masks = heuristic_masks(body[a - base:a - base + size], a)
        mk = [(o - a, m) for o in range(a, a + size, 4) if (m := masks.get(o)) is not None]
        if 32 * (size // 4) - sum(FREE_BITS[m] for _, m in mk) < 256:
            continue
        yield (name, bind, body[a - base:a - base + size], mk)


def main():
    rom = (ROOT / "build/SLUS_214.48.rom").read_bytes()
    starts = ss.function_starts()
    by_first = collections.defaultdict(list)
    for a in starts:
        by_first[rom[a - ss.BASE:a - ss.BASE + 4]].append(a)
    rows = []
    for did, path, sha, code, relsec in DONORS:
        at = collections.defaultdict(set)        # our address -> {(name, bind, size)}
        where = collections.defaultdict(set)     # name -> {our addresses}
        n = 0
        for name, bind, fb, mk in donor_functions(path, sha, code, relsec):
            n += 1
            masked0 = dict(mk)
            if 0 in masked0:
                continue        # first word relocated: no cheap prefilter (rare)
            h = ss.masked_sha1(fb, 0, len(fb), mk)
            for a in by_first.get(fb[:4], ()):
                if a - ss.BASE + len(fb) > len(rom):
                    continue    # longer than what is left of our image
                if ss.masked_sha1(rom, a - ss.BASE, len(fb), mk) == h:
                    at[a].add((name, bind, len(fb)))
                    where[name].add(a)
        kept = 0
        for a in sorted(at):
            names = {x[0] for x in at[a]}
            if len(names) != 1:
                continue
            name, bind, size = next(iter(at[a]))
            if bind == "STB_GLOBAL" and len(where[name]) != 1:
                continue
            rows.append((a, did, name, size))
            kept += 1
        print(f"{did}: {n} donor functions tried, {len(at)} of our addresses matched, {kept} named")
    # Donors that name one address differently (a debug-print stub each game
    # calls its own way) leave it unnamed; agreeing donors keep one row each.
    names_at = collections.defaultdict(set)
    for a, did, name, size in rows:
        names_at[a].add(name)
    split = sorted(a for a, n in names_at.items() if len(n) > 1)
    if split:
        print("donors disagree, dropped: " + ", ".join(f"{a:08x} {sorted(names_at[a])}" for a in split))
    rows = [r for r in rows if len(names_at[r[0]]) == 1]
    with open(OUT, "w", encoding="utf8", newline="\n") as f:
        f.write("# Generated by tools/donor_symbols.py (names only; donors are the owner's discs)\n")
        f.write("addr\tdonor\tname\tsize\n")
        for a, did, name, size in rows:
            f.write(f"{a:08x}\t{did}\t{name}\t{size:x}\n")
    print(f"{len(rows)} names -> {OUT.relative_to(ROOT)}")
    pre = collections.Counter(re.match(r"_*([A-Za-z][a-z]*(?:[A-Z][a-z]+)?)", n).group(1) for _, _, n, _ in rows)
    print(dict(pre.most_common(15)))


if __name__ == "__main__":
    main()
