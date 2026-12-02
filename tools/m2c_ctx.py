#!/usr/bin/env python3
"""A typed m2c context for one file: its headers' classes as C structs and
real prototypes, so m2c's draft reads `p->m_radius`, not M2C_FIELD offsets.

    tools/.venv/Scripts/python.exe tools/m2c_ctx.py unk/MnuPBook            # build (cached), print the path
    tools/.venv/Scripts/python.exe tools/m2c_ctx.py unk/MnuPBook func_X     # and print the typed draft of func_X
    tools/.venv/Scripts/python.exe tools/m2c_ctx.py --stats unk/MnuPBook ... # M2C_FIELDs plain vs typed, per file

auto_m2c's global context (build/auto/context.c) gives m2c every function's
parameter count with plain types (ints and void *), which is what its
mechanical translation needs. This one is for the worker's draft
(tools/work.py shows it in the scratch file): the file's own #includes and
top-level declarations, preprocessed in the ror-build image and turned into
plain C by tools/perm_official.py's converter (classes -> flattened structs,
methods dropped), plus the global prototypes for the functions it does not
declare, with `this` typed as its class for methods (Class__vfunc_NN and
g++ mangled names) when the class is a struct here. Function bodies are left
out. A context m2c rejects is not used (None): work.py falls back to the
plain draft.

Cache: build/auto/ctx/<file>.c, rebuilt when src/<file>.cpp, a header under
src/ or include/, or the global signatures change.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import auto_m2c as auto  # noqa: E402
import perm_official as po  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CACHE = ROOT / "build/auto/ctx"
ANCHOR = "m2c_ctx_anchor"


def newest_input(name):
    paths = [ROOT / "src" / f"{name}.cpp", auto.SIGS]
    paths += list((ROOT / "src").rglob("*.h")) + list((ROOT / "include").rglob("*.h"))
    return max(p.stat().st_mtime for p in paths if p.exists())


def raw_text(name):
    """The file's includes and top-level declarations as C (what
    perm_official.raw_source makes for an attempt), and an anchor function
    so the converter has something to keep."""
    text = (ROOT / "src" / f"{name}.cpp").read_text(encoding="utf8", errors="replace")
    c_file = po.is_c(name)
    out = [f'#line 1 "{name}.cpp"', "#define ROR_H", '#include "target.h"',
           "#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))",
           "typedef unsigned int size_t;", "#define ASM_NOTHROW",
           "#define ASSERT(e) ((void)0)", "#define ASSERT_S(e, str) ((void)0)"]
    for kind, it in po.top_items(text):
        if kind == "pp":
            if re.match(r"#\s*define\s", it) and "M2C_FIELD" not in it and "PS2_REG" not in it:
                out.append(it)
            inc = re.match(r'#\s*include\s+"([^"]+)"', it)
            if inc and inc.group(1) not in ("include_asm.h", "ror.h", "target.h") \
                    and ((ROOT / "src" / inc.group(1)).exists() or (ROOT / "src" / Path(name).parent / inc.group(1)).exists()):
                out.append(it)
        elif kind == "decl" and "INCLUDE_ASM" not in it and "INCLUDE_RODATA" not in it \
                and not it.lstrip().startswith(("using", "static_assert", "STATIC_ASSERT", "template")):
            out.append(it if c_file else po.plain_c(it))
    out.append(f"void {ANCHOR}(void) {{ }}")
    body = "\n".join(out)
    tags = sorted(set(re.findall(r"\b(struct|union)\s+(?:(?:__attribute__\s*\(\(.*?\)\)|ALIGNED\(\d+\))\s*)?"
                                 r"([A-Za-z_]\w*)\s*\{", body)))
    return "\n".join(out[:8] + [f"typedef {k} {t} {t};" for k, t in tags] + out[8:]) + "\n"


def preprocess(name, raw):
    d = CACHE / "work"
    d.mkdir(parents=True, exist_ok=True)
    (d / "raw.c").write_text(raw, encoding="utf8", newline="\n")
    rel = d.relative_to(ROOT).as_posix()
    code, out = po.dock(f"set -e; T=/tmp/c; rm -rf $T; mkdir -p $T/src; cp -r /work/include $T/; "
                        f"(cd /work/src && find . -name '*.h' | tar cf - -T -) | (cd $T/src && tar xf -); "
                        f"cp /work/{rel}/raw.c $T/; cd $T && ee-cc {po.configure.COMPILER} -E -P -x c "
                        f"-Iinclude -Isrc -Isrc/{Path(name).parent.as_posix()} raw.c -o pre.c; cp pre.c /work/{rel}/")
    if code or not (d / "pre.c").exists():
        return None
    return (d / "pre.c").read_text(encoding="utf8", errors="replace")


def method_class(fn):
    """The class a method label belongs to: Class__vfunc_NN, or g++ 2.x's
    name__<n>Class... ; None for a plain function."""
    m = re.match(r"^([A-Za-z_]\w*?)__vfunc_\d+$", fn)
    if m:
        return m.group(1)
    m = re.match(r"^(?:\w+?)__(\d+)([A-Za-z_]\w*)", fn)
    if m and len(m.group(2)) >= int(m.group(1)):
        return m.group(2)[:int(m.group(1))]
    return None


def fix_incomplete(text, sizes):
    """A struct member of a struct type with no definition here (m2c: "Tried
    to use struct X before it is defined"): with a known size (STATIC_ASSERT)
    the type is defined as that many opaque bytes; without one the
    containing struct is cut at that member, so the fields before it keep
    their names and the ones after stay offsets (never a wrong name)."""
    defined = set(re.findall(r"\bstruct\s+([A-Za-z_]\w*)\s*(?:__attribute__\s*\(\(.*?\)\)\s*)?\{", text))
    named = dict(re.findall(r"\btypedef\s+struct\s+([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*;", text))
    alias = {v: k for k, v in named.items()}
    missing = lambda t: alias.get(t, t) not in defined  # noqa: E731
    added = []
    for tag in sorted({alias.get(t, t) for t in alias} - defined):
        if tag in sizes:
            added.append(f"struct {tag} {{ char _opaque[{sizes[tag]:#x}]; }};")
            defined.add(tag)
    member = re.compile(r"^[ \t]+(?:struct\s+)?([A-Za-z_]\w*)\s+[A-Za-z_]\w*\s*(?:\[[^\]]*\]\s*)*;", re.M)

    def cut(m):
        body = m.group(2)
        for mm in member.finditer(body):
            if mm.group(1) in alias or mm.group(1) in named:
                if missing(mm.group(1)):
                    return m.group(1) + body[:mm.start()] + "\n" + m.group(3)
        return m.group(0)
    text = re.sub(r"(\bstruct\s+[A-Za-z_]\w*\s*(?:__attribute__\s*\(\(.*?\)\)\s*)?\{)(.*?)(\n\}[^;]*;)", cut, text,
                  flags=re.S)
    if added:   # after the typedefs, before the first struct body
        first = re.search(r"\bstruct\s+[A-Za-z_]\w*\s*\{", text)
        at = first.start() if first else len(text)
        text = text[:at] + "\n".join(added) + "\n" + text[at:]
    return text


def build(name):
    """The context text for the file, or None."""
    raw = raw_text(name)
    pre = preprocess(name, raw)
    if pre is None:
        return None
    if (ROOT / "src" / f"{name}.cpp").exists():
        po.unwrap_extern_c  # noqa: B018 (keep_parsable unwraps extern "C" itself)
    conv = po.keep_parsable(pre, ANCHOR)
    if conv is None:
        return None
    # no function bodies (inline helpers, the anchor): m2c wants declarations
    kept = [it for kind, it in po.top_items(conv) if kind != "func"]
    # a method declaration the converter left inside a struct (m2c: "Struct
    # can not contain a function"): dropped from struct definitions only
    method = re.compile(r"^[ \t]+[^;{}\n]*?\b[A-Za-z_]\w*\s*\((?!\s*\*)[^;{}]*\)\s*(?:const\s*)?;[ \t]*$", re.M)
    kept = [method.sub("", it) if re.match(r"\s*(?:typedef\s+)?(?:struct|union)\b[^;]*\{", it) else it
            for it in kept]
    text = "\n".join(kept) + "\n"
    text = fix_incomplete(po.fill_incomplete(text), po.class_sizes(pre))
    declared =set(re.findall(r"\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*(?:__attribute__\s*\(\(.*?\)\)\s*)?;", text))
    structs = set(re.findall(r"\btypedef\s+(?:struct|union)\s+\w+\s+([A-Za-z_]\w*)\s*;", text))
    sigs = auto.signatures(1) if auto.SIGS.exists() else {}
    protos = []
    for fn, (ret, ints, floats) in sorted(sigs.items()):
        if not re.fullmatch(r"[A-Za-z_]\w*", fn) or fn in declared:
            continue
        ints = list(ints)
        cls = method_class(fn)
        if cls in structs and ints and ints[0] in ("void *", "s32"):
            ints[0] = f"{cls} *"
        protos.append(f"{ret} {fn}({', '.join(ints + ['f32'] * floats) or 'void'});")
    # m2c's C parser knows no asm("label") (our alias declarations); and
    # ee-gcc's long is 64 bits (the SDK's GS register bitfields need it),
    # m2c's is 32
    text = re.sub(r'\s*(?:__asm__|asm)\s*\(\s*"[^"]*"\s*\)', "", text)
    text = re.sub(r"(?<!long )\blong\b(?! long)", "long long", text)
    full = auto.TYPEDEFS + text + "\n".join(protos) + "\n"
    full = re.sub(r"/\*.*?\*/", " ", full, flags=re.S)
    return re.sub(r"//[^\n]*", "", full)


def valid(path):
    """Whether m2c accepts the context (types and all)."""
    probe = CACHE / "probe.s"
    probe.write_text(".set noreorder\nglabel m2c_probe\n    jr $ra\n    nop\n", encoding="utf8")
    r = subprocess.run([sys.executable, "-m", "m2c.main", *auto.EE_FLAGS, "--context", str(path), str(probe)],
                       capture_output=True, text=True, encoding="utf8", errors="replace")
    return "m2c_probe" in r.stdout and "parsing C context" not in r.stdout + r.stderr


def context_for(name):
    """Path of the file's typed context, or None (build failed or m2c rejects it)."""
    CACHE.mkdir(parents=True, exist_ok=True)
    path = CACHE / f"{auto.flat(name)}.c"
    bad = path.with_suffix(".bad")
    try:
        newest = newest_input(name)
    except (OSError, ValueError):
        return None
    for p in (path, bad):
        if p.exists() and p.stat().st_mtime >= newest:
            return path if p is path else None
    text = build(name)
    if text is None:
        bad.write_text("build failed\n", encoding="utf8")
        return None
    path.write_text(text, encoding="utf8", newline="\n")
    if not valid(path):
        path.replace(bad)
        return None
    bad.unlink(missing_ok=True)
    return path


def typed_draft(name, fn):
    """m2c's draft of fn with the typed context, or None."""
    ctx = context_for(name)
    if ctx is None:
        return None
    try:
        draft = auto.m2c(name, "typed", auto.EE_FLAGS, ctx)
    except Exception:
        return None
    return next(((h, b) for h, b in auto.FUNC_RE.findall(draft)
                 if re.match(r"^.*?\b(\w+)\(", h).group(1) == fn), None)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("names", nargs="+")
    ap.add_argument("--stats", action="store_true")
    a = ap.parse_args()
    if a.stats:
        for name in a.names:
            ctx = context_for(name)
            if ctx is None:
                print(f"{name}: no typed context")
                continue
            plain = auto.m2c(name, "sig", auto.EE_FLAGS, auto.CONTEXT if auto.CONTEXT.exists() else None)
            typed = auto.m2c(name, "typed", auto.EE_FLAGS, ctx)
            print(f"{name}: M2C_FIELD {plain.count('M2C_FIELD')} -> {typed.count('M2C_FIELD')}, "
                  f"-> {plain.count('->')} -> {typed.count('->')}, failures {plain.count('Decompilation failure')} -> "
                  f"{typed.count('Decompilation failure')}")
        return
    name = a.names[0]
    ctx = context_for(name)
    print(ctx if ctx else "no typed context (see build/auto/ctx/*.bad)")
    if len(a.names) > 1 and ctx:
        found = typed_draft(name, a.names[1])
        print(found[0] + "\n" + found[1] + "}" if found else "no draft for that function")


if __name__ == "__main__":
    main()
