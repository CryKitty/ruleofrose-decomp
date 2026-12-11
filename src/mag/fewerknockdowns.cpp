// Optional Jennifer hit-reaction tuning linked outside the original game sections.
#include "mag/magsystem.h"

#define KNOCKDOWN_CODE __attribute__((section(".ror_knockdowns.text")))
#define KNOCKDOWN_DATA __attribute__((section(".ror_knockdowns.data")))

static const unsigned int StaggerThreshold = 0x80000000U; // Half the outputs.
static const unsigned int ReactionSeed = 0xA153C9E7U;     // Xorshift32 needs a nonzero seed.

enum {
    FallDamageType = 4,
    OtherFallDamageType = 5,
    StaggerDamageType = 2,
    FallMotion = 0x20,
    OtherFallMotion = 0x23,
    StaggerMotion = 0x1D,
    AlternateStaggerMotion = 0x1E
};

static unsigned int reactionRandom KNOCKDOWN_DATA = ReactionSeed;

extern MagSystem D_006E9840;

extern "C" {
void __real_init__19MagLifePCModeDamageR9MagLifePC(MagLifePCModeDamage *, MagLifePC *);
void func_0011DFD0(MagLifePC *);
void func_001026B0(int sound, int fade, int position);
}

static inline bool useStagger()
{
    unsigned int next = reactionRandom;
    next ^= next << 13;
    next ^= next >> 17;
    next ^= next << 5;
    reactionRandom = next;
    return next < StaggerThreshold;
}

extern "C" KNOCKDOWN_CODE void __wrap_init__19MagLifePCModeDamageR9MagLifePC(
    MagLifePCModeDamage *mode, MagLifePC *pc)
{
    const int type = pc->m_unk08;
    // 0x11 advances an existing damage motion. Roll only on entry to a fall.
    if (pc != &D_006E9840.m_scene.m_pc ||
        (type != FallDamageType && type != OtherFallDamageType) || !useStagger()) {
        __real_init__19MagLifePCModeDamageR9MagLifePC(mode, pc);
        return;
    }

    // Use the stock type-2 standing reaction, keeping the two fall hit sounds.
    pc->m_unk08 = StaggerDamageType;
    mode->m_unk04 = StaggerDamageType;
    func_0011DFD0(pc);
    func_001026B0(0x20, 0, 0);
    func_001026B0(1, 0, 0);
    const int motion = pc->m_unkE4 == 2 ? AlternateStaggerMotion : StaggerMotion;
    const int fallMotion = type == FallDamageType ? FallMotion : OtherFallMotion;
    // The motion starter can also play a sound from the selected state.
    // Keep the fall's sound for this call and restore the shared table entry.
    MagLifeMotionState &staggerState = pc->m_tbl_motion_state[motion];
    const int staggerSound = staggerState.m_sound;
    staggerState.m_sound = pc->m_tbl_motion_state[fallMotion].m_sound;
    pc->func_0011A320(motion, -1);
    staggerState.m_sound = staggerSound;
    mode->m_unk08 = motion;
    D_006E9840.vibrate(6);
}
