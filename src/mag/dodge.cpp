// Optional Circle dodge for Jennifer.
#include "bed/bedpad.h"
#include "dog/dogcamera.h"
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "mag/magsystem.h"
#include "sdk/math.h"

#define DODGE_CODE __attribute__((section(".ror_dodge.text")))
#define DODGE_DATA __attribute__((section(".ror_dodge.data")))

static const int DodgeFields = 18; // 0.30 seconds at 60 fields/sec
static const int InvulnerableFields = DodgeFields;
static const float DistancePerField = 6.0f;

static const unsigned int Circle = 1U << BEDPAD_BIT_CIRCLE;
static const int PlayerControl = 1;
static const int Wait = 1;
static const int Run = 3;
static const int Ready = 5;
static const int Strafe = 6;
static const int KnockdownProtectionQuery = 22;

extern MagSystem D_006E9840;
extern GamMan D_007812C0;
float vecYaw(const float *);

extern "C" {
void __real_MagLifePC__vfunc_16(MagLifePC *, BedPad *);
void __real_live__9MagLifePC(MagLifePC *);
int __real_func_0013166C(MagScene *, int, int);
void __real_func_001FAC60(unsigned int, void *, int, int, int, unsigned int, int);
void func_0011C1E8(MagLifePC *, int, int, int);
void func_0011EE00(MagLifePC *, DogVector *, float, float);
float func_0011D720(MagLifePC *);
int func_0011AB88(MagLifePC *);
}

struct DodgeState {
    DogActor *actor;
    unsigned int lastFrame;
    int modeTicks;
    int elapsedFields;
    int lastStepFields;
    float x;
    float z;
};

static DodgeState dodge DODGE_DATA = {0, 0, 0, 0, 0, 0.0f, 0.0f};

static inline bool inPlayerControl()
{
    const BedSubMode &submode = D_006E9840.m_scene.m_sub_mode;
    return *reinterpret_cast<const unsigned int *>(&submode.m_cur) == PlayerControl;
}

static inline bool ownsRun(const MagLifePC *pc)
{
    return dodge.actor && dodge.actor == pc->m_actor &&
           pc->m_unk134 == &pc->m_mode_run2d && pc->m_unk130 == dodge.modeTicks;
}

static inline bool currentDodge()
{
    return inPlayerControl() && ownsRun(&D_006E9840.m_scene.m_pc) &&
           D_006E9840.m_frame - dodge.lastFrame <= 1U;
}

static inline bool protectedByDodge()
{
    const int elapsed = dodge.elapsedFields -
        (dodge.lastFrame == D_006E9840.m_frame ? dodge.lastStepFields : 0);
    return elapsed < InvulnerableFields && currentDodge();
}

static DODGE_CODE void finishDodge(MagLifePC *pc)
{
    const bool restoreMode = ownsRun(pc);
    dodge.actor = 0;
    if (restoreMode) {
        func_0011C1E8(pc, pc->m_unkDC ? Ready : Wait, 0, 0);
    }
}

static DODGE_CODE bool startDodge(MagLifePC *pc, const BedPad *pad)
{
    if (!pc->m_actor || pc->m_unk00 < Wait || pc->m_unk00 > Strafe ||
        pc->m_unk54 == 1 || pc->m_unk54 == 2 || pc->m_unk54 == 3 ||
        pc->m_mode_hold.m_unk04 || pc->m_mode_ride.m_unk04 || func_0011AB88(pc) >= 3) {
        return false;
    }

    // Sample the analog axes directly. BedPad's combined vector can include
    // D-pad input, which the controls overlay uses for Brown.
    DogVector stick(pad->getLeftX(), 0.0f, -pad->getLeftY(), 1.0f);
    const float deadzone = pc->m_unk1F8;
    const float magnitudeSquared = stick.m_x * stick.m_x + stick.m_z * stick.m_z;
    const float facing = pc->m_actor->m_unk50.m_y;
    float yaw = facing;
    float direction = -1.0f;
    if (magnitudeSquared > deadzone * deadzone) {
        yaw = vecYaw(&stick.m_x) + pc->m_scene->getCamera()->getYaw();
        float turn = yaw - facing;
        if (turn < -DOG_PI) {
            turn += DOG_PI2;
        } else if (turn >= DOG_PI) {
            turn -= DOG_PI2;
        }
        pc->m_actor->addRotY(turn);
        pc->m_actor->func_0010E7DC(turn);
        direction = 1.0f;
    }

    // Run2D picks its start clip (0x2F) when the preceding input is idle.
    pc->m_unkEC = 0;
    // The stock run pad mode normally sets these before producing root motion.
    pc->m_unkE0 = 0;
    pc->m_unk104 = 0.0f;
    func_0011C1E8(pc, Run, 0, 1);
    dodge.actor = pc->m_actor;
    dodge.lastFrame = D_006E9840.m_frame;
    dodge.modeTicks = pc->m_unk130;
    dodge.elapsedFields = 0;
    dodge.lastStepFields = 0;
    dodge.x = direction * sinf(yaw);
    dodge.z = direction * cosf(yaw);
    return true;
}

extern "C" DODGE_CODE void __wrap_MagLifePC__vfunc_16(MagLifePC *pc, BedPad *pad)
{
    if (pc != &D_006E9840.m_scene.m_pc || !inPlayerControl()) {
        __real_MagLifePC__vfunc_16(pc, pad);
        return;
    }

    if (dodge.actor && (!currentDodge() || dodge.elapsedFields >= DodgeFields)) {
        finishDodge(pc);
    }
    if (dodge.actor || ((pad->m_trigger & Circle) && startDodge(pc, pad))) {
        pc->m_unkF8 = 1; // Keep the stock pad-dispatched flag for live().
        return;
    }

    const unsigned short press = pad->m_press;
    const unsigned short trigger = pad->m_trigger;
    const unsigned short repeat = pad->m_repeat;
    pad->m_press &= ~Circle;
    pad->m_trigger &= ~Circle;
    pad->m_repeat &= ~Circle;
    __real_MagLifePC__vfunc_16(pc, pad);
    pad->m_press = press;
    pad->m_trigger = trigger;
    pad->m_repeat = repeat;
}

extern "C" DODGE_CODE void __wrap_live__9MagLifePC(MagLifePC *pc)
{
    if (pc == &D_006E9840.m_scene.m_pc && dodge.actor) {
        if (!currentDodge() || dodge.elapsedFields >= DodgeFields) {
            finishDodge(pc);
        } else {
            int fields = MagSystem::m_v_rate;
            if (fields > DodgeFields - dodge.elapsedFields) {
                fields = DodgeFields - dodge.elapsedFields;
            }
            const float distance = DistancePerField * fields;
            // Keep the animation's model-height offset when replacing root motion.
            DogActor *actor = pc->m_actor;
            float height = 0.0f;
            if (actor->func_0010DB18() < 0) {
                const float frame = actor->func_0010DA4C();
                if (frame >= 0.0f) {
                    DogVector motionMove;
                    DogVector motionBase;
                    float motionTurn;
                    const float advance = func_0011D720(pc);
                    if (actor->func_00109348(frame * 2.0f, (frame + advance) * 2.0f,
                                             motionMove, &motionTurn, &motionBase)) {
                        height = motionBase.m_y;
                    }
                }
            }
            DogVector move(dodge.x * distance, 0.0f, dodge.z * distance, 1.0f);
            func_0011EE00(pc, &move, height, 0.0f);
            dodge.elapsedFields += fields;
            dodge.lastStepFields = fields;
            dodge.lastFrame = D_006E9840.m_frame;
            ++dodge.modeTicks;
        }
    }
    __real_live__9MagLifePC(pc);
}

// Stock message 22 protects ride, knockdown and its get-up continuation.
// Enemy grabs query it through this scene entry point before applying a hit.
extern "C" DODGE_CODE int __wrap_func_0013166C(MagScene *scene, int message, int arg)
{
    if (scene == &D_006E9840.m_scene && message == KnockdownProtectionQuery &&
        protectedByDodge()) {
        return 1;
    }
    return __real_func_0013166C(scene, message, arg);
}

// Ordinary enemy strikes dispatch type 0xB to TskDamage after their overlap
// test. Reject Jennifer's hit here before its PC damage handler runs.
extern "C" DODGE_CODE void __wrap_func_001FAC60(
    unsigned int type, void *attacker, int arg, int position, int hit,
    unsigned int target, int flags)
{
    const ACHRstat *pc = D_007812C0.getPCPtr();
    if (type == 0xB && pc && target == pc->getOID() && protectedByDodge()) {
        return;
    }
    __real_func_001FAC60(type, attacker, arg, position, hit, target, flags);
}
