# R30: RozuRecomp name leads, checked against the NTSC binary

Scope: the 29 leads in `build/research/R30/rozu_leads.txt`. Each was checked
against `asm/` (disassembly), callers, the neighbouring named functions in
link order (`symbols/symbol_addrs.txt`) and, for libgcc, gcc 2.95/2.96
`exception.cc` / `libgcc2.c`. Sizes below are address-to-next-function
(include nop padding, as `symbols/symbol_addrs.txt` does).

Verdicts: confirmed = code does exactly what the SDK/libgcc function does and
at least one independent anchor (caller, call graph, string, neighbour);
likely = behaviour fits but nothing pins the name or it is ambiguous;
rejected = contradicted or not an original name.

Important side findings:

- `0x0024B598` (`func_0024B598`, 0x16C) is two functions: the thread entry
  (0x24B598..0x24B668, 0xD0) and `sceCdInitEeCB` (0x24B668, 0xA0). The thread
  name string `"SceCdCallbackThread"` (D_00305070) is passed to CreateThread
  inside the second one.
- `0x00273090` (`func_00273090`) in `libgcc.s` covers three functions:
  `__sjthrow` (0x160), `__sjpopnthrow` (0x128), `__eh_rtime_match` (0x58).
  `func_00272A60` (the block holding `__throw_type_match` at 0x272A78) and
  `func_00276B50` / `func_00277090` are likewise merged blocks; each lead
  below is a real function start inside them.

## Table

| Address | Proposed name | Verdict | Evidence |
|---|---|---|---|
| 0x0024B668 | sceCdInitEeCB | confirmed | New prologue after the thread-entry loop; builds a ThreadParam (entry = func_0024B598 at +4, stack a1 at +8, size a2 at +0xC, priority a0 at +0x14, name "SceCdCallbackThread" at +0x20), `CreateThread` + `StartThread`; if the thread exists it only changes priority. Sits between the cd callback and `_sceCd_cd_read_intr` (0x24B708). |
| 0x0024BD98 | sceCdSearchFile | confirmed | 8-instruction wrapper: `jal sceCdLayerSearchFile` (named, 0x24BA98) with `a2 = 0` (layer 0), args (fp, name) pass through. Exactly the SDK relation sceCdSearchFile = sceCdLayerSearchFile(.., layer 0). |
| 0x0024F8F8 | sceMpegIsEnd | rejected (as named) | Returns `priv->field4 == 0`. `field4` is the count of frames queued in the output pipeline (incremented per `_sceMpegOutputFrame`, zeroed by `_sceMpegFlush`), i.e. "ref buffer empty". Likely this is sceMpegIsRefBuffEmpty (see 0x24F8E8, 0x24FC20). |
| 0x0024F8E8 | sceMpegIsEnd | likely (not in Rozu list) | Returns `priv->field0`; `_getpic` clears it at entry and sets it to 1 right after `_sceMpegFlush` on the sequence-end header code. That is the "end of stream seen" flag. Sits right after `sceMpegReset`, which zeroes it. |
| 0x0024F908 | sceMpegSetDecodeMode | confirmed | Stores a1/a2/a3 to priv+0xA8/0xAC/0xB0; `sceMpegGetDecodeMode` (0x24F920, sdb-named) reads the same three fields back through out-pointers; `_getpic` uses them as the per-picture-type skip counts. Size 0x18. |
| 0x0024FBA0 | sceMpegSetDefaultPtsGap | confirmed | `priv+0x8C = 1; priv+0x90 = (u64)a1`. `_dispRefImage*` read 0x8C as "gap enabled" and the 64-bit 0x90 as the gap; `sceMpegCreate` zeroes both. |
| 0x0024FBB8 | sceMpegResetDefaultPtsGap | confirmed | Same two fields cleared (`sd $zero, 0x90`, `sw $zero, 0x8C`), returns 1; pairs with the previous function. |
| 0x0024FBE0 | sceMpegDispWidth | confirmed | `return priv->field_E0`. `0xE0` is written in `_getpic`'s sequence handling from the parsed header word at +0x5C (horizontal_size), and its neighbour 0xE4 from +0x60 (vertical_size). Callers: none (unused SDK member). |
| 0x0024FBF0 | sceMpegDispHeight | confirmed | `return priv->field_E4` (vertical_size, see above). |
| 0x0024FC00 | sceMpegDispCenterOffX | likely | Returns `&priv->field_C8` (pointer to the display-extension centre offsets, stored as interleaved pairs at 0xC8..0xDC from header words 0x44..0x58). Link order Width, Height, OffX, OffY matches. |
| 0x0024FC10 | sceMpegDispCenterOffY | likely (weak) | Byte-identical to 0x24FC00 (also `&priv+0xC8`). One of the two cannot be OffY with an interleaved layout (OffY would be +0xCC); either the SDK function really returns the same base or the X/Y split is wrong. Name by order only; do not apply. |
| 0x0024FC20 | sceMpegIsRefBuffEmpty | rejected | Takes a second argument and stores it (`old = priv->fc; priv->fc = a1; return old`). A predicate would not write. The `0xFC` field is a state flag cleared in `_updateRefImage`. Name unknown. |
| 0x00253DA0 | sceMpegDemuxPss | confirmed | Tail-calls `sceMpegDemuxPssRing` (0x2539C0, sdb) with `a3 = 0` (no ring) and `t0 = -1`. Real caller `rxmpeg` (0x182D40) passes `(&D_006E9200 /*mpeg*/, rxFileGetStrPtr(...), size)` and feeds the result to its stream-consumed accounting. |
| 0x00256B38 | copyAddRefImage | likely | VU-free MMI loop, 128-byte blocks: `a2` block (halfwords) + `a1` block (halfwords), `pminh` with 0x00FF constant (D_00256CD0), `pmaxh` with 0, `ppacb` pack to bytes into `a0`. It is the "prediction + residual, clamp, store" step. Sits between `_skipMB0` and `dmaRefImage`, in the `RefImage` family (`dmaRefImage`, `_rix_*`, `_ri0_*`). |
| 0x00256C28 | copyRefImage | likely | Same loop without the add (clamp and pack of one source block). Ends at `dmaRefImage` (0x256CE8) exactly; currently a data label (`dlabel func_00256C28`) in `libmpeg.s`, needs to become a function. |
| 0x00260110 | scePrintf | confirmed | `DIntr`; `_sceSnprintf(func_0025FF80 /*tty putc*/, sp, -1, fmt=a0, va_list)`; `EIntr`. a1-a3,t0-t3 spilled to the stack as the va area. Directly follows `sceVprintf` (0x2600A0). Called as `scePrintf("string")` from `_getpic`, `sceCdCbfunc` thread, TskMsgMan, gamman, mw/sound, and others (callers in about 20 asm files). |
| 0x002663C0 | sceSifLoadModuleBuffer | confirmed | `jal _sceSifLoadModuleBuffer` (0x265DF0, sdb) with `a3 = &stack result`; args (ptr, args_len, args) pass through. No caller in the game. Exact sibling of the next entry. |
| 0x00266628 | sceSifLoadModule | confirmed | `jal _sceSifLoadModule` (0x266400, sdb) with `a3 = &stack result`, `t0 = 0`. Caller `rxfilesif` (0x246120): `(path_buf, args_len, args)`, returns module id, `< 0` triggers its "load failed" printf. |
| 0x00267180 | kTLBException | confirmed | `SetTLBHandler` (0x266C68, sdb) stores the user handler in D_002DE550 and installs `func_00267180` for exception ids 1, 2, 3 (Mod/TLBL/TLBS); this code saves all GPRs/HI/LO/SA, reads cop0 Status/Cause/EPC/BadVAddr, `eret`s into stub 0x267280 that calls `*D_002DE550`, then `syscall` (v1=-0x54). |
| 0x002672C0 | kExitTLBHandler | likely | Directly after the `syscall`'s nop slide: clears cop0 Status EXL bits, restores EPC, HI/LO/SA, all GPRs from the same save area (D_0081F5C0), sets Status, `eret`. It is the resume path of the TLB glue. Names the kernel's own function; boundary correct, name by Rozu only. |
| 0x002673C0 | kDebugException | confirmed | `SetDebugHandler` (0x266CC8, sdb) installs `D_002673C0` as the vector for ids 1..0xD and stores the user handler in the table D_002DE558; this block indexes that table with `Cause & 0x7C`. Same save sequence plus cop0 reg 23 (Debug). Size 0x120 per Rozu (not rechecked). |
| 0x001AE6A0 | CSequenceCode_update | rejected | Not an original name (descriptive, from our own table). Code is an 8-state machine over `MnuNow *` with state at +4, an object at +0x900 (base 0x12540) driven through `func_00131184`/`1311BC`/`131550`; already in `src/unk/001A6830.cpp` as `func_001AE6A0(MnuNow *, int)`. Keep. |
| 0x00272A78 | __throw_type_match | confirmed | `strcmp(a0, a1)`; returns `a2` if equal else 0 (`movn s0, zero, v0`). Identical to exception.cc `__throw_type_match(catch_type, throw_type, obj)`. Between `__pure_virtual`/terminate (0x272A60) and `new_eh_context` (0x272AB0). Size 0x38. |
| 0x00273090 | __sjthrow | confirmed | Large frame (0x750, all callee-saved regs incl. f20-f31 saved), loads `(*D_002DF93C)()` = `get_eh_context` pointer (the same global `__get_eh_context` 0x272B30 calls), walks the dynamic handler chain at `eh+4` running cleanups with `a1 = 2`, calls `terminate` (0x272A60) when no handler, then restores `sp/fp` and jumps through the saved jmpbuf. Setjmp-style (v0=1 label at D_00273140). Size 0x160. |
| 0x002731F0 | __sjpopnthrow | confirmed | Same body as `__sjthrow` minus the fp copy, ends by popping `*dhc = **dhc` (`lw v0,0(v1); sw v0,0(a2)`) and then `jal func_00273090` (__sjthrow). Exactly `__sjpopnthrow() { pop; __sjthrow(); }`. Size 0x128. |
| 0x00273318 | __eh_rtime_match | confirmed | `info = *__get_eh_info(); m = info->match_function (at +0); if (!m) return 0; return m(info, rtime /*a0*/, 0) != 0`. Line for line exception.cc. Next is `old_find_exception_handler` (0x273370). Size 0x58. |
| 0x00276B68 | __cp_exception_info | confirmed | `return (char *)*__get_eh_info() + 8`, i.e. `&CP_EH_INFO->value` (cp_eh_info = {eh_info{match_function, language, version} (8 bytes), value, type, cleanup, caught@0x14, next@0x18, handlers@0x20 (64-bit long), original_value@0x28}); the +0x28 field is read by the next function in the block at 0x276BE8. Size 0x28. |
| 0x002770F8 | uncaught_exception__Fv | confirmed | `p = *__get_eh_info(); return p != 0 && p->caught == 0` (`beqz`, `lw 0x14`, `sltiu 1`). Mangled form is gcc 2 (`__Fv`) as expected for pre-namespace libstdc++. Follows `__tf9exception`/`bad_typeid` code and `_vt$9exception`. Size 0x38. |
| 0x00236AC8 | sceVu0ClampVector | rejected | Byte-identical to the genuine `sceVu0ClampVector` at 0x25BC68 (in `sdk/libvu0`, signature-split, sdb-named). This copy and the two at 0x2374E0, 0x237508 lie inside `mw/i3d` (the middleware's own vector helpers, `lqc2`/`vmaxx`/`vminix`). The SDK name belongs only to 0x25BC68. None of the three has a caller by name. |
| 0x002374E0, 0x00237508 | sceVu0ClampVector | rejected | As above (same bytes, same reason). Do not give the SDK name to a middleware copy: it would be a duplicate symbol. |
| 0x00236CE8 | sceVu0TransposeMatrix | rejected (semantics right) | Does transpose (`pextlw/pextuw/pcpyld/pcpyud`), 3 callers in `mw/i3d` (0x2201D0, 0x2204A4, 0x220600). But the genuine `sceVu0TransposeMatrix` is 0x25B758 in `sdk/libvu0`; this is a middleware copy, as is 0x237788. Same duplicate-symbol problem. Use a local name if wanted (e.g. `i3dTransposeMatrix`), not the SDK name. |
| 0x00237788 | sceVu0TransposeMatrix | rejected | Duplicate of the above, no callers. |

Of the four "duplicate sceVu0*" addresses: none is right. The real
`sceVu0ClampVector` and `sceVu0TransposeMatrix` already exist at 0x25BC68 and
0x25B758. Rozu's database matched these byte-identical middleware copies.

Other small things noticed while tracing (not in the Rozu list):

- 0x24F858 `*(priv+0x878) = 1; return 1` (Reset zeroes it; `_getpic` and
  `sceMpegSetBuffType` check it): a "stop/abort" setter, name unknown.
- 0x24F9B0 returns `priv+0x87C`: the matching `sceMpegGetBuffType` getter for
  `sceMpegSetBuffType` (0x24F978), likely.
- 0x276B90 `return *__get_eh_info()` is `__cp_eh_info`, and 0x276BB0
  (`p->caught = 1; ++p->handlers; return p`) is `__start_cp_handler` (gcc 2.95
  exception.cc); both likely, outside the lead list.
- 0x266648..0x266668 (gap between `sceSifLoadModule` and `_sceSifLoadElfPart`)
  holds one more small function; not examined.

## Ready-to-paste block for `config/symbol_addrs_manual.txt`

Only the confirmed ones. The first block also needs boundary fixes in the
generator/splits (`func_0024B598` becomes 0xD0, `func_00273090` and the other
merged libgcc blocks split), which the entries below imply but do not do.

```
// R30 (RozuRecomp leads, each checked against the disassembly; see notes/research/R30-rozu-names.md).
// sceCdInitEeCB: creates the thread named "SceCdCallbackThread" (entry func_0024B598), ThreadParam prio/stack/size from a0/a1/a2.
sceCdInitEeCB = 0x0024B668; // type:func size:0xA0
// sceCdSearchFile: sceCdLayerSearchFile(fp, name, 0).
sceCdSearchFile = 0x0024BD98; // type:func size:0x20
// sceMpegSetDecodeMode: stores a1..a3 in priv+0xA8/0xAC/0xB0, read back by sceMpegGetDecodeMode (0x24F920).
sceMpegSetDecodeMode = 0x0024F908; // type:func size:0x18
// sceMpegSetDefaultPtsGap / ResetDefaultPtsGap: priv+0x8C flag and the 64-bit gap at +0x90 (zeroed by sceMpegCreate).
sceMpegSetDefaultPtsGap = 0x0024FBA0; // type:func size:0x18
sceMpegResetDefaultPtsGap = 0x0024FBB8; // type:func size:0x18
// sceMpegDispWidth / DispHeight: priv+0xE0 / +0xE4, set from the sequence header horizontal/vertical size.
sceMpegDispWidth = 0x0024FBE0; // type:func size:0x10
sceMpegDispHeight = 0x0024FBF0; // type:func size:0x10
// sceMpegDemuxPss: sceMpegDemuxPssRing(mp, buf, size, 0, -1); called by rxmpeg with the PSS stream buffer.
sceMpegDemuxPss = 0x00253DA0; // type:func size:0x20
// scePrintf: DIntr, _sceSnprintf(tty putc func_0025FF80, buf, -1, fmt, va), EIntr; follows sceVprintf.
scePrintf = 0x00260110; // type:func size:0x80
// sceSifLoadModuleBuffer / sceSifLoadModule: wrappers of the sdb-named _sceSifLoadModuleBuffer / _sceSifLoadModule with a stack result; sceSifLoadModule used by rxfilesif.
sceSifLoadModuleBuffer = 0x002663C0; // type:func size:0x20
sceSifLoadModule = 0x00266628; // type:func size:0x20
// kTLBException / kDebugException: kernel exception glue installed by SetTLBHandler (0x266C68) and SetDebugHandler (0x266CC8).
kTLBException = 0x00267180; // type:func size:0x140
kDebugException = 0x002673C0; // type:func size:0x120
// libgcc 2.9x exception.cc: __sjthrow / __sjpopnthrow (pop chain then __sjthrow) / __eh_rtime_match / __throw_type_match.
__sjthrow = 0x00273090; // type:func size:0x160
__sjpopnthrow = 0x002731F0; // type:func size:0x128
__eh_rtime_match = 0x00273318; // type:func size:0x58
__throw_type_match = 0x00272A78; // type:func size:0x38
// __cp_exception_info returns &CP_EH_INFO->value (eh info + 8); uncaught_exception is `p != 0 && !p->caught` (gcc 2 mangling).
__cp_exception_info = 0x00276B68; // type:func size:0x28
uncaught_exception__Fv = 0x002770F8; // type:func size:0x38
```

Not to apply: sceMpegIsEnd (0x24F8F8, wrong address, probably 0x24F8E8),
sceMpegIsRefBuffEmpty (0x24FC20), the DispCenterOff pair (identical bodies),
copyAddRefImage/copyRefImage (likely only), kExitTLBHandler (likely only), all
sceVu0* leads, CSequenceCode_update.
