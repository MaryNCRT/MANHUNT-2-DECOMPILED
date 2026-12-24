// The decision that a rigid body has come to rest, taken from its rings of recent collisions
// and positions (SleepHistory_t). The rings themselves are kept in CCharacterPhysics_ApplyForces_0058E7D0.cpp.
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/PositionHistory_t.h"
#include "mh2/classes/SleepHistory_t.h"

enum {
    HISTORY_SIZE = 50,  // both rings are filled from the last entry down to the first
    MIN_RECENT_COLLISIONS = 16,
    MIN_STABLE_POSITIONS = 20,
};

struct PositionEntry {
    Vec4 position;
    uint8_t used;
    uint8_t pad[3];
};
MH2_SIZE(PositionEntry, 0x14);

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;

// @abi 0x0058FDC0 void(ecx,s0)
void PositionHistory_t_Add_0058FDC0(PositionHistory_t* self, const Vec4* position);
// @abi 0x0058FE10 eax(ecx)
int32_t PositionHistory_t_Count_0058FE10(PositionHistory_t* self);
// @abi 0x0058FEF0 eax(ecx,s0)
int32_t SleepHistory_t_CountSince_0058FEF0(SleepHistory_t* self, float time);
// Really the average position of the collisions after `since`; returns `out`.
// @abi 0x00590100 eax(ecx,s0,s1)
Vec4* SleepHistory_t_AverageNormal_00590100(SleepHistory_t* self, Vec4* out, float since);
// @abi 0x00590200 al(ecx,s0,s1,s2)
bool SleepHistory_t_AllWithinDistance_00590200(SleepHistory_t* self, float since, const Vec4* centre, float distance);
// Really the average squared speeds at the collisions after `since`.
// @abi 0x00590400 void(ecx,s0,s1,s2)
void SleepHistory_t_AverageImpulses_00590400(SleepHistory_t* self, float since, float* speedSq, float* angularSpeedSq);
// @abi 0x00590640 void(ecx)
void SleepHistory_t_Clear_00590640(SleepHistory_t* self);
}

// The position added `age` steps before the newest one, or null if that entry is unused.
static const Vec4* PositionByAge(const PositionHistory_t* history, int32_t age)
{
    const PositionEntry* entries = &AT(const PositionEntry, history, 4);
    int32_t index = history->head + 1 + age;
    if (index >= HISTORY_SIZE) {
        index %= HISTORY_SIZE;
    }
    return entries[index].used != 0 ? &entries[index].position : nullptr;
}

// Whether at least `minimum` positions (and never fewer than two) are recorded, all of them
// within 0.1 of the newest one on every axis.
// @fn 0x005902D0 al(ecx,s0)
extern "C" bool SleepHistory_t_PositionsStable_005902D0(SleepHistory_t* self, int32_t minimum)
{
    PositionHistory_t* history = self->positions;
    int32_t count = PositionHistory_t_Count_0058FE10(history);
    if (count <= 1 || count < minimum) {
        return false;
    }

    float newestX = 0.0f;
    float newestY = 0.0f;
    float newestZ = 0.0f;
    for (int32_t age = 0; age < count; age++) {
        const Vec4* position = PositionByAge(history, age);  // not checked for null, as in the original
        if (age == 0) {
            newestX = position->x;
            newestY = position->y;
            newestZ = position->z;
            continue;
        }
        if (fabs((float)(newestX - position->x)) > 0.1f) {
            return false;
        }
        if (fabs((float)(newestY - position->y)) > 0.1f) {
            return false;
        }
        if (fabs((float)(newestZ - position->z)) > 0.1f) {
            return false;
        }
    }
    return true;
}

// Looks at the collisions of the last half second. The body rests if they were slow on average,
// or if there were many of them close together with little spin, or if their average position has
// hardly changed over the last calls. Both rings are emptied once it rests.
// @fn 0x00590690 al(ecx)
extern "C" bool SleepHistory_t_IsAtRest_00590690(SleepHistory_t* self)
{
    float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    float since = (float)((double)now - 0.5);

    float speedSq;
    float angularSpeedSq;
    SleepHistory_t_AverageImpulses_00590400(self, since, &speedSq, &angularSpeedSq);

    // Without any collision the averages are 0/0; this comparison is then false.
    if (!((double)speedSq + angularSpeedSq < 0.6f)) {
        if (SleepHistory_t_CountSince_0058FEF0(self, since) < MIN_RECENT_COLLISIONS) {
            return false;
        }

        Vec4 average;
        SleepHistory_t_AverageNormal_00590100(self, &average, since);
        bool closeTogether = SleepHistory_t_AllWithinDistance_00590200(self, since, &average, 0.1f);
        if (!closeTogether || !(angularSpeedSq < 0.3f)) {
            PositionHistory_t_Add_0058FDC0(self->positions, &average);
            if (!SleepHistory_t_PositionsStable_005902D0(self, MIN_STABLE_POSITIONS)) {
                return false;
            }
        }
    }

    SleepHistory_t_Clear_00590640(self);
    return true;
}
