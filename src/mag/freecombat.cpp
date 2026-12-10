// Optional Cross-to-attack input for Jennifer.
#include "bed/bedpad.h"
#include "mag/magsystem.h"

#define FREE_COMBAT_CODE __attribute__((section(".ror_free_combat.text")))

static const unsigned int AttackButton = 1U << BEDPAD_BIT_CROSS;
static const unsigned int ReadyButton = 1U << BEDPAD_BIT_R1;
static const int ResetMode = 0;
static const int WaitMode = 1;
static const int TurnMode = 4;
static const int ReadyMode = 5;
static const int StrafeMode = 6;
static const int AttackMode = 10;
static const int TargetingMode = 11;

extern MagSystem D_006E9840;

extern "C" {
#ifdef FREE_COMBAT_WITH_LOCOMOTION
void locomotionPad(MagLifePC *, BedPad *);
#else
void __real_MagLifePC__vfunc_16(MagLifePC *, BedPad *);
#endif
void func_0011C1E8(MagLifePC *, int, int, int);
int func_0011C520(MagLifePC *);
void func_0011DD40(MagLifePC *);
void func_0012CB50(MagLifePC *);
void __real_MagLifePCModeAttacking__vfunc_02(MagLifePCModeAttacking *, MagLifePC *);
}

static inline void dispatchPad(MagLifePC *pc, BedPad *pad)
{
#ifdef FREE_COMBAT_WITH_LOCOMOTION
    locomotionPad(pc, pad);
#else
    __real_MagLifePC__vfunc_16(pc, pad);
#endif
}

extern "C" FREE_COMBAT_CODE void __wrap_MagLifePC__vfunc_16(MagLifePC *pc, BedPad *pad)
{
    const unsigned int press = pad->m_press;
    if (pc != &D_006E9840.m_scene.m_pc || !pc->m_actor ||
        !(pad->m_trigger & AttackButton) || (press & ReadyButton)) {
        dispatchPad(pc, pad);
        return;
    }

    const int mode = pc->m_unk00;
    if (mode == AttackMode) {
        // Stock checks R1 again when buffering a combo. The attacking
        // classifier preserves readiness and the stock callback checks timing.
        pad->m_press = press | ReadyButton;
        dispatchPad(pc, pad);
        pad->m_press = press;
        return;
    }

    // Let stock process contextual Cross actions and refresh the weapon,
    // health and stick state before testing whether an attack can start.
    dispatchPad(pc, pad);
    if (mode < WaitMode || mode > StrafeMode || !pc->m_actor ||
        pc->m_unk00 < WaitMode || pc->m_unk00 > TurnMode ||
        pc->m_unk54 == 1 || pc->m_unk54 == 2 || pc->m_unk54 == 3 ||
        pc->m_unkE4 >= 3 || func_0011C520(pc) <= 0) {
        return;
    }

    // Do the stock readiness and target selection in this dispatch and
    // advance to the swing immediately, before either stance mode can move.
    pc->m_unkF4 = -1;
    pc->m_unkDC = pc->m_unk21C + 1;
    func_0011DD40(pc);
    func_0011C1E8(pc, TargetingMode, 0, 0);
    pc->m_unk08 = 0;
    func_0012CB50(pc);
    func_0011C1E8(pc, AttackMode, 0, 0);
}

extern "C" FREE_COMBAT_CODE void __wrap_MagLifePCModeAttacking__vfunc_02(
    MagLifePCModeAttacking *mode, MagLifePC *pc)
{
    __real_MagLifePCModeAttacking__vfunc_02(mode, pc);

    // Stock can finish a swing in a ready mode. Apply the same cleanup
    // as releasing R1 before the ready or strafe mode can handle input.
    const MagSystem &system = D_006E9840;
    if (pc == &system.m_scene.m_pc && pc->m_actor &&
        (pc->m_unk00 == ReadyMode || pc->m_unk00 == StrafeMode) &&
        !(system.m_pad[0].m_press & ReadyButton)) {
        pc->m_unkDC = 0;
        pc->m_unkF4 = -1;
        func_0011DD40(pc);
        func_0011C1E8(pc, ResetMode, 0, 0);
    }
}
