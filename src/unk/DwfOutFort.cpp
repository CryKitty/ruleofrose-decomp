#include "include_asm.h"
#include "game/gamtrg.h"
#include "game/gamman.h"
#include "emy/emy.h"
struct DwfOutIrritate;
struct EmyOut;
extern int D_002F11A8[];
extern "C" float func_00161DA8(void);
extern "C" int func_00161F28(DwfOutIrritate *self);
extern "C" int func_001679B4(EmyOut *self, unsigned int, int, float, float);
extern "C" int func_001D19A8(void *world, unsigned int oid);

struct EmyMainVtbl3 {
    unsigned char m_pad[0x200];
    virtual void v1();
    virtual void v2();
    virtual int getType();
};

struct DwfOutFort : public EmyOut {
    int m_unk38;                        // +0x38: dwarf variant (0..2)
    int m_unk3C;                        // +0x3C
    int m_unk40;                        // +0x40
    int m_unk44;                        // +0x44
    int m_unk48;                        // +0x48
};

struct DwfOutIrritate : public EmyOut {
    int m_unk38;                        // +0x38: dwarf variant (0..2)
    int m_unk3C;                        // +0x3C
    int m_unk40;                        // +0x40
};

struct DwfObjStatView : public EmyObjStatView {
    unsigned char m_pad128[0x2C4];      // +0x128
    int m_partsFlags;                   // +0x3EC
};

extern float D_002F1148[];
extern int D_006FE6A0;
extern void *D_007A3350;
extern unsigned short D_007A34CC;

extern "C" float X_func_0010A650__8DogActor(void *) asm("func_0010A650__8DogActor");
extern "C" void X_func_00166AD0(EmyOut *) asm("func_00166AD0");
extern "C" void X_func_00166AD0_v(...) asm("func_00166AD0");
extern "C" void X_func_00167230(EmyOut *, int, float) asm("func_00167230");
extern "C" float X_func_00167E38(EmyOut *) asm("func_00167E38");
extern "C" void X_func_001687BC(EmyOut *, int, int) asm("func_001687BC");
extern "C" void X_func_0016913C(EmyOut *) asm("func_0016913C");
extern "C" void X_func_001694CC(EmyOut *, int) asm("func_001694CC");
extern "C" int X_func_00169BAC(int, int, int, float, float) asm("func_00169BAC");
extern "C" int X_func_001CBE38(void *, int) asm("func_001CBE38");
extern "C" float X_sinf(float) asm("sinf");
extern "C" float X_cosf(float) asm("cosf");

#ifdef NON_MATCHING
extern "C" void DwfOutFort__vfunc_02(DwfOutFort *self)
{
    int type = ((EmyMainVtbl3 *)self->m_owner)->getType();
    if (type == 1) {
        self->m_unk38 = 1;
    } else if (type == 0) {
        self->m_unk38 = 0;
    } else if (type == 2) {
        self->m_unk38 = 2;
    }
    self->m_unk48 = 0;
    self->m_unk10 = 0;
    self->m_unk14 = D_007A3350 ? *(int *)((char *)D_007A3350 + 0x100) : 0;
    self->m_unk40 = !((double)X_func_00167E38(self) < 1.5707963267948966);
    X_func_00167230(self, 0, 0.39269906282424927f);
    self->m_unk04 = 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", DwfOutFort__vfunc_02);
INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F10C0);
#endif

INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", DwfOutFort__vfunc_03);

extern "C" void DwfOutFort__vfunc_04()
{
    X_func_00166AD0_v();
}

extern "C" int func_00161AAC(DwfOutFort *self)
{
    if (X_func_00169BAC(1, self->m_unk14, self->m_unk08, D_002F1148[self->m_unk38] + 20.0f, 0.39269906282424927f) != 0) {
        X_func_001694CC(self, 0xB);
        X_func_001687BC(self, 0x48, 0);
        self->m_unk3C = 0;
        X_func_0016913C(self);
        *(int *)((char *)self->m_owner->m_unk1F8 + 4) = 0;
        return 1;
    }
    return 0;
}

#ifdef NON_MATCHING
extern "C" void DwfOutIrritate__vfunc_02(DwfOutIrritate *self)
{
    int type = ((EmyMainVtbl3 *)self->m_owner)->getType();
    if (type == 1) {
        self->m_unk38 = 1;
    } else if (type == 0) {
        self->m_unk38 = 0;
    } else if (type == 2) {
        self->m_unk38 = 2;
    }
    X_func_00167230(self, 0, 0.3141592741012573f);
    self->m_unk04 = 0;
    self->m_unk3C = 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", DwfOutIrritate__vfunc_02);
#endif

static inline int DwfAnimDone(void *world, EmyOut *obj)
{
    int r = func_001D19A8(world, obj->m_unk00);
    if (r) {
        obj->m_owner->m_unk2C = 1;
    }
    return r;
}

extern "C" int DwfOutIrritate__vfunc_03(DwfOutIrritate *self)
{
    int flags = ((DwfObjStatView *)self->m_unk08)->m_partsFlags;
    if (flags & 8) {
        return D_002F11A8[self->m_unk38];
    }
    if (flags & 0x10) {
        return D_002F11A8[self->m_unk38];
    }
    switch (self->m_unk04) {
    case 0:
        if (self->m_unk28 != 0) {
            ((EmyOut *)self->m_owner->m_unk1F8)->m_unk04 = 0;
            if (func_00161F28(self) == 0) {
                return D_002F11A8[self->m_unk38];
            }
        }
        break;
    case 1:
        {
            int hit = func_001679B4(self, self->m_unk14, 1, func_00161DA8() + 50.0f, 0.7853981405496597f);
            if (hit != 0) {
                ((EmyOut *)self->m_owner->m_unk1F8)->m_unk04 = 0;
                if (hit != 1 || func_00161F28(self) == 0) {
                    return D_002F11A8[self->m_unk38];
                }
            }
        }
        break;
    case 2:
        if (DwfAnimDone(&D_007812C0, self)) {
            if (--self->m_unk40 != 0) {
                X_func_001687BC(self, self->m_unk3C, 0);
            } else {
                X_func_00167230(self, 0, 0.31415925174951553f);
                self->m_unk04 = 0;
            }
        }
        break;
    case 3:
        if (DwfAnimDone(&D_007812C0, self)) {
            X_func_00167230(self, 0, 0.31415925174951553f);
            self->m_unk04 = 0;
        }
        break;
    }
    return -1;
}

extern "C" void DwfOutIrritate__vfunc_04()
{
    X_func_00166AD0_v();
}

extern "C" float func_00161DA8(void)
{
    float base;
    switch (D_007A34CC) {
    case 0xA00:
        base = 50.0f;
        break;
    case 0xA36:
    case 0xA37:
    case 0xA38:
    case 0xA3D:
        base = 110.0f;
        break;
    case 0xA39:
    case 0xA3A:
    case 0xA3C:
        base = 130.0f;
        break;
    case 0xA3B:
        base = 170.0f;
        break;
    case 0xB59:
        base = 170.0f;
        break;
    case 0xA3E:
    case 0xA3F:
    default:
        base = 50.0f;
        break;
    }
    return base + 10.0f;
}

#ifdef NON_MATCHING
extern "C" void func_00161E74(EmyOut *self, float *pos, float f1, float f2)
{
    int actorIdx = X_func_001CBE38(&D_007812C0, self->m_unk00);
    float ang = X_func_0010A650__8DogActor((char *)&D_006FE6A0 + actorIdx * 0x4D0);
    float s = X_sinf(ang);
    float c = X_cosf(ang);
    pos[0] += f1 * s + f2 * c;
    pos[2] += f1 * c - f2 * s;
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", func_00161E74);
#endif

// NON_MATCHING: 64/125 differ, 2 relocs differ (size 0x1F4, game 0x1F0), 27 edits
#ifdef NON_MATCHING
extern int D_002F11B8[];
extern "C" void func_00166B74(EmyOut *, float *);
extern "C" void func_0016A6B4(float *);
extern "C" int func_00169BAC(int, int, int, float, float);
extern "C" void func_001687BC(EmyOut *, int, int);
extern "C" int func_00169A98(float *, float *, float);
extern "C" void func_00166F50(EmyOut *, int, float);
extern "C" int func_0010423C(int, int);
extern "C" void func_001694CC(EmyOut *, int);
extern "C" int func_00161F28(DwfOutIrritate *self)
{
    float sp0[4] __attribute__((aligned(16)));
    float sp10[4] __attribute__((aligned(16)));
    int state;

    func_00166B74(self, sp0);
    func_0016A6B4(sp10);
    float range = func_00161DA8();
    int oid = D_007812C0.m_pc ? D_007812C0.m_pc->m_oid : 0;
    if (func_00169BAC(0, oid, self->m_unk08, range, 3.1415926f) != 0) {
        int i = 0;
        self->m_unk40 = 0;
    loop:
        if (self->m_unk40 == 0) {
            i++;
            if (i >= 3) {
                return 0;
            }
            goto loop;
        }
        int motion = D_002F11B8[i];
        self->m_unk3C = motion;
        func_001687BC(self, motion, 0);
        state = 2;
    } else if (func_00169A98(sp0, sp10, range + 200.0f) == 0) {
        int oid2 = D_007812C0.m_pc ? D_007812C0.m_pc->m_oid : 0;
        func_00166F50(self, oid2, 10.0f);
        state = 1;
    } else {
        int r = func_0010423C(0, 0x63);
        int motion;
        if (r < 0xA) {
            motion = 2;
            if (self->m_unk3C != 0) {
                motion = self->m_unk3C;
            }
        } else if (r < 0x1E) {
            motion = 2;
        } else {
            int prev = self->m_unk3C;
            if (r < 0x37) {
                motion = (prev == 0x10) ? 0x10 : 0x11;
            } else if (r < 0x50) {
                motion = (prev == 0x11) ? 0x11 : 0x10;
            } else {
                motion = (prev == 0) ? 2 : 6;
            }
        }
        self->m_unk3C = motion;
        func_001687BC(self, motion, 0);
        if (motion != 2) {
            func_001694CC(self, 0xD);
        }
        state = 3;
    }
    self->m_unk04 = state;
    return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", func_00161F28);
#endif

INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", DwfOutDead__vfunc_02);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1130);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1138);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1148);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1158);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1160);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1170);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1180);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F1190);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F11A8);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F11B8);

INCLUDE_ASM("asm/nonmatchings/unk/DwfOutFort", DwfOutDead__vfunc_03);

extern "C" void DwfOutDead__vfunc_04(EmyOut *self)
{
    ((EmyObjStatView *)self->m_unk08)->m_flags &= ~0x400;
    X_func_00166AD0(self);
}

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F11E8);

INCLUDE_RODATA("asm/nonmatchings/unk/DwfOutFort", D_002F11F8);
