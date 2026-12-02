#include "include_asm.h"
#include "mag/magscene.h"
#include "dog/dogcamera.h"
#include "sdk/math.h"
extern const char D_002EE5D0[];
#define M2C_FIELD(expr, type, offset) (*(type)((char *)(expr) + (offset)))
// Translated mechanically from m2c drafts: only what matches byte for byte.

INCLUDE_RODATA("asm/nonmatchings/mag/magscenecamera", D_002EE5D0);

INCLUDE_RODATA("asm/nonmatchings/mag/magscenecamera", D_002EE5E8);

// NON_MATCHING: 29/177 differ, 29 edits
#ifdef NON_MATCHING
struct MagCamPathData {
    unsigned char m_pos_num;        // +0x00
    signed char m_unk01;            // +0x01
    signed char m_unk02;            // +0x02
    unsigned char m_unk03;          // +0x03
    unsigned char m_unk04[0x1C];
    int m_unk20;                    // +0x20
    int m_unk24;                    // +0x24
    float m_unk28;                  // +0x28
    float m_unk2C;                  // +0x2C
    DogVector m_pos[1];             // +0x30
};
struct MagCamWork {
    DogVector m_pos;                // +0x00
    DogVector m_dir;                // +0x10
    float m_distance;               // +0x20
};
void vecLerp(float *theOut, const float *a, const float *b, float t);
extern const char D_002EE5E8[];
extern "C" void func_0013C664(MagScene *self, MagCamWork &theWork, MagCamPathData *ppath)
{
    int numpos = ppath->m_pos_num;
    if (!(numpos > 0 && numpos < 256)) {
        ror_assert(D_002EE5D0, 0x42, D_002EE5E8);
    }
    if (numpos >= 2) {
        int pa = ppath->m_unk20;
        if (pa < 0 || pa > numpos - 1) {
            ror_assert(D_002EE5D0, 0x47, "pa >= 0 && pa <= numpos-1");
        }
        float pb = ppath->m_unk28;
        if (!(pb >= 0.0f && pb < 1.0f)) {
            ror_assert(D_002EE5D0, 0x4A, "pb >= 0.0f && pb < 1.0f");
        }
        DogVector *ppos = ppath->m_pos;
        int pa1 = pa;
        int pa2;
        if (ppath->m_unk01 == 0) {
            if (pa == numpos - 1) {
                if (pb != 0.0f) {
                    ror_assert(D_002EE5D0, 0x55, "pb == 0.0f");
                }
                pa1 = numpos - 2;
            }
            pa2 = pa1 + 1;
        } else {
            pa2 = (pa + 1) % numpos;
        }
        DogVector p1((ppos + pa1)->m_x, (ppos + pa1)->m_y, (ppos + pa1)->m_z, 0.0f);
        DogVector p2((ppos + pa2)->m_x, (ppos + pa2)->m_y, (ppos + pa2)->m_z, 0.0f);
        theWork.m_distance = (ppos + pa2)->m_w;
        if (!(theWork.m_distance > 0.0f)) {
            ror_assert(D_002EE5D0, 0x6B, "theWork.m_distance > 0.0f");
        }
        if (pb == 0.0f) {
            theWork.m_pos.m_x = (ppos + pa)->m_x;
            theWork.m_pos.m_y = (ppos + pa)->m_y;
            theWork.m_pos.m_z = (ppos + pa)->m_z;
            theWork.m_pos.m_w = 1.0f;
        } else {
            if (pa != pa1) {
                ror_assert(D_002EE5D0, 0x77, "pa == pa1");
            }
            vecLerp(&theWork.m_pos.m_x, &p1.m_x, &p2.m_x, pb);
        }
        DogVector *pdir = &theWork.m_dir;
        *pdir = p2;
        pdir->set(pdir->m_x - p1.m_x, pdir->m_y - p1.m_y, pdir->m_z - p1.m_z);
        pdir->m_x /= theWork.m_distance;
        theWork.m_dir.m_w = 0.0f;
        theWork.m_dir.m_y /= theWork.m_distance;
        theWork.m_dir.m_z /= theWork.m_distance;
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/mag/magscenecamera", func_0013C664);
#endif

extern "C" void func_0013C928(void) {
}

extern "C" void func_0013C930(MagScene *arg0)
{
    arg0->getCamera()->save();
    arg0->m_unk2AD84 = arg0->m_unk2AD50;
    arg0->m_unk2AD88 = arg0->m_unk2AD58;
    arg0->m_unk2AD8C = arg0->m_unk2AD5C;
    arg0->m_unk2AD90 = arg0->m_unk2AD60;
    arg0->m_unk2AD94 = arg0->m_unk2AD64;
    arg0->m_unk2AD98 = arg0->m_unk2AD68;
    arg0->m_unk2AD80++;
}

extern "C" void func_0013CA10(MagScene *arg0)
{
    arg0->getCamera()->restore();
    arg0->m_unk2AD50 = arg0->m_unk2AD84;
    arg0->m_unk2AD58 = arg0->m_unk2AD88;
    arg0->m_unk2AD5C = arg0->m_unk2AD8C;
    arg0->m_unk2AD60 = arg0->m_unk2AD90;
    arg0->m_unk2AD64 = arg0->m_unk2AD94;
    arg0->m_unk2AD68 = arg0->m_unk2AD98;
    arg0->m_unk2AD80--;
}

INCLUDE_ASM("asm/nonmatchings/mag/magscenecamera", func_0013CAF0__8MagSceneii);

INCLUDE_RODATA("asm/nonmatchings/mag/magscenecamera", D_002EE768);

INCLUDE_RODATA("asm/nonmatchings/mag/magscenecamera", D_002EE778);

// NON_MATCHING: 8/164 differ, 11 edits
#ifdef NON_MATCHING
extern "C" int func_0013DFE0(MagScene *, MagCamPathData *, const DogVector *, float);
extern "C" float func_0013D8F8(MagScene *, MagCamPathData *, const DogVector *, int);
extern "C" void func_0013E190(MagScene *, const DogVector *, int, int, float);
extern "C" void func_0013D240(MagScene *self, float fparg0)
{
    if ((unsigned int)(self->m_unk2AD50 - 3) < 2U && self->m_unk2AD58 >= 0) {
        if (self->m_actor[self->m_unk2AD58].isAlive()) {
            DogVector pos;
            pos = self->m_actor[self->m_unk2AD58].m_unk40;
            pos.m_y -= 120.0f;
            MagCamPathData *ppath = (MagCamPathData *)(*(MagUnk29890 (*)[3])&self->m_unk29890)[self->m_unk2AD68].m_unk1AC[self->m_unk2AD64];
            DogVector *ppos = ppath->m_pos;
            if (ppath->m_pos_num == 0) {
                ror_assert(D_002EE5D0, 0x177, "ppath->m_pos_num > 0");
            }
            if (ppath->m_pos_num == 1) {
                func_0013E190(self, ppos, 0, ppath->m_pos_num, 0.0f);
                self->getCamera()->lookAt(pos, 0);
            } else {
                int idx = func_0013DFE0(self, ppath, &pos, fparg0);
                if (idx < ppath->m_pos_num - 1) {
                    ppath->m_unk20 = idx;
                    ppath->m_unk28 = 0.0f;
                } else {
                    ppath->m_unk20 = ppath->m_pos_num - 2;
                    ppath->m_unk28 = 0.9f;
                }
                float prev = 0.0f;
                for (int i = 0; i < 1000; i++) {
                    float cur = func_0013D8F8(self, ppath, &pos, 0);
                    float diff = prev - cur;
                    prev = cur;
                    if (diff < 5.0f && diff > -5.0f) {
                        break;
                    }
                    func_0013E190(self, ppos, ppath->m_unk20, ppath->m_pos_num, ppath->m_unk28);
                }
                self->getCamera()->lookAt(pos, 0);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/mag/magscenecamera", func_0013D240);
#endif

extern "C" float func_0013D4D0(int arg0)
{
    int temp_v0;

    temp_v0 = *(int *)((M2C_FIELD(arg0, int *, 0x2AD64) * 4) + M2C_FIELD(((M2C_FIELD(arg0, int *, 0x2AD68) * 0x520) + arg0), int *, 0x29A3C));
    return (float) M2C_FIELD(temp_v0, int *, 0x20) + M2C_FIELD(temp_v0, float *, 0x28);
}

extern "C" void func_0013D52C(MagScene *arg0, float fparg0)
{
    float ipart;
    MagUnk29890Sub *p = (*(MagUnk29890 (*)[3])&arg0->m_unk29890)[arg0->m_unk2AD68].m_unk1AC[arg0->m_unk2AD64];
    p->m_unk28 = modff(fparg0, &ipart);
    p->m_unk20 = (int)ipart;
}

extern "C" int func_0013D5AC__8MagScenePi(int arg0, int arg1)
{
    if (arg1 != 0) {
        (*(int *)(int *)((char *)(arg1) + 0x0)) = (int) (*(int *)(int *)((char *)(arg0) + 0x2AD50));
        (*(int *)(int *)((char *)(arg1) + 0x4)) = (int) (*(int *)(int *)((char *)(arg0) + 0x2AD58));
    }
    return (*(int *)(int *)((char *)(arg0) + 0x2AD50));
}


// NON_MATCHING: 52/197 differ, 63 edits
#ifdef NON_MATCHING
extern "C" void func_0013C664(MagScene *self, MagCamWork &theWork, MagCamPathData *ppath);
float vecDot(float *a, float *b);
extern "C" void func_0013D5E4(MagScene *self)
{
    if ((unsigned int)(self->m_unk2AD50 - 3) < 2U && self->m_unk2AD58 >= 0) {
        if (self->m_actor[self->m_unk2AD58].isAlive()) {
            if (self->m_unk2AD68 < 0) {
                ror_assert(D_002EE5D0, 0x1DC, "m_cam_map_no >= 0");
            }
            if (self->m_unk2AD64 < 0) {
                ror_assert(D_002EE5D0, 0x1DD, "m_cam_path_no >= 0");
            }
            MagCamPathData *ppath = (MagCamPathData *)(*(MagUnk29890 (*)[3])&self->m_unk29890)[self->m_unk2AD68].m_unk1AC[self->m_unk2AD64];
            int numpos = ppath->m_pos_num;
            if (numpos == 1) {
                if (ppath->m_unk02 == 1) {
                    ppath->m_unk03 = (ppath->m_unk03 + 1) & 1;
                    goto update;
                }
            } else {
                DogVector pos;
                pos = self->m_actor[self->m_unk2AD58].m_unk40;
                pos.m_y -= 120.0f;
                MagCamWork work;
                MagCamWork *pwork = &work;
                func_0013C664(self, *pwork, ppath);
                DogVector delta = pos;
                delta.m_x -= pwork->m_pos.m_x;
                delta.m_w = 0.0f;
                delta.m_y -= pwork->m_pos.m_y;
                delta.m_z -= pwork->m_pos.m_z;
                float dist = pwork->m_distance;
                float d = vecDot(&delta.m_x, &pwork->m_dir.m_x) / dist;
                float pb = ppath->m_unk28;
                int pa = ppath->m_unk20;
                float t = ((float)pa + pb) + 2.0f * d;
                int new_pa;
                float new_pb;
                if (t < 0.0f) {
                    new_pb = 0.0f;
                    new_pa = 0;
                } else if (t > (float)(numpos - 1)) {
                    new_pa = numpos - 1;
                    new_pb = 0.0f;
                } else {
                    float ipart;
                    new_pb = modff(t, &ipart);
                    new_pa = (int)ipart;
                }
                if (new_pa != pa || new_pb != pb) {
                    ppath->m_unk2C = new_pb;
                    ppath->m_unk24 = new_pa;
                    goto update;
                }
            }
            return;
        update:
            self->m_unk2AD54 = 0;
            self->m_unk2AD50 |= 0x10;
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/mag/magscenecamera", func_0013D5E4);
#endif

INCLUDE_ASM("asm/nonmatchings/mag/magscenecamera", func_0013D8F8);

// NON_MATCHING: 73/105 differ, 1 reloc differs (size 0x1A4, game 0x1B0), 44 edits
#ifdef NON_MATCHING
float vecLength(float *v);
extern "C" int func_0013DFE0(MagScene *arg0, MagCamPathData *arg1, const DogVector *arg2, float fparg0)
{
    int n = arg1->m_pos_num;
    if (n < 2) {
        return 0;
    }
    int start = 0;
    if (fparg0 >= 0.0f) {
        if (fparg0 <= 100.0f) {
            return (int)(fparg0 * ((float)n - 1.0f) / 100.0f);
        }
    } else {
        start = 0;
    }
    DogVector *pos = arg1->m_pos;
    int max = n - 1;
    int i = (max < start) ? max : start;
    float bestDist = 1e8f;
    int best = 0;
    if (i < max) {
        DogVector *p = pos + i;
        do {
            DogVector v1;
            v1.m_x = p->m_x;
            DogVector v2;
            v2 = *arg2;
            v1.m_y = p->m_y;
            v1.m_z = p->m_z;
            p++;
            v1.m_w = 0.0f;
            v2.m_x -= v1.m_x;
            v2.m_y -= v1.m_y;
            v2.m_z -= v1.m_z;
            v2.m_w = 0.0f;
            float d = vecLength(&v2.m_x);
            if (d < bestDist && d > 500.0f) {
                bestDist = d;
                best = i;
            }
            i++;
        } while (i < max);
    }
    return best;
}
#else
INCLUDE_ASM("asm/nonmatchings/mag/magscenecamera", func_0013DFE0);
#endif

extern "C" void func_0013E190(MagScene *self, const DogVector *thePos, int theI, int theMax, float theF)
{
    if (!thePos) {
        ror_assert(D_002EE5D0, 0x398, "thePos");
    }
    if (!(theI >= 0 && theI < theMax)) {
        ror_assert(D_002EE5D0, 0x399, "theI >= 0 && theI < theMax");
    }
    if (!(theF >= 0.0f && theF <= 1.0f)) {
        ror_assert(D_002EE5D0, 0x39A, "theF >= 0.0f && theF <= 1.0f");
    }
    const DogVector *p1 = thePos + theI;
    float z = p1->m_z;
    float y = p1->m_y;
    float x = p1->m_x;
    const DogVector *p2 = thePos + (theI + 1) % theMax;
    if (theF > 0.0f) {
        x += (p2->m_x - x) * theF;
        y += (p2->m_y - y) * theF;
        z += (p2->m_z - z) * theF;
    }
    DogCamera *cam = self->getCamera();
    cam->m_unk40.m_x = x;
    cam->m_unk40.m_y = y;
    cam->m_unk40.m_z = z;
    cam->m_unk90 = 1;
}
