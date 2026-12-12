# Can a completed door peek trigger automatic entry?

The reported sequence is interact, watch a peek, regain control, then
interact again to enter. The decomp exposes storage and transition requests.
It does not establish which script starts a peek, whether completion changes
a door record, or which checks the second interaction repeats. No value
below is known to identify a plain door ready for entry.

## Door state

[Native 38](../../src/system/sysnowloading.cpp#L1890),
`func_002090E0(selector, id, valueOrOutput, extra)`, delegates to
[`func_001C9920`](../../src/game/gamman.cpp#L2356). The latter scans
[DOOR_OBJ](../../src/game/gamdoor.h) records by +0x00 ID. All offsets
below are relative to the matching record. ID -1 short-circuits with zero.
An absent ID yields -1 from the helper, but the wrapper often discards the
status. Require a matched record before interpreting observations.

| Native 38 selector | Helper operation (decimal) | Effect |
| --- | --- | --- |
| 1 / 2 | 0 / 1 | OR the supplied mask into +0x04 / clear those bits |
| 3 | 2 | Return whether **any** masked bit at +0x04 is set |
| 4 / 5 | 4 / 5 | Write / return the entire word at +0x0C |
| 6 / 14 | 9 / 15 | Write +0x08 / copy it to the output pointer |
| 10 / 11 | 11 / 12 | Copy the first side vector / return both endpoints (+0x28, +0x2C) through pointers |
| 12 / 13 | 13 / 14 | Copy the float at +0x20 / vector at +0x10 |
| 15 | 16 | If the object resolves, report object ID, rotation, side, position and +0x04 masked by 0xF8 |
| 99 | 5 | Read +0x0C into a local argument and discard it |

Selector 15 chooses side 0 when +0x28 equals the current area, otherwise
side 1. Its mask exposes bits 3 through 7. Neither the mask nor the side
calculation tests permission to enter.

[Save](../../src/game/gamstat.cpp#L313) writes the low 16 bits of ID,
+0x04 and +0x0C. [Restore](../../src/game/gamman.cpp#L725) walks to a
zero ID and replaces +0x04 (helper op 17) and +0x0C (op 4) from unsigned
16-bit values. This path omits +0x08. A restored value alone cannot
establish that a peek just finished.

The only direct calls to the helper found in src are restore and native
38. Neither native 38 nor native 29 has a direct C++ caller there that
supplies the door-specific constants. The [sequence VM survey](R32-sequence-vm.md)
counts 6,437 selector 3 calls among 6,911 native 38 calls. Frequency
does not identify the tested masks or branch outcomes. The helper and
native 29 have NON_MATCHING reconstructions, so verify behavior live.

## Room request

[Native 29](../../src/system/sysnowloading.cpp#L1699),
`func_00208B98(selector, arg1, arg2)`, takes an area in arg1 for selectors
1 and 2. Selector 1 supplies 0xCCCCCCCC as the final transition parameter,
selector 2 forwards arg2. Selector 10 changes chapters. The area paths can
return 0xCCCCCCCC early when the +0x21F48 bit 0x800 is set and
`func_001E7D7C` returns nonzero. The normal wrapper return is 0xCCCCCCCA.

When `m_jumpAreaAct[1]` is nonzero the wrapper schedules task 0xB.
[Its handler](../../src/unk/TskMsgMan.cpp#L3777) starts the registered
action, waits for completion, calls
[`func_001CD044`](../../src/game/gamman.cpp#L3541) and clears the pair.
Otherwise the wrapper calls that function directly. This wait happens
**after** an area request. There is no evidence that it marks the end of
the first peek. Calling the lower-level function directly would skip the
guard and optional action.

## Stock trace needed before enabling --door-auto-enter

Use the NTSC-U build. Record frame, script slot, thread and VM call site
for each event. Take snapshots before the first press, at peek start, at
its last frame, on return of control with input released, before the
second press, and at the resulting transition request or refusal.

1. From GamMan (D_007812C0), log chapter +0x21F50 and area +0x21F7C.
   Read the count at header pointer (+0x18BCC) plus 8 as u16. Walk the
   array at pointer +0x18BD0 with stride 0x50. Keep ID, both endpoints
   and approach side with every sample.
2. Record full 32-bit +0x04, +0x08 and +0x0C even when unchanged. For
   +0x04 include old XOR new, low 16 bits, and bits 0x08, 0x10, 0x20,
   0x40 and 0x80 separately. Keep the low 16 bits of +0x0C too. Watch
   writes to all three words. At 0x002090E0 log selector, ID, actual
   masks or assigned values, returned tests and output values. Track
   which results the script branches on and any independent event checks.
3. At 0x00208B98 record selector, arg1, arg2, the guard bit, +0x222BC,
   guard result when called, both action words (+0x222DC/+0x222E0)
   and return value. At 0x001CD044 record frame and all arguments.
   Count requests separately from committed area changes. Check for
   another transition path if the second press never reaches native 29.
4. Compare several plain doors against locked attempts, failed and
   successful branching examines, both directions of one-way doors,
   and event gates before and after unlocking. Include a revisit,
   save/reload, interrupted peek and held input. Keep event-gated doors
   excluded even after their condition succeeds.

Reject a state-only trigger if the same change occurs in an excluded
case, if no distinct completion edge exists, or if the second interaction
depends on additional unresolved conditions. A future implementation
must bind completion to the same interaction, area, side and door,
consume it once, invalidate it on interruption or area change, and
preserve the observed stock request and script side effects.
