// Optional gameplay healing shortcut linked outside the stock game sections.
#include "game/gamman.h"
#include "mag/magsystem.h"

#define SMART_HEAL_CODE __attribute__((section(".ror_smart_heal.text")))
#define SMART_HEAL_DATA __attribute__((section(".ror_smart_heal.data")))

static const unsigned short HealButton = 1U << BEDPAD_BIT_TRIANGLE;
static const unsigned int GameplaySubMode = 1;

struct HealingItem {
    unsigned short uid;
    unsigned short restore;
};

// Add verified stock item UIDs and LP values before the terminator.
// The checked-in sources omit the healing records, so no UID is enabled yet.
static const HealingItem HealingItems[] SMART_HEAL_DATA = {
    {0, 0},
};

extern MagSystem D_006E9840;

extern "C" {
void __real_MagLifePC__vfunc_16(MagLifePC *, BedPad *);
int func_0011C464(MagLifePC *);
void func_0011C494(MagLifePC *, int);
int func_0011C4C0(MagLifePC *);
void func_001C82F8(GamMan *, unsigned short, int);
int func_001C8AE8(GamMan *, unsigned short, int);
}

static SMART_HEAL_CODE void healFromBag(MagLifePC *pc)
{
    GamMan &game = D_007812C0;
    const int current = func_0011C464(pc);
    const int missing = func_0011C4C0(pc) - current;
    if (current <= 0 || missing <= 0) {
        return;
    }

    const HealingItem *best = 0;
    for (const HealingItem *item = HealingItems; item->uid; ++item) {
        // Pass zero to count the bag only. Stock distinguishes stacked and
        // non-stacked items when interpreting each slot's quantity.
        const int restore = item->restore;
        if (!restore || func_001C8AE8(&game, item->uid, 0) <= 0) {
            continue;
        }

        // Prefer any covering item, then minimize excess or maximize the
        // partial restore. Equal restores keep the earlier table entry.
        if (!best || (best->restore < missing
                      ? restore > best->restore
                      : restore >= missing && restore < best->restore)) {
            best = item;
        }
    }

    if (best) {
        const int gain = best->restore < missing ? best->restore : missing;
        func_0011C494(pc, current + gain);
        // Spend one only once the stock setter has applied the LP gain.
        if (func_0011C464(pc) > current) {
            func_001C82F8(&game, best->uid, 1);
        }
    }
}

extern "C" SMART_HEAL_CODE void __wrap_MagLifePC__vfunc_16(MagLifePC *pc, BedPad *pad)
{
    const MagScene &scene = D_006E9840.m_scene;
    const unsigned short trigger = pad->m_trigger;
    const unsigned int mode = *reinterpret_cast<const unsigned int *>(&scene.m_sub_mode.m_cur);
    if (pc != &scene.m_pc || !pc->m_actor || mode != GameplaySubMode || !(trigger & HealButton)) {
        __real_MagLifePC__vfunc_16(pc, pad);
        return;
    }

    healFromBag(pc);
    // Suppress stock Find, including when controls is disabled. Controls
    // can still synthesize its own Find edge from simultaneous D-pad input.
    pad->m_trigger = trigger & ~HealButton;
    __real_MagLifePC__vfunc_16(pc, pad);
    pad->m_trigger = trigger;
}
