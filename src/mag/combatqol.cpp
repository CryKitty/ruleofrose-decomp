// Optional combat tuning linked outside the original game sections.
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "mag/magsystem.h"
#include "sdk/math.h"

#define COMBAT_QOL_CODE __attribute__((section(".ror_combat.text")))

static const float EnemyAttackReachScale = 0.75f;
static const float EnemyContactHalfAngle = 1.17809725f; // 67.5 degrees
static const float KnockdownMotionSpeedScale = 2.0f;

extern MagSystem D_006E9840;

extern "C" {
int __real_func_0011D1B0(MagLifePC *, int);
int __real_func_00169F94(unsigned int attacker, int boneCount, unsigned int target, float reach);
int __real_func_0016A1DC(unsigned int attacker, int boneCount, unsigned int target, float reach);
int __real_func_001F5410(unsigned int attacker, unsigned int target, const char *bone, float reach);
int __real_func_001F5350(unsigned int attacker, unsigned int target, float reach);
int __real_func_0010B1B0__8DogActoriifii(DogActor *, int, int, float, int, int);
int func_001D05F4(GamMan *, unsigned int, float *);
int func_001D06B8(GamMan *, unsigned int, float *);
float func_0026CB00(float x, float z);
}

// func_0012CAA4 selects ATK_HEIGHT_STOMP only on a zero result within
// 80 units. Let its normal weapon height lookup handle that range too.
extern "C" COMBAT_QOL_CODE int __wrap_func_0011D1B0(MagLifePC *pc, int target)
{
    const int state = __real_func_0011D1B0(pc, target);
    return state == 0 ? 1 : state;
}

// MrtOutAtk's moving contact hit uses a sphere at the attacker origin.
// Keep the stock overlap check and target radius, then gate it by yaw.
extern "C" COMBAT_QOL_CODE int __wrap_func_001F5350(unsigned int attacker, unsigned int target, float reach)
{
    float origin[4] ALIGNED(16);
    float rotation[4] ALIGNED(16);
    float position[4] ALIGNED(16);
    if (!func_001D05F4(&D_007812C0, attacker, origin) ||
        !func_001D06B8(&D_007812C0, attacker, rotation) ||
        !func_001D05F4(&D_007812C0, target, position) ||
        !__real_func_001F5350(attacker, target, reach * EnemyAttackReachScale)) {
        return 0;
    }

    const float dx = position[0] - origin[0];
    const float dz = position[2] - origin[2];
    if (dx == 0.0f && dz == 0.0f) {
        return 1;
    }
    return cosf(func_0026CB00(dx, dz) - rotation[1]) >= cosf(EnemyContactHalfAngle);
}

// The enemy hit callers pass the attack's radius. The original tests
// add the target's radius themselves, so only scale the attacking side.
static COMBAT_QOL_CODE float enemyReach(unsigned int attacker, unsigned int target, float reach)
{
    const ACHRstat *pc = D_007812C0.getPCPtr();
    const ACHRstat *dog = D_007812C0.getDogPtr();
    if ((pc && attacker == pc->getOID()) || (dog && attacker == dog->getOID())) {
        return reach;
    }
    if ((pc && target == pc->getOID()) || (dog && target == dog->getOID())) {
        return reach * EnemyAttackReachScale;
    }
    return reach;
}

extern "C" COMBAT_QOL_CODE int __wrap_func_00169F94(
    unsigned int attacker, int boneCount, unsigned int target, float reach)
{
    return __real_func_00169F94(attacker, boneCount, target, enemyReach(attacker, target, reach));
}

extern "C" COMBAT_QOL_CODE int __wrap_func_0016A1DC(
    unsigned int attacker, int boneCount, unsigned int target, float reach)
{
    return __real_func_0016A1DC(attacker, boneCount, target, enemyReach(attacker, target, reach));
}

extern "C" COMBAT_QOL_CODE int __wrap_func_001F5410(
    unsigned int attacker, unsigned int target, const char *bone, float reach)
{
    return __real_func_001F5410(attacker, target, bone, enemyReach(attacker, target, reach));
}

extern "C" COMBAT_QOL_CODE int __wrap_func_0010B1B0__8DogActoriifii(
    DogActor *actor, int motion, int flags, float speed, int next, int interp)
{
    const MagLifePC &pc = D_006E9840.m_scene.m_pc;
    if (actor == pc.m_actor && pc.m_unk134 == &pc.m_mode_damage) {
        // Damage init saves the original type across the 0x11 continuation.
        // MagLifePC's message 22 recognizes these two types and that continuation.
        const int type = pc.m_unk08 == 0x11 ? pc.m_mode_damage.m_unk04 : pc.m_unk08;
        if (type == 4 || type == 5) {
            speed *= KnockdownMotionSpeedScale;
        }
    }
    return __real_func_0010B1B0__8DogActoriifii(actor, motion, flags, speed, next, interp);
}
