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
