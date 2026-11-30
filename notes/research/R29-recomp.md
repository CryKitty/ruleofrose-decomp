# R29: what rule-of-rose-recomp knows (checked 2026-11-29)

Source: https://github.com/ptfpinho23/rule-of-rose-recomp (MIT, (c) 2026 Pedro Pinho), files read:
recomp/NOTES.md, recomp/games.py, docs/STATUS.md, recomp/docs/rxsnddrv.md, recomp/rt/*.c (headers/comments),
README.md. Names, addresses and facts only; no code copied. Our addresses were found with a scratch
script (outside the repo) that reuses `tools/map_pal_names.py` (masked 10-word windows, extended to 80
words to separate twins) against `disc/pal/SLES_542.18`; every row below is a unique match. Evidence
level "masked code" = identical instructions with address fields masked.

PAL -> USA is not one constant delta: 0 in `bed/*` (0x101xxx), 0x1F28 in rx, 0x1F40 in some mw/i3d,
0x1390 / 0x87C etc. elsewhere. Always map per function.

## 1. Game addresses the project names

### 1a. Non-sound (PAL address -> our address)

| Their description | PAL | Ours | Our symbol / file | Note |
|---|---|---|---|---|
| Camera builder `(renderer, frustum, world-to-view)`, 9 call sites, hooked by wide.c | 0x228B80 | 0x226C58 | `func_00226C58`, mw/i3d (they also give USA 0x226C58) | callers in src/unk/EffMan.cpp, mnuBase.cpp. Frustum floats: [0] near [1] far [2] left [3] right [4] bottom [5] top, [6..7] depth range, [8..11] viewport 0,511,0,447, [12..13] XYOFFSET 1792,1824. Renderer + 0x12128 = VU1 clip factor (same in USA) |
| VU1 micro-program upload (builds one REF tag from two lui/addiu constants) | 0x221000 | 0x21F0D8 | `func_0021F0D8`, mw/i3d (they give USA 0x21F0D8) | constants PAL 0x2932B0 / 0x2967FF, USA 0x2912B0 / 0x2947FF = start / end of the 29 MPG blocks in `.vutext`; 0x354 quadwords |
| Guard-band floats (x limits) used by the camera builder | 0x32A5E4 / 0x32A5E8 | 0x3035D4 (/ +4) | rodata of mw/i3d (0x301E78..0x303CB0); no symbol yet | `lui/addiu` pair at PAL 0x228BD8, USA 0x226CB0 (inside func_00226C58) |
| 4:3 aspect `lui at,0x3f40` | 0x13BF70 | 0x13BD7C | inside `func_0013BCC0__8MagSceneP7I3dDrawP10sceGsDBuffi`+0xBC, mag/magscenerender | the 4:3 constant of the 3D projection set-up |
| 2D screen-pixel -> view-plane code (256.0/224.0/448.0 literals) | 0x193B70, 0x193B9C-0x193C7C, 0x194040-0x194060, 0x196BE0-0x196C0C | 0x1932F4 (in func_00193258), 0x193320, 0x1937C4 (func_001937C0), 0x1962CC (in MnuMap vfunc_06) | unk/mnuBase, unk/MnuPBook | candidates for `--wide` relevant 2D placement code in the port |
| Time-slicing scheduler (alarm-driven) | 0x24C5A0 | 0x24A678 | `func_0024A678`, rx/rxthsys | likely the rxTh thread scheduler tick; unnamed here |
| Per-frame pad read (button word + 4 stick bytes) | 0x101CCC | 0x101CCC | `update__6BedPad`, bed/bedpad | already named |
| Pad actuator (vibration) caller | 0x101B50 | 0x101B50 | `vibrate__6BedPadii` | |
| libpad2 open (port 0/1, slot 0) | 0x101BCC | 0x101BCC | `open__6BedPadi` | |
| Stick axis conversion: right X/Y, left X/Y | 0x101E64 / 0x101EEC / 0x101F74 / 0x101FFC | same | `getRightX/RightY/LeftX/LeftY__C6BedPad` | byte<96 -> (b-96)/96, byte>160 -> (b-160)/95, else 0 |
| Movement vector from D-pad/left stick (stick beyond +-0.7 also sets D-pad bit) | 0x102188 | 0x102188 | `updateStick__6BedPad` | |
| "Right stick is read at ..." (they did not investigate) | 0x1B2620 | 0x1B1290 | inside `func_001B113C`+0x154, unk/001A6830 | window match, mid-function |
| same | 0x209268 | 0x207A78 | inside `func_002076CC`+0x3AC, system/sysnowloading | window match, mid-function |
| Kernel-mode register writes via ERL/ERET trick | 0x269C90 | 0x267D50 | `SetT2`, sdk/libkernl | already SDK |
| IOP interrupt handler 0x80000011 | 0x263CB8 | 0x261D78 | `_sceFs_Rcv_Intr`, sdk/libkernl | |
| libdbc range 0x26BEC8-0x26D0F0 | | 0x269F88-0x26B1B0 | sdk/libdbc | `sceDbcGetModVersion` first; 0x26BFD0 = in `sceDbcInit`+0xB0 (requires `(v>>4)==0x31`); 0x26C208 (unused fno 0x80001305) = `sceDbcGetIopDmabuff`; 0x26C4F8 -> in `func_0026A588`; 0x26CCC0 (SendData2, no-wait, two servers) = `sceDbcSendData2`; 0x26CE70 = `func_0026AF30` (ReceiveData, result at [8332]) |
| libpad2 0x26D118-0x26DB3C | | 0x26B1D8.. | sdk/libpad2 (`scePad2Init`), `scePad2Read` 0x26D320->0x26B3E0, `scePad2GetState` 0x26D4C8->0x26B588, `scePad2GetSide` 0x26D7B8->0x26B878 | |
| Actuator packet builder (called by game at 0x101B50) | 0x26DA50 | 0x26BB10 | `sceVibSetActParam`, sdk/libvib | |

Other facts, not addresses: USA vs PAL are the same program; the VU1 micro program (16 KiB, 29 MPG blocks,
1668 instructions) is byte-identical; all ten IOP modules on both discs, RXSNDDRV.IRX included, are
byte-identical; USA draws 30 pictures/s (PAL 25), CRT mode 2 vs 3; USA `.text` 0x100000+0x180E88,
`.vutext` 0x291230, `.data` 0x295F00, `.rodata` 0x2E5300, `.bss` 0x308100 (matches our map). The "kernel.c:681
< 0x297eb8" threshold is the PAL `.data` start minus a bit; nothing for us.

Facts about the game worth keeping (port stage): the game has no `.eh_frame`; the 3D path is one VU1
command interpreter (MSCAL 0x08 = run list at TOP, 0x40 = one command; command quadword x = handler
address/8; 0x190 loads globals 0x3D2..0x3FF; 0x11 sends n quadwords to the GS; 0x3DC/0x3DE draw indexed
primitives; 0x0A ends). Object block = (0x190, 0x3E1, 0x3D2) + 15 rows; camera block = (0x190, 0x3EC, 0x3E2) + 10 rows.
Our `mw/i3d` is the game-side generator of that stream, so a PC port that replaces mw/i3d needs this
format only if it keeps the VU1 path.

### 1b. Sound library ("rxsnd", PAL 0x239CF8-0x241E80) -> ours, with what we have

All matched by masked code, unique. Our files are rx/sndsys .. rx/rpcclient (config/splits.tsv,
0x237D00-0x23FF58).

| Their name / role | PAL | Ours | Our symbol now | file |
|---|---|---|---|---|
| rxsnd start / lib start | 0x239CF8 | 0x237DD0 | rxSndSysInit | rx/sndsys |
| per-frame poll (flush; queue 114,131,179,163; flush; dispatch to the 4 consumers) | 0x239DD8 | 0x237EB0 | func_00237EB0 | rx/sndsys |
| output-mode sender (cmd 48 code 2) | 0x239EB8 | 0x237F90 | rxSndSetOutputMode | rx/sndsys |
| IOP alloc wrapper (cmd 32) | 0x23A4E0 | 0x2385B8 | rxSndIopMallocDirect | rx/sndiop |
| iop_write (SIF DMA + bounce buffer + cmd 35) | 0x23A6E0 | 0x2387B8 | func_002387B8 | rx/sndiop |
| lib init (two 32-byte bounce buffers) | 0x23AC50 | 0x238D28 | func_00238D28 | rx/sndiop |
| SPU transfer type 3 (XVAB body) | 0x23B048 | 0x239120 | rxSndSpuWrite | rx/sndspu |
| poll cmd 65 | 0x23B1B0 | 0x239288 | rxSndSpuSync | rx/sndspu |
| SPU heap | 0x23B2A8.. | 0x239380.. | func_00239380 ... | rx/sndspu |
| reverb type / depth (queued cmd 50) | 0x23BD80 / 0x23BE20 | 0x239E58 / 0x239EF8 | rxSndReverbSetTypeCore / DepthCore | rx/sndreverb |
| XVAB open | 0x23C0E0 | 0x23A1B8 | func_0023A1B8 | rx/sndformat |
| XVAB close | 0x23C4D0 | 0x23A5A8 | rxSndXVabClose | rx/sndformat |
| XVAB wait (cmd 65 poll) | 0x23C648 | 0x23A720 | rxSndXVabOpenSync | rx/sndformat |
| BGM play (no caller in game) | 0x23C990 | 0x23AA68 | func_0023AA68 | rx/sndformat (see 2c: probably XSeqOpen) |
| BGM status consumer | 0x23DB00 | 0x23BBD8 | func_0023BBD8 | rx/sndbgm |
| SE play / slot allocation | 0x23DD90 | 0x23BE68 | rxSndSePlay | rx/sndse |
| SE stop / state / free list / status consumer | 0x23E020 / 0x23E150 / 0x23E838 / 0x23E8A0 | 0x23C0F8 / 0x23C228 / 0x23C910 / 0x23C978 | rxSndSeStop / rxSndSeGetStatus / func_0023C910 / _SndSeProc | rx/sndse |
| cmd 180 wrapper (driver has no case) | 0x23EB90 | 0x23CC68 | func_0023CC68 | rx/sndpcm |
| PCM open / end / status consumer | 0x23EBD0 / 0x23F830 / 0x23F8C8 | 0x23CCA8 / 0x23D908 / 0x23D9A0 | rxSndPcmOpen / func_0023D908 / _SndPcmProc | rx/sndpcm |
| ADPCM open entry / open / write / write-term / position callbacks / status consumer | 0x23FBF0 / 0x23FC30 / 0x240180 / 0x240A50 / 0x240C38 / 0x241610 | 0x23DCC8 / 0x23DD08 / 0x23E258 / 0x23EB28 / 0x23ED10 / 0x23F6E8 | func_0023DCC8 / func_0023DD08 / func_0023E258 / func_0023EB28 / func_0023ED10 / func_0023F6E8 | rx/sndadpcm |
| RPC end callback / call / bind loop / `rxsnd_cmd` / queue / out ptr / in ptr / commit / flush | 0x2419F0 / 0x241A20 / 0x241AE8 / 0x241B40 / 0x241CD0 / 0x241D68 / 0x241D80 / 0x241D98 / 0x241DE0 | 0x23FAC8 / 0x23FAF8 / 0x23FBC0 / 0x23FC18 / 0x23FDA8 / 0x23FE40 / 0x23FE58 / 0x23FE70 / 0x23FEB8 | func_0023FAC8 / func_0023FAF8 / _SndRpcInit / _SndRpcCall / _SndRpcPacketOpen / func_0023FE40 / func_0023FE58 / func_0023FE70 / _SndRpcPacketFlush | rx/rpcclient |
| Game callers: ADPCM stream open (rate 48000, 4 KiB IOP ring/ch) | 0x180A28 | 0x180358 (in func_00180230+0x128) | | snd/sndman |
| XVAB open from the game | 0x18110C | 0x180A3C (in func_001809D8+0x64) | | snd/rxmpeg |
| SE finished poll (`state(id)&4`) then stop(id,release) | 0x181614 | 0x180F44 | func_00180F44 | snd/rxmpeg |
| config code 2 caller (stereo/mono) | 0x1CB110 | 0x1C9DE8 (in func_001C9C1C+0x1CC) | | game/gamman |

RAM data (PAL -> ours, by usage): client data 0x7F4200 -> D_007CA300; queue 0x7F4240 -> D_007CA340; out
buffer 0x7F5240 -> D_007CB340; per-thread send buffers 0x7F3200 + 0x400*i -> D_007C9300; recv 0x7F3A00 ->
D_007C9B00; queue position / out position / semaphore -> D_002DB9C4 / D_002DB9C8 / D_002DB9C0; SE gInfo ->
D_007BBED0; PCM gInfo -> D_007BC400; ADPCM gInfo -> D_007BEFC0; sndsys gInfo -> D_007B5AC0; current EE thread
index (0/1) -> D_002DB638 (their `[0x2f1328]`).

## 2. RXSNDDRV protocol

### 2a. As their runtime implements it (docs/rxsnddrv.md, iop_rxsnd.c; verified-by-reading tags in their doc)

Transport. SIF RPC server id 0xD000 (priority 12 thread in the IRX). Handler: `result = dispatch(fno, out,
in)`; reply = `{ s32 result; u8 out[] }`. EE side `rxsnd_cmd(cmd, out_ptr, out_size, in_ptr, in_size)`: copies the
args into a per-thread 0x400-byte send buffer (thread index 0 or 1), `sceSifCallRpc` no-wait with send size
`(in+63)&~63`, receive size `(out+67)&~63`, spins on `sceSifCheckStatRpc`, copies out from recv+4, returns word 0.
Bind loops until success.

Batching (command 512): the EE appends records `{u32 cmd; u32 out_size; u32 in_size; u8 in[]}`
(byte-packed, sizes multiple of 4) to a 4096-byte queue (flush if `pos+in+12>4096` or `out_pos+out>4096`),
terminated by a zero header; the driver runs them in order, discards per-command results, returns 0; the out of
record n lands at recv+4+sum(previous out sizes) (EE out_pos starts at 4). Per frame the EE polls: flush;
queue 114 (BGM status, out 260), 131 (SE status, 260), 179 (PCM status, 388), 163 (ADPCM status, 772); flush;
no IOP->EE notification exists (driver imports no `sceSifSendCmd`). A "set" request takes effect at the next
driver vblank tick (double-buffered requests). Data to IOP RAM uses plain `sceSifSetDma`, EE<->SPU through
cmd 64 types 3/4 (`sceSifGetOtherData` / `sceSifSetDma` inside the driver).

Command table (`in`: bN = u8 at offset N, hN = s16, wN = u32; "Q" = queued, "D" = direct, "-" = never sent by
this game). All of it also holds for our USA binary (identical IRX).

| cmd | name | in | result / out | EE use |
|---|---|---|---|---|
| 16/17/18 | start / stop worker / version | - | 1/0, flag, u16 | 17 D (shutdown) |
| 32 | AllocSysMemory | w0 flags(0), w4 size(rounded to 64), w8 addr | IOP addr or 0 | D |
| 33 | FreeSysMemory | w0 addr | 0 | D |
| 34 | memory query | w0 0/1/2 | value | - |
| 35 | IOP memmove | w0 dst, w4 src, w8 size | 0 | D |
| 48 | driver config | w0 code, w4 value; 0 debug mask(7), 1 video rate(60), 2 stereo(1)/mono, 3-5 digital out | 0 | D, code 2 only |
| 49 | core settings | w0 core, w4 sub, +8 value; sub 0 MMIX mask (init 0xFCC), sub 1 master vol {s16 L,R} | 0 | wrappers only |
| 50 | effect | w0 core, w4 sub (0 type 0..9, 1 EEA, 2 depth {h8 L,h10 R}, 3 feedback, 4 delay) , +8 value | 0 | Q (type, depth) |
| 64 | queue SPU transfer | b0 type (1 IOP->SPU, 2 SPU->IOP, 3 EE->SPU, 4 SPU->EE, 5 zero fill), w4 a, w8 b, w12 size | transfer id or -1 | D, type 3 only |
| 65 | transfer busy | w0 id | 1/0 | D |
| 80 / 81 | XVAB open / close | w0 id(-1 = first free), w4 IOP header addr, w8 SPU body addr / w0 id | id or -1 / 1 busy, 0 closed | D |
| 96/97/99 | XSEQ open/close/bank | | | - (dead) |
| 112-116 | BGM play / control / status / channel / track | status out 260 | | - except 114 Q status (game never starts BGM) |
| 128 / 129 | SE play / SE play single note | b0 slot (0..63, chosen by EE), b1 XVAB id, b2 group (129: program), b3 index (129: key) | 1 or 0 if slot busy | Q (128) |
| 130 | SE slot control | w0 slot, w4 code, +8 value; 0 stop (1 release / else cut), 1 pause, 2 effect send, 3 volume {h8 L,h10 R; 128 unity}, 4 pitch scale (4096 = 1.0), 5 unused, 6-10 single-note channel params, 11 voice group, 12 owner | 0 | Q |
| 131 | SE status | - | out 260: `out[4i]=slot, out[4i+1]=flags (1 alloc, 2 active, 8 paused)`, `u32 out[256]=count` | Q every frame |
| 144-147 | voice status/control (48 voices) | | | - |
| 160 | ADPCM stream open | b0 slot(0..47, EE-chosen), b2 channels, h4 priority(-1), h6 pitch = rate*4096/48000, w8 IOP ring size/ch, w12 SPU ring size/ch, +16 {u32 iop_buf; u32 spu_buf} per channel | 1 ok / 0 busy | Q |
| 161 | ADPCM data added | b0 slot, b1 end flag, w4 bytes (multiple of 64) | bytes | Q |
| 162 | ADPCM slot control | w0 slot, w4 code (0 close, 1 pause, 2 effect, 3 volume, 4 pitch, 6 voice group, 7 owner), +8 value | 0 | Q |
| 163 | ADPCM status | - | out 772: 16-byte records `{b0 slot, b1 flags(1 open,2 playing,4 finished,8 paused), w4 IOP ring free bytes, w8 played hi, w12 played lo}` + `u32 out[768]=count`; finished = 0xFFFFFFFF | Q every frame |
| 164 | ADPCM channel control | h0 slot, h2 channel, w4 code (3 volume, 5 preferred voice), +8 | 0 | Q |
| 176-179 | PCM stream open / blocks / control / status | status out 388 (12-byte records) | | only 179 Q (stream open never called) |
| 180 | not in this driver | w0 | ignored | wrapper exists |
| 512 | batch | records | 0 | flush |

Data formats worth knowing: XVAB (`/DATA/SND/XV/*.SE`, 34 files, version 0x101): 'XVAB', u32 version, u32 header
size H, chunks `{tag, size, data}` HEAD, TGIF, TGPG, TGSP, SEIF, SEGP, SERQ, SESQ, VELT, PANT, LFOT, then raw SPU
ADPCM body at align16(H); TGSP tone = 36 bytes (flags, priority, group, key range, root, ADSR1/2 at +16/+18,
sample offset +20 ...). SE sequence byte-code: 1097 of 1111 SEs are `[note on, end]`. Streams
(`/DATA/SND/XWS/*.STR`) are headerless stereo-interleaved 16-byte-block SPU ADPCM at 48 kHz, 4 KiB IOP ring per
channel; the EE sets loop flag 3 on the block at the SPU-ring end and a flag-1 block at end of stream. Voices
end only through ENVX == 0 for 9 ticks. The EE side picks SPU addresses itself (heap 0x5010-0x1C0000, first fit,
64-byte blocks). BGM/XSEQ and PCM streaming are dead code in this game.

### 2b. Their open questions (not answered): reverb implemented in neither driver nor runtime (a type and depth are
selected), config codes 3-5 / SPDIF values, LFO tone bytes, version >= 0x200 chunks.

### 2c. Mapping to our rx/ code: confirmed commands and proposed names

Command numbers found in our asm (`addiu $a0,$zero,N` before `_SndRpcPacketOpen/_SndRpcCall`) agree with
their table everywhere: sndsys 0x11,0x30,0x31,0x72/0x83/0xB3/0xA3 (in the per-frame poll),0x90-0x93; sndiop
0x20-0x23; sndspu 0x40/0x41; sndformat 0x50,0x51,0x60,0x61,0x63; sndbgm 0x70-0x74; sndse 0x80,0x81,0x82;
sndadpcm 0xA0-0xA4; sndpcm 0xB0-0xB2,0xB4; sndreverb 0x32. Already-named functions (donor-popolo / Arc 2002
names) are therefore consistent with the wire protocol (e.g. `rxSndSePlay` = cmd 128 with args
(xvabId, group, index, volL, volR, keep); `rxSndSePlayNote` = 129; `_SndRpcCall`/`_SndRpcPacketOpen`/`Flush`
= rxsnd_cmd / queue / flush).

Names proposed for still-unnamed functions (Arc 2002 `.mdebug` names from R25 Appendix A, same file order,
sizes within ~10 %, plus the protocol). Confidence: H = size + order + wire evidence, M = order + size.

| Ours | Proposed name | Evidence | Conf |
|---|---|---|---|
| 0x237EB0 | `rxSndProc` | Arc size 224 = 0xE0 exact; it is the per-frame poll: flush, queue 114/131/179/163, flush, then `func_0023BBD8`, `_SndSeProc`, `_SndPcmProc`, `func_0023F6E8` consume the four blocks; called from src/snd/sndman.cpp:80 | H |
| 0x238038 | `rxSndGetDebugMode` | returns the debug mask tested with `&1/&2/&4` before every `printf`; Arc 12 | H |
| 0x238120 | `rxSndSetCoreVolume`-like (cmd 49 sub 1 {core, L, R}); name `SndSysSetCoreMasterVolume(core, volL, volR)` | writes cmd 49: w0 core, w4 = 1, h8/h10 volumes | H (function), name M |
| 0x238268 | `rxSndChangeThread` | clamps its argument to 0/1 into D_002DB638, the EE thread index used by `_SndRpcCall` (0x23FC18 selects the 0x400-byte send/recv buffer from it) | H |
| 0x238478 / 4A8 / 4B0 | `_SndSysInit` / `_SndSysTerm` / `_SndSysProc` | Init stores defaults {u8 debug=7, u8 stereo=1, u8 rate=60, s16 masterL=128, masterR=128} = the driver config defaults; Term/Proc are empty (Arc 48/8/8) | H |
| 0x2384B8 / 4C8 / 4D8 / 4E8 / 4F8 | `_SndSysGetCurrentThread` / `_SndSysGetMasterVolumeL` / `...R` / `_SndGetZeroBuffer` / `_SndDummy` | Arc 12/12/12/12/8; 4F8 is the empty delay call in the bind loop | H |
| 0x238500 / 0x238510 | `rxSndSetHook` / call hook (thread-change callback) | store / call of a function pointer D_002DB958; Arc `ThreadChangeCallback` (rxsnd.c) is the other side | M |
| 0x2386E0 / 700 / 720 | `rxSndIopSetMallocFunc` / `SetMallocRFunc` / `SetFreeFunc` | store a pointer (default `rxSndIopMallocDirect`) in D_002DB95C.. | H |
| 0x238740 / 768 / 790 | `rxSndIopMalloc` / `rxSndIopMallocR` / `rxSndIopFree` | `jalr` through that pointer; called from AdpcmOpen to allocate the IOP ring | H |
| 0x2387B8 / 0x2389C8 | `rxSndIopWrite` / `rxSndIopRead` (hook-less bodies) | 0x2387B8 = their `iop_write`: aligned = one `sceSifSetDma` (0x25DCA0) + `sceSifDmaStat` (0x25DC80) loop, else bounce buffers + cmd 35 | M |
| 0x238D28 / 0x238D78 | `_SndIopInit` / `_SndIopTerm` | PAL 0x23AC50 allocates the two 32-byte bounce buffers (seen as the two boot allocations) | H |
| 0x238FF0 / 010 / 030 | `rxSndSpuMallocDirect` / `MallocRDirect` / `FreeDirect` | thin calls into the heap (func_002394E0 / func_002398F8) | H |
| 0x239048 / 068 / 088 | `rxSndSpuSetMallocFunc` / `SetMallocRFunc` / `SetFreeFunc` | pointer stores (D_002DB968..) | H |
| 0x2390A8 / 0D0 / 0F8 | `rxSndSpuMalloc` / `MallocR` / `Free` | `jalr` through the pointer; used by AdpcmOpen for the SPU ring | H |
| 0x239320 / 0x239330 | `rxSndSpuGetFreeSize` / `GetRunFreeSize` | Arc 12 / 76 | M |
| 0x239380 / 0x2394A0 | `_SndSpuInit` / `_SndSpuTerm` | Arc 288 / 8; PAL 0x23B2A8 = SPU heap start | M |
| 0x2394E0 / 0x2398F8 / 0x239AF8 / 0x239BE8 / 0x239C10 | `HeapMalloc` / `HeapFree` / `HeapFreeBlock` / `HeapSlotAlloc` / `HeapSlotFree` (static) | Arc 1068 / 536 / 276 / 40 / 32 vs ours 0x418 / 0x1FC / 0xEC / 0x28 / 0x20 | M |
| 0x23A080 / 0x23A100 / 0x23A138 | `rxSndReverbSetType` / `SetFeedback` / `SetDelayTime` | order Arc (SetType, SetDepth, SetFeedback, SetDelayTime) with `rxSndReverbSetDepth` 0x23A0B8 already named; the Core variants send cmd 50 sub 0/2/3/4; called from game/gamsnd.cpp:1256 | M |
| 0x23A170 / 0x23A178 | `_SndReverbInit` / `_SndReverbTerm` | Arc 36 / 8 | L |
| 0x23A1B8 | `rxSndXVabOpen` | cmd 80, PAL doc: pick slot, check 'XVAB', cmd 32 + `iop_write` of the header, cmd 80, cmd 64 type 3 for the body; Arc size 1040 vs 0x3EC = 1004 | H |
| 0x23A910 / 918 | `rxSndXVabGetHeaderPtr` / `GetHeaderSize` | Arc 8 / 28 | M |
| 0x23AA68 | `rxSndXSeqOpen` | cmd 0x60, Arc 788 vs 0x2F8 = 760; dead code in the game | H |
| 0x23B000 / 018..030 | `rxSndXSeqGetSize` / `_SndFormatInit` / `_SndFormatTerm` / `RiffGetType` / `RiffGetVersion` | Arc 28 / 8 / 8 / 8 / 8 | M |
| 0x23B238 / 2D0 / 3B8 | `rxSndBgmSetMasterVolume` / `rxSndBgmPlay` (cmd 0x70) / `rxSndBgmStop` (cmd 0x71 code 0) | | H |
| 0x23B4E8 / 5B0 / 628 / 6E8 | `rxSndBgmPause` / `rxSndBgmGetStatus` / `rxSndBgmSetChannelVolume` (cmd 0x73) / `rxSndBgmSetTrackVolume` (cmd 0x74) | Arc 196 / 60 / 192 / 192 | H |
| 0x23B7A8 / 840 / 990 / A38 | `rxSndBgmSetReverb` / `SetVolume` / `SetPitch` / `SetSpeed` | cmd 0x71 codes 2/3/4/5 | H |
| 0x23BB78 / BD0 / BBD8 / BD50 / BD60 | `_SndBgmInit` / `_SndBgmTerm` / `_SndBgmProc` / `_SndBgmGetMasterVolumeL` / `R` | Arc 88 / 8 / 368 / 12 / 12; BBD8 = PAL 0x23DB00, the BGM status consumer | H |
| 0x23C910 / 970 / CAE8 / CAF8 | `_SndSeInit` / `_SndSeTerm` / `_SndSeGetMasterVolumeL` / `R` | Arc 88 / 8 / 12 / 12; C910 builds the 64-node free list (see layout below) | H |
| 0x23CBA0 | `rxSndPcmSetMasterReverb` | cmd 49 sub 0, MMIX mask 0xFCC, 0xFFC when the flag is set; Arc 92 | M |
| 0x23CBF8 | PCM core-1 output setup (cmd 49 sub 2; no-op in the driver) | | L |
| 0x23CC68 | `rxSndPcmSetUnknown180` (cmd 0xB4, the case the driver lacks) | | H (function) |
| 0x23D908 / D998 | `_SndPcmInit` / `_SndPcmTerm` | init builds 256+32 nodes (0x14 / 0x3C bytes) | M |
| 0x23DBD0 | `rxSndAdpcmSetMasterVolume` | called from game/gamsnd.cpp:2055 next to `rxSndSetMasterVolume` (1976) and `rxSndSeSetMasterVolume` (2016); 0x98 like the SE one | H |
| 0x23DCC8 / DCE8 / DD08 | `rxSndAdpcmOpen` / `rxSndAdpcmOpenPriority` / `AdpcmOpen` (static) | DCC8 shifts the two KiB sizes and jumps with priority -1; DD08 builds the cmd 160 packet (slot byte, channels, priority, pitch = rate*4096/48000 with 0xBB80, ring sizes, per-channel buffers) | H |
| 0x23E020 | `rxSndAdpcmClose` | cmd 162 code 0 | H |
| 0x23E158 / 1A0 / 240 / 258 / EB10 / EB28 | `rxSndAdpcmGetStatus` / `AdpcmGetFreeSize`+`rxSndAdpcmGetFreeSize` region / `rxSndAdpcmWrite` / `AdpcmWrite` (static, cmd 161, 0x8B8 bytes) / `rxSndAdpcmWrite`? / `rxSndAdpcmWriteTerm` | 0x23E258 = PAL 0x240180 (chunks <=16384, clears flag bytes, loop flag 3, cmd 161); 0x23EB28 = PAL 0x240A50 (pad to 64, extra flag-1 block, cmd 161 with end flag) | H for 258/EB28, M others |
| 0x23ED10 | `rxSndAdpcmRegistCallback` | PAL 0x240C38, position callbacks | H |
| 0x23EE68 / EB0 | `rxSndAdpcmSetData` / `GetData` | Arc 56 / 56 | M |
| 0x23EEF8 / EF98 / F038 / F310 / F3C0 | `rxSndAdpcmPause` / `SetReverb` / `SetVolume` / `SetPitch` / `SetVoice` | cmd 162 codes 1 / 2 / 3 / 4 and cmd 164 code 5 | H |
| 0x23F1D8 | `rxSndAdpcmSetChannelVolume` | cmd 164 code 3 | M |
| 0x23F470 / 538 | `rxSndAdpcmSetAllocGroup` / `SetVoiceGroup` | cmd 162 codes 7 / 6 | M |
| 0x23F648 / 6E0 / 6E8 / 940 / 950 | `_SndAdpcmInit` / `_SndAdpcmTerm` / `_SndAdpcmProc` / `GetMasterVolumeL` / `R` | Arc 140 / 8 / 604 / 12 / 12; 0x23F6E8 = PAL 0x241610 | H |
| 0x23F960 | `RpcCreateSema` (static) | memset a 0x18 struct, CreateSema | M |
| 0x23F9B0 | `RpcOpen` (static) | bind loop for id 0xD000, FlushCache, creates the semaphore | H |
| 0x23FAA8 | `RpcClose` (static, DeleteSema) | | H |
| 0x23FAC8 / FAF8 | `RpcCallFinishedCallback` (iSignalSema) / `RpcCall` (static; WaitSema, `sceSifCallRpc` mode 1, spin on CheckStat) | | H |
| 0x23FBF8 | `_SndRpcTerm` | calls RpcClose(&client) | H |

Struct layouts that follow from our asm plus their protocol (to put in a future `include/rx/rxsnd.h`; offsets
from our code, the proposals are for member names):

* `SndSeSlot` (0x14 bytes x 64 at D_007BBED0): `+0 SndSeSlot *next` (free/active list link), `+4 int id`,
  `+8 u32 flags` (1 allocated, 2 active, 4 finished (set by the status consumer when the driver flag 2 clears), 8 paused), `+0xC int keep` (6th arg of rxSndSePlay; 0 = auto-stop by `_SndSeProc`),
  `+0x10 s16 volL`, `+0x12 s16 volR`. After the array: `+0x500 active list head`, `+0x504 list tail/aux`, `+0x508 free list head`,
  `+0x50C s16 masterVolL`, `+0x50E s16 masterVolR` (default 128), `+0x510 defaultAllocGroup`, `+0x514 defaultVoiceGroup` (-1). Free list is LIFO from slot 0..63 so the first id handed out is 63 as their doc says.
* Cmd 128 packet `SndSePlayPacket { u8 slot; u8 xvab; u8 group; u8 index; }` (rxSndSePlay writes `sb a2,3`, `a0 -> 1`, `a1 -> 2`, slot -> 0).
* Cmd 131 status block `SndSeStatus { struct { u8 slot, flags; u8 pad[2]; } e[64]; u32 count /* at +0x100 */; }` (260 bytes).
* Cmd 160 packet `SndAdpcmOpenPacket { u8 slot; u8 pad; u8 channels; u8 pad; s16 priority; s16 pitch; u32 iopSize; u32 spuSize; struct { u32 iopBuf; u32 spuBuf; } ch[]; }`.
* `SndAdpcmSlot` (>= 0x4C bytes at D_007BEFC0): `+0 next`, `+4 mode/id (arg 0 of open)`, `+8 u8 slot`, `+9 u8 open`, `+0xA u8 ownsBuffers (1 IOP, 2 SPU)`,
  `+0xC u8 channels`, `+0x14/0x16 s16 volL/volR` (128), `+0x18 iopBuf`, `+0x1C iopSize`, `+0x2C spuBuf`, `+0x30 spuSize`, active list at +0x2308, free list at +0x2310; per-slot callback list heads at +0x2318/+0x231C.
* RPC client: `D_007CA300` is a `sceSifClientData` (0x40 bytes, same as `RXSysRpcClientData` in R25); queue buffer 0x1000 bytes at D_007CA340 with 12-byte headers `{cmd, out_size, in_size}`; out buffer 0x1000 at D_007CB340; positions in D_002DB9C4/C8.
* `SndSysInfo` (D_007B5AC0): `u8 debugMask(7); u8 stereo(1); u8 videoRate(60); u8 pad; s16 masterVolL; s16 masterVolR (128,128)` (rest: digital-out bits 3..5, unread here).

Apply route: names above (H and M) can go in `config/symbol_addrs_manual.txt` with reason "R29 protocol + Arc order"; the types belong in an
`include/rx/rxsnd.h` with R25's draft. Callers in src/: `rxSndSe*`/`rxSndSetMasterVolume` in snd/rxmpeg.cpp and game/gamsnd.cpp already use the
right signatures except that `rxSndSePlay`' arguments are (xvab, group, index, volL, volR, keep) (rxmpeg.cpp:398 passes `...,1`), `rxSndSePause(h, flag, ?)`
sends cmd 130 code 1 and `rxSndSeStop(h, release)` code 0 with 1 release / else cut; `X_func_0023DCC8()` at rxmpeg.cpp:707 is the ADPCM open
(`rxSndAdpcmOpen`); `func_0023A080` at gamsnd.cpp:1256 is `rxSndReverbSetType`; `func_0023DBD0` at gamsnd.cpp:2055 is `rxSndAdpcmSetMasterVolume`;
`X_func_00237EB0` (sndman.cpp:80) is `rxSndProc`, `X_func_00237D80` (sndman.cpp:69) is the init side of rx/rxsnd (Arc `rxSndInit`).

## 3. Reuse in a PC / Vita port of our decompiled C++

Their design: a static recompilation of the whole EE program into C, plus a runtime that emulates the PS2
hardware (kernel HLE, DMAC/GIF/VIF/VU/GS/IPU/SPU2 at register level). It does not call game code through
functions; the game code talks to the hardware registers. Our port is the opposite (decompiled C++ calling a
library API), so reusable parts are the ones that implement hardware behaviour behind a clean data interface.

| Part | Files | What it assumes | Reuse for us |
|---|---|---|---|
| GS (software rasteriser: block/column memory layout, deferred band-parallel shading, textures/CLUT, alpha/depth) | gs.c (4.5k lines), gif.c | GIF packets, GS register writes, VRAM transfers; x86 SSE2 + pthreads | Only if we keep the game's GS command stream (the game builds GIF/VIF1 packets itself; `mw/i3d` and `sce` calls produce them). Then it is the obvious GS back end; x86-specific, Vita (ARM) needs a port. Not needed if we replace mw/i3d with a native renderer |
| GS Vulkan renderer | hw/gs_hw.c, shaders gs.vert/gs.frag/blit.*, gs_hw_spv.h | Vulkan 1.3 dynamic rendering, dual-source blending; same GIF input | PC only (Vita has no Vulkan 1.3); useful as a reference for GS blend/Z/CLUT semantics; shaders are the real value |
| VU1 / VU0 micro interpreter | vu.c, vu_ops.h, vif.c, vinterp.c | the 16 KiB VU1 program (identical in PAL/USA) and VIF1 MPG/UNPACK/MSCAL streams | We can drop VU1 if mw/i3d is re-implemented: the program is just a command interpreter (see 1a). Keep as a validation tool; the command format notes are the useful part |
| IPU / MPEG-2 | ipu.c (478 lines) | EE libraries parse pictures and do motion compensation; IPU provides BDEC/IDEC/CSC with FIFO semantics | Not reusable for a port that plays movies via a normal decoder: game movies are `.PSS` MPEG-2 in `/MOVIE`; port should decode PSS with a host library (libmpeg2/FFmpeg/Vita AVC/MPEG) at the `sceMpeg` seam in snd/rxmpeg.cpp |
| SPU2 mixer (48 voices, ADPCM decode, 5 filters, ADSR1/2, 12-bit pitch with Catmull-Rom, per-core master volume, 2 MiB sound RAM) | iop_rxsnd.c, audio_out.c, audio_pulse/waveout | driven by the RXSNDDRV RPC protocol (above) at one tick per vblank; no reverb, noise, LFO, pitch modulation | The most reusable hardware piece. If the port keeps rx/ (our decompiled rx library) it can be wired unchanged to this driver emulation (RPC 0xD000 in, 48 kHz stereo out). It is clean C with no x86 assumptions apart from timing; reverb missing |
| IOP services: MCSERV memory card (files under a host dir), pad (DBCMAN/PAD2), cdvd/fileio/loadfile over an ISO | iop_mc.c, iop_dbc.c, pad*.c, iso.c, iop.c, sif.c | Sony SDK RPC layouts (libmc, libpad2, libdbc) | Needed only while the SDK code (`sdk/libmc` etc.) is still decompiled/called. The RPC layouts and the "host dir as 8 MB card" idea are reusable; a native port would replace them with a save-file API |
| Pad mapping (host pad -> DualShock 2 bytes, dead zones, PS4/PS5 HID reports, rumble) | pad.c, pad_xinput.c, pad_hid.c, pad_ps.c, pad_evdev.c | the game's own stick conversion (1a) | pad_ps/pad_hid report decoding and the dead-zone remap are reusable; Vita pad is trivial |
| Widescreen, post-processing, FSR 1.0/3.1/DLSS, frame interpolation from VU1 inputs, film grain | wide.c, post.c, hw/*, vinterp.c | hooks the camera builder (addr in games.py) and the VU1 command format | Widescreen = scale left/right of the frustum floats before the camera builder (fn at 0x226C58 here) and divide guard band / clip factor: directly applicable as a source-level change in our decompiled camera code. FSR1 (CPU) is portable; interpolation depends on the VU1 stream |
| Kernel HLE, generator (r5900.py, sem.py, gen.py), launcher (Qt), builder | kernel.c, *.py, launcher/ | EE ELF input | Not applicable to a decompiled port; the launcher/ror-build ideas (build from the player's disc, never ship game data) match our policy |

Assumptions to remember: x86-64 hosts, pthreads, Linux/Win32 plat layers, Vulkan GPU renderer, 4 GiB guest mapping
(`MEMBASE`), real-time pacing at 50/59.94 Hz with 2,000,000 / 8,000,000 emulated ticks per field. PS Vita: none of the GPU or x86
code runs; the portable pieces are the data/behaviour specs (SPU2 mixer, RXSNDDRV protocol, GS blend semantics, pad
conversions) rather than the code.

Licence/attribution. Repo licence MIT (Copyright (c) 2026 Pedro Pinho): copies or substantial portions need the
copyright notice and the permission notice kept in the copy (ship a LICENSE/third-party file). Bundled third-party
parts have their own terms: FSR 1.0 port in post.c (AMD, MIT; text in `recomp/rt/ffx_fsr1_license.txt` "must ship with
the binaries"), `hw/ffx_min.h` (AMD FidelityFX 2.4 header, MIT-style text), `hw/sl_min.h` (NVIDIA Streamline, MIT-style),
Vulkan headers (Khronos), Cormorant Garamond font (SIL OFL), Qt 6 launcher (LGPL v3). Our note records facts only, so no
attribution is needed for this file; if code or tables are later adapted, cite "rule-of-rose-recomp, Pedro Pinho, MIT"
and keep their notice. Do not reuse the RoR-Port names (GPL-3.0, separate project) in the same tree.

## 4. Suggested next steps

1. Add the H/M names of section 2c to `config/symbol_addrs_manual.txt` (one commit, each with the "R29: protocol + Arc order" reason) after a quick look by a worker; `rxSndProc`, `_SndRpc*` statics, the Adpcm* group and the Se/Bgm `_Snd*Init/Term` are the safest.
2. Type the callers in src/snd and src/game/gamsnd with real prototypes from section 2c (clears alias declarations for rules_check).
3. Use the camera builder and guard-band notes for the `--wide` equivalent in the port; add the `0x3035D4` floats as a named rodata symbol in mw/i3d.
4. For audio in the port, plan to reuse the SPU2 mixer + driver protocol behind our decompiled rx/ library.
