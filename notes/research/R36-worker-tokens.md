# R36: worker token audit (2026-12-06)

Method: `wc -c` (tokens ~ chars/4), real files, real tool runs. Nothing applied.

## Biggest sinks

| Sink | Chars | ~Tokens | When |
|---|---|---|---|
| AGENTS.md | 4311 | 1080 | session |
| docs/WORKER_CHEATSHEET.md | 5798 | 1450 | session |
| First brief template (sent text) | ~3300 | 830 | session |
| Header-task brief as sent (header-task.txt) | 2435 | 610 | session |
| Debt-aliases brief + i3d note | 1405 + 1374 | 700 | session |
| CLAUDE.md (header briefs tell the worker to read its rules) | 5559 | 1400 | session, header tasks |
| Follow-up brief | ~1900 | 480 | each batch |
| work.py scratch file: m2c draft as a comment, then the same function again as typed code; declarations block; twin; layout | 1.5-5 KB typical (median 0.8-3 KB for finished ones) | 400-1300 | every first call; re-read on edits |
| attempt.py output (40-line cap) | ~2.4 KB | 600 | every try, up to 25 per function |
| work.py full diff (120 lines) | up to ~7 KB | 1800 | on demand |
| `match.py mw/i3d` bare (one row per function, ~1350 functions, ~70 chars) | ~95 KB | ~24000 | each run if the worker lets it print |
| `match.py <small file>` bare | 3.8 KB for 11 functions | 950 | each run |
| rules_check / host_check / includers_check | 70-90 bytes | ~20 | already one line, fine |

Session start is about 3.2-4.5k tokens: small next to per-try cost (25 tries x ~600 plus scratch re-reads) and the unbounded match.py output.

## Duplication found

- Command block ($py, match/attempt/work/--done/--keep/rules_check/host_check): in AGENTS.md, the cheatsheet and both brief templates (4x).
- Typed-members / one-declaration / no inline asm / PS2_REG / no fake matches: AGENTS.md, cheatsheet, brief (twice, once inline, once "before each commit"), debt brief, header brief, CLAUDE.md (5-6x).
- Commit format and the Blocker kind list: AGENTS.md, cheatsheet, brief, follow-up brief (4x).
- "Do not read src/X.cpp / EE_GCC_TECHNIQUES / DECOMPILING whole": AGENTS.md, cheatsheet, brief (3-4x; the first brief even says the DECOMPILING section 3 sentence twice).
- Stop rules (25 checks, 3/4 without gain, try limit): AGENTS.md, cheatsheet "When you are stuck", brief.
- Never push / never commit asm,build,disc: AGENTS.md, cheatsheet, brief, header brief.
- Header brief repeats the full command list although AGENTS.md has it.
- Never needed by a worker: coordinator loop text in WORKER_BRIEF.md (not sent, fine); "Two toolchains" mw paragraph in AGENTS.md for non-mw workers; the CLAUDE.md read (coordinator toolchain/Ghidra/symbol-provenance rules).
- Cheatsheet item 6 holds one long case story (gamman, mnuselect) and item 2 counts ("three times, four") that a worker does not act on.

## Ranked changes

1. **match.py whole-object output** (tools/match.py): when every row is MATCH, print one line (`unk/X: 55 functions MATCH, OK: object matches`); with mismatches list only those rows. Keep `--all` for the full table. Saving ~950 tokens per run on small files, up to ~24k on mw/i3d, per `--done`/commit. Risk: a worker no longer sees sizes of matched functions (never needed).
2. **Make the brief a pointer** (docs/WORKER_BRIEF.md first/follow-up, header-task.txt, debt-aliases.txt): drop the command block, rule list, commit format and Blocker kinds from the brief; say "AGENTS.md rules and commands apply"; keep only task, function list, try limit, file-specific notes. First brief ~830 to ~300 tokens, follow-up 480 to ~150, header brief 610 to ~300. About 1k per session plus ~300 per batch (a loop sends a follow-up each batch). Risk: workers that skip AGENTS.md (OpenCode) miss rules; mitigate by keeping "Read AGENTS.md first" and the one-line merge-refusal list.
3. **Scratch file** (tools/work.py `start`): when the typed draft is shown, do not also write it as the code body (body = the INCLUDE_ASM stub or twin when present, since the mechanical translation is mostly the draft again); strip m2c's local declaration block (`s32 temp_v0;` lines, 8-15 lines on big functions), the `// Duplicate return node` and blank comment lines; cap the draft comment at ~60 lines with "(draft truncated, tools/m2c_ctx.py shows all)". Saving ~200-600 tokens on first call, more on every later full read of the file. Risk: a truncated draft hides the tail of a long function; keep full size when under the cap.
4. **Merge AGENTS.md and the cheatsheet** (AGENTS.md, docs/WORKER_CHEATSHEET.md): keep one command block (cheatsheet's, which is the superset) and one rules list; AGENTS.md stays the contract (scope, loop discipline, commits), the cheatsheet keeps only commands plus techniques. Remove cheatsheet "Rules the merge enforces", "Commits" and most of "When you are stuck" (all in AGENTS.md); trim item 6 to two lines. About 450 tokens per session. Risk: low; techniques list must stay.
5. **Move the mw note out of AGENTS.md** (AGENTS.md "Two toolchains"): leave one line pointing to docs/briefs/files/mw/i3d.txt, which already says it. ~120 tokens for non-mw workers. Stop telling header workers to read CLAUDE.md: quote the two rules (3 lines) in the brief. ~1.4k tokens per header session.
6. **attempt.py** (tools/attempt.py): default cap 40 lines to 25, and skip the `scratch file:` line after the first call and the "one more try without gain" boilerplate except when true. Show a one-line summary (`try 7: 12 edits (best 9)`) when the edits count rose. ~150-250 tokens per try, ~3-5k per hard function. Risk: less diff context on near misses; `work.py` stays for the full diff.
7. **Header/debt briefs** (docs/briefs/header-task.txt): drop the long tool list when the task is a header task (layouts.py/header_brief.py/retype.py stay, one line each); drop "its matched functions use 16 raw offsets and 33 alias declarations" duplicated in the title. ~100 tokens.

Estimated total: ~2.5-3k per session start, ~600-900 per batch, 150-250 per try, up to ~24k per bare mw/i3d match.py run.

## Do not cut

The twin pointer, Blocker/Technique commit lines (feed tools/techniques.py and the merge), the "never push / never edit tools" scope lines, the 25-check and no-repeat discipline, the "do not read src/*.cpp whole" line (one copy in AGENTS.md is enough), and rules_check/host_check/includers_check one-liners (already minimal). Workers lose nothing a tool does not re-enforce at merge; the merge still refuses raw offsets, aliases and inline asm, so shorter briefs fail loudly, not silently.
