# R31: SDK file split from Suikoden Tactics' linker map

Status: research only, nothing applied. Inputs: `disc/suikot_sym/MAIN.MAP` (GNU ld map, 2005-08-08 build),
`disc/suikot_sym/MAIN.ALL` (.symtab), `symbols/donor_symbols.tsv` (donor `suikot`, 569 rows),
`config/splits.tsv`, `asm/sdk/*.s`. Result: 15 of our 19 `sdk/` runs map onto about 170 named SDK objects
with exact boundaries; three current boundaries are wrong (libdev start by 0x30 bytes, libdev/libkernl by 0x8B0 bytes,
libgcc/libc by 0x18 bytes).

## Method

1. The `MAIN.MAP` `.text` output section (0x100000..0x3FEB08) lists every input object with start and size
   (964 entries, whole link, game code included). Only global symbols are listed per object, so function
   membership was taken from the `MAIN.ALL` `.symtab` (all FUNC symbols, locals included), bucketed by the
   object address ranges. SDK objects = `/usr/local/sce/ee/lib/*.a`, plus `libgcc.a`, `libc.a`, `libm.a`,
   `libstdc++.a` (in Suikoden they form two groups, `0x371120..0x3AA4A8` and `0x3E19B8..0x3E7930`).
2. Each of our functions in `asm/sdk/*.s` (name, address, size) was joined to a `MAIN.ALL` function by the donor
   row (suikot) or, when none, by a name already in `symbols/` plus exact size. Name collisions (`kCopy`, `Copy`,
   `setup`, ...) were resolved by offset delta.
3. Key observation: **inside an object the layout is identical** (same function order, sizes, 8-byte padding),
   so every object has a constant delta `ours - theirs`. One matched function gives the whole object range in our
   binary: `[theirs_start + delta, + size)`. Predicted starts coincide with a function start of ours in every case, and
   consecutive predicted ranges tile exactly (libgraph, libcdvd, libkernl, libmpeg), which makes the boundaries reliable.
4. Objects with no donor-matched function were found by a layout search: for each unplaced Suikoden object, look for
   an address where its functions' (offset, size) pairs land on our function starts/sizes, inside a hole between
   already-placed objects, with no name conflict against names we already have, and a delta equal to a neighbour's.
5. Holes = our functions not covered by any placed object: code the game links but Suikoden does not (other object
   subset or newer SDK): `sceDevVif*`, double-precision libm, `snprintf`, `strcasecmp`, `_dtoa_r`, `sceGsSetDefLoadImage`...

Not in Suikoden at all: `libdbc`, `libpad2`, `libvib` (no counterpart, left alone), and `crt0` (ours is 0x258, Suikoden's
`crt0.o` is 0x1D8, no match; left alone).

**Link order differs.** libgraph has `graph005/006/007` last (after `graph021`); libgcc has its objects in another
order (and `__main.o`/`frame-dwarf2.o`, which Suikoden links early at 0x100BD0..0x1022E8 next to `main.o`, are inside our libgcc run);
`libkernl_2` (`cache.o`) and `libgcc_2` (`_fixdfdi.o`) are separate runs after libc. Suikoden's second SDK
group (`graph004/010/021`, `libipu`, `pack.o`, `s_fabs.o`, `exit.o`, ...) sits inside the single run of the same
library in our binary, so Suikoden's adjacency must not be assumed at a boundary without a matched function on each side.

## Boundary corrections to `config/splits.tsv`

| Current | Should be | Evidence |
|---|---|---|
| `sdk/libdev` starts 0x25C3D0 | 0x25C3A0 (`devvu0.o`) | `sceDevVu0Pause` (ours 0x25C3D0) is 0x18 into `devvu0.o` in Suikoden (`sceDevVu0Reset` 0x37D3D0 -> ours 0x25C3B8); `func_0025C3A0`/`func_0025C3B8`, now at the end of sdk/libvu0, are devvu0's first two functions. devvu0 0x37D3B8..0x37D84C tiles to ours 0x25C3A0..0x25C834 |
| libdev/libkernl boundary 0x25DD70 | `klib.o` 0x25D4C0..0x25DD60 belongs to libkernl | 138 syscall stubs (`li $v1,N; syscall`), 0x10 bytes each. Suikoden's `klib.o` is exactly 0x8A0 bytes and our hole is exactly 0x8A0; same delta as `glue.o` (-0x12F840) which follows it; names (`RFU000_FullReset`, `ResetEE`, `SetGsCrt`, ...) from MAIN.ALL |
| libkernl first function 0x25DD70 | `glue.o` starts 0x25DD60 (`sceResetttyinit`, our `func_0025DD60`, 0xC bytes) | glue.o 0x38D5A0 -> 0x25DD60 |
| libgcc end / libc start 0x2781E8 | libc starts 0x2781D0 with `abort.o` | `func_002781D0` = `abort` (raise(6), then _exit(1)), 0x18 bytes = `abort.o`; Suikoden also has `abort.o` right before `atexit.o` (0x3854A8, 0x3854C0), same as ours |

After the fix `sdk/libdev` holds `devvu0`, `devvu1` and then 17 `sceDevVif0/1*` functions (0x25CD90..0x25D4C0), objects
Suikoden does not link (probably `devvif0.o`/`devvif1.o`, unconfirmed).


## sdk/libcdvd  (0x24B490..0x24D21C)

| ours | object | match | conf |
|---|---|---|---|
| 0024B490-0024C9E0 | libcdvd/cdvd000 | 20 fns by donor, layout 21/21, delta -0x12dc38 | high |
| 0024C9E0-0024CBC0 | libcdvd/cdvd005 | 1 fns by donor, layout 1/1, delta -0x12dc38 | high |
| 0024CBC0-0024CC7C | libcdvd/cdvd014 | 2 fns by donor, layout 2/2, delta -0x12e1a8 | high |
| 0024CC80-0024CD18 | libcdvd/cdvd015 | 1 fns by donor, layout 1/1, delta -0x12e1a8 | high |
| 0024CD18-0024CDD0 | libcdvd/cdvd017 | 1 fns by donor, layout 1/1, delta -0x12e1a8 | high |
| 0024CDD0-0024CF78 | libcdvd/unk_0024CDD0 | hole: no Suikoden object | low |
| 0024CF78-0024D06C | libcdvd/cdvd036 | 1 fns by donor, layout 2/2, delta -0x12e0b8 | high |
| 0024D070-0024D12C | libcdvd/cdvd039 | 1 fns by donor, layout 1/1, delta -0x12e0b8 | high |
| 0024D12C-0024D21C | libcdvd/unk_0024D12C | hole: no Suikoden object | low |

## sdk/libmc  (0x24D220..0x24EA54)

| ours | object | match | conf |
|---|---|---|---|
| 0024D220-0024EA54 | libmc/libmc | 25 fns by donor, layout 26/26, delta -0x1323d8 | high |

## sdk/libmpeg  (0x24EA58..0x258F74)

| ours | object | match | conf |
|---|---|---|---|
| 0024EA58-0024FD14 | libmpeg/mpeg | 22 fns by donor, layout 37/37, delta -0x1226c8 | high |
| 0024FD18-0024FDD8 | libmpeg/alalc | layout search 5/5, delta -0x1226c8 | medium |
| 0024FDD8-0024FE28 | libmpeg/defhandler | layout search 2/2, delta -0x1226c8 | medium |
| 0024FE28-002508E8 | libmpeg/output | 5 fns by donor, layout 5/5, delta -0x1226c8 | high |
| 002508E8-0025119C | libmpeg/csc | 4 fns by donor, layout 4/4, delta -0x1226c8 | high |
| 002511A0-00253F98 | libmpeg/pack | 6 fns by donor, layout 8/8, delta -0x190e58 | high |
| 00253F98-002541A8 | libmpeg/error | 4 fns by donor, layout 5/5, delta -0x11f8d0 | high |
| 002541B0-00257BF8 | libmpeg/mpc | 37 fns by donor, layout 38/39, delta -0x11f8d0 | medium |
| 00257BF8-00258F74 | libmpeg/ext | 15 fns by donor, layout 21/21, delta -0x11f8d0 | high |

## sdk/libgraph  (0x258F78..0x25AE0C)

| ours | object | match | conf |
|---|---|---|---|
| 00258F78-00259114 | libgraph/graph001 | 1 fns by donor, layout 2/2, delta -0x122270 | high |
| 00259118-00259180 | libgraph/graph002 | 1 fns by donor, layout 1/1, delta -0x122270 | high |
| 00259180-002595A4 | libgraph/graph003 | 2 fns by donor, layout 3/3, delta -0x122270 | high |
| 002595A8-00259664 | libgraph/graph004 | 1 fns by donor, layout 1/1, delta -0x18be10 | high |
| 00259668-00259750 | libgraph/graph008 | 1 fns by donor, layout 1/1, delta -0x122380 | high |
| 00259750-002599E8 | libgraph/graph009 | 1 fns by donor, layout 1/1, delta -0x122380 | high |
| 002599E8-00259A44 | libgraph/graph010 | 1 fns by donor, layout 1/1, delta -0x18b8e8 | high |
| 00259A48-00259ADC | libgraph/graph011 | 1 fns by donor, layout 1/1, delta -0x122320 | high |
| 00259AE0-00259DF4 | libgraph/graph012 | 1 fns by donor, layout 1/1, delta -0x122320 | high |
| 00259DF4-00259FE0 | libgraph/unk_00259DF4 | hole: no Suikoden object | low |
| 00259FE0-0025A120 | libgraph/graph016 | 1 fns by donor, layout 1/1, delta -0x122138 | high |
| 0025A120-0025A2A0 | libgraph/unk_0025A120 | hole: no Suikoden object | low |
| 0025A2A0-0025A92C | libgraph/graph018 | 1 fns by donor, layout 1/1, delta -0x121fb8 | high |
| 0025A930-0025A9D0 | libgraph/graph019 | 1 fns by donor, layout 1/1, delta -0x121fb8 | high |
| 0025A9D0-0025AA58 | libgraph/graph021 | 1 fns by donor, layout 1/1, delta -0x18a960 | high |
| 0025AA58-0025AB20 | libgraph/graph005 | 1 fns by donor, layout 1/1, delta -0x120dc0 | high |
| 0025AB20-0025AD04 | libgraph/graph006 | 1 fns by donor, layout 1/1, delta -0x121e68 | high |
| 0025AD08-0025AE0C | libgraph/graph007 | 1 fns by donor, layout 1/1, delta -0x120bd8 | high |

## sdk/libdma  (0x25AE10..0x25B654)

| ours | object | match | conf |
|---|---|---|---|
| 0025AE10-0025B654 | libdma/libdma | 17 fns by donor, layout 19/19, delta -0x121d60 | high |

## sdk/libvu0  (0x25B658..0x25C39C)

| ours | object | match | conf |
|---|---|---|---|
| 0025B658-0025C39C | libvu0/libvu0 | 30 fns by donor, layout 42/42, delta -0x122750 | high |

## sdk/libdev  (0x25C3A0..0x25DD60)

| ours | object | match | conf |
|---|---|---|---|
| 0025C3A0-0025C834 | libdev/devvu0 | 6 fns by donor, layout 13/13, delta -0x121018 | high |
| 0025C838-0025CD90 | libdev/devvu1 | 10 fns by donor, layout 15/15, delta -0x121018 | high |
| 0025CD90-0025D4C0 | libdev/unk_0025CD90 | hole: no Suikoden object | low |
| 0025D4C0-0025DD60 | libkernl/klib | layout search 138/138, delta -0x12f840 | medium |

## sdk/libkernl  (0x25DD60..0x269944)

| ours | object | match | conf |
|---|---|---|---|
| 0025DD60-0025E130 | libkernl/glue | 6 fns by donor, layout 16/16, delta -0x12f840 | high |
| 0025E130-0025E360 | libkernl/intr | layout search 9/9, delta -0x12fac0 | medium |
| 0025E360-0025E940 | libkernl/thread | 8 fns by donor, layout 8/8, delta -0x12fac0 | high |
| 0025E940-0025EE84 | libkernl/tty | 6 fns by donor, layout 7/7, delta -0x12fac0 | high |
| 0025EE88-00260210 | libkernl/kprintf2 | 11 fns by donor, layout 15/15, delta -0x12fac0 | high |
| 00260210-002609E8 | libkernl/sifcmd | 9 fns by donor, layout 16/16, delta -0x12fac0 | high |
| 002609E8-00261AA0 | libkernl/sifrpc | 22 fns by donor, layout 24/24, delta -0x12fac0 | high |
| 00261AA0-002656D8 | libkernl/filestub | 37 fns by donor, layout 44/44, delta -0x12fac0 | high |
| 002656D8-00265C24 | libkernl/iopheap | 9 fns by donor, layout 11/11, delta -0x12fac0 | high |
| 00265C28-00266984 | libkernl/eeloadfile | 12 fns by donor, layout 18/18, delta -0x12fac0 | high |
| 00266988-00266C68 | libkernl/iopreset | 4 fns by donor, layout 4/4, delta -0x12fac0 | high |
| 00266C68-00267174 | libkernl/tlbfunc | 7 fns by donor, layout 19/19, delta -0x131f80 | high |
| 00267180-002674DC | libkernl/tlbtrap | 1 fns by donor, layout 2/3, delta -0x131f80 | medium |
| 002674E0-00267548 | libkernl/diei | 1 fns by donor, layout 2/2, delta -0x12f248 | high |
| 00267548-002677EC | libkernl/initsys | 6 fns by donor, layout 10/10, delta -0x12f248 | high |
| 002677F0-0026796C | libkernl/libosd | 3 fns by donor, layout 6/6, delta -0x12f248 | high |
| 00267970-00267C0C | libkernl/exit | 6 fns by donor, layout 9/9, delta -0x12f248 | high |
| 00267C10-00267D4C | libkernl/alarm | 2 fns by donor, layout 5/5, delta -0x12f248 | high |
| 00267D50-002690BC | libkernl/timer | 27 fns by donor, layout 36/36, delta -0x12f248 | high |
| 002690C0-002694B0 | libkernl/timeralarm | 5 fns by donor, layout 6/6, delta -0x12f248 | high |
| 002694B0-00269710 | libkernl/iopnotify | 4 fns by donor, layout 5/5, delta -0x12f248 | high |
| 00269710-00269944 | libkernl/deci2 | 12 fns by donor, layout 12/12, delta -0x12f2a0 | high |

## sdk/libipu  (0x269948..0x269F88)

| ours | object | match | conf |
|---|---|---|---|
| 00269948-00269CD8 | libipu/libipu | 5 fns by donor, layout 5/5, delta -0x178070 | high |
| 00269CD8-00269F88 | libipu/ipuinit | 2 fns by donor, layout 2/2, delta -0x178070 | high |

## sdk/libscf  (0x26BC00..0x26C2F0)

| ours | object | match | conf |
|---|---|---|---|
| 0026BC00-0026C2F0 | libscf/libscf | 17 fns by donor, layout 21/21, delta -0x116c98 | high |

## sdk/libm  (0x26C2F0..0x270CF4)

| ours | object | match | conf |
|---|---|---|---|
| 0026C2F0-0026C550 | libm/unk_0026C2F0 | hole: no Suikoden object | low |
| 0026C550-0026C7DC | libm/sf_atan | 1 fns by donor, layout 1/1, delta -0x118b98 | high |
| 0026C7E0-0026C8B4 | libm/sf_cos | 1 fns by donor, layout 1/1, delta -0x116840 | high |
| 0026C8B8-0026C8E0 | libm/sf_fabs | 1 fns by donor, layout 1/1, delta -0x118ac0 | high |
| 0026C8E0-0026C970 | libm/unk_0026C8E0 | hole: no Suikoden object | low |
| 0026C970-0026CA58 | libm/sf_sin | 1 fns by donor, layout 1/1, delta -0x116870 | high |
| 0026CA58-0026CAD0 | libm/sf_tan | 1 fns by donor, layout 1/1, delta -0x116870 | high |
| 0026CAD0-0026CAE8 | libm/w_sqrt | layout search 1/1, delta -0x116870 | low |
| 0026CAE8-0026D118 | libm/unk_0026CAE8 | hole: no Suikoden object | low |
| 0026D118-0026D53C | libm/ef_acos | 1 fns by donor, layout 1/1, delta -0x1165a8 | high |
| 0026D53C-0026D8E0 | libm/unk_0026D53C | hole: no Suikoden object | low |
| 0026D8E0-0026DAC0 | libm/ef_atan2 | 1 fns by donor, layout 1/1, delta -0x116208 | high |
| 0026DAC0-0026E470 | libm/unk_0026DAC0 | hole: no Suikoden object | low |
| 0026E470-0026E820 | libm/ef_rem_pio2 | 1 fns by donor, layout 1/1, delta -0x115ab0 | high |
| 0026E820-0026E8EC | libm/ef_sqrt | 1 fns by donor, layout 1/1, delta -0x115ab0 | high |
| 0026E8EC-0026F950 | libm/unk_0026E8EC | hole: no Suikoden object | low |
| 0026F950-0026FAA0 | libm/kf_cos | 1 fns by donor, layout 1/1, delta -0x114a50 | high |
| 0026FAA0-00270304 | libm/kf_rem_pio2 | 1 fns by donor, layout 1/1, delta -0x114a50 | high |
| 00270308-0027040C | libm/kf_sin | 1 fns by donor, layout 1/1, delta -0x114a50 | high |
| 00270410-00270694 | libm/kf_tan | 1 fns by donor, layout 1/1, delta -0x114a50 | high |
| 00270698-002706CC | libm/s_fabs | 1 fns by donor, layout 1/1, delta -0x175860 | high |
| 002706CC-00270AD0 | libm/unk_002706CC | hole: no Suikoden object | low |
| 00270AD0-00270BA8 | libm/sf_floor | 1 fns by donor, layout 1/1, delta -0x112628 | high |
| 00270BA8-00270C70 | libm/sf_scalbn | 1 fns by donor, layout 1/1, delta -0x1147f8 | high |
| 00270C70-00270CB8 | libm/unk_00270C70 | hole: no Suikoden object | low |
| 00270CB8-00270CF4 | libm/sf_copysign | 1 fns by donor, layout 1/1, delta -0x1147b0 | high |

## sdk/libgcc  (0x270CF8..0x2781CC)

| ours | object | match | conf |
|---|---|---|---|
| 00270CF8-00270D6C | libgcc/_muldi3 | 1 fns by donor, layout 1/1, delta -0x128768 | high |
| 00270D70-00271404 | libgcc/_divdi3 | 1 fns by donor, layout 1/1, delta -0x128768 | high |
| 00271408-00271A98 | libgcc/_moddi3 | 1 fns by donor, layout 1/1, delta -0x128768 | high |
| 00271A98-00272014 | libgcc/_udivdi3 | 1 fns by donor, layout 1/1, delta -0x128768 | high |
| 00272018-00272580 | libgcc/_umoddi3 | 1 fns by donor, layout 1/1, delta -0x128768 | high |
| 00272580-00272668 | libgcc/_floatdisf | 1 fns by donor, layout 1/1, delta -0x128810 | high |
| 00272668-00272780 | libgcc/_fixunsdfdi | 1 fns by donor, layout 1/1, delta -0x128810 | high |
| 00272780-002728A8 | libgcc/_fixunssfdi | 1 fns by donor, layout 1/1, delta -0x128888 | high |
| 002728A8-00272A30 | libgcc/__main | 2 fns by donor, layout 3/3, delta 0x171cd8 | high |
| 00272A30-00272A44 | libgcc/_pure | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00272A48-00273D70 | libgcc/_eh | 23 fns by donor, layout 25/30, delta -0x128700 | medium |
| 00273D70-00273DAC | libgcc/_sf_to_df | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00273DB0-002740CC | libgcc/_addsub_df | 3 fns by donor, layout 3/3, delta -0x128700 | high |
| 002740D0-00274354 | libgcc/_mul_df | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00274358-00274498 | libgcc/_div_df | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00274498-002744E4 | libgcc/_compare_df | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 002744E8-002745A0 | libgcc/_si_to_df | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 002745A0-0027463C | libgcc/_df_to_si | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00274640-0027466C | libgcc/_make_df | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00274670-002746C4 | libgcc/_df_to_sf | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 002746C8-00274768 | libgcc/_df_to_usi | 1 fns by donor, layout 1/1, delta -0x128700 | high |
| 00274768-00275CF8 | libgcc/frame-dwarf2 | 16 fns by donor, layout 19/19, delta 0x173a10 | high |
| 00275CF8-00276AF4 | libgcc/tinfo | 15 fns by donor, layout 16/16, delta -0x127b50 | high |
| 00276AF8-00277170 | libgcc/exception | 9 fns by donor, layout 15/18, delta -0x126390 | medium |
| 00277170-00277218 | libgcc/_floatdidf | 1 fns by donor, layout 1/1, delta -0x123b78 | high |
| 00277218-00277274 | libgcc/_unpack_sf | 1 fns by donor, layout 1/1, delta -0x1262e8 | high |
| 00277278-002772A4 | libgcc/_make_sf | 1 fns by donor, layout 1/1, delta -0x1262e8 | high |
| 002772A8-00277380 | libgcc/_pack_df | 1 fns by donor, layout 1/1, delta -0x1262e8 | high |
| 00277380-0027743C | libgcc/_unpack_df | 1 fns by donor, layout 1/1, delta -0x1262e8 | high |
| 00277440-00277560 | libgcc/_fpcmp_parts_df | 1 fns by donor, layout 1/1, delta -0x1262e8 | high |
| 00277560-00278114 | libgcc/tinfo2 | 7 fns by donor, layout 31/31, delta -0x1270e8 | high |
| 00278118-002781CC | libgcc/_pack_sf | 1 fns by donor, layout 1/1, delta -0x1270e8 | high |

## sdk/libc  (0x2781D0..0x280B84)

| ours | object | match | conf |
|---|---|---|---|
| 002781D0-002781E8 | libc/abort | layout search 1/1, delta -0x10d2d8 | low |
| 002781E8-00278288 | libc/atexit | 1 fns by donor, layout 1/1, delta -0x10d2d8 | high |
| 00278288-002782A0 | libc/unk_00278288 | hole: no Suikoden object | low |
| 002782A0-002782C8 | libc/atoi | 1 fns by donor, layout 1/1, delta -0x10d2c0 | high |
| 002782C8-00278398 | libc/unk_002782C8 | hole: no Suikoden object | low |
| 00278398-002783A8 | libc/errno | layout search 1/1, delta -0x16dbd0 | low |
| 002783A8-00278454 | libc/exit | 1 fns by donor, layout 1/1, delta -0x16dbd0 | high |
| 00278458-0027856C | libc/fflush | 1 fns by donor, layout 1/1, delta -0x112938 | high |
| 00278570-0027880C | libc/findfp | 4 fns by donor, layout 6/6, delta -0x112938 | high |
| 00278810-002788A4 | libc/fwalk | 1 fns by donor, layout 1/1, delta -0x112938 | high |
| 002788A8-00278948 | libc/malloc | 2 fns by donor, layout 2/2, delta -0x10cf98 | high |
| 00278948-002792C8 | libc/mallocr | 2 fns by donor, layout 2/2, delta -0x10cf98 | high |
| 002792C8-0027935C | libc/memcmp | 1 fns by donor, layout 1/1, delta -0x10d078 | high |
| 0027935C-0027940C | libc/memcpy | 1 fns by donor, layout 1/1, delta -0x10d078 | high |
| 0027940C-00279510 | libc/memmove | 1 fns by donor, layout 1/1, delta -0x10d078 | high |
| 00279510-002795D0 | libc/memset | 1 fns by donor, layout 1/1, delta -0x10d078 | high |
| 002795D0-0027969C | libc/mlock | 2 fns by donor, layout 2/2, delta -0x10d078 | high |
| 002796A0-0027971C | libc/rand | 1 fns by donor, layout 2/2, delta -0x10da68 | high |
| 00279720-00279778 | libc/sbrkr | layout search 1/1, delta -0x10da68 | low |
| 00279778-00279A60 | libc/signal | 4 fns by donor, layout 8/8, delta -0x10da68 | high |
| 00279A60-00279AD8 | libc/signalr | layout search 2/2, delta -0x10da68 | medium |
| 00279AD8-00279D28 | libc/unk_00279AD8 | hole: no Suikoden object | low |
| 00279D28-00279E94 | libc/stdio | 3 fns by donor, layout 4/4, delta -0x112bc8 | high |
| 00279E94-00279F70 | libc/unk_00279E94 | hole: no Suikoden object | low |
| 00279F70-0027A100 | libc/strchr | 1 fns by donor, layout 1/1, delta -0x16c7d8 | high |
| 0027A100-0027A244 | libc/strcmp | 1 fns by donor, layout 1/1, delta -0x10d4f0 | high |
| 0027A244-0027A358 | libc/strcpy | 1 fns by donor, layout 1/1, delta -0x10d4f0 | high |
| 0027A358-0027A490 | libc/strlen | 1 fns by donor, layout 1/1, delta -0x10d4f0 | high |
| 0027A490-0027A5B8 | libc/unk_0027A490 | hole: no Suikoden object | low |
| 0027A5B8-0027A770 | libc/strncmp | 1 fns by donor, layout 1/1, delta -0x10d3c8 | high |
| 0027A770-0027A92C | libc/strncpy | 1 fns by donor, layout 1/1, delta -0x10d3c8 | high |
| 0027A92C-0027AA08 | libc/unk_0027A92C | hole: no Suikoden object | low |
| 0027AA08-0027B970 | libc/strtod | 2 fns by donor, layout 3/3, delta -0x10ee40 | high |
| 0027B970-0027BBD4 | libc/strtol | 1 fns by donor, layout 2/2, delta -0x10c388 | high |
| 0027BBD8-0027C948 | libc/vfprintf | 3 fns by donor, layout 3/4, delta -0x16ad00 | medium |
| 0027C948-0027D770 | libc/unk_0027C948 | hole: no Suikoden object | low |
| 0027D770-0027D87C | libc/wsetup | 1 fns by donor, layout 1/1, delta -0x10d510 | high |
| 0027D87C-0027ED70 | libc/unk_0027D87C | hole: no Suikoden object | low |
| 0027ED70-0027F1D4 | libc/freer | 2 fns by donor, layout 2/2, delta -0x10a0d8 | high |
| 0027F1D8-0027F5B8 | libc/fvwrite | 1 fns by donor, layout 1/1, delta -0x10a0d8 | high |
| 0027F5B8-0027F69C | libc/locale | 1 fns by donor, layout 4/4, delta -0x168090 | high |
| 0027F6A0-0027F700 | libc/lseekr | 1 fns by donor, layout 1/1, delta -0x10d590 | high |
| 0027F700-0027F854 | libc/makebuf | 1 fns by donor, layout 1/1, delta -0x10bae0 | high |
| 0027F858-0027F88C | libc/mbtowc_r | 1 fns by donor, layout 1/1, delta -0x167ed8 | high |
| 0027F88C-0027F96C | libc/memchr | 1 fns by donor, layout 1/1, delta -0x1069d4 | high |
| 0027F970-00280988 | libc/mprec | 17 fns by donor, layout 17/17, delta -0x10b9c8 | high |
| 00280988-00280A70 | libc/unk_00280988 | hole: no Suikoden object | low |
| 00280A70-00280B24 | libc/callocr | 1 fns by donor, layout 1/1, delta -0x10c050 | high |
| 00280B24-00280B84 | libc/unk_00280B24 | hole: no Suikoden object | low |

## sdk/libkernl_2  (0x280B88..0x280E04)

| ours | object | match | conf |
|---|---|---|---|
| 00280B88-00280E04 | libkernl/cache | 2 fns by donor, layout 6/6, delta -0x10cde8 | high |

## sdk/libgcc_2  (0x280E08..0x280E80)

| ours | object | match | conf |
|---|---|---|---|
| 00280E08-00280E80 | libgcc/_fixdfdi | 1 fns by donor, layout 1/1, delta -0x11a188 | high |

Notes on single entries:
- libc `vfiprintf` (our 0x27BBD8): ours is the float variant (`_vfprintf_r` 0x1670 bytes, `cvt`, `exponent` follow), so the real object is
  `vfprintf.o`, not Suikoden's `vfiprintf.o` (same start, 3 donor matches; the name `sdk/libc/vfprintf` is inferred from newlib, not from the map). Its end is not the predicted one: the
  hole after it (`cvt` .. `vsprintf_r`) is the rest of that object plus `vsprintf.o`.
- libc `findfp.o`: 4 of 6 functions donor-matched, layout 6/6.
- libmpeg `alalc.o`, `defhandler.o`, libkernl `intr.o`, libm `w_sqrt.o`, libc `abort/errno/sbrkr/signalr` come from the layout search, not a donor row;
  their delta equals the neighbours', which is the main evidence for the one-function ones (low).
- Holes list functions Suikoden never links, so no object name is known; they get `unk_<ADDR>` placeholders.
- `libpad2`, `libvib`, `libdbc` and `crt0` have no table: nothing in the map corresponds.

## Proposed `config/splits_manual.tsv` lines

Format `text<TAB>rodata<TAB>file<TAB>evidence`, rodata `-` everywhere. The map also gives `.rodata/.data/.bss` per object, but
splitting those was not attempted (each run keeps its current chunk, which belongs to its first object). Sorted by address; the two `-` rows drop
the generated starts that move. Confidence in brackets. The 0x27BBD8 row is already renamed `sdk/libc/vfprintf` (see notes above).
The libgcc/libc row 0x2781D0 (`abort`) comes from the layout search, but is also confirmed by reading the code.

```

0024B490	-	sdk/libcdvd/cdvd000	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd000.o) .text 0x3790C8..0x37A618 (21 fns): 20 of its fns match ours by suikot donor (sceCdCallback, _sceCd_cd_callback, _sceCd_cbLoop), same offset delta -0x12dc38; layout (offset,size) agrees for 21/21 fns
0024C9E0	-	sdk/libcdvd/cdvd005	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd005.o) .text 0x37A618..0x37A7F8 (1 fns): 1 of its fns match ours by suikot donor (sceCdRead), same offset delta -0x12dc38; layout (offset,size) agrees for 1/1 fns
0024CBC0	-	sdk/libcdvd/cdvd014	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd014.o) .text 0x37AD68..0x37AE24 (2 fns): 2 of its fns match ours by suikot donor (sceCdGetDiskType2, sceCdGetDiskType), same offset delta -0x12e1a8; layout (offset,size) agrees for 2/2 fns
0024CC80	-	sdk/libcdvd/cdvd015	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd015.o) .text 0x37AE28..0x37AEC0 (1 fns): 1 of its fns match ours by suikot donor (sceCdGetError), same offset delta -0x12e1a8; layout (offset,size) agrees for 1/1 fns
0024CD18	-	sdk/libcdvd/cdvd017	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd017.o) .text 0x37AEC0..0x37AF78 (1 fns): 1 of its fns match ours by suikot donor (sceCdStatus), same offset delta -0x12e1a8; layout (offset,size) agrees for 1/1 fns
0024CDD0	-	sdk/libcdvd/unk_0024CDD0	[low] hole between identified objects, no Suikoden object has these functions: _sceCdSetTimeout, sceCdReadDvdDualInfo
0024CF78	-	sdk/libcdvd/cdvd036	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd036.o) .text 0x37B030..0x37B124 (2 fns): 1 of its fns match ours by suikot donor (sceCdMmode), same offset delta -0x12e0b8; layout (offset,size) agrees for 2/2 fns
0024D070	-	sdk/libcdvd/cdvd039	[high] Suikoden Tactics MAIN.MAP libcdvd.a(cdvd039.o) .text 0x37B128..0x37B1E4 (1 fns): 1 of its fns match ours by suikot donor (sceCdReadClock), same offset delta -0x12e0b8; layout (offset,size) agrees for 1/1 fns
0024D12C	-	sdk/libcdvd/unk_0024D12C	[low] hole between identified objects, no Suikoden object has these functions: sceCdTrayReq
0024D220	-	sdk/libmc/libmc	[high] Suikoden Tactics MAIN.MAP libmc.a(libmc.o) .text 0x37F5F8..0x380E2C (26 fns): 25 of its fns match ours by suikot donor (sceMcInit, sceMcEnd, sceMcChangeThreadPriority), same offset delta -0x1323d8; layout (offset,size) agrees for 26/26 fns
0024EA58	-	sdk/libmpeg/mpeg	[high] Suikoden Tactics MAIN.MAP libmpeg.a(mpeg.o) .text 0x371120..0x3723DC (37 fns): 22 of its fns match ours by suikot donor (_clearOnce, sceMpegCreate, _sendDataToIPU), same offset delta -0x1226c8; layout (offset,size) agrees for 37/37 fns
0024FD18	-	sdk/libmpeg/alalc	[medium] no donor row; layout search: Suikoden libmpeg.a(alalc.o) fn offsets+sizes match ours at this address for 5/5 fns (delta -0x1226c8, same as neighbouring objects), sits in an exact-size hole
0024FDD8	-	sdk/libmpeg/defhandler	[medium] no donor row; layout search: Suikoden libmpeg.a(defhandler.o) fn offsets+sizes match ours at this address for 2/2 fns (delta -0x1226c8, same as neighbouring objects), sits in an exact-size hole
0024FE28	-	sdk/libmpeg/output	[high] Suikoden Tactics MAIN.MAP libmpeg.a(output.o) .text 0x3724F0..0x372FB0 (5 fns): 5 of its fns match ours by suikot donor (_cpr8, _dispRefImage, _dispRefImageField), same offset delta -0x1226c8; layout (offset,size) agrees for 5/5 fns
002508E8	-	sdk/libmpeg/csc	[high] Suikoden Tactics MAIN.MAP libmpeg.a(csc.o) .text 0x372FB0..0x373864 (4 fns): 4 of its fns match ours by suikot donor (_doCSC2, _sceMpegCscStoreRefImage, _ch3dmaCSC), same offset delta -0x1226c8; layout (offset,size) agrees for 4/4 fns
002511A0	-	sdk/libmpeg/pack	[high] Suikoden Tactics MAIN.MAP libmpeg.a(pack.o) .text 0x3E1FF8..0x3E4DF0 (8 fns): 6 of its fns match ours by suikot donor (_system_header, _pack_header, _PES_packet), same offset delta -0x190e58; layout (offset,size) agrees for 8/8 fns
00253F98	-	sdk/libmpeg/error	[high] Suikoden Tactics MAIN.MAP libmpeg.a(error.o) .text 0x373868..0x373A78 (5 fns): 4 of its fns match ours by suikot donor (_sceMpegStopIpuDma, _sceMpegErrorBdec, _sceMpegError), same offset delta -0x11f8d0; layout (offset,size) agrees for 5/5 fns
002541B0	-	sdk/libmpeg/mpc	[medium] Suikoden Tactics MAIN.MAP libmpeg.a(mpc.o) .text 0x373A80..0x3774C8 (39 fns): 37 of its fns match ours by suikot donor (_dualPrimeVector, _getAllRefs, _motionComp0), same offset delta -0x11f8d0; layout (offset,size) agrees for 38/39 fns
00257BF8	-	sdk/libmpeg/ext	[high] Suikoden Tactics MAIN.MAP libmpeg.a(ext.o) .text 0x3774C8..0x378844 (21 fns): 15 of its fns match ours by suikot donor (_sceMpegSliceA0, _initSeq, _sequenceHeader), same offset delta -0x11f8d0; layout (offset,size) agrees for 21/21 fns
00258F78	-	sdk/libgraph/graph001	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph001.o) .text 0x37B1E8..0x37B384 (2 fns): 1 of its fns match ours by suikot donor (sceGsResetGraph), same offset delta -0x122270; layout (offset,size) agrees for 2/2 fns
00259118	-	sdk/libgraph/graph002	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph002.o) .text 0x37B388..0x37B3F0 (1 fns): 1 of its fns match ours by suikot donor (sceGsResetPath), same offset delta -0x122270; layout (offset,size) agrees for 1/1 fns
00259180	-	sdk/libgraph/graph003	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph003.o) .text 0x37B3F0..0x37B814 (3 fns): 2 of its fns match ours by suikot donor (checkModelVersion, sceGsSetDefDispEnv), same offset delta -0x122270; layout (offset,size) agrees for 3/3 fns
002595A8	-	sdk/libgraph/graph004	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph004.o) .text 0x3E53B8..0x3E5474 (1 fns): 1 of its fns match ours by suikot donor (sceGsPutDispEnv), same offset delta -0x18be10; layout (offset,size) agrees for 1/1 fns
00259668	-	sdk/libgraph/graph008	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph008.o) .text 0x37B9E8..0x37BAD0 (1 fns): 1 of its fns match ours by suikot donor (sceGsPutDrawEnv), same offset delta -0x122380; layout (offset,size) agrees for 1/1 fns
00259750	-	sdk/libgraph/graph009	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph009.o) .text 0x37BAD0..0x37BD68 (1 fns): 1 of its fns match ours by suikot donor (sceGsSetDefDBuff), same offset delta -0x122380; layout (offset,size) agrees for 1/1 fns
002599E8	-	sdk/libgraph/graph010	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph010.o) .text 0x3E52D0..0x3E532C (1 fns): 1 of its fns match ours by suikot donor (sceGsSwapDBuff), same offset delta -0x18b8e8; layout (offset,size) agrees for 1/1 fns
00259A48	-	sdk/libgraph/graph011	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph011.o) .text 0x37BD68..0x37BDFC (1 fns): 1 of its fns match ours by suikot donor (sceGsSyncV), same offset delta -0x122320; layout (offset,size) agrees for 1/1 fns
00259AE0	-	sdk/libgraph/graph012	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph012.o) .text 0x37BE00..0x37C114 (1 fns): 1 of its fns match ours by suikot donor (sceGsSyncPath), same offset delta -0x122320; layout (offset,size) agrees for 1/1 fns
00259DF4	-	sdk/libgraph/unk_00259DF4	[low] hole between identified objects, no Suikoden object has these functions: sceGsSetDefLoadImage
00259FE0	-	sdk/libgraph/graph016	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph016.o) .text 0x37C118..0x37C258 (1 fns): 1 of its fns match ours by suikot donor (sceGsSetDefStoreImage), same offset delta -0x122138; layout (offset,size) agrees for 1/1 fns
0025A120	-	sdk/libgraph/unk_0025A120	[low] hole between identified objects, no Suikoden object has these functions: sceGsExecLoadImage
0025A2A0	-	sdk/libgraph/graph018	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph018.o) .text 0x37C258..0x37C8E4 (1 fns): 1 of its fns match ours by suikot donor (sceGsExecStoreImage), same offset delta -0x121fb8; layout (offset,size) agrees for 1/1 fns
0025A930	-	sdk/libgraph/graph019	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph019.o) .text 0x37C8E8..0x37C988 (1 fns): 1 of its fns match ours by suikot donor (sceGsSyncVCallback), same offset delta -0x121fb8; layout (offset,size) agrees for 1/1 fns
0025A9D0	-	sdk/libgraph/graph021	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph021.o) .text 0x3E5330..0x3E53B8 (1 fns): 1 of its fns match ours by suikot donor (sceGsSetHalfOffset), same offset delta -0x18a960; layout (offset,size) agrees for 1/1 fns
0025AA58	-	sdk/libgraph/graph005	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph005.o) .text 0x37B818..0x37B8E0 (1 fns): 1 of its fns match ours by suikot donor (sceGszbufaddr), same offset delta -0x120dc0; layout (offset,size) agrees for 1/1 fns
0025AB20	-	sdk/libgraph/graph006	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph006.o) .text 0x37C988..0x37CB6C (1 fns): 1 of its fns match ours by suikot donor (sceGsSetDefDrawEnv), same offset delta -0x121e68; layout (offset,size) agrees for 1/1 fns
0025AD08	-	sdk/libgraph/graph007	[high] Suikoden Tactics MAIN.MAP libgraph.a(graph007.o) .text 0x37B8E0..0x37B9E4 (1 fns): 1 of its fns match ours by suikot donor (sceGsSetDefClear), same offset delta -0x120bd8; layout (offset,size) agrees for 1/1 fns
0025AE10	-	sdk/libdma/libdma	[high] Suikoden Tactics MAIN.MAP libdma.a(libdma.o) .text 0x37CB70..0x37D3B4 (19 fns): 17 of its fns match ours by suikot donor (WaitDma, WatchDma, CheckAddress), same offset delta -0x121d60; layout (offset,size) agrees for 19/19 fns
0025B658	-	sdk/libvu0/libvu0	[high] Suikoden Tactics MAIN.MAP libvu0.a(libvu0.o) .text 0x37DDA8..0x37EAEC (42 fns): 30 of its fns match ours by suikot donor (sceVu0ApplyMatrix, sceVu0MulMatrix, sceVu0InnerProduct), same offset delta -0x122750; layout (offset,size) agrees for 42/42 fns
0025C3A0	-	sdk/libdev/devvu0	[high] Suikoden Tactics MAIN.MAP libdev.a(devvu0.o) .text 0x37D3B8..0x37D84C (13 fns): 6 of its fns match ours by suikot donor (sceDevVu0Pause, sceDevVu0PutDBit, sceDevVu0PutTBit), same offset delta -0x121018; layout (offset,size) agrees for 13/13 fns
0025C3D0	-	-	drops the generated sdk/libdev start (devvu0.o actually starts 0x30 earlier, at 0x25C3A0)
0025C838	-	sdk/libdev/devvu1	[high] Suikoden Tactics MAIN.MAP libdev.a(devvu1.o) .text 0x37D850..0x37DDA8 (15 fns): 10 of its fns match ours by suikot donor (sceVuCheckBusy, sceVu0MemWriteQ, sceVu0MemReadQ), same offset delta -0x121018; layout (offset,size) agrees for 15/15 fns
0025CD90	-	sdk/libdev/unk_0025CD90	[low] hole between identified objects, no Suikoden object has these functions: sceDevVif0Reset, sceDevVif0Pause, sceDevVif0Continue, sceDevVif0PutErr, func_0025CE80, sceDevVif0Sync, sceDevVif0GetCnd, sceDevVif0PutFifo ...
0025D4C0	-	sdk/libkernl/klib	[medium] no donor row; layout search: Suikoden libkernl.a(klib.o) fn offsets+sizes match ours at this address for 138/138 fns (delta -0x12f840, same as neighbouring objects), sits in an exact-size hole
0025DD60	-	sdk/libkernl/glue	[high] Suikoden Tactics MAIN.MAP libkernl.a(glue.o) .text 0x38D5A0..0x38D970 (16 fns): 6 of its fns match ours by suikot donor (VSync, VSync2, write), same offset delta -0x12f840; layout (offset,size) agrees for 16/16 fns
0025DD70	-	-	drops the generated sdk/libkernl start (libkernl starts at klib.o 0x25D4C0)
0025E130	-	sdk/libkernl/intr	[medium] no donor row; layout search: Suikoden libkernl.a(intr.o) fn offsets+sizes match ours at this address for 9/9 fns (delta -0x12fac0, same as neighbouring objects), sits in an exact-size hole
0025E360	-	sdk/libkernl/thread	[high] Suikoden Tactics MAIN.MAP libkernl.a(thread.o) .text 0x38DE20..0x38E400 (8 fns): 8 of its fns match ours by suikot donor (topThread, InitThread, iWakeupThread), same offset delta -0x12fac0; layout (offset,size) agrees for 8/8 fns
0025E940	-	sdk/libkernl/tty	[high] Suikoden Tactics MAIN.MAP libkernl.a(tty.o) .text 0x38E400..0x38E944 (7 fns): 6 of its fns match ours by suikot donor (QueuePeekWriteDone, QueuePeekReadDone, sceTtyHandler), same offset delta -0x12fac0; layout (offset,size) agrees for 7/7 fns
0025EE88	-	sdk/libkernl/kprintf2	[high] Suikoden Tactics MAIN.MAP libkernl.a(kprintf2.o) .text 0x38E948..0x38FCD0 (15 fns): 11 of its fns match ours by suikot donor (kputchar, deci2Putchar, serialPutchar), same offset delta -0x12fac0; layout (offset,size) agrees for 15/15 fns
00260210	-	sdk/libkernl/sifcmd	[high] Suikoden Tactics MAIN.MAP libkernl.a(sifcmd.o) .text 0x38FCD0..0x3904A8 (16 fns): 9 of its fns match ours by suikot donor (sceSifInitCmd, sceSifExitCmd, sceSifAddCmdHandler), same offset delta -0x12fac0; layout (offset,size) agrees for 16/16 fns
002609E8	-	sdk/libkernl/sifrpc	[high] Suikoden Tactics MAIN.MAP libkernl.a(sifrpc.o) .text 0x3904A8..0x391560 (24 fns): 22 of its fns match ours by suikot donor (sceSifInitRpc, _sceRpcGetPacket, _sceRpcGetFPacket), same offset delta -0x12fac0; layout (offset,size) agrees for 24/24 fns
00261AA0	-	sdk/libkernl/filestub	[high] Suikoden Tactics MAIN.MAP libkernl.a(filestub.o) .text 0x391560..0x395198 (44 fns): 37 of its fns match ours by suikot donor (_sceFsIobSemaMK, use_iob_cnt, new_iob), same offset delta -0x12fac0; layout (offset,size) agrees for 44/44 fns
002656D8	-	sdk/libkernl/iopheap	[high] Suikoden Tactics MAIN.MAP libkernl.a(iopheap.o) .text 0x395198..0x3956E4 (11 fns): 9 of its fns match ours by suikot donor (sceSifInitIopHeap, sceSifAllocIopHeap, sceSifAllocSysMemory), same offset delta -0x12fac0; layout (offset,size) agrees for 11/11 fns
00265C28	-	sdk/libkernl/eeloadfile	[high] Suikoden Tactics MAIN.MAP libkernl.a(eeloadfile.o) .text 0x3956E8..0x396444 (18 fns): 12 of its fns match ours by suikot donor (_lf_bind, sceSifLoadFileReset, _sceSifLoadModuleBuffer), same offset delta -0x12fac0; layout (offset,size) agrees for 18/18 fns
00266988	-	sdk/libkernl/iopreset	[high] Suikoden Tactics MAIN.MAP libkernl.a(iopreset.o) .text 0x396448..0x396728 (4 fns): 4 of its fns match ours by suikot donor (sceSifResetIop, sceSifIsAliveIop, sceSifSyncIop), same offset delta -0x12fac0; layout (offset,size) agrees for 4/4 fns
00266C68	-	sdk/libkernl/tlbfunc	[high] Suikoden Tactics MAIN.MAP libkernl.a(tlbfunc.o) .text 0x398BE8..0x3990F4 (19 fns): 7 of its fns match ours by suikot donor (SetTLBHandler, SetDebugHandler, kCopy), same offset delta -0x131f80; layout (offset,size) agrees for 19/19 fns
00267180	-	sdk/libkernl/tlbtrap	[medium] Suikoden Tactics MAIN.MAP libkernl.a(tlbtrap.o) .text 0x399100..0x39945C (3 fns): 1 of its fns match ours by suikot donor (_kExitTLBHandler), same offset delta -0x131f80; layout (offset,size) agrees for 2/3 fns
002674E0	-	sdk/libkernl/diei	[high] Suikoden Tactics MAIN.MAP libkernl.a(diei.o) .text 0x396728..0x396790 (2 fns): 1 of its fns match ours by suikot donor (DIntr), same offset delta -0x12f248; layout (offset,size) agrees for 2/2 fns
00267548	-	sdk/libkernl/initsys	[high] Suikoden Tactics MAIN.MAP libkernl.a(initsys.o) .text 0x396790..0x396A34 (10 fns): 6 of its fns match ours by suikot donor (supplement_crt0, kCopy, kFindAddress), same offset delta -0x12f248; layout (offset,size) agrees for 10/10 fns
002677F0	-	sdk/libkernl/libosd	[high] Suikoden Tactics MAIN.MAP libkernl.a(libosd.o) .text 0x396A38..0x396BB4 (6 fns): 3 of its fns match ours by suikot donor (kCopy, PatchIsNeeded, InitExecPS2), same offset delta -0x12f248; layout (offset,size) agrees for 6/6 fns
00267970	-	sdk/libkernl/exit	[high] Suikoden Tactics MAIN.MAP libkernl.a(exit.o) .text 0x396BB8..0x396E54 (9 fns): 6 of its fns match ours by suikot donor (kCopy, SetArg, ExecPS2), same offset delta -0x12f248; layout (offset,size) agrees for 9/9 fns
00267C10	-	sdk/libkernl/alarm	[high] Suikoden Tactics MAIN.MAP libkernl.a(alarm.o) .text 0x396E58..0x396F94 (5 fns): 2 of its fns match ours by suikot donor (kCopy, InitAlarm), same offset delta -0x12f248; layout (offset,size) agrees for 5/5 fns
00267D50	-	sdk/libkernl/timer	[high] Suikoden Tactics MAIN.MAP libkernl.a(timer.o) .text 0x396F98..0x398304 (36 fns): 27 of its fns match ours by suikot donor (SetT2, InitTimer, EndTimer), same offset delta -0x12f248; layout (offset,size) agrees for 36/36 fns
002690C0	-	sdk/libkernl/timeralarm	[high] Suikoden Tactics MAIN.MAP libkernl.a(timeralarm.o) .text 0x398308..0x3986F8 (6 fns): 5 of its fns match ours by suikot donor (AlarmHandler, SetTimerAlarm, iSetTimerAlarm), same offset delta -0x12f248; layout (offset,size) agrees for 6/6 fns
002694B0	-	sdk/libkernl/iopnotify	[high] Suikoden Tactics MAIN.MAP libkernl.a(iopnotify.o) .text 0x3986F8..0x398958 (5 fns): 4 of its fns match ours by suikot donor (sceSifSetRebootNotifyBuffer, sceSifAddRebootNotifyHandler, sceSifRemoveRebootNotifyHandler), same offset delta -0x12f248; layout (offset,size) agrees for 5/5 fns
00269710	-	sdk/libkernl/deci2	[high] Suikoden Tactics MAIN.MAP libkernl.a(deci2.o) .text 0x3989B0..0x398BE4 (12 fns): 12 of its fns match ours by suikot donor (sceDeci2Open, sceDeci2Close, sceDeci2ReqSend), same offset delta -0x12f2a0; layout (offset,size) agrees for 12/12 fns
00269948	-	sdk/libipu/libipu	[high] Suikoden Tactics MAIN.MAP libipu.a(libipu.o) .text 0x3E19B8..0x3E1D48 (5 fns): 5 of its fns match ours by suikot donor (setD3_CHCR, setD4_CHCR, sceIpuStopDMA), same offset delta -0x178070; layout (offset,size) agrees for 5/5 fns
00269CD8	-	sdk/libipu/ipuinit	[high] Suikoden Tactics MAIN.MAP libipu.a(ipuinit.o) .text 0x3E1D48..0x3E1FF8 (2 fns): 2 of its fns match ours by suikot donor (setD4_CHCR, sceIpuInit), same offset delta -0x178070; layout (offset,size) agrees for 2/2 fns
0026BC00	-	sdk/libscf/libscf	[high] Suikoden Tactics MAIN.MAP libscf.a(libscf.o) .text 0x382898..0x382F88 (21 fns): 17 of its fns match ours by suikot donor (GetRomName, IsT10K, sceScfGetLanguage), same offset delta -0x116c98; layout (offset,size) agrees for 21/21 fns
0026C2F0	-	sdk/libm/unk_0026C2F0	[low] hole between identified objects, no Suikoden object has these functions: cos, sin
0026C550	-	sdk/libm/sf_atan	[high] Suikoden Tactics MAIN.MAP libm.a(sf_atan.o) .text 0x3850E8..0x385374 (1 fns): 1 of its fns match ours by suikot donor (atanf), same offset delta -0x118b98; layout (offset,size) agrees for 1/1 fns
0026C7E0	-	sdk/libm/sf_cos	[high] Suikoden Tactics MAIN.MAP libm.a(sf_cos.o) .text 0x383020..0x3830F4 (1 fns): 1 of its fns match ours by suikot donor (cosf), same offset delta -0x116840; layout (offset,size) agrees for 1/1 fns
0026C8B8	-	sdk/libm/sf_fabs	[high] Suikoden Tactics MAIN.MAP libm.a(sf_fabs.o) .text 0x385378..0x3853A0 (1 fns): 1 of its fns match ours by suikot donor (fabsf), same offset delta -0x118ac0; layout (offset,size) agrees for 1/1 fns
0026C8E0	-	sdk/libm/unk_0026C8E0	[low] hole between identified objects, no Suikoden object has these functions: modff
0026C970	-	sdk/libm/sf_sin	[high] Suikoden Tactics MAIN.MAP libm.a(sf_sin.o) .text 0x3831E0..0x3832C8 (1 fns): 1 of its fns match ours by suikot donor (sinf), same offset delta -0x116870; layout (offset,size) agrees for 1/1 fns
0026CA58	-	sdk/libm/sf_tan	[high] Suikoden Tactics MAIN.MAP libm.a(sf_tan.o) .text 0x3832C8..0x383340 (1 fns): 1 of its fns match ours by suikot donor (tanf), same offset delta -0x116870; layout (offset,size) agrees for 1/1 fns
0026CAD0	-	sdk/libm/w_sqrt	[low] no donor row; layout search: Suikoden libm.a(w_sqrt.o) fn offsets+sizes match ours at this address for 1/1 fns (delta -0x116870, same as neighbouring objects), sits in an exact-size hole
0026CAE8	-	sdk/libm/unk_0026CAE8	[low] hole between identified objects, no Suikoden object has these functions: asinf, func_0026CB00, func_0026CB18, func_0026CB30, sqrtf, __ieee754_rem_pio2
0026D118	-	sdk/libm/ef_acos	[high] Suikoden Tactics MAIN.MAP libm.a(ef_acos.o) .text 0x3836C0..0x383AE4 (1 fns): 1 of its fns match ours by suikot donor (__ieee754_acosf), same offset delta -0x1165a8; layout (offset,size) agrees for 1/1 fns
0026D53C	-	sdk/libm/unk_0026D53C	[low] hole between identified objects, no Suikoden object has these functions: __ieee754_asinf
0026D8E0	-	sdk/libm/ef_atan2	[high] Suikoden Tactics MAIN.MAP libm.a(ef_atan2.o) .text 0x383AE8..0x383CC8 (1 fns): 1 of its fns match ours by suikot donor (__ieee754_atan2f), same offset delta -0x116208; layout (offset,size) agrees for 1/1 fns
0026DAC0	-	sdk/libm/unk_0026DAC0	[low] hole between identified objects, no Suikoden object has these functions: __ieee754_fmodf, __ieee754_powf
0026E470	-	sdk/libm/ef_rem_pio2	[high] Suikoden Tactics MAIN.MAP libm.a(ef_rem_pio2.o) .text 0x383F20..0x3842D0 (1 fns): 1 of its fns match ours by suikot donor (__ieee754_rem_pio2f), same offset delta -0x115ab0; layout (offset,size) agrees for 1/1 fns
0026E820	-	sdk/libm/ef_sqrt	[high] Suikoden Tactics MAIN.MAP libm.a(ef_sqrt.o) .text 0x3842D0..0x38439C (1 fns): 1 of its fns match ours by suikot donor (__ieee754_sqrtf), same offset delta -0x115ab0; layout (offset,size) agrees for 1/1 fns
0026E8EC	-	sdk/libm/unk_0026E8EC	[low] hole between identified objects, no Suikoden object has these functions: __kernel_cos, __kernel_rem_pio2, __kernel_sin
0026F950	-	sdk/libm/kf_cos	[high] Suikoden Tactics MAIN.MAP libm.a(kf_cos.o) .text 0x3843A0..0x3844F0 (1 fns): 1 of its fns match ours by suikot donor (__kernel_cosf), same offset delta -0x114a50; layout (offset,size) agrees for 1/1 fns
0026FAA0	-	sdk/libm/kf_rem_pio2	[high] Suikoden Tactics MAIN.MAP libm.a(kf_rem_pio2.o) .text 0x3844F0..0x384D54 (1 fns): 1 of its fns match ours by suikot donor (__kernel_rem_pio2f), same offset delta -0x114a50; layout (offset,size) agrees for 1/1 fns
00270308	-	sdk/libm/kf_sin	[high] Suikoden Tactics MAIN.MAP libm.a(kf_sin.o) .text 0x384D58..0x384E5C (1 fns): 1 of its fns match ours by suikot donor (__kernel_sinf), same offset delta -0x114a50; layout (offset,size) agrees for 1/1 fns
00270410	-	sdk/libm/kf_tan	[high] Suikoden Tactics MAIN.MAP libm.a(kf_tan.o) .text 0x384E60..0x3850E4 (1 fns): 1 of its fns match ours by suikot donor (__kernel_tanf), same offset delta -0x114a50; layout (offset,size) agrees for 1/1 fns
00270698	-	sdk/libm/s_fabs	[high] Suikoden Tactics MAIN.MAP libm.a(s_fabs.o) .text 0x3E5EF8..0x3E5F2C (1 fns): 1 of its fns match ours by suikot donor (fabs), same offset delta -0x175860; layout (offset,size) agrees for 1/1 fns
002706CC	-	sdk/libm/unk_002706CC	[low] hole between identified objects, no Suikoden object has these functions: floor, scalbn
00270AD0	-	sdk/libm/sf_floor	[high] Suikoden Tactics MAIN.MAP libm.a(sf_floor.o) .text 0x3830F8..0x3831D0 (1 fns): 1 of its fns match ours by suikot donor (floorf), same offset delta -0x112628; layout (offset,size) agrees for 1/1 fns
00270BA8	-	sdk/libm/sf_scalbn	[high] Suikoden Tactics MAIN.MAP libm.a(sf_scalbn.o) .text 0x3853A0..0x385468 (1 fns): 1 of its fns match ours by suikot donor (scalbnf), same offset delta -0x1147f8; layout (offset,size) agrees for 1/1 fns
00270C70	-	sdk/libm/unk_00270C70	[low] hole between identified objects, no Suikoden object has these functions: copysign
00270CB8	-	sdk/libm/sf_copysign	[high] Suikoden Tactics MAIN.MAP libm.a(sf_copysign.o) .text 0x385468..0x3854A4 (1 fns): 1 of its fns match ours by suikot donor (copysignf), same offset delta -0x1147b0; layout (offset,size) agrees for 1/1 fns
00270CF8	-	sdk/libgcc/_muldi3	[high] Suikoden Tactics MAIN.MAP libgcc.a(_muldi3.o) .text 0x399460..0x3994D4 (1 fns): 1 of its fns match ours by suikot donor (__muldi3), same offset delta -0x128768; layout (offset,size) agrees for 1/1 fns
00270D70	-	sdk/libgcc/_divdi3	[high] Suikoden Tactics MAIN.MAP libgcc.a(_divdi3.o) .text 0x3994D8..0x399B6C (1 fns): 1 of its fns match ours by suikot donor (__divdi3), same offset delta -0x128768; layout (offset,size) agrees for 1/1 fns
00271408	-	sdk/libgcc/_moddi3	[high] Suikoden Tactics MAIN.MAP libgcc.a(_moddi3.o) .text 0x399B70..0x39A200 (1 fns): 1 of its fns match ours by suikot donor (__moddi3), same offset delta -0x128768; layout (offset,size) agrees for 1/1 fns
00271A98	-	sdk/libgcc/_udivdi3	[high] Suikoden Tactics MAIN.MAP libgcc.a(_udivdi3.o) .text 0x39A200..0x39A77C (1 fns): 1 of its fns match ours by suikot donor (__udivdi3), same offset delta -0x128768; layout (offset,size) agrees for 1/1 fns
00272018	-	sdk/libgcc/_umoddi3	[high] Suikoden Tactics MAIN.MAP libgcc.a(_umoddi3.o) .text 0x39A780..0x39ACE8 (1 fns): 1 of its fns match ours by suikot donor (__umoddi3), same offset delta -0x128768; layout (offset,size) agrees for 1/1 fns
00272580	-	sdk/libgcc/_floatdisf	[high] Suikoden Tactics MAIN.MAP libgcc.a(_floatdisf.o) .text 0x39AD90..0x39AE78 (1 fns): 1 of its fns match ours by suikot donor (__floatdisf), same offset delta -0x128810; layout (offset,size) agrees for 1/1 fns
00272668	-	sdk/libgcc/_fixunsdfdi	[high] Suikoden Tactics MAIN.MAP libgcc.a(_fixunsdfdi.o) .text 0x39AE78..0x39AF90 (1 fns): 1 of its fns match ours by suikot donor (__fixunsdfdi), same offset delta -0x128810; layout (offset,size) agrees for 1/1 fns
00272780	-	sdk/libgcc/_fixunssfdi	[high] Suikoden Tactics MAIN.MAP libgcc.a(_fixunssfdi.o) .text 0x39B008..0x39B130 (1 fns): 1 of its fns match ours by suikot donor (__fixunssfdi), same offset delta -0x128888; layout (offset,size) agrees for 1/1 fns
002728A8	-	sdk/libgcc/__main	[high] Suikoden Tactics MAIN.MAP libgcc.a(__main.o) .text 0x100BD0..0x100D58 (3 fns): 2 of its fns match ours by suikot donor (__do_global_dtors, __main), same offset delta 0x171cd8; layout (offset,size) agrees for 3/3 fns
00272A30	-	sdk/libgcc/_pure	[high] Suikoden Tactics MAIN.MAP libgcc.a(_pure.o) .text 0x39B130..0x39B144 (1 fns): 1 of its fns match ours by suikot donor (__pure_virtual), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00272A48	-	sdk/libgcc/_eh	[medium] Suikoden Tactics MAIN.MAP libgcc.a(_eh.o) .text 0x39B148..0x39C470 (30 fns): 23 of its fns match ours by suikot donor (__throw_type_match, new_eh_context, eh_context_free), same offset delta -0x128700; layout (offset,size) agrees for 25/30 fns
00273D70	-	sdk/libgcc/_sf_to_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_sf_to_df.o) .text 0x39C470..0x39C4AC (1 fns): 1 of its fns match ours by suikot donor (fptodp), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00273DB0	-	sdk/libgcc/_addsub_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_addsub_df.o) .text 0x39C4B0..0x39C7CC (3 fns): 3 of its fns match ours by suikot donor (_fpadd_parts, dpadd, dpsub), same offset delta -0x128700; layout (offset,size) agrees for 3/3 fns
002740D0	-	sdk/libgcc/_mul_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_mul_df.o) .text 0x39C7D0..0x39CA54 (1 fns): 1 of its fns match ours by suikot donor (dpmul), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00274358	-	sdk/libgcc/_div_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_div_df.o) .text 0x39CA58..0x39CB98 (1 fns): 1 of its fns match ours by suikot donor (dpdiv), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00274498	-	sdk/libgcc/_compare_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_compare_df.o) .text 0x39CB98..0x39CBE4 (1 fns): 1 of its fns match ours by suikot donor (dpcmp), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
002744E8	-	sdk/libgcc/_si_to_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_si_to_df.o) .text 0x39CBE8..0x39CCA0 (1 fns): 1 of its fns match ours by suikot donor (litodp), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
002745A0	-	sdk/libgcc/_df_to_si	[high] Suikoden Tactics MAIN.MAP libgcc.a(_df_to_si.o) .text 0x39CCA0..0x39CD3C (1 fns): 1 of its fns match ours by suikot donor (dptoli), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00274640	-	sdk/libgcc/_make_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_make_df.o) .text 0x39CD40..0x39CD6C (1 fns): 1 of its fns match ours by suikot donor (__make_dp), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00274670	-	sdk/libgcc/_df_to_sf	[high] Suikoden Tactics MAIN.MAP libgcc.a(_df_to_sf.o) .text 0x39CD70..0x39CDC4 (1 fns): 1 of its fns match ours by suikot donor (dptofp), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
002746C8	-	sdk/libgcc/_df_to_usi	[high] Suikoden Tactics MAIN.MAP libgcc.a(_df_to_usi.o) .text 0x39CDC8..0x39CE68 (1 fns): 1 of its fns match ours by suikot donor (dptoul), same offset delta -0x128700; layout (offset,size) agrees for 1/1 fns
00274768	-	sdk/libgcc/frame-dwarf2	[high] Suikoden Tactics MAIN.MAP libgcc.a(frame-dwarf2.o) .text 0x100D58..0x1022E8 (19 fns): 16 of its fns match ours by suikot donor (decode_uleb128, decode_sleb128, fde_merge), same offset delta 0x173a10; layout (offset,size) agrees for 19/19 fns
00275CF8	-	sdk/libgcc/tinfo	[high] Suikoden Tactics MAIN.MAP libgcc.a(tinfo.o) .text 0x39D848..0x39E644 (16 fns): 15 of its fns match ours by suikot donor (_$_9type_info, __eq__C9type_infoRC9type_info, __rtti_class), same offset delta -0x127b50; layout (offset,size) agrees for 16/16 fns
00276AF8	-	sdk/libgcc/exception	[medium] Suikoden Tactics MAIN.MAP libgcc.a(exception.o) .text 0x39CE88..0x39D500 (18 fns): 9 of its fns match ours by suikot donor (__cp_exception_info, __start_cp_handler, __cplus_type_matcher), same offset delta -0x126390; layout (offset,size) agrees for 15/18 fns
00277170	-	sdk/libgcc/_floatdidf	[high] Suikoden Tactics MAIN.MAP libgcc.a(_floatdidf.o) .text 0x39ACE8..0x39AD90 (1 fns): 1 of its fns match ours by suikot donor (__floatdidf), same offset delta -0x123b78; layout (offset,size) agrees for 1/1 fns
00277218	-	sdk/libgcc/_unpack_sf	[high] Suikoden Tactics MAIN.MAP libgcc.a(_unpack_sf.o) .text 0x39D500..0x39D55C (1 fns): 1 of its fns match ours by suikot donor (__unpack_f), same offset delta -0x1262e8; layout (offset,size) agrees for 1/1 fns
00277278	-	sdk/libgcc/_make_sf	[high] Suikoden Tactics MAIN.MAP libgcc.a(_make_sf.o) .text 0x39D560..0x39D58C (1 fns): 1 of its fns match ours by suikot donor (__make_fp), same offset delta -0x1262e8; layout (offset,size) agrees for 1/1 fns
002772A8	-	sdk/libgcc/_pack_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_pack_df.o) .text 0x39D590..0x39D668 (1 fns): 1 of its fns match ours by suikot donor (__pack_d), same offset delta -0x1262e8; layout (offset,size) agrees for 1/1 fns
00277380	-	sdk/libgcc/_unpack_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_unpack_df.o) .text 0x39D668..0x39D724 (1 fns): 1 of its fns match ours by suikot donor (__unpack_d), same offset delta -0x1262e8; layout (offset,size) agrees for 1/1 fns
00277440	-	sdk/libgcc/_fpcmp_parts_df	[high] Suikoden Tactics MAIN.MAP libgcc.a(_fpcmp_parts_df.o) .text 0x39D728..0x39D848 (1 fns): 1 of its fns match ours by suikot donor (__fpcmp_parts_d), same offset delta -0x1262e8; layout (offset,size) agrees for 1/1 fns
00277560	-	sdk/libgcc/tinfo2	[high] Suikoden Tactics MAIN.MAP libgcc.a(tinfo2.o) .text 0x39E648..0x39F1FC (31 fns): 7 of its fns match ours by suikot donor (before__C9type_infoRC9type_info, __throw_type_match_rtti_2, __throw_type_match_rtti), same offset delta -0x1270e8; layout (offset,size) agrees for 31/31 fns
00278118	-	sdk/libgcc/_pack_sf	[high] Suikoden Tactics MAIN.MAP libgcc.a(_pack_sf.o) .text 0x39F200..0x39F2B4 (1 fns): 1 of its fns match ours by suikot donor (__pack_f), same offset delta -0x1270e8; layout (offset,size) agrees for 1/1 fns
002781D0	-	sdk/libc/abort	[low] no donor row; layout search: Suikoden libc.a(abort.o) fn offsets+sizes match ours at this address for 1/1 fns (delta -0x10d2d8, same as neighbouring objects), sits in an exact-size hole
002781E8	-	sdk/libc/atexit	[high] Suikoden Tactics MAIN.MAP libc.a(atexit.o) .text 0x3854C0..0x385560 (1 fns): 1 of its fns match ours by suikot donor (atexit), same offset delta -0x10d2d8; layout (offset,size) agrees for 1/1 fns
00278288	-	sdk/libc/unk_00278288	[low] hole between identified objects, no Suikoden object has these functions: func_00278288
002782A0	-	sdk/libc/atoi	[high] Suikoden Tactics MAIN.MAP libc.a(atoi.o) .text 0x385560..0x385588 (1 fns): 1 of its fns match ours by suikot donor (atoi), same offset delta -0x10d2c0; layout (offset,size) agrees for 1/1 fns
002782C8	-	sdk/libc/unk_002782C8	[low] hole between identified objects, no Suikoden object has these functions: bsearch
00278398	-	sdk/libc/errno	[low] no donor row; layout search: Suikoden libc.a(errno.o) fn offsets+sizes match ours at this address for 1/1 fns (delta -0x16dbd0, same as neighbouring objects), sits in an exact-size hole
002783A8	-	sdk/libc/exit	[high] Suikoden Tactics MAIN.MAP libc.a(exit.o) .text 0x3E5F78..0x3E6024 (1 fns): 1 of its fns match ours by suikot donor (exit), same offset delta -0x16dbd0; layout (offset,size) agrees for 1/1 fns
00278458	-	sdk/libc/fflush	[high] Suikoden Tactics MAIN.MAP libc.a(fflush.o) .text 0x38AD90..0x38AEA4 (1 fns): 1 of its fns match ours by suikot donor (fflush), same offset delta -0x112938; layout (offset,size) agrees for 1/1 fns
00278570	-	sdk/libc/findfp	[high] Suikoden Tactics MAIN.MAP libc.a(findfp.o) .text 0x38AEA8..0x38B144 (6 fns): 4 of its fns match ours by suikot donor (std, __sfmoreglue, __sfp), same offset delta -0x112938; layout (offset,size) agrees for 6/6 fns
00278810	-	sdk/libc/fwalk	[high] Suikoden Tactics MAIN.MAP libc.a(fwalk.o) .text 0x38B148..0x38B1DC (1 fns): 1 of its fns match ours by suikot donor (_fwalk), same offset delta -0x112938; layout (offset,size) agrees for 1/1 fns
002788A8	-	sdk/libc/malloc	[high] Suikoden Tactics MAIN.MAP libc.a(malloc.o) .text 0x385840..0x3858E0 (2 fns): 2 of its fns match ours by suikot donor (malloc, free), same offset delta -0x10cf98; layout (offset,size) agrees for 2/2 fns
00278948	-	sdk/libc/mallocr	[high] Suikoden Tactics MAIN.MAP libc.a(mallocr.o) .text 0x3858E0..0x386260 (2 fns): 2 of its fns match ours by suikot donor (malloc_extend_top, _malloc_r), same offset delta -0x10cf98; layout (offset,size) agrees for 2/2 fns
002792C8	-	sdk/libc/memcmp	[high] Suikoden Tactics MAIN.MAP libc.a(memcmp.o) .text 0x386340..0x3863D4 (1 fns): 1 of its fns match ours by suikot donor (memcmp), same offset delta -0x10d078; layout (offset,size) agrees for 1/1 fns
0027935C	-	sdk/libc/memcpy	[high] Suikoden Tactics MAIN.MAP libc.a(memcpy.o) .text 0x3863D4..0x386484 (1 fns): 1 of its fns match ours by suikot donor (memcpy), same offset delta -0x10d078; layout (offset,size) agrees for 1/1 fns
0027940C	-	sdk/libc/memmove	[high] Suikoden Tactics MAIN.MAP libc.a(memmove.o) .text 0x386484..0x386588 (1 fns): 1 of its fns match ours by suikot donor (memmove), same offset delta -0x10d078; layout (offset,size) agrees for 1/1 fns
00279510	-	sdk/libc/memset	[high] Suikoden Tactics MAIN.MAP libc.a(memset.o) .text 0x386588..0x386648 (1 fns): 1 of its fns match ours by suikot donor (memset), same offset delta -0x10d078; layout (offset,size) agrees for 1/1 fns
002795D0	-	sdk/libc/mlock	[high] Suikoden Tactics MAIN.MAP libc.a(mlock.o) .text 0x386648..0x386714 (2 fns): 2 of its fns match ours by suikot donor (__malloc_lock, __malloc_unlock), same offset delta -0x10d078; layout (offset,size) agrees for 2/2 fns
002796A0	-	sdk/libc/rand	[high] Suikoden Tactics MAIN.MAP libc.a(rand.o) .text 0x387108..0x387184 (2 fns): 1 of its fns match ours by suikot donor (rand), same offset delta -0x10da68; layout (offset,size) agrees for 2/2 fns
00279720	-	sdk/libc/sbrkr	[low] no donor row; layout search: Suikoden libc.a(sbrkr.o) fn offsets+sizes match ours at this address for 1/1 fns (delta -0x10da68, same as neighbouring objects), sits in an exact-size hole
00279778	-	sdk/libc/signal	[high] Suikoden Tactics MAIN.MAP libc.a(signal.o) .text 0x3871E0..0x3874C8 (8 fns): 4 of its fns match ours by suikot donor (_init_signal_r, _signal_r, _raise_r), same offset delta -0x10da68; layout (offset,size) agrees for 8/8 fns
00279A60	-	sdk/libc/signalr	[medium] no donor row; layout search: Suikoden libc.a(signalr.o) fn offsets+sizes match ours at this address for 2/2 fns (delta -0x10da68, same as neighbouring objects), sits in an exact-size hole
00279AD8	-	sdk/libc/unk_00279AD8	[low] hole between identified objects, no Suikoden object has these functions: _snprintf_r, snprintf, _sprintf_r, func_00279C98
00279D28	-	sdk/libc/stdio	[high] Suikoden Tactics MAIN.MAP libc.a(stdio.o) .text 0x38C8F0..0x38CA5C (4 fns): 3 of its fns match ours by suikot donor (__sread, __swrite, __sseek), same offset delta -0x112bc8; layout (offset,size) agrees for 4/4 fns
00279E94	-	sdk/libc/unk_00279E94	[low] hole between identified objects, no Suikoden object has these functions: strcasecmp
00279F70	-	sdk/libc/strchr	[high] Suikoden Tactics MAIN.MAP libc.a(strchr.o) .text 0x3E6748..0x3E68D8 (1 fns): 1 of its fns match ours by suikot donor (strchr), same offset delta -0x16c7d8; layout (offset,size) agrees for 1/1 fns
0027A100	-	sdk/libc/strcmp	[high] Suikoden Tactics MAIN.MAP libc.a(strcmp.o) .text 0x3875F0..0x387734 (1 fns): 1 of its fns match ours by suikot donor (strcmp), same offset delta -0x10d4f0; layout (offset,size) agrees for 1/1 fns
0027A244	-	sdk/libc/strcpy	[high] Suikoden Tactics MAIN.MAP libc.a(strcpy.o) .text 0x387734..0x387848 (1 fns): 1 of its fns match ours by suikot donor (strcpy), same offset delta -0x10d4f0; layout (offset,size) agrees for 1/1 fns
0027A358	-	sdk/libc/strlen	[high] Suikoden Tactics MAIN.MAP libc.a(strlen.o) .text 0x387848..0x387980 (1 fns): 1 of its fns match ours by suikot donor (strlen), same offset delta -0x10d4f0; layout (offset,size) agrees for 1/1 fns
0027A490	-	sdk/libc/unk_0027A490	[low] hole between identified objects, no Suikoden object has these functions: strlwr, strncasecmp
0027A5B8	-	sdk/libc/strncmp	[high] Suikoden Tactics MAIN.MAP libc.a(strncmp.o) .text 0x387980..0x387B38 (1 fns): 1 of its fns match ours by suikot donor (strncmp), same offset delta -0x10d3c8; layout (offset,size) agrees for 1/1 fns
0027A770	-	sdk/libc/strncpy	[high] Suikoden Tactics MAIN.MAP libc.a(strncpy.o) .text 0x387B38..0x387CF4 (1 fns): 1 of its fns match ours by suikot donor (strncpy), same offset delta -0x10d3c8; layout (offset,size) agrees for 1/1 fns
0027A92C	-	sdk/libc/unk_0027A92C	[low] hole between identified objects, no Suikoden object has these functions: strrchr, strstr
0027AA08	-	sdk/libc/strtod	[high] Suikoden Tactics MAIN.MAP libc.a(strtod.o) .text 0x389848..0x38A7B0 (3 fns): 2 of its fns match ours by suikot donor (_strtod_r, strtodf), same offset delta -0x10ee40; layout (offset,size) agrees for 3/3 fns
0027B970	-	sdk/libc/strtol	[high] Suikoden Tactics MAIN.MAP libc.a(strtol.o) .text 0x387CF8..0x387F5C (2 fns): 1 of its fns match ours by suikot donor (_strtol_r), same offset delta -0x10c388; layout (offset,size) agrees for 2/2 fns
0027BBD8	-	sdk/libc/vfprintf	[medium, renamed: map object is vfiprintf.o but ours is the float variant] Suikoden Tactics MAIN.MAP libc.a(vfiprintf.o) .text 0x3E68D8..0x3E7648 (4 fns): 3 of its fns match ours by suikot donor (__sprint, __sbprintf, vfiprintf), same offset delta -0x16ad00; layout (offset,size) agrees for 3/4 fns
0027C948	-	sdk/libc/unk_0027C948	[low] hole between identified objects, no Suikoden object has these functions: cvt, exponent, vsprintf, vsprintf_r, func_0027D710
0027D770	-	sdk/libc/wsetup	[high] Suikoden Tactics MAIN.MAP libc.a(wsetup.o) .text 0x38AC80..0x38AD8C (1 fns): 1 of its fns match ours by suikot donor (__swsetup), same offset delta -0x10d510; layout (offset,size) agrees for 1/1 fns
0027D87C	-	sdk/libc/unk_0027D87C	[low] hole between identified objects, no Suikoden object has these functions: func_0027D880, quorem, _dtoa_r
0027ED70	-	sdk/libc/freer	[high] Suikoden Tactics MAIN.MAP libc.a(freer.o) .text 0x388E48..0x3892AC (2 fns): 2 of its fns match ours by suikot donor (_free_r, _malloc_trim_r), same offset delta -0x10a0d8; layout (offset,size) agrees for 2/2 fns
0027F1D8	-	sdk/libc/fvwrite	[high] Suikoden Tactics MAIN.MAP libc.a(fvwrite.o) .text 0x3892B0..0x389690 (1 fns): 1 of its fns match ours by suikot donor (__sfvwrite), same offset delta -0x10a0d8; layout (offset,size) agrees for 1/1 fns
0027F5B8	-	sdk/libc/locale	[high] Suikoden Tactics MAIN.MAP libc.a(locale.o) .text 0x3E7648..0x3E772C (4 fns): 1 of its fns match ours by suikot donor (_setlocale_r), same offset delta -0x168090; layout (offset,size) agrees for 4/4 fns
0027F6A0	-	sdk/libc/lseekr	[high] Suikoden Tactics MAIN.MAP libc.a(lseekr.o) .text 0x38CC30..0x38CC90 (1 fns): 1 of its fns match ours by suikot donor (_lseek_r), same offset delta -0x10d590; layout (offset,size) agrees for 1/1 fns
0027F700	-	sdk/libc/makebuf	[high] Suikoden Tactics MAIN.MAP libc.a(makebuf.o) .text 0x38B1E0..0x38B334 (1 fns): 1 of its fns match ours by suikot donor (__smakebuf), same offset delta -0x10bae0; layout (offset,size) agrees for 1/1 fns
0027F858	-	sdk/libc/mbtowc_r	[high] Suikoden Tactics MAIN.MAP libc.a(mbtowc_r.o) .text 0x3E7730..0x3E7764 (1 fns): 1 of its fns match ours by suikot donor (_mbtowc_r), same offset delta -0x167ed8; layout (offset,size) agrees for 1/1 fns
0027F88C	-	sdk/libc/memchr	[high] Suikoden Tactics MAIN.MAP libc.a(memchr.o) .text 0x386260..0x386340 (1 fns): 1 of its fns match ours by suikot donor (memchr), same offset delta -0x1069d4; layout (offset,size) agrees for 1/1 fns
0027F970	-	sdk/libc/mprec	[high] Suikoden Tactics MAIN.MAP libc.a(mprec.o) .text 0x38B338..0x38C350 (17 fns): 17 of its fns match ours by suikot donor (_Balloc, _Bfree, _multadd), same offset delta -0x10b9c8; layout (offset,size) agrees for 17/17 fns
00280988	-	sdk/libc/unk_00280988	[low] hole between identified objects, no Suikoden object has these functions: func_00280988, isinf, isnan
00280A70	-	sdk/libc/callocr	[high] Suikoden Tactics MAIN.MAP libc.a(callocr.o) .text 0x38CAC0..0x38CB74 (1 fns): 1 of its fns match ours by suikot donor (_calloc_r), same offset delta -0x10c050; layout (offset,size) agrees for 1/1 fns
00280B24	-	sdk/libc/unk_00280B24	[low] hole between identified objects, no Suikoden object has these functions: func_00280B28
00280B88	-	sdk/libkernl/cache	[high] Suikoden Tactics MAIN.MAP libkernl.a(cache.o) .text 0x38D970..0x38DBEC (6 fns): 2 of its fns match ours by suikot donor (_sceSDC, _sceIDC), same offset delta -0x10cde8; layout (offset,size) agrees for 6/6 fns
00280E08	-	sdk/libgcc/_fixdfdi	[high] Suikoden Tactics MAIN.MAP libgcc.a(_fixdfdi.o) .text 0x39AF90..0x39B008 (1 fns): 1 of its fns match ours by suikot donor (__fixdfdi), same offset delta -0x11a188; layout (offset,size) agrees for 1/1 fns
```

## Unnamed functions inside a known object (candidate names)

Our `func_XXXXXXXX` functions inside a placed object, with the `MAIN.ALL` symbol at the same offset (our address minus the object's delta).
Size equals theirs unless flagged, so these are strong candidates, still to be confirmed by masked bytes (`tools/donor_symbols.py`).
Many are 8-0x20 byte wrappers or file-local helpers, so repeated names (`Copy`, `setup`, `GetEntryAddress`) are `static` per object.
Format `address=name`, grouped by object.

**libc/abort**: 002781D0=abort

**libc/errno**: 00278398=__errno

**libc/findfp**: 00278740=_cleanup_r, 00278760=_cleanup

**libc/rand**: 002796A0=srand

**libc/sbrkr**: 00279720=_sbrk_r

**libc/signal**: 002799D8=raise, 002799F8=signal, 00279A20=_init_signal, 00279A40=__sigtramp

**libc/signalr**: 00279A60=_kill_r, 00279AC0=_getpid_r

**libc/stdio**: 00279E78=__sclose

**libc/strtod**: 0027B920=strtod

**libc/strtol**: 0027BBA8=strtol

**libc/locale**: 0027F648=_localeconv_r, 0027F658=setlocale, 0027F680=localeconv

**libcdvd/cdvd036**: 0024D048=sceCdChgSys

**libdev/devvu0**: 0025C3A0=sceDevVu0CheckBusy, 0025C3B8=sceDevVu0Reset, 0025C430=sceDevVu0Continue, 0025C4E0=sceDevVu0GetDBit, 0025C4F0=sceDevVu0GetTBit, 0025C540=sceDevVu0Exec, 0025C550=sceDevVu0GetTpc

**libdev/devvu1**: 0025C8F0=sceDevVu1Reset, 0025C968=sceDevVu1Continue, 0025CA18=sceDevVu1GetDBit, 0025CA28=sceDevVu1GetTBit, 0025CA80=sceDevVu1Exec

**libkernl/klib** (132 stubs, 0x25D4C0..0x25DD50, 0x10 bytes each; 4-digit address suffix, base 0x0025xxxx):
D4C0=RFU000_FullReset, D4D0=ResetEE, D4E0=SetGsCrt, D4F0=RFU003, D500=_Exit, D510=RFU005, D520=_LoadExecPS2, D530=_ExecPS2, D540=RFU008, D550=RFU009, D560=AddSbusIntcHandler, D570=RemoveSbusIntcHandler, D580=Interrupt2Iop, D590=SetVTLBRefillHandler, D5A0=SetVCommonHandler, D5B0=SetVInterruptHandler, D5C0=AddIntcHandler, D5D0=AddIntcHandler2, D5E0=RemoveIntcHandler, D5F0=AddDmacHandler, D600=AddDmacHandler2, D610=RemoveDmacHandler, D620=_EnableIntc, D630=_DisableIntc, D640=_EnableDmac, D650=_DisableDmac, D660=SetAlarm, D670=ReleaseAlarm, D680=_iEnableIntc, D690=_iDisableIntc, D6A0=_iEnableDmac, D6B0=_iDisableDmac, D6C0=iSetAlarm, D6D0=iReleaseAlarm, D6E0=CreateThread, D6F0=DeleteThread, D700=_StartThread, D710=ExitThread, D720=ExitDeleteThread, D730=TerminateThread, D740=iTerminateThread, D750=DisableDispatchThread, D760=EnableDispatchThread, D770=ChangeThreadPriority, D780=iChangeThreadPriority, D790=RotateThreadReadyQueue, D7A0=_iRotateThreadReadyQueue, D7B0=ReleaseWaitThread, D7C0=iReleaseWaitThread, D7D0=GetThreadId, D7E0=ReferThreadStatus, D7F0=iReferThreadStatus, D800=SleepThread, D810=WakeupThread, D820=_iWakeupThread, D830=CancelWakeupThread, D840=iCancelWakeupThread, D850=SuspendThread, D860=_iSuspendThread, D870=ResumeThread, D880=iResumeThread, D890=JoinThread, D8A0=RFU060, D8B0=RFU061, D8C0=EndOfHeap, D8D0=RFU063, D900=SignalSema, D940=iPollSema, D950=ReferSemaStatus, D960=iReferSemaStatus, D970=RFU073, D980=SetOsdConfigParam, D990=GetOsdConfigParam, D9A0=GetGsHParam, D9B0=GetGsVParam, D9C0=SetGsHParam, D9D0=SetGsVParam, D9E0=RFU080_CreateEventFlag, D9F0=RFU081_DeleteEventFlag, DA00=RFU082_SetEventFlag, DA10=RFU083_iSetEventFlag, DA20=RFU084_ClearEventFlag, DA30=RFU085_iClearEventFlag, DA40=RFU086_WaitEvnetFlag, DA50=RFU087_PollEvnetFlag, DA60=RFU088_iPollEvnetFlag, DA70=RFU089_ReferEventFlagStatus, DA80=RFU090_iReferEventFlagStatus, DA90=RFU091, DAA0=EnableIntcHandler, DAB0=iEnableIntcHandler, DAC0=DisableIntcHandler, DAD0=iDisableIntcHandler, DAE0=EnableDmacHandler, DAF0=iEnableDmacHandler, DB00=DisableDmacHandler, DB10=iDisableDmacHandler, DB20=KSeg0, DB30=EnableCache, DB40=DisableCache, DB50=GetCop0, DB70=CpuConfig, DB80=iGetCop0, DB90=iFlushCache, DBA0=iCpuConfig, DBB0=sceSifStopDma, DBC0=SetCPUTimerHandler, DBD0=SetCPUTimer, DBE0=SetOsdConfigParam2, DBF0=GetOsdConfigParam2, DC00=GsGetIMR, DC10=iGsGetIMR, DC20=GsPutIMR, DC30=iGsPutIMR, DC40=SetPgifHandler, DC50=SetVSyncFlag, DC60=RFU116, DC70=_print, DC80=sceSifDmaStat, DC90=isceSifDmaStat, DCA0=sceSifSetDma, DCB0=isceSifSetDma, DCC0=sceSifSetDChain, DCD0=isceSifSetDChain, DCE0=sceSifSetReg, DCF0=sceSifGetReg, DD00=_ExecOSD, DD10=Deci2Call, DD20=PSMode, DD30=MachineType, DD40=GetMemorySize, DD50=_InitTLB

**libdma/libdma**: 0025B280=sceDmaPutStallAddr, 0025B640=sceDmaRestart

**libgcc/__main**: 00272938=__do_global_ctors

**libgcc/_eh**: 00272A48=__default_terminate, 00272A60=__terminate, 00272D88=eh_threads_initialize, 00273728=__unwinding_cleanup

**libgcc/frame-dwarf2**: 00274EE0=__register_frame, 00274F78=__register_frame_table, 00275068=__deregister_frame

**libgcc/exception**: 00276AF8=terminate__Fv [SIZE DIFF theirs 18], 00276B38=set_unexpected__FPFv_v, 00276B50=unexpected__Fv, 00276B90=__cp_eh_info, 00277008=__check_null_eh_spec, 00277028=__throw_bad_cast, 00277090=__throw_bad_typeid

**libgcc/tinfo2**: 00277B10=__rtti_ptr, 00277B58=__rtti_func, 00277B78=__rtti_ptmf, 00277B98=__rtti_ptmd, 00277BB8=__rtti_array, 00277CF0=__tfv, 00277D28=__tfx, 00277D60=__tfl, 00277D98=__tfi, 00277DD0=__tfs, 00277E08=__tfb, 00277E40=__tfc, 00277E78=__tfw, 00277EB0=__tfr, 00277EE8=__tfd, 00277F20=__tff, 00277F58=__tfUi, 00277F90=__tfUl, 00277FC8=__tfUx, 00278000=__tfUs, 00278038=__tfUc, 00278070=__tfSc, 002780A8=__tfI80, 002780E0=__tfUI80

**libgraph/graph001**: 00259108=sceGsGetGParam

**libgraph/graph003**: 00259220=_GetGsDxDyOffset

**libkernl/glue**: 0025DD60=sceResetttyinit, 0025DFA0=open, 0025DFC8=close, 0025DFD0=ioctl, 0025DFD8=lseek, 0025E090=isatty, 0025E098=fstat, 0025E0B0=getpid, 0025E0E0=stat, 0025E108=unlink

**libkernl/intr**: 0025E130=QueryIntrContext, 0025E140=DisableIntc, 0025E1A8=EnableIntc, 0025E210=DisableDmac, 0025E278=EnableDmac, 0025E2E0=iEnableIntc, 0025E300=iDisableIntc, 0025E320=iEnableDmac, 0025E340=iDisableDmac

**libkernl/tty**: 0025E940=QueueInit

**libkernl/kprintf2**: 0025FF80=printf_char, 0025FFA8=kprintf_char, 00260190=kprintf

**libkernl/sifcmd**: 00260210=_set_sreg, 00260230=_change_addr, 00260240=sceSifGetSreg, 00260258=sceSifSetSreg, 00260278=sceSifGetDataTable, 00260540=sceSifSetCmdBuffer, 00260558=sceSifSetSysCmdBuffer

**libkernl/sifrpc**: 00260B88=sceSifExitRpc, 00260C58=_sceRpcFreePacket

**libkernl/filestub**: 002621B8=_sceFsSigSema, 002624B8=_fs_version, 00263A48=sceRemove, 00263C20=sceRmdir, 00263FF0=sceDelDrv, 002649A8=sceChdir, 00264DF8=sceUmount

**libkernl/iopheap**: 00265850=sceSifFreeSysMemory, 002658C8=sceSifFreeIopHeap

**libkernl/eeloadfile**: 00265D28=_lf_version, 002663E0=sceSifLoadStartModuleBuffer, 00266648=sceSifLoadStartModule, 00266770=sceSifLoadElfPart

**libkernl/tlbfunc**: 00266D50=Copy, 00266D98=GetEntryAddress, 00266DA8=setup, 00266E80=PutTLBEntry, 00266E90=iPutTLBEntry, 00266EA0=_SetTLBEntry, 00266EE0=iSetTLBEntry, 00266EF0=GetTLBEntry, 00266F00=iGetTLBEntry, 00266F10=ProbeTLBEntry, 00266F20=iProbeTLBEntry, 00266F30=ExpandScratchPad

**libkernl/diei**: 00267530=EIntr

**libkernl/initsys**: 002675A8=__sceKernlGetEhSemaId, 002675B8=Copy, 00267640=FindAddress, 00267788=setup

**libkernl/libosd**: 002677F0=setup, 00267800=Copy, 00267848=GetEntryAddress

**libkernl/exit**: 00267970=Copy, 002679B0=setup, 00267AD8=TerminateLibrary

**libkernl/alarm**: 00267C10=setup, 00267C20=Copy, 00267C68=GetEntryAddress

**libkernl/timer**: 00267DC0=SetT2_COUNT, 00267DD0=SetT2_MODE, 00267DE0=SetT2_COMP, 00268860=FreeTimerCounter, 00268A10=StartTimerCounter, 00268B28=StopTimerCounter, 00268C90=GetTimerBaseTime, 00268D50=GetTimerCount, 00269088=TimerFreq2BusClock

**libkernl/timeralarm**: 002690C0=_InitAlarm

**libkernl/iopnotify**: 002694B0=sceSifInitRebootNotify

**libkernl/cache**: 00280C30=SyncDCache, 00280CB0=iSyncDCache, 00280D70=InvalidDCache, 00280DF0=iInvalidDCache

**libm/w_sqrt**: 0026CAD0=sqrt

**libmc/libmc**: 0024D4A0=mceSifRpcEndFunc

**libmpeg/mpeg**: 0024F780=sceMpegDelete, 0024F858=sceMpegGetPictureAbort, 0024F8E8=sceMpegIsEnd, 0024F8F8=sceMpegIsRefBuffEmpty, 0024F9B0=sceMpegGetBuffType, 0024FBD0=sceMpegSetImageBuff, 0024FC00=sceMpegDispCenterOffX, 0024FC10=sceMpegDispCenterOffY, 0024FC20=_sceMpegSetBrokenLink, 0024FC30=_sceMpegSetPtm

**libmpeg/alalc**: 0024FD18=_sceMpegAlalcInit, 0024FD30=_sceMpegAlalcSetDynamic, 0024FD40=_sceMpegAlalcFree, 0024FD50=_sceMpegAlalcAlloc, 0024FDC0=_sceMpegAlalcReset

**libmpeg/defhandler**: 0024FDD8=_sceMpegDefaultStopDMA, 0024FE00=_sceMpegDefaultRestartDMA

**libmpeg/pack**: 002511A0=_sceMpegId2type

**libmpeg/error**: 00253F98=_ErrMessage

**libmpeg/mpc**: 00256A70=_flushBuf

**libmpeg/ext**: 00258770=_sequenceScalableExtension, 00258780=_unknown_extension, 00258978=_pictureSpatialScalableExtension, 00258988=_pictureTemporalScalableExtension, 00258BA0=_flushBuf, 00258D00=flushBuf32

**libscf/libscf**: 0026BD10=sceScfSetT10kConfig, 0026BF88=convertfrombcd, 0026BFF0=converttobcd, 0026C2A0=sceScfGetGMTfromRTC

**libvu0/libvu0**: 0025B878=sceVu0AddVector, 0025B890=sceVu0SubVector, 0025B8A8=sceVu0MulVector, 0025B8C0=sceVu0ScaleVector, 0025B908=sceVu0CopyVector, 0025B940=sceVu0FTOI4Vector, 0025B950=sceVu0FTOI0Vector, 0025B960=sceVu0ITOF4Vector, 0025B970=sceVu0ITOF0Vector, 0025C1A0=sceVu0CopyVectorXYZ, 0025C1F0=sceVu0ScaleVectorXYZ

MAIN.ALL symbols inside a placed object that have no function start in our code at the shifted address: libgcc/_eh `__empty` (theirs 0x272AA8, size 0x8), libgcc/_eh `__get_eh_table_version` (theirs 0x273360, size 0x8), libgcc/_eh `__get_eh_table_language` (theirs 0x273368, size 0x8), libgcc/exception `__default_unexpected__Fv` (theirs 0x276B10, size 0x10), libgcc/exception `set_terminate__FPFv_v` (theirs 0x276B20, size 0x14), libmpeg/mpc `_copyRefImage` (theirs 0x256C28, size 0xC0).
Likely absent in our SDK version or merged into a neighbour; check size before assuming.

## Open questions

- Holes (about 20 objects: libm doubles, `snprintf` family, `strcasecmp/strncasecmp/strlwr/strrchr/strstr`, `bsearch`, `isinf/isnan`, `_dtoa_r`+`quorem`,
  `sceGsSetDefLoadImage`, `sceGsExecLoadImage`, `sceCdTrayReq`, `_sceCdSetTimeout`) have no Suikoden counterpart; they need another donor.
  Suikoden's `libktlibc.a(vsprintf.o)` (0x774 bytes) is not our `vsprintf` (0x54).
- Suikoden's `libstdc++.a(floatconv.o)` has a `quorem` of the same size 0x22C as ours (0x27D8D8); that is identical newlib source, not a placement
  (ours belongs to newlib `dtoa.o` in libc).
- `sceDevVif0/1*` objects: confirm names from another SDK donor.
- libgraph `graph005/006/007` placed last in ours: observed, cause unknown.
- `.rodata/.data/.bss` per object not split; the same per-section delta approach would work.
- Only names, sizes and layout were compared, not bytes. Single-function placements (many libgcc/libm objects) rely on name+size+delta consistency.
