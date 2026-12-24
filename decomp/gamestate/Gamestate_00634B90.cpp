// Start-up construction of the last gameplay counters, and the script event each counter fires.
// The other counters and the counter code itself are in SaveProfile_t_GetWidescreen_00404BFC.cpp.
#include "mh2/types.h"
#include "mh2/classes/ShuffleCounter_t.h"

constexpr int32_t kCounterEvent = 0x68;      // event id every counter starts with

extern "C" {
extern int32_t g_0077B3F0;                   // cleared by ResetAll, counted up by StartLevel (005B3680)
extern ShuffleCounter_t g_0077B418;
extern ShuffleCounter_t g_KillCounter_0077B434;
extern ShuffleCounter_t g_EventCounter_0077B46C;
extern ShuffleCounter_t g_TimeCounter_0077B488;
extern ShuffleCounter_t g_ExecutionCounter_0077B4A4;
extern ShuffleCounter_t g_ViolenceCounter_0077B4C0;

// @abi 0x005B3090 void(ecx)
void ShuffleCounter_t_Ctor_005B3090(ShuffleCounter_t* self);
}

static void ConstructCounter(ShuffleCounter_t* self)
{
    self->eventId = kCounterEvent;
    ShuffleCounter_t_Ctor_005B3090(self);
}

// @fn 0x00634B90 void()
extern "C" void StaticInitTimeCounter_00634B90()
{
    ConstructCounter(&g_TimeCounter_0077B488);
}

// @fn 0x00634BA0 void()
extern "C" void StaticInitEventCounter_00634BA0()
{
    ConstructCounter(&g_EventCounter_0077B46C);
}

// @fn 0x00634BB0 void()
extern "C" void StaticInitViolenceCounter_00634BB0()
{
    ConstructCounter(&g_ViolenceCounter_0077B4C0);
}

// Gives five of the counters their own script event; the violence counter and the one at
// 0077B450 keep the default. In the original this is the constructor of an empty object at
// 0077B416, which it never touches.
// @fn 0x00634BC0 void()
extern "C" void StaticInitShuffleCounterEventIds_00634BC0()
{
    g_0077B3F0 = 0;
    g_ExecutionCounter_0077B4A4.eventId = 0x3D;
    g_EventCounter_0077B46C.eventId = 0x45;
    g_KillCounter_0077B434.eventId = 0x48;
    g_TimeCounter_0077B488.eventId = 0x49;
    g_0077B418.eventId = 0x4A;
}
