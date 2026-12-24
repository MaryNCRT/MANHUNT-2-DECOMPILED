// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CHunter.h"

extern "C" {
word_t CAutoPed_SetLod_0051D8D0(word_t);
void CHunter_AttachSensesToHead_00521B00(void*);
void AISystem_t_Ctor_00569BF0(void*);
void StaticDtorAiCommsManager_00635870();
void StaticDtorAiUniqueIdManager_006358C0();
void cGEN_Timer_t_Ctor_00569A90(void*);
void StaticDtorGlobalModelSet_00635AA0();
void StaticDtorLevelModelSet_00635D70();
void StaticDtorPlayerModelSet_00635D80();
void StaticDtorAiSystem_00636900();
void Sub_0041BE00(void*);
void Sub_0041BE70(void*);
void PtrList_t_Clear_00605A80(void*);
void cAI_ControllerIdle_Destructor_0044C640(void*);
extern uint8_t g_006E4AF0[];
extern uint8_t g_AiMemory_006E4AF4[];
extern uint8_t g_AiCommsManager_006E5950[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint8_t g_SecondarySearchNodes_006E7ACC[];
extern uint8_t g_UsedSearchNodes_006E7ADC[];
extern uint8_t g_BlockedConnections_006EAD00[];
extern uint8_t g_PeekingPeds_006EAD10[];
extern uint8_t g_InterceptingPeds_006EAD20[];
extern uint8_t g_GotoPeds_006EAD30[];
extern uint8_t g_EvadeBlockedConnections_006EAD84[];
extern uint8_t g_State4BlockedConnections_006EAD94[];
extern uint8_t g_GunCombatPeds_006EAE20[];
extern uint8_t g_006EAE30[];
extern uint8_t g_MeleePeds_006EAE70[];
extern uint8_t g_ApproachingPeds_006EAE80[];
extern uint8_t g_FindSpacePeds_006EAE90[];
extern uint8_t g_OccupiedNavNodes_006EAF1C[];
extern uint8_t g_BlockedConnections_006EAF3C[];
extern uint8_t g_006EAF4C[];
extern uint8_t g_VisitedNavNodes_006EAFE8[];
extern uint8_t g_ModelList_006ECE38[];
extern uint8_t g_PlayerModels_007575A4[];
extern uint8_t g_LevelModels_007575B4[];
extern uint8_t g_AISystem_0075F720[];
extern uint8_t g_0076CF30[];
}
// @abi 0x0051D8D0 eax(s0)
// @abi 0x00521B00 void(ecx)
// @abi 0x00569BF0 eax(ecx)
// @abi 0x00635870 void()
// @abi 0x006358C0 void()
// @abi 0x00569A90 eax(ecx)
// @abi 0x00635AA0 eax()
// @abi 0x00635D70 eax()
// @abi 0x00635D80 eax()
// @abi 0x00636900 void()
// @abi 0x0041BE00 void(ecx)
// @abi 0x0041BE70 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x0044C640 void(ecx)

// @fn 0x00522520 eax(ecx,s0)
extern "C" word_t CHunter_SetLod_00522520(CHunter* self, word_t a1)
{
    word_t v1 = CAutoPed_SetLod_0051D8D0(a1);
    CHunter_AttachSensesToHead_00521B00(self);
    return v1;
}

// @fn 0x00632A80 eax()
extern "C" word_t StaticInit_6E5950_00632A80()
{
    AISystem_t_Ctor_00569BF0(g_AiCommsManager_006E5950);
    word_t v2 = (word_t)atexit(StaticDtorAiCommsManager_00635870);
    return v2;
}

// @fn 0x00632B20 eax()
extern "C" word_t StaticInit_6E7250_00632B20()
{
    AISystem_t_Ctor_00569BF0(g_AiUniqueIdManager_006E7250);
    word_t v2 = (word_t)atexit(StaticDtorAiUniqueIdManager_006358C0);
    return v2;
}

// @fn 0x00632DE0 eax()
extern "C" word_t StaticInit_6ECE38_00632DE0()
{
    cGEN_Timer_t_Ctor_00569A90(g_ModelList_006ECE38);
    word_t v2 = (word_t)atexit(StaticDtorGlobalModelSet_00635AA0);
    return v2;
}

// @fn 0x006333B0 eax()
extern "C" word_t StaticInit_7575B4_006333B0()
{
    cGEN_Timer_t_Ctor_00569A90(g_LevelModels_007575B4);
    word_t v2 = (word_t)atexit(StaticDtorLevelModelSet_00635D70);
    return v2;
}

// @fn 0x006333D0 eax()
extern "C" word_t StaticInit_7575A4_006333D0()
{
    cGEN_Timer_t_Ctor_00569A90(g_PlayerModels_007575A4);
    word_t v2 = (word_t)atexit(StaticDtorPlayerModelSet_00635D80);
    return v2;
}

// @fn 0x00634530 eax()
extern "C" word_t StaticInitAiSystem_00634530()
{
    AISystem_t_Ctor_00569BF0(g_AISystem_0075F720);
    word_t v2 = (word_t)atexit(StaticDtorAiSystem_00636900);
    return v2;
}

// @fn 0x00635830 void()
extern "C" void StaticDtorAiDebug_00635830()
{
    Sub_0041BE00(g_006E4AF0);
}

// @fn 0x00635850 void()
extern "C" void StaticDtorAiMemory_00635850()
{
    Sub_0041BE70(g_AiMemory_006E4AF4);
}

// @fn 0x00635880 void()
extern "C" void StaticDtorAiIdentifierManager_00635880() {}

// @fn 0x006358A0 void()
extern "C" void StaticDtorAiManager_006358A0()
{
    PtrList_t_Clear_00605A80((uint8_t*)((word_t)g_AiManager_006E5F78 + 0xDC0));
}

// @fn 0x006358B0 void()
extern "C" void StaticDtorAiLeaderMemoryManager_006358B0() {}

// @fn 0x006358E0 void()
extern "C" void StaticDtorUsedSearchNodeList_006358E0()
{
    PtrList_t_Clear_00605A80(g_UsedSearchNodes_006E7ADC);
}

// @fn 0x006358F0 void()
extern "C" void StaticDtorSecondarySearchNodeList_006358F0()
{
    PtrList_t_Clear_00605A80(g_SecondarySearchNodes_006E7ACC);
}

// @fn 0x00635900 void()
extern "C" void Sub_00635900() {}

// @fn 0x00635950 void()
extern "C" void StaticDtorEvadeNodeList_00635950()
{
    PtrList_t_Clear_00605A80(g_BlockedConnections_006EAD00);
}

// @fn 0x00635960 void()
extern "C" void StaticDtorPeekPedList_00635960()
{
    PtrList_t_Clear_00605A80(g_PeekingPeds_006EAD10);
}

// @fn 0x00635970 void()
extern "C" void StaticDtorGotoPedList_00635970()
{
    PtrList_t_Clear_00605A80(g_GotoPeds_006EAD30);
}

// @fn 0x00635980 void()
extern "C" void StaticDtorInterceptPedList_00635980()
{
    PtrList_t_Clear_00605A80(g_InterceptingPeds_006EAD20);
}

// @fn 0x00635990 void()
extern "C" void Sub_00635990()
{
    PtrList_t_Clear_00605A80(g_State4BlockedConnections_006EAD94);
}

// @fn 0x006359A0 void()
extern "C" void StaticDtorHideNodeListA_006359A0()
{
    PtrList_t_Clear_00605A80(g_EvadeBlockedConnections_006EAD84);
}

// @fn 0x006359B0 void()
extern "C" void StaticDtorGunCoverPedList_006359B0()
{
    PtrList_t_Clear_00605A80(g_GunCombatPeds_006EAE20);
}

// @fn 0x006359C0 void()
extern "C" void Sub_006359C0()
{
    PtrList_t_Clear_00605A80(g_006EAE30);
}

// @fn 0x006359D0 void()
extern "C" void Sub_006359D0() {}

// @fn 0x006359E0 void()
extern "C" void StaticDtorMeleeInterceptList_006359E0()
{
    PtrList_t_Clear_00605A80(g_MeleePeds_006EAE70);
}

// @fn 0x006359F0 void()
extern "C" void StaticDtorMeleeApproachList_006359F0()
{
    PtrList_t_Clear_00605A80(g_ApproachingPeds_006EAE80);
}

// @fn 0x00635A00 void()
extern "C" void StaticDtorMeleeFindSpaceList_00635A00()
{
    PtrList_t_Clear_00605A80(g_FindSpacePeds_006EAE90);
}

// @fn 0x00635A10 void()
extern "C" void StaticDtorUsedNavNodeList_00635A10()
{
    PtrList_t_Clear_00605A80(g_OccupiedNavNodes_006EAF1C);
}

// @fn 0x00635A20 void()
extern "C" void Sub_00635A20() {}

// @fn 0x00635A30 void()
extern "C" void Sub_00635A30()
{
    PtrList_t_Clear_00605A80(g_BlockedConnections_006EAF3C);
}

// @fn 0x00635A40 void()
extern "C" void Sub_00635A40()
{
    PtrList_t_Clear_00605A80(g_006EAF4C);
}

// @fn 0x00635A50 void()
extern "C" void StaticDtorVisitedNavNodeList_00635A50()
{
    PtrList_t_Clear_00605A80(g_VisitedNavNodes_006EAFE8);
}

// @fn 0x00636AE0 void()
extern "C" void Sub_00636AE0() {}

// @fn 0x00636AF0 void()
extern "C" void StaticDtorAiControllerIdle_00636AF0()
{
    cAI_ControllerIdle_Destructor_0044C640(g_0076CF30);
}

// @fn 0x007A5520 eax(esi)
extern "C" word_t cAI_ObjectiveBeBuddy_UpdateLeaderInCombatTimer_Part_007A5520(uint8_t* a1)
{
    AT(word_t, a1, 0x10C) = 0;
    return 0x3D3A;
}

// @fn 0x007D8F40 eax(esi)
extern "C" word_t cAI_CoordinateInvestigate_RemoveRunController_Part_007D8F40(uint8_t* a1)
{
    AT(word_t, a1, 0x330) = 3;
    return 0x70AE;
}

// @fn 0x007D8F50 eax(esi)
extern "C" word_t cAI_CoordinateInvestigate_RemoveWalkController_Part_007D8F50(uint8_t* a1)
{
    AT(word_t, a1, 0x330) = 3;
    return 0x25F9;
}

// @fn 0x007D8F60 eax(esi)
extern "C" word_t aAI_Controller_StartIdleAnim_Part_007D8F60(uint8_t* a1)
{
    AT(word_t, a1, 0x4C8) = 7;
    return 0x1604;
}
