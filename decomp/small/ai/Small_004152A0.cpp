// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_CommsInstructions.h"
#include "mh2/classes/cAI_BanterManager_t.h"
#include "mh2/classes/cAI_EntityGame.h"
#include "mh2/classes/cAI_EntityPlayer.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"

extern "C" {
void GraphByteList_t_GraphByteList_t_00414B10(void*);
uint8_t* CreateCommsInstruction_007AB040();
void aAI_CommsInstructions_AppendInstruction_0041CC80(void*, void*);
void AIEntity_t_SayEnemyReaction_00424FA0(void*);
word_t CCharacter_IsInShadow_00411EE7(void*);
void CPed_SetPedFlag_004F95C0(void*, word_t, word_t);
word_t CAutoPed_StartIdle_0051CCE0(void*, word_t);
void cAI_EntityGame_UpdateWeaponSelection_004268D0(void*);
void cAI_EntityGame_UpdatePendingTorch_004267C0(void*);
word_t CAutoPed_GetCurrentNavNode_0051D480(void*);
void cAI_EntityPlayer_Reset_007AEE50(void*);
void cAI_BanterManager_t_Reset_0042DFD0(void*);
word_t AIEntityManager_t_SetAllowCombatForAll_0041F770(void*, word_t);
void Graph_ResetAreaIds_004162C0();
word_t AIEntityManager_t_IsAnyoneNearPosition_0041F4E0(void*, word_t, word_t, float);
word_t cAI_Manager_t_UpdateGesture_00433790(void*, word_t);
void PtrList_t_Clear_00605A80(void*);
extern uint8_t g_006E4B20[];
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiFrameCounter_0075F71C[];
}
// @abi 0x00414B10 eax(ecx)
// @abi 0x007AB040 eax()
// @abi 0x0041CC80 void(ecx,s0)
// @abi 0x00424FA0 eax(ecx)
// @abi 0x00411EE7 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x0051CCE0 eax(ecx,s0)
// @abi 0x004268D0 eax(ecx)
// @abi 0x004267C0 void(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x007AEE50 void(ecx)
// @abi 0x0042DFD0 void(ecx)
// @abi 0x0041F770 eax(ecx,s0)
// @abi 0x004162C0 void()
// @abi 0x0041F4E0 eax(ecx,s0,s1,s2)
// @abi 0x00433790 eax(ecx,s0)
// @abi 0x00605A80 void(ecx)

// @fn 0x004152A0 eax(ecx)
extern "C" void* GraphConnection_t_GraphConnection_t_004152A0(GraphConnection_t* self)
{
    self->Distance = 0.0f;
    self->Cost = 0;
    GraphByteList_t_GraphByteList_t_00414B10(((uint8_t*)self + 0xA));
    self->Flags = 0;
    return self;
}

// @fn 0x0041A870 eax(ecx)
extern "C" void* GraphNode_t_GraphNode_t_0041A870(GraphNode_t* self)
{
    self->PositionW = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(word_t, self, 0x10) = 0;
    AT(float, self, 0x0) = 0.0f;
    GraphByteList_t_GraphByteList_t_00414B10(((uint8_t*)self + 0x18));
    self->Visited = (uint8_t)((uint8_t)0);
    self->NumConnections = (uint8_t)((uint8_t)0);
    self->Light = 0.0f;
    self->Connections = nullptr;
    self->ForceLit = 0;
    *(uint8_t*)&self->HasGround = (uint8_t)0;
    self->SearchFlags = (uint8_t)((uint8_t)0);
    return self;
}

// @fn 0x0041CE20 void(ecx,s0,s1)
extern "C" void aAI_CommsInstructions_AddAnim_0041CE20(aAI_CommsInstructions* self, word_t a1, word_t a2)
{
    uint8_t* v1 = CreateCommsInstruction_007AB040();
    AT(word_t, v1, 0x4) = a1;
    AT(word_t, v1, 0x0) = 0;
    AT(word_t, v1, 0x8) = a2;
    aAI_CommsInstructions_AppendInstruction_0041CC80(self, v1);
}

// @fn 0x00425590 void(ecx)
extern "C" void Sub_00425590(AIEntity_t* self)
{
    self->reactEnemyId = 2;
    AIEntity_t_SayEnemyReaction_00424FA0(self);
}

// @fn 0x00425F20 void(ecx,s0,s1)
extern "C" void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, word_t a1, word_t a2)
{
    self->speakerId = a1;
    self->priority = a2;
}

// @fn 0x00425FB0 eax(ecx)
extern "C" word_t AISpeechRequest_t_TakeUniqueId_00425FB0(AISpeechRequest_t* self)
{
    word_t v1 = AT(word_t, self, 0x80);
    AT(word_t, self, 0x80) = 0;
    return v1;
}

// @fn 0x00425FD0 void(ecx,s0)
extern "C" void AISpeechRequest_t_SetHandle_00425FD0(AISpeechRequest_t* self, word_t a1)
{
    self->handle = a1;
}

// @fn 0x00425FE0 eax(ecx)
extern "C" word_t AISpeechRequest_t_TakeHandle_00425FE0(AISpeechRequest_t* self)
{
    word_t v1 = ((word_t)self->handle);
    self->handle = 0;
    return v1;
}

// @fn 0x00426000 void(ecx,s0:b)
extern "C" void AISpeechRequest_t_SetNameId_00426000(AISpeechRequest_t* self, uint8_t a1)
{
    self->nameId = (int16_t)((uint16_t)((uint8_t)a1));
}

// @fn 0x00426010 ax(ecx)
extern "C" uint16_t AISpeechRequest_t_GetNameId_00426010(AISpeechRequest_t* self)
{
    return (uint16_t)self->nameId;
}

// @fn 0x00426020 void(ecx,s0)
extern "C" void AISpeechRequest_t_SetParams_00426020(AISpeechRequest_t* self, word_t a1)
{
    self->params = (AITaskParams_t*)(a1);
}

// @fn 0x00426040 void(ecx)
extern "C" void AISpeechRequest_t_ClearTasks_00426040(AISpeechRequest_t* self)
{
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    AT(word_t, self, 0x2C) = 0;
    AT(word_t, self, 0x30) = 0;
    AT(word_t, self, 0x34) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    self->taskCount = (uint8_t)((uint8_t)0);
}

// @fn 0x00426070 void(ecx,s0)
extern "C" void AISpeechRequest_t_AddTask_00426070(AISpeechRequest_t* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + (self->taskCount * 4)), 0x10) = a1;
    self->taskCount = (uint8_t)((self->taskCount + 1));
}

// @fn 0x004260C0 void(ecx,s0)
extern "C" void AISpeechRequest_t_AddListener_004260C0(AISpeechRequest_t* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + (self->listenerCount * 4)), 0x44) = a1;
    self->listenerCount = (uint8_t)((self->listenerCount + 1));
}

// @fn 0x00426090 void(ecx)
extern "C" void AISpeechRequest_t_ClearListeners_00426090(AISpeechRequest_t* self)
{
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    AT(word_t, self, 0x4C) = 0;
    AT(word_t, self, 0x50) = 0;
    AT(word_t, self, 0x54) = 0;
    AT(word_t, self, 0x58) = 0;
    AT(word_t, self, 0x5C) = 0;
    AT(word_t, self, 0x60) = 0;
    AT(word_t, self, 0x64) = 0;
    AT(word_t, self, 0x68) = 0;
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x70) = 0;
    self->listenerCount = (uint8_t)((uint8_t)0);
}

// @fn 0x00426330 eax(ecx)
extern "C" word_t AISpeechRequest_t_GetPriority_00426330(AISpeechRequest_t* self)
{
    return (word_t)self->priority;
}

// @fn 0x00426380 eax(ecx)
extern "C" word_t cAI_EntityGame_HasWeaponEquipped_00426380(cAI_EntityGame* self)
{
    uint8_t* v1 = ((uint8_t*)self->ped);
    return CCharacter_IsInShadow_00411EE7(v1);
}

// @fn 0x00426490 eax(ecx)
extern "C" word_t cAI_EntityGame_HasPedFlag10_00426490(cAI_EntityGame* self)
{
    return (uint8_t)(((uint8_t)(AT(word_t, ((uint8_t*)self->ped), 0x304)) & 16)) == 16;
}

// @fn 0x004264B0 void(ecx,s0)
extern "C" void cAI_EntityGame_SetPedFlag20_004264B0(cAI_EntityGame* self, word_t a1)
{
    CPed_SetPedFlag_004F95C0(((uint8_t*)self->ped), 32, a1);
}

// @fn 0x004264F0 void(ecx,s0)
extern "C" void cAI_EntityGame_SetPedFlag40_004264F0(cAI_EntityGame* self, word_t a1)
{
    CPed_SetPedFlag_004F95C0(((uint8_t*)self->ped), 64, a1);
}

// @fn 0x004265B0 eax(ecx)
extern "C" word_t cAI_EntityGame_IsTranquilised_004265B0(cAI_EntityGame* self)
{
    return AT(uint8_t, ((uint8_t*)self->ped), 0x419) != (uint8_t)0;
}

// @fn 0x004265D0 eax(ecx,s0)
extern "C" word_t cAI_EntityGame_SetHeading_004265D0(cAI_EntityGame* self, word_t a1)
{
    uint8_t* v1 = ((uint8_t*)self->ped);
    return CAutoPed_StartIdle_0051CCE0(v1, a1);
}

// @fn 0x00426650 void(ecx)
extern "C" void cAI_EntityGame_Shutdown_00426650(cAI_EntityGame* self)
{
    self->flags = (uint32_t)((((word_t)self->flags) & -2));
}

// @fn 0x00426970 void(ecx,s0)
extern "C" void cAI_EntityGame_Update_00426970(cAI_EntityGame* self, word_t a1)
{
    cAI_EntityGame_UpdateWeaponSelection_004268D0(self);
    cAI_EntityGame_UpdatePendingTorch_004267C0(self);
}

// @fn 0x00426990 eax(ecx)
extern "C" word_t cAI_EntityGame_GetCurrentNode_00426990(cAI_EntityGame* self)
{
    uint8_t* v1 = ((uint8_t*)self->ped);
    return CAutoPed_GetCurrentNavNode_0051D480(v1);
}

// @fn 0x004670B0 void(s0:b)
extern "C" void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1) {}

// @fn 0x00427080 void(ecx,s0)
extern "C" void cAI_EntityPlayer_Init_00427080(cAI_EntityPlayer* self, word_t a1)
{
    cAI_EntityPlayer_Reset_007AEE50(self);
    self->player = (CPlayer*)(a1);
    self->flags = (uint32_t)((((word_t)self->flags) | 1));
}

// @fn 0x00427130 void(ecx)
extern "C" void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self)
{
    self->flags = (uint32_t)((((word_t)self->flags) & -2));
}

// @fn 0x004271A0 void(ecx,s0,s1)
extern "C" void Sub_004271A0(AITaskParams_t* self, word_t a1, word_t a2)
{
    self->targetEntity = (CAutoPed*)(a1);
    AT(word_t, self, 0x14) = a2;
    self->hasPair10 = 1;
}

// @fn 0x004271C0 void(ecx,s0,s1)
extern "C" void Sub_004271C0(AITaskParams_t* self, word_t a1, word_t a2)
{
    AT(word_t, self, 0x1C) = a1;
    AT(word_t, self, 0x20) = a2;
    self->hasPair1C = 1;
}

// @fn 0x004271E0 eax(ecx)
extern "C" word_t Sub_004271E0(AITaskParams_t* self)
{
    return AT(word_t, self, 0x1C);
}

// @fn 0x004271F0 eax(ecx)
extern "C" word_t Sub_004271F0(AITaskParams_t* self)
{
    return AT(word_t, self, 0x20);
}

// @fn 0x00428070 void(ecx)
extern "C" void Sub_00428070(AITaskParams_t* self)
{
    self->hasPair10 = 0;
    self->targetEntity = nullptr;
    AT(word_t, self, 0x14) = 1;
}

// @fn 0x00428080 void(ecx)
extern "C" void Sub_00428080(AITaskParams_t* self)
{
    self->hasPair1C = 0;
    AT(word_t, self, 0x1C) = 2;
    AT(word_t, self, 0x20) = 2;
}

// @fn 0x004280A0 void(ecx)
extern "C" void AITaskParams_t_ClearOptionalVector_004280A0(AITaskParams_t* self)
{
    self->hasVector = 0;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
}

// @fn 0x00428430 void(ecx,s0)
extern "C" void Sub_00428430(AITaskParams_t* self, uint8_t* a1)
{
    self->crouch = (int32_t)(AT(word_t, a1, 0x64));
}

// @fn 0x00428870 void(ecx,s0,s1,s2,s3,s4)
extern "C" void cAI_SoundManager_t_GetHeardSound_00428870(cAI_SoundManager_t* self, uint8_t* a1, uint8_t* a2, uint8_t* a3, uint8_t* a4, uint8_t* a5)
{
    AT(word_t, a1, 0x0) = ((word_t)self->heardVolume);
    AT(word_t, a2, 0x0) = AT(word_t, self, 0xE04);
    AT(word_t, a3, 0x0) = AT(word_t, self, 0xE08);
    AT(float, a4, 0x0) = AT(float, self, 0xE0C);
    AT(word_t, a5, 0x0) = AT(word_t, self, 0xE18);
}

// @fn 0x004288B0 eax(ecx,s0)
extern "C" word_t cAI_SoundManager_t_IsHeardSoundFromWeapon_004288B0(cAI_SoundManager_t* self, uint8_t* a1)
{
    AT(word_t, a1, 0x0) = ((word_t)self->heardWeapon);
    return (word_t)self->heardSoundFromWeapon;
}

// @fn 0x00428C20 void(ecx)
extern "C" void cAI_SoundManager_t_ResetVolumeDistances_00428C20(cAI_SoundManager_t* self)
{
    AT(word_t, self, 0x4) = 0xBF800000;
    AT(word_t, self, 0x8) = 0xBF800000;
    AT(word_t, self, 0xC) = 0xBF800000;
    AT(word_t, self, 0x10) = 0xBF800000;
    AT(word_t, self, 0x14) = 0xBF800000;
}

// @fn 0x004290D0 void(ecx,s0:b,s1:b)
extern "C" void cAI_SoundManager_t_ClearSound_004290D0(cAI_SoundManager_t* self, uint8_t a1, uint8_t a2)
{
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x0) = 33;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x4) = 0;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x18) = 0;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x1C) = 0;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x20) = 0;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x24) = 0;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x28) = 0;
    AT(word_t, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x2C) = 0;
    AT(float, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x14) = 0.0f;
    AT(float, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x10) = 0.0f;
    AT(float, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0xC) = 0.0f;
    AT(float, (uint8_t*)(((((((uint8_t)a1 << 5) + (uint8_t)a2) + ((((uint8_t)a1 << 5) + (uint8_t)a2) * 2)) << 4) + (word_t)self) + 0x1F0), 0x8) = 0.0f;
}

// @fn 0x00429540 void(ecx)
extern "C" void cAI_SoundManager_t_ResetHeardSound_00429540(cAI_SoundManager_t* self)
{
    AT(float, self, 0xE0C) = 0.0f;
    self->heardVolume = 9;
    AT(word_t, self, 0xE04) = 0;
    AT(word_t, self, 0xE08) = 0;
    self->heardSoundFromWeapon = 0;
    self->heardWeapon = 0;
    AT(word_t, self, 0xE18) = 0;
    AT(word_t, self, 0xE1C) = 0;
}

// @fn 0x00429580 eax(s0)
extern "C" word_t CountAndReturnZero_00429580(word_t a1)
{
    AT(word_t, g_006E4B20, 0) = (AT(word_t, g_006E4B20, 0) + 1);
    return 0;
}

// @fn 0x0042C190 eax(ecx,s0)
extern "C" word_t cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, uint8_t* a1)
{
    return AT(word_t, ((uint8_t*)self + (AT(word_t, a1, 0x174) * 4)), 0x20C);
}

// @fn 0x0042D430 void(ecx,s0:b)
extern "C" void cAI_BanterManager_t_ClearPosition_0042D430(cAI_BanterManager_t* self, uint8_t a1)
{
    AT(float, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x10) = 0.0f;
    AT(float, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0xC) = 0.0f;
    AT(float, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x8) = 0.0f;
    AT(float, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x4) = 0.0f;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x14) = 0;
}

// @fn 0x0042DFE0 void(ecx)
extern "C" void cAI_BanterManager_t_Initialise_0042DFE0(cAI_BanterManager_t* self)
{
    cAI_BanterManager_t_Reset_0042DFD0(self);
    self->initialised = 1;
}

// @fn 0x0042F110 eax(ecx,s0)
extern "C" word_t cAI_Manager_t_ScriptSetAllowCombatForAll_0042F110(cAI_Manager_t* self, word_t a1)
{
    uint8_t* v1 = ((uint8_t*)self->entityManager);
    return AIEntityManager_t_SetAllowCombatForAll_0041F770(v1, a1);
}

// @fn 0x0042F1E0 eax()
extern "C" word_t cAI_Manager_t_ScriptClearAreaAssociations_0042F1E0()
{
    Graph_ResetAreaIds_004162C0();
    return 1;
}

// @fn 0x0042F6D0 eax(ecx)
extern "C" word_t cAI_Manager_t_IsExecutionActive_0042F6D0(cAI_Manager_t* self)
{
    return (word_t)self->executionActive;
}

// @fn 0x0042F720 void(ecx)
extern "C" void cAI_Manager_t_EndCutscene_0042F720(cAI_Manager_t* self)
{
    self->resumeCombatTime = 0;
    self->cutsceneEnded = 1;
}

// @fn 0x0042F7A0 eax(ecx,s0,s1,s2)
extern "C" word_t cAI_Manager_t_IsAnyHunterWithinRadius_0042F7A0(cAI_Manager_t* self, word_t a1, word_t a2, float a3)
{
    uint8_t* v1 = ((uint8_t*)self->entityManager);
    return AIEntityManager_t_IsAnyoneNearPosition_0041F4E0(v1, a1, a2, a3);
}

// @fn 0x0042F7C0 void(ecx)
extern "C" void cAI_Manager_t_MarkPlayerSeenThisFrame_0042F7C0(cAI_Manager_t* self)
{
    self->playerSeenFrame = (uint32_t)(AT(word_t, g_AiFrameCounter_0075F71C, 0));
}

// @fn 0x0042F890 void(ecx,s0)
extern "C" void cAI_Manager_t_AddGoal_0042F890(cAI_Manager_t* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + (self->numGoals * 4)), 0x7C) = a1;
    self->numGoals = (uint8_t)((self->numGoals + 1));
}

// @fn 0x0042F9B0 void(ecx,s0:b)
extern "C" void cAI_Manager_t_ClearPriorityRecord_0042F9B0(cAI_Manager_t* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 2)) + 144) * 4)), 0x0) = 0;
    AT(uint8_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 4)), 0x244) = (uint8_t)0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 4)), 0x248) = 0;
}

// @fn 0x0042FC40 void(ecx,s0:b)
extern "C" void cAI_Manager_t_ClearGesture_0042FC40(cAI_Manager_t* self, uint8_t a1)
{
    AT(uint16_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x448) = 0x808;
    AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 + ((uint8_t)a1 * 4)) + 0x113) * 4)), 0x0) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x450) = 0x820;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x454) = 0;
    AT(word_t, (uint8_t*)((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 4)) * 4)), 0x458) = 0;
}

// @fn 0x0042FCA0 void(ecx)
extern "C" void cAI_Manager_t_ResetNearestPositions_0042FCA0(cAI_Manager_t* self)
{
    AT(word_t, self, 0x81C) = 0;
    self->playerSeenFrame = 0;
    self->nearestThreatFrame = 0;
    AT(float, self, 0x834) = 0.0f;
    AT(float, self, 0x830) = 0.0f;
    AT(float, self, 0x82C) = 0.0f;
    AT(float, self, 0x828) = 0.0f;
    self->nearestUnseenDistSq = 0.0f;
    AT(float, self, 0x848) = 0.0f;
    AT(float, self, 0x844) = 0.0f;
    AT(float, self, 0x840) = 0.0f;
    AT(float, self, 0x83C) = 0.0f;
    self->nearestThreatDistSq = 0.0f;
}

// @fn 0x0042FD00 void(s0)
extern "C" void cAI_Manager_t_InitRequest_0042FD00(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 0;
    AT(word_t, a1, 0x4) = 2;
    AT(word_t, a1, 0x8) = 8;
    AT(word_t, a1, 0xC) = 0;
    AT(float, a1, 0x1C) = 0.0f;
    AT(float, a1, 0x18) = 0.0f;
    AT(float, a1, 0x14) = 0.0f;
    AT(float, a1, 0x10) = 0.0f;
    AT(word_t, a1, 0x20) = 0;
    AT(float, a1, 0x30) = 0.0f;
    AT(word_t, a1, 0x24) = 0;
    AT(word_t, a1, 0x28) = 0;
    AT(word_t, a1, 0x2C) = 0;
    AT(word_t, a1, 0x34) = 0;
}

// @fn 0x0042FEA0 void(ecx,s0:b)
extern "C" void cAI_Manager_t_ClearRecentPosition_0042FEA0(cAI_Manager_t* self, uint8_t a1)
{
    AT(word_t, (uint8_t*)(((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)) + 0xA14), 0x0) = 0;
    AT(word_t, (uint8_t*)(((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)) + 0xA14), 0x4) = 0;
    AT(float, (uint8_t*)(((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)) + 0xA14), 0x14) = 0.0f;
    AT(float, (uint8_t*)(((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)) + 0xA14), 0x10) = 0.0f;
    AT(float, (uint8_t*)(((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)) + 0xA14), 0xC) = 0.0f;
    AT(float, (uint8_t*)(((word_t)self + (((uint8_t)a1 + ((uint8_t)a1 * 2)) * 8)) + 0xA14), 0x8) = 0.0f;
}

// @fn 0x00430030 void(ecx)
extern "C" void cAI_Manager_t_ResetEntityList_00430030(cAI_Manager_t* self)
{
    self->numNearbyEntities = (int8_t)((uint8_t)0);
    self->nextScanFrame = 0;
    self->scanInterval = 1;
    AT(word_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    AT(word_t, self, 0x2C) = 0;
    AT(word_t, self, 0x30) = 0;
    AT(word_t, self, 0x34) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    AT(word_t, self, 0x4C) = 0;
}

// @fn 0x00433C70 eax(s0)
extern "C" word_t GestureCallback_00433C70(word_t a1)
{
    return cAI_Manager_t_UpdateGesture_00433790(g_AiManager_006E5F78, a1);
}

// @fn 0x00434100 void(s0,s1,s2,s3,s4,s5)
extern "C" void cAI_Manager_t_ShutdownStatics_00434100(word_t a1, uint8_t* a2, word_t a3, word_t a4, word_t a5, word_t a6)
{
    PtrList_t_Clear_00605A80(a2);
}
