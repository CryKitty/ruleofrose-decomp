# R34 - Policy for VU0 / COP0 hand-written functions

Scope note: ~10 fetches. Several targets (sotc-decomp, gt4/tt, bokura, kh1, sly2,
oot docs) returned 404 or had no relevant text; nothing below is claimed for them.

## Findings per project

- **sm64** (https://github.com/n64decomp/sm64): `asm/` holds "handwritten assembly code,
  rom header"; `rsp/` holds RSP microcode. Hand-written asm stays as .s, never
  decompiled. `NON_MATCHING` builds use "functionally equivalent C" and avoid UB;
  default build is hash-checked. Same split as our TARGET_PS2 / NON_MATCHING.
- **sly1** (https://github.com/TheOnlyZac/sly1): splat + original asm inserted in place of
  non-matching functions, checksum of the ELF must match. Progress via decomp.dev
  fuzzy match percent. README says nothing about VU0/inline asm.
- **rac1-decomp** (https://github.com/OpenRAC/rac1-decomp): all 5116 functions match;
  progress on ByteMatch (matched_code_percent). README silent on asm policy.
- **BFM-decomp** (https://github.com/Druthulu/BFM-decomp, PS1): the opposite stance.
  Hand-written routines are kept as verbatim `__asm__` bodies (27), listed in
  `config/verbatim_manifest.json`, audited by `tools/verbatim_check.py --strict`,
  and reported separately in progress ("27 hand-written-assembly bodies kept
  verbatim"), not mixed with decompiled C.
- **rr-decomp** (https://github.com/kazuyette/rr-decomp, PS1): no inline MIPS in src/;
  says an earlier inline-asm version "matched by construction and proved nothing".
- **tmc (GBA)**: asm/ contains hand-written code that "can't and shouldn't be decompiled".
- **sotc-decomp / gt4 / tt / bokura / kh1 / sly2 / libultra in oot**: not verified
  (404 / no text). Do not cite.

Pattern across what was found: nobody counts hand-written asm as "decompiled C".
It is either a .s file (sm64, tmc), asm left in place (sly1), or a separately
audited verbatim-asm list (BFM). Where a C fallback exists it is a NON_MATCHING-style
build for ports, not the matching build.

## Recommendation

Add a third status, **"handwritten"**, between matched and unmatched, and keep
the matching build byte-identical by never compiling these from C.

1. Keep them as `INCLUDE_ASM` in the matching build (no change to bytes).
2. List them in `config/handwritten.tsv` (addr, name, kind=vu0|cop0, reason).
   Only functions whose code uses VU0 macro / COP0 / syscall instructions qualify
   (tools/impossible.py already detects them).
3. Port path: write the portable version beside the INCLUDE_ASM:

   ```cpp
   #ifdef TARGET_PS2
   INCLUDE_ASM("game/foo", func_00123456);      // matching build uses the original bytes
   #else
   void Vec_Add(float *d, const float *a, const float *b) {   // portable C, same behaviour
       for (int i = 0; i < 4; i++) d[i] = a[i] + b[i];
   }
   #endif
   ```
   No inline asm instructions in either branch; rules_check stays unchanged.
   For libvu0-style leaf maths, optionally add a `vu0.h` of portable helper
   functions (float[4] ops) so the #else bodies are short.
4. The #else version is verified by behaviour (host unit test or recomp diff),
   not by bytes. It does not count as matched.
5. Per-instruction macros / `asm volatile` for matching: do not adopt. Cost is
   high (ee-gcc 2.96 register allocation around inline asm is fragile), result
   is "matched by construction" (rr-decomp's point), and it breaks our
   no-inline-asm rule.

Costs/risks: portable versions are unverifiable by bytes (silent behavioural
drift; mitigate with a host test comparing against the original through
PS2Recomp/emulator on sampled inputs); COP0 code (ei/di/syscall) has no
meaningful PC equivalent and should map to no-op / mutex stubs in a platform
layer, not to per-function C; reporting 157+161 functions as "not matched"
forever understates progress unless a separate bucket exists.

## Tool changes needed

- **progress.py**: report matched %, plus "handwritten" count/bytes from the tsv;
  headline = matched / (total - handwritten) with the raw % shown alongside.
- **impossible.py**: output/validate `config/handwritten.tsv`; flag entries that
  no longer contain VU0/COP0 instructions (misclassified, should be decompiled).
- **rules_check.py**: no change to inline-asm ban; add check that every
  handwritten.tsv function is still INCLUDE_ASM in matching build and has a
  `#else` port body once the port stage starts (warning, not error).
- **host_check.py**: compile the `#else` bodies (already does under TARGET_PC);
  add an "unported handwritten" count (INCLUDE_ASM entries without #else).
- **configure.py / first_diff.py**: none; the build is unchanged.

## Open questions

- Should VU0 leaf functions (libvu0 vector/matrix) be ported once, in a shared
  portable libvu0, instead of per function?
- Does the owner want the headline % to exclude handwritten code, or both numbers?
- For COP0/syscall code: platform layer API (interrupt, cache, sync) now or at
  port time?
- How to test #else bodies: host unit tests, or differential runs on PS2Recomp?
- Unverified: how sotc-decomp / gt4 / tt count handwritten_asm; worth a
  targeted `gh` clone check if this policy matters for external alignment.
