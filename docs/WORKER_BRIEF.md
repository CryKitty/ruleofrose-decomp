# Worker brief

The text a coordinator sends to a worker agent (see `DECOMPILING.md` §6).
Fill in `<NAME>`, `<FILE>` and `<FUNCS>`, and send it as **one line**: Orca
on Windows breaks multi-line prompts, and an agent's TUI submits at the
first newline. `<FUNCS>` comes from
`tools/backlog.py --file <FILE> --names 20`.

## First brief (fresh session)

```text
You work in this git worktree only: ror-wt-<NAME> (branch wt/<NAME>); commit on top of it as it is (no reset, no rebase, never push). Read AGENTS.md first: its commands, code rules, loop discipline and commit format all apply (docs/WORKER_CHEATSHEET.md: the techniques that pay off; search the long docs, do not read them whole). Task: decompile functions of src/<FILE>.cpp (file argument <FILE>) so they compile to identical bytes, in this order: <FUNCS>. $py = "..\ruleofrose-decomp-main\tools\.venv\Scripts\python.exe" ; & $py tools\match.py --server start once; check each try with & $py tools\attempt.py <FILE> <func> (when it prints "twin:", start from the twin's C++ in the scratch file). On MATCH: & $py tools\work.py <FILE> <func> --done, then commit "<FILE>: <func>" with -m "Technique: <what closed it>". After <TRIES> failed tries or when attempt.py says STOP: & $py tools\work.py <FILE> <func> --keep and commit "<FILE>: <func> (NON_MATCHING)" with -m "Blocker: <kind>: <what still differs>". Before each commit: rules_check.py and host_check.py on <FILE> (AGENTS.md). At the end report a table (function, result, tries, note) and the final tools\match.py <FILE> line.
```

`<STATE>` (follow-up only) says what happened to its last commits; `tools/orca/next_batch.sh` fills it in from `merge_worker.sh`.

`<TRIES>`: 5 for small functions; for large ones use "3 distinct approaches".
Either way the best version a worker compiled is kept (`work.py --keep`): a
near miss does what the game does, which the PC port can use, and the next
try (`next_batch.sh --retry`) starts from it.

## Follow-up brief (same session)

```text
<STATE> Keep working here, same rules (AGENTS.md). Next, src/<FILE>.cpp, in order: <FUNCS>. Check with & $py tools\attempt.py <FILE> <func> (twin first when it prints "twin:"); on MATCH --done and a "Technique:" commit; after <TRIES> failed tries or STOP, --keep and a "(NON_MATCHING)" commit with "Blocker: <kind>:". Final table plus the tools\match.py <FILE> line.
```

## Coordinator loop

One call does a whole step:

```sh
tools/orca/next_batch.sh <NAME> --watch     # one step, in the background
tools/orca/next_batch.sh <NAME> --loop      # step after step until something needs you
tools/orca/next_batch.sh <NAME> --retry --loop   # only second tries of functions others skipped
```

It merges the worker's verified commits (`tools/merge_worker.sh`), records
the functions of its last batch it left in asm as skipped
(`build/workers/skipped.txt`, which `tools/backlog.py` leaves out), keeps
the worker on its file while that file has functions left (else takes the
file with the most small functions no other worker holds), fills in the
follow-up brief and sends it (`tools/orca/send_brief.sh`), then waits for the
worker (`tools/orca/watch_agent.sh`). The first line of its output is
`STATUS: idle`, `quota` or `filter`; on the last two, stop giving that
worker work. The first time, give `--handle <terminal> --busy <marker>`
(remembered in `build/workers/<NAME>.env`); `--avoid mag/` keeps a worker
out of a module, `--file`, `--max`, `--names`, `--tries` override the
choice, `--new` starts a fresh agent session with the first brief, and
`--dry-run` only prints the brief.

Since 2026-11-12 the loop also: merges with `merge_worker.sh --defer` (the
worker gets its next batch while the full build runs; a failed build writes
`build/workers/BUILD_FAILED` and every loop stops), waits out a usage limit
when the screen says when it resets (`tools/orca/screen.py wait`), starts a
fresh session when the agent's context passes 60 %, logs one line per batch
in `build/workers/stats.tsv` (model, functions sent, commits, NON_MATCHING
kept, bytes, minutes: the data for choosing models), and runs copies of its
scripts, so they can be edited while loops run. After a pause or a power
cut, `tools/orca/resume.sh` starts Docker, cleans up a half-done merge,
re-reads the terminal handles and prints (or with `--start` runs) each
worker's loop with the options it last had.

By hand, the same steps are:

1. `tools/backlog.py --exclude <files other workers hold>` to pick a file.
2. Send the brief; wait for the worker's report.
3. `tools/merge_worker.sh <NAME>`: it re-runs `match.py` in the worker's
   worktree, cherry-picks only verified commits, requires `build/ok`, and
   resets the worker's branch.
4. Start a fresh agent session (OpenCode: `/new`) when its context passes
   about 60 % (what `next_batch.sh` uses); long sessions skip more functions (`next_batch.sh` says so
   when a batch leaves 8 or more).
