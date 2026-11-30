# Gemini research, 2026-11-30: i3d candidates from staff credits

Outside research (Gemini, run by the owner). Its claims are **not checked**
here; the credits in particular were not verified by us.

## Claim

The SCEJ graphics/tools group credited on the three games known to carry i3d
assets (ChainDive 2003, Ape Escape 3 2005, Rule of Rose 2006) is the same:
Koichi Yoshida, Yukitada Maruyama, Yoshiro Watanuki, Makoto Izawa (plus
Keiso Shimakawa and Kazuo Kato on Ape Escape 3, Nanami Abe and Hiroshi
Sekiguchi on Rule of Rose, as "Development Technology"). It is separate from
the SCEJ Sound Library Team (Isamu Terasaka, Mitsuteru Furukawa, Tomohito
Ito), which points to RX instead.

## Candidates it ranks (i3d)

1. BLOOD+ Souyoku no Battle Rondo (PS2, SCPS-15112, Eighting/SCEJ,
   2006-07-27): the same six names under Technical Support / Special Thanks.
2. Poinie's Poin (PS2, SCPS-15013, Alvion/SCEJ, 2002) and its taikenban:
   Alvion's other PS2 game, .FLD containers like ChainDive.
3. Ghost in the Shell: SAC (PSP, ULUS-10020, G-Artists/SCEJ, 2005): the
   Ape Escape 3 R&D names. A PSP build cannot donate bytes (Allegrex), only
   API names, and only if it kept symbols.
4. Ape Escape: Pumped & Primed (SCPS-15071, 2004), Million Monkeys retail
   (SCPS-15115, 2006).
5. Ape Escape 2 (SCPS-15025, 2002) and its 2002-05-08 internal prototype.
6. Koufuku Sousakan (UBIK/SCEJ, 2004), then Genji, Wild Arms 4, Siren 1-2,
   Bleach PS2 titles, Brave Story, Hungry Ghosts, Deka Voice, Gacharoku.

Screening signature: in the ELF, `i3d_package_version`, `i3d_`, `i3r`,
`.i3d/.i3m/.i3c`; in unpacked data, `I3D_BIN`, `I3D_I3M`, `I3D_I`.

## Our assessment

- It answers "which games link i3d", not "which ones kept symbols". For
  naming we need symbols; another stripped build only gives a third
  instruction comparison (Ape Escape 3 already covers 68-72 % of our i3d
  code, notes/I3D.md).
- Worth a check only where a build with symbols may exist: a debug or
  prototype disc (Hidden Palace, debugging.games) of BLOOD+, Poinie's Poin,
  Ape Escape 2's internal prototype, or a PSP Ghost in the Shell build with
  symbols (for API names, matched by assert strings and structure).
- BLOOD+ (July 2006) may carry a newer i3d than ours (050121-stable-050826):
  closer in time than Ape Escape 3, so useful for the comparison even
  stripped, if the owner has the disc.
- Uo: confirmed as an RX donor (2026-11-29, 669 matches), no i3d, as the
  report predicts from its credits.
