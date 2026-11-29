#include "include_asm.h"
#include "ror.h"
#include "sdk/sifdev.h"
#include "bed/bedmemory.h"
#include "sdk/string.h"
extern "C" void heapFree__FPv(void *);
struct NagaChunkEntry {
    int m_id[2];
    int m_offset;
    int m_size;
};
struct NagaChunkWriter {
    NagaChunkEntry m_entries[64];
    int m_count;
    void *m_ptrs[64];
    void *m_buf;
    int m_bufSize;
    int m_curOffset;
};
struct NagaChunkFile {
    void *m_buf;
    int m_own;
    int m_unk08;
    int m_unk0C;
};
extern "C" int func_00279C98(char *, const char *, ...);
extern "C" int sceLseek(int fd, int offset, int whence);
extern "C" int sceRead(int fd, void *buf, int nbyte);
extern "C" void func_001FCBF8(int arg0);
extern BedMemory D_006E9800;
extern const char D_002FEFF0[];
extern const char D_002FF008[8];

#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))

extern "C" void Xv___builtin_delete(void *) asm("__builtin_delete");
extern "C" int Xii_heapFree__FPv(int) asm("heapFree__FPv");
extern "C" int Xii_func_001FCBF8(int) asm("func_001FCBF8");
extern "C" int Xiiii_memset(int, int, int) asm("memset");
extern "C" int Xiiii_strncpy(int, int, int) asm("strncpy");
extern "C" int Xiiiii_func_001FC4F0(int, int, int, int) asm("func_001FC4F0");
extern "C" int Xiiiii_func_001FC600(int, int, int, int) asm("func_001FC600");
extern "C" int X_func_001FC4F0(...) asm("func_001FC4F0");
extern "C" int X_func_001FC5E4(...) asm("func_001FC5E4");
extern "C" int X_func_001FC600(...) asm("func_001FC600");
extern "C" int X_strlen(...) asm("strlen");

extern "C" void func_001FC47C(int arg0)
{
    M2C_FIELD(arg0, int *, 0x400) = 0;
    M2C_FIELD(arg0, int *, 0x50C) = 0;
    M2C_FIELD(arg0, int *, 0x504) = 0;
    M2C_FIELD(arg0, int *, 0x508) = 0;
}

extern "C" void func_001FC490(int arg0, int arg1)
{
    int temp_v0;

    temp_v0 = M2C_FIELD(arg0, int *, 0x504);
    if (temp_v0 != 0) {
        Xii_heapFree__FPv(temp_v0);
    }
    if (arg1 & 1) {
        return Xv___builtin_delete((void *)arg0);
    }
}

extern "C" void func_001FC4F0(NagaChunkWriter *arg0, const int *arg1, const void *arg2, int arg3)
{
    arg0->m_entries[arg0->m_count].m_id[0] = arg1[0];
    arg0->m_entries[arg0->m_count].m_id[1] = arg1[1];
    arg0->m_entries[arg0->m_count].m_offset = arg0->m_curOffset;
    arg0->m_entries[arg0->m_count].m_size = arg3;
    arg0->m_ptrs[arg0->m_count] = D_006E9800.alloc(arg3, D_002FEFF0, 0x4A, 0, 2);
    memcpy(arg0->m_ptrs[arg0->m_count], arg2, arg3);
    arg0->m_count++;
    arg0->m_curOffset += arg3;
}

extern "C" void func_001FC5E4()
{
    X_func_001FC4F0();
}

extern "C" void func_001FC600(int arg0, int arg1, int arg2, int arg3)
{
    struct { char pad0[16]; } stack;
    Xiiii_memset((int)&stack, 0, 8);
    Xiiii_strncpy((int)&stack, (int) arg1, 8);
    Xiiiii_func_001FC4F0(arg0, (int)&stack, arg2, arg3);
}

extern "C" void func_001FC678(int arg0, int arg1, int arg2)
{
    int buf[4];
    int v;

    v = M2C_FIELD(arg0, int *, 0x50C);
    buf[0] = arg2;
    v = (v + 3) & ~3;
    M2C_FIELD(arg0, int *, 0x50C) = v;
    X_func_001FC600(arg0, arg1, (int)buf, 4);
}

extern "C" void func_001FC6B4(int arg0, int arg1, float f0)
{
    int buf[4];
    int v;

    v = M2C_FIELD(arg0, int *, 0x50C);
    M2C_FIELD(buf, float *, 0) = f0;
    v = (v + 3) & ~3;
    M2C_FIELD(arg0, int *, 0x50C) = v;
    X_func_001FC600(arg0, arg1, (int)buf, 4);
}

extern "C" void func_001FC6F0(int arg0, int arg1, int arg2)
{
    X_func_001FC600(arg0, arg1, arg2, X_strlen(arg2) + 1);
}

extern "C" void func_001FC744(int arg0, int arg1, int arg2)
{
    M2C_FIELD(arg0, int *, 0x50C) = (int) ((M2C_FIELD(arg0, int *, 0x50C) + 3) & ~3);
    Xiiiii_func_001FC600(arg0, arg1, M2C_FIELD(arg2, int *, 0x504), M2C_FIELD(arg2, int *, 0x508));
}

extern "C" void func_001FC77C(int arg0, int arg1, int arg2)
{
    int buf[4];
    int v;

    v = M2C_FIELD(arg0, int *, 0x50C);
    buf[0] = arg2;
    v = (v + 3) & ~3;
    M2C_FIELD(arg0, int *, 0x50C) = v;
    X_func_001FC5E4(arg0, arg1, (int)buf, 4);
}

extern "C" void func_001FC7B8(int arg0, int arg1, float f0)
{
    int buf[4];
    int v;

    v = M2C_FIELD(arg0, int *, 0x50C);
    M2C_FIELD(buf, float *, 0) = f0;
    v = (v + 3) & ~3;
    M2C_FIELD(arg0, int *, 0x50C) = v;
    X_func_001FC5E4(arg0, arg1, (int)buf, 4);
}

extern "C" void func_001FC7F4(int arg0, int arg1, int arg2)
{
    X_func_001FC5E4(arg0, arg1, arg2, X_strlen(arg2) + 1);
}

extern "C" void func_001FC848(int arg0, int arg1, int arg2)
{
    M2C_FIELD(arg0, int *, 0x50C) = (int) ((M2C_FIELD(arg0, int *, 0x50C) + 3) & ~3);
    X_func_001FC5E4(arg0, arg1, M2C_FIELD(arg2, int *, 0x504), M2C_FIELD(arg2, int *, 0x508));
}

extern "C" void func_001FC880(int arg0, int arg1)
{
    int temp_a1;

    temp_a1 = arg1 - 1;
    (*(int *)(int *)((char *)(arg0) + 0x50C)) = (int) (((*(int *)(int *)((char *)(arg0) + 0x50C)) + temp_a1) & ~temp_a1);
}

extern "C" void func_001FC89C(NagaChunkWriter *arg0)
{
    int hdrSize;
    int size;
    NagaChunkEntry *dst;
    int i;

    if (arg0->m_buf != 0) {
        return;
    }
    arg0->m_count++;
    size = ((arg0->m_count * 0x10) + arg0->m_curOffset + 0xF) & ~0xF;
    arg0->m_bufSize = size;
    arg0->m_buf = D_006E9800.alloc(size, D_002FEFF0, 0xAA, 0, 2);
    hdrSize = arg0->m_count * 0x10;
    dst = (NagaChunkEntry *)arg0->m_buf;
    for (i = 0; i < arg0->m_count - 1; i++) {
        dst->m_id[0] = arg0->m_entries[i].m_id[0];
        dst->m_id[1] = arg0->m_entries[i].m_id[1];
        dst->m_offset = arg0->m_entries[i].m_offset + hdrSize;
        dst->m_size = arg0->m_entries[i].m_size;
        memcpy((char *)arg0->m_buf + dst->m_offset, arg0->m_ptrs[i], dst->m_size);
        heapFree__FPv(arg0->m_ptrs[i]);
        dst++;
    }
    dst->m_size = 0;
    dst->m_offset = 0;
    dst->m_id[1] = 0;
    dst->m_id[0] = 0;
}

// NON_MATCHING: 29/36 differ, 5 relocs differ (size 0x90, game 0x88), 15 edits
#ifdef NON_MATCHING
extern "C" int X_func_00279C98(...) asm("func_00279C98");
extern "C" int X_sceClose(...) asm("sceClose");
extern "C" int X_sceOpen(...) asm("sceOpen");
extern "C" int X_sceWrite(...) asm("sceWrite");
extern const char D_002FF008[];
extern "C" int func_001FC9E8(int arg0, int arg1)
{
    struct { char pad0[64]; } stack;
    int temp_v0;
    int var_v0;

    var_v0 = 0;
    if (M2C_FIELD(arg0, int *, 0x504) != 0) {
        X_func_00279C98((int)&stack, (int) D_002FF008, arg1);
        temp_v0 = X_sceOpen((int)&stack, 0x602);
        var_v0 = 0;
        if (temp_v0 >= 0) {
            X_sceWrite(temp_v0, M2C_FIELD(arg0, int *, 0x504), (M2C_FIELD(arg0, int *, 0x508) + 0xF) & ~0xF);
            X_sceClose(temp_v0);
            var_v0 = 1;
        }
    }
    return var_v0;
}
#else
INCLUDE_ASM("asm/nonmatchings/task/naga_chunk", func_001FC9E8);
#endif

extern "C" void func_001FCA70(int arg0)
{
    M2C_FIELD(arg0, int *, 0) = 0;
    M2C_FIELD(arg0, int *, 0xC) = 0;
    M2C_FIELD(arg0, int *, 8) = 0;
    M2C_FIELD(arg0, int *, 4) = 0;
}

extern "C" int func_001FCA84(int arg0, int arg1)
{
    M2C_FIELD(arg0, int *, 0) = arg1;
    M2C_FIELD(arg0, int *, 0xC) = 0;
    M2C_FIELD(arg0, int *, 8) = 0;
    M2C_FIELD(arg0, int *, 4) = 0;
    return Xii_func_001FCBF8(arg0);
}

extern "C" void func_001FCAAC(int arg0, int arg1)
{
    int temp_a0;

    temp_a0 = M2C_FIELD(arg0, int *, 0);
    if ((temp_a0 != 0) && (M2C_FIELD(arg0, int *, 4) != 0)) {
        Xii_heapFree__FPv(temp_a0);
    }
    if (arg1 & 1) {
        return Xv___builtin_delete((void *)arg0);
    }
}

extern "C" int func_001FCB14(NagaChunkFile *arg0, const char *arg1)
{
    char buf[64];
    int fd;
    int size;

    if (arg0->m_buf != 0) {
        return 0;
    }
    func_00279C98(buf, D_002FF008, arg1);
    fd = sceOpen(buf, 1);
    if (fd < 0) {
        return 0;
    }
    size = sceLseek(fd, 0, 2);
    arg0->m_buf = D_006E9800.alloc(size, D_002FEFF0, 0x10A, 0, 2);
    sceLseek(fd, 0, 0);
    sceRead(fd, arg0->m_buf, size);
    sceClose(fd);
    arg0->m_own = 1;
    func_001FCBF8((int)arg0);
    return 1;
}

extern "C" void func_001FCBF8(int arg0)
{
    (*(int *)(int *)((char *)(arg0) + 0x8)) = 0;
    (*(int *)(int *)((char *)(arg0) + 0xC)) = -1;
    if (*(int *)(*(int *)(int *)((char *)(arg0) + 0x0)) == 0) {
        (*(int *)(int *)((char *)(arg0) + 0x8)) = 1;
    }
}

INCLUDE_RODATA("asm/nonmatchings/task/naga_chunk", D_002FEFF0);

INCLUDE_RODATA("asm/nonmatchings/task/naga_chunk", D_002FF008);
