#!/bin/sh
# Once a night (tools/orca/tick.py): what the workers learned goes back into
# what they read. tools/techniques.py --refresh-docs rewrites the automatic
# sections of docs/WORKER_CHEATSHEET.md and docs/briefs/files/mw/i3d.txt from
# the recent Technique:/Blocker: commit lines, tools/hard.py rewrites
# notes/HARD.md (functions that stopped workers, Sektor's leads); a commit
# when anything changed. Waits for no merge in progress (merges commit on
# the same branch). Log: build/workers/nightly-docs.log.
MAIN="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$MAIN" || exit 1
PY="$MAIN/tools/.venv/Scripts/python.exe"; [ -x "$PY" ] || PY="$MAIN/tools/.venv/bin/python"
{
  echo "== $(date '+%F %H:%M') nightly docs"
  i=0
  while [ -e build/workers/merge.lock ] || [ -e .git/index.lock ]; do
    i=$((i + 1)); [ $i -lt 120 ] || { echo "a merge held the lock for an hour; skipped"; exit 0; }
    sleep 30
  done
  # Alias debt the day's merges brought (2026-12-07): tools/dealias.py on the
  # files changed in the last 24 h that still have aliases, then the full
  # build; a red build undoes it. Each file it changes still matches and
  # passes host_check (dealias.py checks both).
  changed=$(git log --since="24 hours ago" --name-only --format= -- src | grep '\.cpp$' | sed 's|^src/||; s|\.cpp$||' | sort -u)
  todo=""
  for f in $changed; do
    awk -F'\t' -v f="$f" '$1 == f && $3 > 0 {found=1} END {exit !found}' config/rules_check.tsv && todo="$todo $f"
  done
  if [ -n "$todo" ]; then
    # shellcheck disable=SC2086
    "$PY" tools/dealias.py $todo | grep -v "no plain aliases\|0 aliases paid"
    paid=$(git diff --name-only -- src | sed 's|^src/||; s|\.cpp$||; s|\.h$||' | sort -u)
    if [ -n "$paid" ]; then
      # shellcheck disable=SC2086
      "$PY" tools/rules_check.py --update $paid | tail -1
      rm -f build/ok
      if tools/dock ninja > build/ninja-nightly.log 2>&1 && [ -e build/ok ]; then
        git add -- src config/rules_check.tsv && git commit -q -m "dealias: nightly pass on the day's files" \
          -m "tools/orca/nightly_docs.sh ran tools/dealias.py on files changed in the last 24 h; each still matches, host_check no worse, full build/ok." \
          && echo "dealias committed $(git log -1 --format=%h)"
      else
        echo "dealias: full build failed (build/ninja-nightly.log); undone"
        git checkout -q -- src config/rules_check.tsv
        tools/dock ninja > build/ninja-nightly.log 2>&1
      fi
    fi
  fi
  # The oracle on every NON_MATCHING attempt (build/oracle.tsv, read by the
  # panel): which near misses already behave like the game's code.
  "$PY" tools/oracle.py --trials 24 > build/workers/oracle-nightly.log 2>&1
  tail -1 build/workers/oracle-nightly.log
  "$PY" tools/techniques.py --refresh-docs
  "$PY" tools/hard.py
  files="docs/WORKER_CHEATSHEET.md docs/briefs/files/mw/i3d.txt notes/HARD.md"
  # shellcheck disable=SC2086
  if [ -n "$(git status --porcelain -- $files)" ]; then
    # shellcheck disable=SC2086
    git add $files && git commit -q -m "docs: nightly technique digest and HARD.md" \
      -m "tools/orca/nightly_docs.sh: the cheat sheet's and the mw/i3d note's automatic sections from the recent Technique/Blocker lines; notes/HARD.md from attempt.py stops, skips, Blocker commits and Sektor's leads." \
      && echo "committed $(git log -1 --format=%h)"
  else
    echo "nothing changed"
  fi
} >> build/workers/nightly-docs.log 2>&1
