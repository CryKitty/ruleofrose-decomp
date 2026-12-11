// Optional Jennifer locomotion tuning linked outside the stock game sections.
#include "mag/magsystem.h"

#define LOCOMOTION_CODE __attribute__((section(".ror_locomotion.text")))
#ifdef ROR_SMOOTH_STEPS
extern "C" void smoothStepsMove(MagLifePC *, DogVector *, float, float);
#else
extern "C" void __real_func_0011EE00(MagLifePC *, DogVector *, float, float);
#endif

// Forward movement to smooth steps or the stock collision handler.
extern "C" LOCOMOTION_CODE void __wrap_func_0011EE00(
    MagLifePC *pc, DogVector *move, float rotation, float turn)
{
#ifdef ROR_SMOOTH_STEPS
    smoothStepsMove(pc, move, rotation, turn);
#else
    __real_func_0011EE00(pc, move, rotation, turn);
#endif
}
