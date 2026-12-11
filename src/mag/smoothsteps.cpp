// Optional ground-height easing for Jennifer's Walk2D and Run2D.
#include "mag/magsystem.h"

#define STEP_CODE __attribute__((section(".ror_smooth_steps.text")))
#define STEP_DATA __attribute__((section(".ror_smooth_steps.data")))

static const float MinStep = 4.0f;
static const float MaxStep = 24.0f; // Near the stock 20-unit movement-probe margin.
static const float LevelTolerance = 0.25f;
static const float FloorTolerance = 1.0f;
static const float FlatNormalY = 0.999f;
static const float Blend = 0.35f;
static const float MaxYPerFrame = 2.5f;
static const float SettleDistance = 1.0f;

extern MagSystem D_006E9840;

extern "C" void __real_func_0011EE00(MagLifePC *, DogVector *, float, float);
extern "C" float func_00133454(MagScene *, DogModelHit *, DogVector *, DogVector *, int);

struct StepState {
    DogActor *actor;
    MagLifePCMode *mode;
    unsigned int frame;
    float x;
    float z;
    float stockY;
    float appliedY;
};

static StepState step STEP_DATA = {0, 0, 0, 0, 0, 0, 0};

static inline float magnitude(float value)
{
    return value < 0.0f ? -value : value;
}

static STEP_CODE bool onFlatFloor(MagScene *scene, const DogVector &pos)
{
    DogVector start(pos.m_x, pos.m_y - FloorTolerance, pos.m_z, 1.0f);
    DogVector down(0.0f, 2.0f * FloorTolerance, 0.0f, 1.0f);
    DogModelHit hit;
    hit.m_node = -1;
    hit.m_normal.m_y = 0.0f;
    const float contact = func_00133454(scene, &hit, &start, &down, -1);
    return contact >= 0.0f && contact <= 1.0f && magnitude(hit.m_normal.m_y) >= FlatNormalY;
}

extern "C" STEP_CODE void smoothStepsMove(MagLifePC *pc, DogVector *move, float height, float turn)
{
    if (pc != &D_006E9840.m_scene.m_pc) {
        __real_func_0011EE00(pc, move, height, turn);
        return;
    }

    DogActor *actor = pc->m_actor;
    MagLifePCMode *mode = pc->m_unk134;
    if (!actor || (mode != &pc->m_mode_walk2d && mode != &pc->m_mode_run2d) ||
        !(pc->m_unk104 > 0.0f) || pc->m_unkDC != 0) {
        step.actor = 0;
        __real_func_0011EE00(pc, move, height, turn);
        return;
    }

    const unsigned int frame = D_006E9840.m_frame;
    DogVector &pos = actor->m_unk40;
    const bool continuing = step.actor == actor && step.mode == mode &&
        frame - step.frame <= 1 && pos.m_x == step.x && pos.m_z == step.z &&
        pos.m_y == step.appliedY;
    const float appliedY = pos.m_y;
    if (continuing) {
        // Feed collision the last stock height, so easing cannot change the
        // resolver's next floor selection or wall probe.
        pos.m_y = step.stockY;
        actor->m_unk90 = 1;
    }
    const DogVector before = pos;
    step.actor = 0;
    __real_func_0011EE00(pc, move, height, turn);
    if (pc->m_actor != actor || pc->m_unk134 != mode) {
        return;
    }

    const float stockChange = magnitude(pos.m_y - before.m_y);
    const bool newStep = stockChange >= MinStep &&
        (pos.m_x != before.m_x || pos.m_z != before.m_z);
    const bool sameTread = continuing && stockChange <= LevelTolerance;
    const float remaining = pos.m_y - appliedY;
    if ((!newStep && !sameTread) || stockChange > MaxStep ||
        magnitude(remaining) > MaxStep || magnitude(remaining) <= SettleDistance ||
        !onFlatFloor(pc->m_scene, before) || !onFlatFloor(pc->m_scene, pos)) {
        return;
    }

    float change = remaining * Blend;
    if (change > MaxYPerFrame) {
        change = MaxYPerFrame;
    } else if (change < -MaxYPerFrame) {
        change = -MaxYPerFrame;
    }

    step.actor = actor;
    step.mode = mode;
    step.frame = frame;
    step.x = pos.m_x;
    step.z = pos.m_z;
    step.stockY = pos.m_y;
    step.appliedY = appliedY + change;
    pos.m_y = step.appliedY;
    actor->m_unk90 = 1;
}
