#!/bin/sh
# decomp.dev progress report: per-function matched code, by objdiff.
#
#   sh tools/objdiff_report.sh          # build/objdiff objects, then report.json
#
# configure.py writes objdiff.json and the `objdiff` ninja target: for each
# file of config/splits.tsv its whole-file asm assembled (the target) and, if
# it has src/<file>.cpp, that file compiled with -DPERMUTER, so functions still
# in asm are missing instead of counted as matched (the base). objdiff-cli
# (in the ror-build image) compares them and writes report.json at the repo
# root. That file is committed: the GitHub workflow (.github/workflows/
# progress.yml) uploads it as an artifact for decomp.dev, because CI cannot
# build without the game's ELF. Run it before a push (with tools/docs_sync.py).
set -e
cd "$(dirname "$0")/.."
sh tools/dock ninja objdiff >/dev/null
sh tools/dock objdiff-cli report generate -p . -o report.json -f json-pretty
sh tools/dock python3 -c '
import json
r = json.load(open("report.json"))
m = r.get("measures", {})
print("report.json: matched code %.2f %% (%s of %s bytes), %s of %s functions" % (
    float(m.get("matched_code_percent", 0)), m.get("matched_code", "?"), m.get("total_code", "?"),
    m.get("matched_functions", "?"), m.get("total_functions", "?")))
for c in r.get("categories", []):
    cm = c.get("measures", {})
    print("  %-12s %.2f %%" % (c.get("id"), float(cm.get("matched_code_percent", 0))))
'
