#include "include_asm.h"
#include "unk/EventTestTask.h"
#include "sdk/math.h"
#include "sdk/string.h"
#include "sdk/ctype.h"
#define MAGLIFE_EXTERNAL_RTTI
#include "mag/magsystem.h"

extern "C" float func_0026CAD0(float x);
extern int D_002DB2A4;
extern const unsigned char D_00301AF8[];
extern unsigned char D_007B4E08[];
extern unsigned char D_007B4E28[];
extern EventEntry64 D_007B4EC8[0x28];
extern int D_007B5968[0x28];
extern MagSystem D_006E9840;
extern int D_002DB2B8;
extern "C" void func_00131618(MagScene *arg0, float fparg0);
extern "C" int func_00216AD0(EventTestTask *self);
static inline unsigned int padRepeatU(const BedPad *p) { return p->m_repeat; }

extern "C" void func_00216828(EventTestTask *self)
{
    int i;

    self->m_vtable = &_vt$13EventTestTask;
    D_002DB2A4 = 0;
    D_007B4E08[0] = D_00301AF8[0];
    D_007B4E28[0] = D_00301AF8[0];
    for (i = 0; i < 0x28; i++) {
        D_007B4EC8[i].unk00[0] = D_00301AF8[0];
        D_007B5968[i] = 0;
    }
    self->m_unk28 = 0;
    self->m_unk24 = 0;
    self->m_unk20 = 0;
    self->m_unk1C = 0;
    self->m_unk04 = 0;
    self->m_unk08 = 0;
    self->m_unk0C = 0;
    self->m_unk10 = 0;
    self->m_unk14 = 0;
    self->m_unk18 = 0;
}

extern "C" void EventTestTask__vfunc_06(EventTestTask *self, int arg1)
{
    self->m_vtable = &_vt$13EventTestTask;
    if (arg1 & 1) {
        return operator delete(self);
    }
}

extern "C" void EventTestTask__vfunc_03(void) {
}

extern "C" int EventTestTask__vfunc_04(EventTestTask *self)
{
    MagSystem *sys = &D_006E9840;
    MagSystemPad *pad1 = &sys->m_pad_ref[1];
    MagSystemPad *pad0 = &sys->m_pad_ref[0];

    if ((pad1->m_pad->m_press >> BEDPAD_BIT_UP) & 1) {
        self->m_unk1C++;
    } else {
        self->m_unk1C = 0;
    }
    if ((pad1->m_pad->m_press >> BEDPAD_BIT_DOWN) & 1) {
        self->m_unk20++;
    } else {
        self->m_unk20 = 0;
    }
    if ((pad1->m_pad->m_press >> BEDPAD_BIT_LEFT) & 1) {
        self->m_unk24++;
    } else {
        self->m_unk24 = 0;
    }
    if ((pad1->m_pad->m_press >> BEDPAD_BIT_RIGHT) & 1) {
        self->m_unk28++;
    } else {
        self->m_unk28 = 0;
    }
    self->m_unk04++;
    if ((padRepeatU(pad0->m_pad) >> BEDPAD_BIT_R3) & 1) {
        D_002DB2A4 = (D_002DB2A4 + 1) % 3;
    }
    if (padRepeatU(pad1->m_pad) & 1) {
        if (D_002DB2A4 == 3) {
            D_002DB2A4 = 0;
        } else {
            D_002DB2A4 = 3;
        }
    }
    if (D_002DB2B8 != 0) {
        MagSystem *sys2 = &D_006E9840;
        MagScene *scene = &sys2->m_scene;
        sys2->func_001188A8(0, 0, 2, 0.99f, 0.99f, 0.99f, 1.0f);
        scene->m_unk2AA84 = 0;
        func_00131618(scene, 10000.0f);
    }
    func_00216AD0(self);
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301B00);

INCLUDE_ASM("asm/nonmatchings/unk/EventTestTask", func_00216AD0);

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301BF0);

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301BF8);

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301C00);

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301C08);

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301C10);

INCLUDE_ASM("asm/nonmatchings/unk/EventTestTask", func_00217260);

extern "C" void func_00217BEC(EventTestTask *self)
{
    float angle = 0.25f * (float)self->m_unk04;

    if (angle < -3.14159265358979323846) {
        angle += 6.28318530717958647692;
    }
    if (angle > 3.14159265358979323846) {
        angle -= 6.28318530717958647692;
    }
    sinf(angle);
}

extern "C" void func_00217CAC(void) {
}

extern "C" int func_00217CB4(EventTestTask *self)
{
    MagSystem *sys = &D_006E9840;
    BedPad *p = &sys->m_pad[1];
    int var_a0 = 0;
    unsigned int v;

    if ((self->m_unk1C >= 9) || (v = p->m_trigger, (v >> BEDPAD_BIT_UP) & 1)) {
        var_a0 = 1;
    }
    return var_a0;
}

extern "C" int func_00217CF0(EventTestTask *self)
{
    MagSystem *sys = &D_006E9840;
    BedPad *p = &sys->m_pad[1];
    int var_a0 = 0;
    unsigned int v;

    if ((self->m_unk20 >= 9) || (v = p->m_trigger, (v >> BEDPAD_BIT_DOWN) & 1)) {
        var_a0 = 1;
    }
    return var_a0;
}

extern "C" int func_00217D2C(EventTestTask *self)
{
    MagSystem *sys = &D_006E9840;
    BedPad *p = &sys->m_pad[1];
    int var_a0 = 0;
    unsigned int v;

    if ((self->m_unk24 >= 9) || (v = p->m_trigger, (v >> BEDPAD_BIT_LEFT) & 1)) {
        var_a0 = 1;
    }
    return var_a0;
}

extern "C" int func_00217D68(EventTestTask *self)
{
    MagSystem *sys = &D_006E9840;
    BedPad *p = &sys->m_pad[1];
    int var_a0 = 0;
    unsigned int v;

    if ((self->m_unk28 >= 9) || (v = p->m_trigger, (v >> BEDPAD_BIT_RIGHT) & 1)) {
        var_a0 = 1;
    }
    return var_a0;
}

extern "C" int func_00217DA4(EventTestTask *self, int arg1, int arg2)
{
    int oldVal = self->m_unk14;
    int cur;
    int top;
    int changed;

    if (func_00217CB4(self) != 0) {
        self->m_unk14--;
    }
    if (func_00217CF0(self) != 0) {
        self->m_unk14++;
    }
    if (arg2 != 0) {
        if (func_00217D2C(self) != 0) {
            self->m_unk14 -= arg2;
            self->m_unk18 -= arg2;
        }
        if (func_00217D68(self) != 0) {
            self->m_unk14 += arg2;
            self->m_unk18 += arg2;
        }
    }

    int v = self->m_unk14;
    int clamped;
    if (v >= 0) {
        int maxVal = arg1 - 1;
        clamped = v;
        if (maxVal < clamped) {
            clamped = maxVal;
        }
    } else {
        clamped = 0;
    }
    self->m_unk14 = clamped;

    if (arg2 < arg1) {
        int val = self->m_unk18;
        if (val >= 0) {
            int limit = arg1 - arg2;
            top = val;
            if (limit < top) {
                top = limit;
            }
        } else {
            top = 0;
        }
    } else {
        top = 0;
    }

    cur = self->m_unk14;
    self->m_unk18 = top;
    changed = (oldVal != cur);
    if (cur < top) {
        self->m_unk18 = cur;
    } else if (top + arg2 < cur + 1) {
        self->m_unk18 = cur - arg2 + 1;
    }
    return changed;
}

INCLUDE_RODATA("asm/nonmatchings/unk/EventTestTask", D_00301DE8);

extern "C" float func_00217F10(float x, float y)
{
    float len = sqrtf(x * x + y * y);
    if (len == 0.0f) {
        return 0.0f;
    }

    float ang = func_0026CAD0(x / len);
    if (y < 0.0f) {
        ang = -ang;
    }
    if (ang < -3.14159265358979323846) {
        ang += 6.28318530717958647692;
    }
    if (ang > 3.14159265358979323846) {
        ang -= 6.28318530717958647692;
    }
    ang = -ang + 1.57079632679489661923;
    if (ang < -3.14159265358979323846) {
        ang += 6.28318530717958647692;
    }
    if (ang > 3.14159265358979323846) {
        ang -= 6.28318530717958647692;
    }
    return ang;
}

extern "C" float func_002180E4(float *outLen, float x, float y)
{
    float len = sqrtf(x * x + y * y);
    *outLen = len;
    if (len == 0.0f) {
        *outLen = 0.0f;
        return 0.0f;
    }

    float ang = func_0026CAD0(x / len);
    if (y < 0.0f) {
        ang = -ang;
    }
    if (ang < -3.14159265358979323846) {
        ang += 6.28318530717958647692;
    }
    if (ang > 3.14159265358979323846) {
        ang -= 6.28318530717958647692;
    }
    ang = -ang + 1.57079632679489661923;
    if (ang < -3.14159265358979323846) {
        ang += 6.28318530717958647692;
    }
    if (ang > 3.14159265358979323846) {
        ang -= 6.28318530717958647692;
    }
    return ang;
}

extern "C" char *func_002182C4(char *arg0)
{
    char stack[256];
    char *src = arg0;
    char *dst = stack;
    int ch;

    if (*src != 0) {
        do {
            ch = (unsigned char)*src++;
            if ((unsigned int)(ch - 'a') < 26U) {
                *dst = ch - 0x20;
            } else {
                *dst = ch;
            }
            dst++;
        } while (*src != 0);
    }
    *dst = 0;
    strncpy(arg0, stack, 0x100);
    return arg0;
}

extern "C" void func_00218338(char *dst, const char *src)
{
    while (*src != '\0') {
        *dst = tolower(*src);
        src++;
        dst++;
    }
    *dst = '\0';
}

extern "C" void func_0021838C(char *dst, const char *src, int maxLen)
{
    int i = 0;

    while (*src != '\0' && i++ < maxLen) {
        *dst++ = *src++;
    }
    if (i++ < maxLen) {
        *dst++ = '\0';
    }
    if (i < maxLen) {
        *dst = '\0';
    }
}

extern "C" void func_002183F8(int arg0, int arg1, int arg2)
{
    int var_a2;
    int var_a0;
    int var_a1;
    unsigned char temp_v0;

    var_a0 = arg0;
    var_a1 = arg1;
    var_a2 = arg2;
    if (var_a2 > 0) {
        do {
            temp_v0 = (*(unsigned char *)(var_a1));
            var_a1 += 1;
            var_a2 -= 1;
            (*(unsigned char *)(var_a0)) = temp_v0;
            var_a0 += 1;
        } while (var_a2 != 0);
    }
}


extern "C" float func_00218424(float fparg0, float fparg1)
{
    return fparg0 - fparg1 * (float)(int)(fparg0 / fparg1);
}

extern "C" float func_00218450(float f)
{
    return func_00218424(f, 3.14159265f);
}

extern "C" void func_00218470(int arg0, ...)
{
    __builtin_next_arg(arg0);
}

extern "C" void func_002184B8(void) {
}

INCLUDE_ASM("asm/nonmatchings/unk/EventTestTask", func_002184C0);
