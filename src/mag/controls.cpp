// Optional player-one gameplay controls.
#include "bed/bedpad.h"
#include "mag/magsystem.h"
#include "sdk/math.h"

#define CONTROLS_CODE __attribute__((section(".ror_controls.text")))
#define CONTROLS_DATA __attribute__((section(".ror_controls.data")))

static const unsigned int AttackButton = 1U << BEDPAD_BIT_SQUARE;
static const unsigned int ContextButton = 1U << BEDPAD_BIT_CROSS;
static const unsigned int ReadyButton = 1U << BEDPAD_BIT_R1;
static const unsigned int StockFindButton = 1U << BEDPAD_BIT_TRIANGLE;
static const unsigned int StockComeButton = 1U << BEDPAD_BIT_CIRCLE;
static const unsigned int StockStayButton = 1U << BEDPAD_BIT_SQUARE;
static const unsigned int FindButton = BEDPAD_UP;
static const unsigned int ComeButton = BEDPAD_RIGHT;
static const unsigned int StayButton = BEDPAD_DOWN;
static const unsigned int DpadButtons = BEDPAD_UP | BEDPAD_RIGHT | BEDPAD_DOWN | BEDPAD_LEFT;

static const unsigned int PlayerControlSubMode = 1;
static const int ResetMode = 0;
static const int WaitMode = 1;
static const int ReadyMode = 5;
static const int StrafeMode = 6;
static const int AttackMode = 0xA;
static const int TargetingMode = 0xB;

extern MagSystem D_006E9840;

extern "C" {
#ifdef CONTROLS_WITH_LOCOMOTION
void locomotionPad(MagLifePC *, BedPad *);
#else
void __real_MagLifePC__vfunc_16(MagLifePC *, BedPad *);
#endif
void __real_func_0011C1E8(MagLifePC *, int, int, int);
void func_0011B07C(MagLifePC *);
int func_0011C520(MagLifePC *);
void func_0011DD40(MagLifePC *);
void func_0012CB50(MagLifePC *);
}

static bool selectingAttackTarget CONTROLS_DATA = false;

static inline bool isGameplayPlayer(const MagLifePC *pc)
{
    const MagScene &scene = D_006E9840.m_scene;
    const unsigned int subMode =
        *reinterpret_cast<const unsigned int *>(&scene.m_sub_mode.m_cur);
    return pc == &scene.m_pc && pc->m_actor && subMode == PlayerControlSubMode;
}

static inline void dispatchPad(MagLifePC *pc, BedPad *pad)
{
#ifdef CONTROLS_WITH_LOCOMOTION
    locomotionPad(pc, pad);
#else
    __real_MagLifePC__vfunc_16(pc, pad);
#endif
}

static inline bool canStartAttack(int mode)
{
    return (mode >= WaitMode && mode <= StrafeMode) || mode == TargetingMode;
}

// The targeting routine normally ends by initializing mode 5. Route that
// transition straight to the stock swing initializer for a Square attack.
extern "C" CONTROLS_CODE void __wrap_func_0011C1E8(
    MagLifePC *pc, int mode, int arg, int force)
{
    if ((mode == ReadyMode || mode == StrafeMode) && isGameplayPlayer(pc)) {
        if (selectingAttackTarget && pc->m_unk00 == TargetingMode) {
            mode = AttackMode;
        } else if (pc->m_unk00 == AttackMode &&
                   !(D_006E9840.m_pad[0].m_press & ReadyButton)) {
            // Recover as on an R1 release, without initializing a stance.
            pc->m_unkDC = 0;
            pc->m_unkF4 = -1;
            func_0011DD40(pc);
            mode = ResetMode;
        }
    }
    __real_func_0011C1E8(pc, mode, arg, force);
}

extern "C" CONTROLS_CODE void __wrap_MagLifePC__vfunc_16(MagLifePC *pc, BedPad *pad)
{
    if (!isGameplayPlayer(pc)) {
        dispatchPad(pc, pad);
        return;
    }

    const unsigned short press = pad->m_press;
    const unsigned short trigger = pad->m_trigger;
    const float x = pad->m_x;
    const float y = pad->m_y;
    const float magnitude = pad->m_mag;
    const float change = pad->m_change;
    const int mode = pc->m_unk00;
    const bool square = (trigger & AttackButton) != 0;
    const bool cross = (trigger & ContextButton) != 0;

    // Use physical edges. BedPad's m_dpadTrigger also includes the analog stick.
    // The original commands retain their priority and stock eligibility checks.
    pad->m_trigger = trigger & ~(StockFindButton | StockComeButton | StockStayButton);
    if (trigger & FindButton) {
        pad->m_trigger |= StockFindButton;
    }
    if (trigger & ComeButton) {
        pad->m_trigger |= StockComeButton;
    }
    if (trigger & StayButton) {
        pad->m_trigger |= StockStayButton;
    }

    if (press & DpadButtons) {
        // BedPad merges the D-pad into its movement vector. Recover the
        // analog values for Jennifer before handing off to locomotion.
        pad->m_x = pad->getLeftX();
        pad->m_y = pad->getLeftY();
        pad->m_mag = sqrtf(pad->m_x * pad->m_x + pad->m_y * pad->m_y);
        pad->m_change = pad->calcChange();
    }

    const bool stance = mode == ReadyMode || mode == StrafeMode || mode == TargetingMode;
    if (stance || mode == AttackMode) {
        pad->m_trigger &= ~ContextButton;
    }
    if (mode == AttackMode && square) {
        // Translate the combo edge only while the stock attack callback can
        // see it. The callback still owns the swing progress check.
        pad->m_trigger |= ContextButton;
        pad->m_press |= ReadyButton;
    }
    dispatchPad(pc, pad);

    pad->m_press = press;
    pad->m_trigger = trigger;
    pad->m_x = x;
    pad->m_y = y;
    pad->m_mag = magnitude;
    pad->m_change = change;

    if (!pc->m_actor || !canStartAttack(mode)) {
        return;
    }

    const int nextMode = pc->m_unk00;
    if (!canStartAttack(nextMode) && nextMode != ResetMode) {
        return;
    }
    if (cross && (stance || nextMode == TargetingMode)) {
        // Use the same contextual item lookup as the stock wait pad callback.
        func_0011B07C(pc);
        if (pc->m_unk00 != nextMode) {
            return;
        }
    }
    if (!square || pc->m_unk54 == 1 || pc->m_unk54 == 2 ||
        pc->m_unk54 == 3 || pc->m_unkE4 >= 3 || func_0011C520(pc) <= 0) {
        return;
    }

    if (nextMode != TargetingMode) {
        pc->m_unkF4 = -1;
        pc->m_unkDC = pc->m_unk21C + 1;
        func_0011DD40(pc);
        __real_func_0011C1E8(pc, TargetingMode, 0, 0);
        pc->m_unk08 = 0;
    }
    selectingAttackTarget = true;
    func_0012CB50(pc);
    selectingAttackTarget = false;
}
