// Small straight-line functions of the core code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
uint8_t PlayFirstLevelMovie_004B1270(word_t);
void TextTable_t_Free_0056AC20(void*);
void LoadFrontendResources_004B1100();
void cMusicManager_PlayLevelEndMusic_00468BF0(void*);
void SetMessageScreen_00549490(word_t);
void CApp_ProcessState_004B1470();
void Sub_00635780();
void StaticDtorGraphNodeLightList_006357D0();
void Sub_006357B0();
void StaticDtorGraphDynamicLightNodeList_006357E0();
void StaticDtorUnusedSearchNodeList_006358D0();
void StaticDtorUsedSearchNodeList_006358E0();
void StaticDtorSecondarySearchNodeList_006358F0();
void Sub_00635900();
void StaticDtorEvadeNodeList_00635950();
void StaticDtorPeekPedList_00635960();
void StaticDtorGotoPedList_00635970();
void StaticDtorInterceptPedList_00635980();
void Sub_00635990();
void StaticDtorHideNodeListA_006359A0();
void StaticDtorGunCoverPedList_006359B0();
void Sub_006359C0();
void StaticDtorMeleeInterceptList_006359E0();
void StaticDtorMeleeApproachList_006359F0();
void StaticDtorMeleeFindSpaceList_00635A00();
void Sub_006359D0();
void StaticDtorUsedNavNodeList_00635A10();
void Sub_00635A20();
void Sub_00635A30();
void Sub_00635A40();
void StaticDtorVisitedNavNodeList_00635A50();
void StaticDtorAnimDecodeScratch_00635A70();
void Unknown_ctor_0053D140(void*);
void StaticDtor_6ECBC0_00635A80();
void Sub_00635AC0();
void Sub_00635B10();
void Sub_00635B40();
void Sub_00635BD0();
void Sub_00635BC0();
void Sub_00635BB0();
void Sub_00635BA0();
void Sub_00635C00();
void Sub_00635C30();
void Sub_00635C70();
void Sub_00635C90();
void Sub_00635CD0();
void StaticDtorEntityTypeDataList_00635D90();
void StaticDtorPhysicsTypeDataList_00635DA0();
void StaticDtorTextureAnimList_00635DB0();
void StaticDtorCollisionArchetypeList_00635DC0();
void StaticDtorDynamicEntityList_00635DD0();
void StaticDtorStaticEntityList_00635DE0();
void StaticDtorRemovedEntityList_00635DF0();
extern uint8_t g_AxisY_006B3228[];
extern uint8_t g_006B322C[];
extern uint8_t g_006B3230[];
extern uint8_t g_006B3234[];
extern uint8_t g_Table_006CDA00[];
extern uint8_t g_006EAF2C[];
extern uint8_t g_006EAF30[];
extern uint8_t g_006EAF34[];
extern uint8_t g_006EAF38[];
extern uint8_t g_DecodedKey_006EB520[];
extern uint8_t g_006EB524[];
extern uint8_t g_006EB528[];
extern uint8_t g_006EB52C[];
extern uint8_t g_006EB544[];
extern uint8_t g_006EB548[];
extern uint8_t g_006EB54C[];
extern uint8_t g_006EB550[];
extern uint8_t g_AppState_006EC990[];
extern uint8_t g_006ECBC0[];
extern uint8_t g_ClockPrevTimeMs_006ECE58[];
extern uint8_t g_MusicManager_006FC1B8[];
extern uint8_t g_MoviePlaying_007064D4[];
extern uint8_t g_0075C9C4[];
extern uint8_t g_TextTable_0075FC8C[];
extern uint8_t g_TextTable_0075FC94[];
extern uint8_t g_Unknown_0076F4BC[];
}
// @abi 0x004B1270 al(s0)
// @abi 0x0056AC20 void(ecx)
// @abi 0x004B1100 void()
// @abi 0x00468BF0 void(ecx)
// @abi 0x00549490 eax(s0)
// @abi 0x004B1470 eax()
// @abi 0x00635780 void()
// @abi 0x006357D0 eax()
// @abi 0x006357B0 void()
// @abi 0x006357E0 eax()
// @abi 0x006358D0 eax()
// @abi 0x006358E0 eax()
// @abi 0x006358F0 eax()
// @abi 0x00635900 void()
// @abi 0x00635950 eax()
// @abi 0x00635960 eax()
// @abi 0x00635970 eax()
// @abi 0x00635980 eax()
// @abi 0x00635990 eax()
// @abi 0x006359A0 eax()
// @abi 0x006359B0 eax()
// @abi 0x006359C0 eax()
// @abi 0x006359E0 eax()
// @abi 0x006359F0 eax()
// @abi 0x00635A00 eax()
// @abi 0x006359D0 void()
// @abi 0x00635A10 eax()
// @abi 0x00635A20 void()
// @abi 0x00635A30 eax()
// @abi 0x00635A40 eax()
// @abi 0x00635A50 eax()
// @abi 0x00635A70 void()
// @abi 0x0053D140 eax(ecx)
// @abi 0x00635A80 void()
// @abi 0x00635AC0 void()
// @abi 0x00635B10 void()
// @abi 0x00635B40 void()
// @abi 0x00635BD0 void()
// @abi 0x00635BC0 void()
// @abi 0x00635BB0 void()
// @abi 0x00635BA0 void()
// @abi 0x00635C00 void()
// @abi 0x00635C30 void()
// @abi 0x00635C70 void()
// @abi 0x00635C90 void()
// @abi 0x00635CD0 void()
// @abi 0x00635D90 eax()
// @abi 0x00635DA0 eax()
// @abi 0x00635DB0 eax()
// @abi 0x00635DC0 eax()
// @abi 0x00635DD0 eax()
// @abi 0x00635DE0 eax()
// @abi 0x00635DF0 eax()

// @fn 0x00401110 eax(ecx)
extern "C" void* Sub_00401110(void* self)
{
    return (uint8_t*)self + 0x20;
}

// @fn 0x00401120 eax(ecx)
extern "C" void* Sub_00401120(void* self)
{
    return self;
}

// @fn 0x00401130 eax(ecx)
extern "C" void* Sub_00401130(void* self)
{
    return (uint8_t*)self + 0x10;
}

// @fn 0x004B0340 al()
extern "C" uint8_t IsDeviceLostFlag_004B0340()
{
    return AT(uint8_t, g_MoviePlaying_007064D4, 0);
}

// @fn 0x004B13D0 al()
extern "C" uint8_t CApp_RunIntro_004B13D0()
{
    PlayFirstLevelMovie_004B1270(0x4B03A0);
    return 1;
}

// @fn 0x004B1770 void()
extern "C" void CApp_EnterLevelEndScreen_004B1770()
{
    TextTable_t_Free_0056AC20(g_TextTable_0075FC94);
    TextTable_t_Free_0056AC20(g_TextTable_0075FC8C);
    LoadFrontendResources_004B1100();
    cMusicManager_PlayLevelEndMusic_00468BF0(g_MusicManager_006FC1B8);
    SetMessageScreen_00549490(2);
    AT(word_t, g_0075C9C4, 0) = 0;
    AT(word_t, g_AppState_006EC990, 0) = 8;
    CApp_ProcessState_004B1470();
    AT(uint8_t, g_Unknown_0076F4BC, 0) = (uint8_t)1;
}

// @fn 0x004B1810 eax()
extern "C" word_t Clock_t_GetGameTimeMs_004B1810()
{
    return AT(word_t, g_ClockPrevTimeMs_006ECE58, 0);
}

// @fn 0x004DD890 void(s0,s1,s2,s3)
extern "C" void EmptyFunction_004DD890(word_t a1, word_t a2, word_t a3, word_t a4) {}

// @fn 0x004E08D0 eax()
extern "C" word_t ReturnZero_004E08D0()
{
    return 0;
}

// @fn 0x00502B40 void(s0,s1)
extern "C" void Sub_00502B40(word_t a1, word_t a2) {}

// @fn 0x0056ABD0 eax(ecx)
extern "C" void* ReturnThis_0056ABD0(void* self)
{
    return self;
}

// @fn 0x00585040 al(s0)
extern "C" uint8_t ReturnFalse_00585040(word_t a1)
{
    return 0;
}

// @fn 0x00585050 al(s0,s1,s2)
extern "C" uint8_t StreamedLevelSector_PointHitCallback_00585050(word_t a1, word_t a2, uint8_t* a3)
{
    AT(uint8_t, a3, 0x0) = 1;
    return 0;
}

// @fn 0x00589B30 eax(s0)
extern "C" word_t GetTablePtr_6CDA00_00589B30(word_t a1)
{
    return (word_t)(g_Table_006CDA00 + (a1 * 4));
}

// @fn 0x00632580 eax()
extern "C" word_t StaticInit_632580_00632580()
{
    word_t v1 = (word_t)atexit(Sub_00635780);
    return v1;
}

// @fn 0x00632970 eax()
extern "C" word_t StaticInit_632970_00632970()
{
    word_t v1 = (word_t)atexit(StaticDtorGraphNodeLightList_006357D0);
    return v1;
}

// @fn 0x006329A0 eax()
extern "C" word_t StaticInit_6329A0_006329A0()
{
    word_t v1 = (word_t)atexit(Sub_006357B0);
    return v1;
}

// @fn 0x006329B0 eax()
extern "C" word_t StaticInit_6329B0_006329B0()
{
    word_t v1 = (word_t)atexit(StaticDtorGraphDynamicLightNodeList_006357E0);
    return v1;
}

// @fn 0x00632B40 eax()
extern "C" word_t StaticInit_632B40_00632B40()
{
    word_t v1 = (word_t)atexit(StaticDtorUnusedSearchNodeList_006358D0);
    return v1;
}

// @fn 0x00632B50 eax()
extern "C" word_t StaticInit_632B50_00632B50()
{
    word_t v1 = (word_t)atexit(StaticDtorUsedSearchNodeList_006358E0);
    return v1;
}

// @fn 0x00632B60 eax()
extern "C" word_t StaticInit_632B60_00632B60()
{
    word_t v1 = (word_t)atexit(StaticDtorSecondarySearchNodeList_006358F0);
    return v1;
}

// @fn 0x00632B90 eax()
extern "C" word_t StaticInit_632B90_00632B90()
{
    word_t v1 = (word_t)atexit(Sub_00635900);
    return v1;
}

// @fn 0x00632BE0 eax()
extern "C" word_t StaticInit_632BE0_00632BE0()
{
    word_t v1 = (word_t)atexit(StaticDtorEvadeNodeList_00635950);
    return v1;
}

// @fn 0x00632BF0 eax()
extern "C" word_t StaticInit_632BF0_00632BF0()
{
    word_t v1 = (word_t)atexit(StaticDtorPeekPedList_00635960);
    return v1;
}

// @fn 0x00632C00 eax()
extern "C" word_t StaticInit_632C00_00632C00()
{
    word_t v1 = (word_t)atexit(StaticDtorGotoPedList_00635970);
    return v1;
}

// @fn 0x00632C10 eax()
extern "C" word_t StaticInit_632C10_00632C10()
{
    word_t v1 = (word_t)atexit(StaticDtorInterceptPedList_00635980);
    return v1;
}

// @fn 0x00632C20 eax()
extern "C" word_t StaticInit_632C20_00632C20()
{
    word_t v1 = (word_t)atexit(Sub_00635990);
    return v1;
}

// @fn 0x00632C30 eax()
extern "C" word_t StaticInit_632C30_00632C30()
{
    word_t v1 = (word_t)atexit(StaticDtorHideNodeListA_006359A0);
    return v1;
}

// @fn 0x00632C40 eax()
extern "C" word_t StaticInit_632C40_00632C40()
{
    word_t v1 = (word_t)atexit(StaticDtorGunCoverPedList_006359B0);
    return v1;
}

// @fn 0x00632C50 eax()
extern "C" word_t StaticInit_632C50_00632C50()
{
    word_t v1 = (word_t)atexit(Sub_006359C0);
    return v1;
}

// @fn 0x00632C60 eax()
extern "C" word_t StaticInit_632C60_00632C60()
{
    word_t v1 = (word_t)atexit(StaticDtorMeleeInterceptList_006359E0);
    return v1;
}

// @fn 0x00632C70 eax()
extern "C" word_t StaticInit_632C70_00632C70()
{
    word_t v1 = (word_t)atexit(StaticDtorMeleeApproachList_006359F0);
    return v1;
}

// @fn 0x00632C80 eax()
extern "C" word_t StaticInit_632C80_00632C80()
{
    word_t v1 = (word_t)atexit(StaticDtorMeleeFindSpaceList_00635A00);
    return v1;
}

// @fn 0x00632C90 eax()
extern "C" word_t StaticInit_632C90_00632C90()
{
    word_t v1 = (word_t)atexit(Sub_006359D0);
    return v1;
}

// @fn 0x00632CA0 eax()
extern "C" word_t StaticInit_632CA0_00632CA0()
{
    word_t v1 = (word_t)atexit(StaticDtorUsedNavNodeList_00635A10);
    return v1;
}

// @fn 0x00632CB0 eax()
extern "C" word_t StaticInit_632CB0_00632CB0()
{
    AT(float, g_006EAF2C, 0) = AT(float, g_AxisY_006B3228, 0);
    AT(float, g_006EAF30, 0) = AT(float, g_006B322C, 0);
    AT(float, g_006EAF34, 0) = AT(float, g_006B3230, 0);
    AT(float, g_006EAF38, 0) = AT(float, g_006B3234, 0);
    word_t v5 = (word_t)atexit(Sub_00635A20);
    return v5;
}

// @fn 0x00632CF0 eax()
extern "C" word_t StaticInit_632CF0_00632CF0()
{
    word_t v1 = (word_t)atexit(Sub_00635A30);
    return v1;
}

// @fn 0x00632D00 eax()
extern "C" word_t StaticInit_632D00_00632D00()
{
    word_t v1 = (word_t)atexit(Sub_00635A40);
    return v1;
}

// @fn 0x00632D10 eax()
extern "C" word_t StaticInit_632D10_00632D10()
{
    word_t v1 = (word_t)atexit(StaticDtorVisitedNavNodeList_00635A50);
    return v1;
}

// @fn 0x00632D40 eax()
extern "C" word_t StaticInit_632D40_00632D40()
{
    AT(float, g_006EB52C, 0) = 0.0f;
    AT(float, g_006EB528, 0) = 0.0f;
    AT(float, g_006EB524, 0) = 0.0f;
    AT(float, g_DecodedKey_006EB520, 0) = 0.0f;
    AT(float, g_006EB550, 0) = 0.0f;
    AT(float, g_006EB54C, 0) = 0.0f;
    AT(float, g_006EB548, 0) = 0.0f;
    AT(float, g_006EB544, 0) = 0.0f;
    word_t v1 = (word_t)atexit(StaticDtorAnimDecodeScratch_00635A70);
    return v1;
}

// @fn 0x00632DA0 eax()
extern "C" word_t StaticInit_6ECBC0_00632DA0()
{
    Unknown_ctor_0053D140(g_006ECBC0);
    word_t v2 = (word_t)atexit(StaticDtor_6ECBC0_00635A80);
    return v2;
}

// @fn 0x00632E00 eax()
extern "C" word_t StaticInit_632E00_00632E00()
{
    word_t v1 = (word_t)atexit(Sub_00635AC0);
    return v1;
}

// @fn 0x00632EB0 eax()
extern "C" word_t StaticInit_632EB0_00632EB0()
{
    word_t v1 = (word_t)atexit(Sub_00635B10);
    return v1;
}

// @fn 0x00632F30 eax()
extern "C" word_t StaticInit_632F30_00632F30()
{
    word_t v1 = (word_t)atexit(Sub_00635B40);
    return v1;
}

// @fn 0x00633080 eax()
extern "C" word_t StaticInit_633080_00633080()
{
    word_t v1 = (word_t)atexit(Sub_00635BD0);
    return v1;
}

// @fn 0x00633090 eax()
extern "C" word_t StaticInit_633090_00633090()
{
    word_t v1 = (word_t)atexit(Sub_00635BC0);
    return v1;
}

// @fn 0x006330A0 eax()
extern "C" word_t StaticInit_6330A0_006330A0()
{
    word_t v1 = (word_t)atexit(Sub_00635BB0);
    return v1;
}

// @fn 0x006330B0 eax()
extern "C" word_t StaticInit_6330B0_006330B0()
{
    word_t v1 = (word_t)atexit(Sub_00635BA0);
    return v1;
}

// @fn 0x006330C0 eax()
extern "C" word_t StaticInit_6330C0_006330C0()
{
    word_t v1 = (word_t)atexit(Sub_00635C00);
    return v1;
}

// @fn 0x006330F0 eax()
extern "C" word_t StaticInit_6330F0_006330F0()
{
    word_t v1 = (word_t)atexit(Sub_00635C30);
    return v1;
}

// @fn 0x00633180 eax()
extern "C" word_t StaticInit_633180_00633180()
{
    word_t v1 = (word_t)atexit(Sub_00635C70);
    return v1;
}

// @fn 0x006331B0 eax()
extern "C" word_t StaticInit_6331B0_006331B0()
{
    word_t v1 = (word_t)atexit(Sub_00635C90);
    return v1;
}

// @fn 0x00633230 eax()
extern "C" word_t StaticInit_633230_00633230()
{
    word_t v1 = (word_t)atexit(Sub_00635CD0);
    return v1;
}

// @fn 0x00633280 eax()
extern "C" word_t StaticInit_633280_00633280()
{
    word_t v1 = (word_t)atexit(StaticDtorEntityTypeDataList_00635D90);
    return v1;
}

// @fn 0x00633290 eax()
extern "C" word_t StaticInit_633290_00633290()
{
    word_t v1 = (word_t)atexit(StaticDtorPhysicsTypeDataList_00635DA0);
    return v1;
}

// @fn 0x006332A0 eax()
extern "C" word_t StaticInit_6332A0_006332A0()
{
    word_t v1 = (word_t)atexit(StaticDtorTextureAnimList_00635DB0);
    return v1;
}

// @fn 0x006332B0 eax()
extern "C" word_t StaticInit_6332B0_006332B0()
{
    word_t v1 = (word_t)atexit(StaticDtorCollisionArchetypeList_00635DC0);
    return v1;
}

// @fn 0x006332C0 eax()
extern "C" word_t StaticInit_6332C0_006332C0()
{
    word_t v1 = (word_t)atexit(StaticDtorDynamicEntityList_00635DD0);
    return v1;
}

// @fn 0x006332D0 eax()
extern "C" word_t StaticInit_6332D0_006332D0()
{
    word_t v1 = (word_t)atexit(StaticDtorStaticEntityList_00635DE0);
    return v1;
}

// @fn 0x006332E0 eax()
extern "C" word_t StaticInit_6332E0_006332E0()
{
    word_t v1 = (word_t)atexit(StaticDtorRemovedEntityList_00635DF0);
    return v1;
}
