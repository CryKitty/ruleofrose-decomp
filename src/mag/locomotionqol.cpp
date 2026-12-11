// Optional Jennifer locomotion tuning linked outside the stock game sections.
#include "bed/bedpad.h"
#include "mag/magsystem.h"

#define LOCOMOTION_CODE __attribute__((section(".ror_locomotion.text")))
#ifdef ROR_SMOOTH_STEPS
extern "C" void smoothStepsMove(MagLifePC *, DogVector *, float, float);
#else
extern "C" void __real_func_0011EE00(MagLifePC *, DogVector *, float, float);
#endif

#ifdef ROR_LOCOMOTION_QOL
#define LOCOMOTION_DATA __attribute__((section(".ror_locomotion.data")))

static const unsigned int SprintButton = 1 << BEDPAD_BIT_R2;
static const float WalkMagnitudeLimit = 0.96999997f; // func_0011AC24 uses >
static const float SprintMagnitude = 1.0f;
static const float SprintSpeedScale = 1.1f;
static const unsigned int PantSeconds = 10;
static const unsigned int NtscFieldsPerSecond = 60;
static const int TiredStamina = 300; // func_0011AB88 uses < 301

extern MagSystem D_006E9840;

extern "C" {
void __real_MagLifePC__vfunc_16(MagLifePC *, BedPad *);
void __real_func_0011BDC0(MagLifePC *);
void __real_func_0013D5E4(MagScene *);
}

struct SprintState {
    DogActor *actor;
    unsigned int lastFrame;
    unsigned int lastFieldCount;
    unsigned int elapsedFields;
};

static SprintState sprint LOCOMOTION_DATA = {0, 0, 0, 0};

// MagScene::func_001327DC calls the camera swap for either trigger in
// player-control submode 1. Keep the stock action if L2 also triggered.
extern "C" LOCOMOTION_CODE void __wrap_func_0013D5E4(MagScene *scene)
{
    const MagSystem &system = D_006E9840;
    if (scene == &system.m_scene) {
        const unsigned int playerControlSubMode = 1;
        const unsigned int subMode =
            *reinterpret_cast<const unsigned int *>(&scene->m_sub_mode.m_cur);
        const unsigned int trigger = system.m_pad[0].m_trigger;
        if (subMode == playerControlSubMode &&
            (trigger & SprintButton) && !(trigger & (1 << BEDPAD_BIT_L2))) {
            return;
        }
    }
    __real_func_0013D5E4(scene);
}

// The gameplay pad vtable entry is in a separate object from its code.
// Remap magnitude for this dispatch. The stock classifier still handles
// the deadzone, direction, and injured and combat mode checks.
extern "C" LOCOMOTION_CODE void __wrap_MagLifePC__vfunc_16(MagLifePC *pc, BedPad *pad)
{
    if (pc != &D_006E9840.m_scene.m_pc) {
        __real_MagLifePC__vfunc_16(pc, pad);
        return;
    }

    const bool wantsSprint = (pad->m_press & SprintButton) &&
                             pad->m_mag >= pc->m_unk1F8;
    const unsigned int frame = D_006E9840.m_frame;
    const bool continued = pc->m_actor && sprint.actor == pc->m_actor &&
                           frame - sprint.lastFrame == 1 &&
                           pc->m_unk134 == &pc->m_mode_run2d;
    const unsigned int threshold = PantSeconds * NtscFieldsPerSecond;
    unsigned int elapsed = continued ? sprint.elapsedFields + sprint.lastFieldCount : 0;
    if (elapsed >= threshold) {
        elapsed = threshold;
        if (!wantsSprint && pc->m_unkD0 > TiredStamina) {
            // Let the stock pad handler see the tired state when selecting
            // the post-run animation. Idle recovery still belongs to the game.
            pc->m_unkD0 = TiredStamina;
        }
    }

    const float magnitude = pad->m_mag;
    if (wantsSprint) {
        pad->m_mag = SprintMagnitude;
    } else if (pad->m_mag > WalkMagnitudeLimit) {
        pad->m_mag = WalkMagnitudeLimit;
    }
    __real_MagLifePC__vfunc_16(pc, pad);
    pad->m_mag = magnitude;

    if (wantsSprint && pc->m_unk134 == &pc->m_mode_run2d) {
        sprint.actor = pc->m_actor;
        sprint.lastFrame = frame;
        sprint.lastFieldCount = MagSystem::m_v_rate;
        sprint.elapsedFields = elapsed;
    } else {
        sprint.actor = 0;
    }
}

// Run2D's live callback drains stamina even across separate stock runs.
// The overlay's consecutive sprint timer drives that transition instead.
extern "C" LOCOMOTION_CODE void __wrap_func_0011BDC0(MagLifePC *pc)
{
    if (pc != &D_006E9840.m_scene.m_pc) {
        __real_func_0011BDC0(pc);
    }
}

#endif

// Scale horizontal root motion before the game's normal collision handling.
extern "C" LOCOMOTION_CODE void __wrap_func_0011EE00(
    MagLifePC *pc, DogVector *move, float rotation, float turn)
{
#ifdef ROR_LOCOMOTION_QOL
    if (pc == &D_006E9840.m_scene.m_pc &&
        pc->m_unk134 == &pc->m_mode_run2d && pc->m_unkE0 == 2) {
        move->m_x *= SprintSpeedScale;
        move->m_z *= SprintSpeedScale;
    }
#endif
#ifdef ROR_SMOOTH_STEPS
    smoothStepsMove(pc, move, rotation, turn);
#else
    __real_func_0011EE00(pc, move, rotation, turn);
#endif
}
