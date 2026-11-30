# External repos checked 2026-11-30: RosePan, RoR_AR, RozuRecomp 6ad9152

## wagrenier/RosePan

"Rule of Rose AI Code Recreation & Port": a PC port (SDL3, FFmpeg for the
movies) rebuilt function by function from SLUS_214.48 into C++ over a PS2-SDK
platform layer, by the author of MioPan (Fatal Frame 2) and ReiPan (Fatal
Frame 3). Created 2026-10-22, last push 2026-11-24. **No licence file**: all
rights reserved by default, so none of its code may be copied here.

Its function list (`ror_functions.txt`, 12 320 lines; status.md at 27e6418)
names 99 % of the game, but by provenance: 1449 `sym` (the ELF's own
linkonce section names, which we have too), 543/133 `lib`/`lib?` (library
matches), 268 `lib-ctx` and 5543 `ror` (**names it invented from reading the
code**). Its i3d file split (i3d/i3dpacket.cpp, i3d/i3dtex.cpp,
i3d/i3rroot.cpp...) and names such as i3dDrawSetInit or i3dPktDmaTag are of
the invented kinds: our ELF has no i3d source path string. So nothing in it
is an original name beyond what we already have.

Possible later use (port stage only, by reading, not copying): which game
behaviours it already runs on PC, as a cross-check for our own port.

## DelaMarc/RoR_AR

A Unity/Vuforia augmented-reality model viewer (C#, 2025) showing Rule of
Rose models. A .unitypackage with converted assets; no code or names of the
game's. Not useful here.

## RibhuNoodleBoodle/RozuRecomp commit 6ad9152 (2026-11-15)

"complete SLUS_214.48 function map and VU microprogram exclusion": adds
config/slus_21448.csv/.toml (its function boundaries and names) and the
generator. Already covered: R30 checked its 29 name leads against our
disassembly (notes/research/R30-rozu-names.md), and tools/entry_check.py
found no function start we miss.

## Siren discs (checked 2026-11-30)

Owner's discs: Forbidden Siren 2 (Europe, SCES-53851, mastered 2006-05-18; the game of
wagrenier's YamiPan port), Forbidden Siren (Europe, SCES-51920) and its demo (SCED-52260).
All stripped. Siren 2 links RX 4 (no i3d): **96.9 %** of our RX code's instruction 24-grams
(0x237D00..0x24B490, immediates masked) are in it, BLOOD+ 99.7 %, PoPoLoCrois 69.2 %: Siren 2
and BLOOD+ carry nearly the same RX build as ours, so a PC reimplementation of RX for Siren 2
(YamiPan) is close to what our port needs. Siren 1 has neither RX nor i3d. The Arc the Lad
2002-04-04 archive from debugging.games is byte-identical to disc/arc_koga/DATAIMG_KOGA_MAIN_OLD.ELF.

## William's answers (Discord, 2026-11-30)

- Licence: the Pan ports (RosePan, YamiPan...) are **GPL-3.0**; he is fine with us using his
  code and citing him. Decision (owner): the decomp stays MIT; the PC/Vita port will be a separate
  GPL-3.0 repository, where his code can go. Nothing of his code enters this repository.
- His PS2-SDK layer is his own code: nothing from Sony's SDK or ps2dev.
- Siren 2 reuses the same RX library (we measured 96.9 %), nothing of the rendering.
- VU1: not emulated but reimplemented on the GPU; most of i3d's VU1 math can be dropped on a
  modern GPU, only the lighting was kept exact. The likely route for our port too.
