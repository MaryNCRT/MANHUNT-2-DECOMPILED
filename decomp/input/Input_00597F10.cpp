// Small input checks and the start-up constructors of the pad manager and four flag records.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/PadState_t.h"

// Seven flags and two floats. Four exist; no other use of them is known.
struct InputFlagRecord {
    uint8_t flags[7];
    uint8_t pad_7;
    float values[2];
};
MH2_OFFSET(InputFlagRecord, values, 0x8);
MH2_SIZE(InputFlagRecord, 0x10);

extern "C" {
// @abi 0x0056E370 eax(ecx)
PadState_t* PadState_t_Ctor_0056E370(PadState_t* self);
// @abi 0x0053E0C0 eax()
word_t IsScopeOverlayShown_0053E0C0();
void StaticDtorPadManager_00636A00();

extern int32_t g_InputEnabled_006B17C4;        // set to 1 when the frontend is left
extern uint32_t g_MouseButtons_0076BE6C;       // mouse button bits
extern PadState_t g_006AAE04;     // first pad state inside the CPad
extern PadState_t g_006ADD00;     // second pad state inside the CPad
extern InputFlagRecord g_0076BB2C;
extern InputFlagRecord g_0076BB3C;
extern InputFlagRecord g_0076BB4C;
extern InputFlagRecord g_0076BB5C;
}

// The record's constructor (0056E340), which the four initialisers below jump to.
static void ClearInputFlagRecord(InputFlagRecord& record)
{
    record.values[0] = 0.0f;
    record.values[1] = 0.0f;
    for (uint8_t& flag : record.flags)
        flag = 0;
}

// Returns bit 0x100 of the mouse buttons (not 0/1), or 0 while 006B17C4 is 0 (still in the frontend (?)).
// @fn 0x00597F10 eax()
extern "C" uint32_t IsButton100Down_00597F10()
{
    if (g_InputEnabled_006B17C4 == 0)
        return 0;
    return g_MouseButtons_0076BE6C & 0x100;
}

// True when the scope overlay flag is exactly 1.
// @fn 0x00598150 eax()
extern "C" int32_t IsScopeOverlayActive_00598150()
{
    return IsScopeOverlayShown_0053E0C0() == 1;
}

// Constructs the two pad states of the global pad manager and registers its destructor.
// @fn 0x00634650 void()
extern "C" void StaticInitPadManager_00634650()
{
    PadState_t_Ctor_0056E370(&g_006AAE04);
    PadState_t_Ctor_0056E370(&g_006ADD00);
    atexit(StaticDtorPadManager_00636A00);
}

// @fn 0x00634670 void()
extern "C" void StaticInitInputFlags_00634670()
{
    ClearInputFlagRecord(g_0076BB3C);
}

// @fn 0x00634680 void()
extern "C" void StaticInitInputFlags_00634680()
{
    ClearInputFlagRecord(g_0076BB5C);
}

// @fn 0x00634690 void()
extern "C" void StaticInitInputFlags_00634690()
{
    ClearInputFlagRecord(g_0076BB4C);
}

// @fn 0x006346A0 void()
extern "C" void StaticInitInputFlags_006346A0()
{
    ClearInputFlagRecord(g_0076BB2C);
}
