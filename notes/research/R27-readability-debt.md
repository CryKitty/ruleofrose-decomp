# R27: where to pay the readability debt cheapest

DeepSeek V4.1 Flash (free, OpenCode), 2026-12-01, read-only; spot-checked by the coordinator (magscene:156 -> m_unk41880 exists in magscene.h, but as unsigned char[0x10]: a rename plus a retype; MnuPBook:33 alias confirmed).

**Method.** `tools/rules_check.py --list` (542 offsets, 2,284 aliases, 129 files; `mw/` excluded). I rebuilt a class→offset map from the `// +0x..` comments (3,223 members, 368 classes in `.h`+`.cpp`) and resolved each base through the enclosing function's params, locals and one-level `->` chains. Verified samples against `grep` (e.g. `func_001C6A40` really is declared at `gamman.cpp:18`).

**Offsets (542).** 47 are pure renames — 40 in a `src/**/*.h`, 7 in cpp-local structs; 62 need a new `m_unkXX` (39 in an existing header, 23 cpp-local); 342 are hard (≈310 `int arg0`, ≈55 `void *`, 8 `char *`); 86 unresolvable (vtable/list chains, e.g. `BdlMain.cpp:258` `curOut->m_vtbl+0x20`); 3 unparsed.

**Aliases (2,284).** 479 already have a real declaration elsewhere (delete + use it); 1,514 need a new prototype; 291 duplicate a target already aliased in the same file (signature conflict, not free); 604 are `(...)` varargs. `func_` targets 1,839, data/`_vt$` 118, mangled 327.

| file | ren | new | hard | del | dup | examples (line: symbol) |
|---|---|---|---|---|---|---|
| unk/MnuPBook | 0 | 1 | 0 | 20 | 47 | 33 `Xiii_func_0017F8FC`; 59 `X_func_001348B0_v1` |
| unk/MnuDiary | 0 | 0 | 7 | 17 | 42 | 23 `D_007812C0_v2`; 61 `D_007812C0_DBC8` (4 aliases of one global) |
| unk/MagLifeWindowDebug | 0 | 0 | 7 | 12 | 34 | 3 `Xvii_func_00145A10`; 42 `X_func_00169810(...)` |
| unk/001B64C4 | 0 | 0 | 1 | 32 | 8 | 7 `X_func_001C6A40`; 164 `X___builtin_delete` |
| unk/00166AD0 | 0 | 0 | 0 | 19 | 20 | 5 `X844_DA228`; 28 `cHas` |
| game/gamman | 0 | 0 | 0 | 22 | 15 | 153 `D_007A4440_CD25C`; 150 `X_func_00138BC4_CA72C` |
| mnu/mnuSelectLanguage | 0 | 0 | 31 | 28 | 8 | 41 `X_func_001C6A40`; 166/235 `func_001348B0` twice |
| unk/001BE2CC | 0 | 0 | 1 | 28 | 8 | 8 `X_func_001C6A40`; 79 `Xiii_func_001DB71C` |
| mag/magscene | 24 | 2 | 0 | 2 | 0 | 156 `self+0x41880`→`m_unk41880`; 188 `+0x853B8` |
| unk/EffWater1 | 0 | 0 | 1 | 18 | 8 | 4 `X_88EC_func_0013FE64__8MagSceneii`; 144 `X_free__9BedMemoryPv` |
| unk/0020ED9C | 0 | 7 | 0 | 4 | 14 | 11/20 `func_00213D00` twice; 421 `ScrCtxChain+0xD0` |
| unk/EffBreath2Prim | 0 | 0 | 0 | 20 | 4 | 7 `X_f55c_func_00237340`; 73 `Xvp_func_00237340` |
| unk/001D1BEC | 0 | 0 | 14 | 9 | 12 | 90 `Xviii_func_001DB19C`; 164 `X_func_001DB19C(...)` |
| unk/001D3B44 | 0 | 0 | 3 | 9 | 12 | 47 `Xviii_func_001DB19C`; 162 `X_func_001DB17C(...)` |
| unk/001693A4 | 0 | 0 | 13 | 15 | 4 | 3 `X_func_001D4A3C_16A424`; 43 `D_006FE6A0_16A594` |

**Unsettled.** "Declared elsewhere" ≠ compatible: `gamman.cpp:398` aliases `func_001DB71C(int,int)` while `gamtrg.h:450` declares `(ObjStat*,float*)`, so some of the 479 need a type decision, not a bare delete. Dup counts are upper bounds for the same reason. Rename/new split relies on header comments (3,114 of ~3,580 members carry `+0x`); ~360 members fall back to sequential layout. `m_unk` bases typed `char *` from a class cast (`emy_main.cpp:164`) I counted as hard, though the owning class is known.

**Confidence:** high on alias counts and per-file ranking; medium on the 47/62 offset split.
