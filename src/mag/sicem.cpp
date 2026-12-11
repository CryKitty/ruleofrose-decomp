// Optional D-pad Left command for Brown.
#include "bed/bedpad.h"
#include "emy/emy.h"
#include "game/gamtrg.h"
#include "mag/magsystem.h"
#include "sdk/math.h"

#define SIC_CODE __attribute__((section(".ror_sic_em.text")))
#define SIC_DATA __attribute__((section(".ror_sic_em.data")))

static const unsigned int EngagementTicks = 480;
static const unsigned int RepathTicks = 24;
static const unsigned int BarkInterval = 90;
static const unsigned int BarkWindow = 45;
static const float BarkDistance = 140.0f;
static const float ApproachDistance = 90.0f;
static const float RepathDistance = 75.0f;
static const float BarkHeight = 100.0f;
static const float FacingTolerance = DOG_PI / 12.0f;

enum BrownMode {
    Follow = 2,
    Move = 6,
    Turn = 8,
    Damage = 10,
    Hug = 12,
    Wound = 13
};

extern MagSystem D_006E9840;
extern EmyManager D_007B2140;
float vecYaw(const float *);

extern "C" {
void __real_func_001327DC__8MagSceneP6BedPadT1(MagScene *, BedPad *, BedPad *);
int __real_func_00144244();
void __real_func_0012B4A0(MagLifeBwnCtrl *);
void __real_func_0012B5F8(MagLifeBwnCtrl *);
int __real_func_0012B65C(MagLifeBwnCtrl *);
int func_0010346C();
void func_0012A56C(MagLifeBwnCtrl *, int, int, int);
void func_0012AAE8(MagLifeBwnCtrl *, float);
}

struct SicOrder {
    MagLifeBwnCtrl *controller;
    const DogActor *brown;
    const ObjStat *target;
    int targetOid;
    unsigned short targetUid;
    bool cancelling;
    unsigned int ticks;
    unsigned int nextPath;
    unsigned int nextBark;
    unsigned int barkUntil;
    float lastX, lastY, lastZ;
};

static SicOrder order SIC_DATA = {};
static unsigned int recalls SIC_DATA = 0;

static inline bool gameplay(const MagScene *scene)
{
    return *reinterpret_cast<const unsigned int *>(&scene->m_sub_mode.m_cur) == 1;
}

static inline MagLifeBwnCtrl *controller(MagScene *scene)
{
    return reinterpret_cast<MagLifeBwnCtrl *>(&scene->m_unk2BD20);
}

static inline bool ownsBrown(const MagLifeBwnCtrl *ctrl)
{
    return ctrl == order.controller && ctrl->m_bwn && ctrl->m_bwn->m_actor == order.brown;
}

static inline bool acceptsOrder(const MagLifeBwnCtrl *ctrl)
{
    return ctrl->m_bwn && ctrl->m_bwn->m_actor && ctrl->m_unk6C == 0 &&
           ctrl->m_bwn->m_unkCB8 < 4 && ctrl->m_unk00 != Hug && ctrl->m_unk00 != Wound;
}

static inline ObjStat *livingEnemy(const EmyMain *enemy)
{
    if (!enemy || !enemy->m_unk08 || !enemy->m_objStat) {
        return 0;
    }
    ObjStat *stat = static_cast<ObjStat *>(enemy->m_objStat);
    return stat->m_lp && stat->getChrID() >= 0 && stat->getChrID() < 0x80 ? stat : 0;
}

static SIC_CODE ObjStat *selectEnemy(MagLifePC &pc)
{
    DogVector player;
    pc.func_00119F88(&player);
    ObjStat *nearest = 0;
    float nearestDistance = 0.0f;
    for (unsigned int i = 0; i < sizeof(D_007B2140.m_emy) / sizeof(D_007B2140.m_emy[0]); ++i) {
        ObjStat *stat = livingEnemy(D_007B2140.m_emy[i]);
        if (stat) {
            DogVector pos;
            func_001DB71C(stat, &pos.m_x);
            const float x = pos.m_x - player.m_x;
            const float y = pos.m_y - player.m_y;
            const float z = pos.m_z - player.m_z;
            const float distance = x * x + y * y + z * z;
            if (!nearest || distance < nearestDistance) {
                nearest = stat;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

static SIC_CODE ObjStat *currentEnemy()
{
    for (unsigned int i = 0; i < sizeof(D_007B2140.m_emy) / sizeof(D_007B2140.m_emy[0]); ++i) {
        ObjStat *stat = livingEnemy(D_007B2140.m_emy[i]);
        if (stat && stat == order.target && stat->getOID() == order.targetOid &&
            stat->getUID() == order.targetUid) {
            return stat;
        }
    }
    return 0;
}

static SIC_CODE void returnToFollow(MagLifeBwnCtrl *ctrl)
{
    order.cancelling = true;
    order.barkUntil = 0;
    if (!ownsBrown(ctrl) || !acceptsOrder(ctrl)) {
        order.controller = 0;
    } else if (ctrl->m_unk00 != Damage) {
        ctrl->m_unk78 = 0;
        func_0012A56C(ctrl, Follow, 0, 0);
        if (ctrl->m_unk00 == Follow) {
            order.controller = 0;
        }
    }
}

static SIC_CODE void updateOrder(MagLifeBwnCtrl *ctrl)
{
    if (!order.controller) {
        return;
    }
    if (!ownsBrown(ctrl) || !acceptsOrder(ctrl)) {
        order.controller = 0;
        return;
    }

    ++order.ticks;
    ObjStat *target = currentEnemy();
    if (order.cancelling || !target || order.ticks >= EngagementTicks) {
        returnToFollow(ctrl);
        return;
    }
    if (ctrl->m_unk00 == Damage) {
        order.barkUntil = 0;
        return;
    }

    DogVector targetPos;
    func_001DB71C(target, &targetPos.m_x);
    MagLifeBwn *brown = ctrl->m_bwn;
    DogVector brownPos;
    brown->func_00119F88(&brownPos);
    DogVector direction(targetPos.m_x - brownPos.m_x, 0.0f, targetPos.m_z - brownPos.m_z, 0.0f);
    const float distance = sqrtf(direction.m_x * direction.m_x + direction.m_z * direction.m_z);
    const float height = targetPos.m_y - brownPos.m_y;
    if (distance > BarkDistance || height > BarkHeight || height < -BarkHeight) {
        order.barkUntil = 0;
        const float x = targetPos.m_x - order.lastX;
        const float y = targetPos.m_y - order.lastY;
        const float z = targetPos.m_z - order.lastZ;
        if (order.ticks >= order.nextPath &&
            (order.nextPath == 0 || ctrl->m_unk00 != Move ||
             x * x + y * y + z * z >= RepathDistance * RepathDistance)) {
            // Keep Brown close enough for stock enemy contact and facing checks.
            const float scale = distance > ApproachDistance ? ApproachDistance / distance : 0.0f;
            ctrl->m_targetPos.x = targetPos.m_x - direction.m_x * scale;
            ctrl->m_targetPos.y = targetPos.m_y;
            ctrl->m_targetPos.z = targetPos.m_z - direction.m_z * scale;
            ctrl->m_targetPos.w = 1.0f;
            func_0012A56C(ctrl, Move, 0, 1);
            order.lastX = targetPos.m_x;
            order.lastY = targetPos.m_y;
            order.lastZ = targetPos.m_z;
            order.nextPath = order.ticks + RepathTicks;
        }
        return;
    }

    if (order.nextPath == 0 && ctrl->m_unk00 == Move) {
        func_0012AAE8(ctrl, vecYaw(&direction.m_x));
        return;
    }
    if (order.ticks < order.nextBark || ctrl->m_unk00 == Move || ctrl->m_unk00 == Turn) {
        return;
    }
    if (distance > 1.0f) {
        const float yaw = vecYaw(&direction.m_x);
        float diff = yaw - brown->func_00119FB0();
        if (diff > DOG_PI) {
            diff -= DOG_PI2;
        } else if (diff < -DOG_PI) {
            diff += DOG_PI2;
        }
        if (diff < -FacingTolerance || diff > FacingTolerance) {
            func_0012AAE8(ctrl, yaw);
            return;
        }
    }

    // FindEnd uses this same level-ground bark motion and positional sound.
    if (brown->message(1, 0x28, 0) >= 0) {
        brown->func_0011A704(0xB);
        order.nextBark = order.ticks + BarkInterval;
        order.barkUntil = order.ticks + BarkWindow;
    }
}

extern "C" SIC_CODE void __wrap_func_001327DC__8MagSceneP6BedPadT1(
    MagScene *scene, BedPad *pad0, BedPad *pad1)
{
    const bool playerControl = gameplay(scene);
    const bool sic = playerControl && (pad0->m_trigger & BEDPAD_LEFT);
    const bool leftHeld = playerControl && (pad0->m_press & BEDPAD_LEFT);
    const float x = pad0->m_x;
    const float magnitude = pad0->m_mag;
    const float change = pad0->m_change;
    const unsigned int before = recalls;

    if (leftHeld) {
        pad0->m_x = (pad0->m_press & BEDPAD_RIGHT) ? 1.0f : pad0->getLeftX();
        pad0->m_mag = sqrtf(pad0->m_x * pad0->m_x + pad0->m_y * pad0->m_y);
        pad0->m_change = pad0->calcChange();
    }
    __real_func_001327DC__8MagSceneP6BedPadT1(scene, pad0, pad1);
    if (leftHeld) {
        pad0->m_x = x;
        pad0->m_mag = magnitude;
        pad0->m_change = change;
    }

    MagLifeBwnCtrl *ctrl = controller(scene);
    if (!playerControl || !gameplay(scene) || !scene->m_pc.m_actor) {
        if (order.controller == ctrl) {
            order.cancelling = true;
            order.barkUntil = 0;
        }
        return;
    }

    const int playerMode = scene->m_pc.m_unk00;
    if (sic && !order.controller && before == recalls && !(playerMode >= 0xF && playerMode <= 0x11) &&
        acceptsOrder(ctrl) && ctrl->m_unk00 != Damage && func_0010346C()) {
        ObjStat *target = selectEnemy(scene->m_pc);
        if (target) {
            order.controller = ctrl;
            order.brown = ctrl->m_bwn->m_actor;
            order.target = target;
            order.targetOid = target->getOID();
            order.targetUid = target->getUID();
            order.cancelling = false;
            order.ticks = order.nextPath = order.nextBark = order.barkUntil = 0;
            ctrl->m_unk78 = 0;
        }
    }
    updateOrder(ctrl);
}

static SIC_CODE void recall(MagLifeBwnCtrl *ctrl)
{
    ++recalls;
    if (ownsBrown(ctrl)) {
        returnToFollow(ctrl);
        // A subsequent stock command owns the controller even when the
        // follow transition was blocked by Brown's current sector.
        order.controller = 0;
    }
}

// Intercept the actual controller deliveries, including delayed voice commands.
extern "C" SIC_CODE void __wrap_func_0012B4A0(MagLifeBwnCtrl *ctrl)
{
    recall(ctrl);
    __real_func_0012B4A0(ctrl);
}

extern "C" SIC_CODE void __wrap_func_0012B5F8(MagLifeBwnCtrl *ctrl)
{
    recall(ctrl);
    __real_func_0012B5F8(ctrl);
}

extern "C" SIC_CODE int __wrap_func_0012B65C(MagLifeBwnCtrl *ctrl)
{
    recall(ctrl);
    return __real_func_0012B65C(ctrl);
}

extern "C" SIC_CODE int __wrap_func_00144244()
{
    // Stock enemies query Bark mode's alert step here. Expose the same signal
    // during the directed bark so each enemy keeps its own reaction checks.
    MagScene *scene = &D_006E9840.m_scene;
    MagLifeBwnCtrl *ctrl = controller(scene);
    if (gameplay(scene) && order.ticks < order.barkUntil && ownsBrown(ctrl) &&
        acceptsOrder(ctrl) && ctrl->m_unk00 != Damage && currentEnemy()) {
        return 1;
    }
    return __real_func_00144244();
}
