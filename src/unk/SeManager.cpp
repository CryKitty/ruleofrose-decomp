#include "include_asm.h"
#include "sdk/string.h"
#include "game/gamman.h"
extern "C" void func_001CF7D0(GamMan *, const GamMsgRect *);
extern "C" void func_001CF854(GamMan *, const char *, int, int);
extern "C" void func_001CF95C(GamMan *);
struct BgIter {
    char *m_top;
    int m_unk04;
    int m_end;
    int m_no;
    char m_name[0xC];
};
extern "C" int func_001FCA84(BgIter *, int);
extern "C" void func_001FCAAC(BgIter *, int);
extern "C" int func_001FCCF4(BgIter *, const char *);
extern "C" char *func_001FCDB8(BgIter *);
struct SeManager {
    char *m_unk00[0x20];
    int m_unk80;
    int m_unk84;
    int m_unk88;
};
extern "C" int Xii___builtin_delete(int) asm("__builtin_delete");
extern "C" int Xii_func_001F723C(int) asm("func_001F723C");
extern int _vt$10EmyManager;
extern "C" void X___builtin_delete(void *) asm("__builtin_delete");
extern "C" void EmyManager_vfunc06(int arg0, int arg1) asm("SeManager__vfunc_01");
extern "C" void X___builtin_delete(void *) asm("__builtin_delete");
extern "C" void EmyManager_vfunc06(int arg0, int arg1) asm("SeManager__vfunc_01");
extern "C" void X___builtin_delete(void *) asm("__builtin_delete");
extern "C" void EmyManager_vfunc06(int arg0, int arg1) asm("SeManager__vfunc_01");
extern "C" void X___builtin_delete(void *) asm("__builtin_delete");
extern "C" void func_001F723C(int);
extern "C" void EmyManager_vfunc06(int arg0, int arg1) asm("SeManager__vfunc_01");
extern int _vt$9SeManager;
#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))
extern "C" int Xii_func_001CF95C(int) asm("func_001CF95C");
// Translated mechanically from m2c drafts: only what matches byte for byte.
extern "C" int X_func_001CF95C(...) asm("func_001CF95C");
extern "C" int X_strlen(...) asm("strlen");

extern "C" void func_001F6CB8(int arg0)
{
    int temp_v0;
    int temp_v1;

    temp_v0 = (*(int *)(int *)((char *)(arg0) + 0x88));
    temp_v1 = temp_v0 - 1;
    if (temp_v0 != 0) {
        (*(int *)(int *)((char *)(arg0) + 0x88)) = temp_v1;
        if (temp_v1 == 0) {
            X_func_001CF95C((int)&D_007812C0);
        }
    }
}


extern "C" void func_001F6CEC(int arg0)
{
    M2C_FIELD(arg0, int *, 0x84) = -1;
    M2C_FIELD(arg0, int *, 0x80) = 0;
    M2C_FIELD(arg0, int *, 0x88) = 0;
    Xii_func_001CF95C((int)&D_007812C0);
}

extern "C" void func_001F6D20(SeManager *self, char *str)
{
    self->m_unk00[self->m_unk80] = str;
    self->m_unk00[self->m_unk80][strlen(str)] = 0;
    self->m_unk80++;
}

extern "C" void func_001F6D84(int arg0)
{
    (*(int *)(int *)((char *)(arg0) + 0x80)) = 0;
}


INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE738);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE748);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE758);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE770);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE780);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE790);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE7A0);

INCLUDE_RODATA("asm/nonmatchings/unk/SeManager", D_002FE7B0);

extern "C" void func_001F6D8C(SeManager *self, int arg1)
{
    BgIter iter;
    func_001FCA84(&iter, arg1);
    self->m_unk80 = 0;
    self->m_unk88 = 0;
    self->m_unk84 = -1;
    while (func_001FCCF4(&iter, "strings")) {
        func_001F6D20(self, func_001FCDB8(&iter));
    }
    func_001FCAAC(&iter, 2);
}

extern "C" void func_001F6DFC(SeManager *self, int idx, int timer)
{
    if (idx < -1) {
        idx = -1;
    }
    if (self->m_unk84 != idx) {
        func_001CF95C(&D_007812C0);
        if (idx >= 0 && idx < self->m_unk80) {
            GamMsgRect rect;
            rect.m_x = 0x20;
            rect.m_y = 0x140;
            rect.m_w = 0xFFFF;
            rect.m_h = 0x1C0;
            rect.m_unk10 = 0x50;
            rect.m_unk14 = 0;
            rect.m_unk18 = 0;
            rect.m_unk1C = 0;
            func_001CF7D0(&D_007812C0, &rect);
            func_001CF854(&D_007812C0, self->m_unk00[idx], 0, 0xB4);
            self->m_unk88 = timer;
        } else {
            idx = -1;
        }
        self->m_unk84 = idx;
    }
}

extern "C" void func_001F6EDC(int arg0)
{
    M2C_FIELD(arg0, int *, 0x300) = 0;
    M2C_FIELD(arg0, int *, 0x304) = (int)&_vt$9SeManager;
}

extern "C" void EmyManager_vfunc06(int arg0, int arg1)
{
    M2C_FIELD(arg0, int *, 772) = (int)&_vt$9SeManager;
    func_001F723C(arg0);
    if (arg1 & 1) {
        return X___builtin_delete((void *)arg0);
    }
}
