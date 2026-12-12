// g++ -std=c++98 tests/pause_settings.cpp -o /tmp/pause-test && /tmp/pause-test
#include <cassert>
#include <cstring>
#include <new>

#define INVENTORY_CODE
enum { BEDPAD_BIT_TRIANGLE = 12 };
struct BedPad { unsigned m_trigger, m_press; };
struct MnuItem { int m_open, m_active, m_unk58, m_scene, m_winId, m_param, cursor; };
struct MnuOpt { int m_scene, m_winId; };
static int windowId, opens, updates, draws, closes, destroys, result;
static bool resources;
static int optionWindow(const MnuItem &) { return windowId; }
static bool optionResourcesReady(const MnuItem &) { return resources; }
static void func_001AB474(MnuOpt *p) { new (p) MnuOpt; }
static void func_001AB598(MnuOpt *p, int param)
{
    assert(p->m_scene == 7 && p->m_winId == 2 && param == 9);
    ++opens;
}
static int func_001AB66C(MnuOpt *, const BedPad *pad)
{
    assert(pad);
    ++updates;
    return result;
}
static void func_001AB680(MnuOpt *, int context) { assert(context == 12); ++draws; }
static void func_001AB5E4(MnuOpt *) { ++closes; }
static void func_001AB4E0(MnuOpt *p, int flags)
{
    assert(flags == 2 && closes == destroys + 1);
    p->~MnuOpt();
    ++destroys;
}

#include "../src/mnu/pausesettings.h"

int main()
{
    MnuItem bag = {1, 1, 0, 7, 1, 9, 42};
    MnuItem original = bag;
    BagOptions state = {};
    const unsigned triangle = 1 << BEDPAD_BIT_TRIANGLE;
    BedPad pad = {triangle, triangle};
    resources = true;
    for (int id = -1; id <= 4; ++id) {
        if (id == 0 || id == 2 || id == 3) continue;
        windowId = id;
        assert(updateOptions(state, &bag, &pad));
        assert(!state.owner && !opens);
    }
    windowId = 2;
    resources = false;
    assert(updateOptions(state, &bag, &pad));
    assert(!state.owner && !opens && !renderOptions(state, &bag, 12));
    resources = true;
    bag.m_open = 0;
    assert(!updateOptions(state, &bag, &pad));
    bag = original;
    bag.m_active = 0;
    assert(!updateOptions(state, &bag, &pad));
    bag = original;
    bag.m_unk58 = 1;
    assert(!updateOptions(state, &bag, &pad));
    bag = original;
    pad.m_trigger = 0;
    assert(!updateOptions(state, &bag, &pad));
    pad.m_trigger = triangle | 1;
    assert(!updateOptions(state, &bag, &pad));
    pad.m_trigger = triangle;
    assert(updateOptions(state, &bag, &pad));
    assert(opens == 1 && !updates);
    assert(!renderOptions(state, &original, 12));
    assert(renderOptions(state, &bag, 12) && draws == 1);
    assert(updateOptions(state, &bag, 0));
    assert(updateOptions(state, &bag, &pad) && updates == 1 && !closes);
    result = -1;
    assert(updateOptions(state, &bag, &pad));
    assert(closes == 1 && destroys == 1 && !renderOptions(state, &bag, 12));
    pad.m_trigger = 0;
    assert(updateOptions(state, &bag, &pad));
    pad.m_press = 0;
    assert(!updateOptions(state, &bag, &pad));
    assert(!std::memcmp(&bag, &original, sizeof bag));
    pad.m_trigger = triangle;
    assert(updateOptions(state, &bag, &pad));
    closeOptions(state);
    closeOptions(state);
    assert(opens == 2 && closes == 2 && destroys == 2 && !state.owner);
}
