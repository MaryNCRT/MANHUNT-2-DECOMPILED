// Small straight-line functions of the ai code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/GraphArea_t.h"
#include "mh2/classes/GraphByteList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/aAI_CommsInstructions.h"
#include "mh2/classes/aAI_EntityInterface.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/modAI_Debug.h"
#include "mh2/classes/modAI_Memory.h"

extern "C" {
void GraphByteList_t_Free_00414B20(void*);
void PtrList_t_Clear_00605A80(void*);
void String_t_String_t_005FDA60(void*);
void cDBG_Debug_Dtor_0056ABA0(void*);
void aGEN_Memory_Dtor_0056ABF0(void*);
word_t CreateAITaskParams_0041C540();
void AIEntityManager_t_DeleteAllEntities_0041F8C0(void*);
uint8_t* AIEntityManager_t_CreateAIEntity_0041D920();
void AIEntity_t_InitPlayer_00424940(void*, word_t);
void AIEntityManager_t_AddEntry_0041F870(void*, word_t, void*);
void cAI_Pack_SetSubpackBoundaryDistance_00468460(void*, word_t, float);
void MemoryBufferedStream_Seek_0053ACB0(void*, word_t);
uint8_t* AllocSpeechRequest_004902B0();
void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(void*, word_t, word_t);
void CEScriptManager_SetOnHunterIdle_005DF380(void*, word_t);
word_t cAI_UniqueIdManager_t_NewId_004351A0(void*);
void AISpeechRequest_t_SetHandle_00425FD0(void*, word_t);
void AIEntity_t_QueueSpeechRequest_007ADFA0(void*, void*, word_t);
void AIEntity_t_StartReactionTimer_00422490(void*);
uint8_t* CreateCommand_0046D670(word_t);
void AITaskParams_t_SetAnimPurpose_00427840(void*, word_t);
void AITaskParams_t_SetAnimWaitMode_004278B0(void*, word_t);
void AITaskParams_t_SetDuration_00427C80(void*, word_t);
void AITaskParams_t_SetPhrase_0044895C(void*, word_t);
word_t AIEntity_t_SaySpeechWithParams0B_007AE480(void*, word_t, void*);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void*, word_t, word_t, word_t);
void aAI_CommsInstructions_aAI_CommsInstructions_007AB1F0(void*);
void cAI_CommsModule_Reset_007AE940(void*);
void aAI_CommsInstructions_ClearAll_0041CF00(void*);
void aAI_CommsInstructions_FreeAll_0041CF20(void*);
void cAI_CommsPrefix_Reset_00404120(void*);
extern uint8_t vt_modAI_Debug_0063BD84[];
extern uint8_t vt_modAI_Memory_0063BDA4[];
extern uint8_t vt_aAI_EntityInterface_0063BDDC[];
extern uint8_t g_0063BE5C[];
extern uint8_t vt_cAI_CommsModule_0063BF04[];
extern uint8_t vt_cAI_CommsPrefix_0063BF14[];
extern uint8_t g_00686454[];
extern uint8_t g_GraphAreas_006DE104[];
extern uint8_t g_DynamicLightNodes_006DE150[];
extern uint8_t g_006E4B1C[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiPeds_006E5A70[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint8_t g_AiFrameCounter_0075F71C[];
extern uint8_t g_Player_00789490[];
}
// @abi 0x00414B20 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x0056ABA0 void(ecx)
// @abi 0x0056ABF0 void(ecx)
// @abi 0x0041C540 eax()
// @abi 0x0041F8C0 void(ecx)
// @abi 0x0041D920 eax()
// @abi 0x00424940 void(ecx,s0)
// @abi 0x0041F870 void(ecx,s0,s1)
// @abi 0x00468460 void(ecx,s0,s1)
// @abi 0x0053ACB0 void(ecx,s0)
// @abi 0x004902B0 eax()
// @abi 0x00425F20 void(ecx,s0,s1)
// @abi 0x005DF380 eax(ecx,s0)
// @abi 0x004351A0 eax(ecx)
// @abi 0x00425FD0 void(ecx,s0)
// @abi 0x007ADFA0 eax(ecx,s0,s1)
// @abi 0x00422490 void(ecx)
// @abi 0x0046D670 eax(s0)
// @abi 0x00427840 void(ecx,s0)
// @abi 0x004278B0 void(ecx,s0)
// @abi 0x00427C80 void(ecx,s0)
// @abi 0x0044895C void(ecx,s0)
// @abi 0x007AE480 eax(ecx,s0,s1)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x007AB1F0 eax(ecx)
// @abi 0x007AE940 void(ecx)
// @abi 0x0041CF00 void(ecx)
// @abi 0x0041CF20 void(ecx)
// @abi 0x00404120 void(ecx)

// @fn 0x00414B10 eax(ecx)
extern "C" void* GraphByteList_t_GraphByteList_t_00414B10(GraphByteList_t* self)
{
    self->Data = nullptr;
    self->Count = 0;
    return self;
}

// @fn 0x00414ED0 eax()
extern "C" void* Graph_GetDynamicLightNodes_00414ED0()
{
    return g_DynamicLightNodes_006DE150;
}

// @fn 0x00414F00 eax(ecx,s0,s1:b)
extern "C" void* GraphPathRequest_t_Set_00414F00(GraphPathRequest_t* self, word_t a1, uint8_t a2)
{
    AT(float, self, 0xC) = 0.0f;
    self->MaxCost = a1;
    *(uint8_t*)&self->AllowPartial = (uint8_t)((uint8_t)a2);
    self->BestNode = nullptr;
    self->BestCost = 0;
    return self;
}

// @fn 0x004152C0 void(ecx)
extern "C" void Sub_004152C0(GraphConnection_t* self)
{
    GraphByteList_t_Free_00414B20(((uint8_t*)self + 0xA));
}

// @fn 0x004152D0 void(s0)
extern "C" void Graph_SetClimbCost_004152D0(word_t a1)
{
    AT(word_t, g_00686454, 0) = a1;
}

// @fn 0x004152E0 eax()
extern "C" word_t Graph_GetClimbCost_004152E0()
{
    return AT(word_t, g_00686454, 0);
}

// @fn 0x004152F0 eax(ecx)
extern "C" word_t GraphConnection_t_GetCost_004152F0(GraphConnection_t* self)
{
    return self->Cost;
}

// @fn 0x00418050 void()
extern "C" void Graph_ClearDynamicLightNodes_00418050()
{
    PtrList_t_Clear_00605A80(g_DynamicLightNodes_006DE150);
}

// @fn 0x00418890 eax(ecx)
extern "C" void* GraphArea_t_GraphArea_t_00418890(GraphArea_t* self)
{
    AT(word_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x34));
    AT(word_t, self, 0x3C) = 0;
    AT(word_t, self, 0x40) = 0;
    AT(word_t, self, 0x44) = 0;
    AT(word_t, self, 0x48) = 0;
    self->NumLinksAllocated = 0;
    AT(word_t, self, 0x14) = -1;
    AT(word_t, self, 0x18) = -1;
    AT(word_t, self, 0x1C) = -1;
    AT(word_t, self, 0x20) = -1;
    AT(word_t, self, 0x24) = -1;
    AT(word_t, self, 0x28) = -1;
    self->NumAreaIds = (uint8_t)((uint8_t)0);
    self->AllAreas = 0;
    return self;
}

// @fn 0x0041A370 eax(ecx)
extern "C" word_t GraphNode_t_GetArea_0041A370(GraphNode_t* self)
{
    return (self->AreaIndex * 76) + AT(word_t, g_GraphAreas_006DE104, 0);
}

// @fn 0x0041A380 eax(ecx,s0)
extern "C" word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t a1)
{
    return (a1 << 4) + ((word_t)self->Connections);
}

// @fn 0x0041A480 void(ecx)
extern "C" void GraphNode_t_ResetLight_0041A480(GraphNode_t* self)
{
    self->Light = self->DefaultLight;
}

// @fn 0x0041BE00 void(ecx)
extern "C" void Sub_0041BE00(modAI_Debug* self)
{
    self->vtable = (void**)vt_modAI_Debug_0063BD84;
    cDBG_Debug_Dtor_0056ABA0(self);
}

// @fn 0x0041BE70 void(ecx)
extern "C" void Sub_0041BE70(modAI_Memory* self)
{
    self->vtable = (void**)vt_modAI_Memory_0063BDA4;
    aGEN_Memory_Dtor_0056ABF0(self);
}

// @fn 0x0041CBB0 void(ecx)
extern "C" void Sub_0041CBB0(aAI_CommsInstructions* self)
{
    self->playing = 1;
    self->cursor = (uint8_t)((uint8_t)0);
    self->inLoop = 0;
    self->loopStart = (uint8_t)((uint8_t)0);
    self->loopListener = (uint8_t)((uint8_t)0);
}

// @fn 0x0041CBD0 void(ecx)
extern "C" void Sub_0041CBD0(aAI_CommsInstructions* self)
{
    self->playing = 0;
}

// @fn 0x0041CC30 void(ecx,s0:b)
extern "C" void aAI_CommsInstructions_ClearInstruction_0041CC30(aAI_CommsInstructions* self, uint8_t a1)
{
    AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x8) = 0;
}

// @fn 0x0041CC80 void(ecx,s0)
extern "C" void aAI_CommsInstructions_AppendInstruction_0041CC80(aAI_CommsInstructions* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + (self->numInstructions * 4)), 0x8) = a1;
    self->numInstructions = (uint8_t)((self->numInstructions + 1));
}

// @fn 0x0042F149 eax()
extern "C" word_t Sub_0042F149()
{
    return CreateAITaskParams_0041C540();
}

// @fn 0x0041CD30 void(ecx)
extern "C" void aAI_CommsInstructions_BeginLoop_0041CD30(aAI_CommsInstructions* self)
{
    uint8_t v1 = self->cursor;
    self->inLoop = 1;
    self->loopListener = 0;
    self->loopStart = (uint8_t)((uint8_t)v1);
}

// @fn 0x0041D160 eax(ecx)
extern "C" void* aAI_EntityInterface_aAI_EntityInterface_0041D160(aAI_EntityInterface* self)
{
    self->flags = 0;
    self->vtable = (void**)vt_aAI_EntityInterface_0063BDDC;
    return self;
}

// @fn 0x0041D190 void(ecx)
extern "C" void aAI_EntityInterface_ClearHasProjectile_0041D190(aAI_EntityInterface* self)
{
    self->flags = (uint32_t)((((word_t)self->flags) & -3));
}

// @fn 0x0041D290 void(ecx)
extern "C" void aAI_EntityInterface_ResetState_0041D290(aAI_EntityInterface* self)
{
    self->desiredWeaponKind = 4;
    self->flags = 0;
}

// @fn 0x0041D2D0 void(ecx,s0,s1,s2,s3)
extern "C" void AITask_t_SetTask_0041D2D0(AITask_t* self, word_t a1, word_t a2, word_t a3, uint8_t* a4)
{
    word_t v1 = AT(word_t, a4, 0x3C);
    self->entityId = a1;
    self->sourceId = a2;
    self->targetId = a3;
    self->params = (AITaskParams_t*)a4;
    self->paramsKind = v1;
}

// @fn 0x0041D300 eax(ecx)
extern "C" word_t AITask_t_GetTargetId_0041D300(AITask_t* self)
{
    return (word_t)self->targetId;
}

// @fn 0x0041D310 eax(ecx)
extern "C" word_t AITask_t_GetSourceId_0041D310(AITask_t* self)
{
    return (word_t)self->sourceId;
}

// @fn 0x0041D320 eax(ecx)
extern "C" word_t AITask_t_GetParamsType_0041D320(AITask_t* self)
{
    return (word_t)self->paramsKind;
}

// @fn 0x0041D330 eax(ecx)
extern "C" word_t AITask_t_DetachParams_0041D330(AITask_t* self)
{
    word_t v1 = ((word_t)self->params);
    self->params = nullptr;
    return v1;
}

// @fn 0x0041D740 void(ecx)
extern "C" void Sub_0041D740(AIEntityManager_t* self)
{
    self->defaultDistance = AT(float, g_0063BE5C, 0);
    self->playerAreaIndex = 255;
    self->deadCount = (uint8_t)((uint8_t)0);
    self->deadIdsFrame = 0;
    AT(word_t, self, 0x3BC) = 0;
}

// @fn 0x00431483 void(ecx,s0)
extern "C" void AIEntityManager_t_ClearSubpackAreas_00431483(AIEntityManager_t* self, uint8_t* a1)
{
    AT(uint8_t, ((uint8_t*)(((word_t)(a1 + 0xD) << 4) + (word_t)self) + (word_t)(a1 + 0xD)), 0x0) = 0;
}

// @fn 0x0041FBF0 void(ecx)
extern "C" void AIEntityManager_t_Shutdown_0041FBF0(AIEntityManager_t* self)
{
    AIEntityManager_t_DeleteAllEntities_0041F8C0(self);
    self->active = 0;
}

// @fn 0x00420050 void(ecx,s0)
extern "C" void AIEntityManager_t_AddPlayer_00420050(AIEntityManager_t* self, word_t a1)
{
    word_t v1 = AT(word_t, g_Player_00789490, 0);
    uint8_t* v2 = AIEntityManager_t_CreateAIEntity_0041D920();
    AIEntity_t_InitPlayer_00424940(v2, v1);
    AIEntityManager_t_AddEntry_0041F870(self, a1, v2);
}

// @fn 0x00420450 eax()
extern "C" void* IncrementAICounter_00420450()
{
    uint8_t* v1 = AT(uint8_t*, g_006E4B1C, 0);
    AT(uint8_t*, g_006E4B1C, 0) = (v1 + 0x1);
    return v1 + 0x1;
}

// @fn 0x00420460 void(ecx)
extern "C" void AIEntity_t_ClearLeader_00420460(AIEntity_t* self)
{
    self->leaderId = 0;
}

// @fn 0x00420660 void(ecx)
extern "C" void Sub_00420660(AIEntity_t* self)
{
    self->attackSoundFrame = (uint32_t)(AT(word_t, g_AiFrameCounter_0075F71C, 0));
}

// @fn 0x004208C0 void(ecx)
extern "C" void AIEntity_t_SetBeingExecuted_004208C0(AIEntity_t* self)
{
    self->beingExecuted = 1;
    AT(word_t, self, 0xD8) = 1;
}

// @fn 0x00420900 void(ecx)
extern "C" void Sub_00420900(AIEntity_t* self)
{
    self->flag1F4 = 1;
}

// @fn 0x00420910 void(ecx)
extern "C" void Sub_00420910(AIEntity_t* self)
{
    self->flag1F4 = 0;
    self->reactionRequested = 0;
    self->reactionTargetId = 0;
    self->reactionSpeechHandle = 0;
}

// @fn 0x00420B60 void(ecx,s0,s1)
extern "C" void Sub_00420B60(AIEntity_t* self, word_t a1, float a2)
{
    cAI_Pack_SetSubpackBoundaryDistance_00468460(((uint8_t*)self->pack), a1, a2);
}

// @fn 0x00420CC0 void(ecx,s0)
extern "C" void Sub_00420CC0(AIEntity_t* self, word_t a1)
{
    MemoryBufferedStream_Seek_0053ACB0(AT(uint8_t*, ((uint8_t*)self->senses), 0xC), a1);
}

// @fn 0x00421170 eax(ecx)
extern "C" word_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self)
{
    return ((word_t)self->alertState) == 3;
}

// @fn 0x00421850 void(ecx)
extern "C" void AIEntity_t_ClearSpeechQueue_00421850(AIEntity_t* self)
{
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
    AT(word_t, self, 0x50) = 0;
    AT(word_t, self, 0x54) = 0;
    AT(word_t, self, 0x58) = 0;
    AT(word_t, self, 0x5C) = 0;
    AT(word_t, self, 0x60) = 0;
    AT(word_t, self, 0x64) = 0;
    AT(word_t, self, 0x68) = 0;
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x70) = 0;
    AT(word_t, self, 0x74) = 0;
    AT(word_t, self, 0x78) = 0;
    AT(word_t, self, 0x7C) = 0;
    AT(word_t, self, 0x80) = 0;
    AT(word_t, self, 0x84) = 0;
    AT(word_t, self, 0x88) = 0;
    AT(word_t, self, 0x8C) = 0;
    AT(word_t, self, 0x90) = 0;
    AT(word_t, self, 0x94) = 0;
    AT(word_t, self, 0x98) = 0;
    AT(word_t, self, 0x9C) = 0;
    AT(word_t, self, 0xA0) = 0;
    self->speechRequestCount = (uint8_t)((uint8_t)0);
}

// @fn 0x00421B60 void(ecx)
extern "C" void AIEntity_t_ResetProximity_00421B60(AIEntity_t* self)
{
    self->proximityFrame = 0;
    self->proximityTimer = 0;
    AT(float, self, 0x144) = 0.0f;
    AT(float, self, 0x140) = 0.0f;
    AT(float, self, 0x13C) = 0.0f;
    AT(float, self, 0x138) = 0.0f;
    self->proximityPositionSet = (uint8_t)((uint8_t)0);
}

// @fn 0x00421B90 eax(ecx)
extern "C" word_t AIEntity_t_TakePedEvents_00421B90(AIEntity_t* self)
{
    uint8_t* v2 = AT(uint8_t*, (g_AiPeds_006E5A70 + (((word_t)self->id) * 4)), 0x0);
    word_t v3 = AT(word_t, v2, 0x328);
    AT(word_t, v2, 0x328) = 0;
    return v3;
}

// @fn 0x00421E90 void(ecx)
extern "C" void AIEntity_t_ClearVisibleEnemies_00421E90(AIEntity_t* self)
{
    AT(word_t, self, 0x14C) = 0;
    AT(word_t, self, 0x150) = 0;
    AT(word_t, self, 0x154) = 0;
    AT(word_t, self, 0x158) = 0;
    AT(word_t, self, 0x15C) = 0;
    AT(word_t, self, 0x160) = 0;
    AT(word_t, self, 0x164) = 0;
    AT(word_t, self, 0x168) = 0;
    AT(word_t, self, 0x16C) = 0;
    AT(word_t, self, 0x170) = 0;
    AT(word_t, self, 0x174) = 0;
    AT(word_t, self, 0x178) = 0;
    AT(word_t, self, 0x17C) = 0;
    AT(word_t, self, 0x180) = 0;
    AT(word_t, self, 0x184) = 0;
    AT(word_t, self, 0x188) = 0;
    AT(word_t, self, 0x18C) = 0;
    AT(word_t, self, 0x190) = 0;
    AT(word_t, self, 0x194) = 0;
    AT(word_t, self, 0x198) = 0;
    AT(word_t, self, 0x19C) = 0;
    AT(word_t, self, 0x1A0) = 0;
    AT(word_t, self, 0x1A4) = 0;
    AT(word_t, self, 0x1A8) = 0;
    self->visibleEnemyCount = (uint8_t)((uint8_t)0);
}

// @fn 0x00422670 eax(ecx)
extern "C" word_t AIEntity_t_GetSightState_00422670(AIEntity_t* self)
{
    return (word_t)self->sightState;
}

// @fn 0x004226A0 void(ecx,s0)
extern "C" void Sub_004226A0(AIEntity_t* self, word_t a1)
{
    self->sightStateFlag = a1;
}

// @fn 0x004226B0 eax(ecx)
extern "C" word_t Sub_004226B0(AIEntity_t* self)
{
    return (word_t)self->sightStateFlag;
}

// @fn 0x004242F2 eax(ecx)
extern "C" void* Sub_004242F2(void* self)
{
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x44) = 26;
    AT(word_t, self, 0x68) = 0;
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x0) = 0;
    return self;
}

// @fn 0x004244E0 void(ecx)
extern "C" void AIEntity_t_SayJoinAttack_004244E0(AIEntity_t* self)
{
    uint8_t* v1 = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(v1, ((word_t)self->id), 9);
    CEScriptManager_SetOnHunterIdle_005DF380(v1, 20);
    word_t v5 = cAI_UniqueIdManager_t_NewId_004351A0(g_AiUniqueIdManager_006E7250);
    self->reactionSpeechHandle = v5;
    AISpeechRequest_t_SetHandle_00425FD0(v1, v5);
    AIEntity_t_QueueSpeechRequest_007ADFA0(self, v1, 0);
    self->reactionRequested = 0;
    self->flag1F4 = 1;
    AIEntity_t_StartReactionTimer_00422490(self);
}

// @fn 0x00424FA0 void(ecx)
extern "C" void AIEntity_t_SayEnemyReaction_00424FA0(AIEntity_t* self)
{
    uint8_t* v1 = CreateCommand_0046D670(14);
    AITaskParams_t_SetAnimPurpose_00427840(v1, 4);
    AITaskParams_t_SetAnimWaitMode_004278B0(v1, 1);
    AITaskParams_t_SetDuration_00427C80(v1, 0);
    AITaskParams_t_SetPhrase_0044895C(v1, 53);
    word_t v7 = AIEntity_t_SaySpeechWithParams0B_007AE480(self, ((word_t)self->id), v1);
    word_t v8 = ((word_t)self->reactEnemyId);
    word_t v9 = ((word_t)self->id);
    self->reactSpeechHandle = v7;
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 12, AT(word_t, (g_AiPeds_006E5A70 + (v9 * 4)), 0x0), v8);
}

// @fn 0x00425D20 eax(ecx)
extern "C" word_t Sub_00425D20(cAI_CommsModule* self)
{
    return (word_t)self->method;
}

// @fn 0x00425DB0 eax(ecx)
extern "C" void* cAI_CommsModule_cAI_CommsModule_00425DB0(cAI_CommsModule* self)
{
    aAI_CommsInstructions_aAI_CommsInstructions_007AB1F0(self);
    self->vtable = (void**)vt_cAI_CommsModule_0063BF04;
    self->active = 0;
    cAI_CommsModule_Reset_007AE940(self);
    return self;
}

// @fn 0x00425DF0 void(ecx)
extern "C" void cAI_CommsModule_Init_00425DF0(cAI_CommsModule* self)
{
    cAI_CommsModule_Reset_007AE940(self);
    aAI_CommsInstructions_ClearAll_0041CF00(self);
    self->active = 1;
}

// @fn 0x00425E40 void(ecx)
extern "C" void cAI_CommsPrefix_Shutdown_00425E40(cAI_CommsPrefix* self)
{
    self->active = 0;
    aAI_CommsInstructions_FreeAll_0041CF20(self);
}

// @fn 0x00425E50 eax(ecx)
extern "C" word_t Sub_00425E50(cAI_CommsPrefix* self)
{
    return (word_t)self->groupSize;
}

// @fn 0x00425E80 eax(ecx)
extern "C" void* cAI_CommsPrefix_cAI_CommsPrefix_00425E80(cAI_CommsPrefix* self)
{
    aAI_CommsInstructions_aAI_CommsInstructions_007AB1F0(self);
    self->vtable = (void**)vt_cAI_CommsPrefix_0063BF14;
    self->active = 0;
    cAI_CommsPrefix_Reset_00404120(self);
    return self;
}

// @fn 0x00425EC0 void(ecx)
extern "C" void cAI_CommsPrefix_Init_00425EC0(cAI_CommsPrefix* self)
{
    cAI_CommsPrefix_Reset_00404120(self);
    aAI_CommsInstructions_ClearAll_0041CF00(self);
    self->active = 1;
}

// @fn 0x00425F70 eax(ecx,s0:b)
extern "C" word_t AISpeechRequest_t_GetListenerId_00425F70(AISpeechRequest_t* self, uint8_t a1)
{
    return AT(word_t, ((uint8_t*)self + ((uint8_t)a1 * 4)), 0x44);
}

// @fn 0x00425FA0 ax(ecx)
extern "C" uint16_t AISpeechRequest_t_GetListenerCount_00425FA0(AISpeechRequest_t* self)
{
    return self->listenerCount;
}
