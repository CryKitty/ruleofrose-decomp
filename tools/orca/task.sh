#!/bin/sh
# Keep a task worker's bar in step (build/workers/<name>-tasks.tsv and the
# FILE/STATUS of <name>.env), instead of editing them by hand.
#
#   tools/orca/task.sh <name> start <id> ["note"]   # the task is now under way
#   tools/orca/task.sh <name> done  <id> ["note"]   # finished (note: the result)
#   tools/orca/task.sh <name> add   <id> "title" ["note"]   # a new todo row
#
# start also sets the worker busy on that task (FILE='<id>: <title>');
# done leaves it idle. Rows are: id, state (todo|now|done), title, note.
set -eu
cd "$(dirname "$0")/../.."
NAME=$1; ACT=$2; ID=$3; shift 3
T=build/workers/$NAME-tasks.tsv; ENV=build/workers/$NAME.env
[ -f "$ENV" ] || { echo "no $ENV"; exit 2; }
touch "$T"
setrow() {  # $1 state, $2 note (empty keeps the old one)
  awk -F'\t' -v OFS='\t' -v id="$ID" -v st="$1" -v note="$2" \
    '$1 == id { $2 = st; if (note != "") $4 = note; found = 1 } { print } END { exit !found }' "$T" > "$T.tmp" \
    || { rm -f "$T.tmp"; echo "no task $ID in $T"; exit 1; }
  mv "$T.tmp" "$T"
}
setenv() {  # $1 var, $2 value
  if grep -q "^$1=" "$ENV"; then
    v=$(printf '%s' "$2" | sed "s/'/'\\\\''/g; s/[&|]/\\\\&/g")
    sed -i "s|^$1=.*|$1='$v'|" "$ENV"
  else
    printf "%s='%s'\n" "$1" "$2" >> "$ENV"
  fi
}
case $ACT in
  add)
    TITLE=${1:?title}; NOTE=${2:-}
    printf '%s\ttodo\t%s\t%s\n' "$ID" "$TITLE" "$NOTE" >> "$T" ;;
  start)
    setrow now "${1:-}"
    title=$(awk -F'\t' -v id="$ID" '$1 == id { print $3 }' "$T")
    setenv FILE "$ID: $title"; setenv STATUS busy; setenv BATCH ""; setenv RESUME ""
    setenv TASK "$ID"; setenv SENT "$(date +%s)" ;;
  done)
    setrow done "${1:-}"
    setenv STATUS idle; setenv FILE ""; setenv TASK "" ;;
  *) echo "unknown action $ACT"; exit 2 ;;
esac
echo "$NAME $ACT $ID"
