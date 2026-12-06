#!/usr/bin/env python3
"""Wake workers up after a quota reset, without the coordinator.

    tools/.venv/Scripts/python.exe tools/orca/tick.py            # one pass
    tools/.venv/Scripts/python.exe tools/orca/tick.py --dry-run  # say what it would do
    tools/.venv/Scripts/python.exe tools/orca/tick.py --loop 600 # a pass every 10 min

For every build/workers/<name>.env not marked paused (STATUS='paused' is
the owner's or the coordinator's decision and is left alone):

- A loop worker (LOOPARGS set): if its next_batch.sh loop is not running,
  the last line of its log says it stopped on a quota limit, and RESUME has
  passed, the loop is started again with --new. Any other stop (a refused
  merge, no functions left, build/workers/BUILD_FAILED) needs a person.
- A task worker (a 'now' row in <name>-tasks.tsv, no loop): when its screen
  shows a usage limit, STATUS becomes quota and RESUME the reset time the
  screen gives; once RESUME has passed and the screen is idle, it gets one
  short message to go on with that task (at most every 30 min).

Each action goes to build/workers/tick.log (the bars show its last line).
"""
import os
import re
import subprocess
import sys
import time

MAIN = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ST = os.path.join(MAIN, "build", "workers")
PY = sys.executable
LOG = os.path.join(ST, "tick.log")
NUDGE_EVERY = 30 * 60
SH = r"C:\Program Files\Git\bin\sh.exe" if os.name == "nt" else "sh"


def log(msg):
    line = f"{time.strftime('%F %H:%M')} {msg}"
    print(line)
    with open(LOG, "a", encoding="utf-8") as f:
        f.write(line + "\n")


def read_env(name):
    env = {}
    try:
        for ln in open(os.path.join(ST, f"{name}.env"), encoding="utf-8", errors="replace"):
            m = re.match(r"^(\w+)='(.*)'\s*$", ln)
            if m:
                env[m.group(1)] = m.group(2)
    except OSError:
        pass
    return env


def set_env(name, **kv):
    path = os.path.join(ST, f"{name}.env")
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    for k, v in kv.items():
        v = str(v).replace("'", "")
        for i, ln in enumerate(lines):
            if ln.startswith(f"{k}="):
                lines[i] = f"{k}='{v}'"
                break
        else:
            lines.append(f"{k}='{v}'")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def run(args, stdin=None):
    try:
        return subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace",
                              input=stdin, timeout=120).stdout
    except (OSError, subprocess.TimeoutExpired):
        return ""


def screen_json(handle):
    return run(["orca", "terminal", "read", "--terminal", handle, "--screen", "--json"])


def screen_text(js):
    import json
    try:
        return "\n".join(json.loads(js)["result"]["terminal"]["tail"])
    except (ValueError, KeyError, TypeError):
        return ""


def loop_alive(name):
    """A next_batch.sh loop for this worker (its run/ copy or the original)."""
    if os.name == "nt":
        out = run(["powershell", "-NoProfile", "-Command",
                   "Get-CimInstance Win32_Process | ForEach-Object { $_.CommandLine }"])
    else:
        out = run(["ps", "-eo", "args"])
    return any(re.search(rf"next_batch(\.{name})?\.sh\"?\s+{name}\b", ln) for ln in out.splitlines())


def script_alive(script, name):
    """Whether tools/orca/<script> <name> runs (the header and debt loops)."""
    if os.name == "nt":
        # one line per process: a launching shell's command line has newlines
        out = run(["powershell", "-NoProfile", "-Command",
                   "Get-CimInstance Win32_Process | ForEach-Object { ($_.CommandLine -replace '[\r\n]+', ' ') }"])
    else:
        out = run(["ps", "-eo", "args"])
    # not a shell that only launched it ("bash -c '... nohup sh tools/orca/...'"):
    # those stay listed with the script's name in their command line
    return any(re.search(rf"{re.escape(script)}\"?\s+{name}\b", ln) and " -c " not in ln
               for ln in out.splitlines())


def side_loops(dry):
    """The loops that are not next_batch.sh ones, started again when they died
    (a reboot on 2026-12-03 left them all down for three days): the header
    loop of a worker with an open task (header_loop.sh, tasks 'now'/'todo'),
    and OpenCode's debt loop (debt_loop.sh) unless opencode is paused."""
    for fn in sorted(os.listdir(ST)):
        if not fn.endswith("-tasks.tsv"):
            continue
        name = fn[:-len("-tasks.tsv")]
        env = read_env(name) if os.path.exists(os.path.join(ST, f"{name}.env")) else {}
        if env.get("STATUS") == "paused" or env.get("LOOPARGS"):
            continue
        rows = open(os.path.join(ST, fn), encoding="utf-8", errors="replace").read().splitlines()
        if not any(r.split("\t")[1:2] in (["now"], ["todo"]) for r in rows):
            continue
        if not script_alive("header_loop.sh", name):
            log(f"{name}: header loop not running: started{' (dry run)' if dry else ''}")
            if not dry:
                subprocess.Popen([SH, "-c", f"nohup sh tools/orca/header_loop.sh {name} >> build/workers/{name}-headers.log 2>&1 &"], cwd=MAIN)
    if os.path.exists(os.path.join(ST, "opencode.env")) and read_env("opencode").get("STATUS") != "paused" \
            and not script_alive("debt_loop.sh", "opencode") \
            and not script_alive("easy_then_debt.sh", "opencode") and not loop_alive("opencode"):
        log(f"opencode: debt loop not running: started{' (dry run)' if dry else ''}")
        if not dry:
            subprocess.Popen([SH, "-c", "nohup sh tools/orca/debt_loop.sh opencode >> build/workers/opencode-debt.log 2>&1 &"], cwd=MAIN)


def resume_passed(resume):
    """RESUME is 'HH:MM' (today, or tomorrow if that is far behind) or empty."""
    m = re.match(r"~?(\d{1,2}):(\d{2})", resume or "")
    if not m:
        return not resume
    now = time.localtime()
    target = now.tm_hour * 60 + now.tm_min
    when = int(m.group(1)) * 60 + int(m.group(2))
    # a reset at 01:00 seen at 23:00 is tomorrow: passed only if within 12 h behind
    return 0 <= (target - when) % (24 * 60) < 12 * 60


def nightly(dry):
    """tools/nightly_check.sh once a day, at 03:00 or later (configure from
    scratch and a full build in a spare worktree)."""
    path = os.path.join(ST, "nightly.log")
    today = time.strftime("%F")
    try:
        done = today in open(path, encoding="utf-8", errors="replace").read().splitlines()[-1]
    except (OSError, IndexError):
        done = False
    if done or time.localtime().tm_hour < 3:
        return
    log(f"nightly check started{' (dry run)' if dry else ''}")
    if not dry:
        with open(path, "a", encoding="utf-8") as f:
            f.write(f"{today} {time.strftime('%H:%M')} nightly: started\n")
        subprocess.Popen([SH, "-c", "nohup sh tools/nightly_check.sh >/dev/null 2>&1 &"], cwd=MAIN)
        # what the workers learned back into what they read (technique digest, HARD.md)
        subprocess.Popen([SH, "-c", "nohup sh tools/orca/nightly_docs.sh >/dev/null 2>&1 &"], cwd=MAIN)
        # and the tools' health with fresh m2c drafts (tools/health.py --refresh)
        subprocess.Popen([SH, "-c", f'nohup "{PY}" tools/health.py --refresh >/dev/null 2>&1 &'], cwd=MAIN)


def panel(dry):
    """The progress panel (tools/orca/status.py, http://127.0.0.1:8765): started
    again when it does not answer or its collector stopped (checked every
    minute by the loop, so a dead panel is back within a minute)."""
    py = os.path.join(MAIN, "tools", ".venv", "Scripts", "python.exe")
    py = py if os.path.exists(py) else PY
    script = os.path.join(MAIN, "tools", "orca", "status.py")
    if subprocess.run([py, script, "--check"], capture_output=True).returncode == 0:
        return
    log(f"panel: not answering, started again{' (dry run)' if dry else ''}")
    if not dry:
        logf = os.path.join(ST, "status-panel.log").replace("\\", "/")
        subprocess.Popen([SH, "-c", f'nohup "{py}" "{script}" >> "{logf}" 2>&1 &'], cwd=MAIN)


def tick(dry):
    nightly(dry)
    try:
        side_loops(dry)
    except Exception as e:      # never let it stop the workers' ticks
        log(f"side loops: {e}")
    if os.path.exists(os.path.join(ST, "BUILD_FAILED")):
        log("BUILD_FAILED present: nothing restarted")
        return
    for fn in sorted(os.listdir(ST)):
        if not fn.endswith(".env"):
            continue
        name = fn[:-4]
        env = read_env(name)
        status = env.get("STATUS", "")
        if status == "paused" or not env.get("HANDLE"):
            continue
        tasks = os.path.join(ST, f"{name}-tasks.tsv")
        now_task = None
        if os.path.exists(tasks):
            for ln in open(tasks, encoding="utf-8", errors="replace"):
                p = ln.rstrip("\n").split("\t")
                if len(p) >= 3 and p[1] == "now":
                    now_task = p
        if now_task and script_alive("header_loop.sh", name):
            continue                    # its header loop resumes it after a limit
        if env.get("LOOPARGS") and not now_task:
            if loop_alive(name):
                continue
            last = ""
            try:
                last = open(os.path.join(ST, f"{name}-loop.log"), encoding="utf-8",
                            errors="replace").read().rstrip().splitlines()[-1]
            except (OSError, IndexError):
                pass
            cmd = f'nohup sh tools/orca/next_batch.sh {name} {env["LOOPARGS"]} --new >> build/workers/{name}-loop.log 2>&1 &'
            if "out of quota" in last and resume_passed(env.get("RESUME", "")):
                log(f"{name}: loop stopped on quota, reset passed: restarting{' (dry run)' if dry else ''}")
                if not dry:
                    subprocess.Popen([SH, "-c", cmd], cwd=MAIN)
            elif "cannot read its terminal" in last or "stale handle" in last:
                # Orca gave the agent a new terminal (a restart, an update):
                # resume.sh looks the handle up again by worktree; then the
                # loop goes on (Codex sat stopped for hours on 2026-12-01)
                log(f"{name}: loop stopped on a stale terminal handle: refreshing it and restarting"
                    f"{' (dry run)' if dry else ''}")
                if not dry:
                    run([SH, os.path.join(MAIN, "tools", "orca", "resume.sh")])
                    subprocess.Popen([SH, "-c", cmd], cwd=MAIN)
            continue
        if not now_task:
            continue
        js = screen_json(env["HANDLE"])
        lines = screen_text(js).splitlines()
        tail = "\n".join(lines[-12:])
        busy = env.get("BUSY") and re.search(env["BUSY"], tail)
        if busy:
            if status != "busy" and not dry:
                set_env(name, STATUS="busy", RESUME="")
            continue
        # Only a limit in the last lines counts: an old one stays in the
        # scrollback after the agent went back to work.
        import json
        recent = json.dumps({"result": {"terminal": {"tail": lines[-8:]}}})
        # a reset time alone is not a limit (Codex's /status prints "resets
        # 1:22 AM" with 52 % left): the screen must say the limit was hit
        hit = re.search(r"usage limit|quota (reached|exceeded)|limit reached|try again at|Resets in \d", "\n".join(lines[-8:]), re.I)
        secs = run([PY, os.path.join(MAIN, "tools", "orca", "screen.py"), "wait"], stdin=recent).strip() if hit else ""
        if secs and not secs.startswith("long") and status != "quota":
            when = time.strftime("%H:%M", time.localtime(time.time() + int(secs)))
            log(f"{name}: usage limit on screen, back at {when}")
            if not dry:
                set_env(name, STATUS="quota", RESUME=when)
            continue
        if status == "quota" and not resume_passed(env.get("RESUME", "")):
            continue
        last = float(env.get("NUDGED") or 0)
        if time.time() - last < NUDGE_EVERY:
            continue
        if status != "quota":
            # only a worker that waited out a usage limit is nudged; one that
            # is idle otherwise has reported (or is between two steps: the
            # busy marker blinks), and the coordinator reads it
            continue
        tid, title = now_task[0], now_task[2]
        note = now_task[3] if len(now_task) > 3 else ""
        brief = re.search(r"brief ([\w.\-]+)", note)
        msg = (f"Your quota is back: continue with task {tid} ({title}) where you left it, same rules and "
               f"commit lines (Technique:/Blocker:)"
               + (f", brief build/workers/{brief.group(1)}" if brief else "")
               + ". Check git status and git log first. Report when the task is done or your quota runs low.")
        log(f"{name}: idle after its reset on task {tid}: nudged{' (dry run)' if dry else ''}")
        if not dry:
            run([SH, os.path.join(MAIN, "tools", "orca", "send_brief.sh"), env["HANDLE"], msg])
            set_env(name, STATUS="busy", RESUME="", NUDGED=int(time.time()))


def main():
    dry = "--dry-run" in sys.argv
    if "--loop" in sys.argv:
        every = int(sys.argv[sys.argv.index("--loop") + 1])
        while True:
            tick(dry)
            for _ in range(max(1, every // 60)):
                try:
                    panel(dry)
                except Exception as e:          # the panel must never stop the workers' ticks
                    log(f"panel check failed: {e}")
                time.sleep(60)
    tick(dry)
    panel(dry)


if __name__ == "__main__":
    main()
