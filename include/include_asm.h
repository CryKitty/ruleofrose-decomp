// INCLUDE_ASM / INCLUDE_RODATA for partially decompiled files.
//
// Ours, not splat's (generate_asm_macros_files is off in the yaml).
// `tools/dock python3 tools/configure.py --new <file>` writes a src/<file>.cpp
// with one INCLUDE_ASM per function; splat puts each function in
// asm/nonmatchings/<file>/<name>.s together with the .rodata only it uses.
// Rodata shared by several functions (e.g. the __FILE__ string of the
// asserts) gets its own INCLUDE_RODATA. Replace them one at a time with C++.
//
// The .s files are assembled by ee-gcc 2.96's own assembler (GNU as
// 2.10-ee), inside the compiler's output, so they use include/labels.inc.
// Paths are relative to the repo root (-Wa,-I.. in tools/configure.py).
//
// After the included asm the assembler is left in .text: the compiler does
// not know the asm changed sections, and assumes it is still wherever it was.
#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#include "target.h"

#if !defined(M2CTX) && !defined(PERMUTER) && !defined(TARGET_PC)

// A file built with its own toolchain (configure.FILE_TOOLCHAIN, mw/i3d:
// ee-gcc 3.2 and its assembler) includes its pieces as raw words
// (tools/asm_words.py), which that assembler cannot pad or reorder.
// No .set noreorder there: 3.2's assembler puts six nops before a .word in a
// noreorder section, and plain words need no mode.
#ifdef INCLUDE_ASM_WORDS
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    .include \"" FOLDER "/" #NAME ".words.s\"\n" \
    )
#else
#define INCLUDE_ASM(FOLDER, NAME) \
    __asm__( \
        ".section .text\n" \
        "    .set noat\n" \
        "    .set noreorder\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        "    .set reorder\n" \
        "    .set at\n" \
    )
#endif

#define INCLUDE_RODATA(FOLDER, NAME) \
    __asm__( \
        ".section .rodata\n" \
        "    .include \"" FOLDER "/" #NAME ".s\"\n" \
        ".section .text" \
    )

__asm__(".include \"include/labels.inc\"\n");

#elif defined(TARGET_PC)

// The host check (tools/host_check.py) and later the PC port: no asm. A
// declaration takes the line's ';' (an empty one is not C++98).
#define INCLUDE_ASM(FOLDER, NAME) extern int ror_include_asm_unused
#define INCLUDE_RODATA(FOLDER, NAME) extern int ror_include_asm_unused

#else

#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)

#endif

#endif
