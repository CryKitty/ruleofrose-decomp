#include "include_asm.h"
#include "unk/TskEnemyMove.h"

extern float D_002FF230[];
extern float D_002FF240[];
extern int D_002FF250[];
extern float D_002FF260[];
extern float D_002FF270[];
extern int D_002FF280[];
extern const char D_002FF2F0[];
extern const char D_002FF2F8[];
extern int D_002FF5C0[];
extern int D_002FF600[];

extern "C" int func_001FD424(TskEnemyAct *arg0)
{
    DogActor *actor = &D_006FE6A0[arg0->m_chrID];
    switch (arg0->m_step) {
    case 0:
        func_0016A8A4(arg0->m_oid, 0xB);
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, actor->func_0010A650());
        arg0->m_step = 1;
        arg0->m_timer = 0;
        break;
    case 1: {
        int cur = arg0->m_timer;
        int start = arg0->m_unk44;
        int end = arg0->m_unk48;
        if ((float)(unsigned int)(cur >= start && cur <= end) != 0.0f) {
            int hit = 0;
            unsigned int pcOid = D_007812C0.getPCPtr() ? D_007812C0.getPCPtr()->getOID() : 0;
            if (D_006E9840.func_00118FEC() != 9 &&
                func_00169F94(arg0->m_oid, 1U, pcOid, arg0->m_unk40) != 0) {
                hit = 1;
                func_001FAC60(0xB, arg0->m_oid, 0, 0, arg0->m_unk3C, pcOid, 0);
            }
            unsigned int dogOid = D_007812C0.getDogPtr() ? D_007812C0.getDogPtr()->getOID() : 0;
            if (D_006E9840.func_00119090() != 0xA &&
                D_006E9840.func_00119090() != 0xD &&
                func_00169F94(arg0->m_oid, 1U, dogOid, arg0->m_unk40) != 0) {
                hit = 1;
                func_001FAC60(0xB, arg0->m_oid, 0, 0, arg0->m_unk3C, dogOid, 0);
            }
            if (hit != 0) {
                func_0016A8A4(arg0->m_oid, 1);
            }
        }
        if (arg0->m_timer == arg0->m_unk48) {
            arg0->m_step = 3;
        }
        break;
    }
    case 2:
        if (arg0->m_timer == 30) {
            return 1;
        }
        break;
    case 3:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 999:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FD6BC(TskEnemyAct *arg0)
{
    DogActor *actor = &D_006FE6A0[arg0->m_chrID];
    switch (arg0->m_step) {
    case 0:
        func_0016A8A4(arg0->m_oid, 0xB);
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, actor->func_0010A650());
        arg0->m_step++;
        arg0->m_timer = 0;
        break;
    case 1: {
        int cur = arg0->m_timer;
        int start = arg0->m_unk44;
        int end = arg0->m_unk48;
        if ((float)(unsigned int)(cur >= start && cur <= end) != 0.0f) {
            unsigned short uid;
            unsigned short hitType;
            unsigned int wepOid;
            float range;
            int hit = 0;
            func_001D1C80(&D_007812C0, arg0->m_oid, 0x66, &uid);
            func_001D1C80(&D_007812C0, arg0->m_oid, 0x67, &wepOid);
            func_001DC48C(D_007812C0.m_unq, uid, 0x22, &hitType);
            func_001DC48C(D_007812C0.m_unq, uid, 0x30, &range);
            unsigned int pcOid = D_007812C0.getPCPtr() ? D_007812C0.getPCPtr()->getOID() : 0;
            if (D_006E9840.func_00118FEC() != 9 &&
                func_00169F94(wepOid, hitType, pcOid, range) != 0) {
                hit = 1;
                func_001FAC60(0xB, arg0->m_oid, 0, 0, arg0->m_unk3C, pcOid, 0);
            }
            unsigned int dogOid = D_007812C0.getDogPtr() ? D_007812C0.getDogPtr()->getOID() : 0;
            if (D_006E9840.func_00119090() != 0xA &&
                D_006E9840.func_00119090() != 0xD &&
                func_00169F94(wepOid, hitType, dogOid, range) != 0) {
                hit = 1;
                func_001FAC60(0xB, arg0->m_oid, 0, 0, arg0->m_unk3C, dogOid, 0);
            }
            if (hit != 0) {
                func_0016A8A4(arg0->m_oid, 3);
            }
        }
        if (arg0->m_timer == arg0->m_unk48) {
            arg0->m_step = 20;
        }
        break;
    }
    case 10:
        if (arg0->m_timer == 30) {
            return 1;
        }
        break;
    case 20:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 999:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}

// NON_MATCHING: 0 text diffs (MATCH in .text); blocked by TU merge with TskEnemyMove (0x0020067C) — ee-gcc deduplicates DogModel::getNodeIndexByName ASSERT strings ("dog/dogmodel.h", "m_i3r_root", "p") against func_0020313C
#ifdef NON_MATCHING
struct TskEnemyThrowParam {
    float m_v[8];
};

extern "C" int func_001FD9BC(TskEnemyAct *arg0)
{
    float rot[4];
    float pos[4];
    float mtx[4][4];
    float offset[4];
    TskEnemyThrowParam motion;
    TskEnemyThrowParam temp;
    DogActor *actor = D_006FBD80.getActor(arg0->m_chrID);
    switch (arg0->m_step) {
    case 0:
        func_0016A8A4(arg0->m_oid, 0xB);
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, actor->func_0010A650());
        arg0->m_step++;
        arg0->m_timer = 0;
        break;
    case 1:
        if (arg0->m_timer >= arg0->m_unk44) {
            int index = func_001CBE38(&D_007812C0, arg0->m_unk4C);
            D_006E9840.attachActor(index, -1, 0);
            func_001D06B8(&D_007812C0, arg0->m_oid, rot);
            int bone = D_006FBD80.getActor(arg0->m_chrID)->getNodeIndexByName("p_hn_r");
            offset[0] = 0.0f;
            offset[1] = 0.0f;
            offset[2] = 0.0f;
            D_006FBD80.getActor(arg0->m_chrID)->vfunc17(mtx, bone);
            pos[0] = mtx[3][0] + offset[0];
            pos[1] = mtx[3][1] + offset[1];
            pos[2] = mtx[3][2] + offset[2];
            func_001D06B8(&D_007812C0, arg0->m_oid, rot);
            func_001CFBE4(&D_007812C0, arg0->m_unk4C, pos);
            float vx = sinf(rot[1]) * arg0->m_unk58[0];
            float vz = cosf(rot[1]) * arg0->m_unk58[0];
            float len = sqrtf(vx * vx + vz * vz);
            memset(&temp, 0, sizeof(temp));
            temp.m_v[0] = vx;
            float vy = len * cosf(arg0->m_unk54f);
            temp.m_v[2] = vz;
            temp.m_v[4] = 1.0f;
            temp.m_v[1] = vy;
            motion = temp;
            func_001CFE78(&D_007812C0, arg0->m_unk4C, rot);
            func_001331F4(&D_006FBD80, index, 1, 0, 0, 0, 0.016666695f);
            CmnITask *task = (CmnITask *)operator new(0x80);
            func_001EEAEC(task, arg0->m_unk4C, &motion);
            func_001E71FC(&D_007A3D80, 1, -1, 1, 0, task, 0, 0, 1);
            arg0->m_step = 20;
        }
        break;
    case 10:
        if (arg0->m_timer == 30) {
            return 1;
        }
        break;
    case 20:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 999:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/TskEnemyMove", func_001FD9BC);
#endif

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF040);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF058);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF068);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF078);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF0A0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF0A8);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF0B8);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF0C8);

extern "C" int func_001FDDB8(TskEnemyAct *arg0)
{
    float pos0[4];
    float pos1[4];
    float baseYaw = D_006FE6A0[arg0->m_chrID].func_0010A650();
    func_001D890C(arg0->m_obj, pos0);
    for (int i = 0; i < 3; i++) {
        float yaw = baseYaw - D_002FF230[i];
        if (yaw < -3.14159265358979323846) {
            yaw += 2.0 * 3.14159265358979323846;
        }
        if (yaw > 3.14159265358979323846) {
            yaw -= 2.0 * 3.14159265358979323846;
        }
        float dist = D_002FF240[i];
        pos1[0] = pos0[0] + sinf(yaw) * dist;
        pos1[2] = pos0[2] + cosf(yaw) * dist;
        pos1[1] = 0.0f;
        if (func_001D7F48(&D_007812C0, pos1, 0) != 0 &&
            func_001D5A0C(&D_007812C0, pos1, arg0->m_oid, 0, 0, 0) == 0) {
            return D_002FF250[i];
        }
    }
    arg0->m_flags |= 8;
    return arg0->m_step;
}

extern "C" int func_001FDF8C(TskEnemyAct *arg0)
{
    float pos0[4];
    float pos1[4];
    float baseYaw = D_006FE6A0[arg0->m_chrID].func_0010A650();
    func_001D890C(arg0->m_obj, pos0);
    for (int i = 0; i < 3; i++) {
        float yaw = baseYaw - D_002FF260[i];
        if (yaw < -3.14159265358979323846) {
            yaw += 2.0 * 3.14159265358979323846;
        }
        if (yaw > 3.14159265358979323846) {
            yaw -= 2.0 * 3.14159265358979323846;
        }
        float dist = D_002FF270[i];
        pos1[0] = pos0[0] + sinf(yaw) * dist;
        pos1[2] = pos0[2] + cosf(yaw) * dist;
        pos1[1] = 0.0f;
        if (func_001D7F48(&D_007812C0, pos1, 0) != 0 &&
            func_001D5A0C(&D_007812C0, pos1, arg0->m_oid, 0, 0, 0) == 0) {
            return D_002FF280[i];
        }
    }
    arg0->m_flags |= 8;
    return arg0->m_step;
}

static inline int chkFlag3EC(const ACHRstat *obj, int mask)
{
    return (obj->m_unk3EC[0] & mask) ? 1 : 0;
}

extern "C" int func_001FE160(TskEnemyAct *arg0)
{
    float rot[4];

    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0: {
            arg0->m_mtnNo = 0x27;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 3), 0);
            int prob = 80;
            int f = arg0->m_obj->m_unk3EC[0];
            if (!(f & 0x800)) {
                prob = (f & 0x400) ? 40 : 10;
            }
            if (func_0010423C(0, 99) < prob) {
                arg0->m_step = func_001FDDB8(arg0) - 1;
            } else {
                arg0->m_flags |= 8;
            }
            break;
        }
        case 10:
            arg0->m_mtnNo = 0x27;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 3), 0);
            if (func_0010423C(0, 99) < 10) {
                arg0->m_step = func_001FDF8C(arg0) - 1;
            } else {
                arg0->m_flags |= 8;
            }
            break;
        case 5000:
            arg0->m_mtnNo = 0x49;
            arg0->m_flags |= 8;
            break;
        case 5001:
            arg0->m_mtnNo = 6;
            arg0->m_flags |= 8;
            break;
        case 5002:
            arg0->m_mtnNo = 0x4A;
            arg0->m_flags |= 8;
            break;
        case 5003:
            arg0->m_mtnNo = 0x4B;
            arg0->m_flags |= 8;
            break;
        case 20:
            arg0->m_mtnNo = 0x29;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 5), 0);
            break;
        case 21:
            if (chkFlag3EC(arg0->m_obj, 0x400000) && func_0010423C(0, 99) < 50) {
                func_0016404C(&D_007B2140, arg0->m_oid);
            }
            func_00163ACC(&D_007B2140, arg0->m_oid, 1);
            arg0->m_obj->m_flg &= ~0x400;
            arg0->m_mtnNo = 0x2B;
            break;
        case 22:
            arg0->m_mtnNo = func_0010423C(0, 2) + 0x2B;
            break;
        case 23:
            func_00163ACC(&D_007B2140, arg0->m_oid, 0);
            arg0->m_obj->m_flg |= 0x400;
            arg0->m_mtnNo = 0x2A;
            arg0->m_flags |= 8;
            break;
        case 30:
            arg0->m_mtnNo = 0x2F;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 5), 0);
            break;
        case 31:
            if (chkFlag3EC(arg0->m_obj, 0x400000) && func_0010423C(0, 99) < 50) {
                func_0016404C(&D_007B2140, arg0->m_oid);
            }
            func_00163ACC(&D_007B2140, arg0->m_oid, 1);
            arg0->m_obj->m_flg &= ~0x400;
            arg0->m_mtnNo = 0x31;
            break;
        case 32:
            arg0->m_mtnNo = func_0010423C(0, 2) + 0x31;
            break;
        case 33:
            func_00163ACC(&D_007B2140, arg0->m_oid, 0);
            arg0->m_obj->m_flg |= 0x400;
            arg0->m_mtnNo = 0x30;
            arg0->m_flags |= 8;
            break;
        case 60:
            if (chkFlag3EC(arg0->m_obj, 0x400000) && func_0010423C(0, 99) < 50) {
                func_0016404C(&D_007B2140, arg0->m_oid);
            }
            func_00163ACC(&D_007B2140, arg0->m_oid, 1);
            arg0->m_mtnNo = 0x2E;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 4), 0);
            break;
        case 61:
            func_00163ACC(&D_007B2140, arg0->m_oid, 0);
            arg0->m_mtnNo = 0x30;
            arg0->m_flags |= 8;
            break;
        case 70:
            if (chkFlag3EC(arg0->m_obj, 0x400000) && func_0010423C(0, 99) < 50) {
                func_0016404C(&D_007B2140, arg0->m_oid);
            }
            func_00163ACC(&D_007B2140, arg0->m_oid, 1);
            arg0->m_mtnNo = 0x28;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 4), 0);
            break;
        case 71:
            func_00163ACC(&D_007B2140, arg0->m_oid, 0);
            arg0->m_mtnNo = 0x2A;
            arg0->m_flags |= 8;
            break;
        case 80:
            arg0->m_mtnNo = 0x2E;
            arg0->m_flags |= 8;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 4), 0);
            break;
        case 10000:
        case 10010:
            arg0->m_mtnNo = 0x27;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 6), 0);
            break;
        case 10001:
            arg0->m_mtnNo = 0x29;
            arg0->m_flags |= 8;
            break;
        case 10011:
            arg0->m_mtnNo = 0x2F;
            arg0->m_flags |= 8;
            break;
        case 10020:
            arg0->m_mtnNo = 0x29;
            arg0->m_flags |= 8;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 6), 0);
            break;
        case 10030:
            arg0->m_mtnNo = 0x2F;
            arg0->m_flags |= 8;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 6), 0);
            break;
        case 10060:
        case 10080:
            arg0->m_mtnNo = 0x2E;
            arg0->m_flags |= 8;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 6), 0);
            break;
        case 10070:
            arg0->m_mtnNo = 0x28;
            arg0->m_flags |= 8;
            func_001F97C8(func_00163C74(&D_007B2140, arg0->m_oid, 6), 0);
            break;
        }
        arg0->m_step++;
        if (arg0->m_obj->m_mtnTaskID == -1) {
            func_001D8964(arg0->m_obj, rot);
        } else {
            rot[1] = 32769.0f;
        }
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, rot[1]);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

// NON_MATCHING: 0 text diffs (MATCH in .text); blocked by TU merge with TskEnemyMove (0x0020067C) — ee-gcc deduplicates DogModel::getNodeIndexByName ASSERT strings ("dog/dogmodel.h", "m_i3r_root", "p") against func_0020313C
#ifdef NON_MATCHING
struct TskEnemyDropParam {
    float m_x;
    float m_y;
    float m_z;
    int m_unk0C;
    int m_unk10;
};

extern "C" void func_001FE87C(ACHRstat *arg0, unsigned int arg1, int arg2, unsigned short arg3, int arg4)
{
    float mtx[4][4];
    float offset[4];
    unsigned int itemOid;
    unsigned short uid;
    float pos[4];
    TskEnemyDropParam dropParam;

    func_001DA228(arg0, 0x67, &itemOid);
    if (itemOid != 0) {
        int flags = arg0->m_unk3EC[0];
        int drop = 0;
        if (flags & 8) {
            if (flags & 0x10) {
                drop = 1;
            }
        }
        if (arg4 & 0x100) {
            drop = 1;
        }
        if (func_00163BE4(&D_007B2140, arg1) == 2) {
            uid = func_001CBEDC(&D_007812C0, itemOid);
            if (uid == 0xA2E && (arg3 == 0xBC3 || arg3 == 0xBC1)) {
                drop = 1;
            }
        }
        if (arg3 == 0xBC3 || drop != 0) {
            DogActor *actor = &D_006FE6A0[arg2];
            int bone = actor->getNodeIndexByName("p_hn_r");
            offset[0] = 0.0f;
            offset[1] = 0.0f;
            offset[2] = 0.0f;
            actor->vfunc17(mtx, bone);
            pos[0] = mtx[3][0] + offset[0];
            pos[1] = mtx[3][1] + offset[1];
            pos[2] = mtx[3][2] + offset[2];
            func_001CFBE4(&D_007812C0, itemOid, pos);
            func_001D1410(&D_007812C0, itemOid, 0x04000000);
            D_006E9840.attachActor(func_001CBE38(&D_007812C0, itemOid), -1, 0);
            static const TskEnemyDropParam initParam = { 2.0f, -15.0f, 2.0f, 0, 0 };
            dropParam = initParam;
            func_001E71FC(&D_007A3D80, 1, -1, 1, 0, new TskMovePhysic(itemOid, &dropParam), 0, 0, 1);
            uid = 0xA00;
            func_001DA740(arg0, 0x66, &uid);
            itemOid = 0;
            func_001DA740(arg0, 0x67, &itemOid);
        }
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/TskEnemyMove", func_001FE87C);
#endif

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF110);

// NON_MATCHING: blocked by TU merge with TskEnemyMove (0x0020067C) — DogModel::getNodeIndexByName ASSERT strings deduplicate against func_0020313C; also 1-insn size diff (0x720 vs 0x724) around flag/arg2 branch scheduling and pre-switch pointer hoisting
#ifdef NON_MATCHING
struct TskEnemyEfxParam {
    int m_unk00;
    int m_unk04;
    int m_unk08;
    int m_unk0C;
    float *m_pos;
    float *m_dir;
    float m_unk18;
    union {
        int m_unk1C;
        float m_unk1C_f;
    };
    int m_pad[24];
};

static inline void *getSceneEfx(MagScene *s)
{
    return s->m_unk837E0;
}

extern "C" void func_001FEB38(TskEnemyAct *arg0, ACHRstat *arg1, int arg2)
{
    static const unsigned int sPartsUid[3][5] = {
        { 0x0BBF, 0x0BC3, 0x0BC1, 0x0BC2, 0x0BC0 },
        { 0x0BD3, 0x0BD7, 0x0BD5, 0x0BD6, 0x0BD4 },
        { 0x0BCE, 0x0BD2, 0x0BD0, 0x0BD1, 0x0BCF },
    };
    static const float sDownDir[4] = { 0.0f, -1.0f, 0.0f, 0.0f };
    float pos[4];
    float rot[4];
    TskEnemyEfxParam efx;
    int chrID = arg1->m_chrID;
    int bone = -1;
    unsigned short uid = 0;
    int enemyType;

    switch (func_00163BE4(&D_007B2140, arg0->m_oid)) {
    case 0:
        enemyType = 0;
        break;
    case 1:
        enemyType = 1;
        break;
    case 2:
        enemyType = 2;
        break;
    default:
        enemyType = 0;
        break;
    }

    float *efxPos = arg0->m_unk58;
    float *efxDir = arg0->m_unk68;
    int *flags = arg1->m_unk3EC;

    switch (arg2) {
    case 1:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 Neck");
        uid = sPartsUid[enemyType][0];
        break;
    case 2:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 R UpperArm");
        uid = sPartsUid[enemyType][1];
        break;
    case 4:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 L UpperArm");
        uid = sPartsUid[enemyType][2];
        break;
    case 8:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 R Thigh");
        uid = sPartsUid[enemyType][3];
        break;
    case 16:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 L Thigh");
        uid = sPartsUid[enemyType][4];
        break;
    }

    func_001D890C(arg1, pos);
    func_001D8964(arg1, rot);
    func_001FE87C(arg1, arg0->m_oid, chrID, uid, arg0->m_flags);

    arg0->m_unk50 = &D_006FE6A0[chrID];
    switch (arg2) {
    case 1:
    case 2:
    case 4:
        break;
    case 8:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 R Thigh");
        break;
    case 16:
        bone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01 L Thigh");
        break;
    }
    arg0->m_unk54 = bone;

    efx.m_unk00 = 2;
    efx.m_unk04 = 4;
    efx.m_unk08 = 0;
    efx.m_pos = efxPos;
    efx.m_dir = efxDir;
    efx.m_unk18 = 1.0f;
    efx.m_unk1C = 0x2D;
    func_00176CC8(getSceneEfx(&D_006FBD80), &efx);

    if (*flags & 8) {
        if (*flags & 0x10) {
            if (arg2 == 8 || arg2 == 0x10) {
                TskEnemyEfxParam efx2;
                float mtx2[4][4];
                efx2.m_unk00 = 4;
                efx2.m_unk04 = 4;
                efx2.m_unk08 = 0;
                int rootBone = D_006FBD80.getActor(chrID)->getNodeIndexByName("Bip01");
                D_006FBD80.getActor(chrID)->vfunc17(mtx2, rootBone);
                efx2.m_pos = mtx2[3];
                efx2.m_dir = (float *)sDownDir;
                efx2.m_unk18 = func_001044B8(5.0f, 15.0f);
                efx2.m_unk1C_f = func_001044B8(280.0f, 350.0f);
            }
        }
    }

    {
        float offset[4];
        float mtx[4][4];
        TskEnemyDropParam dropParam;
        DogActor *actor = D_006FBD80.getActor(chrID);
        actor->func_0010EBA0(bone, 0.0f);
        offset[0] = 0.0f;
        offset[1] = 0.0f;
        offset[2] = 0.0f;
        actor->vfunc17(mtx, bone);
        pos[0] = mtx[3][0] + offset[0];
        pos[1] = mtx[3][1] + offset[1];
        pos[2] = mtx[3][2] + offset[2];
        unsigned int partOid = func_001F6578(uid, pos, rot);
        static const TskEnemyDropParam initParam = { 1.0f, -10.0f, 1.0f, 0, 0 };
        dropParam = initParam;
        func_001E71FC(&D_007A3D80, 1, -1, 1, 0, new TskMovePhysic(partOid, &dropParam), 0, 0, 1);
    }
}
#else
INCLUDE_ASM("asm/nonmatchings/unk/TskEnemyMove", func_001FEB38);
#endif

extern "C" void func_001FF25C(TskEnemyAct *arg0)
{
    struct {
        float m[4][4];
    } stack;

    arg0->m_unk50->vfunc17(stack.m, arg0->m_unk54);
    arg0->m_unk58[0] = stack.m[3][0];
    arg0->m_unk58[1] = stack.m[3][1];
    arg0->m_unk58[2] = stack.m[3][2];
    arg0->m_unk58[3] = stack.m[3][3];
    arg0->m_unk68[0] = stack.m[2][0];
    arg0->m_unk68[1] = stack.m[2][1];
    arg0->m_unk68[2] = stack.m[2][2];
    arg0->m_unk68[3] = stack.m[2][3];
}

extern "C" int func_001FF2E0(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
        case 20:
        case 10000:
        case 10020:
            arg0->m_mtnNo = 0x20;
            arg0->m_flags |= 8;
            break;
        case 10:
        case 30:
        case 10010:
        case 10030:
            arg0->m_mtnNo = 0x1D;
            arg0->m_flags |= 8;
            break;
        case 60:
        case 10060:
            arg0->m_mtnNo = 0x1F;
            arg0->m_flags |= 8;
            break;
        case 70:
        case 10070:
            arg0->m_mtnNo = 0x1C;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF190);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", jtbl_002FF1B0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", jtbl_002FF1F0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF230);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF240);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF250);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF260);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF270);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF280);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF290);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2A0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2A4);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2A8);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2AC);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2B0);

static inline void getActorRot(const DogActor *a, float *out)
{
    out[0] = a->m_unk50.m_x;
    out[1] = a->m_unk50.m_y;
    out[2] = a->m_unk50.m_z;
}

extern "C" int func_001FF494(TskEnemyAct *arg0)
{
    switch (arg0->m_step) {
    case 0: {
        float rot[3];
        unsigned int a0 = arg0->m_oid;
        int a1 = arg0->m_mtnNo;
        getActorRot(&D_006FE6A0[arg0->m_chrID], rot);
        func_001F5BDC(a0, a1, -1, 0, 0, 1.0f / 60.0f, rot[1]);
        arg0->m_timer = 0;
        arg0->m_step = 1;
        break;
    }
    case 1:
        if (arg0->m_timer >= arg0->m_unk44) {
            arg0->m_step = 2;
        }
        break;
    case 2:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) == 0) {
            if (arg0->m_timer <= arg0->m_unk48) {
                const char *s = "b_fg_l";
                if (s != 0) {
                    if (func_001F5410(arg0->m_oid, arg0->m_targetOid, s, arg0->m_unk40) != 0 ||
                        func_001F5410(arg0->m_oid, arg0->m_targetOid, "b_fg_r", arg0->m_unk40) != 0) {
                        func_001FAC60(0xBU, arg0->m_oid, 0, 0, arg0->m_unk3C, arg0->m_targetOid, 0);
                        arg0->m_step = 4;
                    }
                }
            }
        } else {
            arg0->m_step = 4;
        }
        break;
    case 3:
        if (arg0->m_timer == 0x1E) {
            return 1;
        }
        break;
    case 4:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 0x3E7:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FF664(TskEnemyAct *arg0)
{
    switch (arg0->m_step) {
    case 0: {
        float rot[3];
        unsigned int a0 = arg0->m_oid;
        int a1 = arg0->m_mtnNo;
        getActorRot(&D_006FE6A0[arg0->m_chrID], rot);
        func_001F5BDC(a0, a1, -1, 0, 0, 1.0f / 60.0f, rot[1]);
        arg0->m_timer = 0;
        arg0->m_step = 1;
        break;
    }
    case 1:
        if (arg0->m_timer >= arg0->m_unk44) {
            arg0->m_step = 2;
        }
        break;
    case 2:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) == 0) {
            if (arg0->m_timer <= arg0->m_unk48) {
                if (func_001F5410(arg0->m_oid, arg0->m_targetOid, D_002FF2F0, arg0->m_unk40) != 0 ||
                    func_001F5410(arg0->m_oid, arg0->m_targetOid, D_002FF2F8, arg0->m_unk40) != 0) {
                    func_001FAC60(0xBU, arg0->m_oid, 0, 0, arg0->m_unk3C, arg0->m_targetOid, 0);
                }
            }
        } else {
            arg0->m_step = 4;
        }
        break;
    case 3:
        if (arg0->m_timer == 0x1E) {
            return 1;
        }
        break;
    case 4:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 0x3E7:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FF830(TskEnemyAct *arg0)
{
    switch (arg0->m_step) {
    case 0: {
        float rot[3];
        unsigned int a0 = arg0->m_oid;
        int a1 = arg0->m_mtnNo;
        getActorRot(&D_006FE6A0[arg0->m_chrID], rot);
        func_001F5BDC(a0, a1, -1, 0, 0, 1.0f / 60.0f, rot[1]);
        arg0->m_timer = 0;
        arg0->m_step = 1;
        break;
    }
    case 1:
        if (arg0->m_timer >= arg0->m_unk44) {
            arg0->m_step = 2;
        }
        break;
    case 2:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) == 0) {
            if (arg0->m_timer <= arg0->m_unk48) {
                if (func_001F5410(arg0->m_oid, arg0->m_targetOid, D_002FF2F0, arg0->m_unk40) != 0 ||
                    func_001F5410(arg0->m_oid, arg0->m_targetOid, D_002FF2F8, arg0->m_unk40) != 0) {
                    func_001FAC60(0xBU, arg0->m_oid, 0, 0, arg0->m_unk3C, arg0->m_targetOid, 0);
                }
            }
        } else {
            arg0->m_step = 4;
        }
        break;
    case 3:
        if (arg0->m_timer == 0x1E) {
            return 1;
        }
        break;
    case 4:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 0x3E7:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FF9FC(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
            arg0->m_mtnNo = 8;
            arg0->m_flags |= 8;
            break;
        case 10:
            arg0->m_mtnNo = 7;
            arg0->m_flags |= 8;
            break;
        case 20:
        case 10000:
        case 10020:
            arg0->m_mtnNo = 0xF;
            arg0->m_flags |= 8;
            break;
        case 30:
        case 10010:
        case 10030:
            arg0->m_mtnNo = 0xE;
            arg0->m_flags |= 8;
            break;
        case 40:
        case 10040:
            arg0->m_mtnNo = 0x10;
            arg0->m_flags |= 8;
            break;
        case 50:
        case 10050:
            arg0->m_mtnNo = 0x11;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FFBC0(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
        case 10:
            arg0->m_mtnNo = 0x19;
            arg0->m_flags |= 8;
            break;
        case 20:
            arg0->m_mtnNo = 0x1C;
            arg0->m_flags |= 8;
            break;
        case 30:
            arg0->m_mtnNo = 0x1F;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FFCE0(TskEnemyAct *arg0)
{
    DogActor *actor = &D_006FE6A0[arg0->m_chrID];
    switch (arg0->m_step) {
    case 0:
        func_0016A8A4(arg0->m_oid, 0x13);
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, actor->func_0010A650());
        arg0->m_step++;
        arg0->m_timer = 0;
        break;
    case 1: {
        int cur = arg0->m_timer;
        int start = arg0->m_unk44;
        int end = arg0->m_unk48;
        if ((float)(unsigned int)(cur >= start && cur <= end) != 0.0f) {
            unsigned short uid;
            unsigned short hitType;
            unsigned int wepOid;
            float range;
            int hit = 0;
            func_001D1C80(&D_007812C0, arg0->m_oid, 0x66, &uid);
            func_001D1C80(&D_007812C0, arg0->m_oid, 0x67, &wepOid);
            func_001DC48C(D_007812C0.m_unq, uid, 0x22, &hitType);
            func_001DC48C(D_007812C0.m_unq, uid, 0x30, &range);
            unsigned int pcOid = D_007812C0.getPCPtr() ? D_007812C0.getPCPtr()->getOID() : 0;
            if (D_006E9840.func_00118FEC() != 9 &&
                func_00169F94(wepOid, hitType, pcOid, range) != 0) {
                hit = 1;
                func_001FAC60(0xB, arg0->m_oid, 0, 0, arg0->m_unk3C, pcOid, 0);
            }
            unsigned int dogOid = D_007812C0.getDogPtr() ? D_007812C0.getDogPtr()->getOID() : 0;
            if (D_006E9840.func_00119090() != 0xA &&
                D_006E9840.func_00119090() != 0xD &&
                func_00169F94(wepOid, hitType, dogOid, range) != 0) {
                hit = 1;
                func_001FAC60(0xB, arg0->m_oid, 0, 0, arg0->m_unk3C, dogOid, 0);
            }
            func_0016A8A4(arg0->m_oid, (hit != 0) ? 0x10 : 0xF);
        }
        if (arg0->m_timer == arg0->m_unk48) {
            arg0->m_step = 20;
        }
        break;
    }
    case 20:
        if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
            return 1;
        }
        break;
    case 999:
        return 1;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_001FFFC0(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            func_00163EE4(&D_007B2140, arg0->m_oid, func_0010423C(8, 0x10));
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
        case 10:
            arg0->m_mtnNo = 0x13;
            arg0->m_flags |= 8;
            break;
        case 20:
            arg0->m_mtnNo = 0x12;
            arg0->m_flags |= 8;
            break;
        case 30:
            arg0->m_mtnNo = 0xF;
            arg0->m_flags |= 8;
            break;
        case 10000:
        case 10010:
        case 10020:
        case 10030:
            arg0->m_mtnNo = 0x31;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_0020014C(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
        case 10:
            arg0->m_mtnNo = 0x13;
            arg0->m_flags |= 8;
            break;
        case 20:
        case 10000:
        case 10020:
            arg0->m_mtnNo = 0x12;
            arg0->m_flags |= 8;
            break;
        case 30:
        case 10010:
        case 10030:
            arg0->m_mtnNo = 0x11;
            arg0->m_flags |= 8;
            break;
        case 70:
            arg0->m_mtnNo = 0x15;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_002002CC(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
            arg0->m_mtnNo = 0xE;
            arg0->m_flags |= 8;
            break;
        case 10:
            arg0->m_mtnNo = 0xD;
            arg0->m_flags |= 8;
            break;
        case 20:
            arg0->m_mtnNo = 0x15;
            arg0->m_flags |= 8;
            break;
        case 10000:
        case 10020:
            arg0->m_mtnNo = 0x15;
            arg0->m_flags |= 8;
            break;
        case 30:
        case 10010:
        case 10030:
            arg0->m_mtnNo = 0x16;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_00200444(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_6;
    }
    if (arg0->m_flags & 4) {
block_6:
        switch (arg0->m_step) {
        case 0:
        case 10:
            arg0->m_mtnNo = 0x19;
            arg0->m_flags |= 8;
            break;
        case 20:
            arg0->m_mtnNo = 0x1E;
            arg0->m_flags |= 8;
            break;
        case 30:
            arg0->m_mtnNo = 0x1F;
            arg0->m_flags |= 8;
            break;
        case 10000:
        case 10020:
            arg0->m_mtnNo = 0x1A;
            arg0->m_flags |= 8;
            break;
        case 10010:
        case 10030:
            arg0->m_mtnNo = 0x1B;
            arg0->m_flags |= 8;
            break;
        }
        arg0->m_step++;
        func_001F5BDC(arg0->m_oid, arg0->m_mtnNo, -1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags &= ~4;
    }
    arg0->m_timer++;
    return 0;
}

extern "C" int func_002005B8(TskEnemyAct *arg0)
{
    if (func_001D19A8(&D_007812C0, arg0->m_oid) != 0) {
        if (func_001FBB04(arg0) != 0) {
            return 1;
        }
        goto block_4;
    }
    if (arg0->m_flags & 4) {
block_4:
        arg0->m_mtnNo = 0x19;
        arg0->m_flags = arg0->m_flags | 8;
        func_001F5BDC(arg0->m_oid, 0x19, 1, 0, 0, 1.0f / 60.0f, 32769.0f);
        arg0->m_flags = arg0->m_flags & ~4;
    }
    arg0->m_timer = arg0->m_timer + 1;
    return 0;
}

extern "C" void TskEnemyMove__vfunc_03(void) {
}

extern "C" void TskEnemyMove__vfunc_05(TskEnemyMove *arg0)
{
    int h = arg0->m_sndHandle;
    if (h >= 0) {
        func_00180EA8(&D_007B2580, h);
    }
}

TskEnemyMove::TskEnemyMove()
{
    m_active = 0;
    m_actor = 0;
    m_paused = 0;
}

TskEnemyMove::~TskEnemyMove()
{
}

extern "C" void func_00200700(TskEnemyMove *arg0, TskEnemyMoveParam *arg1)
{
    float var_f2;
    int *temp_v0_2;
    unsigned int temp_a1;
    int temp_a1_2;
    int temp_v0;

    arg0->m_active = 1;
    arg0->m_paused = 0;
    temp_a1 = arg1->m_oid;
    arg0->m_oid = temp_a1;
    temp_v0 = func_001D2B8C(&D_007812C0, temp_a1)->m_chrID;
    arg0->m_work.m_moveState = 0;
    arg0->m_chrID = temp_v0;
    arg0->m_actor = &D_006FE6A0[temp_v0];
    temp_v0_2 = arg1->m_donePtr;
    arg0->m_work.m_donePtr = temp_v0_2;
    *temp_v0_2 = 0;
    arg0->m_work.m_unk34 = 1;
    arg0->m_work.m_targetOid = arg1->m_targetOid;
    arg0->m_work.m_unk3C = arg1->m_unk2C;
    arg0->m_work.m_unk40 = arg1->m_unk30;
    arg0->m_work.m_unk44 = arg1->m_unk34;
    arg0->m_work.m_unk48 = arg1->m_unk38;
    arg0->m_unk10 = arg1->m_unk08;
    arg0->m_work.m_mtnSpeed = arg1->m_speedScale * 0.016666694078594446f;
    arg0->m_work.m_unk54 = arg1->m_walkSpeed * arg1->m_speedScale;
    arg0->m_work.m_unk58 = arg1->m_unk14 * arg1->m_speedScale;
    arg0->m_unkA90 = arg1->m_unk18;
    arg0->m_unkA94 = arg1->m_unk1C;
    arg0->m_work.m_walkSpeed = arg1->m_walkSpeed;
    arg0->m_work.m_unk60 = 0x40;
    arg0->m_work.m_curMtn = 0;
    arg0->m_work.m_unk64 = arg1->m_moveMode + 3;
    arg0->m_work.m_unk68 = 0;
    arg0->m_work.m_unk6C = 0;
    arg0->m_work.m_unk70 = arg1->m_unk24;
    arg0->m_work.m_pathCount = 0;
    arg0->m_stopAngle = arg1->m_stopAngle;
    arg0->m_selfRadius = func_001D4AEC(&D_007812C0, arg0->m_oid, 0);
    temp_a1_2 = arg0->m_work.m_targetOid;
    if (temp_a1_2 != 0) {
        var_f2 = func_001D4A3C(&D_007812C0, temp_a1_2, 0);
    } else {
        var_f2 = 0.0f;
    }
    arg0->m_stopDist = var_f2;
    arg0->m_stopDist = var_f2 + (arg0->m_selfRadius + arg1->m_stopMargin);
    arg0->m_sectaId = func_00163DB8(&D_007B2140, arg0->m_oid);
    arg0->m_unkA98 = arg1->m_unk44;
    arg0->m_unkAA0 = arg1->m_unk48;
    arg0->m_unkAA8 = arg1->m_unk4C;
    arg0->m_unkAB0 = arg1->m_unk50;
    arg0->m_unkAB4 = arg1->m_unk58;
    arg0->m_sndTimer = func_0010423C(0xF, 0x1E);
    arg0->m_sndHandle = -1;
    arg0->m_sndType = arg1->m_sndType;
}

extern "C" int TskEnemyMove__vfunc_04(TskEnemyMove *arg0)
{
    struct { float v[4]; } stack;
    DogActor *temp_v1;

    if (arg0->m_paused != 0) {
        return 0;
    }
    if (arg0->m_active == 0) {
        return 0;
    }
    temp_v1 = arg0->m_actor;
    D_006E97D8[0] = temp_v1->m_unk40.m_x;
    D_006E97D8[1] = temp_v1->m_unk40.m_y;
    D_006E97D8[2] = temp_v1->m_unk40.m_z;
    func_0016A594(arg0->m_oid, stack.v);
    if (func_00200988(arg0, stack.v) != 0) {
        func_00200D18(arg0, stack.v);
    }
    func_00202FE4(arg0, stack.v);
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2F0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF2F8);

extern "C" int func_00200988(TskEnemyMove *arg0, float *arg1)
{
    SctPathReq req;
    SctCell *startCells[4];
    SctCell *endCells[4];
    SctMap *sctMap;

    switch (func_00200BC4(arg0)) {
    case 0:
        return 1;
    case 1:
    case 2: {
        float *cur = D_006E97D8;
        req.m_index = 1;
        func_0017C340(D_006FBD80.getSctMap(), cur, startCells, 0, 40.0f, 30.0f);
        req.m_startCells = startCells;
        if (arg0->m_work.m_targetOid != 0) {
            if (func_001D046C(&D_007812C0, arg0->m_work.m_targetOid) == 0) {
                *arg0->m_work.m_donePtr = 2;
                arg0->m_work.m_targetPos[0] = arg0->m_work.m_targetPos[1] = arg0->m_work.m_targetPos[2] = 0.0f;
                return 0;
            }
            func_0020313C(arg0, arg0->m_work.m_targetOid, arg0->m_work.m_targetPos);
        } else {
            arg0->m_work.m_targetPos[0] = arg0->m_work.m_unk3C;
            arg0->m_work.m_targetPos[1] = arg0->m_work.m_unk40;
            arg0->m_work.m_targetPos[2] = arg0->m_work.m_unk44;
        }
        sctMap = D_006FBD80.getSctMap();
        func_0017C340(sctMap, arg0->m_work.m_targetPos, endCells, 0, 40.0f, 80.0f);
        req.m_endCells = endCells;
        req.m_outPath = &arg0->m_work.m_cellPath;
        if (func_0017D298(&sctMap->m_layers[req.m_index], &req) != 0 && arg0->m_work.m_cellPath.m_count > 0) {
            func_002019D0(arg0);
            arg0->m_work.m_moveState = func_00201D58(arg0, arg1);
            return 1;
        } else {
            arg0->m_work.m_unk68 = 0;
            arg0->m_actor->func_0010B1B0((arg0->m_work.m_unk70 == 0) ? 2 : 0xA, 0, arg0->m_work.m_mtnSpeed, -1, -1);
            arg0->m_work.m_curMtn = 0;
            arg0->m_work.m_moveState = 1;
            return 0;
        }
        break;
    }
    case 4:
        arg0->m_work.m_unk68 = 0;
        arg0->m_actor->func_0010B1B0((arg0->m_work.m_unk70 == 0) ? 2 : 0xA, 0, arg0->m_work.m_mtnSpeed, -1, -1);
        arg0->m_work.m_curMtn = 0;
        arg0->m_work.m_moveState = 1;
        break;
    case 3:
        arg0->m_actor->func_0010B1B0(arg0->m_unkAB0, 0, arg0->m_work.m_mtnSpeed, -1, -1);
        arg0->m_work.m_curMtn = 0;
        arg0->m_work.m_moveState = 1;
        break;
    }
    return 1;
}

extern "C" int func_00200BC4(TskEnemyMove *arg0)
{
    int r = 0;

    if (arg0->m_work.m_moveState != 0) {
        return 0;
    }
    if (arg0->m_work.m_unk34 != 0) {
        arg0->m_work.m_unk34 = 0;
        r = 1;
    } else {
        if (arg0->m_unkA98 != 0 && arg0->m_work.m_pathCount == 0) {
            if (--arg0->m_unkA9C < 0) {
                arg0->m_unkA9C = arg0->set_random(arg0->m_unkA98);
                r = 4;
            }
        }
        if (arg0->m_unkAB0 != 0) {
            if (--arg0->m_unkAAC < 0) {
                arg0->m_unkAAC = arg0->set_random(arg0->m_unkAA8);
                r = 3;
            }
        }
        if (arg0->m_unkAA0 != 0) {
            if (--arg0->m_unkAA4 < 0) {
                arg0->m_unkAA4 = arg0->set_random(arg0->m_unkAA0);
                r = 2;
            }
        }
    }
    return r;
}

static inline float wrap_angle(float a)
{
    if (a < -3.14159265358979323846) {
        a += 2.0 * 3.14159265358979323846;
    }
    if (a > 3.14159265358979323846) {
        a -= 2.0 * 3.14159265358979323846;
    }
    return a;
}

#define ABS_F(x) ((x) < 0.0f ? -(x) : (x))

extern "C" void func_00200D18(TskEnemyMove *arg0, float *arg1)
{
    float destRot;
    float startRot;

    switch (arg0->m_work.m_moveState) {
    case 0:
        if (func_00201164(arg0, arg1) != 0) {
            func_00201524(arg0, arg1);
        }
        break;
    case 1:
        if (D_006FE6A0[arg0->m_chrID].func_0010A834() == 0) {
            if (func_00202234(arg0, arg1) == 0) {
                arg0->m_work.m_moveState = func_00201D58(arg0, arg1);
            }
        } else {
            func_00202638(arg0);
        }
        break;
    case 2: {
        arg0->get_dest_and_start_rot(D_006E97D8, destRot, startRot);
        float angle = wrap_angle(destRot - startRot);
        if (angle > 0.0f) {
            if (arg0->m_turnDir != 0) {
                arg0->m_work.m_moveState = 0;
                arg0->m_unkAA4 = 0;
                break;
            }
        } else {
            if (arg0->m_turnDir == 0) {
                arg0->m_work.m_moveState = 0;
                arg0->m_unkAA4 = 0;
                break;
            }
        }
        if (D_006FE6A0[arg0->m_chrID].func_0010A834() == 0) {
            func_00202874(arg0, angle);
        }
        float mag = angle;
        if (mag < 0.0f) {
            mag = -mag;
        }
        if (arg0->m_work.m_pathIdx < arg0->m_work.m_pathNum - 1) {
            if (mag < 3.14159265358979323846 / 6.0) {
                arg0->get_dest_and_start_rot(arg1, destRot, startRot);
                float diff = destRot - startRot;
                if (diff < -3.14159265358979323846) {
                    diff += 2.0 * 3.14159265358979323846;
                }
                if (diff > 3.14159265358979323846) {
                    diff -= 2.0 * 3.14159265358979323846;
                }
                if (diff < 0.0f) {
                    diff = -diff;
                }
                if (func_00202138(arg0, arg1) == 0) {
                    arg0->m_work.m_moveState = func_00201D58(arg0, arg1);
                }
            }
        } else {
            if (mag < arg0->m_stopAngle) {
                if (func_00169A98(arg1, arg0->m_work.m_targetPos, arg0->m_stopDist) != 0) {
                    *arg0->m_work.m_donePtr = 1;
                } else {
                    *arg0->m_work.m_donePtr = 0;
                    arg0->get_dest_and_start_rot(arg1, destRot, startRot);
                    float diff = destRot - startRot;
                    if (diff < -3.14159265358979323846) {
                        diff += 2.0 * 3.14159265358979323846;
                    }
                    if (diff > 3.14159265358979323846) {
                        diff -= 2.0 * 3.14159265358979323846;
                    }
                    if (diff < 0.0f) {
                        diff = -diff;
                    }
                    if (func_00202138(arg0, arg1) == 0) {
                        arg0->m_work.m_moveState = func_00201D58(arg0, arg1);
                    }
                }
            }
        }
        break;
    }
    case 3:
        if (arg0->m_actor->func_0010DB38() == 0) {
            if (arg0->m_work.m_unk68 != 0) {
                arg0->m_work.m_moveState = 4;
            } else {
                arg0->m_work.m_moveState = 0;
            }
        }
        break;
    case 4:
        if (D_006FE6A0[arg0->m_chrID].func_0010A834() == 0) {
            int mot = (arg0->m_work.m_pathCount != 0) ? 7 : arg0->m_work.m_unk64;
            arg0->m_actor->func_0010B1B0(mot, 0x41, arg0->m_work.m_mtnSpeed, -1, -1);
            arg0->m_work.m_curMtn = mot;
            arg0->m_work.m_unk68 = 0;
            arg0->m_work.m_moveState = 3;
            arg0->m_work.m_unk60 = 0x41;
            return;
        }
        func_00202638(arg0);
        break;
    case 5:
        break;
    }
}

extern "C" int func_00201164(TskEnemyMove *arg0, float *arg1)
{
    float destRot;
    float startRot;

    if (arg0->m_work.m_pathIdx < arg0->m_work.m_pathNum - 1) {
        if (func_00169A98(arg1, arg0->m_work.m_pathPts[arg0->m_work.m_pathIdx], 2.0f * arg0->m_selfRadius) != 0) {
            arg0->m_work.m_pathIdx++;
        }
        if (arg0->m_work.m_pathIdx < arg0->m_work.m_pathNum - 1) {
            goto ret1;
        }
    }
    if (func_00169A98(arg1, arg0->m_work.m_targetPos, arg0->m_stopDist) != 0) {
        arg0->get_dest_and_start_rot(arg1, destRot, startRot);
        float absangle = ABS_F(wrap_angle(destRot - startRot));
        if (absangle > arg0->m_stopAngle) {
            func_00202874(arg0, wrap_angle(destRot - startRot));
            return 0;
        }
    }
    if (arg0->m_work.m_targetOid != 0) {
        func_0020313C(arg0, arg0->m_work.m_targetOid, arg0->m_work.m_targetPos);
        arg0->m_work.m_pathPts[arg0->m_work.m_pathIdx][0] = arg0->m_work.m_targetPos[0];
        arg0->m_work.m_pathPts[arg0->m_work.m_pathIdx][1] = arg0->m_work.m_targetPos[1];
        arg0->m_work.m_pathPts[arg0->m_work.m_pathIdx][2] = arg0->m_work.m_targetPos[2];
    }
ret1:
    return 1;
}

extern "C" void func_00201524(TskEnemyMove *arg0, float *arg1)
{
    float destRot;
    float startRot;
    float pos[4];

    arg0->get_dest_and_start_rot(arg1, destRot, startRot);
    float angle = wrap_angle(destRot - startRot);
    float mag = (angle < 0.0f) ? -angle : angle;
    if (arg0->m_unk10 != 0 || func_00201FA4(arg0, arg1, angle, mag) == 0) {
        float turn;
        if (mag > 3.14159265358979323846 / 4.0) {
            arg0->m_work.m_pathCount = 0;
            turn = 0.0f;
        } else {
            float dx = arg0->m_work.m_pathPts[arg0->m_work.m_pathIdx][0] - D_006E97D8[0];
            float dz = arg0->m_work.m_pathPts[arg0->m_work.m_pathIdx][2] - D_006E97D8[2];
            float dist = sqrtf(dx * dx + dz * dz);
            turn = mag / (dist / arg0->m_work.m_walkSpeed);
            if (turn > arg0->m_stopAngle) {
                turn = arg0->m_stopAngle;
            }
            if (angle > 0.0f) {
                turn = -turn;
            }
        }
        switch (func_00202380(arg0, turn)) {
        case 0:
            break;
        case 1:
            func_00202874(arg0, angle);
            break;
        case 2:
            func_00202900(arg0, arg1, startRot);
            break;
        }
        if (arg0->m_work.m_pathIdx == arg0->m_work.m_pathNum - 1) {
            func_0016A594(arg0->m_oid, pos);
            if (func_00169A98(arg1, arg0->m_work.m_targetPos, arg0->m_stopDist) != 0) {
                arg0->get_dest_and_start_rot(pos, destRot, startRot);
                float absangle = ABS_F(wrap_angle(destRot - startRot));
                if (absangle < arg0->m_stopAngle) {
                    *arg0->m_work.m_donePtr = 1;
                    return;
                }
            }
            *arg0->m_work.m_donePtr = 0;
        }
    }
}

extern "C" void func_002019D0(TskEnemyMove *arg0)
{
    float prev[4];
    float next[4];
    SctCell *hits[4];
    int count;
    float angle;

    arg0->m_work.m_pathIdx = 0;
    if (arg0->m_work.m_cellPath.m_count == 1) {
        arg0->m_work.m_pathNum = 1;
        arg0->m_work.m_pathPts[0][0] = arg0->m_work.m_targetPos[0];
        arg0->m_work.m_pathPts[0][1] = arg0->m_work.m_targetPos[1];
        arg0->m_work.m_pathPts[0][2] = arg0->m_work.m_targetPos[2];
        return;
    }
    next[1] = 0.0f;
    prev[0] = D_006E97D8[0];
    prev[1] = D_006E97D8[1];
    prev[2] = D_006E97D8[2];
    for (int i = 0; i < arg0->m_work.m_cellPath.m_count - 1; i++) {
        if (i + 1 == arg0->m_work.m_cellPath.m_count - 1) {
            next[0] = arg0->m_work.m_targetPos[0];
            next[1] = arg0->m_work.m_targetPos[1];
            next[2] = arg0->m_work.m_targetPos[2];
        } else {
            SctCell *cell = arg0->m_work.m_cellPath.m_cells[i + 1];
            next[0] = cell->m_center[0];
            next[1] = cell->m_center[1];
            next[2] = cell->m_center[2];
        }
        float yaw = func_0026CB00(next[0] - prev[0], next[2] - prev[2]);
        if (i == 0) {
            count = 0;
        } else {
            func_0017C340(D_006FBD80.getSctMap(), arg0->m_work.m_targetPos, hits, 0, 40.0f, 0.0f);
            if (hits[1] != 0) {
                if (ABS_F(wrap_angle(yaw - angle)) < 3.14159265358979323846 / 4.0) {
                    count--;
                }
            }
        }
        arg0->m_work.m_pathPts[count][0] = next[0];
        arg0->m_work.m_pathPts[count][1] = next[1];
        arg0->m_work.m_pathPts[count][2] = next[2];
        count++;
        angle = yaw;
        prev[0] = next[0];
        prev[1] = next[1];
        prev[2] = next[2];
    }
    arg0->m_work.m_pathNum = count;
}

extern "C" unsigned int func_00201D58(TskEnemyMove *arg0, float *arg1)
{
    float startRot;
    float destRot;
    int near = 0;

    arg0->get_dest_and_start_rot(D_006E97D8, destRot, startRot);
    float diff = destRot - startRot;
    if (diff < -3.14159265358979323846) {
        diff += 2.0 * 3.14159265358979323846;
    }
    if (diff > 3.14159265358979323846) {
        diff -= 2.0 * 3.14159265358979323846;
    }
    float absDiff = (diff < 0.0f) ? -diff : diff;
    if (absDiff > 3.14159265358979323846 / 4.0) {
        func_00202874(arg0, diff);
        return 2;
    }
    if (arg0->m_work.m_pathIdx == arg0->m_work.m_pathNum - 1) {
        float dx = arg0->m_work.m_targetPos[0] - arg1[0];
        float dz = arg0->m_work.m_targetPos[2] - arg1[2];
        float r = arg0->m_unkAB4;
        if (dx * dx + dz * dz < r * r) {
            arg0->m_work.m_walkSpeed = arg0->m_work.m_unk58;
            near = 1;
        } else {
            arg0->m_work.m_walkSpeed = arg0->m_work.m_unk54;
        }
    }
    arg0->m_work.m_pathCount = near;
    int flag;
    int mot;
    unsigned int ret;
    if (arg0->m_unk10 == 0) {
        flag = 0x41;
        if (arg0->m_work.m_unk70 != 0) {
            mot = 0xB;
        } else {
            mot = (near != 0) ? 7 : arg0->m_work.m_unk64;
        }
        ret = 0;
    } else {
        if (arg0->m_work.m_unk68 != 0) {
            flag = 0x40;
            mot = (near != 0) ? 0xB : 0xA;
            arg0->m_work.m_unk6C = 1;
            arg0->m_work.m_unk60 = 0x40;
            ret = 3;
        } else {
            flag = 0x41;
            mot = (near != 0) ? 7 : arg0->m_work.m_unk64;
            ret = 0;
        }
    }
    if (arg0->m_work.m_curMtn != mot) {
        arg0->m_actor->func_0010B1B0(mot, flag, arg0->m_work.m_mtnSpeed, -1, -1);
        arg0->m_work.m_curMtn = mot;
    } else {
        ret = 0;
    }
    return ret;
}

extern "C" int func_00201FA4(TskEnemyMove *arg0, float *arg1, float, float)
{
  float v1[4];
  float v2[4];
  float yaw;
  float dist = 70.0f;
  yaw = arg0->m_actor->func_0010A650();
  v1[1] = (v2[1] = arg1[1]);
  v1[0] = arg1[0] + (sinf(yaw) * dist);
  v1[2] = arg1[2] + (cosf(yaw) * dist);
  v2[0] = D_006E97D8[0] + (sinf(yaw) * dist);
  v2[2] = D_006E97D8[2] + (cosf(yaw) * dist);
  if (func_00202E20(arg0, v1, v2, arg0->m_work.m_targetOid) != 0)
  {
    func_00202900(arg0, arg1, yaw);
    return 1;
  }
  dist = 30.0f;
  v1[0] = arg1[0] + (sinf(yaw) * dist);
  v1[2] = arg1[2] + (cosf(yaw) * dist);
  v2[0] = D_006E97D8[0] + (sinf(yaw) * dist);
  v2[2] = D_006E97D8[2] + (cosf(yaw) * dist);
  if (func_00202E20(arg0, v1, v2, arg0->m_work.m_targetOid) != 0)
  {
    func_00202900(arg0, arg1, yaw);
 do { } while (0);
    return 1;
  }
  return 0;
}

extern "C" int func_00202138(TskEnemyMove *arg0, float *arg1)
{
    float v1[4];
    float v2[4];
    float yaw;
    int var_v0;

    v1[1] = v2[1] = arg1[1];
    yaw = arg0->m_actor->func_0010A650();
    v1[0] = arg1[0] + sinf(yaw) * arg0->m_work.m_walkSpeed;
    v1[2] = arg1[2] + cosf(yaw) * arg0->m_work.m_walkSpeed;
    v2[0] = D_006E97D8[0] + sinf(yaw) * arg0->m_work.m_walkSpeed;
    v2[2] = D_006E97D8[2] + cosf(yaw) * arg0->m_work.m_walkSpeed;
    var_v0 = func_00202E20(arg0, v1, v2, arg0->m_work.m_targetOid);
    if (var_v0 != 0) {
        func_00202900(arg0, arg1, yaw);
        var_v0 = 1;
    }
    return var_v0;
}

extern "C" int func_00202234(TskEnemyMove *arg0, float *arg1)
{
    float pos[4];
    int info[8];
    float yaw;
    int mot;

    if (func_001D5A0C(&D_007812C0, arg1, arg0->m_oid, 0, 0, info) != 0) {
        func_0016A594(info[4], pos);
        yaw = func_0026CB00(pos[0] - arg1[0], pos[2] - arg1[2]) - arg0->m_actor->func_0010A650();
        if (yaw < -3.14159265358979323846) {
            yaw += 2.0 * 3.14159265358979323846;
        }
        if (yaw > 3.14159265358979323846) {
            yaw -= 2.0 * 3.14159265358979323846;
        }
        mot = (yaw > 0.0f) ? 0x10 : 0x11;
        arg0->m_actor->func_0010B1B0(mot, 0, arg0->m_work.m_mtnSpeed, -1, -1);
        arg0->m_work.m_curMtn = mot;
        arg0->m_work.m_moveState = 1;
        return 1;
    }
    return 0;
}

extern "C" int func_00202380(TskEnemyMove *arg0, float angle)
{
    DogVector delta;
    DogVector rot;
    DogVector pos;
    float value;
    SctCell *ground[4];
    float y;
    DogVector *p = &pos;
    DogActor *actor0 = arg0->m_actor;
    y = 0.0f;
    value = y;
    float yaw = actor0->func_0010A650();
    if (arg0->m_actor->func_0010DB18() < 0) {
        float t = arg0->m_actor->func_0010DA4C();
        if (t >= y) {
            DogActor *actor = arg0->m_actor;
            actor->func_00109348(2.0f * t, 2.0f * (t + actor->m_motion_now.m_main.m_speed / 0.016666694f), delta, &value, &rot);
            y = rot.m_y;
        }
        delta.m_w = 1.0f;
        vecTurnY(&delta.m_x, arg0->m_actor->m_base_rot.m_y);
        DogActor *actor = arg0->m_actor;
        SctMap *world = D_006FBD80.getSctMap();
        p->m_x = actor->m_unk40.m_x + delta.m_x;
        pos.m_y = actor->m_unk40.m_y + delta.m_y;
        pos.m_z = actor->m_unk40.m_z + delta.m_z;
        func_0017C340(world, D_006E97D8, ground, 0, 40.0f, 0.0f);
        if (ground[arg0->m_sectaId] != 0) {
            func_0017C340(world, &p->m_x, arg0->m_hitTbl, 0, 40.0f, 0.0f);
            if (arg0->m_hitTbl[arg0->m_sectaId] == 0) {
                return 1;
            }
        }
        if (func_001D5A0C(&D_007812C0, &p->m_x, arg0->m_oid, 0, 0, 0) != 0) {
            return 2;
        }
        float diff = yaw - angle;
        if (diff < -3.14159265358979323846) {
            diff += 2.0 * 3.14159265358979323846;
        }
        if (diff > 3.14159265358979323846) {
            diff -= 2.0 * 3.14159265358979323846;
        }
        arg0->m_actor->func_0010A090(delta, y, diff);
    }
    return 0;
}

extern "C" int func_00202638(TskEnemyMove *arg0)
{
    DogVector delta;
    DogVector rot;
    DogVector pos;
    float value;
    int hit[8];
    SctCell *ground[4];
    float y;
    DogVector *p = &pos;
    DogActor *actor0 = arg0->m_actor;
    y = 0.0f;
    value = y;
    float yaw = actor0->func_0010A650();
    if (arg0->m_actor->func_0010DB18() < 0) {
        float t = arg0->m_actor->func_0010DA4C();
        if (t >= y) {
            DogActor *actor = arg0->m_actor;
            actor->func_00109348(2.0f * t, 2.0f * (t + actor->m_motion_now.m_main.m_speed / 0.016666694f), delta, &value, &rot);
            y = rot.m_y;
        }
        delta.m_w = 1.0f;
        vecTurnY(&delta.m_x, arg0->m_actor->m_base_rot.m_y);
        DogActor *actor = arg0->m_actor;
        SctMap *world = D_006FBD80.getSctMap();
        p->m_x = actor->m_unk40.m_x + delta.m_x;
        pos.m_y = actor->m_unk40.m_y + delta.m_y;
        pos.m_z = actor->m_unk40.m_z + delta.m_z;
        func_0017C340(world, D_006E97D8, ground, 0, 40.0f, 0.0f);
        if (ground[arg0->m_sectaId] != 0) {
            func_0017C340(world, &p->m_x, arg0->m_hitTbl, 0, 40.0f, 0.0f);
            if (arg0->m_hitTbl[arg0->m_sectaId] == 0) {
                return 1;
            }
        }
        if (func_001D5A0C(&D_007812C0, &p->m_x, arg0->m_oid, 0, 0, hit) != 0 &&
            (((unsigned int)hit[4] >> 23) & 31) != 2) {
            return 2;
        }
        arg0->m_actor->func_0010A090(delta, y, yaw);
    }
    return 0;
}

extern "C" void func_00202874(TskEnemyMove *arg0, float fparg0)
{
    int temp_s1;
    int f70 = arg0->m_work.m_unk70;
    int f5C = arg0->m_work.m_curMtn;

    if (fparg0 > 0.0f) {
        temp_s1 = (f70 != 0) ? 0xF : 9;
        arg0->m_turnDir = 0;
    } else {
        temp_s1 = (f70 != 0) ? 0xE : 8;
        arg0->m_turnDir = 1;
    }
    if (f5C != temp_s1) {
        arg0->m_actor->func_0010B1B0(temp_s1, 1, arg0->m_work.m_mtnSpeed, -1, -1);
        arg0->m_work.m_curMtn = temp_s1;
    }
    arg0->m_work.m_moveState = 2;
}

extern "C" void func_00202900(TskEnemyMove *arg0, float *arg1, float facing)
{
    float start[4];
    float end[4];
    int motion;
    float angle;

    start[1] = end[1] = arg1[1];
    if (func_0010423C(0, 99) < 50) {
        angle = wrap_angle(facing - arg0->m_unkA94);
        start[0] = arg1[0] + sinf(angle) * arg0->m_unkA90;
        start[2] = arg1[2] + cosf(angle) * arg0->m_unkA90;
        end[0] = D_006E97D8[0] + sinf(angle) * arg0->m_unkA90;
        end[2] = D_006E97D8[2] + cosf(angle) * arg0->m_unkA90;
        if (func_00202E20(arg0, start, end, arg0->m_work.m_targetOid) == 0) {
            goto left;
        }
        angle = wrap_angle(facing + arg0->m_unkA94);
        start[0] = arg1[0] + sinf(angle) * arg0->m_unkA90;
        start[2] = arg1[2] + cosf(angle) * arg0->m_unkA90;
        end[0] = D_006E97D8[0] + sinf(angle) * arg0->m_unkA90;
        end[2] = D_006E97D8[2] + cosf(angle) * arg0->m_unkA90;
        if (func_00202E20(arg0, start, end, arg0->m_work.m_targetOid) == 0) {
            goto right;
        }
        arg0->m_work.m_moveState = 0;
        arg0->m_unkAA4 = 0;
        return;
    } else {
        angle = wrap_angle(facing + arg0->m_unkA94);
        start[0] = arg1[0] + sinf(angle) * arg0->m_unkA90;
        start[2] = arg1[2] + cosf(angle) * arg0->m_unkA90;
        end[0] = D_006E97D8[0] + sinf(angle) * arg0->m_unkA90;
        end[2] = D_006E97D8[2] + cosf(angle) * arg0->m_unkA90;
        if (func_00202E20(arg0, start, end, arg0->m_work.m_targetOid) == 0) {
            goto right;
        }
        angle = wrap_angle(facing - arg0->m_unkA94);
        start[0] = arg1[0] + sinf(angle) * arg0->m_unkA90;
        start[2] = arg1[2] + cosf(angle) * arg0->m_unkA90;
        end[0] = D_006E97D8[0] + sinf(angle) * arg0->m_unkA90;
        end[2] = D_006E97D8[2] + cosf(angle) * arg0->m_unkA90;
        if (func_00202E20(arg0, start, end, arg0->m_work.m_targetOid) == 0) {
            goto left;
        }
        arg0->m_work.m_moveState = 0;
        arg0->m_unkAA4 = 0;
        return;
    }
left:
    motion = 0x10;
    goto play;
right:
    motion = 0x11;
play:
    arg0->m_actor->func_0010B1B0(motion, 0, arg0->m_work.m_mtnSpeed, -1, -1);
    arg0->m_work.m_curMtn = motion;
    arg0->m_work.m_moveState = 1;
}

extern "C" int func_00202E20(TskEnemyMove *arg0, float *arg1, float *arg2, int arg3)
{
    func_0017C340(D_006FBD80.getSctMap(), arg2, arg0->m_hitTbl, 0, 40.0f, 0.0f);
    if (arg0->m_hitTbl[arg0->m_sectaId] == 0) {
        return 1;
    }
    return func_001D5A0C(&D_007812C0, arg1, arg0->m_oid, arg3, 0, 0) != 0;
}

extern "C" void TskEnemyMove__vfunc_02(TskEnemyMove *arg0, int arg1)
{
    DogActor *temp_v0;

    if (arg0->m_active != 0) {
        temp_v0 = arg0->m_actor;
        if (arg1 != 0) {
            if (temp_v0 != 0) {
                temp_v0->m_motion_now.m_main.m_speed = 9.999999583953922e-08f;
            }
        } else if (temp_v0 != 0) {
            temp_v0->m_motion_now.m_main.m_speed = arg0->m_work.m_mtnSpeed;
        }
    }
}

extern "C" void func_00202F10(TskEnemyMove *arg0)
{
    arg0->m_active = 0;
    func_00180EA8(&D_007B2580, arg0->m_sndHandle);
    arg0->m_sndHandle = -1;
    func_001640AC(&D_007B2140, arg0->m_oid, 0);
}

extern "C" void func_00202F60(TskEnemyMove *arg0)
{
    DogActor *temp_a0;

    arg0->m_paused = 1;
    func_00180EA8(&D_007B2580, arg0->m_sndHandle);
    if (arg0->m_active == 0) {
        return;
    }
    temp_a0 = arg0->m_actor;
    if (temp_a0 != 0) {
        temp_a0->m_motion_now.m_main.m_speed = 9.999999583953922e-08f;
    }
}

extern "C" void func_00202FBC(TskEnemyMove *arg0)
{
    DogActor *temp_v0;

    arg0->m_paused = 0;
    if (arg0->m_active != 0) {
        temp_v0 = arg0->m_actor;
        if (temp_v0 != 0) {
            temp_v0->m_motion_now.m_main.m_speed = arg0->m_work.m_mtnSpeed;
        }
    }
}

extern "C" void func_00202FE4(TskEnemyMove *arg0, float *arg1)
{
    if (arg0->m_sndHandle >= 0) {
        int r = func_00180CA8(&D_007B2580, arg0->m_sndHandle);
        if (r != -1) {
            return;
        }
        arg0->m_sndHandle = r;
        func_001640AC(&D_007B2140, arg0->m_oid, 0);
    }
    if (--arg0->m_sndTimer > 0) {
        return;
    }
    if (func_00169A98(arg1, arg0->m_work.m_targetPos, 60.0f) != 0) {
        return;
    }
    arg0->m_sndTimer = func_0010423C(0x1E, 0x50);
    if (func_001640E8(&D_007B2140) >= 4) {
        return;
    }
    switch (arg0->m_sndType) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        arg0->m_sndHandle = func_0016A8A4(arg0->m_oid, 0xC);
        break;
    case 6:
        arg0->m_sndHandle = func_0016A8A4(arg0->m_oid, D_002FF5C0[func_0010423C(0, 0xF)]);
        break;
    case 10:
        arg0->m_sndHandle = func_0016A8A4(arg0->m_oid, D_002FF600[func_0010423C(0, 3)]);
        break;
    }
    func_001640AC(&D_007B2140, arg0->m_oid, 1);
}

extern "C" void func_0020313C(TskEnemyMove *arg0, unsigned int arg1, float *arg2)
{
    float pos[4];
    unsigned int pcOid = D_007812C0.getPCPtr() ? D_007812C0.getPCPtr()->getOID() : 0;
    if (arg1 != pcOid) {
        func_0016A594(arg1, arg2);
        return;
    }
    func_001D05F4(&D_007812C0, arg1, arg2);
    {
        float mtx[4][4];
        const char *nodeName = "Bip01 Spine1";
        DogActor *actor = &D_006FE6A0[func_001CBE38(&D_007812C0, arg1)];
        actor->vfunc17(mtx, actor->getNodeIndexByName(nodeName));
        pos[0] = mtx[3][0];
        pos[1] = mtx[3][1];
        pos[2] = mtx[3][2];
        arg2[0] = pos[0];
        arg2[2] = pos[2];
    }
    func_0016A594(arg0->m_oid, pos);
    float dx = arg2[0] - pos[0];
    float dz = arg2[2] - pos[2];
    float dist = sqrtf(dx * dx + dz * dz) / arg0->m_work.m_walkSpeed;
    if (dist > 250.0f) {
        dist = 250.0f;
    }
    float speed;
    switch (D_006E9840.func_00118FEC()) {
    case 6:
        speed = 2.575f;
        if (D_006E9840.func_00118FDC() == 0) {
            speed = 26.0f / 7.0f;
        }
        break;
    case 7:
        speed = 2.575f;
        if (D_006E9840.func_00118FDC() == 0) {
            speed = 90.0f / 13.0f;
        }
        break;
    case 8:
        speed = 2.5f;
        break;
    default:
        speed = 0.0f;
        break;
    }
    float lead = speed * dist;
    float yaw = arg0->m_actor->func_0010A650();
    {
        float target[4];
        SctCell *hits[4];
        target[0] = arg2[0] + sinf(yaw) * lead;
        target[1] = arg2[1];
        target[2] = arg2[2] + cosf(yaw) * lead;
        func_0017C340(D_006FBD80.getSctMap(), target, hits, 0, 40.0f, 0.0f);
        if (hits[arg0->m_sectaId] != 0) {
            arg2[0] = target[0];
            arg2[1] = target[1];
            arg2[2] = target[2];
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF5B0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF5C0);

INCLUDE_RODATA("asm/nonmatchings/unk/TskEnemyMove", D_002FF600);
