# R33: names and fields from the native port's routine tables

Research only. Nothing here is applied. Proposed names are ours (inferred), never
original names. Data: `build/research/R33/names.tsv` (154 rows),
`build/research/R33/fields.tsv` (26 rows).

## Method

1. Read the five CSVs of the native Mac port (`symbols/US_NEW_GAME_SYSTEMS.csv`,
   `US_ROUTINE_INDEX.csv`, `US_BOOT_ROUTINE_INDEX.csv`, `US_NATIVE_BOOT_SYSTEMS.csv`,
   `US_G1_CANDIDATES.csv`; the sound/IRX index uses IRX-local addresses and was skipped)
   and joined them by US address (script `build/research/R33/join.py`).
2. Unnamed = no entry in `symbols/symbol_addrs.txt` / `config/symbol_addrs_manual.txt`,
   or only `func_*`, `D_*`, `FUN_*`, `Class__vfunc_NN`.
3. Ran `tools/ctxcard.py` on all 421 unnamed addresses (cards in
   `build/research/R33/cards/`), grepped their 361 notes for each address, and read the asm
   of the short or uncertain ones (`asm/<file>.s`) to check offsets and constants.
4. Confidence: high = their description and our asm/strings/callees agree directly (asserts,
   tail jumps, verified offsets); medium = call graph and role agree, no direct check;
   low = plausible only, or they rate it HYPOTHESIS, or the role is a guess.
   Where the current placeholder already carries a mangled suffix (`func_XXXX__8DogActorP6BedPfhi`)
   the proposal keeps the suffix so the signature is not lost.

## Counts

| | |
|---|---|
| addresses described (main ELF) | 508 |
| of those, unnamed here | 421 (incl. 24 with a mangled placeholder, 5 `vfunc_NN`) |
| proposed names | 154 |
| high / medium / low | 46 / 96 / 12 |
| unnamed, no proposal | 267 |

The 267 without a proposal are almost all rows of `US_ROUTINE_INDEX.csv` that say only
"Surveyed candidate; contract pending" or "Original component helper; bounded contract
in linked note" (about 133 + 93 + 38 rows), with no behaviour text; the media/sound ranges
0x17F0xx-0x18xxxx are covered only by one-line group notes. 3 more are VM bytecode
addresses in area A164 (0x4091CC, 0x4094A0, 0x40D740: not in the ELF), 1 is a data table
(0x2FC1F8) and 1 is the held-inventory pointer (0x79B980 = shared 0x7812C0 + 0x1A6C0,
already `m_itemHave` in `src/game/gamman.h`). Their useful content for those is the
group note, not a per-function description.

## The 30 most useful high-confidence names

1. `0x001C8CA4 canAddItem__6GamMan` - 12 slots x 0x10 at shared+0x1A6C0, id +8 (empty 0xA00), qty +0xA < 99.
2. `0x001C7E40 addItem__6GamMan` - pairs with the above; used by pickup commit.
3. `0x001C97C8 isMenuAllowed__6GamMan` - `ld` at +0x21F48 masked 0x80000000004 == 4 (m_sysFlg bit 2 and m_sysFlg2 bit 11).
4. `0x001C6C28 getMapId__6GamMan` - returns +0x21F7C (`m_unk21F7C` in gamman.h).
5. `0x001C204C loadChapter__6GamMan` - strings `data/SEQ/W%03d/W000.WRD`, `door_obj.bin`.
6. `0x001C47C4 loadArea__6GamMan` - string `data/%s/W%03d/A%03d/A%03d.ARA`.
7. `0x001C2F50 loadChapterAudio__6GamMan` - `data/snd/xv/1001.se`, `1102.se`.
8. `0x001CD7C8 dispatchTransition__6GamMan` - kinds 1/2/3 -> loadChapter / prepareArea+loadArea / noop.
9. `0x001DEE78 checkTrgWork__6GamMan` - worker of `check_trg__6GamMan` (1870 instr).
10. `0x001DD5E8 registerTrg__6GamMan` - caller `create_trg__6GamMan`.
11. `0x001DBFA0 getIdRecord__6GamMan` and `0x001DD00C chkIdFlag__6GamMan` - ID = category (id>>9, <10) + index (id&0x1FF), jump tables.
12. `0x001DB8E8 lookupMapName__6GamMan`, `0x001DBCF0 bindMapMetadata__6GamMan`, `0x0017EA44 getMapRecord` - map metadata chain.
13. `0x001D890C getActorPosition__6GamMan` - slot*0x4D0+0x40 in MagScene's actor array (D_006FE6A0 = mode+0x2920).
14. `0x001D1A48 hasActiveMode__6GamMan` - `D_00727BD0 != -1`.
15. `0x001F4A24 TskMsgMan::TskMsgMan` - contains the string "TskMsgMan::TskMsgMan".
16. `0x0010C568 attachMotionPack__8DogActorP6BedPfhi` - asserts `theIndex < (4)`, `m_pack_motion[index] == __null`.
17. `0x0010CD5C initPackage__8DogActorP6BedPfhPvii` - copies the package, calls the model and motion setup.
18. `0x0011533C initMatrices__8DogModel` - 0x84 bytes per node = m_mat_local + m_mat_model + m_mat_flag.
19. `0x0013262C updateActors__8MagScene` - 128-slot loop calling DogActor update and the sound check.
20. `0x00133454 collideSegment__8MagScene` and `0x00133D10 collideWall__8MagScene` - tail-call DogModel collide / collideWall.
21. `0x0013D8F8 updateCameraPath`, `0x0013E190 interpolateCameraPath` - asserts `thePath`, `numpos > 0 && numpos < 256`, `theF` in [0,1].
22. `0x00131550 getFadeState__8MagScene` - selector at +0x43700, state at +0x41850.
23. `0x0011C64C collectPickupItems` - asserts `theRange >= 5.0f`, `theData`, `theMax >= 10` (parameter names).
24. `0x0011B07C startPickup`, `0x0011CBF4 canAcquireItem` (tail jump to canAddItem).
25. `0x0017F200 sndUpdate`, `0x0017F3B8 sndUpdateMasterFade`, `0x001809D8 sndOpenXVab` - sound manager frame update and XVAB bank registration.
26. `0x001A92A0 updateTitle` - tail-jump target of `MagLifeMenuTitle__vfunc_12`.
27. VM natives: `0x00208B98 vmAreaTransition`, `0x00208E24 vmFade`, `0x002090E0 vmAreaLinkQuery`, `0x00209D4C vmActorPosition`, `0x0020ABFC vmGroundQuery`, `0x00206640 vmCamera` - each calls the game routine their note names.
28. `0x0022B4B8 i3mCheckSignature` (string `I3D_I3M` + memcmp) and `0x0022B518 i3mRelocate`.
29. `0x0021B490 setGifTag`, `0x0021C928 packUV`, `0x0021C940 packXYZ` - exact bit packing seen in asm (u|v<<16; x|y<<16|z<<32).
30. `0x0020E400 getAreaPathPrefix` - returns `&D_002D9910`.

(Medium names worth reviewing next: the surface-query chain 0x17C340..0x17DD5C in
`unk/WrdSrv`, the VM task chain 0x20EFAC..0x214AC4, the movie wrappers 0x18154C/0x181644/0x1816B0,
and the player move functions 0x11EA04/0x11EE00/0x120668/0x1207A8.)

## Disagreements and refinements

- **"Brightness" is really "noise".** Their notes call the scalar at shared +0x22214/+0x22218,
  set by `0x1D3A38` and held by `0x1D3AC8`, a "shared scalar / brightness". Our asm: `0x1D3A38`
  skips when `sysFlg & 0x40`, stores its argument at +0x22218, computes
  `arg * [+0x21FA0] / 255.0 * 2` and passes it to `0x130DE0` (`sw a1, 0x30(a0)`), whose
  neighbours in the asm are `MagLifeNoise` methods; the target object is MagScene+0x418F0.
  `gamman.h` already says +0x22214 is `chkNoise`. So these are the noise-effect level, and the
  proposed names are `setNoise`, `holdNoise`, `restoreHeldNoise`, `saveNoise`, `setNoiseLevel__12MagLifeNoisei`.
- **64-bit flag word.** They read +0x21F48 as one 64-bit value (`ld`). Our header has two
  32-bit fields `m_sysFlg` (+0x21F48) and `m_sysFlg2` (+0x21F4C); the two agree (mask
  0x80000000004 = sysFlg bit 2 and sysFlg2 bit 11). Not a conflict, but a compiler-visible
  `unsigned long long` load, which a matching build must reproduce.
- **Stale handle.** They say the message handle at +0x222A0 stays stale after an active removal
  (a runtime observation); `m_msgTaskID` is the right field, behaviour is not checkable statically.
- Their `0x1C58B8` ("original return-zero method"), `0x1C1A88`, `0x1C46F4`, `0x1C4F30` ("empty") all
  match our asm (two instructions). They are named `noop*`; the real names are unknown.
- Their "start menu eligibility" (`0x13F0C0`) and "select map eligibility" (`0x1C97F0`) are
  consistent with our callees; we did not verify the item IDs 0x0AD0-0x0AD2 or the player states 7/19/10.
- Several of their "STRONG EVIDENCE" statements concern runtime traces (observed values),
  which static asm cannot confirm: these stay medium/low here.

## Fields (see fields.tsv)

Confirmed by our asm: GamItemHave slot layout (12 x 0x10, id +8, empty 0xA00, qty +0xA, stack cap 99),
`+0x21F7C` is the map ID, `+0x21FA0` is a scale (currently `m_pad21FA0` in gamman.h; candidate name
`m_noiseScale`), `+0x22214` saved noise (-1 = none), `+0x22218` current noise, the 12-bit ID encoding
(category id>>9 < 10, index id&0x1FF), MagScene actor stride 0x4D0 with position at +0x40,
DogModel 0x84 bytes per node. Not re-checked in asm (low): DogActor +0x45C interval / +0x460 counter,
MagLifePC +0x210=45 / +0x214=20, +0x22530 camera stack depth.

## Open questions

1. Which class do the `game/gamtrg` and `unk/001D1BEC` free functions belong to? All take the
   shared block (D_007812C0) as `this`, so `GamMan` is proposed, but the split files are inferred.
2. Do the `unk/WrdSrv` surface-query functions (0x17C340-0x17DD5C) really live with the WRD
   server, or in a separate world-query file? The file name is inferred.
3. `0x1311F4` (processFadeRequest): the op codes (2 and 6) map to fade in / out through the VM
   callback; the exact meaning of the other ops is unchecked.
4. Is `MagLifeFader__vfunc_06` / `MagLifeFadeKeyHole__vfunc_06` the `render` slot? It matches
   `MagLifeWindow::render` (same slot, I3dRenderStage argument), but the vfunc table was not dumped.
5. Sound manager and movie names (0x17F0D0..0x18xxxx) are by call graph only; the RX donors
   (`rx/`) may name the library calls these wrap, which would settle several of them.
6. The 267 undescribed rows: their linked notes (`US_N1_MEDIA.md`, `US_N1_INPUT.md`,
   `US_N1_FRAME.md`) group functions by role; a second pass could name the 0x17F-0x180 sound
   range and the 0x18BD94 sprite code if the owner wants more.
