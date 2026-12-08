#!/bin/sh
# Get the worker setup going again after a pause, a reboot or a power cut.
#
#   tools/orca/resume.sh            # check and repair; print the loop commands
#   tools/orca/resume.sh --start    # and start the loops and tick.py (after a reboot: the only command)
#
# 1. Docker: started (Windows: Docker Desktop) and waited for.
# 2. A merge left half done: a merge.lock with no merge running is removed,
#    and without build/ok the full build runs again (it must pass).
# 3. The compile server (tools/match.py --server start), and m2c's context
#    (tools/m2c_context/*.c included) copied to every worktree.
# 4. Each worker with a build/workers/<name>.env: its terminal handle is
#    looked up again by worktree in `orca terminal list` (Orca gives new
#    handles after a restart) and saved.
# 5. Its loop command, from the options it last ran with (LOOPARGS), with
#    --new: printed, or started in the background with --start.
set -eu
MAIN="$(cd "$(git -C "$(dirname "$0")" rev-parse --path-format=absolute --git-common-dir)/.." && pwd)"
cd "$MAIN"
PY="$MAIN/tools/.venv/Scripts/python.exe"; [ -x "$PY" ] || PY="$MAIN/tools/.venv/bin/python"
START=""; [ "${1:-}" = "--start" ] && START=1
ST=build/workers

# 1. Docker.
if ! docker info >/dev/null 2>&1; then
  D="/c/Program Files/Docker/Docker/Docker Desktop.exe"
  if [ -x "$D" ]; then echo "starting Docker Desktop"; "$D" >/dev/null 2>&1 & else echo "start Docker, then run this again"; exit 1; fi
  i=0; until docker info >/dev/null 2>&1; do i=$((i + 1)); [ $i -lt 60 ] || { echo "Docker did not come up"; exit 1; }; sleep 5; done
fi
echo "docker: up"

# 2. A half-done merge.
if [ -d "$ST/merge.lock" ] && ! ps -ef | grep -q "[m]erge_worker"; then
  rm -rf "$ST/merge.lock"; echo "removed a stale merge lock"
fi
if [ -e "$ST/BUILD_FAILED" ]; then echo "BUILD_FAILED: $(cat "$ST/BUILD_FAILED")"; exit 1; fi
if [ ! -e build/ok ]; then
  echo "no build/ok: full build (about 4 minutes)"
  tools/dock ninja >build/ninja-resume.log 2>&1 && [ -e build/ok ] || { echo "full build failed: build/ninja-resume.log"; exit 1; }
fi
echo "build: ok"

# 3. Compile server, and m2c's context (with tools/m2c_context/*.c) for
# every worktree.
"$PY" tools/match.py --server start | tail -1
"$PY" -c "import sys; sys.path.insert(0, 'tools'); import auto_m2c as a; a.write_context(a.signatures(1))"
for d in ../ror-wt-*/build/auto; do [ -d "$d" ] && cp build/auto/context.c build/auto/sigs.json "$d/"; done
# The raw-word asm pieces of files built with their own toolchain (mw/i3d,
# tools/asm_words.py): asm/ is not in git, so each worktree needs its own.
for w in . ../ror-wt-*; do
  [ -d "$w/asm/nonmatchings/mw/i3d" ] && "$PY" tools/asm_words.py --root "$w" mw/i3d >/dev/null
done

# 4 and 5. Workers.
terms=$(orca terminal list --json 2>/dev/null | "$PY" -c '
import json, sys
for t in json.load(sys.stdin)["result"]["terminals"]:
    if t.get("agentIdentity") and t.get("connected"):
        print(t["worktreePath"].rstrip("/").split("/")[-1], t["handle"], t.get("lastOutputAt") or 0)')
for env in "$ST"/*.env; do
  [ -e "$env" ] || continue
  name=$(basename "$env" .env)
  # A worktree can hold several agent terminals (old sessions): keep the
  # saved one while it is connected, else take the one with the latest
  # output. The first one listed was often a stale session (2026-12-01:
  # a brief went to an old OpenCode tab, Codex got a second session).
  cur=$(sed -n "s/^HANDLE='\(.*\)'$/\1/p" "$env")
  h=$(echo "$terms" | awk -v w="ror-wt-$name" -v c="$cur" '$1 == w && $2 == c {print $2; exit}')
  [ -n "$h" ] || h=$(echo "$terms" | awk -v w="ror-wt-$name" '$1 == w' | sort -k3 -n -r | awk '{print $2; exit}')
  n=$(echo "$terms" | awk -v w="ror-wt-$name" '$1 == w' | grep -c . || true)
  [ "${n:-0}" -le 1 ] || echo "$name: $n agent terminals in ror-wt-$name; using $h (close the others: orca terminal close)"
  # After a reboot the agents' terminals are gone: with --start, a worker
  # that is not paused gets a new one (its AGENT, and its PRIMARY model)
  st=$(sed -n "s/^STATUS='\(.*\)'$/\1/p" "$env"); ag=$(sed -n "s/^AGENT='\(.*\)'$/\1/p" "$env")
  if [ -z "$h" ] && [ -n "$START" ] && [ "$st" != paused ] && [ -n "$ag" ] && [ -d "../ror-wt-$name" ]; then
    wtp=$(cd "../ror-wt-$name" && pwd -W 2>/dev/null || pwd)
    extra=""; [ "$ag" = opencode ] && extra="--model opencode/deepseek-v4.1-flash-free"
    h=$(orca agent launch --agent "$ag" --worktree "path:$wtp" --surface terminal $extra --json 2>/dev/null |
        sed -n 's/.*"handle": "\(term_[^"]*\)".*/\1/p' | head -1)
    if [ -n "$h" ]; then
      echo "$name: new $ag terminal $h"
      sed -i "s/^HANDLE=.*/HANDLE='$h'/" "$env"
      prim=$(sed -n "s/^PRIMARY='\(.*\)'$/\1/p" "$env")
      if [ "$ag" = antigravity ] && [ -n "$prim" ]; then
        sleep 20; MSYS_NO_PATHCONV=1 sh tools/orca/switch_model.sh "$name" "$prim" high >/dev/null 2>&1 || true
      fi
      sleep 10
    fi
  fi
  if [ -z "$h" ]; then echo "$name: no agent terminal in ror-wt-$name (launch one: orca agent launch ...)"; continue; fi
  sed -i "s/^HANDLE=.*/HANDLE='$h'/" "$env"
  args=$(sed -n "s/^LOOPARGS='\(.*\)'$/\1/p" "$env")
  # a paused worker, or one without a batch loop (Neon's header loop and
  # OpenCode's debt loop are tick.py's), gets no next_batch.sh loop
  skip=""
  [ "$st" = paused ] && skip=1
  [ -z "$args" ] && skip=1
  [ "$name" = opencode ] && skip=1
  if [ -n "$skip" ]; then
    echo "$name: $h (no batch loop: ${st:-?}${args:+, loop args kept})"
    continue
  fi
  cmd="sh tools/orca/next_batch.sh $name $args --new"
  if [ -n "$START" ] && powershell -NoProfile -Command "Get-CimInstance Win32_Process | ForEach-Object { (\$_.CommandLine -replace '[\r\n]+', ' ') }" 2>/dev/null |
       grep -v ' -c ' | grep -qE "next_batch(\.$name)?\.sh\"? +$name( |\$)"; then
    echo "$name: its loop already runs"
  elif [ -n "$START" ]; then
    nohup sh -c "$cmd >> $ST/$name-loop.log 2>&1" >/dev/null 2>&1 &
    echo "$name: started ($h): $cmd"
  else
    echo "$name: $h -> $cmd"
  fi
done

# 6. tick.py: it restarts the progress panel, the header loops of workers
#    with open tasks, OpenCode's debt loop, and loops stopped on a quota or
#    a stale handle (after a reboot this script is the only thing to run).
if [ -n "$START" ]; then
  # only python.exe processes: a shell whose command line mentions tick.py
  # fooled the old check after the 2026-12-07 power cut (tick never started)
  if powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='python.exe'\" | ForEach-Object { \$_.CommandLine }" 2>/dev/null |
       grep -q 'tools/orca/tick.py --loop'; then
    echo "tick.py: already running"
  else
    nohup "$PY" tools/orca/tick.py --loop 600 >> "$ST/tick-loop.out" 2>&1 &
    echo "tick.py: started (panel http://127.0.0.1:8765, header and debt loops)"
  fi
fi
