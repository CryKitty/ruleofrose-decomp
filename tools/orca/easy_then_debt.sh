#!/bin/sh
# A free worker's day: first the functions tools/router.py rates easy (no
# paid quota spent on them), then readability debt (tools/orca/debt_loop.sh)
# when no easy one is left (2026-12-06: 43 easy functions nobody had tried).
#
#   nohup sh tools/orca/easy_then_debt.sh opencode >> build/workers/opencode-loop.log 2>&1 &
#
# The easy part is next_batch.sh's loop with --tier easy (files other workers
# hold are left out as usual); it ends when no file has an easy function
# left, or on a stop that needs a person (its last log line says which).
MAIN="$(cd "$(git -C "$(dirname "$0")" rev-parse --path-format=absolute --git-common-dir)/.." && pwd)"
cd "$MAIN" || exit 1
NAME=${1:-opencode}
PY="$MAIN/tools/.venv/Scripts/python.exe"; [ -x "$PY" ] || PY="$MAIN/tools/.venv/bin/python"
"$PY" tools/router.py >/dev/null 2>&1 || true        # fresh tiers
echo "$(date '+%F %H:%M') $NAME: easy functions first (tools/router.py tiers)"
sh tools/orca/next_batch.sh "$NAME" --loop --new --tier easy --max 400 --names 4 --budget 600 --tries 5
echo "$(date '+%F %H:%M') $NAME: easy part over (exit $?); readability debt next"
exec sh tools/orca/debt_loop.sh "$NAME" >> build/workers/opencode-debt.log 2>&1
