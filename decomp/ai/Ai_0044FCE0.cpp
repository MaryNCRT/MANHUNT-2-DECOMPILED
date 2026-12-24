// Parts of the pack AI: the search controller (cAI_ControllerSearch) while a member looks for the
// player, and the coordinators that hand members out to controllers: cAI_CoordinateBoundary,
// cAI_CoordinateGenericAction and cAI_CoordinateGuard.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerHide.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_CoordinateBoundary.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern CPlayer* g_Player_00789490;
extern bool g_ExecutionTimeValid_0076E5B2;  // an execution is running
extern float g_SearchFoundStress_006F9048;  // stress the player gets when a searcher looks at him (?)
extern int32_t g_IgnoreStreaming_00704FF4;  // treat the whole world as loaded
extern const Vec4 g_AxisY_006B3228;
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t vt_CGraphPath_0063BC8C[];

int32_t Random_00401000();
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
float Vec3_LengthSquared_0060DA30(const void* v);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
float Vec3DistanceSquared_00415C60(const void* self, const void* other);

ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
int32_t ColLine_t_HitWorldClosest_004D56C0(ColLine_t* self, ColResult_t* result, float* distance);
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
int32_t CollisionLineTest_0044EE70(ColLine_t* line, uint32_t mask, ColResult_t* result, float* distance, word_t a4);
void DropPointToGround_0049D170(Vec4* point);

GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
GraphNode_t* Graph_FindNearestVisibleNode_00417740(const void* target, GraphNode_t* start, float maxDistanceSquared);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     void* request);
void CGraphPath_Dtor_004187B0(CGraphPath* self);
void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
void PtrList_t_Clear_00605A80(LinkedList_t* self);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t duration);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);

Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
bool CPed_IsCrawling_0042E11D(CPed* self);
int32_t CPed_IsTimer1354Set_00428520(CPlayer* self);
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
void CPlayer_AddStress_00598960(CPlayer* self, float amount);
float CPlayer_GetSneakQteDifficulty_0059A020(CPlayer* self, int32_t numDeadNearby, int32_t hasRadius);
void CPlayer_StartSneakQte_0059FF40(CPlayer* self, uint8_t active, CAutoPed* ped, void* node);
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
word_t CEntity_GetAiIdentifier_00411442(void* entity);

AITaskParams_t* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, void* target, word_t a6);
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
void* AITaskParams_t_GetPath_0044F330(AITaskParams_t* self);
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
int32_t AITaskParams_t_GetStopMode_00432112(AITaskParams_t* self);
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
uint8_t cAI_Manager_t_GetDeadEntityIds_0042F610(void* self, int32_t* ids);
uint8_t cAI_Manager_t_GetSubpackAreas_0042E0A0(void* self, int32_t subpackId, uint8_t* areaIds);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
int32_t aAI_Objective_GetSubpackCombatType_00440FD0(aAI_Objective* self);

Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetIdleHomeNode_004210B0(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetFallbackHomeNode_004210D0(AIEntity_t* self);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);
int32_t AIEntity_t_IsFacingEntity_00423220(AIEntity_t* self, int32_t otherId);
void AIEntity_t_PlaySpeech_0043F980(AIEntity_t* self, int32_t speechType, int32_t priority);
word_t Sub_004226B0(AIEntity_t* self);
void AIEntity_t_SetStateAndSightScale_00422640(AIEntity_t* self, int32_t state, float sightScale);
void FaceEntity_0043CA80(int32_t entityId, int32_t otherId, bool faceAway);

word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, AITaskParams_t* command,
                                          word_t commandId);
word_t aAI_Controller_GetSlotFlag0C_0043B6E0(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetNoticedEntityId_0043B9D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
word_t aAI_Controller_HasPendingTask_0043B730(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumePendingTaskDone_004B3190(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_HasReactionTask_0043B7E0(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumeReactionDone_00451540(aAI_Controller* self, uint8_t slot);
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearReactionTaskId_0043B7C0(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_GetSlotValue20_004101AE(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotValue20_0043B920(aAI_Controller* self, uint8_t slot, word_t value);
void aAI_Controller_ClearSlotTimer1C_0043B890(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumeNoticeTimer_0043B950(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_UpdateNoticeOthers_007B9DB2(aAI_Controller* self, uint8_t slot);
void aAI_Controller_StartNoticeTimer_007B9AD0(aAI_Controller* self, uint8_t slot, word_t unused);
void aAI_Controller_ReportNoticedEntity_007B9590(aAI_Controller* self, uint8_t slot, int32_t contactLevel);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus);
bool Sub_0041953C(aAI_Controller* self);

void cAI_ControllerGuard_SetSubState_00456F80(aAI_Controller* self, uint8_t slot, word_t subState);
word_t cAI_ControllerSearch_GetSubState_0044F140(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_StartStand_00423260(cAI_ControllerSearch* self);
void cAI_ControllerSearch_StartTimer04_007C16B0(cAI_ControllerSearch* self, uint8_t slot);
int32_t cAI_ControllerSearch_CheckTimer04_00454590(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_StartLookAround_00450320(cAI_ControllerSearch* self);
void cAI_ControllerSearch_FaceAwayFromEntity_00450530(cAI_ControllerSearch* self);
void cAI_ControllerSearch_StartSearchAnimWait_0044F920(cAI_ControllerSearch* self, uint32_t slot, uint8_t alternative);
word_t cAI_ControllerSearch_HasLookTimer_0044F260(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_StartLookTimer_007C1730(cAI_ControllerSearch* self, uint8_t slot);
int32_t cAI_ControllerSearch_CheckLookTimer_007C1800(cAI_ControllerSearch* self, uint8_t slot);
int32_t cAI_ControllerSearch_CheckSearchTimer_007C1920(cAI_ControllerSearch* self, uint8_t slot);
int32_t cAI_ControllerSearch_IsMemberPedFlag100_00441470(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_SaySpeech_007C19D0(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_StopSpeech_0044FA50(cAI_ControllerSearch* self, uint8_t slot);
void cAI_ControllerSearch_SwitchToRunIfNear_00450970(cAI_ControllerSearch* self, uint8_t slot);
int32_t cAI_ControllerSearch_IsNearSearchNode_00450410(cAI_ControllerSearch* self, uint8_t slot);

word_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, word_t state);
word_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, word_t value);
void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t slot, aAI_Controller* controller);

int32_t cAI_CoordinateGuard_CanLeaveEnemy_007C2DD0(cAI_CoordinateGuard* self, uint8_t slot);
void cAI_CoordinateGuard_ReleaseMember_00453F90(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_HasMemberSpeechTimer_00453A20(cAI_CoordinateGuard* self, uint8_t slot);
void cAI_CoordinateGuard_StartMemberCommsTimer_007C28C0(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_CheckMemberCommsTimer_007C2950(cAI_CoordinateGuard* self, uint8_t slot);
void cAI_CoordinateGuard_SetMemberAnnounced_00453B50(cAI_CoordinateGuard* self, uint8_t slot, word_t announced);
void cAI_CoordinateGuard_SayEnemyComms_007C30BC(cAI_CoordinateGuard* self, uint8_t slot);
void cAI_CoordinateGuard_UpdateMemberSight_00465D60(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_IsPointFreeOfMembers_00455CB0(cAI_CoordinateGuard* self, const Vec4* point);
}
// @abi 0x00401000 eax()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004D56C0 eax(ecx,s0,s1)
// @abi 0x004D5BC0 eax(ecx,s0,s1)
// @abi 0x0044EE70 eax(ecx,s0,s1,s2,s3)
// @abi 0x0049D170 void(s0)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x00417740 eax(s0,s1,s2)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x004187B0 void(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x00569AB0 eax(s0)
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x0042E11D al(ecx)
// @abi 0x00428520 eax(ecx)
// @abi 0x007C1630 eax(ecx)
// @abi 0x00427261 eax(ecx)
// @abi 0x00598960 void(ecx,s0)
// @abi 0x0059A020 st0(ecx,s0,s1)
// @abi 0x0059FF40 void(ecx,s0:b,s1,s2)
// @abi 0x0051CD20 eax(ecx)
// @abi 0x00411442 eax(s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427B20 eax(ecx)
// @abi 0x0044F330 eax(ecx)
// @abi 0x00427D30 eax(ecx)
// @abi 0x00427E50 st0(ecx)
// @abi 0x00432112 eax(ecx)
// @abi 0x004277C0 eax(ecx)
// @abi 0x00427510 eax(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x00427A00 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x00427130 void(ecx)
// @abi 0x004AF830 void(s0)
// @abi 0x0042F610 al(ecx,s0)
// @abi 0x0042E0A0 al(ecx,s0,s1)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x00440FD0 eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x004204B0 eax(ecx)
// @abi 0x004210B0 eax(ecx)
// @abi 0x004210D0 eax(ecx)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00420A90 void(ecx,s0)
// @abi 0x00423220 eax(ecx,s0)
// @abi 0x0043F980 void(ecx,s0,s1)
// @abi 0x004226B0 eax(ecx)
// @abi 0x00422640 void(ecx,s0,s1)
// @abi 0x0043CA80 void(s0,s1,s2:b)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043B6E0 eax(ecx,s0:b)
// @abi 0x0043B9D0 eax(ecx,s0:b)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x0043B730 eax(ecx,s0:b)
// @abi 0x004B3190 eax(ecx,s0:b)
// @abi 0x0043B7E0 eax(ecx,s0:b)
// @abi 0x00451540 eax(ecx,s0:b)
// @abi 0x007B98D0 void(ecx,s0:b)
// @abi 0x0043B7C0 void(ecx,s0:b)
// @abi 0x004101AE eax(ecx,s0:b)
// @abi 0x0043B920 void(ecx,s0:b,s1)
// @abi 0x0043B890 void(ecx,s0:b)
// @abi 0x0043B950 eax(ecx,s0:b)
// @abi 0x007B9DB2 eax(ecx,s0:b)
// @abi 0x007B9AD0 void(ecx,s0:b,s1)
// @abi 0x007B9590 void(ecx,s0:b,s1)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x0043C690 void(ecx,s0,s1)
// @abi 0x0041953C al(ecx)
// @abi 0x00456F80 void(ecx,s0:b,s1)
// @abi 0x0044F140 eax(ecx,s0:b)
// @abi 0x00423260 void(ecx)
// @abi 0x007C16B0 void(ecx,s0:b)
// @abi 0x00454590 eax(ecx,s0:b)
// @abi 0x00450320 void(ecx)
// @abi 0x00450530 void(ecx)
// @abi 0x0044F920 void(ecx,s0,s1:b)
// @abi 0x0044F260 eax(ecx,s0:b)
// @abi 0x007C1730 void(ecx,s0:b)
// @abi 0x007C1800 eax(ecx,s0:b)
// @abi 0x007C1920 eax(ecx,s0:b)
// @abi 0x00441470 eax(ecx,s0:b)
// @abi 0x007C19D0 void(ecx,s0:b)
// @abi 0x0044FA50 void(ecx,s0:b)
// @abi 0x00450970 void(ecx,s0:b)
// @abi 0x00450410 eax(ecx,s0:b)
// @abi 0x00440050 eax(ecx,s0:b)
// @abi 0x0043FE30 eax(ecx,s0:b)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE60 eax(ecx,s0:b)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x0043FE70 void(ecx,s0:b,s1)
// @abi 0x007C2DD0 eax(ecx,s0:b)
// @abi 0x00453F90 void(ecx,s0:b)
// @abi 0x00453A20 eax(ecx,s0:b)
// @abi 0x007C28C0 void(ecx,s0:b)
// @abi 0x007C2950 eax(ecx,s0:b)
// @abi 0x00453B50 void(ecx,s0:b,s1)
// @abi 0x007C30BC void(ecx,s0:b)
// @abi 0x00465D60 void(ecx,s0:b)
// @abi 0x00455CB0 eax(ecx,s0)

namespace {

const uint8_t kNumSlots = 16;
const float kNoHitDistance = 3.4028234663852886e+38f;

enum SlotStatus {
    SLOT_RUNNING = 2,
    SLOT_SUCCEEDED = 4,
};

// What a member of the search controller is doing.
enum SearchSubState {
    SEARCH_STAND = 0,
    SEARCH_GOTO_HIDING_SPOT = 1,
    SEARCH_GOTO_NODE_ON_WAY = 2,  // done when the member is near the search node
    SEARCH_LOOK_AROUND = 3,
    SEARCH_ANIM = 4,
    SEARCH_FACE_NOTICED = 5,
    SEARCH_ANIM_ALT = 7,
    SEARCH_GOTO_NODE = 8,
    SEARCH_NONE = 9,
};

// Kinds of controller a coordinator can give its members to.
enum ControllerType {
    CONTROLLER_COMBAT_COVER = 7,  // (?)
    CONTROLLER_GUARD = 0x10,
    CONTROLLER_HIDE = 0x15,
};

// The frame of the entity's clump; its direction is at +60 and its position at +70.
uint8_t* EntityFrame(const CEntity* entity)
{
    return AT(uint8_t*, entity->clump, 0x0);
}

const Vec4* EntityPosition(const CEntity* entity)
{
    return &AT(const Vec4, EntityFrame(entity), 0x70);
}

Vec4 BonePosition(CPed* ped, int32_t boneId)
{
    Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, boneId);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    return AT(Vec4, &bone->world, 0x30);
}

AIEntity_t* CurrentEntity(aAI_Controller* self)
{
    return g_AiEntities_006E5B74[self->ids[self->currentSlot]];
}

}  // namespace

// Whether the ped looks at the target (within 60 degrees and about the same height) and has a free
// line from its head to one of four points around the target's: 0.3 to either side, or 0.5 below or above.
// @fn 0x0044FCE0 al(s0,s1)
extern "C" bool IsFacingAndClear_0044FCE0(CPed* ped, CPed* target)
{
    Vec4 forward = AT(Vec4, EntityFrame(ped), 0x60);
    Vec4 pedPosition = *EntityPosition(ped);
    Vec4 targetPosition = *EntityPosition(target);
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, &targetPosition, &pedPosition);
    if (fabs(toTarget.y) > 1.0f) {
        return false;
    }
    toTarget.y = 0.0f;
    if (Vec3IsZero_0041A300(&toTarget)) {
        return false;
    }
    const double kTiny = 1e-05f;
    if (fabs(toTarget.x) > kTiny || fabs(toTarget.y) > kTiny || fabs(toTarget.z) > kTiny) {
        float inverse = (float)(1.0 / Vec3_Length_0060DA40(&toTarget));
        Vec3_Scale_0060D860(&toTarget, &toTarget, inverse);
    }
    if (Vec3_Dot_0060D8E0(&toTarget, &forward) < 0.5f) {
        return false;
    }

    Vec4 eyes = BonePosition(ped, 0x3E9);
    Vec4 targetHead = BonePosition(target, 0x3E8);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &targetHead, &eyes);
    Vec3Normalise_0041A840(&direction);
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&side, &direction, &g_AxisY_006B3228);

    const float sideAmounts[4] = {-0.3f, 0.3f, 0.0f, 0.0f};
    const float upAmounts[4] = {0.0f, 0.0f, -0.5f, 0.5f};
    g_IgnoreStreaming_00704FF4 = 1;
    for (int i = 0; i < 4; i++) {
        Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&up, &g_AxisY_006B3228, upAmounts[i]);
        Vec4 sideways = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&sideways, &side, sideAmounts[i]);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&offset, &sideways, &up);
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&end, &targetHead, &offset);

        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &eyes, &end);
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float distance = line.LengthSquared;
        if (!ColLine_t_HitWorldClosest_004D56C0(&line, &result, &distance) &&
            !CollisionLineTest_0044EE70(&line, 0x3210, &result, &distance, 0)) {
            g_IgnoreStreaming_00704FF4 = 0;
            return true;
        }
    }
    g_IgnoreStreaming_00704FF4 = 0;
    return false;
}

// ---- cAI_ControllerSearch ----

// The member has reached the search node and looks around. If the player is hiding within 3 units of
// the node and the member looks right at him, he gets stress and perhaps has to pass the quick time
// event for keeping still; bodies near the member count for its difficulty.
static void LookForHidingPlayer(cAI_ControllerSearch* self)
{
    bool executionRunning = g_ExecutionTimeValid_0076E5B2;
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[self->currentSlot]];
    CPlayer* player = g_Player_00789490;
    if (executionRunning || CPed_IsCrawling_0042E11D(player) || CPed_IsTimer1354Set_00428520(player)) {
        return;
    }
    if (ped->health <= 0.0f || (ped->pedFlags & 0x4000000) || ped->tranqHits != 0) {
        return;
    }
    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)ped->m_pBodyAnim;
    if (IsValue150InRange_007C1630(bodyAnim) || CPedBodyAnim_t_IsFallenOrDying_00427261(bodyAnim)) {
        return;
    }

    Vec4 toPlayer;
    Vec3Sub_00415CA0(&toPlayer, EntityPosition(player), self->node);
    toPlayer.y = 0.0f;
    if (Vec3_LengthSquared_0060DA30(&toPlayer) > 9.0f || !IsFacingAndClear_0044FCE0(ped, player)) {
        return;
    }
    CPlayer_AddStress_00598960(player, g_SearchFoundStress_006F9048);

    Vec4 position = *EntityPosition(ped);
    int32_t numDeadNearby = 0;
    int32_t deadIds[32];
    uint32_t numDead = cAI_Manager_t_GetDeadEntityIds_0042F610(g_AiManager_006E5F78, deadIds);
    for (uint32_t i = 0; i < numDead; i++) {
        const CAutoPed* dead = g_AiPeds_006E5A70[deadIds[i]];
        if (dead && Vec3DistanceSquared_00415C60(&position, EntityPosition(dead)) < 2.25f) {
            numDeadNearby++;
        }
    }

    float difficulty = CPlayer_GetSneakQteDifficulty_0059A020(player, numDeadNearby, self->radius != 0.0f);
    int32_t percent = (int32_t)(((uint64_t)(uint32_t)Random_00401000() * 100) >> 31);
    if (difficulty > percent) {
        CPlayer_StartSneakQte_0059FF40(player, 1, ped, self->node);
        // The word the header calls the pack is used as the leader's AIEntity_t here.
        AIEntity_t* leader = (AIEntity_t*)self->pack;
        if (leader) {
            AIEntity_t_PlaySpeech_0043F980(leader, 9, 2);
        }
    }
}

// Goes on after the current member has finished what it was told to do. Returns 0 when it has not.
// @fn 0x00450670 eax(ecx)
extern "C" int32_t cAI_ControllerSearch_HandleTaskSucceeded_00450670(cAI_ControllerSearch* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_SUCCEEDED) {
        return 0;
    }
    uint8_t slot = self->currentSlot;
    bool wasOnWayToNode = cAI_ControllerSearch_GetSubState_0044F140(self, slot) == SEARCH_GOTO_NODE_ON_WAY;
    bool wasOnWayToHidingSpot = cAI_ControllerSearch_GetSubState_0044F140(self, slot) == SEARCH_GOTO_HIDING_SPOT;
    cAI_ControllerGuard_SetSubState_00456F80(self, slot, SEARCH_NONE);

    if (wasOnWayToNode) {
        if (aAI_Controller_GetSlotFlag0C_0043B6E0(self, self->currentSlot)) {
            cAI_ControllerSearch_StartStand_00423260(self);
            cAI_ControllerSearch_StartTimer04_007C16B0(self, self->currentSlot);
        } else {
            cAI_ControllerSearch_StartLookAround_00450320(self);
            LookForHidingPlayer(self);
        }
    } else if (wasOnWayToHidingSpot) {
        if (Sub_0041953C(self)) {
            cAI_ControllerSearch_FaceAwayFromEntity_00450530(self);
        }
        cAI_ControllerSearch_StartSearchAnimWait_0044F920(self, self->currentSlot, 0);
    } else {
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, slot);
    }
    return 1;
}

// Tells the controller that the current member's command succeeded.
static void FinishCurrentSlot(cAI_ControllerSearch* self)
{
    CallThis<void>(VFUNC(self, 0x18), self, (uint32_t)self->currentSlot);
}

// The current member stops, turns to the entity it noticed and says so. (0044F840 in the original.)
static void StartFaceNoticed(cAI_ControllerSearch* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, SEARCH_FACE_NOTICED);

    AITaskParams_t* command = CreateCommand_0046D670(0);
    SetupCommand_0043BB20(command, 0, 2, 2, nullptr, 0);
    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], 0x24);

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity) {
        int32_t noticedId = (int32_t)aAI_Controller_GetNoticedEntityId_0043B9D0(self, self->currentSlot);
        FaceEntity_0043CA80(entityId, noticedId, false);
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, 3);
        int32_t animPurpose = AIEntity_t_IsFacingEntity_00423220(entity, noticedId) ? 0x0E : 0x22;
        aAI_Controller_Speak_007B91B0(self, entityId, animPurpose, 0x0C);
    }
    cAI_ControllerSearch_StartTimer04_007C16B0(self, self->currentSlot);
}

// When the current member's notice timer goes off: looks for somebody to notice, and either tries
// again later or turns to whom it found.
static void UpdateNotice(cAI_ControllerSearch* self, float sightScale)
{
    if (!aAI_Controller_ConsumeNoticeTimer_0043B950(self, self->currentSlot)) {
        return;
    }
    AIEntity_t* entity = CurrentEntity(self);
    if (entity && Sub_004226B0(entity)) {
        AIEntity_t_SetStateAndSightScale_00422640(entity, 1, sightScale);
    }
    if (!aAI_Controller_UpdateNoticeOthers_007B9DB2(self, self->currentSlot)) {
        aAI_Controller_StartNoticeTimer_007B9AD0(self, self->currentSlot, 1);
        return;
    }
    CallThis<void>(VFUNC(self, 0x1C), self, (uint32_t)self->currentSlot);
    StartFaceNoticed(self);
}

// Looking around ends with the reaction or gesture that is playing, or with the search timer.
static void UpdateLookAround(cAI_ControllerSearch* self)
{
    if (!aAI_Controller_GetSlotValue20_004101AE(self, self->currentSlot)) {
        const AIEntity_t* entity = CurrentEntity(self);
        if (entity && entity->gestureActive) {
            aAI_Controller_SetSlotValue20_0043B920(self, self->currentSlot, 1);
            aAI_Controller_ClearSlotTimer1C_0043B890(self, self->currentSlot);
        }
    }
    if (aAI_Controller_HasReactionTask_0043B7E0(self, self->currentSlot)) {
        if (aAI_Controller_ConsumeReactionDone_00451540(self, self->currentSlot)) {
            FinishCurrentSlot(self);
            return;
        }
        if (aAI_Controller_GetSlotValue20_004101AE(self, self->currentSlot)) {
            const AIEntity_t* entity = CurrentEntity(self);
            if (entity && !entity->gestureActive) {
                aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
                aAI_Controller_ClearReactionTaskId_0043B7C0(self, self->currentSlot);
                FinishCurrentSlot(self);
                return;
            }
        }
    }
    if (cAI_ControllerSearch_CheckSearchTimer_007C1920(self, self->currentSlot)) {
        FinishCurrentSlot(self);
        return;
    }
    UpdateNotice(self, 4.0f);
}

// The remaining sub-states: speaks once the look timer has run out, and stops the speech when the
// member's perception flag 100 is gone. (00450160 in the original.)
static void UpdateLookSpeech(cAI_ControllerSearch* self)
{
    uint8_t slot = self->currentSlot;
    bool hasLookTimer = cAI_ControllerSearch_HasLookTimer_0044F260(self, slot) != 0;
    bool isSpeaking = aAI_Controller_HasPendingTask_0043B730(self, slot) != 0;
    if (hasLookTimer) {
        if (cAI_ControllerSearch_CheckLookTimer_007C1800(self, self->currentSlot)) {
            slot = self->currentSlot;
            if (cAI_ControllerSearch_IsMemberPedFlag100_00441470(self, slot)) {
                cAI_ControllerSearch_SaySpeech_007C19D0(self, slot);
            }
        }
    } else if (!isSpeaking) {
        cAI_ControllerSearch_StartLookTimer_007C1730(self, self->currentSlot);
    } else if (!aAI_Controller_ConsumePendingTaskDone_004B3190(self, self->currentSlot)) {
        slot = self->currentSlot;
        if (!cAI_ControllerSearch_IsMemberPedFlag100_00441470(self, slot)) {
            cAI_ControllerSearch_StopSpeech_0044FA50(self, slot);
        }
    }
}

// Updates the current member while its command runs.
// @fn 0x00450A00 void(ecx)
extern "C" void cAI_ControllerSearch_UpdateExecuting_00450A00(cAI_ControllerSearch* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_RUNNING) {
        return;
    }
    uint8_t slot = self->currentSlot;
    switch (cAI_ControllerSearch_GetSubState_0044F140(self, slot)) {
    case SEARCH_STAND:
        if (cAI_ControllerSearch_CheckTimer04_00454590(self, slot)) {
            FinishCurrentSlot(self);
        }
        break;

    case SEARCH_GOTO_HIDING_SPOT:
        cAI_ControllerSearch_SwitchToRunIfNear_00450970(self, slot);
        break;

    case SEARCH_GOTO_NODE_ON_WAY:
        cAI_ControllerSearch_SwitchToRunIfNear_00450970(self, slot);
        if (cAI_ControllerSearch_IsNearSearchNode_00450410(self, self->currentSlot)) {
            int32_t entityId = self->ids[self->currentSlot];
            if (entityId != 0 && g_AiPeds_006E5A70[entityId]) {
                CAutoPed_StopAct_0051CD20(g_AiPeds_006E5A70[entityId]);
            }
        }
        break;

    case SEARCH_LOOK_AROUND:
        UpdateLookAround(self);
        break;

    case SEARCH_ANIM:
        cAI_ControllerSearch_StartSearchAnimWait_0044F920(self, slot, 0);
        break;

    case SEARCH_FACE_NOTICED:
        if (cAI_ControllerSearch_CheckTimer04_00454590(self, slot)) {
            aAI_Controller_ReportNoticedEntity_007B9590(self, self->currentSlot, self->value680 != 0 ? 3 : 1);
        }
        break;

    case SEARCH_ANIM_ALT:
        cAI_ControllerSearch_StartSearchAnimWait_0044F920(self, slot, 1);
        UpdateNotice(self, 0.0f);
        break;

    case SEARCH_GOTO_NODE:
        break;

    default:
        UpdateLookSpeech(self);
        break;
    }
}

// ---- cAI_CoordinateBoundary ----

static LinkedList_t* PathNodes(CGraphPath* path)
{
    return (LinkedList_t*)path->Nodes;
}

static GraphNode_t* FirstPathNode(CGraphPath* path)
{
    LinkedListNode_t* head = PathNodes(path)->head;
    return head ? (GraphNode_t*)head->data : nullptr;
}

static bool ContainsArea(const uint8_t* areas, uint8_t numAreas, uint8_t area)
{
    for (uint8_t i = 0; i < numAreas; i++) {
        if (areas[i] == area) {
            return true;
        }
    }
    return false;
}

// Finds the node where the entity's way crosses the border of its subpack's areas. From inside, the
// way leads to the enemy's last known node (without one, to the entity's home node) and the result is
// the last node inside; from outside it leads home and the result is the first node inside. The
// entity's own node when there is nowhere to go, no path, or no crossing.
// @fn 0x007C2010 eax(ecx,s0)
extern "C" GraphNode_t* cAI_CoordinateBoundary_FindBoundaryNode_007C2010(cAI_CoordinateBoundary* self, int32_t entityId)
{
    int32_t leaderId = ((AIEntity_t*)self->pack)->id;  // really the leader, not a pack
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, leaderId, self->enemyId, &g_AiContactInfo_006E4AFC);
    GraphNode_t* enemyNode = info->node;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);

    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    GraphNode_t* startNode = AIEntity_t_GetCurrentNode_004204B0(entity);
    uint8_t startArea = startNode->AreaIndex;
    uint8_t areas[16];
    int32_t combatType = aAI_Objective_GetSubpackCombatType_00440FD0(self->objective);
    uint8_t numAreas = cAI_Manager_t_GetSubpackAreas_0042E0A0(g_AiManager_006E5F78, combatType, areas);
    bool startsInside = ContainsArea(areas, numAreas, startArea);

    GraphNode_t* goal = startsInside ? enemyNode : nullptr;
    if (!goal) {
        goal = AIEntity_t_GetIdleHomeNode_004210B0(entity);
    }
    if (!goal) {
        goal = AIEntity_t_GetFallbackHomeNode_004210D0(entity);
    }
    if (!goal) {
        return startNode;
    }

    CGraphPath path;
    PathNodes(&path)->count = 0;
    PathNodes(&path)->head = nullptr;
    PathNodes(&path)->tail = nullptr;
    PathNodes(&path)->iter = nullptr;
    path.vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_String_t_005FDA60((String_t*)&path.Name);
    path.IsNamed = 0;
    path.IsOpen = 1;
    path.TotalCost = 0;

    if (!CGraphPath_FindPath_0041A180(&path, startNode, goal, 3, nullptr)) {
        path.vtable = (void**)vt_CGraphPath_0063BC8C;
        String_t_Dtor_005FDB40((String_t*)&path.Name);
        PathNodes(&path)->iter = PathNodes(&path)->head;
        while (PathNodes(&path)->head) {
            LinkedList_t_Remove_004EBA80(PathNodes(&path), PathNodes(&path)->head);
        }
        return startNode;
    }

    GraphNode_t* node = FirstPathNode(&path);
    GraphNode_t* previous = node;
    while (node) {
        LinkedList_t_Remove_004EBA80(PathNodes(&path), PathNodes(&path)->head);
        path.TotalCost = 0;
        if (ContainsArea(areas, numAreas, node->AreaIndex) != startsInside) {
            CGraphPath_Dtor_004187B0(&path);
            return startsInside ? previous : node;
        }
        previous = node;
        node = FirstPathNode(&path);
    }
    path.vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40((String_t*)&path.Name);
    PtrList_t_Clear_00605A80(PathNodes(&path));
    return startNode;
}

// ---- cAI_CoordinateGenericAction ----

// Takes over instructions: which controller the members get, and the values that go with it. The
// instructions are deleted. The duration has another meaning for each kind.
// @fn 0x00452190 void(ecx,s0,s1)
extern "C" void cAI_CoordinateGenericAction_SetInstructions_00452190(cAI_CoordinateGenericAction* self,
                                                                     AITaskParams_t* params, aAI_Objective* objective)
{
    int32_t kind = params->kind;
    self->objective = objective;

    bool hasValue2F4 = false;
    bool hasRadius = false;
    bool hasDistance = false;
    bool hasStopMode = false;
    bool hasMoveMode = false;
    bool hasValue310 = false;
    bool hasHideTime = false;
    bool hasAlertLevel = false;

    switch (kind) {
    case 0:
        self->controllerType = 0x0B;
        hasStopMode = true;
        self->entityId = AITaskParams_t_GetSubjectId_00427B20(params);
        break;
    case 2:
        self->controllerType = 0x11;
        self->path = AITaskParams_t_GetPath_0044F330(params);
        break;
    case 3:
        self->controllerType = 0x10;
        self->node = AITaskParams_t_GetNode_00427330(params);
        break;
    case 4:
        self->controllerType = 0x0E;
        hasMoveMode = true;
        self->entityId = AITaskParams_t_GetSubjectId_00427B20(params);
        break;
    case 7:
        hasRadius = true;
        hasDistance = true;
        self->controllerType = 0x14;
        self->entityId = AITaskParams_t_GetSubjectId_00427B20(params);
        break;
    case 8:
        hasRadius = true;
        hasHideTime = true;
        self->controllerType = CONTROLLER_HIDE;
        self->entityId = AITaskParams_t_GetSubjectId_00427B20(params);
        break;
    case 9:
        hasValue310 = true;
        self->controllerType = 0x16;
        self->entityId = AITaskParams_t_GetSubjectId_00427B20(params);
        break;
    case 0x0D:
        self->controllerType = 0x17;
        self->node = AITaskParams_t_GetNode_00427330(params);
        break;
    case 0x0F:
        self->controllerType = 0x18;
        self->node = AITaskParams_t_GetNode_00427330(params);
        break;
    case 0x10:  // go to a node; the controller type follows from the move mode below
        hasRadius = true;
        hasMoveMode = true;
        hasAlertLevel = true;
        self->node = AITaskParams_t_GetNode_00427330(params);
        break;
    case 0x12:
        hasValue2F4 = true;
        hasRadius = true;
        self->controllerType = 0x12;
        self->node = AITaskParams_t_GetNode_00427330(params);
        break;
    default:
        break;
    }

    if (hasValue2F4) {
        self->value2F4 = AITaskParams_t_GetDuration_00427D30(params);
    }
    if (hasRadius) {
        self->radius = AITaskParams_t_GetRadius_00427E50(params);
    }
    if (hasDistance) {
        self->distance = (float)AITaskParams_t_GetDuration_00427D30(params);
    }
    if (hasStopMode) {
        self->value300 = AITaskParams_t_GetStopMode_00432112(params);
    }
    if (hasMoveMode) {
        self->moveMode = AITaskParams_t_GetMoveSpeedKind_004277C0(params);
    }
    if (hasValue310) {
        self->value310 = AITaskParams_t_GetDuration_00427D30(params);
    }
    if (hasHideTime) {
        self->hideTime = AITaskParams_t_GetDuration_00427D30(params);
    }

    const Vec4* position = AITaskParams_t_GetPosition_00427510(params);
    if (position) {
        self->position[0] = position->x;
        self->position[1] = position->y;
        self->position[2] = position->z;
        self->position[3] = position->w;
        self->hasPosition = 1;
    }
    if (kind == 0x10) {
        self->value308 = AITaskParams_t_GetReversePath_00427690(params);
        if (self->moveMode == 0) {
            self->controllerType = 9;
        } else if (self->moveMode == 1) {
            self->controllerType = 0x0A;
        }
    }
    if (hasAlertLevel) {
        self->alertLevel = AITaskParams_t_GetContactLevel_00427A00(params);
    }
    self->value220 = AT(int32_t, params, 0x60);
    self->value318 = AT(int32_t, params, 0x68);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// Whether two entities are less than the radius apart. False when one of them has no position.
static bool AreEntitiesWithin(int32_t entityId, int32_t otherId, float radiusSq)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    const Vec3* position = entity ? AIEntity_t_GetPosition_0041D3F0(entity) : nullptr;
    if (!position) {
        return false;
    }
    AIEntity_t* other = g_AiEntities_006E5B74[otherId];
    const Vec3* otherPosition = other ? AIEntity_t_GetPosition_0041D3F0(other) : nullptr;
    if (!otherPosition) {
        return false;
    }
    return radiusSq > Vec3DistanceSquared_00415C60(position, otherPosition);
}

// Whether the hiding goes on. With members it does as long as one of them is near the entity they hide
// from, or has neither perception flag 10 nor 40; after that for the hide time. Without members the
// given entity (0: any) has to be near it. (0044AF10 in the original.)
static int32_t IsStillHiding(cAI_ControllerHide* self, int32_t entityId)
{
    if (self->hideTime == 0) {
        return 1;
    }
    if (self->count == 0) {
        return entityId == 0 || AreEntitiesWithin(entityId, self->targetEntityId, self->radiusSq);
    }

    const AIEntity_t* target = g_AiEntities_006E5B74[self->targetEntityId];
    if (!target) {
        return 0;
    }
    const CAutoPed* targetPed = g_AiPeds_006E5A70[target->id];
    if (!targetPed) {
        return 0;
    }
    const Vec4* targetPosition = EntityPosition(targetPed);

    uint8_t numSeen = 0;
    for (self->currentSlot = 0; self->currentSlot < kNumSlots; self->currentSlot++) {
        if (numSeen == self->count) {
            break;
        }
        int32_t memberId = self->ids[self->currentSlot];
        if (memberId == 0) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        numSeen++;
        const Vec3* position = member ? AIEntity_t_GetPosition_0041D3F0(member) : nullptr;
        if (!position) {
            continue;
        }
        bool isNear = self->radiusSq > Vec3DistanceSquared_00415C60(position, targetPosition);
        if (!isNear) {
            const CAutoPed* ped = g_AiPeds_006E5A70[memberId];
            if (!ped || (((CPedPerception_t*)ped->perception)->bodyFlags & 0x50) != 0) {
                continue;
            }
        }
        self->hideTimer = 0;
        return 1;
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    int32_t isHiding = 1;
    if (self->hideTimer == 0) {
        self->hideTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(self->hideTime);
    } else if (cGEN_Timer_t_HasPassed_00569AB0(self->hideTimer)) {
        isHiding = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return isHiding;
}

// Whether the members should (still) hide: always without a hide time, else the hide controller
// decides; before there is any controller, the entity (0: any) must be within the radius.
// @fn 0x00452D20 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateGenericAction_IsHidden_00452D20(cAI_CoordinateGenericAction* self, int32_t entityId)
{
    if (self->hideTime == 0) {
        return 1;
    }
    if (self->numControllers == 0) {
        return entityId == 0 || AreEntitiesWithin(entityId, self->entityId, self->radius * self->radius);
    }
    for (uint8_t i = 0; i < kNumSlots; i++) {
        if (self->controllers[i].controller && self->controllers[i].type == CONTROLLER_HIDE) {
            return IsStillHiding((cAI_ControllerHide*)self->controllers[i].controller, entityId);
        }
    }
    return 0;
}

// ---- cAI_CoordinateGuard ----

// Gives a waiting member to the guard controller, if there is one.
static void AssignToGuardController(cAI_CoordinateGuard* self, uint8_t slot, int32_t memberId)
{
    uint8_t numSeen = 0;
    for (uint8_t i = 0; i < kNumSlots; i++) {
        if (numSeen == self->numControllers) {
            return;
        }
        aAI_Controller* controller = (aAI_Controller*)self->controllers[i].controller;
        if (!controller) {
            continue;
        }
        numSeen++;
        if (self->controllers[i].type == CONTROLLER_GUARD) {
            aAI_Controller_AddEntity_0043C690(controller, memberId, 1);
            aAI_Coordinator_SetSlotState_0043FE10(self, slot, 0);
            aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
            aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, CONTROLLER_GUARD);
            cAI_CoordinateGuard_StartMemberCommsTimer_007C28C0(self, slot);
            cAI_CoordinateGuard_SetMemberAnnounced_00453B50(self, slot, 0);
            return;
        }
    }
}

// Sets how alert the member is from the kind of controller it has; some kinds leave it alone.
static void UpdateMemberAlertState(cAI_CoordinateGuard* self, uint8_t slot, AIEntity_t* member)
{
    int32_t alertState;
    switch (aAI_Coordinator_GetSlotValue04_0043FE60(self, slot)) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
        alertState = 3;
        break;
    case 9:
    case 0x0A:
        if (self->isLargeRadius) {
            return;
        }
        alertState = 1;
        break;
    case CONTROLLER_GUARD:
        alertState = 0;
        break;
    case 0x1A:
        alertState = 4;
        break;
    default:
        return;
    }
    AIEntity_t_SetAlertState_00421130(member, alertState);
}

// Takes members that are done back from their controllers and has them guard again, then updates
// the alert state, speech and sight of all members that have a controller.
// @fn 0x00454D10 void(ecx)
extern "C" void cAI_CoordinateGuard_UpdateMembers_00454D10(cAI_CoordinateGuard* self)
{
    if (self->count == 0) {
        return;
    }

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            break;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            int32_t type = (int32_t)aAI_Coordinator_GetSlotValue04_0043FE60(self, slot);
            bool isGoto = type == 9 || type == 0x0A;
            if (type != CONTROLLER_COMBAT_COVER &&
                (!isGoto || !cAI_CoordinateGuard_CanLeaveEnemy_007C2DD0(self, slot))) {
                cAI_CoordinateGuard_ReleaseMember_00453F90(self, slot);
            }
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == 1 &&
            !cAI_CoordinateGuard_HasMemberSpeechTimer_00453A20(self, slot)) {
            AssignToGuardController(self, slot, memberId);
        }
    }

    numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) != 0) {
            continue;
        }
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        if (cAI_CoordinateGuard_HasMemberSpeechTimer_00453A20(self, slot)) {
            AIEntity_t_SetAlertState_00421130(member, 1);
            continue;
        }

        UpdateMemberAlertState(self, slot, member);
        if (cAI_CoordinateGuard_CheckMemberCommsTimer_007C2950(self, slot)) {
            cAI_CoordinateGuard_SayEnemyComms_007C30BC(self, slot);
        }
        int32_t type = (int32_t)aAI_Coordinator_GetSlotValue04_0043FE60(self, slot);
        if ((type >= 3 && type <= 5) || type == CONTROLLER_COMBAT_COVER) {
            cAI_CoordinateGuard_UpdateMemberSight_00465D60(self, slot);
        }

        // The first member that gets here makes the call that is waiting.
        if (self->valueA5C != 0) {
            self->valueA5C = 0;
            aAI_Controller_Speak_007B91B0(self, memberId, 0x22, 0x1A);
            CAutoPed* ped = g_AiPeds_006E5A70[memberId];
            if (ped && ped->target) {
                int32_t targetId = (int32_t)CEntity_GetAiIdentifier_00411442(ped->target);
                if (targetId != 0) {
                    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 0x0C, ped, targetId);
                }
            }
        }
    }
}

// Gets the point on the edge of the guarded circle that is nearest to the position. With a node, the
// point moves to that node or to the one next to it that is nearest to the edge point, among those
// inside the circle. Returns the node the point belongs to.
// @fn 0x00455640 eax(ecx,s0,s1,s2)
extern "C" GraphNode_t* cAI_CoordinateGuard_GetGuardEdgePoint_00455640(cAI_CoordinateGuard* self, const Vec4* position,
                                                                       GraphNode_t* node, Vec4* out)
{
    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, position, self->guardPosition);
    float length = Vec3_Length_0060DA40(&offset);
    float scale = self->edgeRadius / length;
    Vec4 toEdge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toEdge, &offset, scale);
    Vec3_Add_0060D800(out, self->guardPosition, &toEdge);
    DropPointToGround_0049D170(out);
    if (!node) {
        return (GraphNode_t*)self->guardNode;
    }

    GraphNode_t* nearest = node;
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, out, node);
    float nearestSq = Vec3_LengthSquared_0060DA30(&difference);
    float edgeRadiusSq = self->edgeRadius * self->edgeRadius;
    int32_t numConnections = node->NumConnections;
    for (int32_t i = 0; i < numConnections; i++) {
        const GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(node, i);
        if (!(connection->Flags & 1)) {
            continue;
        }
        GraphNode_t* neighbour = (GraphNode_t*)connection->Node;
        if (!neighbour) {
            continue;
        }
        Vec4 fromCentre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromCentre, self->guardPosition, neighbour);
        if (edgeRadiusSq < Vec3_LengthSquared_0060DA30(&fromCentre)) {
            continue;
        }
        Vec4 fromEdge = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromEdge, out, neighbour);
        float distanceSq = Vec3_LengthSquared_0060DA30(&fromEdge);
        if (nearestSq > distanceSq) {
            nearestSq = distanceSq;
            nearest = neighbour;
        }
    }
    *out = AT(Vec4, nearest, 0x0);
    DropPointToGround_0049D170(out);
    return nearest;
}

// Moves the point back to one unit before the hit, or to the guarded position when that is less than
// a unit away (then returns false). The probe becomes the point dropped to the ground.
static bool StopBeforeHit(cAI_CoordinateGuard* self, const Vec4* offset, float hitDistanceSq, Vec4* out, Vec4* probe)
{
    float distance = (float)sqrt(hitDistanceSq);
    distance = (float)(distance - 1.0);
    if (distance < 1.0f) {
        *out = AT(Vec4, self->guardPosition, 0x0);
        *probe = *out;
        DropPointToGround_0049D170(probe);
        return false;
    }
    float scale = (float)((double)distance / Vec3_Length_0060DA40(offset));
    Vec4 toPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toPoint, offset, scale);
    Vec3_Add_0060D800(out, self->guardPosition, &toPoint);
    *probe = *out;
    DropPointToGround_0049D170(probe);
    return true;
}

// Finds where to stand on the edge of the guarded circle in the direction of the point: nearer to
// the centre if the world or an entity is in the way, but not when a member already has a clear line to the edge.
// Returns the node nearest to it, the guarded node if there is none.
// @fn 0x00456310 eax(ecx,s0,s1)
extern "C" GraphNode_t* cAI_CoordinateGuard_FindGuardEdgePoint_00456310(cAI_CoordinateGuard* self, const Vec4* point,
                                                                        Vec4* out)
{
    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, point, self->guardPosition);
    float length = Vec3_Length_0060DA40(&offset);
    float scale = self->edgeRadius / length;
    Vec4 toEdge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toEdge, &offset, scale);
    Vec3_Add_0060D800(out, self->guardPosition, &toEdge);
    Vec4 probe = *out;  // one unit above the ground
    DropPointToGround_0049D170(&probe);
    probe.y += 1.0f;

    if (cAI_CoordinateGuard_IsPointFreeOfMembers_00455CB0(self, &probe)) {
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, self->guardPosition, &probe);
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float hitDistanceSq = kNoHitDistance;
        bool checkEntities = true;
        if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &hitDistanceSq)) {
            checkEntities = StopBeforeHit(self, &offset, hitDistanceSq, out, &probe);
            if (checkEntities) {
                // The original does this twice.
                probe = *out;
                DropPointToGround_0049D170(&probe);
            }
            probe.y += 1.0f;
        }
        if (checkEntities) {
            AT(Vec4, &line, 0x00) = AT(Vec4, self->guardPosition, 0x0);
            AT(Vec4, &line, 0x10) = probe;
            ColLine_t_UpdateDirection_00414CD0(&line);
            hitDistanceSq = kNoHitDistance;
            if (CollisionLineTest_0044EE70(&line, 0x210, &result, &hitDistanceSq, 0)) {
                StopBeforeHit(self, &offset, hitDistanceSq, out, &probe);
                probe.y += 1.0f;
            }
        }
    }

    DropPointToGround_0049D170(out);
    float edgeRadiusSq = self->edgeRadius * self->edgeRadius;
    GraphNode_t* guardNode = (GraphNode_t*)self->guardNode;
    GraphNode_t* node = Graph_FindNearestVisibleNode_00417740(&probe, guardNode, edgeRadiusSq);
    return node ? node : (GraphNode_t*)self->guardNode;
}
