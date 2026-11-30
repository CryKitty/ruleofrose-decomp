# Rule of Rose native Mac port (ignusloki/rule-of-rose-native-port), checked 2026-11-30

Private repository shared with the owner; zip of main at its 2026-11-29 01:18 commit.
**No licence file**, but on 2026-11-30 the owner reported their **permission** to use their two
patches and their routine tables here (under our MIT licence, with credit). Applied: both patches.

## News since the first look (2026-11-24)

- **They use our project.** docs/EXTERNAL_DECOMP_RECONCILIATION.md (2026-11-26) pins our
  public main 2acad310 (45.10 %) as "the reference for recovered PS2 source". Checks they
  ran with our code on arm64:
  - our unmodified bed/bedpfh.cpp read 1,482 archive headers and 11,904 members exactly
    like their own reader;
  - Jennifer's attack selector (0x12C104) compiled from our C++ agreed with the original
    on all 75 cases (registers, guest writes, instruction counts);
  - our pose routine DogActor::func_0010DF54 (0x10DF54), patched for PC, reproduced six
    original pose samples (Jennifer pc_wait, the standard imp's walk).
- **Two patches for us** (patches/ruleofrose-decomp/, against 2acad310, by Felipe de Lima):
  - portable-pose-node.patch: dog/dogactor.cpp func_0010DF54 passes the node index with
    `asm volatile("daddu $5, ...")` and a one-argument alias; that cannot assemble on a PC
    target. The patch uses the typed `func_0010DD30(i)` call under `#ifdef TARGET_PC`.
    A real portability bug that tools/host_check.py does not see (it does not assemble).
  - nested-motion-bank.patch: docs/formats/rpk.md: nested US motion banks use flags
    0xC013 (10 banks in DATA/CH/CHARA.RPK, 14 in DATA/CH/PC/PC/MOTIONPK.RPK, 1,354 user
    words, dog/dogactor reads the low 12 bits), plus a standalone host test.
  Both are worth taking once their owner agrees to the terms (our MIT).
- docs/EXTERNAL_PAL_RECOMP_COMPARISON.md: Pedro Pinho's rule-of-rose-recomp
  (ptfpinho23, MIT) **v0.1.5 now accepts the US disc (SLUS-21448)**, not only the PAL
  one: a running PC reference of our exact executable (VU1 microcode extractor reproduces
  the same 16,384-byte image). Useful for the port and to watch behaviour.
- Their tables now describe 155 + 314 + 93 + 26 routines with US addresses
  (reverse/symbols/*.csv); **about 480 of them are still unnamed here** (133 in
  US_NEW_GAME_SYSTEMS.csv, 265 in US_ROUTINE_INDEX.csv, 72 boot routines). Their
  descriptions (behaviour, fields) would help naming, with permission.

## Suggested answer to them (owner's decision)

Thank them; ask for permission to apply the two patches under our MIT licence (credit
in the commit) and to use their routine tables as naming references; offer our names
and types in whatever form helps them (CSV address, name, size, provenance).
