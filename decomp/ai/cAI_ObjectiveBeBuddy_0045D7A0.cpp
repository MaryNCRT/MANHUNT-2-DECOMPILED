// The per-frame updates of two coordinators (cAI_CoordinateKillEnemy, cAI_CoordinateSearch), the
// node lists of the idle routines (AiRoutines_t), and the first part of cAI_ObjectiveBeBuddy's
// state machine: a buddy who follows a leader, retreats to dark nodes, speaks and picks enemies.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_CoordinateSearch.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_NodeQueue_t.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_SearchNode_t.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_MEMBERS = 16,
    MAX_KNOWN_ENEMIES = 32,
    NO_ENEMY = 0x20,
    LEVEL_NONE = 9,
    ACT_HIDE = 0x19,
    ANY_AREA = -1,
    NODE_QUEUE_SIZE = 0x80,
    MIN_SEARCH_SECONDS = 45,

    // AiSearchSpot_t::Flags
    SPOT_DARK = 1,
    SPOT_OBJECT = 2,

    // aAI_Coordinator slots
    SLOT_STATE_FREE = 0,  // (?)
    SLOT_STATE_1 = 1,

    // Choices of AiRoutines_t_FindRoutineByKind; this one stands for routine type 0
    CHOICE_PATH_ROUTINE = 1,

    COMMAND_SPEECH = 0xE,
    COMMAND_GENERIC_ACTION = 0x16,

    PRIORITY_COORDINATOR = 7,
    SPEECH_SEARCH = 4,
    SPEECH_KIND_DEFAULT = 0x13,
    PHRASE_TO_LEADER = 0x1D,

    EVENT_LEADER_IN_VIEW = 0x16,      // (?)
    EVENT_LEADER_OUT_OF_VIEW = 0x17,  // (?)

    PLAYER_PED_ID = 2,
    BODY_FLAG_800000 = 0x800000,
};

// cAI_ObjectiveBeBuddy::state
enum BuddyState {
    BUDDY_FOLLOW_LEADER = 1,
    BUDDY_PATH_TOWARDS_LEADER = 3,
    BUDDY_WAIT = 5,
    BUDDY_SPREAD_OUT = 6,
    BUDDY_RETREAT_NODE = 7,
    BUDDY_COMBAT_MELEE = 8,  // subpack stance 0 or 3
    BUDDY_COMBAT_GUN = 9,    // subpack stance 1 or 2
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" AIEntity_t* g_AiEntities_006E5B74[];
extern "C" uint8_t g_AiManager_006E5F78[];
extern "C" uint8_t g_AiIdentifierManager_006E5968[];
extern "C" uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern "C" uint8_t g_AiUniqueIdManager_006E7250[];
extern "C" AIContactInfo_t g_AiContactInfo_006E4AFC;

// Nodes with at most this much light are dark
extern "C" float g_DarkLightThreshold_00693878;
extern "C" uint8_t g_EmptyAreaCounter_00688390;

// Squared distances at which the buddy engages an enemy, and the radii of his combat commands
extern "C" float g_MeleeEngageDistanceSquared_00688398;
extern "C" float g_MeleeCombatRadius_006883A0;
extern "C" float g_GunEngageDistanceSquared_006883A4;
extern "C" float g_GunCombatRadius_006883AC;

// ---- Called functions ----

// @abi 0x00401000 eax()
extern "C" int32_t Random_00401000();
// @abi 0x0060D830 void(s0,s1,s2)
extern "C" void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
extern "C" void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA30 st0(s0)
extern "C" float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x005DFCC0 eax(s0,s1)
extern "C" int32_t TriggerEntityEvent_005DFCC0(void* entity, int32_t event);

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AA0 eax()
extern "C" word_t cGEN_Timer_t_GetTime_00569AA0();
// @abi 0x00569AB0 eax(s0)
extern "C" int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
extern "C" word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

// Graph nodes and paths

// @abi 0x0041A380 eax(ecx,s0)
extern "C" word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
// @abi 0x00416300 eax(s0,s1,s2,s3)
extern "C" GraphNode_t* Graph_GetNearestDarkNeighbour_00416300(GraphNode_t* node, const void* position,
                                                               GraphNode_t* exceptNode, int32_t acceptNode);
// @abi 0x00416E30 eax(s0,s1,s2,s3,s4,s5)
extern "C" int32_t Graph_CollectSearchSpots_00416E30(GraphNode_t* start, const void* position, float radius,
                                                     int32_t area, float maxLight, cAI_NodeQueue_t* spots);
// @abi 0x00417560 eax(s0,s1,s2)
extern "C" GraphNode_t* Graph_FindDarkNodeInRange_00417560(GraphNode_t* node, const void* position, float range);
// @abi 0x007A9F00 eax(s0,s1,s2)
extern "C" GraphNode_t* Graph_FindDarkNeighbour_007A9F00(GraphNode_t* node, const void* position, int32_t acceptNode);
// @abi 0x004378C0 eax(ecx)
extern "C" void* CGraphPath_GetCurrentNode_004378C0(CGraphPath* self);
// @abi 0x004C6AB0 void(ecx)
extern "C" void CGraphPath_StepForward_004C6AB0(CGraphPath* self);
// @abi 0x007A99E0 void(ecx)
extern "C" void CGraphPath_StepBackward_007A99E0(CGraphPath* self);

// Search spots and their queue

// @abi 0x00414E20 eax(ecx)
extern "C" GraphNode_t* AiSearchSpot_t_GetNode_00414E20(AiSearchSpot_t* self);
// @abi 0x00414E30 void(ecx,s0)
extern "C" void AiSearchSpot_t_SetObject_00414E30(AiSearchSpot_t* self, void* object);
// @abi 0x00414E40 eax(ecx)
extern "C" void* AiSearchSpot_t_GetObject_00414E40(AiSearchSpot_t* self);
// @abi 0x00414E60 st0(ecx)
extern "C" float AiSearchSpot_t_GetLight_00414E60(AiSearchSpot_t* self);
// @abi 0x00437A70 eax(ecx,s0:w)
extern "C" int32_t AiSearchSpot_t_HasFlags_00437A70(AiSearchSpot_t* self, uint16_t flags);
// Clears the first word; shared by several classes.
// @abi 0x00435190 void(ecx)
extern "C" void cAI_UniqueIdManager_t_Shutdown_00435190(void* self);
// @abi 0x00449E80 void(s0)
extern "C" void DeleteAISearchSpot_00449E80(AiSearchSpot_t* spot);
// @abi 0x004128A0 void(s0)
extern "C" void FreeSearchSpot_004128A0(AiSearchSpot_t* spot);
// @abi 0x00428480 eax(ecx)
extern "C" cAI_NodeQueue_t* cAI_NodeQueue_t_Constructor_00428480(cAI_NodeQueue_t* self);
// @abi 0x0045E440 void(ecx)
extern "C" void cAI_NodeQueue_t_Destructor_0045E440(cAI_NodeQueue_t* self);
// @abi 0x007C6760 void(ecx,s0:w)
extern "C" void cAI_NodeQueue_t_Init_007C6760(cAI_NodeQueue_t* self, uint16_t capacity);
// @abi 0x00415560 ax(ecx)
extern "C" uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self);
// @abi 0x004592D0 eax(ecx,s0)
extern "C" int32_t SearchQueue_t_Pop_004592D0(SearchQueue_t* self, AiSearchSpot_t** outSpot);

// Coordinators

// @abi 0x0043FD20 void(ecx)
extern "C" void aAI_Coordinator_UpdateControllers_0043FD20(aAI_Coordinator* self);
// @abi 0x0043FE30 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
// @abi 0x0043FE60 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t slot);
// @abi 0x0043FEC0 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotValue0C_0043FEC0(aAI_Coordinator* self, uint8_t slot, word_t value);
// @abi 0x0043FEF0 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotValue10_0043FEF0(aAI_Coordinator* self, uint8_t slot, word_t value);
// @abi 0x0043FF10 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_GetSlotValue10_0043FF10(aAI_Coordinator* self, uint8_t slot);
// @abi 0x00440050 eax(ecx,s0:b)
extern "C" word_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
// @abi 0x00440690 void(ecx,s0:b)
extern "C" void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
// @abi 0x00440800 void(s0)
extern "C" void RestoreEntityStamina_00440800(int32_t entityId);
// @abi 0x00440A90 void(ecx)
extern "C" void aAI_Coordinator_UpdateTaskWaits_00440A90(aAI_Coordinator* self);
// @abi 0x007BBDB0 void(ecx,s0:b,s1)
extern "C" void aAI_Coordinator_SetSlotTaskWait_007BBDB0(aAI_Coordinator* self, uint8_t slot, int32_t taskId);
// @abi 0x007C5750 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_UpdateLeadEntity_007C5750(cAI_CoordinateKillEnemy* self);
// @abi 0x0045D290 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_UpdateState_0045D290(cAI_CoordinateKillEnemy* self);
// @abi 0x007C4FA0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ReleaseFinishedMembers_007C4FA0(cAI_CoordinateKillEnemy* self);
// @abi 0x0045D5C0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_AssignMembers_0045D5C0(cAI_CoordinateKillEnemy* self);
// @abi 0x0045BB00 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_SendCombatComms_0045BB00(cAI_CoordinateKillEnemy* self);
// @abi 0x00449EE0 eax(ecx)
extern "C" int32_t cAI_CoordinateSearch_CheckTimeout_00449EE0(cAI_CoordinateSearch* self);
// @abi 0x004C39A0 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateSearch_CheckSlotDelay_004C39A0(cAI_CoordinateSearch* self, uint8_t slot);
// @abi 0x0045DA00 void(ecx,s0)
extern "C" void cAI_CoordinateSearch_ReadSearchParams_0045DA00(cAI_CoordinateSearch* self, int32_t searchIndex);
// @abi 0x0045DFD0 void(ecx,s0:b)
extern "C" void cAI_CoordinateSearch_AssignNearestNode_0045DFD0(cAI_CoordinateSearch* self, uint8_t slot);
// @abi 0x007C6810 void(ecx,s0,s1,s2)
extern "C" void cAI_CoordinateSearch_BuildNodes_007C6810(cAI_CoordinateSearch* self, void* centreNode,
                                                         const void* position, SearchQueue_t* spots);

// Speech

// @abi 0x004902B0 eax()
extern "C" AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x00425F20 void(ecx,s0,s1)
extern "C" void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId,
                                                                 int32_t priority);
// @abi 0x00426000 void(ecx,s0:b)
extern "C" void AISpeechRequest_t_SetNameId_00426000(AISpeechRequest_t* self, uint8_t nameId);
// @abi 0x004260C0 void(ecx,s0)
extern "C" void AISpeechRequest_t_AddListener_004260C0(AISpeechRequest_t* self, int32_t entityId);
// @abi 0x005DF380 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
// @abi 0x005DF390 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnStartStunned_005DF390(AISpeechRequest_t* self, int32_t uniqueId);
// @abi 0x004351A0 eax(ecx)
extern "C" word_t cAI_UniqueIdManager_t_NewId_004351A0(void* self);
// @abi 0x007ADFA0 void(ecx,s0,s1)
extern "C" void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
// @abi 0x007BC170 eax(s0,s1,s2)
extern "C" int32_t SendTrackedMessage_007BC170(int32_t entityId, AITaskParams_t* params, int32_t urgent);
// @abi 0x007BC240 eax(s0)
extern "C" int32_t SendTrackedMessage13_007BC240(int32_t entityId);

// Idle routines

// @abi 0x0042C222 eax(ecx,s0)
extern "C" void* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, void* aiEntity);
// @abi 0x0040EB00 void(ecx,s0)
extern "C" void AiRoutines_t_AddPatrolNodeUnique_0040EB00(AiRoutines_t* self, void* node);
// @abi 0x0042ADB0 void(ecx,s0)
extern "C" void AiRoutines_t_AllocAreaNodeLists_0042ADB0(AiRoutines_t* self, uint32_t capacity);
// @abi 0x00438540 void(ecx)
extern "C" void AiRoutines_t_ShufflePatrolNodes_00438540(AiRoutines_t* self);
// @abi 0x00444C90 void(ecx,s0)
extern "C" void AiRoutines_t_AddAreaNodeUnique_00444C90(AiRoutines_t* self, void* node);
// @abi 0x0045B20C eax(ecx,s0)
extern "C" int32_t AiRoutines_t_FindUnvisitedAreaNode_0045B20C(AiRoutines_t* self, void* node);
// @abi 0x0045F340 eax(ecx,s0)
extern "C" void* AiRoutines_t_RemoveUnvisitedAreaNode_0045F340(AiRoutines_t* self, uint32_t index);
// @abi 0x0045F3A0 void(ecx,s0)
extern "C" void AiRoutines_t_AddVisitedAreaNode_0045F3A0(AiRoutines_t* self, void* node);
// @abi 0x0045FAA0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindRoutineByKind_0045FAA0(AiRoutines_t* self, int32_t choice);
// @abi 0x007C6ED0 void(ecx,s0)
extern "C" void AiRoutines_t_AllocPatrolNodes_007C6ED0(AiRoutines_t* self, uint32_t capacity);

// Entities

// @abi 0x0051D2F0 eax(ecx)
extern "C" word_t Sub_0051D2F0(CAutoPed* self);
// @abi 0x0051E770 eax(ecx,s0)
extern "C" int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);
// @abi 0x0041D3F0 eax(ecx)
extern "C" Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x00420470 eax(ecx)
extern "C" void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
// @abi 0x00420490 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingMeleeWeapon_00420490(AIEntity_t* self);
// @abi 0x004204B0 eax(ecx)
extern "C" GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
// @abi 0x004204F0 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
// @abi 0x00420570 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
// @abi 0x004205D0 void(ecx,s0)
extern "C" void AIEntity_t_SetPedFlag20_004205D0(AIEntity_t* self, int32_t set);
// @abi 0x004205F0 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag20_004205F0(AIEntity_t* self);
// @abi 0x00420610 void(ecx,s0)
extern "C" void AIEntity_t_SetPedFlag40_00420610(AIEntity_t* self, int32_t set);
// @abi 0x00420630 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag40_00420630(AIEntity_t* self);
// @abi 0x00420CD0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x00422DC0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_IsEntityInViewDistance_00422DC0(AIEntity_t* self, int32_t otherId);
// @abi 0x007AD770 eax(ecx)
extern "C" int32_t AIEntity_t_IsUnarmedOrHoldingType10_007AD770(AIEntity_t* self);

// Managers

// @abi 0x0042F6D0 eax(ecx)
extern "C" word_t cAI_Manager_t_IsExecutionActive_0042F6D0(void* self);
// @abi 0x0042F7A0 eax(ecx,s0,s1,s2)
extern "C" word_t cAI_Manager_t_IsAnyHunterWithinRadius_0042F7A0(void* self, int32_t entityId, const Vec3* position,
                                                                 float radius);
// @abi 0x007B5560 al(ecx,s0,s1)
extern "C" uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* ids);
// @abi 0x00435160 eax(ecx,s0,s1,s2)
extern "C" AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId,
                                                                            int32_t enemyId, AIContactInfo_t* info);
// @abi 0x00427130 void(ecx)
extern "C" void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
// @abi 0x004AF830 void(s0)
extern "C" void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);

// Commands

// @abi 0x0046D670 eax(s0)
extern "C" void* CreateCommand_0046D670(word_t type);
// @abi 0x004272B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427720 void(ecx,s0)
extern "C" void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x00427840 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose);
// @abi 0x004278B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode);
// @abi 0x00427980 void(ecx,s0)
extern "C" void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
// @abi 0x00427AB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
// @abi 0x00427C80 void(ecx,s0)
extern "C" void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration);
// @abi 0x00427DB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x0044895C void(ecx,s0)
extern "C" void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase);

// Objectives

// @abi 0x0045E9A0 eax(ecx)
extern "C" word_t cAI_Goal_t_GetTargetId_0045E9A0(cAI_Goal_t* self);
// @abi 0x0045EA00 eax(ecx)
extern "C" word_t cAI_Goal_t_GetMemberId_0045EA00(cAI_Goal_t* self);
// @abi 0x004411E0 eax(ecx)
extern "C" void* aAI_Objective_CreateCoordinateGenericAction_004411E0(aAI_Objective* self);
// @abi 0x00441210 eax(ecx)
extern "C" void* aAI_Objective_CreateCoordinateGenericCombat_00441210(aAI_Objective* self);
// @abi 0x0042C1B6 void(ecx,s0)
extern "C" void cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(cAI_ObjectiveBeBuddy* self, int32_t trySpreadOut);
// @abi 0x00458310 void(ecx,s0:b)
extern "C" void cAI_ObjectiveBeBuddy_StartSlotTimer_00458310(cAI_ObjectiveBeBuddy* self, uint8_t slot);
// @abi 0x00460E20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461370 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461570 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ConsumeRepositionTimer_00461570(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461B20 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StopController_00461B20(cAI_ObjectiveBeBuddy* self);
// @abi 0x00461D60 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsLeaderCloserThan_00461D60(cAI_ObjectiveBeBuddy* self, float distance);
// @abi 0x007A5520 eax(esi)
extern "C" word_t cAI_ObjectiveBeBuddy_UpdateLeaderInCombatTimer_Part_007A5520(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C72B0 eax(ecx,s0:b)
extern "C" int32_t cAI_ObjectiveBeBuddy_ConsumeSlotTimer_007C72B0(cAI_ObjectiveBeBuddy* self, uint8_t slot);
// @abi 0x007C7380 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsBuddysTarget_007C7380(cAI_ObjectiveBeBuddy* self, int32_t enemyId);
// @abi 0x007C74D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ConsumeEngageTimer_007C74D0(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C75D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsFlagHeld_007C75D0(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C7620 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_HasFlagJustCleared_007C7620(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C7660 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartRepositionTimer_007C7660(cAI_ObjectiveBeBuddy* self);
// @abi 0x007C7810 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_IsAnyEnemyBuddysTarget_007C7810(cAI_ObjectiveBeBuddy* self);

// ---- Helpers ----

// The position inside the ped's clump, or null for an entity without a ped.
static const void* PedPosition(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? AT(uint8_t*, ped->clump, 0) + 0x70 : nullptr;
}

static float NodeLight(const GraphNode_t* node)
{
    return node->ForceLit != 0 ? 1.0f : node->Light;
}

// The connection with this index; null when there is none.
static GraphConnection_t* Connection(GraphNode_t* node, uint8_t index)
{
    return (GraphConnection_t*)GraphNode_t_GetConnection_0041A380(node, index);
}

// The queue's count is at the same offset as a sorted array's, so they share one function.
static uint16_t QueueCount(cAI_NodeQueue_t* queue)
{
    return SortedArray_t_GetCount_00415560((SortedArray_t*)queue);
}

static int32_t LeaderId(const cAI_ObjectiveBeBuddy* self)
{
    return (int32_t)cAI_Goal_t_GetTargetId_0045E9A0((cAI_Goal_t*)self->goal);
}

static int32_t BuddyId(const cAI_ObjectiveBeBuddy* self)
{
    return (int32_t)cAI_Goal_t_GetMemberId_0045EA00((cAI_Goal_t*)self->goal);
}

// ---- cAI_CoordinateKillEnemy ----

// Is any member ready to fight the enemy? The only caller ignores the answer, but the check also
// sets a word of each member who is hiding. (0045B910 in the original)
static bool CheckMembersReady(cAI_CoordinateKillEnemy* self)
{
    if ((self->state != 1 && self->state != 0) || self->count == 0) {
        return false;
    }
    int32_t enemyHasGun = 0;
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy) {
        enemyHasGun = AIEntity_t_IsHoldingGun_00420570(enemy);
    }

    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS && membersSeen != self->count; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        membersSeen++;
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == SLOT_STATE_1) {
            continue;
        }
        int32_t controllerType = (int32_t)aAI_Coordinator_GetSlotValue04_0043FE60(self, slot);  // (?)
        if (controllerType < 2 || (controllerType > 6 && controllerType != 8)) {
            continue;
        }
        CAutoPed* ped = g_AiPeds_006E5A70[entityId];
        if (!ped) {
            continue;
        }
        AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (!entity) {
            continue;
        }
        if (CAutoPed_HasActiveAct_0051E770(ped, ACT_HIDE)) {
            AT(int32_t, entity, 0x21C) = 1;
            int32_t sightLevel = AIEntity_t_GetSightLevel_00420CD0(entity, self->enemyId);
            if (sightLevel == LEVEL_NONE || sightLevel < 2) {
                continue;
            }
        }
        if (!Sub_0051D2F0(ped)) {
            return true;
        }
        int32_t memberHasGun = AIEntity_t_IsHoldingGun_00420570(entity);
        if (!enemyHasGun || memberHasGun) {
            return true;
        }
    }
    return false;
}

// Virtual.
// @fn 0x0045D7A0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_Update_0045D7A0(cAI_CoordinateKillEnemy* self)
{
    cAI_CoordinateKillEnemy_UpdateLeadEntity_007C5750(self);
    cAI_CoordinateKillEnemy_UpdateState_0045D290(self);
    cAI_CoordinateKillEnemy_ReleaseFinishedMembers_007C4FA0(self);
    cAI_CoordinateKillEnemy_AssignMembers_0045D5C0(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
    cAI_CoordinateKillEnemy_SendCombatComms_0045BB00(self);
    if (self->count != 0 && self->enemyId == PLAYER_PED_ID && (uint32_t)self->state <= 2) {
        CheckMembersReady(self);
    }
}

// ---- cAI_CoordinateSearch ----

// Drops the search nodes that are dark and directly linked, by at most 5 units, to the given one.
// @fn 0x0045DDB0 void(ecx,s0)
extern "C" void cAI_CoordinateSearch_DiscardNeighbourNodes_0045DDB0(cAI_CoordinateSearch* self,
                                                                    cAI_SearchNode_t* searchNode)
{
    if (!searchNode || !AiSearchSpot_t_HasFlags_00437A70((AiSearchSpot_t*)searchNode->spot, SPOT_DARK)) {
        return;
    }
    GraphNode_t* node = AiSearchSpot_t_GetNode_00414E20((AiSearchSpot_t*)searchNode->spot);
    if (!node) {
        return;
    }
    uint32_t numConnections = node->NumConnections;
    for (uint8_t i = 0; i < numConnections; i++) {
        const GraphConnection_t* connection = Connection(node, i);
        if (!connection || !connection->Node) {
            continue;
        }
        const GraphNode_t* neighbour = (const GraphNode_t*)connection->Node;
        if (self->maxLight < NodeLight(neighbour) || 5.0f < connection->Distance) {
            continue;
        }
        uint32_t numNodes = self->numNodes;
        for (uint32_t j = 0; j < numNodes; j++) {
            cAI_SearchNode_t* other = &((cAI_SearchNode_t*)self->nodes)[j];
            if (other->valid != 0 &&
                AiSearchSpot_t_HasFlags_00437A70((AiSearchSpot_t*)other->spot, SPOT_DARK) &&
                AiSearchSpot_t_GetNode_00414E20((AiSearchSpot_t*)other->spot) == neighbour) {
                other->valid = 0;
                break;
            }
        }
    }
}

// Drops the hiding objects that are gone or have entity flag 2, then gives every waiting member
// the nearest node to search.
// @fn 0x0045E4F0 void(ecx)
extern "C" void cAI_CoordinateSearch_UpdateMembers_0045E4F0(cAI_CoordinateSearch* self)
{
    for (uint16_t i = 0; i < self->numNodes; i++) {
        cAI_SearchNode_t* node = &((cAI_SearchNode_t*)self->nodes)[i];
        if (node->valid == 0 || !AiSearchSpot_t_HasFlags_00437A70((AiSearchSpot_t*)node->spot, SPOT_OBJECT)) {
            continue;
        }
        const CEntity* object = (const CEntity*)AiSearchSpot_t_GetObject_00414E40((AiSearchSpot_t*)node->spot);
        if (!object || (object->flags & 2) != 0) {
            node->valid = 0;
            AiSearchSpot_t_SetObject_00414E30((AiSearchSpot_t*)node->spot, nullptr);
        }
    }

    if (self->count == 0) {
        return;
    }
    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS && membersSeen != self->count; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        membersSeen++;
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == SLOT_STATE_1) {
            if (!cAI_CoordinateSearch_CheckSlotDelay_004C39A0(self, slot)) {
                continue;
            }
            cAI_CoordinateSearch_AssignNearestNode_0045DFD0(self, slot);
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == SLOT_STATE_FREE) {
            RestoreEntityStamina_00440800(entityId);
        }
    }
}

// Lets the leader tell the members which area to search, once. (0045D910 in the original)
// The header calls the coordinator's owner "pack", but it is the leader's AIEntity_t.
static void SendSearchComms(cAI_CoordinateSearch* self)
{
    if (self->commsPending == 0) {
        return;
    }
    self->commsPending = 0;
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, ((AIEntity_t*)self->pack)->id, PRIORITY_COORDINATOR);
    CEScriptManager_SetOnHunterIdle_005DF380(request, SPEECH_SEARCH);
    AISpeechRequest_t_SetNameId_00426000(request, ((GraphNode_t*)self->centreNode)->AreaIndex);
    int32_t uniqueId = (int32_t)cAI_UniqueIdManager_t_NewId_004351A0(g_AiUniqueIdManager_006E7250);
    CEScriptManager_SetOnStartStunned_005DF390(request, uniqueId);

    uint8_t listeners = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0 || !aAI_Coordinator_GetSlotValue10_0043FF10(self, slot)) {
            continue;
        }
        aAI_Coordinator_SetSlotValue10_0043FEF0(self, slot, 0);
        aAI_Coordinator_SetSlotValue0C_0043FEC0(self, slot, 1);
        aAI_Coordinator_SetSlotTaskWait_007BBDB0(self, slot, uniqueId);
        AISpeechRequest_t_AddListener_004260C0(request, entityId);
        listeners++;
        if (listeners == self->count) {
            break;
        }
    }
    AIEntity_t_QueueSpeechRequest_007ADFA0((AIEntity_t*)self->pack, request, 0);
}

// Virtual.
// @fn 0x0045E6B0 void(ecx)
extern "C" void cAI_CoordinateSearch_Update_0045E6B0(cAI_CoordinateSearch* self)
{
    if (self->count == 0 || cAI_CoordinateSearch_CheckTimeout_00449EE0(self)) {
        return;
    }
    cAI_CoordinateSearch_UpdateMembers_0045E4F0(self);
    aAI_Coordinator_UpdateControllers_0043FD20(self);
    aAI_Coordinator_UpdateTaskWaits_00440A90(self);
    SendSearchComms(self);
}

// Collects the places to search around the centre node (or around a point halfway between it and
// the given entity) and starts the time-out.
// @fn 0x0045E6F0 void(ecx,s0)
extern "C" void cAI_CoordinateSearch_GenerateNodes_0045E6F0(cAI_CoordinateSearch* self, int32_t searchIndex)
{
    cAI_CoordinateSearch_ReadSearchParams_0045DA00(self, searchIndex);

    cAI_NodeQueue_t spots;
    cAI_NodeQueue_t_Constructor_00428480(&spots);
    cAI_NodeQueue_t_Init_007C6760(&spots, NODE_QUEUE_SIZE);

    GraphNode_t* centre = (GraphNode_t*)self->centreNode;
    float radius = self->radius;
    if (self->radius == 0.0f) {
        radius = -1.0f;
    }
    int32_t area = ANY_AREA;
    if (self->restrictToArea != 0) {
        area = centre->AreaIndex;
    }

    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->entityId != 0) {
        const void* entityPosition = PedPosition(g_AiEntities_006E5B74[self->entityId]);
        Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&difference, entityPosition, centre);
        Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&half, &difference, 0.5f);
        Vec3_Sub_0060D830(&point, entityPosition, &half);
    } else {
        point.x = centre->Position.x;
        point.y = centre->Position.y;
        point.z = centre->Position.z;
        point.w = centre->PositionW;
    }

    if (Graph_CollectSearchSpots_00416E30(centre, &point, radius, area, self->maxLight, &spots)) {
        cAI_CoordinateSearch_BuildNodes_007C6810(self, centre, &point, (SearchQueue_t*)&spots);
    }
    // Spots that did not become nodes
    while (QueueCount(&spots) != 0) {
        AiSearchSpot_t* spot = nullptr;
        if (SearchQueue_t_Pop_004592D0((SearchQueue_t*)&spots, &spot)) {
            FreeSearchSpot_004128A0(spot);
        }
    }
    cAI_NodeQueue_t_Destructor_0045E440(&spots);

    uint32_t seconds = (uint32_t)self->timeoutSeconds;
    if (seconds != 0) {
        if (seconds < MIN_SEARCH_SECONDS) {
            seconds = MIN_SEARCH_SECONDS;
        }
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        self->timeoutTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// ---- AiRoutines_t ----

// Moves the dark neighbours of a dark node from the unvisited to the visited list. The node itself
// is left alone.
// @fn 0x0045F450 void(ecx,s0)
extern "C" void AiRoutines_t_MarkAreaNodeVisited_0045F450(AiRoutines_t* self, GraphNode_t* node)
{
    float darkLimit = g_DarkLightThreshold_00693878;
    if (darkLimit < NodeLight(node)) {
        return;
    }
    uint32_t numConnections = node->NumConnections;
    for (uint8_t i = 0; i < numConnections; i++) {
        const GraphConnection_t* connection = Connection(node, i);
        if (!connection || !connection->Node) {
            continue;
        }
        GraphNode_t* neighbour = (GraphNode_t*)connection->Node;
        if (darkLimit < NodeLight(neighbour)) {
            continue;
        }
        if (self->unvisitedCount == 0) {
            return;
        }
        int32_t index = AiRoutines_t_FindUnvisitedAreaNode_0045B20C(self, neighbour);
        if (index != -1) {
            AiRoutines_t_RemoveUnvisitedAreaNode_0045F340(self, (uint32_t)index);
            AiRoutines_t_AddVisitedAreaNode_0045F3A0(self, neighbour);
        }
    }
}

// Fills the list of nodes to visit around the anchor (or home) node. Radius -1 means the whole area
// of that node.
// @fn 0x00460250 void(ecx,s0)
extern "C" void AiRoutines_t_BuildAreaNodes_00460250(AiRoutines_t* self, float radius)
{
    cAI_NodeQueue_t spots;
    cAI_NodeQueue_t_Constructor_00428480(&spots);
    cAI_NodeQueue_t_Init_007C6760(&spots, NODE_QUEUE_SIZE);

    GraphNode_t* centre = (GraphNode_t*)self->anchorNode;
    if (!centre) {
        centre = (GraphNode_t*)self->homeNode;
    }
    float darkLimit = g_DarkLightThreshold_00693878;
    int32_t area = ANY_AREA;
    if (radius == -1.0f) {
        area = centre->AreaIndex;
    }
    cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, self->entity);

    uint32_t count = 0;
    if (Graph_CollectSearchSpots_00416E30(centre, centre, radius, area, darkLimit, &spots)) {
        count = QueueCount(&spots);
    }
    if (count == 0) {
        // Nothing found: only a counter that runs from 6 to 15
        g_EmptyAreaCounter_00688390++;
        if (g_EmptyAreaCounter_00688390 == 16) {
            g_EmptyAreaCounter_00688390 = 6;
        }
        cAI_NodeQueue_t_Destructor_0045E440(&spots);
        return;
    }

    AiRoutines_t_AllocAreaNodeLists_0042ADB0(self, count);
    while (QueueCount(&spots) != 0) {
        AiSearchSpot_t* spot = nullptr;
        SearchQueue_t_Pop_004592D0((SearchQueue_t*)&spots, &spot);
        if (AiSearchSpot_t_GetLight_00414E60(spot) != -1.0f) {
            AiRoutines_t_AddAreaNodeUnique_00444C90(self, AiSearchSpot_t_GetNode_00414E20(spot));
        }
        cAI_UniqueIdManager_t_Shutdown_00435190(spot);
        DeleteAISearchSpot_00449E80(spot);
    }
    cAI_NodeQueue_t_Destructor_0045E440(&spots);
}

// An entry of AiRoutines_t::pathNodes: word 0 is its graph node, word 18 is set when the character
// stops there on the way forward and clear for the way back (?). Entries of the way forward come first.
static void* PathEntryNode(const void* entry)
{
    return AT(void*, entry, 0);
}

static bool IsForwardEntry(const void* entry)
{
    return AT(int32_t, entry, 0x18) != 0;
}

static CGraphPath* IdlePath(AiRoutines_t* self)
{
    uint8_t routine = AiRoutines_t_FindRoutineByKind_0045FAA0(self, CHOICE_PATH_ROUTINE);
    return (CGraphPath*)self->routines[routine]->path;
}

// Walks the path from its first node. (0045FE60 in the original)
static uint8_t FindForwardInsertIndex(AiRoutines_t* self, const void* newEntry)
{
    if (self->pathNodeCount == 0) {
        return 0;
    }
    CGraphPath* path = IdlePath(self);
    if (!path) {
        return 0;
    }
    AT(void*, path, 0x10) = AT(void*, path, 0x8);  // current node = first node
    for (uint8_t i = 0; i < self->pathNodeCount; i++) {
        const void* entry = self->pathNodes[i];
        if (!IsForwardEntry(entry)) {
            return i;
        }
        const void* entryNode = PathEntryNode(entry);
        const void* newNode = PathEntryNode(newEntry);
        bool reachedEntry = false;
        do {
            const void* current = CGraphPath_GetCurrentNode_004378C0(path);
            if (current == newNode) {
                return i;
            }
            if (current == entryNode) {
                reachedEntry = true;
            }
            CGraphPath_StepForward_004C6AB0(path);
        } while (!reachedEntry);
    }
    return self->pathNodeCount;
}

// Skips the entries of the way forward, then walks the path back from its last node.
// (0045FF30 in the original)
static uint8_t FindBackwardInsertIndex(AiRoutines_t* self, const void* newEntry)
{
    if (self->pathNodeCount == 0) {
        return 0;
    }
    CGraphPath* path = IdlePath(self);
    if (!path) {
        return 0;
    }
    AT(void*, path, 0x10) = AT(void*, path, 0xC);  // current node = last node
    uint8_t i = 0;
    while (IsForwardEntry(self->pathNodes[i])) {
        i++;
        if (i == self->pathNodeCount) {
            return i;
        }
    }
    const void* newNode = PathEntryNode(newEntry);
    for (; i < self->pathNodeCount; i++) {
        const void* entryNode = PathEntryNode(self->pathNodes[i]);
        bool reachedEntry = false;
        do {
            const void* current = CGraphPath_GetCurrentNode_004378C0(path);
            if (current == newNode) {
                return i;
            }
            if (current == entryNode) {
                reachedEntry = true;
            }
            CGraphPath_StepBackward_007A99E0(path);
        } while (!reachedEntry);
    }
    return self->pathNodeCount;
}

// Where a new entry belongs in pathNodes, which is sorted by the order of the walk.
// @fn 0x004603A0 al(ecx,s0)
extern "C" uint8_t AiRoutines_t_FindPathNodeInsertIndex_004603A0(AiRoutines_t* self, void* entry)
{
    if (self->pathNodeCount == 0) {
        return 0;
    }
    return IsForwardEntry(entry) ? FindForwardInsertIndex(self, entry) : FindBackwardInsertIndex(self, entry);
}

// Fills the patrol list with the dark nodes around the anchor (or home) node, in random order.
// @fn 0x004603D0 void(ecx,s0)
extern "C" void AiRoutines_t_BuildPatrolNodes_004603D0(AiRoutines_t* self, float radius)
{
    cAI_NodeQueue_t spots;
    cAI_NodeQueue_t_Constructor_00428480(&spots);
    cAI_NodeQueue_t_Init_007C6760(&spots, NODE_QUEUE_SIZE);

    GraphNode_t* centre = (GraphNode_t*)self->anchorNode;
    if (!centre) {
        centre = (GraphNode_t*)self->homeNode;
    }
    float darkLimit = g_DarkLightThreshold_00693878;
    cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, self->entity);
    Graph_CollectSearchSpots_00416E30(centre, centre, radius, ANY_AREA, darkLimit, &spots);

    AiRoutines_t_AllocPatrolNodes_007C6ED0(self, QueueCount(&spots));
    self->patrolCount = 0;
    while (QueueCount(&spots) != 0) {
        AiSearchSpot_t* spot = nullptr;
        SearchQueue_t_Pop_004592D0((SearchQueue_t*)&spots, &spot);
        if (AiSearchSpot_t_HasFlags_00437A70(spot, SPOT_DARK)) {
            AiRoutines_t_AddPatrolNodeUnique_0040EB00(self, AiSearchSpot_t_GetNode_00414E20(spot));
        }
        cAI_UniqueIdManager_t_Shutdown_00435190(spot);
        DeleteAISearchSpot_00449E80(spot);
    }
    cAI_NodeQueue_t_Destructor_0045E440(&spots);
    AiRoutines_t_ShufflePatrolNodes_00438540(self);
}

// ---- cAI_ObjectiveBeBuddy ----

// Keeps ped flag 0x40 of the buddy equal to "the leader is within view distance" and triggers a
// script event when that changes.
// @fn 0x007C7140 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateBuddyThreat_007C7140(cAI_ObjectiveBeBuddy* self)
{
    AIEntity_t* buddy = g_AiEntities_006E5B74[BuddyId(self)];
    int32_t wasInView = AIEntity_t_HasPedFlag40_00420630(buddy);
    int32_t isInView = AIEntity_t_IsEntityInViewDistance_00422DC0(buddy, LeaderId(self));
    if (isInView == wasInView) {
        return;
    }
    void* entity = AIEntity_t_GetEntity_00420470(buddy);
    TriggerEntityEvent_005DFCC0(entity, isInView ? EVENT_LEADER_IN_VIEW : EVENT_LEADER_OUT_OF_VIEW);
    AIEntity_t_SetPedFlag40_00420610(buddy, isInView);
}

// The leader counts as fighting until 4 seconds after the player's body flag 0x800000 was last set.
// @fn 0x00435E50 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateLeaderInCombatTimer_00435E50(cAI_ObjectiveBeBuddy* self)
{
    if (self->leaderInCombat != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->leaderCombatExpiry)) {
            cAI_ObjectiveBeBuddy_UpdateLeaderInCombatTimer_Part_007A5520(self);  // leaderInCombat = 0
            self->leaderCombatExpiry = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    if (cAI_Manager_t_IsExecutionActive_0042F6D0(g_AiManager_006E5F78) || LeaderId(self) == 0) {
        return;
    }
    // Always the player, whoever the leader is
    const CPedPerception_t* perception = (const CPedPerception_t*)g_AiPeds_006E5A70[PLAYER_PED_ID]->perception;
    if ((perception->bodyFlags & BODY_FLAG_800000) != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        self->leaderCombatExpiry = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(4);
        self->leaderInCombat = 1;
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// Starts a controller that sends the buddy to a node.
static void StartMoveToNode(cAI_ObjectiveBeBuddy* self, GraphNode_t* node, BuddyState state)
{
    self->controller = aAI_Objective_CreateCoordinateGenericAction_004411E0(self);
    self->state = state;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    command->kind = 0x10;
    AITaskParams_t_SetContactLevel_00427980(command, 1);
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
}

// Sends the buddy to the nearest dark node next to his own, but never to the one the leader is at.
// Returns 0 if there is none.
// @fn 0x00460EE0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_StartPathTowardsLeader_00460EE0(cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = BuddyId(self);
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy) {
        return 0;
    }
    GraphNode_t* buddyNode = AIEntity_t_GetCurrentNode_004204B0(buddy);
    const void* buddyPosition = PedPosition(buddy);
    int32_t leaderId = LeaderId(self);
    if (leaderId == 0) {
        return 0;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (!leader) {
        return 0;
    }
    GraphNode_t* leaderNode = AIEntity_t_GetCurrentNode_004204B0(leader);
    GraphNode_t* node = Graph_GetNearestDarkNeighbour_00416300(buddyNode, buddyPosition, leaderNode, 0);
    if (!node) {
        return 0;
    }
    StartMoveToNode(self, node, BUDDY_PATH_TOWARDS_LEADER);
    return 1;
}

// Sends an unarmed buddy to a dark node within 9 units. Returns 0 if that is not possible.
// @fn 0x00461020 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_StartSpreadOut_00461020(cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = BuddyId(self);
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy || AIEntity_t_IsHoldingWeapon_004204F0(buddy)) {
        return 0;
    }
    GraphNode_t* buddyNode = AIEntity_t_GetCurrentNode_004204B0(buddy);
    GraphNode_t* node = Graph_FindDarkNodeInRange_00417560(buddyNode, PedPosition(buddy), 9.0f);
    if (!node) {
        return 0;
    }
    StartMoveToNode(self, node, BUDDY_SPREAD_OUT);
    return 1;
}

// Sends an unarmed buddy to a dark node next to his own. Returns 0 if that is not possible.
// @fn 0x004610F0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_StartRetreatNode_004610F0(cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = BuddyId(self);
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy || AIEntity_t_IsHoldingWeapon_004204F0(buddy)) {
        return 0;
    }
    GraphNode_t* buddyNode = AIEntity_t_GetCurrentNode_004204B0(buddy);
    GraphNode_t* node = Graph_FindDarkNeighbour_007A9F00(buddyNode, PedPosition(buddy), 0);
    if (!node) {
        return 0;
    }
    StartMoveToNode(self, node, BUDDY_RETREAT_NODE);
    return 1;
}

// While the buddy waits: true each time the reposition timer runs out and there is a dark node
// near him that the leader does not stand on.
// @fn 0x004615D0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldReposition_004615D0(cAI_ObjectiveBeBuddy* self)
{
    if (self->repositionTime == 0) {
        return 0;
    }
    if (self->state != BUDDY_WAIT) {
        self->repositionTime = 0;
        return 0;
    }
    if (!cAI_ObjectiveBeBuddy_ConsumeRepositionTimer_00461570(self)) {
        return 0;
    }
    cAI_ObjectiveBeBuddy_StartRepositionTimer_007C7660(self);
    int32_t buddyId = BuddyId(self);
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy || AIEntity_t_IsHoldingWeapon_004204F0(buddy)) {
        return 0;
    }
    GraphNode_t* buddyNode = AIEntity_t_GetCurrentNode_004204B0(buddy);
    const Vec3* buddyPosition = AIEntity_t_GetPosition_0041D3F0(buddy);
    GraphNode_t* node = Graph_FindDarkNodeInRange_00417560(buddyNode, buddyPosition, 9.0f);
    if (!node) {
        return 0;
    }
    int32_t leaderId = LeaderId(self);
    if (leaderId == 0) {
        return 0;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (!leader) {
        return 0;
    }
    return AIEntity_t_GetCurrentNode_004204B0(leader) != node;
}

// One time in three, for an unarmed buddy who follows or waits with no hunter within 30 units.
// @fn 0x00461690 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_ShouldSpeakToLeader_00461690(cAI_ObjectiveBeBuddy* self)
{
    if (self->slotStateTimer[self->buddySlot * 2 + 1] == 0) {
        cAI_ObjectiveBeBuddy_StartSlotTimer_00458310(self, self->buddySlot);
    } else {
        // The original ignores whether the timer has run out.
        cAI_ObjectiveBeBuddy_ConsumeSlotTimer_007C72B0(self, self->buddySlot);
    }
    if ((uint32_t)Random_00401000() % 100 >= 33) {
        return 0;
    }
    cAI_ObjectiveBeBuddy_StartSlotTimer_00458310(self, self->buddySlot);
    if (self->state != BUDDY_FOLLOW_LEADER && self->state != BUDDY_WAIT) {
        return 0;
    }
    int32_t buddyId = self->ids[self->buddySlot];
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy || AIEntity_t_IsHoldingWeapon_004204F0(buddy)) {
        return 0;
    }
    const Vec3* position = AIEntity_t_GetPosition_0041D3F0(buddy);
    if (!position) {
        return 0;
    }
    return cAI_Manager_t_IsAnyHunterWithinRadius_0042F7A0(g_AiManager_006E5F78, buddyId, position, 30.0f) == 0;
}

// Starts the combat controller against enemyId. (004611B0 and 00461210 in the original)
static void StartCombatController(cAI_ObjectiveBeBuddy* self, BuddyState state, const float* radius, int32_t kind)
{
    self->controller = aAI_Objective_CreateCoordinateGenericCombat_00441210(self);
    self->state = state;
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_GENERIC_ACTION);
    AITaskParams_t_SetSubjectId_00427AB0(command, self->enemyId);
    AITaskParams_t_SetRadius_00427DB0(command, *radius);
    command->kind = kind;
    CallThis<void>(VFUNC(self->controller, 0x20), self->controller, command, self);
}

// @fn 0x00461A10 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_StartCombat_00461A10(cAI_ObjectiveBeBuddy* self)
{
    switch (self->subpack->stance) {
    case 0:
    case 3:
        StartCombatController(self, BUDDY_COMBAT_MELEE, &g_MeleeCombatRadius_006883A0, 0xA);
        break;
    case 1:
    case 2:
        StartCombatController(self, BUDDY_COMBAT_GUN, &g_GunCombatRadius_006883AC, 0xB);
        break;
    }
}

// Plays the animation of the current speech routine, or for the default kind only tells the leader
// something, when the buddy feels like it.
// @fn 0x00461A40 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_SaySpeechLine_00461A40(cAI_ObjectiveBeBuddy* self)
{
    int32_t speechKind = ((AiRoutine_t*)self->speechRoutine)->kind;
    int32_t buddyId = self->ids[self->buddySlot];
    int32_t speakToLeader = cAI_ObjectiveBeBuddy_ShouldSpeakToLeader_00461690(self);

    if (speechKind == SPEECH_KIND_DEFAULT) {
        if (!speakToLeader) {
            self->speechRoutine = nullptr;
            self->speechTime = 0;
            return;
        }
        self->speechHandle = SendTrackedMessage13_007BC240(buddyId);
        return;
    }

    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_SPEECH);
    AITaskParams_t_SetAnimPurpose_00427840(command, speechKind);
    AITaskParams_t_SetAnimWaitMode_004278B0(command, 1);
    AITaskParams_t_SetDuration_00427C80(command, 1);
    if (speakToLeader) {
        AITaskParams_t_SetPhrase_0044895C(command, PHRASE_TO_LEADER);
    }
    self->speechHandle = SendTrackedMessage_007BC170(buddyId, command, 0);
}

// The id of the known enemy nearest to the buddy, and the squared distance to him; 0 for none.
// Enemies who are neither seen nor heard count only within 2 units.
// The header calls the objective's first field "pack", but it is the leader's AIEntity_t.
// @fn 0x00461B40 eax(ecx,s0)
extern "C" int32_t cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(cAI_ObjectiveBeBuddy* self, float* distanceSquared)
{
    *distanceSquared = 0.0f;
    int32_t ownerId = ((const AIEntity_t*)self->pack)->id;
    int32_t enemyIds[MAX_KNOWN_ENEMIES];
    uint8_t count =
        cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, ownerId, enemyIds);
    if (count == 0) {
        return 0;
    }
    const void* buddyPosition = PedPosition(g_AiEntities_006E5B74[BuddyId(self)]);

    float nearestDistance = 0.0f;
    uint8_t nearest = NO_ENEMY;
    for (uint8_t i = 0; i < count; i++) {
        AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
            g_AiLeaderMemoryManager_006E6D80, ownerId, enemyIds[i], &g_AiContactInfo_006E4AFC);
        if (!info) {
            continue;
        }
        const Vec3* position = info->position;
        int32_t hearingLevel = info->hearingLevel;
        int32_t sightLevel = info->sightLevel;
        AIContactInfo_t_ClearValid_00427130(info);
        DeleteAIContactInfo_004AF830(info);
        if (!position) {
            continue;
        }
        Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&difference, position, buddyPosition);
        float distance = Vec3_LengthSquared_0060DA30(&difference);
        if (nearest != NO_ENEMY && !(nearestDistance > distance)) {
            continue;
        }
        if (4.0f > distance || hearingLevel != LEVEL_NONE || sightLevel != LEVEL_NONE) {
            nearestDistance = distance;
            nearest = i;
        }
    }
    if (nearest == NO_ENEMY) {
        return 0;
    }
    *distanceSquared = nearestDistance;
    return enemyIds[nearest];
}

// The buddy may engage again after a second, or at once when the nearest enemy holds a gun.
// (00461E80 in the original)
static void StartEngageTimer(cAI_ObjectiveBeBuddy* self)
{
    bool delay = true;
    float distanceSquared;
    int32_t enemyId = cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(self, &distanceSquared);
    if (enemyId != 0) {
        delay = !AIEntity_t_IsHoldingGun_00420570(g_AiEntities_006E5B74[enemyId]);
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->engageTime =
        (int32_t)(delay ? cGEN_Timer_t_GetTimeFromNow_00569B70(1) : cGEN_Timer_t_GetTime_00569AA0());
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// State 10: nothing happens while the buddy's perception flag is held. Once it has cleared and the
// engage timer has run out he returns to the leader or waits.
// @fn 0x00462190 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateFlagHold_00462190(cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = BuddyId(self);
    if (cAI_ObjectiveBeBuddy_IsFlagHeld_007C75D0(self)) {
        return;
    }
    if (cAI_ObjectiveBeBuddy_HasFlagJustCleared_007C7620(self)) {
        StartEngageTimer(self);
        return;
    }
    if (!cAI_ObjectiveBeBuddy_ConsumeEngageTimer_007C74D0(self)) {
        return;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (cAI_ObjectiveBeBuddy_IsAnyEnemyBuddysTarget_007C7810(self)) {
        if (cAI_ObjectiveBeBuddy_IsLeaderCloserThan_00461D60(self, 4.0f)) {
            return;
        }
        cAI_ObjectiveBeBuddy_StopController_00461B20(self);
        AIEntity_t_SetPedFlag20_004205D0(buddy, 1);
        cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
        return;
    }
    cAI_ObjectiveBeBuddy_StopController_00461B20(self);
    if (AIEntity_t_HasPedFlag20_004205F0(buddy)) {
        cAI_ObjectiveBeBuddy_StartFollowLeader_00460E20(self);
    } else {
        cAI_ObjectiveBeBuddy_StartWaitForLeader_0042C1B6(self, 1);
    }
}

// Decides whether the buddy attacks the nearest enemy; if so stores him in enemyId and returns 1.
// With the wrong weapon for the stance the buddy only gets the stance applied again.
// @fn 0x004622A0 eax(ecx)
extern "C" int32_t cAI_ObjectiveBeBuddy_CheckEngageEnemy_004622A0(cAI_ObjectiveBeBuddy* self)
{
    int32_t buddyId = BuddyId(self);
    if (buddyId == 0) {
        return 0;
    }
    AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
    if (!buddy || AIEntity_t_IsUnarmedOrHoldingType10_007AD770(buddy)) {
        return 0;
    }
    float distanceSquared = 0.0f;
    int32_t enemyId = cAI_ObjectiveBeBuddy_FindNearestEnemy_00461B40(self, &distanceSquared);
    if (enemyId == 0) {
        return 0;
    }

    int32_t stance = self->subpack->stance;
    bool gunStance = stance == 1 || stance == 2;
    float maxDistanceSquared =
        gunStance ? g_GunEngageDistanceSquared_006883A4 : g_MeleeEngageDistanceSquared_00688398;
    if (maxDistanceSquared < distanceSquared) {
        return 0;
    }

    if (gunStance) {
        if (self->leaderInCombat == 0 || !AIEntity_t_IsHoldingGun_00420570(buddy)) {
            cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(self);
            return 0;
        }
    } else {
        if (!AIEntity_t_IsHoldingMeleeWeapon_00420490(buddy)) {
            cAI_ObjectiveBeBuddy_ApplyStanceToBuddy_00461370(self);
            return 0;
        }
        AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
        if (!enemy || AIEntity_t_IsHoldingGun_00420570(enemy)) {
            return 0;
        }
        int32_t shouldFight = cAI_ObjectiveBeBuddy_IsLeaderCloserThan_00461D60(self, 10.0f)
                                  ? self->leaderInCombat
                                  : cAI_ObjectiveBeBuddy_IsBuddysTarget_007C7380(self, enemyId);
        if (!shouldFight) {
            return 0;
        }
    }
    self->enemyId = enemyId;
    return 1;
}
