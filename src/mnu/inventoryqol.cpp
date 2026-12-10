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

extern "C" INVENTORY_CODE void __wrap_func_001B099C(MnuItem *menu)
{
    MagSystem *system = MagSystem::m_current_system;
    const BedPad *pad = system ? system->getPad(0) : 0;
    int step = menu->m_unk54;
    bool sort = menu->m_open && menu->m_active && menu->m_unk58 == 0 &&
                pad && pad->m_trigger == (1 << BEDPAD_BIT_SELECT);
    __real_func_001B099C(menu);
    if (sort && menu->m_open && menu->m_active && menu->m_unk58 == 0 &&
        menu->m_unk54 == step && sortBag(D_007812C0)) {
        func_001AF44C(menu, 0);
        func_001AF5E0(menu);
    }
}
