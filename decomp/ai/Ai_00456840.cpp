// AI group behaviour, the decisions of several pack coordinators and objectives:
//  - cAI_CoordinateGuard: a new enemy near the guarded place, and going towards it
//  - cAI_CoordinateIdle: what each idle member does this update
//  - cAI_CoordinateInvestigate: following the target while members go to look
//  - cAI_CoordinateKillEnemy: blind combat, and stepping round a thin obstacle
//  - cAI_CoordinateSearch: giving a member the nearest place to search
//  - cAI_ObjectiveBeBuddy, cAI_ObjectiveHuntEnemy: parts of their update
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/GraphPathRequest_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_CoordinateSearch.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_HelpRequest_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_ObjectiveBeBuddy.h"
#include "mh2/classes/cAI_ObjectiveHuntEnemy.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_SearchNode_t.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern cAI_Manager_t g_AiManager_006E5F78;
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint32_t g_AiFrameCounter_0075F71C;
extern int32_t g_UnloadedWorldResult_00704FF8;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;

int32_t Random_00401000();
GraphNode_t* AiSearchSpot_t_GetNode_00414E20(AiSearchSpot_t* self);
void* AiSearchSpot_t_GetObject_00414E40(AiSearchSpot_t* self);
void* GraphPathRequest_t_Set_00414F00(GraphPathRequest_t* self, uint32_t maxCost, uint8_t allowPartial);
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
void* Graph_FindLitNodeAwayFrom_00418160(void* node, const Vec4* position);
void CGraphPath_Dtor_004187B0(CGraphPath* self);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     GraphPathRequest_t* request);
void Vec3Normalise_0041A840(void* self);
int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
void* AIEntity_t_GetEntity_00420470(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
int32_t AIEntity_t_CanSeePosition_00420D70(AIEntity_t* self, int32_t targetId, int32_t* level);
AITaskParams_t* AIEntity_t_PickRandomIdleAction_00420F60(AIEntity_t* self, int32_t wantFlag10);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
float AIEntity_t_GetAngleToPosition_00422A00(AIEntity_t* self, const void* position);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
uint8_t cAI_Manager_t_GetDeadEntityIds_0042F610(cAI_Manager_t* self, int32_t* ids);
uint8_t cAI_CoordinateSearch_CountActiveMembers_004300A0(cAI_CoordinateSearch* self);
int32_t cAI_Manager_t_OfferHelp_00431E90(cAI_Manager_t* self, int32_t helperId, const Vec3* position);
int32_t cAI_Manager_t_IsEntityNearSeenPosition_004321C0(cAI_Manager_t* self, CEntity* entity, const Vec4* position);
int8_t cAI_Manager_t_CollectNearbyEntities_00433340(cAI_Manager_t* self);
void cAI_Manager_t_MarkEntitySeen_00433E10(cAI_Manager_t* self, CEntity* entity);
int32_t cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(void* self, int32_t leaderId, int32_t enemyId);
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
void cAI_UniqueIdManager_t_RemoveFinishedId_00435350(void* self, int32_t id);
int32_t cAI_CoordinateIdle_IsSlotStandIdle_00435770(cAI_CoordinateIdle* self, uint8_t slot);
void* AITaskParams_t_PopAction_0043765C(AITaskParams_t* self);
int32_t AiSearchSpot_t_HasFlags_00437A70(AiSearchSpot_t* self, uint16_t flags);
void cAI_LeaderMemoryManager_t_SetEnemyFlag64_00437EB0(void* self, int32_t leaderId, int32_t enemyId);
int32_t cAI_UniqueIdManager_t_IsFinished_0043AF00(void* self, int32_t id);
void aAI_Controller_SetAlertOnAdd_0043B510(aAI_Controller* self, int32_t alert);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, int32_t value);
int32_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, int32_t value);
int32_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t slot, aAI_Controller* controller);
int32_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
cAI_ControllerGoto* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerSearch_004401F0(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerStop_00440220(aAI_Coordinator* self);
void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetObjectiveDirty_004406E0(aAI_Coordinator* self);
void RestoreEntityStamina_00440800(int32_t entityId);
void aAI_Coordinator_AddEntity_00440950(aAI_Coordinator* self, int32_t entityId);
void aAI_Coordinator_UpdateRepeatedPosition_00440CA0(aAI_Coordinator* self);
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
uint8_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, int32_t* ids);
void aAI_Objective_SetSlotState_00441080(aAI_Objective* self, uint8_t slot, int32_t value);
int32_t aAI_Objective_GetSlotState_00441090(aAI_Objective* self, uint8_t slot);
int32_t aAI_Objective_TakeDirty_00441240(aAI_Objective* self);
void cAI_ControllerGoto_SetAvoidEnemies_00446E60(cAI_ControllerGoto* self, uint32_t avoid);
void cAI_ControllerGoto_SetArriveFacing_00446E70(cAI_ControllerGoto* self, const Vec4* facing);
int32_t cAI_Manager_t_GetHelpedRequestActive_00453E20(cAI_Manager_t* self, int32_t helperId);
int32_t cAI_CoordinateGuard_IsPositionSeenByMembers_00454800(cAI_CoordinateGuard* self, int32_t enemyId,
                                                             int32_t isSeen, int32_t isHeard, int32_t isNear,
                                                             int32_t isCertain, const Vec4* position);
int32_t cAI_CoordinateGuard_IsAnyMemberAtGuardPoint_00455BC0(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(cAI_CoordinateGuard* self, int32_t enemyId);
void* cAI_CoordinateGuard_FindGuardEdgePoint_00456310(cAI_CoordinateGuard* self, const Vec4* point, Vec4* out);
void cAI_CoordinateIdle_CreateIdleController_004585B0(cAI_CoordinateIdle* self, uint8_t slot);
void cAI_CoordinateIdle_StopEventIdle_004588E0(cAI_CoordinateIdle* self, uint8_t slot);
void cAI_CoordinateIdle_StartEventIdle_00458BB0(cAI_CoordinateIdle* self, uint8_t slot);
int32_t cAI_CoordinateKillEnemy_IsChasing_0045B020(cAI_CoordinateKillEnemy* self);
void cAI_CoordinateKillEnemy_StartCombat_0045BFD0(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(cAI_CoordinateKillEnemy* self, int32_t from,
                                                            int32_t to, cAI_Awareness_t* awareness);
int32_t cAI_CoordinateKillEnemy_HasLineOfSightToEnemy_0045C380(cAI_CoordinateKillEnemy* self,
                                                               cAI_Awareness_t* awareness);
int32_t IsDistanceInRange_0045C4E0(const Vec4* a, const Vec4* b);
int32_t cAI_CoordinateKillEnemy_IsSidestepClear_0045C560(cAI_CoordinateKillEnemy* self, const Vec4* nearHit,
                                                         const Vec4* farHit);
void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);
void cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact);
void cAI_CoordinateSearch_DiscardNeighbourNodes_0045DDB0(cAI_CoordinateSearch* self, cAI_SearchNode_t* searchNode);
int32_t cAI_Goal_t_GetTargetId_0045E9A0(void* self);
void cAI_ObjectiveBeBuddy_SetSlotState_00460C30(cAI_ObjectiveBeBuddy* self, uint8_t slot, int32_t value);
void cAI_ObjectiveBeBuddy_CancelSpeech_00461290(cAI_ObjectiveBeBuddy* self);
void cAI_ObjectiveBeBuddy_SaySpeechLine_00461A40(cAI_ObjectiveBeBuddy* self);
void cAI_ObjectiveHuntEnemy_StartGotoPed_004636C0(cAI_ObjectiveHuntEnemy* self, CEntity* entity);
cAI_HelpRequest_t* cAI_Manager_t_GetRequestByOwner_00463B30(cAI_Manager_t* self, int32_t ownerId, uint8_t start,
                                                            uint8_t* foundIndex);
void cAI_ObjectiveHuntEnemy_StopController_00464480(cAI_ObjectiveHuntEnemy* self);
void cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(cAI_ObjectiveHuntEnemy* self);
int32_t cAI_Subpack_GetIdleValueC_00468A80(cAI_Subpack* self);
void cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(void* self, int32_t leaderId, int32_t enemyId);
AITaskParams_t* CreateCommand_0046D670(int32_t type);
void DropPointToGround_0049D170(Vec4* point);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
void ClearQueryResults_004DD7B0();
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t duration);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_LengthSquared_0060DA30(const void* v);
CGraphPath* CGraphPath_CGraphPath_007AA630(CGraphPath* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
int32_t cAI_Manager_t_IsHelpRequestActive_007B4FC0(cAI_Manager_t* self, int32_t helperId);
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type);
void aAI_Objective_SendMessageTo_007BC2F0(aAI_Objective* self, int32_t entityId, int32_t priority,
                                          int32_t speechType);
void cAI_CoordinateGuard_AddEnemyCombat_007C34B0(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_AddEnemyGoto_007C3560(cAI_CoordinateGuard* self, int32_t enemyId, void* node,
                                               const float* position, int32_t useHighLimit);
void cAI_CoordinateGuard_AddEnemyGotoPoint_007C3660(cAI_CoordinateGuard* self, int32_t enemyId,
                                                    const float* position, int32_t useHighLimit);
void cAI_CoordinateGuard_AddEnemyApproach_007C36C0(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_AddEnemyWeaponResponse_007C3740(cAI_CoordinateGuard* self, int32_t enemyId);
int32_t cAI_CoordinateIdle_CanAssignSlot_007C39C0(cAI_CoordinateIdle* self, uint8_t slot);
void cAI_CoordinateKillEnemy_RemoveBlindController_007C5090(cAI_CoordinateKillEnemy* self);
int32_t cAI_CoordinateKillEnemy_IsArmedEnemySeen_007C5322(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness);
int32_t cAI_CoordinateKillEnemy_UpdateLostTimer_007C5630(cAI_CoordinateKillEnemy* self);
void cAI_ObjectiveBeBuddy_UpdateLookFlags_007C76C0(cAI_ObjectiveBeBuddy* self);
int32_t cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(cAI_ObjectiveHuntEnemy* self);
int32_t cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact,
                                                       int32_t searchType, int32_t reversePath, int32_t keepMembers);
void cAI_ObjectiveHuntEnemy_StartScriptedAction_007C87C0(cAI_ObjectiveHuntEnemy* self, int32_t actionArg);
}
// @abi 0x00401000 eax()
// @abi 0x00414E20 eax(ecx)
// @abi 0x00414E40 eax(ecx)
// @abi 0x00414F00 eax(ecx,s0,s1:b)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x00418160 eax(s0,s1)
// @abi 0x004187B0 void(ecx)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x0041A840 void(ecx)
// @abi 0x0041BE56 eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
// @abi 0x00420470 eax(ecx)
// @abi 0x004204B0 eax(ecx)
// @abi 0x00420D70 eax(ecx,s0,s1)
// @abi 0x00420F60 eax(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00422A00 st0(ecx,s0)
// @abi 0x00427130 void(ecx)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x004273A0 void(ecx,s0)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x004275E0 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427F10 void(ecx,s0)
// @abi 0x00428850 void(ecx)
// @abi 0x0042F610 al(ecx,s0)
// @abi 0x004300A0 al(ecx)
// @abi 0x00431E90 eax(ecx,s0,s1)
// @abi 0x004321C0 eax(ecx,s0,s1)
// @abi 0x00433340 al(ecx)
// @abi 0x00433E10 void(ecx,s0)
// @abi 0x00434950 eax(ecx,s0,s1)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x00435350 void(ecx,s0)
// @abi 0x00435770 eax(ecx,s0:b)
// @abi 0x0043765C eax(ecx)
// @abi 0x00437A70 eax(ecx,s0:w)
// @abi 0x00437EB0 void(ecx,s0,s1)
// @abi 0x0043AF00 eax(ecx,s0)
// @abi 0x0043B510 void(ecx,s0)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x0043C690 void(ecx,s0,s1)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE30 eax(ecx,s0:b)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x0043FE60 eax(ecx,s0:b)
// @abi 0x0043FE70 void(ecx,s0:b,s1)
// @abi 0x00440050 eax(ecx,s0:b)
// @abi 0x00440100 eax(ecx)
// @abi 0x004401F0 eax(ecx)
// @abi 0x00440220 eax(ecx)
// @abi 0x00440690 void(ecx,s0:b)
// @abi 0x004406E0 void(ecx)
// @abi 0x00440800 void(s0)
// @abi 0x00440950 void(ecx,s0)
// @abi 0x00440CA0 void(ecx)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x00440F70 al(ecx,s0)
// @abi 0x00441080 void(ecx,s0:b,s1)
// @abi 0x00441090 eax(ecx,s0:b)
// @abi 0x00441240 eax(ecx)
// @abi 0x00446E60 void(ecx,s0)
// @abi 0x00446E70 void(ecx,s0)
// @abi 0x00453E20 eax(ecx,s0)
// @abi 0x00454800 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x00455BC0 eax(ecx)
// @abi 0x00455E00 void(ecx,s0)
// @abi 0x00456310 eax(ecx,s0,s1)
// @abi 0x004585B0 void(ecx,s0:b)
// @abi 0x004588E0 void(ecx,s0:b)
// @abi 0x00458BB0 void(ecx,s0:b)
// @abi 0x0045B020 eax(ecx)
// @abi 0x0045BFD0 void(ecx)
// @abi 0x0045C070 eax(ecx,s0,s1,s2)
// @abi 0x0045C380 eax(ecx,s0)
// @abi 0x0045C4E0 eax(s0,s1)
// @abi 0x0045C560 eax(ecx,s0,s1)
// @abi 0x0045D8D2 void(ecx,s0)
// @abi 0x0045DCC0 void(ecx,s0)
// @abi 0x0045DDB0 void(ecx,s0)
// @abi 0x0045E9A0 eax(ecx)
// @abi 0x00460C30 void(ecx,s0:b,s1)
// @abi 0x00461290 void(ecx)
// @abi 0x00461A40 void(ecx)
// @abi 0x004636C0 void(ecx,s0)
// @abi 0x00463B30 eax(ecx,s0,s1:b,s2)
// @abi 0x00464480 void(ecx)
// @abi 0x00464550 void(ecx)
// @abi 0x00468A80 eax(ecx)
// @abi 0x00469270 void(ecx,s0,s1)
// @abi 0x0046D670 eax(s0)
// @abi 0x0049D170 void(s0)
// @abi 0x004AF830 void(s0)
// @abi 0x004D59C0 eax(ecx)
// @abi 0x004DD7B0 void()
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x007AA630 eax(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x007B4FC0 eax(ecx,s0)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x007BC040 void(ecx,s0,s1)
// @abi 0x007BC2F0 void(ecx,s0,s1,s2)
// @abi 0x007C34B0 void(ecx,s0)
// @abi 0x007C3560 void(ecx,s0,s1,s2,s3)
// @abi 0x007C3660 void(ecx,s0,s1,s2)
// @abi 0x007C36C0 void(ecx,s0)
// @abi 0x007C3740 void(ecx,s0)
// @abi 0x007C39C0 eax(ecx,s0:b)
// @abi 0x007C5090 void(ecx)
// @abi 0x007C5322 eax(ecx,s0)
// @abi 0x007C5630 eax(ecx)
// @abi 0x007C76C0 void(ecx)
// @abi 0x007C8240 eax(ecx)
// @abi 0x007C8720 eax(ecx,s0,s1,s2,s3)
// @abi 0x007C87C0 void(ecx,s0)

namespace {

const uint8_t kNumSlots = 16;  // also the slot returned when an entity is not a member

// Command types
enum { kCommandSenses = 0x14, kCommandParams = 0x15 };

// Controller kinds, kept beside the controller in the coordinator's list
enum { kControllerGoto = 9, kControllerStop = 0xB, kControllerSearch = 0xD };

enum { kGuardEnemyApproach = 2 };  // cAI_GuardEnemy_t::state

enum { kLevelNone = 9 };  // sight and hearing levels: 9 is none, else higher is surer

enum {
    kAnimPurposeNone = 0x22,
    kPhraseEnemyNear = 0xC,
    kWeaponSoundEnemyNear = 0xC,  // (?)
};

enum { kSpotHasObject = 2 };  // AiSearchSpot_t::Flags

// cAI_ObjectiveHuntEnemy::state
enum { kHuntNone = 0, kHuntKillEnemy = 1, kHuntSearch = 2, kHuntInvestigate = 3, kHuntFollowLeader = 8 };

// cAI_ObjectiveHuntEnemy::boundaryState
enum { kBoundaryOutside = 2, kBoundaryNoAreas = 3 };

// cAI_ObjectiveHuntEnemy looks at every eleventh member in one update
const uint32_t kStaggerStep = 11;

const Vec4* EntityPosition(const CEntity* entity)
{
    return &AT(const Vec4, *(uint8_t**)entity->clump, 0x70);
}

// Where the entity's ped stands; null when it has no ped.
const Vec4* PedPosition(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? EntityPosition(ped) : nullptr;
}

Vec4 RaisedBy(const Vec4* position, double height)
{
    Vec4 raised = *position;
    raised.y = (float)(raised.y + height);
    return raised;
}

float DistanceSquared(const Vec4* a, const Vec4* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    return Vec3_LengthSquared_0060DA30(&delta);
}

// The pack's word at 10 is used as the leader's id.
int32_t LeaderId(const cAI_Pack* pack)
{
    return pack->active;
}

// Hands the controller its instructions; it takes them over.
void SetInstructions(aAI_Controller* controller, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    CallThis<void>(VFUNC(controller, 0x2C), controller, params, coordinator);
}

int32_t TimeFromNow(int32_t duration)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t time = cGEN_Timer_t_GetTimeFromNow_00569B70(duration);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return time;
}

bool HasPassed(int32_t time)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    bool passed = cGEN_Timer_t_HasPassed_00569AB0(time) != 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return passed;
}

}  // namespace

// ---- cAI_CoordinateGuard ----

// Sends a controller towards where the enemy was perceived: to the edge of a large guarded area, or
// back to the guarded place of a small one. When the area is small and a member already stands at
// the guarded place, the members stop there instead.
// @fn 0x00456840 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StartApproach_00456840(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = ((cAI_GuardEnemy_t*)self->enemies)[enemyIndex];
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack), enemy.entityId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return;
    }
    const Vec4* knownPosition = (const Vec4*)info->position;
    bool isClearlySeen = info->sightLevel != kLevelNone && info->sightLevel >= 2;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    Vec4* enemyPosition = (Vec4*)enemy.position;
    *enemyPosition = *knownPosition;

    aAI_Controller* controller;
    int32_t leaveDelay;
    if (self->isLargeRadius || !cAI_CoordinateGuard_IsAnyMemberAtGuardPoint_00455BC0(self)) {
        cAI_ControllerGoto* gotoController = aAI_Coordinator_CreateControllerGoto_00440100(self);
        controller = gotoController;
        aAI_Coordinator_AddController_007BC040(self, controller, kControllerGoto);
        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
        void* node;
        if (self->isLargeRadius) {
            node = cAI_CoordinateGuard_FindGuardEdgePoint_00456310(self, enemyPosition, &target);
            enemy.node = node;
        } else {
            node = self->guardNode;
            target = *(const Vec4*)self->guardPosition;
        }
        DropPointToGround_0049D170(&target);
        AITaskParams_t_SetNode_004272B0(params, node);
        AITaskParams_t_SetPosition_00427460(params, &target);
        AITaskParams_t_SetMoveSpeedKind_00427720(params, 0);
        SetInstructions(controller, params, self);
        aAI_Controller_SetAlertOnAdd_0043B510(controller, 1);
        if (!isClearlySeen && self->isLargeRadius) {
            aAI_Controller_SetReactionType_0043B520(controller, 1);
        }
        cAI_ControllerGoto_SetArriveFacing_00446E70(gotoController, enemyPosition);
        cAI_ControllerGoto_SetAvoidEnemies_00446E60(gotoController, 1);
        *(Vec4*)enemy.position44 = target;
        leaveDelay = 0x78;
    } else {
        controller = aAI_Coordinator_CreateControllerStop_00440220(self);
        aAI_Coordinator_AddController_007BC040(self, controller, kControllerStop);
        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        AITaskParams_t_SetStopMode_0045D8D2(params, 3);
        AITaskParams_t_SetPosition_00427460(params, enemyPosition);
        SetInstructions(controller, params, self);
        leaveDelay = 5;
    }

    enemy.leaveTimer = TimeFromNow(leaveDelay);
    enemy.leaveTimerSet = 0;
    enemy.controller = controller;
    enemy.controllerType = kControllerGoto;  // for the stop controller too
    enemy.state = kGuardEnemyApproach;
    enemy.seen = 1;
}

// Takes a newly perceived enemy into the guard's list and chooses the response: fight it when it is
// near and surely perceived, answer with weapons when it is further off, else go and look.
// @fn 0x00458110 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_AddNewEnemy_00458110(cAI_CoordinateGuard* self, int32_t enemyId)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack), enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return;
    }
    GraphNode_t* node = info->node;
    int32_t hearingLevel = info->hearingLevel;
    int32_t sightLevel = info->sightLevel;
    const Vec4* position = (const Vec4*)info->position;
    int32_t useHighLimit = (info->flags & 0x8) != 0 && (info->flags & 0x10) == 0;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    if (!position) {
        return;
    }

    int32_t isSeen = 0;
    int32_t isHeard = 0;
    int32_t isCertain = 0;
    if (sightLevel != kLevelNone && sightLevel >= 1) {
        isSeen = 1;
        isCertain = sightLevel >= 2;
    }
    if (!isCertain && hearingLevel != kLevelNone && hearingLevel >= 2) {
        isHeard = 1;
        isCertain = hearingLevel >= 3;
    }
    if (!isSeen && !isHeard) {
        return;
    }

    int32_t isNear = self->engageRadiusSq > Vec3DistanceSquared_00415C60(self->guardPosition, position);
    if (!cAI_CoordinateGuard_IsPositionSeenByMembers_00454800(self, enemyId, isSeen, isHeard, isNear, isCertain,
                                                              position)) {
        return;
    }

    int32_t stance = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    bool goToNode = stance == 0 || stance == 3;
    if (isCertain) {
        if (isNear) {
            cAI_CoordinateGuard_AddEnemyCombat_007C34B0(self, enemyId);
        } else {
            cAI_CoordinateGuard_AddEnemyWeaponResponse_007C3740(self, enemyId);
        }
        cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(self, enemyId);
    } else if (goToNode) {
        cAI_CoordinateGuard_AddEnemyGoto_007C3560(self, enemyId, node, (const float*)position, useHighLimit);
    } else if (isNear) {
        cAI_CoordinateGuard_AddEnemyGotoPoint_007C3660(self, enemyId, (const float*)position, useHighLimit);
    } else {
        cAI_CoordinateGuard_AddEnemyApproach_007C36C0(self, enemyId);
    }
}

// ---- cAI_CoordinateIdle ----

// Gives each member something to do while idle: an event idle when somebody it can help asks for it
// (or while its request lasts), else an ordinary idle controller.
// @fn 0x007C3B30 void(ecx)
extern "C" void cAI_CoordinateIdle_UpdateMembers_007C3B30(cAI_CoordinateIdle* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        }

        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (member && member->inEventIdle) {
            if (!cAI_Manager_t_IsHelpRequestActive_007B4FC0(&g_AiManager_006E5F78, memberId)) {
                aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
                cAI_CoordinateIdle_StopEventIdle_004588E0(self, slot);
            } else {
                AIEntity_t_SetAlertState_00421130(member, 1);
                if (cAI_Manager_t_GetHelpedRequestActive_00453E20(&g_AiManager_006E5F78, memberId)) {
                    aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
                    cAI_CoordinateIdle_StartEventIdle_00458BB0(self, slot);
                }
            }
        } else if (member) {
            if (aAI_Coordinator_GetSlotValue04_0043FE60(self, slot) == 1) {
                aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
                AIEntity_t_SetAlertState_00421130(member, 0);
            }
            int32_t scriptWord = member->scriptWordDC;
            int32_t canAssign = cAI_CoordinateIdle_CanAssignSlot_007C39C0(self, slot);
            if (scriptWord == 0 && canAssign &&
                cAI_Manager_t_OfferHelp_00431E90(&g_AiManager_006E5F78, memberId,
                                                 AIEntity_t_GetPosition_0041D3F0(member))) {
                aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
                cAI_CoordinateIdle_StartEventIdle_00458BB0(self, slot);
            } else {
                AIEntity_t_SetAlertState_00421130(member, 0);
            }
        }

        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == 1) {
            cAI_CoordinateIdle_CreateIdleController_004585B0(self, slot);
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == 0) {
            RestoreEntityStamina_00440800(memberId);
            if (member && (member->idleScriptedWeapon || member->lookAtActive) &&
                !cAI_CoordinateIdle_IsSlotStandIdle_00435770(self, slot)) {
                aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
            }
        }
    }
}

// ---- cAI_CoordinateInvestigate ----

// Follows the investigated target. Nothing more happens while it is over 3.5 units from the position
// under investigation, or when it moved more than that since the last look. One that stayed near,
// within 9 units of the member and in view or in reach of it, is called out and ends the investigation.
// @fn 0x0045A670 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_UpdateTargetTracking_0045A670(cAI_CoordinateInvestigate* self,
                                                                        int32_t memberId)
{
    AIEntity_t* target = g_AiEntities_006E5B74[self->enemyId];
    if (!target) {
        return;
    }
    const Vec4* position = PedPosition(target);
    Vec4* tracked = (Vec4*)self->trackedPosition;
    if (g_AiEntities_006E5B74[memberId]) {
        AT(Vec4, self, 0x2BC) = *tracked;   // positionB
        AT(Vec4, self, 0x2AC) = *position;  // positionA
        aAI_Coordinator_UpdateRepeatedPosition_00440CA0(self);
    }

    const Vec4* searched = (const Vec4*)self->targetPosition;
    if (DistanceSquared(position, searched) > 12.25f) {
        *tracked = *searched;
        return;
    }
    float movedSq = DistanceSquared(position, tracked);
    *tracked = *position;
    if (movedSq > 12.25f) {
        if (movedSq <= 64.0f && HasPassed(self->runTimer)) {
            self->value378 = 1;
        }
        return;
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->runTimer)) {
        self->value378 = 1;
    }
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    if (!member) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }
    const Vec4* memberPosition = (const Vec4*)AIEntity_t_GetPosition_0041D3F0(member);
    float distanceSq = Vec3DistanceSquared_00415C60(memberPosition, position);
    if (81.0f < distanceSq) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    void* litNode = Graph_FindLitNodeAwayFrom_00418160(self->targetNode, memberPosition);
    Vec4 eyes = RaisedBy(memberPosition, 1.0);
    // World that is not loaded counts as blocking during this test.
    bool oldResult = g_UnloadedWorldResult_00704FF8 != 0;
    g_UnloadedWorldResult_00704FF8 = 1;
    bool isBlocked = IsLineBlocked_00416420(&eyes, (const Vec4*)litNode, false) != 0;
    g_UnloadedWorldResult_00704FF8 = oldResult;
    if (isBlocked) {
        // Not in view: it must be within 5 units, with a way to walk there.
        if (distanceSq > 25.0) {
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return;
        }
        CGraphPath path;
        CGraphPath_CGraphPath_007AA630(&path);
        int32_t connectionFlags = 3;
        CAutoPed* ped = (CAutoPed*)AIEntity_t_GetEntity_00420470(member);
        if (ped && ped->targetingState == 2) {
            connectionFlags = 0x23;
        }
        GraphNode_t* from = AIEntity_t_GetCurrentNode_004204B0(member);
        GraphNode_t* to = AIEntity_t_GetCurrentNode_004204B0(target);
        GraphPathRequest_t request;
        GraphPathRequest_t_Set_00414F00(&request, 0xF, 1);
        int32_t found = CGraphPath_FindPath_0041A180(&path, from, to, connectionFlags, &request);
        CGraphPath_Dtor_004187B0(&path);
        if (!found) {
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return;
        }
    }

    // The original passes the coordinator where a controller is expected; Speak does not use it.
    aAI_Controller_Speak_007B91B0(self, memberId, kAnimPurposeNone, kPhraseEnemyNear);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kWeaponSoundEnemyNear,
                                                   g_AiPeds_006E5A70[memberId], self->enemyId);
    self->done = 1;
    self->value378 = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// ---- cAI_CoordinateKillEnemy ----

// One update of blind combat (state 0). Reports an armed enemy that is seen, goes over to ordinary
// combat when the enemy is perceived well enough, and otherwise gives the attack up.
// @fn 0x007C59D0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_UpdateBlindCombat_007C59D0(cAI_CoordinateKillEnemy* self,
                                                                   cAI_Awareness_t* awareness)
{
    if (awareness->flags & 4) {
        return;
    }
    int32_t isTimerRunning = cAI_CoordinateKillEnemy_UpdateLostTimer_007C5630(self);
    if (isTimerRunning && cAI_CoordinateKillEnemy_HasLineOfSightToEnemy_0045C380(self, awareness)) {
        return;
    }

    if (cAI_CoordinateKillEnemy_IsArmedEnemySeen_007C5322(self, awareness)) {
        cAI_LeaderMemoryManager_t_SetEnemyFlag64_00437EB0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack),
                                                          self->enemyId);
        AITaskParams_t* report = CreateCommand_0046D670(kCommandSenses);
        AITaskParams_t_SetSenseKind_00427F10(report, 3);
        cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack),
                                                             self->enemyId, report);
        cAI_LeaderMemoryManager_t_SetEnemyFlag38_00469270(g_AiLeaderMemoryManager_006E6D80, LeaderId(self->pack),
                                                          self->enemyId);
        return;
    }

    if (cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 1, awareness) ||
        cAI_CoordinateKillEnemy_IsThresholdReached_0045C070(self, 3, 2, awareness)) {
        cAI_CoordinateKillEnemy_RemoveBlindController_007C5090(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }
    if (isTimerRunning) {
        return;
    }
    if (awareness->seenLevel == 1 && awareness->sourceEntityId == 0) {
        cAI_CoordinateKillEnemy_RemoveBlindController_007C5090(self);
        cAI_CoordinateKillEnemy_StartCombat_0045BFD0(self);
        return;
    }

    cAI_CoordinateKillEnemy_RemoveBlindController_007C5090(self);
    if (self->count > 0) {
        for (int32_t slot = 0; slot < kNumSlots; slot++) {
            int32_t memberId = self->ids[slot];
            if (memberId != 0) {
                cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kWeaponSoundEnemyNear,
                                                               g_AiPeds_006E5A70[memberId], self->enemyId);
            }
        }
    }
    aAI_Coordinator_SetObjectiveDirty_004406E0(self);
}

// Whether the entity can get a view of the enemy by stepping sideways: a single thin obstacle stands
// between them (found by a line test from each side) and one of its two sides is clear. Leaves the
// directions and the sidestep in the coordinator.
// @fn 0x0045C9F0 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateKillEnemy_CanSidestepObstacle_0045C9F0(cAI_CoordinateKillEnemy* self,
                                                                        int32_t entityId)
{
    if (entityId == 0) {
        return 0;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return 0;
    }
    const Vec4* position = PedPosition(entity);
    if (!position) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (!enemy) {
        return 0;
    }
    const Vec4* enemyPosition = (const Vec4*)AIEntity_t_GetPosition_0041D3F0(enemy);
    if (!enemyPosition || Vec3DistanceSquared_00415C60(position, enemyPosition) > 225.0) {
        return 0;
    }

    Vec4 from = RaisedBy(position, 1.5);
    Vec4 to = RaisedBy(enemyPosition, 1.5);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &from, &to);
    ClearQueryResults_004DD7B0();
    if (!ColLine_t_HitWorldAll_004D59C0(&line) || g_QueryResultCount_0070526C > 1) {
        return 0;
    }
    Vec4 nearHit = AT(const Vec4, g_QueryResults_00705268[0], 0x00);  // the hit's point

    ColLine_t reverseLine;
    ColLine_t_ColLine_t_00415CF0(&reverseLine, &to, &from);
    ClearQueryResults_004DD7B0();
    if (!ColLine_t_HitWorldAll_004D59C0(&reverseLine) || g_QueryResultCount_0070526C > 1) {
        return 0;
    }
    Vec4 farHit = AT(const Vec4, g_QueryResults_00705268[0], 0x00);
    if (!IsDistanceInRange_0045C4E0(&nearHit, &farHit)) {
        return 0;
    }

    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4* through = (Vec4*)self->throughDirection;
    Vec4* back = (Vec4*)self->backDirection;
    Vec4* offset = (Vec4*)self->sidestepOffset;
    *through = zero;
    *back = zero;
    self->sidestepDistance = 0.0f;
    *offset = zero;
    Vec3_Sub_0060D830(through, &farHit, &nearHit);
    Vec3Normalise_0041A840(through);
    Vec3_Sub_0060D830(back, &nearHit, &farHit);
    Vec3Normalise_0041A840(back);

    // Half a unit to one side, then to the other.
    Vec4 side = {-through->z, through->y, through->x, 0.0f};
    Vec3_Scale_0060D860(offset, &side, 0.5f);
    if (!cAI_CoordinateKillEnemy_IsSidestepClear_0045C560(self, &nearHit, &farHit)) {
        return 0;
    }
    offset->x = -offset->x;
    offset->z = -offset->z;
    return cAI_CoordinateKillEnemy_IsSidestepClear_0045C560(self, &nearHit, &farHit) != 0;
}

// ---- cAI_CoordinateSearch ----

// Sends the member to the nearest place that still has to be searched. A place given to another
// member can be taken over once its time is up. With no place left the member is done, and the
// objective is told how many still search.
// @fn 0x0045DFD0 void(ecx,s0:b)
extern "C" void cAI_CoordinateSearch_AssignNearestNode_0045DFD0(cAI_CoordinateSearch* self, uint8_t slot)
{
    if (!self->centreNode) {
        return;
    }
    int32_t memberId = self->ids[slot];
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    const Vec4* memberPosition = PedPosition(member);

    cAI_SearchNode_t* nearest = nullptr;
    float nearestSq = 1000000.0f;
    int32_t numNodes = self->numNodes;
    for (int32_t i = 0; i < numNodes; i++) {
        cAI_SearchNode_t* candidate = (cAI_SearchNode_t*)self->nodes + i;
        if (!candidate->valid) {
            continue;
        }
        if (candidate->entityId != 0) {
            if (!candidate->marked || !HasPassed(candidate->timer) || candidate->entityId == memberId) {
                continue;
            }
        }
        AiSearchSpot_t* spot = (AiSearchSpot_t*)candidate->spot;
        const Vec4* spotPosition;
        if (AiSearchSpot_t_HasFlags_00437A70(spot, kSpotHasObject)) {
            spotPosition = EntityPosition((const CEntity*)AiSearchSpot_t_GetObject_00414E40(spot));
        } else {
            spotPosition = (const Vec4*)AiSearchSpot_t_GetNode_00414E20(spot);
        }
        float distanceSq = DistanceSquared(memberPosition, spotPosition);
        if (nearestSq > distanceSq) {
            nearestSq = distanceSq;
            nearest = candidate;
        }
    }

    if (!nearest) {
        aAI_Coordinator_SetSlotState_0043FE10(self, slot, 2);
        uint8_t numActive = cAI_CoordinateSearch_CountActiveMembers_004300A0(self);
        if (numActive == 0) {
            aAI_Coordinator_SetObjectiveDirty_004406E0(self);
        } else {
            CallThis<void>(VFUNC(self->objective, 0x38), self->objective, numActive);
        }
        return;
    }

    if (nearest->entityId == 0) {
        nearest->entityId = memberId;
        nearest->timer = TimeFromNow(self->reassignTime);
    } else {
        nearest->secondEntityId = memberId;
        nearest->marked = 0;
    }

    aAI_Controller* controller = aAI_Coordinator_CreateControllerSearch_004401F0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, kControllerSearch);
    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    GraphNode_t* node = AiSearchSpot_t_GetNode_00414E20((AiSearchSpot_t*)nearest->spot);
    AITaskParams_t_SetNode_004272B0(params, node);
    if (AiSearchSpot_t_HasFlags_00437A70((AiSearchSpot_t*)nearest->spot, kSpotHasObject)) {
        AITaskParams_t_SetTarget_004273A0(params, AiSearchSpot_t_GetObject_00414E40((AiSearchSpot_t*)nearest->spot));
    }
    AITaskParams_t_SetMoveSpeedKind_00427720(params, 1);
    if (nearestSq >= 400.0) {
        AITaskParams_t_SetMoveSpeedKind_00427720(params, 0);
    }
    AITaskParams_t_SetReversePath_004275E0(params, self->runFlag);
    SetInstructions(controller, params, self);
    aAI_Controller_AddEntity_0043C690(controller, memberId, 1);
    aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, 0);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kControllerSearch);
    cAI_CoordinateSearch_DiscardNeighbourNodes_0045DDB0(self, nearest);

    // The member's own requests for help move along to the place it searches.
    if (AT(uint8_t, member, 0x22C) == 0) {  // number of own requests
        return;
    }
    uint8_t index = 0;
    cAI_HelpRequest_t* request =
        cAI_Manager_t_GetRequestByOwner_00463B30(&g_AiManager_006E5F78, memberId, 0, &index);
    while (request) {
        request->state = 6;
        request->node = node;
        AT(Vec4, request, 0x10) = AT(const Vec4, node, 0x00);  // position
        request->active = 1;
        request = cAI_Manager_t_GetRequestByOwner_00463B30(&g_AiManager_006E5F78, memberId, (uint8_t)(index + 1),
                                                           &index);
    }
}

// ---- cAI_ObjectiveBeBuddy ----

namespace {

// Lets the buddy say something now and then, 4 to 9 seconds apart, in the states where it is with
// its leader; cancels its speech in the others. (00462000, jumped to at the end of UpdateMembers)
void UpdateBuddySpeech(cAI_ObjectiveBeBuddy* self)
{
    bool canSpeak = (self->state > 0 && self->state <= 7) || self->state == 0xB;
    AIEntity_t* buddy = g_AiEntities_006E5B74[self->ids[self->buddySlot]];
    if (!buddy) {
        return;
    }
    if (!canSpeak) {
        cAI_ObjectiveBeBuddy_CancelSpeech_00461290(self);
        return;
    }
    if (self->speechRoutine) {
        if (self->speechHandle != 0) {
            if (!cAI_UniqueIdManager_t_IsFinished_0043AF00(g_AiUniqueIdManager_006E7250, self->speechHandle)) {
                return;
            }
            cAI_UniqueIdManager_t_RemoveFinishedId_00435350(g_AiUniqueIdManager_006E7250, self->speechHandle);
            self->speechHandle = 0;
        }
        self->speechRoutine = nullptr;
        self->speechTime = 0;
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (self->speechTime == 0) {
        self->speechTime = cGEN_Timer_t_GetTimeFromNow_00569B70((uint32_t)Random_00401000() % 6 + 4);
    } else if (cGEN_Timer_t_HasPassed_00569AB0(self->speechTime)) {
        self->speechTime = 0;
        AITaskParams_t* params = AIEntity_t_PickRandomIdleAction_00420F60(buddy, self->state == 5);
        if (params) {
            self->speechRoutine = AITaskParams_t_PopAction_0043765C(params);
            cAI_ObjectiveBeBuddy_SaySpeechLine_00461A40(self);
            AITaskParams_t_Destroy_00428850(params);
            DeleteAITaskParams_007AAFF0(params);
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

}  // namespace

// Gives a waiting buddy to the current coordinator, sets how alert it is for the objective's state,
// then updates where it looks and what it says.
// @fn 0x00462550 void(ecx)
extern "C" void cAI_ObjectiveBeBuddy_UpdateMembers_00462550(cAI_ObjectiveBeBuddy* self)
{
    if (self->state == 0 || self->count == 0) {
        return;
    }
    if (aAI_Objective_GetSlotState_00441090(self, self->buddySlot) == 1) {
        int32_t buddyId = self->ids[self->buddySlot];
        aAI_Coordinator_AddEntity_00440950((aAI_Coordinator*)self->controller, buddyId);
        aAI_Objective_SetSlotState_00441080(self, self->buddySlot, 0);
        cAI_ObjectiveBeBuddy_SetSlotState_00460C30(self, self->buddySlot, self->state);
        AIEntity_t* buddy = g_AiEntities_006E5B74[buddyId];
        if (buddy) {
            int32_t alertState = 0;
            if (self->state == 8 || self->state == 9) {
                alertState = 3;
            } else if (self->state >= 1 && self->state <= 11) {
                alertState = 1;
            }
            AIEntity_t_SetAlertState_00421130(buddy, alertState);
        }
    }
    cAI_ObjectiveBeBuddy_UpdateLookFlags_007C76C0(self);
    UpdateBuddySpeech(self);
}

// ---- cAI_ObjectiveHuntEnemy ----

namespace {

// Makes room for a new controller. False when the present one has to be kept: combat with an enemy
// that is not being chased, and the states not named here.
bool StopReplaceableController(cAI_ObjectiveHuntEnemy* self)
{
    switch (self->state) {
    case kHuntNone:
        return true;
    case kHuntFollowLeader:
    case kHuntInvestigate:
    case kHuntSearch:
        break;
    case kHuntKillEnemy:
        if (!cAI_CoordinateKillEnemy_IsChasing_0045B020((cAI_CoordinateKillEnemy*)self->controller)) {
            return false;
        }
        break;
    default:
        return false;
    }
    cAI_ObjectiveHuntEnemy_StopController_00464480(self);
    return true;
}

}  // namespace

// Lets the members notice bodies and nearby things of interest, every eleventh member per update.
// The first member that sees a dead entity goes to the best visible one; else one that has an unseen
// nearby entity in front of it, in view and within 10 units, goes to that.
// @fn 0x00464910 void(ecx)
extern "C" void cAI_ObjectiveHuntEnemy_AssignInterceptTargets_00464910(cAI_ObjectiveHuntEnemy* self)
{
    int32_t deadIds[32];
    int32_t memberIds[32];
    uint8_t numDead = cAI_Manager_t_GetDeadEntityIds_0042F610(&g_AiManager_006E5F78, deadIds);
    uint8_t numNearby = (uint8_t)cAI_Manager_t_CollectNearbyEntities_00433340(&g_AiManager_006E5F78);
    if (numDead == 0 && numNearby == 0) {
        return;
    }
    uint8_t numMembers = aAI_Objective_GetSubpackEntityIds_00440F70(self, memberIds);
    if (numMembers == 0) {
        return;
    }

    self->staggerIndex++;
    for (uint8_t index = (uint8_t)((uint32_t)self->staggerIndex % kStaggerStep); index < numMembers;
         index = (uint8_t)(index + kStaggerStep)) {
        int32_t memberId = memberIds[index];
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member || member->scriptWordDC != 0) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(member);

        // The body seen best, the nearest of those seen equally well
        float bestSq = 99999.8984375f;
        int32_t bestLevel = kLevelNone;
        uint8_t bestDead = 0;
        for (uint8_t i = 0; i < numDead; i++) {
            AIEntity_t* dead = g_AiEntities_006E5B74[deadIds[i]];
            float distanceSq = 99999.0f;
            int32_t level = kLevelNone;
            if (!dead || dead->diedByKill || !AIEntity_t_CanSeePosition_00420D70(member, deadIds[i], &level)) {
                continue;
            }
            GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(dead);
            const Vec4* deadPosition = PedPosition(dead);
            if (deadPosition) {
                distanceSq = DistanceSquared(memberPosition, deadPosition);
            }
            if (bestLevel == kLevelNone || level > bestLevel || (level == bestLevel && bestSq > distanceSq)) {
                bestSq = distanceSq;
                bestLevel = level;
                bestDead = i;
                AT(GraphNode_t*, self, 0x270) = node;  // where the body lies
            }
        }
        if (bestLevel != kLevelNone) {
            int32_t oldState = self->state;
            if (StopReplaceableController(self)) {
                cAI_ObjectiveHuntEnemy_StartScriptedAction_007C87C0(self, deadIds[bestDead]);
                self->watchEntityId = memberId;
            } else if (oldState != kHuntKillEnemy && bestLevel < 2) {
                return;
            }
            TriggerEntityEvent_005DFCC0(g_AiPeds_006E5A70[memberId], 0x2E);
            g_AiEntities_006E5B74[deadIds[bestDead]]->diedByKill = 1;  // noticed: not looked at again
            return;
        }

        float nearestSq = 100.0f;
        CEntity* nearest = nullptr;
        for (int32_t i = 0; i < numNearby; i++) {
            CEntity* entity = g_AiManager_006E5F78.nearbyEntities[i];
            if (!entity) {
                continue;
            }
            const Vec4* entityPosition = EntityPosition(entity);
            if (cAI_Manager_t_IsEntityNearSeenPosition_004321C0(&g_AiManager_006E5F78, entity, entityPosition)) {
                continue;
            }
            float distanceSq = DistanceSquared(memberPosition, entityPosition);
            if (!(nearestSq > distanceSq)) {
                continue;
            }
            float angle = __builtin_fabsf(AIEntity_t_GetAngleToPosition_00422A00(member, entityPosition));
            if (!(angle <= 75.0f)) {
                continue;
            }
            Vec4 from = RaisedBy(memberPosition, 1.5);
            Vec4 to = RaisedBy(entityPosition, 1.0);
            if (!IsLineBlocked_00416420(&from, &to, false)) {
                nearest = entity;
                nearestSq = distanceSq;
            }
        }
        if (nearest) {
            if (StopReplaceableController(self)) {
                self->gotoEntityId = memberId;
                cAI_ObjectiveHuntEnemy_StartGotoPed_004636C0(self, nearest);
            }
            cAI_Manager_t_MarkEntitySeen_00433E10(&g_AiManager_006E5F78, nearest);
            return;
        }
    }
}

// One update while the KillEnemy coordinator runs (state 1). Stops the attack when nobody is left, when
// the target is no enemy any more, or when it already has pursuers and the subpack has no areas; with
// the target outside the boundary, pursuers (or ignoreBoundary) make the members hold the boundary
// instead. When the coordinator is finished, tries to start a search.
// @fn 0x007C8DB0 void(ecx,s0)
extern "C" void cAI_ObjectiveHuntEnemy_UpdateKillEnemy_007C8DB0(cAI_ObjectiveHuntEnemy* self, AIContactInfo_t* contact)
{
    if (self->count == 0 && cAI_ObjectiveHuntEnemy_ConsumeNoMemberTimer_007C8240(self)) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }
    int32_t leaderId = LeaderId(self->pack);
    int32_t targetId = cAI_Goal_t_GetTargetId_0045E9A0(self->goal);
    if (!cAI_LeaderMemoryManager_t_IsEnemyOfLeader_00434950(g_AiLeaderMemoryManager_006E6D80, leaderId, targetId)) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }

    if (self->nextBoundaryFrame == g_AiFrameCounter_0075F71C) {
        self->nextBoundaryFrame = 0;
        int32_t observerId = contact->observerId;
        if (observerId != 0 && aAI_EntityIDArray_FindSlot_00440DB0(self, observerId) != kNumSlots) {
            aAI_Objective_SendMessageTo_007BC2F0(self, observerId, 8, 9);
            CAutoPed* observer = g_AiPeds_006E5A70[observerId];
            cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kWeaponSoundEnemyNear, observer,
                                                           cAI_Goal_t_GetTargetId_0045E9A0(self->goal));
        }
    }

    const uint8_t& numPursuers = AT(uint8_t, contact, 0x1C);  // as in cAI_Awareness_t
    if (self->boundaryState == kBoundaryOutside) {
        if (numPursuers > 0 || self->ignoreBoundary) {
            cAI_ObjectiveHuntEnemy_StopController_00464480(self);
            cAI_ObjectiveHuntEnemy_StartBoundaryWithTimers_0045DCC0(self, contact);
            return;
        }
    } else if (self->boundaryState == kBoundaryNoAreas && numPursuers > 0) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        cAI_ObjectiveHuntEnemy_StartFollowLeaderOrNone_00464550(self);
        return;
    }

    if (aAI_Objective_TakeDirty_00441240(self)) {
        cAI_ObjectiveHuntEnemy_StopController_00464480(self);
        int32_t searchType = cAI_Subpack_GetIdleValueC_00468A80(self->subpack);
        cAI_ObjectiveHuntEnemy_TryStartSearch_007C8720(self, contact, searchType, 0, 0);
    }
}
