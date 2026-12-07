#!/usr/bin/env python3
"""The coordinator's periodic report, compact, in Spanish, in one call.

    tools/.venv/Scripts/python.exe tools/orca/report.py            # report, and remember it
    tools/.venv/Scripts/python.exe tools/orca/report.py --base 49.76 6.14   # "antes" figures

One command instead of a dozen reads (progress.py, each loop log, each
worker's screen, git log): the coordinator's tokens per report go down several
times (2026-12-06). Prints the game and middleware percentages against the
base and against the last report (build/workers/report-last.json), functions
merged since then, each worker's state and current task in one line, the debt
totals, and alerts only when something needs a person: a loop that should run
and does not, BUILD_FAILED, the panel down, a refused merge.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time

MAIN = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ST = os.path.join(MAIN, "build", "workers")
PY = sys.executable
sys.path.insert(0, os.path.join(MAIN, "tools", "orca"))
import tick  # noqa: E402  (read_env, loop_alive, script_alive)

LAST = os.path.join(ST, "report-last.json")


def run(args, timeout=300):
    try:
        return subprocess.run(args, cwd=MAIN, capture_output=True, text=True, encoding="utf-8",
                              errors="replace", timeout=timeout).stdout
    except (OSError, subprocess.SubprocessError):
        return ""


def tail(path, n=1):
    try:
        lines = [ln for ln in open(path, encoding="utf-8", errors="replace").read().splitlines() if ln.strip()]
        return lines[-n:]
    except OSError:
        return []


def progress():
    out = run([PY, os.path.join(MAIN, "tools", "progress.py")])
    g = re.search(r"^game\s.*?([\d.]+)%", out, re.M)
    m = re.search(r"^middleware\s.*?([\d.]+)%", out, re.M)
    return (float(g.group(1)) if g else None, float(m.group(1)) if m else None)


def short(text, n=90):
    text = re.sub(r"\s+", " ", text).strip()
    return text if len(text) <= n else text[:n - 1] + "…"


def worker_line(name, env):
    st = env.get("STATUS", "?")
    shown = {"busy": "trabajando", "idle": "libre", "paused": "en pausa", "quota": "sin cuota"}.get(st, st)
    what = env.get("FILE", "")
    last = ""
    if env.get("LOOPARGS") and name != "opencode":    # OpenCode runs the debt loop
        alive = tick.loop_alive(name)
        last = (tail(os.path.join(ST, f"{name}-loop.log")) or [""])[0]
        if not alive and st != "paused":
            return f"  ⚠ {name}: bucle PARADO — último: {short(last)}", True
    elif os.path.exists(os.path.join(ST, f"{name}-tasks.tsv")):
        rows = [r.split("\t") for r in open(os.path.join(ST, f"{name}-tasks.tsv"), encoding="utf-8").read().splitlines()]
        now = next((r for r in rows if r[1:2] == ["now"]), None)
        todo = sum(1 for r in rows if r[1:2] == ["todo"])
        if now:
            what = f"{now[0]} {now[2].split(':')[0]} (+{todo} en cola)"
        if st != "paused" and (now or todo) and not tick.script_alive("header_loop.sh", name):
            return f"  ⚠ {name}: bucle de cabeceras PARADO ({what})", True
        last = (tail(os.path.join(ST, f"{name}-headers.log")) or [""])[0]
    if name == "opencode":
        rows = tail(os.path.join(ST, "debt.tsv"), 1)
        if rows:
            p = rows[0].split("\t")
            what = f"alias de {p[2]} ({p[3]}" + (f" → {p[4]})" if len(p) > 4 and p[4] else ")")
        if tick.loop_alive("opencode"):                 # easy functions first (easy_then_debt.sh)
            what = f"funciones fáciles de {env.get('FILE', '?')} (tools/router.py)"
        elif st != "paused" and not tick.script_alive("debt_loop.sh", "opencode"):
            return f"  ⚠ opencode: bucle de deuda PARADO ({what})", True
    model = env.get("PRIMARY") or env.get("MODEL", "")
    return f"  {name} [{shown}] {short(what, 60)}" + (f" — {short(model, 22)}" if model and st != "paused" else ""), False


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--base", nargs=2, type=float, default=[49.76, 6.14], metavar=("GAME", "MW"))
    a = ap.parse_args()
    if sys.platform == "win32":
        sys.stdout.reconfigure(encoding="utf-8")
    prev = {}
    try:
        prev = json.load(open(LAST, encoding="utf-8"))
    except (OSError, ValueError):
        pass
    # A merge in progress deletes build/ok and rebuilds: progress measured then
    # is a half-built tree (a false -0.14 on 2026-12-06). Wait for it, up to
    # 10 min; still missing, the figures are marked provisional and not kept
    # as the next report's base.
    ok = os.path.join(MAIN, "build", "ok")
    for _ in range(40):
        if os.path.exists(ok):
            break
        time.sleep(15)
    provisional = not os.path.exists(ok)
    g, m = progress()
    since = prev.get("time")
    merged = 0
    if since:
        log = run(["git", "log", f"--since=@{int(since)}", "--format=%s"])
        merged = sum(1 for s in log.splitlines() if re.match(r"^[\w/]+: \S+( \(permuter\))?$", s))
    out = [f"Informe {time.strftime('%H:%M')} — juego {a.base[0]:.2f} → {g:.2f} %"
           + (f" ({g - prev['game']:+.2f})" if prev.get("game") is not None and g is not None else "")
           + f" · middleware {a.base[1]:.2f} → {m:.2f} %"
           + (f" ({m - prev['mw']:+.2f})" if prev.get("mw") is not None and m is not None else "")
           + (" (PROVISIONAL: compilación a medias, falta build/ok)" if provisional else "")]
    if since:
        out.append(f"  {merged} funciones fusionadas desde el informe anterior")
    alerts = []
    for fn in sorted(os.listdir(ST)):
        if not fn.endswith(".env"):
            continue
        name = fn[:-4]
        env = tick.read_env(name)
        if env.get("STATUS") == "paused" and name not in ("gemini",):
            continue
        line, bad = worker_line(name, env)
        (alerts if bad else out).append(line)
    sek = (tail(os.path.join(ST, "perm-official.log")) or [""])[0]
    if os.path.getmtime(os.path.join(ST, "perm-official.log")) > time.time() - 3600 if os.path.exists(os.path.join(ST, "perm-official.log")) else False:
        out.append(f"  sektor: {short(sek, 80)}")
    debt = re.search(r"(\d+) raw offsets, (\d+) alias", run([PY, os.path.join(MAIN, "tools", "rules_check.py")]))
    if debt:
        out.append(f"  deuda: {debt.group(1)} desplazamientos, {debt.group(2)} alias")
    if os.path.exists(os.path.join(ST, "BUILD_FAILED")):
        alerts.append("  ⚠ BUILD_FAILED: los bucles están parados hasta arreglar el build")
    if subprocess.run([PY, os.path.join(MAIN, "tools", "orca", "status.py"), "--check"], cwd=MAIN).returncode:
        alerts.append("  ⚠ panel caído (tick.py lo relanza en ≤1 min si corre)")
    if provisional:
        alerts.append("  ⚠ build/ok falta desde hace más de 10 min: fusión larga o compilación rota")
    print("\n".join(out + (["Avisos:"] + alerts if alerts else ["Sin avisos."])))
    if provisional:
        return
    json.dump({"time": time.time(), "game": g, "mw": m}, open(LAST, "w", encoding="utf-8"))


if __name__ == "__main__":
    main()
