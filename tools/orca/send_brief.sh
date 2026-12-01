#!/bin/sh
# Send a one-line brief to an agent's Orca terminal (Orca on Windows breaks
# multi-line prompts). With --new, first start a fresh agent session
# (OpenCode's /new); MSYS_NO_PATHCONV stops Git Bash from turning "/new"
# into a Windows path.
#
#   tools/orca/send_brief.sh [--new] <terminal-handle> "<brief>"
NEW=""; [ "$1" = "--new" ] && { NEW=1; shift; }
H=$1; TEXT=$2
[ -n "$H" ] && [ -n "$TEXT" ] || { sed -n '7p' "$0" | sed 's/^# *//'; exit 2; }
if [ -n "$NEW" ]; then
  MSYS_NO_PATHCONV=1 orca terminal send --terminal "$H" --text "/new" --json >/dev/null
  sleep 2; orca terminal send --terminal "$H" --enter --json >/dev/null; sleep 5
fi
TEXT=$(printf '%s' "$TEXT" | tr '\n' ' ')
orca terminal send --terminal "$H" --text "$TEXT" --enter --wait-submit 20 --json | grep -q '"accepted": true' ||
  { echo "not accepted"; exit 1; }
# A long brief can stay as a draft in the agent's input box (Codex shows
# "[Pasted Content N chars]" and waits): the loop then sees an idle agent and
# stops (2026-11-30). Press Enter again while the draft is still there.
for _ in 1 2 3; do
  sleep 4
  orca terminal read --terminal "$H" --screen 2>/dev/null | tail -6 | grep -q 'Pasted Content' || break
  orca terminal send --terminal "$H" --text "$(printf '\r')" --json >/dev/null
done
echo "sent"

