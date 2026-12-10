# Inventory sort prompt investigation

The proposed layout is a stock Select glyph followed by “Sort”, immediately
to the left of “○ Exit” on the same bottom-right baseline. The stock renderer
should determine the text width and spacing before the placement is finalized.
No prompt is drawn by this branch. The stock disc ELF is required to identify
the Exit entry and verify the Select glyph and layout.

## Stock menu path

- `MagLifeMenuItem__vfunc_12` calls `func_001B099C` for the item-menu update.
  The existing inventory overlay wraps that symbol to handle Select, checks
  that the menu is open and active and that `m_unk58 == 0`, and refreshes the
  bag slots and presentation when sorting changes their order.
- `MagLifeMenuItem__vfunc_06` calls `func_001AED08` from a separate translation
  unit. The latter takes the menu and render context and, with a nonzero
  context, submits its three `MnuRpk` layers in order 2, 1, 0 via
  `func_0018BD94`. A bag-specific linker wrap for `func_001AED08` is therefore
  a candidate integration point. Its declaration in the forwarding translation
  unit lists only the menu argument. Check the original call and incoming
  render-context register before using this hook.
- `func_001AEACC` allocates 120 entries in the main package and loads
  `fnt16US.bin`. `func_001AEC50` loads `data/mnurpk/mnuitem.rpk` through
  `D_002ACA20`. `func_001B0784` assigns `D_002ACB10` and populates the
  package from the sentinel-terminated `D_002B6F40` sprite table via
  `func_0018C190`, then calls `func_001AF928` and enables rendering.
  `func_0018C190` fills indexed entries with visibility, icon, position and
  animation data. `func_0018BD94` traverses the live entries and dispatches
  through `func_0018E05C`. The generic sprite renderer has a font path
  (`func_0018ED44` consumes `MnuSprElem::m_text`), but that alone does not
  establish which path draws Exit.
- The tracked source stops at external resource/table references and the
  `INCLUDE_ASM` bodies for `func_001AF928`, `func_001AFF5C`,
  `func_001B099C` and `func_0018E05C`. With the split ELF and disc resources,
  follow the bag initialization and update writes into `m_rpk`, then
  identify the Exit item in the draw dispatch. This will establish whether
  there is a reusable prompt record, whether Select has a stock glyph in the
  loaded assets, and whether a spare entry or a separate stock draw call is
  appropriate. No prompt ID, glyph index or position has been inferred from
  the general sprite table.

## Build verification

The investigated main revision is `7f5858070a6c080e1e90705dfd1a3874a4eea080`.
Host configuration reached ROM extraction and failed opening
`disc/SLUS_214.48`. No stock or overlay ELF was built. The values below are
reference values; none were measured on this branch. PR #6 also left the
HP-only checksum pending.

Run each row from the repository root with the disc-extracted NTSC-U v1.00
ELF and the project's `ror-build` image. XOR all little-endian 32-bit words
of each overlay ELF.

| Configure | Build | Reference or pending measurement |
| --- | --- | --- |
| `tools/dock python3 tools/configure.py` | `tools/dock ninja` | `build/ok`, ROM SHA-1 `fa157dc8763b2f376f6bb73a70b6a4c250181997` |
| `tools/dock python3 tools/configure.py --no-split --hp-bars` | `tools/dock ninja hp-bars` | Recompute on main and compare |
| `tools/dock python3 tools/configure.py --no-split --combat-qol` | `tools/dock ninja combat-qol` | `22E50BCC` |
| `tools/dock python3 tools/configure.py --no-split --locomotion-qol` | `tools/dock ninja locomotion-qol` | `CD062B40` |
| `tools/dock python3 tools/configure.py --no-split --inventory-qol` | `tools/dock ninja inventory-qol` | Prior `DF63C48E`; new value pending implementation |
| `tools/dock python3 tools/configure.py --no-split --hp-bars --inventory-qol --combat-qol --locomotion-qol` | `tools/dock ninja qol` | Prior `65411A01`; new value pending implementation |

After implementation, compare the standalone HP, combat and locomotion ELFs
byte for byte against main. In PCSX2, verify the glyph, baseline and spacing
alongside Exit, including bag opening and closing, inventory submenus and
language-dependent resources. Verify sorting and exiting from the prompted
state.
