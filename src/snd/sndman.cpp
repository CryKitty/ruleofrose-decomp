#include "include_asm.h"
#include "sndman.h"
#include "game/gamman.h"
#include "game/gamsnd.h"
extern "C" void rxSndSetMasterVolume(int, int);
extern "C" int func_00180230(SndMan *, SndSlot *);
extern "C" int func_00180F44(SndMan *, SndSlot *);
extern "C" void func_0017FC74(int, int);
extern "C" void rxSndSeStop(int, int);
extern "C" void func_0017FAC4(SndMan *, int);
extern "C" void func_0017FBA4(int, int);
int sndConvertId(int);
extern "C" int func_001E435C(GamSndMan *, int);
extern "C" int func_00180BE4(void *, int, int, int);
extern "C" int *func_0017F584(SndMan *, int);
extern "C" int X4_func_001E4908(int, int, int, int) asm("func_001E4908");
extern "C" int X4_func_001809D8(int, int, int, int) asm("func_001809D8");
extern "C" int atoi(const char *);
static inline GamSndMan *getSnd(GamMan *g) { return (GamSndMan *)g->m_snd; }

#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))
extern "C" int Xii_func_0017FB5C(int) asm("func_0017FB5C");
extern "C" int Xiii_func_0017FB00(int, int) asm("func_0017FB00");
extern "C" int Xiii_func_0017FBA4(int, int) asm("func_0017FBA4");
extern "C" int Xiii_func_00180A90(int, int) asm("func_00180A90");
extern "C" int Xiiii_memset(int, int, int) asm("memset");
// Translated mechanically from m2c drafts: only what matches byte for byte.
extern "C" int X_func_0017F3B8(...) asm("func_0017F3B8");
extern "C" int X_func_0017F514(...) asm("func_0017F514");
extern "C" int X_func_0017F530(...) asm("func_0017F530");
extern "C" int X_func_0017F584(...) asm("func_0017F584");
extern "C" int X_func_0017F6B8(...) asm("func_0017F6B8");
extern "C" int X_func_0017FAC4(...) asm("func_0017FAC4");
extern "C" int X_func_0017FB00(...) asm("func_0017FB00");
extern "C" int X_func_0017FB5C(...) asm("func_0017FB5C");
extern "C" int X_func_0017FBA4(...) asm("func_0017FBA4");
extern "C" int X_func_0017FC74(...) asm("func_0017FC74");
extern "C" int X_func_0017FD58(...) asm("func_0017FD58");
extern "C" int X_func_00180230(...) asm("func_00180230");
extern "C" int X_func_00180A90(...) asm("func_00180A90");
extern "C" int X_func_00180F44(...) asm("func_00180F44");
extern "C" int X_func_0018120C(...) asm("func_0018120C");
extern "C" int X_func_00181494(...) asm("func_00181494");
extern "C" int X_func_00237D80(...) asm("func_00237D80");
extern "C" int X_func_00237DB0(...) asm("func_00237DB0");
extern "C" int X_func_00237EB0(...) asm("func_00237EB0");
extern "C" int X_func_0023C0F8(...) asm("rxSndSeStop");
extern "C" int X_func_00241AC8(...) asm("rxSysTerm");
extern "C" int X_memset(...) asm("memset");
extern int D_006689BF;
extern int D_006A8DBF;
extern int D_007B40C0;

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017F0D0);

extern "C" void X___builtin_delete(void *) asm("__builtin_delete");

extern "C" void func_0017F13C(void *arg0, int arg1)
{
    if (arg1 & 1) {
        return X___builtin_delete(arg0);
    }
}

extern "C" void func_0017F164(int arg0)
{
    (*(int *)(int *)((char *)(arg0) + 0x0)) = 1;
    (*(int *)(int *)((char *)(arg0) + 0x1AF8)) = 0;
    X_func_00237D80();
}


INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017F188);

extern "C" void func_0017F200(int arg0)
{
    if ((*(int *)(arg0)) == 1) {
        X_func_0017F6B8();
        X_func_0018120C((int)&D_007B40C0);
        X_func_00237EB0();
        X_func_00181494((int)&D_007B40C0);
        X_func_0017F3B8(arg0);
    }
}


extern "C" void func_0017F264(SndMan *arg0, int arg1)
{
    switch (arg0->m_unk1AF8) {
    case 0:
        arg0->m_unk1AF8 = 2;
        arg0->m_unk1B00 = arg1;
        arg0->m_unk1AFC = 0;
        arg0->m_unk1B0C = 0;
        arg0->m_unk1B10 = 0;
        break;
    case 1:
    case 2:
        if (arg0->m_unk1B0C > 0 && arg0->m_masterLeft > 0) {
            arg0->m_unk1AFC = (int)((float)arg1 / ((float)arg0->m_masterLeft / (float)arg0->m_unk1B0C));
        } else {
            arg0->m_unk1AFC = 0;
        }
        arg0->m_unk1AF8 = 2;
        arg0->m_unk1B00 = arg1;
        break;
    }
}

// NON_MATCHING: 4/44 differ, 4 edits
#ifdef NON_MATCHING
extern "C" void func_0017F308(SndMan *arg0, int arg1)
{
    switch (arg0->m_unk1AF8) {
    case 0:
        arg0->m_unk1AFC = arg1;
        arg0->m_unk1B10 = arg0->m_masterRight;
        arg0->m_unk1AF8 = 1;
        arg0->m_unk1B0C = arg0->m_masterLeft;
        arg0->m_unk1B00 = arg1;
        break;
    case 1:
    case 2:
        if (arg0->m_unk1B0C > 0 && arg0->m_masterLeft > 0) {
            arg0->m_unk1AFC = (int)((float)arg1 / ((float)arg0->m_masterLeft / (float)arg0->m_unk1B0C));
        } else {
            arg0->m_unk1AFC = 0;
        }
        arg0->m_unk1AF8 = 1;
        arg0->m_unk1B00 = arg1;
        break;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017F308);
#endif

extern "C" void func_0017F3B8(SndMan *arg0)
{
    switch (arg0->m_unk1AF8) {
    case 0:
        break;
    case 1: {
        int t = arg0->m_unk1AFC;
        if (t > 0) {
            arg0->m_unk1AFC = t - 1;
            arg0->m_unk1B0C = (int)(((float)arg0->m_masterLeft / (float)arg0->m_unk1B00) * (float)t);
            arg0->m_unk1B10 = (int)(((float)arg0->m_masterRight / (float)arg0->m_unk1B00) * (float)t);
        } else {
            arg0->m_unk1B0C = 0;
            arg0->m_unk1B10 = 0;
            arg0->m_unk1AF8 = 0;
        }
        rxSndSetMasterVolume(arg0->m_unk1B0C, arg0->m_unk1B10);
        break;
    }
    case 2: {
        int t = arg0->m_unk1AFC;
        int n = arg0->m_unk1B00;
        if (t < n) {
            float fn = (float)n;
            float ft = (float)t;
            arg0->m_unk1AFC = t + 1;
            arg0->m_unk1B0C = (int)(((float)arg0->m_masterLeft / fn) * ft);
            arg0->m_unk1B10 = (int)(((float)arg0->m_masterRight / fn) * ft);
        } else {
            arg0->m_unk1B0C = arg0->m_masterLeft;
            arg0->m_unk1B10 = arg0->m_masterRight;
            arg0->m_unk1AF8 = 0;
        }
        rxSndSetMasterVolume(arg0->m_unk1B0C, arg0->m_unk1B10);
        break;
    }
    }
}

extern "C" void func_0017F514(int arg0, int arg1)
{
    M2C_FIELD(arg1, int *, 0) = -1;
    M2C_FIELD(arg1, int *, 4) = -1;
    M2C_FIELD(arg1, int *, 8) = -1;
    M2C_FIELD(arg1, int *, 0xC) = -1;
    M2C_FIELD(arg1, int *, 0x10) = -1;
}

extern "C" void func_0017F530(int arg0)
{
    int *p = (int *)(arg0 + 0x234);
    int i;
    for (i = 0x2F; i >= 0; i--) {
        X_func_0017F514(arg0, (int)p);
        p = (int *)((char *)p + 0x84);
    }
}

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017F584);

extern "C" void func_0017F5E8(SndMan *arg0, int arg1)
{
    int i;
    for (i = 0; i < 0x30; i++) {
        SndSlot *p = (SndSlot *)func_0017F584(arg0, i);
        if (p != 0) {
            switch (arg1 & p->m_unk00) {
            case 1:
                p->m_unk10 = 7;
                break;
            case 8: {
                int v = p->m_unk14;
                p->m_unk10 = 7;
                if (v >= 0) {
                    rxSndSeStop(v, 1);
                }
                p->m_unk14 = -1;
                func_0017FAC4(arg0, p->m_unk04);
                func_0017FBA4((int)arg0, (int)p);
                break;
            }
            }
        }
    }
}

extern "C" void func_0017F6B8(SndMan *arg0)
{
    int i;
    for (i = 0; i < 0x30; i++) {
        SndSlot *p = (SndSlot *)func_0017F584(arg0, i);
        if (p != 0) {
            switch (p->m_unk00) {
            case 2:
                break;
            case 4:
                break;
            case 1:
                if (func_00180230(arg0, p) < 0) {
                    func_0017FAC4(arg0, p->m_unk04);
                    func_0017FC74((int)arg0, (int)p);
                }
                break;
            case 8:
                if (func_00180F44(arg0, p) < 0) {
                    func_0017FAC4(arg0, p->m_unk04);
                    func_0017FBA4((int)arg0, (int)p);
                }
                break;
            }
        }
    }
}

extern "C" int func_0017F7AC(int arg0, int arg1, int arg2)
{
    int v;
    int base = (int)&D_007812C0;
    if (X4_func_001E4908(base + 0x18E00, arg1, (int)&v, 1) == 0) {
        return -1;
    }
    return X4_func_001809D8(arg0, *(unsigned short *)(v + 0x20), v, arg2);
}

extern "C" int func_0017F81C(int arg0, int arg1)
{
    int v;
    int base = (int)&D_007812C0;
    if (X4_func_001E4908(base + 0x18E00, arg1, (int)&v, 1) == 0) {
        return -1;
    }
    return Xiii_func_00180A90(arg0, *(unsigned short *)(v + 0x20));
}

extern "C" void func_0017F878(int arg0, unsigned char *arg1, int arg2)
{
    char buf[3];

    buf[0] = arg1[3];
    buf[1] = arg1[4];
    buf[2] = 0;
    int n = atoi(buf);
    *(int *)(arg0 + 0x1AF4) = n;
    X4_func_001809D8(arg0, n, (int)arg1, arg2);
}

extern "C" int func_0017F8E4(int arg0)
{
    return Xiii_func_00180A90((int) arg0, M2C_FIELD(arg0, int *, 0x1AF4));
}

extern "C" int func_0017F8FC(SndMan *arg0, int arg1)
{
    SND_PARAM *p;
    int id = sndConvertId(arg1);
    GamSndMan *snd = getSnd(&D_007812C0);
    if (func_001E435C(snd, id) == 0) {
        return -1;
    }
    func_001E4908(snd, id, &p, 1);
    if (func_001E4908(snd, id, &p, 1) == 0) {
        return -1;
    }
    return func_00180BE4(arg0, p->m_unk20, p->m_unk22, p->m_unk24);
}

extern "C" int func_0017F9AC(SndMan *arg0, int arg1)
{
    int i;

    switch (arg1) {
    case 0:
        for (i = 0; i < 2; i++) {
            if (((arg0->m_unk24[0] >> i) & 1) == 0) {
                return i;
            }
        }
        return -1;
    case 1:
        for (i = 2; i < 0x20; i++) {
            if (((arg0->m_unk24[0] >> i) & 1) == 0) {
                return i;
            }
        }
    default:
        for (i = 0; i < 0x10; i++) {
            if (((arg0->m_unk24[1] >> i) & 1) == 0) {
                return i + 0x20;
            }
        }
        return -1;
    }
}

extern "C" int func_0017FA5C(int arg0, int arg1, int arg2)
{
    switch (arg1) {
    case 0:
        return ((((*(unsigned int *)(arg0 + 0x24) >> arg2) & 1) == 0) ? arg2 : -1);
    case 1:
        return -1;
    default:
        return -1;
    }
}

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017FA90);

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017FAC4);

extern "C" void func_0017FB00(int arg0, int arg1)
{
    *(int *)(arg1 + 0x00) = 1;
    *(int *)(arg1 + 0x0C) = 0;
    *(int *)(arg1 + 0x10) = 5;
    *(int *)(arg1 + 0x14) = -1;
    *(int *)(arg1 + 0x18) = -1;
    *(int *)(arg1 + 0x1C) = -1;
    *(int *)(arg1 + 0x20) = 0;
    *(int *)(arg1 + 0x24) = -1;
    *(int *)(arg1 + 0x28) = 1;
    *(int *)(arg1 + 0x2C) = 0x80;
    *(int *)(arg1 + 0x30) = 0x80;
    *(int *)(arg1 + 0x34) = 0;
    *(int *)(arg1 + 0x38) = 0;
    *(float *)(arg1 + 0x3C) = 1.0f;
    *(int *)(arg1 + 0x40) = 0;
    *(char *)(arg1 + 0x44) = 0;
}

extern "C" int func_0017FB5C(int arg0)
{
    int i;
    int off;
    int p;
    int addr;

    i = 0;
    p = arg0 + 0x234;
    off = 0;
    do {
        addr = off + arg0;
        off += 0x84;
        if (M2C_FIELD(addr, int *, 0x238) == -1) {
            return p;
        }
        p += 0x84;
        i += 1;
    } while (i < 0x30);
    return 0;
}

extern "C" void func_0017FBA4(int arg0, int arg1)
{
    if (arg1 != 0) {
        X_func_0017F514();
    }
}


extern "C" int func_0017FBC4(int arg0, int arg1)
{
    int temp_v0;
    int temp_v0_2;

    temp_v0 = Xii_func_0017FB5C((int) arg0);
    if (temp_v0 != 0) {
        Xiii_func_0017FB00((int) arg0, temp_v0);
        if (arg1 == 0) {
            M2C_FIELD(temp_v0, int *, 0x40) = (int) ((int) (int)&D_006689BF & ~0x3F);
        } else {
            M2C_FIELD(temp_v0, int *, 0x40) = (int) ((int) (int)&D_006A8DBF & ~0x3F);
        }
        temp_v0_2 = M2C_FIELD(temp_v0, int *, 0x40);
        if (temp_v0_2 == 0) {
            Xiii_func_0017FBA4((int) arg0, temp_v0);
            return 0;
        }
        Xiiii_memset((int) temp_v0_2, 0, 0x40000);
        
        return temp_v0;
    }
    return temp_v0;
}

extern "C" void func_0017FC74(int arg0, int arg1)
{
    X_func_0017FBA4(arg0, arg1);
}


extern "C" int func_0017FC90(SndMan *arg0)
{
    int count = 0;
    for (int i = 0; i < 0x30; i++) {
        if ((arg0->m_unk24[i >> 5] >> (i & 0x1F)) & 1) {
            int *p = func_0017F584(arg0, i);
            if (p != 0 && *p == 1) {
                count++;
            }
        }
    }
    return count;
}

extern "C" int func_0017FD1C(int arg0, int arg1)
{
    return X_func_0017FD58(arg0, arg1, 1, -1, 0);
}

extern "C" int func_0017FD3C(int arg0, int arg1, int arg2)
{
    return X_func_0017FD58(arg0, arg1, arg2, -1, 0);
}

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_0017FD58);

extern "C" int func_0017FF58(int arg0, int arg1, int arg2, int arg3, int arg4, float fparg0)
{
    int p = X_func_0017F584();
    if (p == 0) {
        return -1;
    }
    if (*(int *)p != 1) {
        return -1;
    }
    if (arg2 != -0x400) {
        *(int *)(p + 0x2c) = arg2;
    }
    if (arg3 != -0x400) {
        *(int *)(p + 0x30) = arg3;
    }
    if (fparg0 != -1024.0f) {
        *(float *)(p + 0x3c) = fparg0;
    }
    if (arg4 != -0x400) {
        *(int *)(p + 0x34) = arg4;
    }
    int v = *(int *)(p + 0x10);
    if (v != 0) {
        if (v == 2) {
            *(int *)(p + 0x10) = 3;
        }
    }
    return 0;
}

extern "C" int func_0018000C(int arg0, int arg1, int arg2)
{
    int *p = (int *)X_func_0017F584(arg0, arg1);
    if (p == 0) {
        return -1;
    }
    if (p[0] != 1) {
        return -1;
    }
    if (arg2 != -0x400) {
        p[13] = arg2;
    }
    int state = p[4];
    if (state != 0) {
        if (state == 2) {
            p[4] = 3;
        }
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_00180078);

extern "C" int func_001800D0(int arg0, int arg1)
{
    int *p = (int *)X_func_0017F584(arg0, arg1);
    if (p == 0) {
        return -1;
    }
    if (p[0] == 1) {
        return p[4];
    }
    return -1;
}

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_00180108);

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_00180168);

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_001801C8);

// D_002F3148: the end of unk/WrdSrv's .rodata now (config/splits_manual.tsv)

INCLUDE_ASM("asm/nonmatchings/snd/sndman", func_00180230);
