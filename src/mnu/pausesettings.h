#ifndef ROR_PAUSE_SETTINGS_H
#define ROR_PAUSE_SETTINGS_H

// Overlay storage preserves the original MnuItem layout. Only the owning
// bag may update, render or release this child.
struct BagOptions {
    MnuItem *owner;
    MnuOpt *child;
    // Use the game's explicit constructor/destructor, never a static
    // initializer (the overlay is outside the original startup tables).
    unsigned char storage[sizeof(MnuOpt)] __attribute__((aligned(16)));
};

static INVENTORY_CODE void closeOptions(BagOptions &state)
{
    if (state.child) {
        func_001AB5E4(state.child);
        func_001AB4E0(state.child, 2);
        state.child = 0;
    }
    state.owner = 0;
}

static INVENTORY_CODE bool updateOptions(BagOptions &state, MnuItem *bag, const BedPad *pad)
{
    if (state.owner && state.owner != bag)
        return false;
    if (!bag->m_open || !bag->m_active || bag->m_unk58 != 0) {
        if (state.owner)
            closeOptions(state);
        return false;
    }
    if (state.owner && !state.child) {
        if (!pad || pad->m_press || pad->m_trigger)
            return true;
        state.owner = 0;
        return false;
    }
    if (state.owner) {
        if (pad && func_001AB66C(state.child, pad)) {
            closeOptions(state);
            state.owner = bag; // Swallow the exit button until release.
        }
        return true;
    }
    if (!pad || pad->m_trigger != (1 << BEDPAD_BIT_TRIANGLE))
        return false;

    // Consume the opening edge even if admission fails. Never probe by
    // opening first: cleanup itself can delete the bag's scene window.
    int window = optionWindow(*bag);
    if (window < 0 || window >= 4 || window == bag->m_winId ||
        !optionResourcesReady(*bag)) {
        return true;
    }
    state.owner = bag;
    state.child = (MnuOpt *)state.storage;
    func_001AB474(state.child);
    state.child->m_scene = bag->m_scene;
    state.child->m_winId = window;
    func_001AB598(state.child, bag->m_param);
    return true;
}

static INVENTORY_CODE bool renderOptions(BagOptions &state, MnuItem *bag, int context)
{
    if (state.owner != bag || !state.child)
        return false;
    func_001AB680(state.child, context);
    return true;
}
#endif
