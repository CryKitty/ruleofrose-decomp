#include "include_asm.h"
struct HfmRect3 { float f[8]; } __attribute__((aligned(8)));
struct HfmObj3 {
    char pad[0x2AAE0];
    HfmRect3 prev;
    HfmRect3 pad2;
    HfmRect3 saved;
    HfmRect3 rect;
    int unk60;
    int unk64;
};
extern int D_002EF418[];
struct HfmRect { float f[8]; } __attribute__((aligned(8)));
struct HfmObj { char pad[0x2AB40]; HfmRect rect; };
extern "C" int Xh_func_001D19A8(...) asm("func_001D19A8");
static inline int check_001D19A8(int arg0, int d)
{
    int ret = Xh_func_001D19A8(d, (*(int *)(arg0 + 0)));
    if (ret != 0) {
        (*(int *)((*(int *)(arg0 + 0xC)) + 0x2C)) = 1;
    }
    return ret;
}
extern "C" int Xii_func_0012A974(int, int) asm("func_0012A974");
extern "C" int Xii_func_0012A9EC(int, int) asm("func_0012A9EC");
extern int D_007A3350;
extern int _vt$7HfmMain;
extern "C" void Xv_func_0012B7CC(int, int) asm("func_0012B7CC");
struct HfmSub { unsigned long a; unsigned long b; };
struct HfmLocal { HfmSub sub; float f[4]; };
extern "C" int Xii_func_00143D7C(int, int, int) asm("func_00143D7C");
struct m2c_v200_10_i { char pad[512]; virtual void v1(); virtual int call(); };
struct m2c_v34_18_i { char pad[52]; virtual void v1(); virtual void v2(); virtual int call(); };
struct m2c_v34_20_i { char pad[52]; virtual void v1(); virtual void v2(); virtual void v3(); virtual int call(); };
extern "C" int Xii_func_001308BC(int) asm("func_001308BC");
extern int _vt$18MagLifeWindowDebug;
#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))
// Translated mechanically from m2c drafts: only what matches byte for byte.
extern "C" int X_func_0012A6A8(...) asm("func_0012A6A8");
extern "C" int X_func_0012A6CC(...) asm("func_0012A6CC");
extern "C" int X_func_0012A6DC(...) asm("func_0012A6DC");
extern "C" int X_func_0012A71C(...) asm("func_0012A71C");
extern "C" int X_func_0012A758(...) asm("func_0012A758");
extern "C" int X_func_0012A808(...) asm("func_0012A808");
extern "C" int X_func_0012A89C(...) asm("func_0012A89C");
extern "C" int X_func_0012AB18(...) asm("func_0012AB18");
extern "C" int X_func_0012B7CC(...) asm("func_0012B7CC");
extern "C" int X_func_0012BA54(...) asm("func_0012BA54");
extern "C" int X_func_00215BB4(...) asm("func_00215BB4");
extern int D_006E9840;
extern int D_006FBD80;
extern int D_00727AE4;
extern int D_00727B0C;
extern int D_00727B1C;
extern int D_007812C0;
extern int D_007B2580;

extern "C" void func_00143D3C(int arg0, HfmSub *arg1, int arg2, float f0, float f1, float f2, float f3)
{
    HfmLocal local;

    local.sub = *arg1;
    local.f[0] = f0;
    local.f[1] = f1;
    local.f[2] = f2;
    local.f[3] = f3;
    Xii_func_00143D7C(arg0, (int)&local, arg2);
}

extern "C" void func_00143D7C(HfmObj3 *arg0, HfmRect3 *arg1, int arg2)
{
    HfmRect3 *p = (HfmRect3 *)((int)arg0 + 0x2AB40);

    if (arg2 > 0) {
        arg0->saved = arg0->prev;
        arg0->rect = *arg1;
        arg0->unk64 = arg2;
        arg0->unk60 = 0;
        return;
    }
    arg0->rect = *arg1;
    arg0->prev = *p;
    arg0->unk64 = 0;
    arg0->unk60 = 0;
}

extern "C" void func_00143EEC(HfmObj *arg0, float *arg1, int arg2)
{
    HfmRect local = arg0->rect;
    local.f[0] += arg1[0];
    local.f[1] += arg1[1];
    local.f[2] += arg1[2];
    local.f[3] += arg1[3];
    local.f[4] += arg1[4];
    local.f[5] += arg1[5];
    local.f[6] += arg1[6];
    local.f[7] += arg1[7];
    Xii_func_00143D7C((int)arg0, (int)&local, arg2);
}

INCLUDE_ASM("asm/nonmatchings/unk/MagLifeWindowDebug", func_00143FD0);

extern "C" void func_00144214(int arg0)
{
    Xii_func_001308BC(arg0);
    M2C_FIELD(arg0, int *, 0x14) = (int)&_vt$18MagLifeWindowDebug;
}

extern "C" int func_00144244()
{
    int off = 0x2BD20;

    return X_func_0012BA54((int)&D_006FBD80 + off);
}

extern "C" void func_0014426C(int arg0, int arg1)
{
    int off = 0x2BD20;

    X_func_0012A6A8((int)&D_006FBD80 + off, arg0, arg1);
}

extern "C" int func_001442A4()
{
    int off = 0x2BD20;

    return X_func_0012A6CC((int)&D_006FBD80 + off);
}

extern "C" void func_001442CC(void) {
}

extern "C" int func_001442D4()
{
    return 0;
}


extern "C" int func_001442DC(int arg0)
{
    int off = 0x2BD20;

    return X_func_0012A6DC((int)&D_006FBD80 + off, arg0);
}

extern "C" int func_00144308(int arg0)
{
    int off = 0x2BD20;

    return X_func_0012A71C((int)&D_006FBD80 + off, arg0);
}

extern "C" void func_00144334(int arg0)
{
    int off = 0x2BD20;

    if (arg0 != 0) {
        return Xv_func_0012B7CC((int)&D_006FBD80 + off, 0);
    }
    X_func_0012B7CC((int)&D_006FBD80 + off, 2);
}

extern "C" int func_00144388()
{
    return D_00727B0C == 0;
}


extern "C" void func_00144398(int arg0)
{
    int off = 0x2BD20;

    X_func_00215BB4(arg0);
    X_func_0012A808((int)&D_006FBD80 + off, arg0);
}

extern "C" void func_001443D8(int arg0)
{
    int off = 0x2BD20;

    X_func_00215BB4(arg0);
    X_func_0012A89C((int)&D_006FBD80 + off, arg0);
}

extern "C" void func_00144418(int arg0)
{
    struct { float sp0; float sp4; float sp8; float spC; } stack;
    int off = 0x2BD20;
    float zero;
    float a;
    float b;
    float c;

    if (arg0 != 0) {
        zero = 0.0f;
        stack.sp0 = stack.sp4 = stack.sp8 = zero;
        stack.spC = 1.0f;
        Xii_func_0012A974((int)&D_006FBD80 + off, (int)&stack);
        a = stack.sp0;
        b = stack.sp4;
        c = stack.sp8;
        M2C_FIELD(arg0, float *, 8) = c;
        M2C_FIELD(arg0, float *, 4) = b;
        M2C_FIELD(arg0, float *, 0) = a;
    }
}

extern "C" void func_0014448C(int arg0)
{
    struct { float sp0; float sp4; float sp8; float spC; } stack;
    int off = 0x2BD20;
    float zero;
    float a;
    float b;
    float c;

    if (arg0 != 0) {
        zero = 0.0f;
        stack.sp0 = stack.sp4 = stack.sp8 = zero;
        stack.spC = 1.0f;
        Xii_func_0012A9EC((int)&D_006FBD80 + off, (int)&stack);
        a = stack.sp0;
        b = stack.sp4;
        c = stack.sp8;
        M2C_FIELD(arg0, float *, 8) = c;
        M2C_FIELD(arg0, float *, 4) = b;
        M2C_FIELD(arg0, float *, 0) = a;
    }
}

extern "C" void func_00144500(int arg0)
{
    int off = 0x2BD20;

    X_func_0012A758((int)&D_006FBD80 + off, arg0, 0, 0);
}

extern "C" void func_00144538()
{
    int off = 0x2BD20;

    X_func_0012AB18((int)&D_006FBD80 + off);
}

extern "C" void func_00144564(void) {
}

extern "C" float func_0014456C()
{
    return 10.0f;
}

extern "C" void func_0014457C(int arg0)
{
    int off = 0x2BD20;
    int addr = (int)&D_006FBD80 + off;

    if (arg0 != 0) {
        return Xv_func_0012B7CC(addr, 1);
    }
    X_func_0012B7CC(addr, 0);
}

extern "C" int func_001445C8()
{
    return 0;
}


extern "C" int func_001445D0()
{
    return 0;
}


INCLUDE_RODATA("asm/nonmatchings/unk/MagLifeWindowDebug", D_002EF238);























