# R35: why Sektor cannot prepare some near misses

2026-12-01, coordinator, script only (no model). `tools/perm_official.py
--prepare` on every near miss of `permute_queue.near_misses(40)` (169, VU0/COP0
functions already excluded). Raw results: `build/research/R35/prepare.tsv`
(not committed).

| result | functions |
|---|---:|
| prepared | 42 (25 %) |
| base.c does not compile as C++ | 74 |
| the parser rejects the function | 53 |

## Compile failures (74)

- **Incomplete / undefined types, about 40.** A class `c_struct()` cannot lay
  out becomes opaque, and without a `STATIC_ASSERT(sizeof(X) == N)` it has no
  size, so a struct holding it by value (`m_scene`, `m_actor`, `m_model`,
  `m_unk29890`) does not compile; or a member access hits a struct that lost
  its fields (`struct GamMan has no member named m_pcRot`). Top types:
  MagScene (10), MagLifePC (9), DogActor (3).
- **Undeclared names, about 30.** Inline helpers of the class headers
  (`NorAnimDone`, `NorInRange`, `DwfHasBit0`, `getSnd`, `getDogActor`,
  `ObjStat__checkFlg`) that keep_parsable drops because they are C++; and C
  library calls (`sinf`, `cosf`, `strcpy`) because raw_source keeps only the
  `#include`s of `src/`, not `include/sdk/math.h` / `string.h`.
- **No matching function for call to `Class::Class`, 11**: constructors.

## Parser rejects (53)

Concentrated in msg/msgman (8), game/gamman (5), unk/TskMsgMan (4),
unk/001A6830, mnu/mnusvld, mag/maglifebwn(ctrl) (3 each): C++ left in the
attempt itself (references, method calls on objects, templates).

## Done now

- C library prototypes in the prelude, each only when the file does not
  declare it (same signatures as include/sdk/*.h): the sinf/cosf/strcpy
  failures now get past that point (the next error is the class layout).

## Next fixes, by yield

1. **Sizes for opaque classes** (~40): take each class's size from its
   header's `// +0x..` member comments (last member offset + its width), or
   from tools/layouts.py; give `opaque()` that size. tools/m2c_ctx.py's
   `fix_incomplete` cuts structs at such members, which is enough for m2c
   but not for a compile.
2. **Why c_struct drops members of the big classes** (GamMan, MagScene,
   MagLifePC): one unparsable member makes the whole class opaque; keep the
   members before it, pad to the next known offset, go on.
3. **Header inline helpers** as static C functions with an explicit `this`
   (the converter already does this for methods: `helper()`); extend it to
   free inline functions and to the helpers' own callees.
4. Parser rejects: decomp-permuter's `PERM_IGNORE` around the statements
   pycparser cannot read, so the rest is still randomized.

The same converter feeds tools/m2c_ctx.py, so 1 and 2 also improve the typed
m2c drafts.
