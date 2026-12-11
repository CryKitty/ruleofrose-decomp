// Optional reach tuning for Jennifer's attacks.
#include "mag/maglifepc.h"

#define REACH_CODE __attribute__((section(".ror_reach.text")))

static const int MeleeKind = 2;
static const float StockMeleeRadius = 800.0f;
static const float MeleeRadius = 1200.0f;
static const float WeaponNodeRadiusScale = 1.5f;

// The collector uses the same list layout for Jennifer and Brown.
struct PcTargetList;

struct WeaponNodeSphere {
    float x, y, z;
    float radius;
};

extern "C" {
int __real_func_0010376C(PcTargetList *, DogVector *, float, int, int, float);
void __real_func_0012BC98(MagLifePC *, WeaponNodeSphere *);
}

extern "C" REACH_CODE int __wrap_func_0010376C(
    PcTargetList *list, DogVector *position, float yaw, int mode, int kind, float radius)
{
    if (kind == MeleeKind && radius == StockMeleeRadius) {
        radius = MeleeRadius;
    }
    return __real_func_0010376C(list, position, yaw, mode, kind, radius);
}

extern "C" REACH_CODE void __wrap_func_0012BC98(MagLifePC *pc, WeaponNodeSphere *out)
{
    // Capture the stock early-out condition before calling the writer.
    const bool writesSphere = pc->m_unk1B0 < 0;
    __real_func_0012BC98(pc, out);
    if (writesSphere) {
        out->radius *= WeaponNodeRadiusScale;
    }
}
