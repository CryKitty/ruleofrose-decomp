// Optional bag menu overlay linked outside the original game sections.
#include "game/gamman.h"
#include "mag/magsystem.h"
#include "unk/001A6830.h"

extern "C" {
void __real_func_001B099C(MnuItem *);
void func_001AF44C(MnuItem *, int);
void func_001AF5E0(MnuItem *);
}

#define INVENTORY_CODE __attribute__((section(".ror_inventory.text")))

#ifdef ROR_PAUSE_SETTINGS
extern "C" {
void func_001AB474(MnuOpt *);
void func_001AB4E0(MnuOpt *, int);
void func_001AB598(MnuOpt *, int);
int func_001AB66C(MnuOpt *, const BedPad *);
void func_001AB680(MnuOpt *, int);
void func_001AB5E4(MnuOpt *);
void __real_func_001AED08(MnuItem *, int);
void __real_func_001AE9F4(MnuItem *, int);
}

// The original options driver has no recovered window allocation contract.
// No slot is reserved for both message windows across the child's lifetime.
// A currently empty slot alone cannot guarantee exclusive use.
static INVENTORY_CODE int optionWindow(const MnuItem &)
{
    return -1;
}

// AB598 ignores sprite allocation failure. The option texture list, peak
// occupancy and release sequence are unverified alongside mnuitem.rpk.
// Keep admission closed until the full allocation can be guaranteed.
static INVENTORY_CODE bool optionResourcesReady(const MnuItem &)
{
    return false;
}

#include "mnu/pausesettings.h"
static BagOptions options __attribute__((section(".ror_inventory.data"), aligned(16))) = {};

extern "C" INVENTORY_CODE void __wrap_func_001AED08(MnuItem *menu, int context)
{
    if (!renderOptions(options, menu, context))
        __real_func_001AED08(menu, context);
}

// The bag destructor calls its close routine in the same translation unit,
// so wrapping the inner call alone would miss teardown.
extern "C" INVENTORY_CODE void __wrap_func_001AE9F4(MnuItem *menu, int flags)
{
    if (options.owner == menu)
        closeOptions(options);
    __real_func_001AE9F4(menu, flags);
}
#endif

#ifndef ROR_NO_BAG_SORT
static INVENTORY_CODE bool sortBag(GamMan &game)
{
    const unsigned short emptyUid = 0xA00;
    GamItemHave *bag = game.getItemHavePtr();
    GamItem *begin = bag->m_begin;
    GamItem *end = bag->m_end;
    if (begin == end) {
        return false;
    }

    bool changed = false;
    // Stable by item UID, with the game's empty slots at the end.
    for (GamItem *item = begin + 1; item < end; ++item) {
        if (item->m_uid == emptyUid) {
            continue;
        }
        GamItem *slot = item;
        while (slot > begin) {
            GamItem *previous = slot - 1;
            if (previous->m_uid != emptyUid && previous->m_uid <= slot->m_uid) {
                break;
            }
            GamItem entry = *slot;
            *slot = *previous;
            *previous = entry;

            // The ammo counter retains a pointer to a particular bag entry.
            if (game.m_unk1D204 == slot) {
                game.m_unk1D204 = previous;
            } else if (game.m_unk1D204 == previous) {
                game.m_unk1D204 = slot;
            }
            slot = previous;
            changed = true;
        }
    }
    return changed;
}

#endif

extern "C" INVENTORY_CODE void __wrap_func_001B099C(MnuItem *menu)
{
    MagSystem *system = MagSystem::m_current_system;
    const BedPad *pad = system ? system->getPad(0) : 0;
#ifdef ROR_PAUSE_SETTINGS
    if (updateOptions(options, menu, pad))
        return;
#endif
#ifdef ROR_NO_BAG_SORT
    __real_func_001B099C(menu);
#else
    int step = menu->m_unk54;
    bool sort = menu->m_open && menu->m_active && menu->m_unk58 == 0 &&
                pad && pad->m_trigger == (1 << BEDPAD_BIT_SELECT);
    __real_func_001B099C(menu);
    if (sort && menu->m_open && menu->m_active && menu->m_unk58 == 0 &&
        menu->m_unk54 == step && sortBag(D_007812C0)) {
        func_001AF44C(menu, 0);
        func_001AF5E0(menu);
    }
#endif
}
