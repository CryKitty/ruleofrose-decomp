#!/usr/bin/env python3
"""Everything to paste into a new decomp.me scratch, for one function.

decomp.me (https://decomp.me) lets others help on a hard function. Its API sits
behind a Cloudflare check that refuses scripts, so a person creates the
scratch in the browser: this writes the pieces to build/decompme/<function>/

    target.s    the function's assembly (decomp.me: "Target assembly")
    context.c   the file's typed context (tools/m2c_ctx.py; "Context")
    code.c      a starting draft (m2c with that context)
    HOWTO.txt   platform, compiler, flags and the steps, in Spanish

Publishing a scratch makes that function's assembly public. The owner
decided to allow it (2026-12-07) for functions in notes/HARD.md; use it for
those, one at a time, and never for data or whole files.

    tools/decompme_prep.py unk/FshMain FshOutWalk__vfunc_03
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import configure  # noqa: E402
import m2c_ctx  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/decompme"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("name", help="file, e.g. unk/FshMain")
    ap.add_argument("function")
    a = ap.parse_args()
    asm = ROOT / "asm/nonmatchings" / a.name / f"{a.function}.s"
    if not asm.exists():
        sys.exit(f"no {asm.relative_to(ROOT)} (already matched, or a wrong name)")
    d = OUT / a.function
    d.mkdir(parents=True, exist_ok=True)
    (d / "target.s").write_text(asm.read_text(encoding="utf8", errors="replace"), encoding="utf8")
    ctx = m2c_ctx.context_for(a.name)
    (d / "context.c").write_text(ctx.read_text(encoding="utf8") if ctx else "/* no typed context for this file */\n",
                                 encoding="utf8")
    draft = None
    try:
        draft = m2c_ctx.typed_draft(a.name, a.function)
    except Exception:
        pass
    if isinstance(draft, tuple):       # (header, body) from m2c_ctx
        draft = draft[0] + draft[1]
    (d / "code.c").write_text(draft or f"/* write {a.function} here */\n", encoding="utf8")
    compiler, flags = configure.FILE_TOOLCHAIN.get(a.name, (configure.COMPILER, configure.CFLAGS))
    flags = " ".join(f for f in flags.split() if not f.startswith(("-I", "-Wa,")))
    (d / "HOWTO.txt").write_text(f"""Scratch de decomp.me para {a.function} ({a.name})

1. Abre https://decomp.me/new e inicia sesión con GitHub (opcional, pero así
   el scratch queda a tu nombre).
2. Plataforma: PlayStation 2. Compilador: el ee-gcc más cercano a "{compiler}"
   (ee-gcc 2.96 para el juego; 3.2 para mw/i3d).
3. Opciones del compilador: {flags}
4. "Target assembly": pega target.s
5. "Context": pega context.c (si el compilador se queja, bórralo: es opcional)
6. Crea el scratch, y en el editor pega code.c como punto de partida.
7. Comparte el enlace (Discord de decomp, etc.) y apúntalo en notes/HARD.md.

Ojo: al publicarlo, el ensamblador de esta función queda público.
""", encoding="utf8")
    print(f"ready: {d.relative_to(ROOT)} (target.s, context.c, code.c, HOWTO.txt)")


if __name__ == "__main__":
    main()
