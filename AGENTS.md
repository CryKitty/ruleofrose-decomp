# ruleofrose-decomp — rules for agents

Matching decompilation of Rule of Rose (PS2, SLUS-214.48). Codex, Antigravity
and OpenCode read this file; Claude Code reads `CLAUDE.md` (the full
coordinator rules). This file is the short contract every worker shares. It
holds no dates or counters on purpose: keep it stable.

Read next, in this order: `docs/WORKER_CHEATSHEET.md` (commands, merge rules,
techniques that pay off), then your brief. `docs/EE_GCC_TECHNIQUES.md` and
`docs/DECOMPILING.md` are long references: search them, never read them whole.
Do not read `src/<file>.cpp` whole either: grep it.

## Scope

- Work only in your own worktree (`ror-wt-<name>`, branch `wt/<name>`).
- Edit only the `src/` file of your task and the headers of the classes it
  uses (`src/**/*.h`, `include/`).
- Never edit `tools/`, `docker/`, `config/`, `build.ninja`, `.claude/`,
  `AGENTS.md`, `CLAUDE.md`, or anything in `disc/`, `asm/`, `build/`.
- Never commit game data: no `.s`, ELF, ISO, assets or disassembly.
- Never push, reset or rebase. Commit on top of your branch as it is; the
  coordinator merges (`tools/merge_worker.sh` re-verifies everything).
- You never judge your own match: only `tools/work.py` / `tools/match.py`
  output counts ("MATCH", "OK: object matches").

## Two toolchains (never mix their habits)

- Game code, `src/**/*.cpp` except `mw/`: C++, ee-gcc 2.96 (SCE),
  `-Os -G0 -fno-exceptions -fno-strict-aliasing`.
- Middleware `src/mw/i3d.cpp`: plain C (no classes, no `extern "C"`),
  ee-gcc 3.2 `-O2`. Structs in `src/mw/i3ditem.h`. Brief note:
  `docs/briefs/files/mw/i3d.txt`.
- The tools pick the compiler per file; never pass compiler flags yourself.

## Commands (PowerShell, worktree root)

```
$py = "..\ruleofrose-decomp-main\tools\.venv\Scripts\python.exe"
& $py tools\match.py --server start        # once per session
& $py tools\attempt.py <file> <func>       # compact check; refuses repeats
& $py tools\work.py <file> <func>          # full diff when you need it
& $py tools\work.py <file> <func> --done   # only after MATCH
& $py tools\work.py <file> <func> --keep   # keep best try as NON_MATCHING
& $py tools\match.py <file>                # whole object must match
& $py tools\rules_check.py <file>          # must say "none worse"
& $py tools\includers_check.py               # changed a header? its includers must match
& $py tools\host_check.py <file>           # must not say WORSE
```

Never `work.py --watch` (it never returns).

## Code rules (the merge refuses violations)

- Typed members, never offsets: `p->m_radius`, not `M2C_FIELD(...)` or
  `*(int *)((char *)p + 0x58)`. Unknown field: `int m_unk58;` in the header.
- One declaration per symbol, own name, real types. No `asm("name")` aliases,
  no `(...)` prototypes, no local copies of a struct that has a header.
- No inline assembly with instructions, no `.align`/`.balign`. Register
  hints only as `PS2_REG("$5")`. 128-bit copies:
  `*(u_long128 *)dst = *(u_long128 *)src`.
- No fake matches: no `volatile` to force a load, dummy locals, `x + 0`.
- Keep original identifiers the binary reveals (mangled names, assert text,
  source paths). Keep `vfunc_NN` placeholders as the asm label.

## Loop discipline

- At most 25 checks per function. Never resubmit code you already tried
  (`attempt.py` refuses it and tells you which try it repeats).
- 3 checks in a row that do not lower the edits count: change approach;
  4 in a row, or the brief's try limit: stop this function.
- Stopping: `work.py <file> <func> --keep` if any try compiled, commit it as
  `<file>: <func> (NON_MATCHING)` with `-m "Blocker: <kind>: <what differs>"`
  (kind: sched, regs, bnel, hi16, align, size, other). `attempt.py` also logs
  the function in `notes/HARD.md` for the coordinator; do not edit `notes/HARD.md`.
- `notes/IMPOSSIBLE.md` lists hand-written code (VU0, COP0): it stays INCLUDE_ASM,
  never write it in C or inline asm.
- Before work, check `notes/HARD.md` and `notes/IMPOSSIBLE.md`: do not spend tries
  on a function listed there unless your brief names it.

## Commits

One commit per finished function:

```
git commit -m "<file>: <func>" -m "Technique: <the change that closed it>"
```

At the end of a batch, report a table (function, result, tries, note) and
the final `tools\match.py <file>` line.
