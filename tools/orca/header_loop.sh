#!/bin/sh
# Header tasks on autopilot for one worker (Neon on 2026-12-02 did G20-G28
# this way, with the coordinator merging and handing out each task by hand).
#
#   nohup sh tools/orca/header_loop.sh fable >> build/workers/fable-headers.log 2>&1 &
#   sh tools/orca/header_loop.sh fable --dry-run      # the next task and its brief
#
# Tasks: build/workers/<name>-tasks.tsv rows "G<n> <todo|now|done> <file>: <what> <result>".
# Each round, once the worker is idle (tools/orca/watch_agent.sh):
#   1. merge its commits (tools/merge_worker.sh verifies them all and runs
#      the full build); a refused merge sends the worker the reason once
#      and waits for its fix (a second refusal stops the loop);
#   2. mark the 'now' task done, with its debt before/after;
#   3. take the first 'todo' task; with none left, make one from the file
#      with the most raw offsets in config/rules_check.tsv that nobody holds
#      or reserves (FILE= / AVOID= in build/workers/*.env), not mw/;
#   4. send tools/orca/make_brief.py's header brief, and wait. A usage
#      limit with a reset time on screen is waited out (up to 8 h).
# The task's file goes in the worker's FILE= and every todo file in its
# AVOID= (so OpenCode's debt loop and the batch loops leave them alone).
set -eu
MAIN="$(cd "$(git -C "$(dirname "$0")" rev-parse --path-format=absolute --git-common-dir)/.." && pwd)"
cd "$MAIN"
NAME=$1; DRY=""; [ "${2:-}" = "--dry-run" ] && DRY=1
PY="$MAIN/tools/.venv/Scripts/python.exe"; [ -x "$PY" ] || PY="$MAIN/tools/.venv/bin/python"
ST=build/workers; ENV="$ST/$NAME.env"; TASKS="$ST/$NAME-tasks.tsv"
TAB="$(printf '\t')"
val() { sed -n "s/^$1='\(.*\)'$/\1/p" "$ENV"; }
setv() { if grep -q "^$1=" "$ENV"; then sed -i "s|^$1=.*|$1='$2'|" "$ENV"; else echo "$1='$2'" >> "$ENV"; fi; }
debt() { "$PY" tools/rules_check.py "$1" 2>/dev/null | sed -n 's/.*: \([0-9]*\) raw offsets, \([0-9]*\) alias.*/\1 offsets, \2 aliases/p' | tail -1; }
log() { echo "$(date '+%F %H:%M') $*"; }

new_task() {
  held=$( { sed -n "s/^FILE='\(.*\)'$/\1/p" "$ST"/*.env; sed -n "s/^AVOID='\(.*\)'$/\1/p" "$ST"/*.env | tr ',' '\n'; } 2>/dev/null | sort -u)
  done_files=$(cut -f3 "$TASKS" | sed 's/:.*//' | sort -u)
  grep -v '^#' config/rules_check.tsv | sort -t"$TAB" -k2 -n -r | while IFS="$TAB" read -r f o a; do
    [ "${o:-0}" -ge 5 ] || continue
    case $f in mw/*) continue ;; esac
    printf '%s\n' "$held" | grep -qxF "$f" && continue
    printf '%s\n' "$done_files" | grep -qxF "$f" && continue
    echo "$f $o $a"; break
  done
}

next_id() { "$PY" -c "
import re,sys
ids=[int(m) for m in re.findall(r'^G(\d+)\t', open(sys.argv[1], encoding='utf-8').read(), re.M)]
print(max(ids or [0]) + 1)" "$TASKS"; }

while :; do
  H=$(val HANDLE); B=$(val BUSY); [ -n "$B" ] || B="esc to cancel"
  # wait for the worker to be idle (its current task done, or a limit)
  if [ -z "$DRY" ]; then
    set +e; out=$(sh tools/orca/watch_agent.sh "$H" "$B"); code=$?; set -e
    st=$(echo "$out" | head -1)
    if [ $code -eq 3 ]; then
      secs=$(orca terminal read --terminal "$H" --screen --json 2>/dev/null | "$PY" tools/orca/screen.py wait || true)
      case $secs in
        ''|long*) log "$NAME: usage limit, no reset within 8 h on screen; loop stopped"; setv STATUS quota; exit 3 ;;
        *) log "$NAME: usage limit; waiting $((secs / 60)) min"; setv STATUS quota; sleep "$secs"
           sh tools/orca/send_brief.sh "$H" "Your usage limit has reset: go on with your current task where you left it, then report." >/dev/null || true
           setv STATUS busy; continue ;;
      esac
    elif [ $code -ne 0 ]; then
      log "$NAME: $st; loop stopped"; exit $code
    fi
  fi
  # 1. merge, 2. close the current task
  cur=$(awk -F'\t' '$2=="now" {print $1; exit}' "$TASKS")
  curfile=$(awk -F'\t' '$2=="now" {sub(/:.*/, "", $3); print $3; exit}' "$TASKS")
  if [ -z "$DRY" ] && [ -n "$cur" ]; then
    while [ -e "$ST/merge.lock" ]; do sleep 15; done
    if out=$(sh tools/merge_worker.sh "$NAME" 2>&1); then
      echo "$out" | tail -2
      after=$(debt "$curfile")
      sed -i "s|^$cur${TAB}now${TAB}\(.*\)${TAB}.*\$|$cur${TAB}done${TAB}\1${TAB}$NAME (header_loop): now $after, merged $(date '+%m-%d %H:%M')|" "$TASKS"
      log "$NAME: $cur ($curfile) merged; $after"
      NB_FIXN=0
    else
      echo "$out" | tail -6
      if [ "${NB_FIXN:-0}" -ge 1 ]; then log "$NAME: merge refused twice; loop stopped"; exit 1; fi
      bad=$(echo "$out" | grep -E "^ *[A-Za-z0-9_/]+: MISMATCH" | sed -E 's/^ *//; s/: MISMATCH.*//' | sort -u | tr '\n' ' ')
      sh tools/orca/send_brief.sh "$H" "Your commits were not merged: they break ${bad:-a file that matched before}(check any header you changed with & \$py tools\\includers_check.py; every file including it must match). Fix it here, commit the fix, and report." >/dev/null || true
      log "$NAME: merge refused (${bad:-?}); asked the worker to fix it"
      NB_FIXN=1; continue
    fi
  fi
  # 3. the next task
  nxt=$(awk -F'\t' '$2=="todo" {print $1; exit}' "$TASKS")
  if [ -z "$nxt" ]; then
    t=$(new_task); [ -n "$t" ] || { log "$NAME: no header task left"; exit 0; }
    f=${t%% *}; rest=${t#* }; o=${rest%% *}; a=${rest#* }
    nxt="G$(next_id)"
    printf '%s\t%s\t%s\t\n' "$nxt" "todo" "$f: ($o offsets, $a alias; header_loop)" >> "$TASKS"
  fi
  file=$(awk -F'\t' -v id="$nxt" '$1==id {sub(/:.*/, "", $3); print $3; exit}' "$TASKS")
  what=$(awk -F'\t' -v id="$nxt" '$1==id {sub(/^[^:]*: */, "", $3); print $3; exit}' "$TASKS")
  hdr="src/$file.h"
  brief=$("$PY" tools/orca/make_brief.py header --worker "$NAME" --id "$nxt" --file "$file" \
          --what "${what:-has raw offsets left}; use tools\\includers_check.py before committing" --header "$hdr" | tail -1)
  if [ -n "$DRY" ]; then echo "next: $nxt $file"; echo "$brief"; exit 0; fi
  sed -i "s|^$nxt${TAB}todo${TAB}|$nxt${TAB}now${TAB}|" "$TASKS"
  setv FILE "$file"
  setv AVOID "$(awk -F'\t' '$2=="todo" || $2=="now" {sub(/:.*/, "", $3); print $3}' "$TASKS" | paste -sd, -)"
  sh tools/orca/send_brief.sh "$H" "$brief" >/dev/null || { log "$NAME: brief not sent (terminal $H)"; exit 1; }
  setv STATUS busy
  log "$NAME -> $nxt $file"
  sleep 120
done
