// Small straight-line functions of the fx code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void StaticDtorEffectSecondList_00637200();
void StaticDtorEffectFirstList_00637210();
void StaticDtorDebrisList_006371F0();
void StaticDtorEffectTemplateList_00637220();
void String_t_String_t_005FDE50(void*, word_t);
void StaticDtorRainEffectName_00637230();
void StaticDtorLightConeConfigs_00637280();
void NullStub_004E1150();
void Texture_t_Destruct_005CA880(void*);
void String_t_Dtor_005FDB40(void*);
void StringHashMap_t_Dtor_005F96D0(void*);
extern uint8_t g_0066CDFC[];
extern uint8_t g_PlayerBackupTexture_0077E858[];
extern uint8_t g_RatModelName_00794A70[];
extern uint8_t g_RainFxName_0079684C[];
extern uint8_t g_LightCones_00796F90[];
}
// @abi 0x00637200 eax()
// @abi 0x00637210 eax()
// @abi 0x006371F0 eax()
// @abi 0x00637220 eax()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00637230 eax()
// @abi 0x00637280 void()
// @abi 0x004E1150 void()
// @abi 0x005CA880 void(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005F96D0 void(ecx)

// @fn 0x00635340 eax()
extern "C" word_t StaticInitEffectSecondList_00635340()
{
    word_t v1 = (word_t)atexit(StaticDtorEffectSecondList_00637200);
    return v1;
}

// @fn 0x00635350 eax()
extern "C" word_t StaticInitEffectFirstList_00635350()
{
    word_t v1 = (word_t)atexit(StaticDtorEffectFirstList_00637210);
    return v1;
}

// @fn 0x00635360 eax()
extern "C" word_t StaticInitDebrisList_00635360()
{
    word_t v1 = (word_t)atexit(StaticDtorDebrisList_006371F0);
    return v1;
}

// @fn 0x00635370 eax()
extern "C" word_t StaticInitEffectTemplateList_00635370()
{
    word_t v1 = (word_t)atexit(StaticDtorEffectTemplateList_00637220);
    return v1;
}

// @fn 0x00635380 eax()
extern "C" word_t StaticInitRainEffectName_00635380()
{
    String_t_String_t_005FDE50(g_RainFxName_0079684C, (word_t)g_0066CDFC);
    word_t v2 = (word_t)atexit(StaticDtorRainEffectName_00637230);
    return v2;
}

// @fn 0x00635450 eax()
extern "C" word_t StaticInitLightConeConfigs_00635450()
{
    word_t v1 = (word_t)atexit(StaticDtorLightConeConfigs_00637280);
    return v1;
}

// @fn 0x006365E0 void()
extern "C" void StaticDtorQueuedCoronas_006365E0() {}

// @fn 0x00636A80 void()
extern "C" void StaticDtorFxTexDictionary_00636A80()
{
    NullStub_004E1150();
}

// @fn 0x00636D70 void()
extern "C" void StaticDtorScreenSplatPool_00636D70() {}

// @fn 0x00636D90 void()
extern "C" void StaticDtorPlayerBackupSurface_00636D90()
{
    Texture_t_Destruct_005CA880(g_PlayerBackupTexture_0077E858);
}

// @fn 0x00637120 void()
extern "C" void Sub_00637120() {}

// @fn 0x00637130 void()
extern "C" void Sub_00637130() {}

// @fn 0x00637150 void()
extern "C" void Sub_00637150() {}

// @fn 0x00637160 void()
extern "C" void Sub_00637160() {}

// @fn 0x00637170 void()
extern "C" void StaticDtorFogPatches_00637170() {}

// @fn 0x00637180 void()
extern "C" void StaticDtorCoronas_00637180() {}

// @fn 0x00637190 void()
extern "C" void Sub_00637190() {}

// @fn 0x006371A0 void()
extern "C" void Sub_006371A0() {}

// @fn 0x006371B0 void()
extern "C" void Sub_006371B0() {}

// @fn 0x006371C0 void()
extern "C" void StaticDtorVerminCockroachName_006371C0()
{
    String_t_Dtor_005FDB40(g_RatModelName_00794A70);
}

// @fn 0x006371D0 void()
extern "C" void Sub_006371D0() {}

// @fn 0x006371E0 void()
extern "C" void StaticDtorRats_006371E0() {}

// @fn 0x00637240 void()
extern "C" void Sub_00637240() {}

// @fn 0x00637250 void()
extern "C" void StaticDtorRainDrops_00637250() {}

// @fn 0x00637270 void()
extern "C" void StaticDtorLightConeMap_00637270()
{
    StringHashMap_t_Dtor_005F96D0(g_LightCones_00796F90);
}

// @fn 0x006372A0 void()
extern "C" void Sub_006372A0() {}

// @fn 0x00637340 void()
extern "C" void StaticDtorBookendModels_00637340() {}
