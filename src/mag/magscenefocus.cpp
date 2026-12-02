#include "include_asm.h"
#include "ror.h"
#include "sdk/string.h"
#include "mag/magscenefocus.h"
extern "C" int strncmp(const char *, const char *, size_t);
extern const MagSceneFocusTexName D_002EEB10;
extern const char D_002EEB40[];
extern const char D_002EEB58[];
extern "C" MagSceneFocusGif *func_0021B4D0(void *, int, int, int);
extern "C" MagSceneFocusGif *func_00140990(void *, int, int, int, int, int, int, int, int, int);
extern "C" void func_00140B20(MagScene *, int);
extern "C" float func_00140D40(MagScene *, MagSceneFocusLerp *);
extern "C" float func_00140E60(MagScene *, MagSceneFocusLerp *, int, float, float);
extern "C" void func_00140FDC(MagScene *, int, int);
extern "C" void func_00141184(MagScene *, int, int, float);
extern "C" int func_0021F7E0(int, float);
extern "C" void *func_00223298(int, float);
extern "C" void *func_0021B550(void *, int, unsigned long long);
extern "C" void func_002232F0(int, void *);
extern "C" void func_0014186C(MagScene *);
extern "C" int func_001419D8(MagScene *, char *);
extern "C" char *strlwr(char *);
extern "C" int strcmp(const char *, const char *);
// Translated mechanically from m2c drafts: only what matches byte for byte.

INCLUDE_ASM("asm/nonmatchings/mag/magscenefocus", func_00140390);

extern "C" void func_0014062C(MagScene *arg0)
{
    MagSceneFocusObj *obj = (MagSceneFocusObj *)arg0->m_unk29540;
    for (int i = 0; i < 4; i++, obj++) {
        for (int j = 0; j < obj->m_unk510; j++) {
            func_00237830(obj->m_unk508[j], obj->m_unk508[j], obj->m_unk50C[j]);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mag/magscenefocus", func_001406B8);

// NON_MATCHING: 55/59 differ, 1 reloc differs (size 0xEC, game 0xF4), 60 edits
#ifdef NON_MATCHING
extern "C" MagSceneFocusGif *func_00140990(void *arg0, int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, int arg7, int arg8, int arg9)
{
    MagSceneFocusGif *q = func_0021B4D0(arg0, 4, 0x10, 0);
    q->m_prim = ((long long)arg1 << 6) | 0x116;
    q->m_v0 = (long long)arg2 | ((long long)arg3 << 16);
    q->m_v2 = (long long)arg4 | ((long long)arg5 << 16);
    q->m_v1 = (long long)arg6 | ((long long)arg7 << 16);
    q->m_v3 = (long long)arg8 | ((long long)arg9 << 16);
    q->m_tag1 = 0x5353F0ULL;
    q->m_tag0 = 0x6400000000008001ULL;
    return q + 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/mag/magscenefocus", func_00140990);
#endif

extern "C" void func_00140A84(MagScene *arg0)
{
    memset(arg0->m_unk853BC, 0, sizeof(arg0->m_unk853BC));
    MAG_FOCUS_I(arg0, MAG_FOCUS_TEX) = -1;
    MAG_FOCUS_F(arg0, MAG_FOCUS_STRENGTH) = 1.0f;
    MAG_FOCUS_F(arg0, MAG_FOCUS_FAR1) = 300.0f;
    MAG_FOCUS_F(arg0, MAG_FOCUS_FAR2) = 600.0f;
    MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) = 0;
    MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_POS) = 0;
}

INCLUDE_RODATA("asm/nonmatchings/mag/magscenefocus", D_002EEB10);

extern "C" void func_00140B20(MagScene *arg0, int arg1) {
    int tex = MAG_FOCUS_I(arg0, MAG_FOCUS_TEX);
    if (arg1 == 0) {
        if (tex != -1) {
            arg0->m_tex_info.releaseTex(tex);
            MAG_FOCUS_I(arg0, MAG_FOCUS_TEX) = -1;
        }
        MAG_FOCUS_I(arg0, MAG_FOCUS_MODE) = 0;
        MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) = 0;
        MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_POS) = 0;
        return;
    }
    if (tex == -1) {
        MagSceneFocusTexName buf = D_002EEB10;
        int idx = arg0->m_tex_info.func_00116B5C(&buf, "efffocus");
        MAG_FOCUS_I(arg0, MAG_FOCUS_TEX) = idx;
        if (idx == tex) {
            ror_assert(D_002EEB40, 0x89, D_002EEB58);
        }
    }
    MAG_FOCUS_I(arg0, MAG_FOCUS_MODE) = arg1;
}

extern "C" void func_00140C68(MagScene *arg0)
{
    if (MAG_FOCUS_I(arg0, MAG_FOCUS_LERP_STR_MAX) > 0) {
        MAG_FOCUS_F(arg0, MAG_FOCUS_STRENGTH) = func_00140D40(arg0, MAG_FOCUS_LERP(arg0, MAG_FOCUS_LERP_STRENGTH));
    }
    if (MAG_FOCUS_I(arg0, MAG_FOCUS_LERP_FAR1_MAX) > 0) {
        MAG_FOCUS_F(arg0, MAG_FOCUS_FAR1) = func_00140D40(arg0, MAG_FOCUS_LERP(arg0, MAG_FOCUS_LERP_FAR1));
    }
    if (MAG_FOCUS_I(arg0, MAG_FOCUS_LERP_FAR2_MAX) > 0) {
        MAG_FOCUS_F(arg0, MAG_FOCUS_FAR2) = func_00140D40(arg0, MAG_FOCUS_LERP(arg0, MAG_FOCUS_LERP_FAR2));
    }
    if (MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) != 0) {
        func_0014186C(arg0);
    }
}

extern "C" float func_00140D40(MagScene *arg0, MagSceneFocusLerp *arg1)
{
    int count = arg1->m_unk08 + 1;
    int max = arg1->m_unk0C;
    float start = arg1->m_unk00;
    arg1->m_unk08 = count;
    float res = start + ((arg1->m_unk04 - start) * (float)count) / (float)max;
    if (count >= max) {
        arg1->m_unk0C = 0;
    }
    return res;
}

// NON_MATCHING: 4/51 differ, 6 edits
#ifdef NON_MATCHING
extern "C" void func_00140D94(MagScene *arg0, int arg1, int arg2, float fparg0, float fparg1)
{
    switch (arg1) {
    case 1:
        MAG_FOCUS_F(arg0, MAG_FOCUS_FAR1) = func_00140E60(arg0, MAG_FOCUS_LERP(arg0, MAG_FOCUS_LERP_FAR1), arg2,
                                                          (fparg0 < 0.0f) ? MAG_FOCUS_F(arg0, MAG_FOCUS_FAR1) : fparg0, fparg1);
        break;
    case 2:
        MAG_FOCUS_F(arg0, MAG_FOCUS_FAR2) = func_00140E60(arg0, MAG_FOCUS_LERP(arg0, MAG_FOCUS_LERP_FAR2), arg2,
                                                          (fparg0 < 0.0f) ? MAG_FOCUS_F(arg0, MAG_FOCUS_FAR2) : fparg0, fparg1);
        break;
    default:
        break;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/mag/magscenefocus", func_00140D94);
#endif

extern "C" float func_00140E60(MagScene *arg0, MagSceneFocusLerp *arg1, int arg2, float fparg0, float fparg1)
{
    if (arg2 == 0) {
        arg1->m_unk0C = 0;
        return fparg1;
    }
    arg1->m_unk0C = arg2;
    arg1->m_unk04 = fparg1;
    arg1->m_unk08 = 0;
    arg1->m_unk00 = fparg0;
    return fparg0;
}

extern "C" void func_00140E88(MagScene *arg0, int arg1, int arg2)
{
    if (MAG_FOCUS_I(arg0, MAG_FOCUS_TEX) != -1) {
        float temp = MAG_FOCUS_F(arg0, MAG_FOCUS_STRENGTH);
        int flag = (arg2 & 1) ? 0 : 0x70;
        float f;
        MAG_FOCUS_F(arg0, MAG_FOCUS_ZBIAS) = 0.0f;
        if (temp <= 0.0f) {
            f = 0.01f;
        } else {
            f = temp;
        }
        MAG_FOCUS_F(arg0, MAG_FOCUS_STRENGTH) = f;
        if (MAG_FOCUS_I(arg0, MAG_FOCUS_MODE) & 2) {
            func_00140FDC(arg0, arg1, flag);
            func_00141184(arg0, arg1, flag, MAG_FOCUS_F(arg0, MAG_FOCUS_FAR2));
            func_00140FDC(arg0, arg1, flag);
            func_00141184(arg0, arg1, flag, MAG_FOCUS_F(arg0, MAG_FOCUS_FAR2));
        }
        if (MAG_FOCUS_I(arg0, MAG_FOCUS_MODE) & 1) {
            func_00140FDC(arg0, arg1, flag);
            func_00141184(arg0, arg1, flag, MAG_FOCUS_F(arg0, MAG_FOCUS_FAR1));
        }
        MAG_FOCUS_F(arg0, MAG_FOCUS_STRENGTH) = temp;
    }
}

extern "C" void func_00140FDC(MagScene *arg0, int arg1, int arg2)
{
    int temp_s2 = func_0021F7E0(arg1, MAG_FOCUS_F(arg0, MAG_FOCUS_ZBIAS) + 860.0f);
    MAG_FOCUS_F(arg0, MAG_FOCUS_ZBIAS) += 0.01f;
    void *p = func_00223298(temp_s2, 0.0f);
    p = func_0021B550(p, 0x4C, 0x40138ULL);
    p = func_0021B550(p, 0x18, 0ULL);
    p = func_0021B550(p, 6, (((unsigned int)(arg2 << 13) >> 8) | 0x24020000U) | ((unsigned long long)0x9000 << 18));
    p = func_0021B550(p, 0x3F, 0ULL);
    p = func_0021B550(p, 8, 5ULL);
    p = func_0021B550(p, 0x4A, 1ULL);
    p = func_0021B550(p, 1, 0x80808080ULL);
    p = func_0021B550(p, 0x14, 0x60ULL);
    p = func_0021B550(p, 0x47, 0x31001ULL);
    p = func_0021B550(p, 0x42, 0ULL);
    p = func_00140990(p, 1, 0, 0, 0x2000, 0x1C00, 0, 0, 0x1000, 0x1000);
    p = func_0021B550(p, 0x4A, 0ULL);
    func_002232F0(temp_s2, p);
}

INCLUDE_RODATA("asm/nonmatchings/mag/magscenefocus", D_002EEB40);

INCLUDE_RODATA("asm/nonmatchings/mag/magscenefocus", D_002EEB58);

INCLUDE_ASM("asm/nonmatchings/mag/magscenefocus", func_00141184);

extern "C" int func_0014159C(const char *arg0, const char *arg1)
{
    int len = strlen(arg1);
    int n = strlen(arg0) - len;
    for (int i = 0; i <= n; i++) {
        if (strncmp(arg0 + i, arg1, len) == 0) {
            return i;
        }
    }
    return -1;
}

extern "C" int func_00141634(const char *arg0, const char *arg1, char *arg2)
{
    int out = 0;
    int i = 0;
    int count = 0;
    int len0 = strlen(arg0);
    int len1 = strlen(arg1);
    register int start PS2_REG("$5") = 0; // pin global-alloc register to match game's $a1/$a2/$a0 split

    if (len0 > 0) {
        do {
            register int j PS2_REG("$6");
            for (j = 0; j < len1; j++) {
                if (arg0[i] == arg1[j]) {
                    break;
                }
            }
            if (j != len1) {
                int n = i - start;
                if (n > 0) {
                    memcpy(&arg2[out], &arg0[start], n);
                    out += n;
                    arg2[out++] = 0;
                    count++;
                }
                start = i + 1;
            }
            i++;
        } while (i < len0);
    }

    int n = i - start;
    if (n > 0) {
        memcpy(&arg2[out], &arg0[start], n);
        out += n;
        arg2[out] = 0;
        count++;
    }
    return count;
}

INCLUDE_RODATA("asm/nonmatchings/mag/magscenefocus", D_002EEB90);

INCLUDE_RODATA("asm/nonmatchings/mag/magscenefocus", D_002EEBA0);

extern "C" int func_00141770(const char *arg0)
{
    if (strcmp(arg0, "far1far2") == 0) {
        return 3;
    }
    if (strcmp(arg0, "far1") == 0) {
        return 1;
    }
    return (strcmp(arg0, "far2") == 0) ? 2 : 0;
}

extern "C" void func_001417E4(MagScene *arg0, int arg1, int arg2)
{
    if (arg1 != 0) {
        func_00140B20(arg0, 3);
        MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) = arg1;
        MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_SIZE) = arg2;
        MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_POS) = 0;
        MAG_FOCUS_I(arg0, MAG_FOCUS_WAIT_COUNT) = -1;
        MAG_FOCUS_I(arg0, MAG_FOCUS_WAIT_MAX) = -1;
    }
}

extern "C" void func_0014186C(MagScene *arg0)
{
    int n = MAG_FOCUS_I(arg0, MAG_FOCUS_WAIT_COUNT) + 1;
    int max = MAG_FOCUS_I(arg0, MAG_FOCUS_WAIT_MAX);
    MAG_FOCUS_I(arg0, MAG_FOCUS_WAIT_COUNT) = n;
    if (n >= max) {
        int len;
        char buf[0x80];
        goto next;
        do {
            strlwr(buf);
            if (!func_001419D8(arg0, buf)) {
                return;
            }
            MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_POS) += len;
        next:
            buf[0] = '\r';
            buf[1] = '\n';
            buf[2] = '\0';
            len = func_0014159C((const char *)(MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) + MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_POS)), buf);
            register int off PS2_REG("$5") = MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_POS); // pin $a1 so base+off stays in each branch
            if (len >= 0 && MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_SIZE) >= off + len) {
                memcpy(buf, (void *)(MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) + off), len);
                buf[len] = '\0';
                len += 2;
            } else {
                len = MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_SIZE) - off;
                memcpy(buf, (void *)(MAG_FOCUS_I(arg0, MAG_FOCUS_SCRIPT_BUF) + off), len);
                buf[len] = '\0';
            }
        } while (strlen(buf) != 0);
        func_00140B20(arg0, 0);
    }
}

INCLUDE_RODATA("asm/nonmatchings/mag/magscenefocus", D_002EEBD0);

INCLUDE_ASM("asm/nonmatchings/mag/magscenefocus", func_001419D8);
