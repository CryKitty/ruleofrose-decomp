#!/usr/bin/env python3
"""The progress panel: collects each block of tools/orca/bars.py on its own
clock and serves it as a local web page that cannot freeze.

    tools/.venv/Scripts/python.exe tools/orca/status.py            # collect + serve http://127.0.0.1:8765
    tools/.venv/Scripts/python.exe tools/orca/status.py --port 8766
    tools/.venv/Scripts/python.exe tools/orca/status.py --check    # exit 0 if a panel answers and is fresh

Why: bars.py --watch ran every source (orca screens, progress.py, git in
each worktree, ps) one after the other in one loop, each with a 20 s
timeout, and any exception ended the loop: the tab froze or stopped with no
sign. Here every block runs in its own thread at its own interval; a block
still running is not started twice, a block that fails or hangs keeps its
last good text and is marked old (with the error), and the others go on.
The page only reads /status.json (no commands), every 5 s, and shows the
age of the data: red when the collector stopped answering. tools/orca/tick.py
restarts the panel when --check fails. Also written to
build/workers/status.json (atomically) for other tools.
"""
import argparse
import html
import json
import os
import re
import sys
import threading
import time
import traceback
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bars  # noqa: E402

ST = bars.ST
OUT = os.path.join(ST, "status.json")
PAGE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "panel.html")
PORT = 8765
STALE_AFTER = 120            # a block older than this many seconds past its interval is "old"


# ---- blocks: (key, title, interval s, function returning bars-style lines)

def blk_header():
    b, p = bars.progress()
    s = bars.session(False)
    mw = re.search(r"^middleware\s.*?([\d,]+) / ([\d,]+)\s+([\d.]+)%",
                   bars.run([bars.PY, os.path.join(bars.MAIN, "tools", "progress.py")]), re.M)
    out = []
    if b is not None:
        out.append(f" {bars.col('Juego', 'bold')}       {bars.bar(p, 40, 'cyan')}  {bars.col(f'{p:.2f} %', 'bold')}"
                   + (bars.col(f"   hoy +{p - s[2]:.2f} %  (+{b - s[1]:,} bytes)", "green") if s else ""))
    if mw:
        mp = float(mw.group(3))
        out.append(f" {bars.col('Middleware', 'bold')}  {bars.bar(mp, 40, 'magenta')}  {bars.col(f'{mp:.2f} %', 'bold')}"
                   + bars.col(f"   {mw.group(1)} de {mw.group(2)} bytes", "dim"))
    STATE["summary"] = {"game": p, "game_bytes": b, "middleware": float(mw.group(3)) if mw else None,
                        "session_start": s[2] if s else None}
    return out


def blk_workers():
    idle = bars.terminals()
    envs = [(fn[:-4], bars.read_env(os.path.join(ST, fn))) for fn in sorted(os.listdir(ST)) if fn.endswith(".env")]
    envs.sort(key=lambda e: e[1].get("STATUS") != "busy")
    out = []
    for name, env in envs:
        try:
            lines = bars.worker(name, env, idle)
        except Exception as e:                       # one broken .env must not hide the others
            lines = [f" {name}: " + bars.col(f"error: {e}", "red")]
        out.extend(lines)
        if len(lines) > 1:
            out.append("")
    return out


def blk_background():
    out = []
    for log_name, fn in (("cpp-perm.log", bars.cpp_perm), ("mnudiary-perm.log", bars.mnudiary_perm),
                         ("perm-official.log", bars.perm_official), ("perm-loop.log", bars.permuter),
                         ("auto-run.log", bars.auto_m2c), ("twin-sweep.log", bars.twin_sweeps),
                         ("flag-sweep.log", bars.flag_sweep), ("regalloc-triage.log", bars.triage_bar),
                         ("tick.log", bars.tick_bar)):
        if not bars.recent(log_name, bars.STALE_HOURS):
            continue
        try:
            part = fn()
        except Exception as e:
            part = [f" {log_name}: " + bars.col(f"error: {e}", "red")]
        if part:
            out += ([""] if out else []) + part
    try:
        res = bars.research()
        if res:
            out += ([""] if out else []) + res
    except Exception:
        pass
    return out


def blk_coord():
    try:
        if not bars.recent("coord-tasks.tsv", 6):
            return []
    except Exception:
        return []
    return bars.task_rows("coord") or []


def blk_hard():
    """Counts from notes/HARD.md and config/impossible.tsv (files only)."""
    root = bars.MAIN
    out = []
    try:
        hard = open(os.path.join(root, "notes", "HARD.md"), encoding="utf-8").read()
        m = re.search(r"^(\d+) functions\.", hard, re.M)
        out.append(f" HARD.md       {bars.col(m.group(1) if m else '?', 'yellow')} funciones difíciles"
                   + bars.col("  (tools/hard.py)", "dim"))
    except OSError:
        pass
    try:
        kinds = {}
        for ln in open(os.path.join(root, "config", "impossible.tsv"), encoding="utf-8"):
            p = ln.split("\t")
            if len(p) > 2 and not ln.startswith("#"):
                kinds[p[2]] = kinds.get(p[2], 0) + 1
        out.append(" imposibles    " + bars.col(f"{kinds.get('vu0', 0)} VU0 · {kinds.get('system', 0)} sistema", "red")
                   + bars.col(f"   sospechosas: {kinds.get('mmi', 0)} MMI · {kinds.get('fpacc', 0)} FPU", "dim"))
    except OSError:
        pass
    try:
        # tools/oracle.py (nightly): near misses that already behave like the
        # game's code (good enough for the port), and those that do not
        res = {}
        for ln in open(os.path.join(root, "build", "oracle.tsv"), encoding="utf-8"):
            p = ln.rstrip("\n").split("\t")
            if len(p) > 2 and not ln.startswith("#"):
                res[p[2]] = res.get(p[2], 0) + 1
        out.append(" oráculo       " + bars.col(f"{res.get('same', 0)} casi resueltas se comportan igual", "green")
                   + " · " + bars.col(f"{res.get('different', 0)} distintas", "red" if res.get("different") else "dim")
                   + bars.col(f" · {res.get('unsupported', 0)} sin probar  (build/oracle.tsv)", "dim"))
    except OSError:
        pass
    try:
        n = sum(1 for _ in open(os.path.join(ST, "sektor-leads.tsv"), encoding="utf-8"))
        out.append(f" pistas Sektor {bars.col(str(n), 'cyan')}" + bars.col("  (build/workers/sektor-leads.tsv)", "dim"))
    except OSError:
        pass
    return out


def blk_health():
    """tools/health.py (run here every 30 min, cached data only): files where
    a tool stopped working (no m2c draft, candidates that do not build,
    Sektor preparing nothing, assembler errors)."""
    bars.run([bars.PY, os.path.join(bars.MAIN, "tools", "health.py"), "--json"])
    try:
        rep = json.load(open(os.path.join(ST, "health.json"), encoding="utf-8"))
    except (OSError, ValueError):
        return [bars.col(" health.json no disponible", "yellow")]
    bad = sorted((r for r in rep if r["flags"]), key=lambda r: -r["todo"])
    left = [r for r in rep if r["todo"]]
    drafted = [r for r in left if r["drafts"] is not None]
    out = [f" {len(rep)} archivos empezados · borradores m2c: "
           + bars.col(f"{sum(r['drafts'] for r in drafted)} de {sum(r['todo'] for r in drafted)}", "green")
           + " funciones · " + (bars.col(f"{len(bad)} con avisos", "red") if bad else bars.col("sin avisos", "green"))]
    for r in bad[:8]:
        out.append(f"   {r['file']:26} {r['todo']:3} pend.  " + bars.col("; ".join(r["flags"]), "red"))
    if len(bad) > 8:
        out.append(bars.col(f"   ... y {len(bad) - 8} más (tools/health.py)", "dim"))
    return out


def blk_session():
    rows = bars.stats()
    s = bars.session(False)
    out = []
    if s:
        exact, near = bars.merged_since(s[0])
        out.append(f" desde {s[0][5:]}:  fusionadas {bars.col(str(exact), 'green')} funciones exactas"
                   + bars.col(f"  ·  {near} intentos 'casi' guardados", "dim"))
    by = {}
    week = time.strftime("%Y-%m-%d %H:%M", time.localtime(time.time() - 7 * 86400))
    for r in rows:
        if r.get("time", "") < week:
            continue
        m = r.get("model", "").removeprefix("auto · ").strip() or "?"
        by.setdefault(m, [0, 0, 0])
        by[m][0] += r["exact"]
        by[m][1] += r["minutes"]
        by[m][2] += int(r.get("bytes", 0) or 0)
    rank = sorted(((by_ / (mi / 60), e, mi, m) for m, (e, mi, by_) in by.items() if mi >= 30), reverse=True)
    if rank:
        out.append("")
        out.append(bars.col(" Rendimiento (7 días)", "bold"))
        top = rank[0][0]
        for rate, e, mi, m in rank[:5]:
            out.append(f"   {m:<28} {bars.bar(100 * rate / top, 16, 'magenta')} {rate:6,.0f} B/h"
                       + bars.col(f"   {e} funciones en {mi / 60:.0f} h", "dim"))
    return out


BLOCKS = [("header", "PROGRESO", 300, blk_header),
          ("workers", "WORKERS", 20, blk_workers),
          ("background", "EN SEGUNDO PLANO", 20, blk_background),
          ("hard", "DIFÍCILES E IMPOSIBLES", 120, blk_hard),
          ("health", "SALUD DE LAS HERRAMIENTAS", 1800, blk_health),
          ("coord", "COORDINADOR (Claude)", 60, blk_coord),
          ("session", "SESIÓN", 180, blk_session)]

STATE = {"started": time.time(), "heartbeat": 0, "summary": {}, "blocks": {}}
LOCK = threading.Lock()


ANSI = re.compile(r"\x1b\[(\d+)m")
CLASSES = {"31": "red", "32": "green", "33": "yellow", "2": "dim", "1": "bold", "36": "cyan", "35": "magenta"}


def to_html(lines):
    """bars' ANSI colours as <span class=...>, the rest escaped."""
    out = []
    for ln in lines:
        parts, depth, pos = [], 0, 0
        for m in ANSI.finditer(ln):
            parts.append(html.escape(ln[pos:m.start()]))
            code = m.group(1)
            if code == "0":
                parts.append("</span>" * depth)
                depth = 0
            elif code in CLASSES:
                parts.append(f'<span class="{CLASSES[code]}">')
                depth += 1
            pos = m.end()
        parts.append(html.escape(ln[pos:]) + "</span>" * depth)
        out.append("".join(parts))
    return "\n".join(out)


def run_block(key, fn):
    t0 = time.time()
    try:
        lines = fn()
        with LOCK:
            STATE["blocks"][key].update(html=to_html(lines), updated=time.time(), error=None,
                                        took=round(time.time() - t0, 1))
    except Exception as e:
        with LOCK:
            STATE["blocks"][key].update(error=f"{type(e).__name__}: {e}", failed=time.time(),
                                        trace=traceback.format_exc()[-600:])
    finally:
        with LOCK:
            STATE["blocks"][key]["running"] = False


def snapshot():
    now = time.time()
    with LOCK:
        blocks = []
        for key, title, every, _ in BLOCKS:
            b = dict(STATE["blocks"][key])
            age = now - b["updated"] if b.get("updated") else None
            b.update(key=key, title=title, every=every, age=None if age is None else round(age),
                     old=age is None or age > every + STALE_AFTER)
            b.pop("trace", None)
            blocks.append(b)
        return {"now": now, "heartbeat": STATE["heartbeat"], "summary": STATE["summary"], "blocks": blocks}


def collector():
    pool = ThreadPoolExecutor(max_workers=len(BLOCKS))
    nxt = {key: 0 for key, *_ in BLOCKS}
    while True:
        now = time.time()
        for key, _, every, fn in BLOCKS:
            with LOCK:
                busy = STATE["blocks"][key].get("running")
            if now >= nxt[key] and not busy:
                with LOCK:
                    STATE["blocks"][key]["running"] = True
                    STATE["blocks"][key]["started"] = now
                pool.submit(run_block, key, fn)
                nxt[key] = now + every
        with LOCK:
            STATE["heartbeat"] = now
        try:
            tmp = OUT + ".tmp"
            with open(tmp, "w", encoding="utf-8") as f:
                json.dump(snapshot(), f)
            os.replace(tmp, OUT)
        except OSError:
            pass
        time.sleep(2)


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path.startswith("/status.json"):
            body = json.dumps(snapshot()).encode()
            ctype = "application/json"
        elif self.path in ("/", "/index.html"):
            body = open(PAGE, "rb").read()
            ctype = "text/html; charset=utf-8"
        else:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass


def check(port):
    """0 when a panel answers on the port with a heartbeat under 60 s."""
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/status.json", timeout=5) as r:
            d = json.loads(r.read())
        return 0 if d["now"] - d["heartbeat"] < 60 else 1
    except Exception:
        return 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--port", type=int, default=PORT)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    if a.check:
        sys.exit(check(a.port))
    if check(a.port) == 0:
        sys.exit(f"a panel already answers on http://127.0.0.1:{a.port}")
    for key, *_ in BLOCKS:
        STATE["blocks"][key] = {"html": "", "updated": None, "error": None, "running": False}
    threading.Thread(target=collector, daemon=True).start()
    srv = ThreadingHTTPServer(("127.0.0.1", a.port), Handler)
    print(f"panel: http://127.0.0.1:{a.port}", flush=True)
    srv.serve_forever()


if __name__ == "__main__":
    main()
