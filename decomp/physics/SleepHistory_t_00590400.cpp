// The average speeds at which a rigid body recently hit things, taken from its ring of collisions
// (SleepHistory_t). SleepHistory_t_PositionsStable_005902D0.cpp uses them to decide whether the body has come to rest.
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CollisionSample_t.h"
#include "mh2/classes/SleepHistory_t.h"

enum {
    HISTORY_SIZE = 50,  // the ring is filled from the last entry down to the first
};

struct CollisionEntry {
    CollisionSample_t sample;
    uint8_t used;
    uint8_t pad[3];
};
MH2_SIZE(CollisionEntry, 0x20);

extern "C" {
// @abi 0x0058FD80 eax(ecx)
int32_t SleepHistory_t_CountSamples_0058FD80(SleepHistory_t* self);
}

// The collision recorded `age` samples before the newest one, or null if that entry is unused.
static const CollisionSample_t* SampleByAge(const SleepHistory_t* history, int32_t age)
{
    const CollisionEntry* entries = &AT(const CollisionEntry, history, 4);
    int32_t index = history->head + 1 + age;
    if (index >= HISTORY_SIZE) {
        index %= HISTORY_SIZE;
    }
    return entries[index].used != 0 ? &entries[index].sample : nullptr;
}

// Really the average squared speed and squared angular speed at the collisions after `since`.
// Without any such collision both results are 0/0 (NaN), as in the original.
// @fn 0x00590400 void(ecx,s0,s1,s2)
extern "C" void SleepHistory_t_AverageImpulses_00590400(SleepHistory_t* self, float since, float* speedSq,
                                                        float* angularSpeedSq)
{
    *angularSpeedSq = 0.0f;
    *speedSq = 0.0f;

    int32_t used = 0;
    int32_t count = SleepHistory_t_CountSamples_0058FD80(self);
    for (int32_t age = 0; age < count; age++) {
        const CollisionSample_t* sample = SampleByAge(self, age);  // not checked for null, as in the original
        if (!(sample->time > since)) {
            break;
        }
        *speedSq += sample->speedSq;
        *angularSpeedSq += sample->angularSpeedSq;
        used++;
    }

    float divisor = (float)used;
    *speedSq /= divisor;
    *angularSpeedSq /= divisor;
}
