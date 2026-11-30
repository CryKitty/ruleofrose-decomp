# R32: the sequence (event script) format and virtual machine

Research only, nothing applied. Evidence is quoted as ELF addresses (asm in
`asm/unk/0020ED9C.s`, `asm/sequence/sequence.s`, `asm/system/sysnowloading.s`)
and as disc file offsets (owner's USA ISO). Scratch scripts: `build/research/R32/`
(`iso.py`, `rpk.py`, `sdis.py`/`sd.py` = prototype disassembler, `tables.py`,
`subs.py`, `use.py`, `map.py`, `jal2.py`). Confidence tags: [H] verified against
all 1,150 scripts or directly in the asm, [M] read from asm/C, not run,
[G] guess.

## 0. The one-paragraph answer

Scripts are **real MIPS machine code** (GCC output, `$gp`/`$fp`, `lwc1`
floats) in a file image called `ELFR101`. The game runs it in a small MIPS
**interpreter** (`func_00214C24`), one handler function per opcode, with its
own register file (`D_007B4700`). There is no custom bytecode. "Natives" are
`jal` instructions to magic addresses: the low 18 bits of the target pick an
entry in a table of 512 C functions (`D_002D90F8`); the first argument `$a0`
is a sub-command. So `seqdis` is a MIPS disassembler plus three address
translations (jal, lui-pairs, branches) plus a native-name table.

## 1. Where scripts live and how they are loaded [H]

Loose files (not inside bigger packs), each an RPK (`RTPK`, `docs/formats/rpk.md`):

| File | Count | Script slot ("kind", top 2 bits of thread ids) | Loader |
|---|---|---|---|
| `DATA/SEQ/G000.GRB` (disc offset 0xA64CE000, 970,128 B) | 1 | 0 = global | `func_001C1B48` -> `func_0020EEA8` |
| `DATA/SEQ/W###/W000.WRD` (W001-W008, W010-W014, W098, W099) | 15 | 1 = world/chapter | `func_001C204C` -> `func_0020EDA4` |
| `DATA/SEQ/W###/A###/A###.ARA` | 1,134 | 2 = area | `func_001C47C4` (and `func_001C3A48` for a pack already in memory) -> `func_0020EFAC` |

Names are built with `snprintf` (format strings in `.rodata` of `game/gamman`):
`"data/SEQ/W%03d/W000.WRD"` (0x2FB4A8; arg = chapter), `"data/%s/W%03d/A%03d/A%03d.ARA"`
(0x2FB8D8; `%s` = `func_0020E400()` = `"SEQ"` built by `func_0020E3D8`, W = `GamMan::m_chapter`
(+0x21F50), A = map/area number (+0x21F7C) twice), `"data/SEQ/G000.GRB"` via `func_0020E40C`.
The same function has the dev path `"data/seq/seq_global/g000.seq"`; debug strings
`"data/%s/w%03d/w000.seq"`, `door_obj.bin`, `jump_pos_tbl.bin`, `"%s.seq"` show the source
names (`.seq`) behind the packed files. Id scheme: world = chapter number (W001..W014, W098/W099
extras); area number A000..A2xx unique inside a world; thread ids add the slot in bits 30-31.
Language selection strings (`SEQ_ENG`...) exist but the build always uses `"SEQ"` (`if (1)`).

Members (see also `docs/formats/ara.md`): ARA has 6+N members, script is member N+2 (then node table,
area info, sound pack); GRB member 4 is the script; **WRD member 0 is the script**, member 1 starts `DOBJ`
(0x1290 B, probably door_obj.bin [G]), member 2 = 0x3C0-byte table (probably jump_pos_tbl.bin [G]),
member 4 an RTPK (0x26CD0 B in W001) [unidentified].

Loading: the loader copies the script member (to the end of its pack data) into a ScrMan buffer
(`D_007A4440` = ScrMan; copy sizes: global 0x20000, world 0x18000, area 0x30000: `func_0020EEA8`,
`func_0020EDA4`, `func_0020EFAC`), calls `func_00213F48(self, image, slot)` to set up the VM state,
and `func_00211E84` to start the "mst" (master) thread.

## 2. The `ELFR101` image [H]

Little-endian. Verified on all 1,150 scripts (jal and lui rules below hold with 0 failures).

| Off | Meaning (evidence `func_00213F48` 0x213F48) |
|---|---|
| 0x00 | `"ELFR101\0"` |
| 0x08 | 0 |
| 0x0C | negative; `gp` computation: `tail = image + [0x0C] + [0x14] + [0x18]` |
| 0x10 | link address of the image end ("0x45xxxx"); `D_007B47E0` |
| 0x14 | size of code part (header included) |
| 0x18 | size of data part (strings, constants, .sdata) |
| 0x1C | used for `D_007B47F0 = image+[0x14]+[0x1C]+8` (bss/sdata split) [M] |
| 0x20 | compiler `$gp` link address (stored in per-slot table `D_007B4850`) |
| 0x24 | **link address of the data part** (0x40xxxx); the first data byte is at file offset [0x14] |
| 0x30.. | code. Entry: first word at +0x30,+0x34,+0x38,+0x3C whose top half is 0x27BD (`addiu $sp,$sp,-n`); else words +0x20..+0x2C (`func_00211E84`) |

Runtime set-up (`func_00213F48`): code base `D_007B47D0 = image+0x30`; the last 0x20 bytes of the
image get two host pointers: at end-0x20 `ScrMan::m_varBufA` (0x800 B game-variable buffer),
at end-0x10 `m_varBufB` (D_007B2060, game flag bitmap). `$gp = tail+0x8000`, `$sp = tail+0x8780`
(a 0x780-byte stack kept in `D_002D9E08[slot]`), snapshot of registers in `D_002D9C08[slot]`.
`$at (r1) = D_007B4810 = gp - [0x10] + 0x450000` ("R_base").

The code is linked so that **code start (file +0x30) = link address 0x408160**, i.e.
`V_code = 0x408130 + file_offset`; data part starts at link `[0x24]`:
`V_data = [0x24] + (file_offset - [0x14])` (a 0xD0-ish gap between code end and `[0x24]` is not in the file).

## 3. The interpreter [H unless noted]

`func_00214C24(int *pc)` (asm 0x214C24; the `src` draft is NON_MATCHING but agrees with the asm):

```
loop: D_007B4780 = pc; insn = *pc
  if insn == 0x0C102031 return 0                      // sentinel "end" (jal 0x4080C4)
  op = insn>>26
  op==0: insn==0 ? nop : SPECIAL_tbl[insn&63](rs,rt,rd,sa,insn)   // D_002D9A58
  else : MAIN_tbl[op](rs, rt, insn&0xFFFF, insn, insn)            // D_002D9958
  if pending_target(D_007B47B0) ...  (see below)
```

Registers: 32 words at `D_007B4700` (r0..r31), FP regs `D_007B4680[32]`, LO `D_007B47A0`, HI
`D_007B4790`, FP condition `D_007B4840`, pending jump `D_007B47C0` (bit 31 set + target),
host pc `D_007B4780`. Registers hold **host pointers**: `lw/sw/lwc1/swc1` dereference
`regs[rs]+sext(imm)` directly with no translation; only the three mechanisms below map
script link addresses to host addresses.

### 3.1 Control flow and addresses

A jump/branch/`jal`/`jr` sets `D_007B47C0 = target | 0x80000000`; the delay slot executes; then
`T = D_007B47C0 & 0x7FFFFFFF`:

* `T == 0` : thread ends (`return 0`). A fresh thread has `ra = 0` (`func_00214310`), so the entry function's `jr $ra` ends it.
* `0 < T <= 0x815F` : **native call** (3.3).
* else: `pc = D_007B47D0 + T - 0x8160` (code-relative address; `T = 0x8160` is the code start).

Target values: branches: `T = (short)(imm*4) + (pc - codeBase) + 0x8164` (`func_002105FC` etc.; branch offsets were
checked: max 1378 words, never beyond the short range). `jal`: `func_00210864` uses **only the low 16 bits of
the 26-bit field**: `T = (imm16*4) & 0x3FFFF`, and sets `ra = (pc-codeBase)+0x8168`. `j` (`func_0021082C`) uses
the full field (never emitted). `jr/jalr`: `T = regs[rs]` (`func_00210908/002108B8`). So in a disassembly, a
`jal 0x40xxxx` means `T = xxxx` (0x40 is just the compiler's link base 0x400000) and code addresses are `0x408130+off`.

### 3.2 `lui` pairs (`func_00210478`)

`lui rt,imm`: imm 0x41 or 0x45 -> `rt = R_base`; imm 0x42 or 0x46 -> `rt = R_base+0x10000`; any other imm
-> `imm<<16` (floats, masks). Followed by `addiu/ori/lw/sw` with a signed low half, the result is a host
pointer = `R_base + lo`. In link terms `V = 0x410000 (0x420000) + sext(lo)`: if `V >= [0x24]`:
file offset = `V - [0x24] + [0x14]` (strings, tables; verified on 26,836 string pointers with 0 misses);
if `V < [0x24]` it is a code address (function pointer, `0x408130 + off`). `$gp`-relative accesses
(`lwc1 -0x7E20($gp)`) are host offsets from `gp = tail+0x8000` (the small-data area).

Function pointers given to natives (thread entries, trigger entries) are `R_base+lo`; natives convert
them with `ptr + codeBase - slotBase[kind]`, where `slotBase[kind]` (`D_007B2048[kind]`) was set by the
script itself: its first function calls **native 18 sub 30 (a1 = kind 0/1/2, a2 = `lui 0x41/addiu -0x7EA0` = code-start pointer)**
(`func_0020694C` case 0x1E at 0x2071E4). Sub 31 is a no-op in this build; the last function of area scripts calls it.

### 3.3 Native calls and return codes (after the delay slot)

`regs[2] = NATIVES[(T-0x144)>>6](a0,a1,a2,a3,t0,t1)` (`regs[4..9]`; up to six int args, pointers are host).
So the script address of native `n` is `T = 0x144 + 0x40*n` (script text shows `jal 0x400144+0x40n`).
The return value `v0` also steers the VM (asm 0x214D90..0x214E3C):

| v0 | Effect |
|---|---|
| 0 (normal) | continue after the delay slot |
| 0xCCCCCCCC | yield (save regs+stack, return `pc-1`): the same `jal` runs again next frame (poll/wait) |
| 0xCCCCCCCD | yield, resume at the delay slot (one-frame sleep) |
| 0xCCCCCCCE | yield, resume at `D_007B47B0` (set by the native: used by native 0 as "goto") |
| 0xCCCCCCCA | thread finished (`return 0`) |
| 0xCCCCCCC9 | `pc = D_007B4DB0 + 4`: return from a hook call run synchronously (`func_00212A5C`) |
| other | continue |

Saved state per thread (`ScrCtx`, `src/unk/0020ED9C.h`): flags (0x80 = reload register slot, 0x100 = immediate ctx, 0x200 = regs saved, 0x400 = timer reset), id (`kind<<30 | n`), pc,
timer (`func_00211318` frame countdown), name (8 chars: "mst", "imdy", "single", "none"), saved regs (0x80) and saved stack
(0x780, from a 32-entry pool of 0x800 blocks, `func_002149A8`). Per frame `func_0020F98C` runs kind 0, 1, 2 lists in order
(`D_007B4DD0` = current kind), each thread via `func_00214664` (restore) + `func_00214C24`.

### 3.4 Opcode table (dispatch tables read from the ELF; counts = occurrences in all 1,150 script code parts)

NULL entries are not implemented (calling address 0): none occur in scripts.

MAIN (`D_002D9958`, index = bits 31..26):

| op | MIPS | handler | semantics here | uses |
|---|---|---|---|---|
| 01 | REGIMM | 0x2107AC | rt=0 `bltz`, rt=1 `bgez`; others ignored | 23 |
| 02 | j | 0x21082C | full 26-bit target | 0 |
| 03 | jal | 0x210864 | low 16 bits only (3.1); sets ra | 215,836 |
| 04 | beq | 0x2105FC | **rs==0: always taken**; else regs[rs]==regs[rt] | 18,171 |
| 05 | bne | 0x210748 | regs[rs]!=regs[rt] | 17,858 |
| 06 | blez | 0x2106F4 | regs[rs]<=0 | 0 |
| 07 | bgtz | 0x2106A0 | regs[rs]>0 | 13 |
| 08/09 | addi/addiu | 0x20FFDC/0x210024 | rs==0 ? sext(imm) : regs[rs]+sext(imm) | 553,715 (09) |
| 0A/0B | slti/sltiu | 0x210534/0x2105C0 | | 1,338/37 |
| 0C/0D/0E | andi/ori/xori | 0x2100A0/0x210278/0x210450 | | 5,195/144,444/36 |
| 0F | lui | 0x210478 | 3.2 | 213,930 |
| 10 | COP0 | 0x210D34 | nop | 0 |
| 11 | COP1 | 0x210D3C | 3.5 | 1,034 |
| 12/13 | COP2/3 | nop stubs | | 0 |
| 1C | MMI `mul rd,rs,rt` | 0x2112D8 | rd = rs*rt (ignores funct) | 1 |
| 20-26, 28-2B, 2E | lb lh lwl lw lbu lhu lwr sb sh swl sw swr | 0x21092C .. 0x210BA4 | **all behave as 32-bit word access** (lwl/lwr/swl/swr and lb odd); compiler emits only lw (0x23: 267,075) and sw (0x2B: 382,718) | |
| 30,32,33,34-37,3A,3B,3C,3E,3F | ll, lwc2.. | nop or NULL | | 0 |
| 31 | lwc1 | 0x210C68 | f[rt] = *(float*)(regs[rs]+sext(imm)) | 135,084 |
| 39 | swc1 | 0x210CB8 | store f[rt] bits | 134,362 |

SPECIAL (`D_002D9A58`, 44 entries, index = funct; the table overlaps the COP1 table beyond 0x2B):

| funct | MIPS | handler | uses | funct | MIPS | handler | uses |
|---|---|---|---|---|---|---|---|
| 00 | sll | 0x2102A0 | 48,117 | 18/19 | mult/multu | 0x210158/0x2101B4 | 66/0 |
| 02/03 | srl/sra | 0x210358/0x2102FC | 18/75 | 1A/1B | div/divu | 0x2100C8/0x210110 | 0 |
| 04 | sllv | 0x2102C8 | 14 | 20/21 | add/addu | 0x20FF3C/0x20FF8C | 0/859,719 |
| 06/07 | srlv/srav | 0x210380/0x210324 | 0 | 22/23 | sub/subu | 0x2103B4/0x2103E8 | 0/140 |
| 08 | jr | 0x210908 | 31,747 | 24/25/26/27 | and/or/xor/nor | 0x21006C/0x210244/0x21041C/0x210210 | 2,245/34,569/0/0 |
| 09 | jalr | 0x2108B8 | 0 | 2A/2B | slt/sltu | 0x2104EC/0x210578 | 78/0 |
| 0C/0D | syscall/break | nop | 0 | | | | |
| 10/12 | mfhi/mflo | 0x210BD8/0x210BF8 | 66 (10) | 11/13 | mthi/mtlo | 0x210C18/0x210C34 | 0 |

`addu rd,rs,rt` (and `add`): rt==0 -> `rd = regs[rs]` (move). `sub/subu`, `slt*`, logic ops use the real registers.
`mult`/`div` fill HI/LO from `D_007B47A0/D_007B4790`. The word 0 is a nop (`func_0020FF34`).
(`div` handler draft shows signed division and `%` into HI; divu handler body is identical in the draft: [M].)

### 3.5 COP1 (`func_00210D3C`, table `D_002D9B08` by funct)

If `(insn & 0xFE000000) == 0x46000000` (fmt S=0x10 / W=0x14): `table[funct](fs, ft, fd, fmt)`.
Implemented: 00 add.s (0x210ECC), 01 sub.s, 02 mul.s, 03 div.s, 05 abs.s (0x211064), 06 mov.s, 07 neg.s,
0D trunc.w.s (0x2112A0), 20 cvt.s.w (0x211130), 30 c.f/32 c.eq (0x21117C)/3C c.lt (0x211208)/3E c.le (0x211250)
set `D_007B4840`. Otherwise by `insn & 0xFFE00000`: 0x44000000 mfc1 (regs[rt]=f[fs] bits), 0x44800000 mtc1,
0x45000000 `bc1f/bc1t` (bit 16 selects; compares `D_007B4840`), 0x45800000 sets `D_007B47C0 = 0x80000000`
(thread end; never emitted). Usage in scripts: mtc1 83, bc1 119, add.s 225, sub.s 206, mul.s 86, div.s 46,
neg.s 1, trunc.w.s 117, c.eq 1, c.lt 69, c.le 49, cvt.s.w 32.

## 4. Natives [H table, M/G meanings]

Table `D_002D90F8`, 512 entries, indexes 0..511 -> address 0x2053F4.. (module in `src/system/sysnowloading.cpp` with a
wrong name; the file is the script-native library, 0x204BF8..0x20D624) and `sequence/sequence` (0x20D624+).
Only **41 are real code; 471 are `return 0` stubs** (8 bytes each) left over from stripped features. Only 41 distinct
natives occur in the 1,150 scripts (`use.json`). Calling convention: `a0` = sub-command, `a1..a3,t0,t1` args. Table columns:
use count; sub-commands seen with counts (subs.json).

| n | T / script addr | Function | Role (basis) | Uses | Main sub-commands (count) |
|---|---|---|---|---|---|
| 0 | 0x144 | 0x2053F4 | goto: `func_002113A4` sets resume address, returns 0xCCCCCCCE | 3 | 1 |
| 1 | 0x184 | 0x20541C | reset script vars (clears `m_varBufA/B` via `func_0020F1A8`) + GamMan reset | 2 | 0 |
| 2 | 0x1C4 | 0x20544C | scene/light set-up (MagSystem, MagScene) | 15 | 0 |
| 3 | 0x204 | 0x205564 | **yield one frame** (returns 0xCCCCCCCD) | 2,714 | 0 |
| 4 | 0x244 | 0x205570 | wait/sync family (jtbl 0x2FF930, 19 cases): 0 = wait a1 frames (`func_00211318`); 7/17 wait N; 1,2,3,5 wait on GamMan/actor/sound/thread conditions (returns 0xCC while pending) | 18,828 | 4 (9022), 0 (6493), 7 (2039), 17, 8, 6, 10 |
| 5 | 0x284 | 0x2058F0 | `rand() % a1` (a1==0 -> 1) | 361 | 1 |
| 6 | 0x2C4 | 0x205928 | message/text window (`TskMsgMan`, jtbl 0x2FF980): 1 show string a1; 2 with a2 frames; 3 close; 4 set; 5; 10/11 on/off; 20,21 wait | 5,538 | 1, 4, 10 |
| 7, 9 | 0x304, 0x384 | 0x205B18, 0x205B44 | message window helpers (a0==1 only) | 2,469 / 496 | 1 |
| 12 | 0x444 | 0x205B88 | scene/actor lighting, huge switch (jtbl 0x2FF9E0) | 198 | 300, 1, 402, 403, 201 |
| 14 | 0x4C4 | 0x206614 | sets debug flag `D_00725410` | 8 | 1 |
| 16 | 0x544 | 0x206640 | camera control (DogCamera, MagSceneCamera) | 14,354 | 11, 7, 10, 5, 1, 2, 21, 20 |
| 18 | 0x5C4 | 0x20694C | big GamMan/scene/trigger/vibration switch; **30 = register code base of slot a1** (in every script), 31 = no-op/exit marker, 21, 70, 7, 3, 41/42... | 3,716 | 30, 31, 21, 70 |
| 19 | 0x604 | 0x2076CC | pad input (`getStick`, right stick) | 115 | 18, 24, 11, 9 |
| 20 | 0x644 | 0x207AE8 | vector/float math (sinf, cosf, sqrtf, sceVu0 ops, rand) | 3,198 | 59 (2,503), 50 |
| 21 | 0x684 | 0x20810C | game flags/state: 1 `func_001C65E8`, 2 `func_001C6A40` (a1=0x100000 returns 0xCD), 7 **set flag bit** (`D_007B2060[a1>>5] |= 1<<(a1&31)`), 8 **clear flag bit**, 10 test `D_007A3208`, 11 get language `D_007A3210`, 12/13 set/clear GamMan sys flags, 14, 20, 21, 30/31 | 20,042 | 1, 8, 2, 10, 7 |
| 23 | 0x704 | 0x20839C | triggers/regions (`GamTrg`): a1 = pointer to a trigger record on the script stack (+0x20 flags, +0x2C slotTag, +0x30 id, +0x34 entry pointer; see `ScrBindRec`); 1-5 add, 10, 11, 30 | 15,833 | 1 (15,295), 30 |
| 26 | 0x7C4 | 0x208518 | spawn task (type 8) | 184 | 2, 1 |
| 27 | 0x804 | 0x208640 | camera/fade effects (TskCamera, GamMan, GamTrg) | 5,585 | 50 (2,705), 12, 9, 7 |
| 28 | 0x844 | 0x208B10 | screen fade/loading (func_001CB01C) 1,2,3,10,20 | 509 | 3 |
| 29 | 0x884 | 0x208B98 | scene change / load request, returns 0xCA (ends script) | 200 | 1, 10 |
| 32 | 0x944 | 0x208DC4 | **string marker**: a0=10 -> scans string a1 (<=0x200) and returns 0; the compiler emits it before each string literal use ("strings at their load") | 27,889 | 10 |
| 33 | 0x984 | 0x208E24 | actor motion (MagScene animation, `func_00131184/00131550`), 5 = set loading bar, 6/7, 10-13 spawn tasks | 8,062 | 1, 2, 7, 6 |
| 35 | 0xA04 | 0x209098 | stub (return 0) but called | 13 | 19 |
| 36 | 0xA44 | 0x2090A0 | a0==1: get argument of current thread (`func_0020F140`) | 12 | 1 |
| 38 | 0xAC4 | 0x2090E0 | game variable access (`func_001C9920(GamMan,a1,op,ptr)`): 1 set, 2, 3 get, 4, 5, 6, 10-15, 99 | 6,911 | 3 (6,437), 1, 2 |
| 39 | 0xB04 | 0x209270 | engine misc: 100 `func_001C541C`, 101 get `D_007A3294`, default `func_00144AE0(args)` (magic 0x65716473 toggles sys flag 0x4000000) | 5,742 | 101, 21, 100, 20 |
| 40 | 0xB44 | 0x209344 | **end script** (returns 0xCCCCCCCA) | 21 | 0 |
| 100 | 0x1A44 | 0x209528 | actor control (DogActor, DisplayMessage, MagScene) | 3,704 | 7, 4 |
| 106 | 0x1BC4 | 0x2098E0 | actor property: 1 set float, 2 `func_001DB1B8` | 13 | 1 |
| 110 | 0x1CC4 | 0x2099BC | **thread/hook management**: 1/30 start thread (`func_002120AC`, a1=entry ptr, a2=id), 31 kill thread (`func_00212E64`), 99 kill by id, 11 register hook (`func_00212920`), 13/14 call hook then yield, 15 call hook sync (0xC9), 2/3/4/20/21 trigger effects | 11,843 | 13 (9,762), 1, 15, 20, 21, 11, 99, 14 |
| 151 | 0x2704 | 0x209D4C | actor/object properties (position, billboard, sin/cos), huge | 33,460 | 10, 12, 40, 1, 5, 2, 13 |
| 152 | 0x2744 | 0x20A368 | object movement (double math, DisplayMessage) | 442 | 1, 2, 43, 44 |
| 155 | 0x2804 | 0x20A7D0 | actor/trigger effects | 3,674 | 4 |
| 156 | 0x2844 | 0x20ABFC | camera/scene vectors (sin/cos) | 10 | 1 |
| 200 | 0x3344 | 0x20B3C0 | text/window (TskMsgMan, DisplayMessage) | 132 | 4, 5, 3 |
| 202 | 0x33C4 | 0x20B528 | actor path/sound (sin/cos, gamsnd) | 119 | 23, 21 |
| 212 | 0x3644 | 0x20C4C8 | enemy (emy_main) spawn/control | 143 | 20, 10, 24 |
| 252 | 0x4044 | 0x20C6FC | **sound** (gamsnd 26 calls, TskSnd, atoi): BGM/SE/voice | 5,716 | 10 (3,011), 28, 29, 21, 11, 61, 80 |
| 253 | 0x4084 | 0x20D428 | stream/movie play (rxmpeg, sndman) | 478 | 5, 1 |
| 281 | 0x4784 | 0x20DF98 | per-actor command: a0 = cmd; cmd/100==2 (200/201) -> SctMap calls (`func_0020DE34`); 13, 21 (DogActor), 38, 98, 100, 101 special; others mapped by table 0x3015E0 (`func_0020DEA8`, 50 entries: cmd -> (action id, has-args)) then `func_001CBA0C(GamMan, actor, action)` | 895 | 30, 31, 5, 23, 98, 20, 25 |

Other real but unused natives: 211 (0x20BD08). Note: roles are from callees and decompiled switch bodies; the exact
meaning of each sub-command beyond the cases quoted needs reading `src/system/sysnowloading.cpp`.

## 5. Worked example (area `W001/A168/A168.ARA`, script member at file +0x70) [H]

Header words: `end=0x4574B0, code=0x6B30, data=0xC30, [0x20]=0x44F4A0, [0x24]=0x40ED30`. Code at member +0x30:

```
0030 T=8160 27BDFFF0 addiu sp,sp,-0x10        ; entry: prologue 0x27BD found at +0x30
0034 T=8164 AFBF0004 sw   ra,4(sp)
0038 T=8168 AFBE0000 sw   fp,0(sp)
003C T=816C 03A0F021 addu fp,sp,zero          ; rt==0 -> move
0040 T=8170 2404000A addiu a0,zero,10         ; sub-command 10
0044 T=8174 3C050041 lui  a1,0x41             ; a1 = R_base
0048 T=8178 24A5ED30 addiu a1,a1,-0x12D0      ; V=0x40ED30 = [0x24] -> file +0x6B30 = "[Area init] OG_GATE_F"
0058 T=8188 0C100251 jal  0x400944            ; low16(0x100251)*4 = 0x944 -> n=(0x944-0x144)>>6 = 32 string marker
005C         00004821 addu t1,zero,zero       ; delay slot; native returns 0 -> continue at 0x60
0060         2404001E addiu a0,zero,30        ; sub 30
0064         24050002 addiu a1,zero,2         ; kind 2 (area)
0068/006C    lui a2,0x41 ; addiu a2,a2,-0x7EA0 ; V = 0x408160 = code start: slotBase[2]
0078 jal 0x4005C4 -> T=0x5C4 -> n=18 (func_0020694C) sets D_007B2048[2]
0080 jal 0x40E938 -> low16 -> T=0xE938 (> 0x815F) -> pc = codeBase + 0xE938-0x8160 = file +0x6808: a script function (prologue 0x27BD checked)
0088 addu sp,fp,zero ; lw ra ; lw fp ; 0094 jr ra ; 0098 addiu sp,sp,0x10   ; return
```

Later in the same script: `sw 0x86800001, 0x2C($fp)`, `sw 0x84000002, 0x30($fp)`, `sw <lui 0x41 ptr>, 0x34($fp)`,
`a0=1, a1=$fp, jal 0x400704` = native 23 sub 1: registers a trigger whose slotTag 0x86800001 (kind 2) and entry function
pointer are in the record. `a0=1,a1=0x41xxxx ptr,a2=0x84000015,jal 0x401CC4`: native 110 sub 1 starts area thread id 0x84000015.

## 6. Notes for `tools/seqdis.py`

1. Read the RPK, find the member starting `ELFR101` (ARA: N+2, GRB: 4, WRD: 0). Header above.
2. Disassemble `[0x30, [0x14])` as MIPS (rabbitizer works). Address column `V = 0x408130 + off`.
3. Print `jal` as native `n=(T-0x144)>>6` with the table in section 4 when `T = (insn&0xFFFF)*4 <= 0x815F`, else `func_<T+0x400000 - (0x8160-0x408160)>` = code offset `T-0x8130`.
4. Resolve `lui 0x41/0x45(+0x42/0x46)` + `addiu/ori/lw/sw` into script addresses: data (V >= [0x24]) -> string/bytes at file `V-[0x24]+[0x14]`; code (V < [0x24]) -> function.
5. Track `a0` constant before each native jal for the sub-command (see `subs.py`).
6. Strings: native 32 (a0=10) marks every string load; data part also holds floats (`lwc1 x($gp)`, gp = file offset `[0x14]+[0x18]+[0x0C]+0x8000` relative).
7. Mind the VM quirks: `beq` with rs=$zero is unconditional; `addu` with rt=0 is a move; byte/half ops are word ops.

## 7. Open questions

* `[0x1C]` and `[0x0C]` semantics (formula for `$gp` is known, meaning is guesses).
* Sub-command meanings inside natives 12, 18, 27, 100, 151, 152, 155, 252, 281 (asm only or NON_MATCHING) and the exact stub list needs a per-case reading.
* Native 18 sub 31, native 35 (stub but called 13 times).
* What `D_007B4920` register slots (8 snapshots, flag 0x80) are used for beyond saving regs across hooks.
* WRD members 1 to 5 identification; area node table (members N+3) readers.
* Return code 0xCCCCCCCE as `pc` (returns T itself; native 0 only): exact resume semantics.
* `func_00210CFC` (op 0x3D) loads a float although `sdc1`-like: unused, ignored.
