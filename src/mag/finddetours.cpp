// Optional Find diversion. Only lend the controller a different scent list
// while stock Find code is running. Never change the menu/save assignment.
#include "game/gamman.h"
#include "game/gamtrg.h"
#include "mag/maglifebwn.h"

#define FIND_CODE __attribute__((section(".ror_find_detours.text")))

extern "C" {
int __real_func_0012B65C(MagLifeBwnCtrl *);
void __real_MagLifeBwnCtrl__vfunc_02(MagLifeBwnCtrl *);
ObjStat *__real_utlFindNearest__FP7UtlFindPfi(UtlFind *, float *, int);
void func_0012A56C(MagLifeBwnCtrl *, int, int, int);
int func_0010344C(int);
}

enum { Find = 4, FindEnd = 5, Timeout = 900 };
struct FindLeg {
    MagLifeBwnCtrl *ctrl;
    MagLifeBwn *brown;
    int key;
    int oid;
    int area;
    int ticks;
    bool used;
    bool diverting;
    bool searching;
    UtlFind original;
    UtlFind food;
};

static FindLeg leg __attribute__((section(".ror_find_detours.data"))) = {};

static inline bool isFood(int uid)
{
    return uid >= 0xA00 + 70 && uid <= 0xA00 + 77;
}

static inline bool eligible(MagLifeBwnCtrl *ctrl)
{
    return ctrl->m_bwn && ctrl->m_bwn->m_actor && ctrl->m_bwn->m_unkCB8 < 4 &&
           ctrl->m_unk6C == 0 && ctrl->m_unk44 == leg.key &&
           D_007812C0.getFindTargetItem() == leg.key;
}

// A UID alone cannot pin a particular copy. Skip duplicates even across
// areas, and let the original selector enforce its smell range.
static FIND_CODE ObjStat *localFood(float *pos, int area)
{
    GamList<ObjStat *> *list = D_007812C0.getVFchrListPtr();
    unsigned int seen = 0, local = 0;
    for (GamList<ObjStat *>::iterator it = list->begin(); it != list->end(); it++) {
        int uid = (*it)->getUID();
        if (!isFood(uid)) continue;
        unsigned int bit = 1U << (uid - 0xA00 - 70);
        if (seen & bit) local &= ~bit;
        else if (utlFindGetArea(*it) == area) local |= bit;
        seen |= bit;
    }
    for (int i = 0; i < 8; ++i) {
        if (!(local & (1U << i))) continue;
        leg.food.m_num = 1;
        leg.food.m_uid[0] = 0xA00 + 70 + i;
        leg.food.m_unk14 = leg.original.m_unk14;
        ObjStat *obj = __real_utlFindNearest__FP7UtlFindPfi(&leg.food, pos, area);
        if (obj && utlFindGetArea(obj) == area && func_0010344C(obj->getOID())) return obj;
    }
    return 0;
}

extern "C" FIND_CODE ObjStat *__wrap_utlFindNearest__FP7UtlFindPfi(
    UtlFind *find, float *pos, int area)
{
    ObjStat *target = __real_utlFindNearest__FP7UtlFindPfi(find, pos, area);
    if (!leg.searching || find != &leg.ctrl->m_find || !pos || area < 0 ||
        leg.ctrl->m_unk00 != Find) return target;
    if (leg.diverting) {
        if (area != leg.area || !target || target->getOID() != leg.oid)
            leg.ticks = Timeout;
    } else if (!leg.used && target && eligible(leg.ctrl)) {
        ObjStat *food = localFood(pos, area);
        if (food) {
            leg.used = leg.diverting = true;
            leg.oid = food->getOID();
            leg.area = area;
            leg.ticks = 0;
            *find = leg.food;
            return food;
        }
    }
    return target;
}

extern "C" FIND_CODE int __wrap_func_0012B65C(MagLifeBwnCtrl *ctrl)
{
    leg.ctrl = 0;
    leg.key = ctrl->m_unk44;
    if (leg.key <= 0 || leg.key == 0xA00 || isFood(leg.key) || !eligible(ctrl) ||
        !utlFindIsSet(&ctrl->m_find))
        return __real_func_0012B65C(ctrl);

    leg.ctrl = ctrl;
    leg.brown = ctrl->m_bwn;
    leg.used = leg.diverting = false;
    leg.original = ctrl->m_find;
    leg.searching = true;
    int result = __real_func_0012B65C(ctrl);
    leg.searching = false;
    if (leg.diverting) ctrl->m_find = leg.original;
    if (!result || ctrl->m_unk00 != Find) leg.ctrl = 0;
    return result;
}

extern "C" FIND_CODE void __wrap_MagLifeBwnCtrl__vfunc_02(MagLifeBwnCtrl *ctrl)
{
    if (ctrl != leg.ctrl || ctrl->m_bwn != leg.brown || !eligible(ctrl) ||
        (ctrl->m_unk00 != Find && !(leg.diverting && ctrl->m_unk00 == FindEnd &&
                                      ctrl->m_unk64 == leg.oid))) {
        if (ctrl == leg.ctrl) leg.ctrl = 0;
        __real_MagLifeBwnCtrl__vfunc_02(ctrl);
        return;
    }

    leg.original = ctrl->m_find;
    if (leg.diverting && (++leg.ticks >= Timeout || !func_0010344C(leg.oid))) {
        // Re-enter through the stock transition guard, including when the
        // mode is still Find. A blocked transition can retry next tick.
        func_0012A56C(ctrl, Find, 0, 1);
        if (ctrl->m_unk00 == Find && ctrl->m_unk84 == 0) leg.diverting = false;
    }
    if (leg.diverting) ctrl->m_find = leg.food;
    leg.searching = true;
    __real_MagLifeBwnCtrl__vfunc_02(ctrl);
    leg.searching = false;
    if (leg.diverting) ctrl->m_find = leg.original;
    if (ctrl->m_unk00 != Find && ctrl->m_unk00 != FindEnd) leg.ctrl = 0;
}
