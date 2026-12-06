#!/bin/sh
# Everything back after a reboot, from a Windows logon task ("RoR decomp
# workers", made 2026-12-06): Orca opened if it is not (the agents'
# terminals live in it), waited for, then tools/orca/resume.sh --start
# (Docker, the compile server, new agent terminals, the batch loops and
# tick.py, which starts the panel, the header loop and the debt loop).
# Log: build/workers/logon.log.
MAIN="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$MAIN" || exit 1
LOG=build/workers/logon.log
mkdir -p build/workers
{
  echo "== $(date '+%F %H:%M:%S') logon"
  ORCA="$LOCALAPPDATA/Programs/orca/Orca.exe"
  if ! orca terminal list --json >/dev/null 2>&1; then
    [ -x "$(cygpath -u "$ORCA" 2>/dev/null || echo "$ORCA")" ] && cmd //c start "" "$ORCA"
    i=0
    until orca terminal list --json >/dev/null 2>&1; do
      i=$((i + 1)); [ $i -lt 60 ] || { echo "Orca did not answer in 10 min; stopping"; exit 1; }
      sleep 10
    done
    echo "Orca up"
  fi
  sleep 30            # Orca restores its tabs; Docker Desktop starts on its own
  sh tools/orca/resume.sh --start
  echo "== $(date '+%F %H:%M:%S') done"
} >> "$LOG" 2>&1
