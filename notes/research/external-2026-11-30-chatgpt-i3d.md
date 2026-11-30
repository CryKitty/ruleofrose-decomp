# ChatGPT deep research, 2026-11-30: original names for SCEJ's i3d package

Outside research (ChatGPT, run by the owner, prompt in
`INVESTIGACION_CHATGPT_I3D_2026-11-30.md`). Summary with our checks.

## Result

No public build of BLOOD+, Ape Escape 3, Rule of Rose or ChainDive is
documented with .symtab, .mdebug, DWARF or a .MAP. debugging.games has no
entry for any of the four (its PS2 index does list other DWARF/MDEBUG builds,
so the absence is meaningful). Rule of Rose's only public prototype is the
2006-07-19 trade demo SLUS-28064, already checked (stripped).

## New facts (sourced in the report, not checked by us)

- BLOOD+ (SCPS-15112) Japanese credits list under Technical Support:
  Koichi Yoshida, Yoshiro Watanuki (綿貫 義郎), Makoto Izawa, Hiroshi
  Sekiguchi, Nanami Abe (raido.moe staff page). Only the retail is
  catalogued (Redump "Original").
- Makoto Izawa: inventor on SCE patent JP2007108928A (filed 2005-10-12, a
  drawing-processing method: level of detail by distance); later Lead
  Programmer of The Last Guardian (JAPAN Studio Product Development
  Technology Group). No i3d names in the patent.
- Koichi Yoshida: at CEDEC 2016 in SIE JAPAN Studio, Product Technology
  Department, Game Engine Development Section.
- Do not merge 綿貫義郎 (BLOOD+ credits) with 綿貫善郎 (Square Enix rigging
  artist at CEDEC): different kanji.
- No public source ties i3d to Koufuku Sousakan, Genji, Wild Arms 4, Siren,
  Bleach, Brave Story, Hungry Ghosts, Deka Voice or any PSP title.

## Tools and naming provenance

ZenHAX (2020) and ResHax (2024) threads document I3D_BIN (meshes, bones) and
I3D_I3M (animation) in Ape Escape 3 and Rule of Rose (.mdl); readers:
Murugo's mdl2obj.py, Durik256's Noesis fmt_i3dg.py, a Bigchillghost plugin.
Their names (Node, Submesh, MeshInstance, materialIndex, dataOffs...) are the
tool authors', **not Sony's**: use them for layouts only, never as original
names, unless RTTI, linkonce, a symbol or a string in the game confirms them.

## State on our side (2026-11-30)

The i3d range 0x218500..0x237D00 has no named function in
symbols/symbol_addrs.txt: every i3d name we have comes from outside it
(DogModel's linkonce wrappers such as getI3rRootPtr__8DogModel and the
tag_I3r*_s structure names in their mangled signatures). BLOOD+ (97 % of our
i3d 24-grams) stays the best lead: one build of it with symbols would name
nearly the whole package.
