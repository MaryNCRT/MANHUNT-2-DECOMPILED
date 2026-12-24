// Small straight-line functions of the sound code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void AgeSnd_SetReverbParams_007D81E0(word_t, word_t, word_t, word_t);
void cSampleManager_ApplyReverbLevel_004C95F0();
void List_Destroy_004CFAF0(void*);
extern uint8_t g_00696F48[];
extern uint8_t g_00696F4C[];
extern uint8_t g_00696F50[];
extern uint8_t g_AdxStreams_006F9D88[];
extern uint8_t g_BufferedSounds_00704A3C[];
}
// @abi 0x007D81E0 void(s0,s1,s2,s3)
// @abi 0x004C95F0 void()
// @abi 0x004CFAF0 void(ecx)

// @fn 0x004CA4E0 void()
extern "C" void cSampleManager_ApplyReverbPreset_004CA4E0()
{
    AgeSnd_SetReverbParams_007D81E0(0, AT(word_t, g_00696F48, 0), AT(word_t, g_00696F4C, 0), AT(word_t, g_00696F50, 0));
    AgeSnd_SetReverbParams_007D81E0(1, AT(word_t, g_00696F48, 0), AT(word_t, g_00696F4C, 0), AT(word_t, g_00696F50, 0));
    cSampleManager_ApplyReverbLevel_004C95F0();
}

// @fn 0x00635B00 void()
extern "C" void StaticDtorAdxStreamList_00635B00()
{
    List_Destroy_004CFAF0(g_AdxStreams_006F9D88);
}

// @fn 0x00635B10 void()
extern "C" void Sub_00635B10() {}

// @fn 0x00635B40 void()
extern "C" void Sub_00635B40() {}

// @fn 0x00635B50 void()
extern "C" void StaticDtorOneShotPositions_00635B50() {}

// @fn 0x00635B60 void()
extern "C" void StaticDtorChannelPositions_00635B60() {}

// @fn 0x00635B70 void()
extern "C" void StaticDtorBufferedSoundList_00635B70()
{
    List_Destroy_004CFAF0(g_BufferedSounds_00704A3C);
}

// @fn 0x00635BB0 void()
extern "C" void Sub_00635BB0() {}

// @fn 0x00635BC0 void()
extern "C" void Sub_00635BC0() {}

// @fn 0x00635BD0 void()
extern "C" void Sub_00635BD0() {}
