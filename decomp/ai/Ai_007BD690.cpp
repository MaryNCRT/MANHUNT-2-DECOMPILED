// AI controllers that send pack members somewhere: ControllerFollowThrough (run to where the target
// went, then search the nodes around it), ControllerGoto (go to a place and wait there) and the first
// steps of ControllerGotoGunfire. Each runs up to 16 slots, one per entity.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerFollowThrough.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiManager_006E5F78[];
extern float g_GunfirePlayerNearDistSq_00688104;

// Shared by all ControllerFollowThrough instances.
extern int32_t g_SearchListsBuilt_006E7AB4;
extern int32_t g_LeadSearchGiven_006E7AB8;
extern LinkedList_t g_UnusedSearchNodes_006E7ABC;

void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const float* b);
void Vec3_Sub_0060D830(Vec4* out, const float* a, const float* b);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
float Vec3_Length_0060DA40(const Vec4* v);
int32_t Vec3IsZero_0041A300(const float* v);
float AngleBetweenVectorsDeg_00422760(const float* a, const float* b);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
GraphNode_t* List_t_GetHead_00415490(LinkedList_t* self);
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
void PtrList_t_Clear_00605A80(LinkedList_t* self);
void* cLinkedList_t_Append_007B7970(LinkedList_t* self, void* data);
SortedArray_t* SortedArray_t_SortedArray_t_0041F150(SortedArray_t* self);
void SortedArray_t_Init_00446430(SortedArray_t* self, uint16_t capacity, int32_t descending);
void SortedArray_t_InsertFloatKey_00417DD0(SortedArray_t* self, word_t value, float key);
int32_t SortedArray_t_PopFront_004CBB90(SortedArray_t* self, word_t* outValue);
void SortedArray_t_Term_00416750(SortedArray_t* self);
int32_t Graph_CollectNodesWithinDistance_004183A0(GraphNode_t* start, float maxDistance, LinkedList_t* outNodes);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);

AITaskParams_t* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(AITaskParams_t* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
float* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec3* position);  // copies four floats
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_ClaimEnvironmentalExecution_00425500(AIEntity_t* self, void* execution);
void CPed_SetForcedStandAnim_004F9420(CPed* self, bool enable, int32_t animId);
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
void FaceEntity_0043CA80(int32_t entityId, int32_t otherId, bool faceAway);
uint8_t cAI_Manager_t_GetSubpackAreas_0042E0A0(void* self, int32_t subpackId, uint8_t* areaIds);
int32_t aAI_Coordinator_GetSubpackCombatType_0043FCC0(aAI_Coordinator* self);

int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearReactionTaskId_0043B7C0(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_HasReactionTask_0043B7E0(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ConsumeReactionDone_00451540(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_IsPathNearlyDone_0043BFC0(aAI_Controller* self, uint8_t slot);
void Sub_0043C020(aAI_Controller* self);
void aAI_Controller_StartReaction_0043C220(aAI_Controller* self, uint8_t slot);
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AbortSlotCommand_0043C970(aAI_Controller* self, uint8_t slot);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
int32_t aAI_Controller_IsFacingWallAt_0043CB30(aAI_Controller* self, uint8_t slot, void* node);
void* aAI_Controller_FindPathNode_0043D5B0(aAI_Controller* self, uint8_t slot, void* goal, GraphNode_t* from);
int32_t aAI_Controller_UpdatePickupSearch_0043D700(aAI_Controller* self);
word_t aAI_Controller_SpeakTracked_007B92C0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);

int32_t cAI_ControllerGotoGunfire_GetState_00422891(aAI_Controller* self, uint8_t slot);
void* cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(aAI_Controller* self, uint8_t slot);
void cAI_ControllerFollowThrough_SetState_00445C00(aAI_Controller* self, uint8_t slot, word_t state);
void cAI_ControllerFollowThrough_SetSlotGoal_00445C20(aAI_Controller* self, uint8_t slot, void* goal);
int32_t cAI_ControllerFollowThrough_IsNearGoal_004461D0(cAI_ControllerFollowThrough* self, uint8_t slot);
int32_t cAI_ControllerFollowThrough_IsFarFromGoal_00446260(cAI_ControllerFollowThrough* self, uint8_t slot);
void cAI_ControllerFollowThrough_AssignSearchPoint_004468C0(cAI_ControllerFollowThrough* self, uint8_t slot);
void cAI_ControllerFollowThrough_AssignNearestSearchNode_007BDC60(cAI_ControllerFollowThrough* self, uint8_t slot);
int32_t cAI_ControllerFollowThrough_StartIfPending_007BDED0(cAI_ControllerFollowThrough* self);
int32_t cAI_ControllerFollowThrough_UpdateOnFailed_007BDFB0(cAI_ControllerFollowThrough* self);

void cAI_ControllerGoto_ClearVia_00446ED0(cAI_ControllerGoto* self);
void cAI_ControllerGoto_TrySignalCoordinator_00446F30(cAI_ControllerGoto* self);
void cAI_ControllerGoto_SetState_00446FD0(cAI_ControllerGoto* self, uint8_t slot, int32_t state);
int32_t cAI_ControllerGoto_GetState_00446FF0(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearArriveTimer_00447010(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearRetryTimer_00447030(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_SetTargetEntityId_00447050(cAI_ControllerGoto* self, uint8_t slot, int32_t entityId);
int32_t cAI_ControllerGoto_GetTargetEntityId_00447070(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_SetSlotFinished_00447090(cAI_ControllerGoto* self, uint8_t slot, uint32_t finished);
uint32_t cAI_ControllerGoto_IsSlotFinished_004470B0(cAI_ControllerGoto* self, uint8_t slot);
int32_t cAI_ControllerGoto_ConsumeStaggerTimer_00466090(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearStaggerTimer_004471A0(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_ClearAddedFrame_004471E0(cAI_ControllerGoto* self, uint8_t slot);
int32_t cAI_ControllerGoto_WasAddedRecently_00447200(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_FinishAtDestination_00447550(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_StaggerOthers_004CFC70(cAI_ControllerGoto* self, uint8_t exceptSlot);
void cAI_ControllerGoto_ChooseGotoCommand_00447950(cAI_ControllerGoto* self, word_t onlyWhenMoving);
void cAI_ControllerGoto_StartArriveTimer_00454A20(cAI_ControllerGoto* self, uint8_t slot);
int32_t cAI_ControllerGoto_ConsumeArriveTimer_007BE440(cAI_ControllerGoto* self, uint8_t slot);
int32_t cAI_ControllerGoto_ConsumeRetryTimer_00447D70(cAI_ControllerGoto* self, uint8_t slot);
void cAI_ControllerGoto_FinishAndSignal_0043A3B0(cAI_ControllerGoto* self);
void cAI_ControllerGoto_TurnAtDestination_00447E20(cAI_ControllerGoto* self, word_t slot, word_t atNode);
int32_t cAI_ControllerGoto_UpdateOnPending_007BE5E0(cAI_ControllerGoto* self);
int32_t cAI_ControllerGoto_UpdateOnFailed_007BE690(cAI_ControllerGoto* self);
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x00422760 st0(ecx,s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x00415490 eax(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x007B7970 eax(ecx,s0)
// @abi 0x0041F150 eax(ecx)
// @abi 0x00446430 void(ecx,s0:w,s1)
// @abi 0x00417DD0 void(ecx,s0,s1)
// @abi 0x004CBB90 eax(ecx,s0)
// @abi 0x00416750 void(ecx)
// @abi 0x004183A0 eax(s0,s1,s2)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00427510 eax(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x004277C0 eax(ecx)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x00427E50 st0(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x004204B0 eax(ecx)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x00425500 void(ecx,s0)
// @abi 0x004F9420 void(ecx,s0:b,s1)
// @abi 0x0051CD20 eax(ecx)
// @abi 0x0043CA80 void(s0,s1,s2:b)
// @abi 0x0042E0A0 al(ecx,s0,s1)
// @abi 0x0043FCC0 eax(ecx)
// @abi 0x004346A0 eax(ecx)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043B7C0 void(ecx,s0:b)
// @abi 0x0043B7E0 eax(ecx,s0:b)
// @abi 0x00451540 eax(ecx,s0:b)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x0043BFC0 eax(ecx,s0:b)
// @abi 0x0043C020 void(ecx)
// @abi 0x0043C220 void(ecx,s0:b)
// @abi 0x007B98D0 void(ecx,s0:b)
// @abi 0x0043C970 void(ecx,s0:b)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043CB30 eax(ecx,s0:b,s1)
// @abi 0x0043D5B0 eax(ecx,s0:b,s1,s2)
// @abi 0x0043D700 eax(ecx)
// @abi 0x007B92C0 eax(ecx,s0,s1,s2)
// @abi 0x00422891 eax(ecx,s0:b)
// @abi 0x00448B00 eax(ecx,s0:b)
// @abi 0x00445C00 void(ecx,s0:b,s1)
// @abi 0x00445C20 void(ecx,s0:b,s1)
// @abi 0x004461D0 eax(ecx,s0:b)
// @abi 0x00446260 eax(ecx,s0:b)
// @abi 0x004468C0 void(ecx,s0:b)
// @abi 0x007BDC60 void(ecx,s0:b)
// @abi 0x007BDED0 eax(ecx)
// @abi 0x007BDFB0 eax(ecx)
// @abi 0x00446ED0 void(ecx)
// @abi 0x00446F30 void(ecx)
// @abi 0x00446FD0 void(ecx,s0:b,s1)
// @abi 0x00446FF0 eax(ecx,s0:b)
// @abi 0x00447010 void(ecx,s0:b)
// @abi 0x00447030 void(ecx,s0:b)
// @abi 0x00447050 void(ecx,s0:b,s1)
// @abi 0x00447070 eax(ecx,s0:b)
// @abi 0x00447090 void(ecx,s0:b,s1)
// @abi 0x004470B0 eax(ecx,s0:b)
// @abi 0x00466090 eax(ecx,s0:b)
// @abi 0x004471A0 void(ecx,s0:b)
// @abi 0x004471E0 void(ecx,s0:b)
// @abi 0x00447200 eax(ecx,s0:b)
// @abi 0x00447550 void(ecx,s0:b)
// @abi 0x004CFC70 void(ecx,s0:b)
// @abi 0x00447950 void(ecx,s0)
// @abi 0x00454A20 void(ecx,s0:b)
// @abi 0x007BE440 eax(ecx,s0:b)
// @abi 0x00447D70 eax(ecx,s0:b)
// @abi 0x0043A3B0 void(ecx)
// @abi 0x00447E20 void(ecx,s0,s1)
// @abi 0x007BE5E0 eax(ecx)
// @abi 0x007BE690 eax(ecx)

enum {
    kMaxSlots = 16,
    kPlayerAiId = 2,

    // AIControllerSlot_t::status
    kStatusPending = 1,
    kStatusRunning = 2,
    kStatusSucceeded = 4,

    // Slot state of ControllerFollowThrough
    kFollowRunToGoal = 0,
    kFollowGoToGoal = 1,
    kFollowSearchPoint = 2,
    kFollowLeadSearch = 3,
    kFollowDone = 4,

    // Slot state of ControllerGoto
    kGotoMoving0 = 0,  // on the way, moveSpeed 0
    kGotoMoving1 = 1,  // on the way, moveSpeed 1
    kGotoWaiting = 2,  // waits at the destination
    kGotoWaitRetry = 3,
    kGotoDone = 4,

    // Slot state of ControllerGotoGunfire
    kGunfireRunToShot = 0,
    kGunfireWait = 1,

    kCommandGoto = 5,
    kReactionNone = 7,
    kAnimNone = 0x820,

    // AIEntity_t debug states
    kDebugGoto = 0x13,
    kDebugWaitAtDestination = 0x28,
    kDebugRunToGunfire = 0x3A,
    kDebugGoToGoal = 0x3F,
    kDebugSearchPoint = 0x40,
    kDebugLeadSearch = 0x41,
};

static const float kNearlyZero = 1e-5f;

// Where the game entity stands; null without an entity.
static const Vec4* EntityPosition(const CEntity* entity)
{
    return entity ? &AT(const Vec4, *(uint8_t**)entity->clump, 0x70) : nullptr;
}

// The same test as Vec3IsZero, which the original has inlined in some places.
static bool IsNearlyZero(float x, float y, float z)
{
    return fabs(x) <= kNearlyZero && fabs(y) <= kNearlyZero && fabs(z) <= kNearlyZero;
}

static int32_t CurrentEntityId(const aAI_Controller* self)
{
    return self->ids[self->currentSlot];
}

// Reports the current slot's command as succeeded (virtual 0x18).
static void CommandSucceeded(aAI_Controller* self)
{
    CallThis<void>(VFUNC(self, 0x18), self, self->currentSlot);
}

// Sends the current entity to the goal of its slot. ControllerFollowThrough and
// ControllerGotoGunfire have the same slot layout and share the getter.
static void QueueGotoSlotGoal(aAI_Controller* self, int32_t debugState)
{
    AITaskParams_t* command = CreateCommand_0046D670(kCommandGoto);
    SetupCommand_0043BB20(command, 0x10, 2, 2, 0, 0);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    AITaskParams_t_SetNode_004272B0(command, cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(self, self->currentSlot));

    int32_t entityId = CurrentEntityId(self);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command,
                                         aAI_Controller_GetCommandId_0043B640(self, self->currentSlot));
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], debugState);
}

// ---------------------------------------------------------------- ControllerFollowThrough

// Sends the current entity to the shared goal, unless it is already on its way.
// @fn 0x007BD690 void(ecx)
extern "C" void cAI_ControllerFollowThrough_CommandGoToGoal_007BD690(cAI_ControllerFollowThrough* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == kFollowGoToGoal) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, kFollowGoToGoal);
    cAI_ControllerFollowThrough_SetSlotGoal_00445C20(self, self->currentSlot, self->goalPosition);
    QueueGotoSlotGoal(self, kDebugGoToGoal);
}

// Whether the slot's entity has left the areas of its subpack. Only looked at with checkZones set;
// 0 also when there are no areas or the entity is at no node.
// @fn 0x007BD820 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerFollowThrough_IsOutsideSubpackAreas_007BD820(cAI_ControllerFollowThrough* self,
                                                                              uint8_t slot)
{
    if (!self->checkZones) {
        return 0;
    }
    uint8_t areaIds[16];
    int32_t subpackId = aAI_Coordinator_GetSubpackCombatType_0043FCC0(self->coordinator);
    uint8_t numAreas = cAI_Manager_t_GetSubpackAreas_0042E0A0(g_AiManager_006E5F78, subpackId, areaIds);
    if (numAreas == 0) {
        return 0;
    }
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(g_AiEntities_006E5B74[self->ids[slot]]);
    if (!node) {
        return 0;
    }
    for (uint8_t i = 0; i < numAreas; i++) {
        if (areaIds[i] == node->AreaIndex) {
            return 0;
        }
    }
    return 1;
}

// Handles a succeeded command of the current entity. Returns 0 if there is none.
// After the run to the goal a new command follows; a search ends once its reaction is over, and
// then the coordinator is told and no more commands are given.
// @fn 0x007BD9A0 eax(ecx)
extern "C" int32_t cAI_ControllerFollowThrough_UpdateOnSucceeded_007BD9A0(cAI_ControllerFollowThrough* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != kStatusSucceeded) {
        return 0;
    }
    int32_t state = cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, kFollowDone);
    if (state == kFollowRunToGoal) {
        aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusPending);
        return 1;
    }
    if (state >= kFollowGoToGoal && state <= kFollowLeadSearch
        && aAI_Controller_HasReactionTask_0043B7E0(self, self->currentSlot)
        && !aAI_Controller_ConsumeReactionDone_00451540(self, self->currentSlot)) {
        AIEntity_t* entity = g_AiEntities_006E5B74[CurrentEntityId(self)];
        if (!entity || entity->gestureActive) {
            // Still busy with the reaction: stay in this state.
            cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, state);
            return 1;
        }
        aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
        aAI_Controller_ClearReactionTaskId_0043B7C0(self, self->currentSlot);
    }
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
    self->holdCommands = 1;
    return 1;
}

// The point the target probably ran on to: on the line from the goal through the target,
// searchRadius + 10 beyond the target. Zero if the target is gone; if it stands at the goal, only
// the (nearly zero) difference comes back, which callers treat as no point.
// @fn 0x00446010 eax(ecx,s0)
extern "C" Vec4* cAI_ControllerFollowThrough_GetPointBeyondGoal_00446010(cAI_ControllerFollowThrough* self, Vec4* out)
{
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    const Vec4* targetPosition = target ? EntityPosition(g_AiPeds_006E5A70[target->id]) : nullptr;
    if (!targetPosition) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        out->w = 0.0f;
        return out;
    }
    const float* goal = self->goalPosition;
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&point, &targetPosition->x, goal);
    float length = Vec3_Length_0060DA40(&point);
    if (!(fabs(length) <= kNearlyZero)) {
        float extra = (float)(self->searchRadius + 10.0);
        Vec3_Scale_0060D860(&point, &point, (float)(((double)extra + length) / length));
        Vec3_Add_0060D800(&point, &point, goal);
    }
    *out = point;
    return out;
}

// Empties the list of nodes into the shared list of unused search nodes, nearest to the position first.
// @fn 0x00446330 void(s0,s1:4)
extern "C" void SortNodesByDistance_00446330(LinkedList_t* nodes, Vec4 position)
{
    if (nodes->count == 0) {
        return;
    }
    SortedArray_t sorted;
    SortedArray_t_SortedArray_t_0041F150(&sorted);
    SortedArray_t_Init_00446430(&sorted, 256, 0);
    while (nodes->count > 0) {
        GraphNode_t* node = List_t_GetHead_00415490(nodes);
        LinkedList_t_Remove_004EBA80(nodes, nodes->head);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &position.x, &node->Position.x);
        SortedArray_t_InsertFloatKey_00417DD0(&sorted, (word_t)node, Vec3_LengthSquared_0060DA30(&offset));
    }
    word_t node = 0;
    while (SortedArray_t_PopFront_004CBB90(&sorted, &node)) {
        cLinkedList_t_Append_007B7970(&g_UnusedSearchNodes_006E7ABC, (void*)node);
    }
    SortedArray_t_Term_00416750(&sorted);
}

// Empties the list and returns its node nearest to the position, leaving out dark nodes; null if none.
// @fn 0x00446570 eax(s0,s1:4)
extern "C" GraphNode_t* FindNearestNodeInList_00446570(LinkedList_t* nodes, Vec4 position)
{
    if (nodes->count == 0) {
        return nullptr;
    }
    GraphNode_t* nearest = nullptr;
    float nearestDistSq = 0.0f;
    while (nodes->count > 0) {
        GraphNode_t* node = List_t_GetHead_00415490(nodes);
        LinkedList_t_Remove_004EBA80(nodes, nodes->head);
        if (GraphNode_t_IsDark_0041A3D0(node)) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &position.x, &node->Position.x);
        float distSq = Vec3_LengthSquared_0060DA30(&offset);
        if (!nearest || nearestDistSq > distSq) {
            nearestDistSq = distSq;
            nearest = node;
        }
    }
    return nearest;
}

// The point beyond the goal, or the node's place if there is none.
static Vec4 SearchCentre(cAI_ControllerFollowThrough* self, const GraphNode_t* fallback)
{
    Vec4 centre;
    cAI_ControllerFollowThrough_GetPointBeyondGoal_00446010(self, &centre);
    if (Vec3IsZero_0041A300(&centre.x)) {
        centre.x = fallback->Position.x;
        centre.y = fallback->Position.y;
        centre.z = fallback->Position.z;
        centre.w = fallback->PositionW;
    }
    return centre;
}

// Once: collects the nodes within searchRadius of the target for all controllers of this kind.
// @fn 0x00446660 void(ecx)
extern "C" void cAI_ControllerFollowThrough_BuildSearchNodeLists_00446660(cAI_ControllerFollowThrough* self)
{
    if (g_SearchListsBuilt_006E7AB4) {
        return;
    }
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    if (!target) {
        return;
    }
    GraphNode_t* targetNode = AIEntity_t_GetCurrentNode_004204B0(target);
    if (!targetNode) {
        return;
    }
    LinkedList_t nodes = {0, nullptr, nullptr, nullptr};
    if (Graph_CollectNodesWithinDistance_004183A0(targetNode, self->searchRadius, &nodes)) {
        SortNodesByDistance_00446330(&nodes, SearchCentre(self, targetNode));
        g_SearchListsBuilt_006E7AB4 = 1;
    }
    PtrList_t_Clear_00605A80(&nodes);
}

// Of the nodes within 5 of the target, the lit one nearest to the point beyond the goal; else the goal.
// @fn 0x00446770 eax(ecx)
extern "C" void* cAI_ControllerFollowThrough_FindNearestSearchNode_00446770(cAI_ControllerFollowThrough* self)
{
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    if (!target) {
        return self->goalPosition;
    }
    GraphNode_t* targetNode = AIEntity_t_GetCurrentNode_004204B0(target);
    if (!targetNode) {
        return self->goalPosition;
    }
    void* result = nullptr;
    LinkedList_t nodes = {0, nullptr, nullptr, nullptr};
    if (Graph_CollectNodesWithinDistance_004183A0(targetNode, 5.0f, &nodes)) {
        result = FindNearestNodeInList_00446570(&nodes, SearchCentre(self, targetNode));
    }
    if (!result) {
        result = self->goalPosition;
    }
    PtrList_t_Clear_00605A80(&nodes);
    return result;
}

// Gives the current entity its next place to search, with reaction 2 on the way.
// @fn 0x00446930 void(ecx)
extern "C" void cAI_ControllerFollowThrough_CommandSearchPoint_00446930(cAI_ControllerFollowThrough* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == kFollowSearchPoint) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, kFollowSearchPoint);
    cAI_ControllerFollowThrough_AssignSearchPoint_004468C0(self, self->currentSlot);
    QueueGotoSlotGoal(self, kDebugSearchPoint);

    self->reactionType = kReactionNone;
    aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
    aAI_Controller_SetReactionType_0043B520(self, 2);
    aAI_Controller_StartReaction_0043C220(self, self->currentSlot);
}

// Makes the current entity lead the search: to the node nearest to where the target ran, with reaction 3.
// @fn 0x007BDCB0 void(ecx)
extern "C" void cAI_ControllerFollowThrough_CommandLeadSearch_007BDCB0(cAI_ControllerFollowThrough* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == kFollowLeadSearch) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, kFollowLeadSearch);
    cAI_ControllerFollowThrough_AssignNearestSearchNode_007BDC60(self, self->currentSlot);
    QueueGotoSlotGoal(self, kDebugLeadSearch);

    self->reactionType = kReactionNone;
    aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
    aAI_Controller_SetReactionType_0043B520(self, 3);
    aAI_Controller_StartReaction_0043C220(self, self->currentSlot);
    g_LeadSearchGiven_006E7AB8 = 1;
}

// Looks after the running command of the current entity (00446CE0, which UpdateEntity jumps to).
static void UpdateFollowThroughRunning(cAI_ControllerFollowThrough* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != kStatusRunning) {
        return;
    }
    int32_t state = cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot);
    if (state == kFollowRunToGoal) {
        if (cAI_ControllerFollowThrough_IsNearGoal_004461D0(self, self->currentSlot)) {
            CommandSucceeded(self);
            return;
        }
        if (g_SearchListsBuilt_006E7AB4
            && cAI_ControllerFollowThrough_IsFarFromGoal_00446260(self, self->currentSlot)) {
            cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, kFollowDone);
            cAI_ControllerFollowThrough_CommandSearchPoint_00446930(self);
            return;
        }
    } else if (state >= kFollowGoToGoal && state <= kFollowLeadSearch
               && aAI_Controller_IsPathNearlyDone_0043BFC0(self, self->currentSlot)) {
        void* goal = cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(self, self->currentSlot);
        if (aAI_Controller_IsFacingWallAt_0043CB30(self, self->currentSlot, goal)) {
            Sub_0043C020(self);
            CommandSucceeded(self);
            return;
        }
    }
    if (cAI_ControllerFollowThrough_IsOutsideSubpackAreas_007BD820(self, self->currentSlot)) {
        CommandSucceeded(self);
    }
}

// @fn 0x00446DC0 void(ecx)
extern "C" void cAI_ControllerFollowThrough_UpdateEntity_00446DC0(cAI_ControllerFollowThrough* self)
{
    if (cAI_ControllerFollowThrough_StartIfPending_007BDED0(self)
        || cAI_ControllerFollowThrough_UpdateOnSucceeded_007BD9A0(self)
        || cAI_ControllerFollowThrough_UpdateOnFailed_007BDFB0(self)) {
        return;
    }
    UpdateFollowThroughRunning(self);
}

// ---------------------------------------------------------------- ControllerGoto

// Sends the current entity to the destination: directly, or by way of the next path node.
// @fn 0x004472C0 void(ecx)
extern "C" void cAI_ControllerGoto_CommandGoto_004472C0(cAI_ControllerGoto* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGoto_SetTargetEntityId_00447050(self, self->currentSlot, 0);

    int32_t entityId = CurrentEntityId(self);
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    word_t setupKind = 2;
    if (self->moveSpeed == 0) {
        cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoMoving0);
        setupKind = 1;
    } else if (self->moveSpeed == 1) {
        cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoMoving1);
    }

    AITaskParams_t* command = CreateCommand_0046D670(kCommandGoto);
    SetupCommand_0043BB20(command, 0x10, setupKind, 2, 0, 0);
    AT(int32_t, command, 0x60) = self->commandParam60;
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveSpeed);
    AITaskParams_t_SetRadius_00427DB0(command, self->arriveRadius);
    if (self->hasVia) {
        AITaskParams_t_SetNode_004272B0(command, self->destination);
        AITaskParams_t_SetPosition_00427460(command, &self->via);
    } else {
        void* node = self->destination;
        if (!self->goDirectly) {
            GraphNode_t* currentNode = AIEntity_t_GetCurrentNode_004204B0(entity);
            node = aAI_Controller_FindPathNode_0043D5B0(self, self->currentSlot, self->destination, currentNode);
            if (node == self->destination && GraphNode_t_IsDark_0041A3D0((GraphNode_t*)self->destination)) {
                AITaskParams_t_SetRadius_00427DB0(command, 4.0f);
            }
        }
        AITaskParams_t_SetNode_004272B0(command, node);
    }
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command,
                                         aAI_Controller_GetCommandId_0043B640(self, self->currentSlot));
    AIEntity_t_SetDebugState_004207B0(entity, kDebugGoto);
}

// Sends the current entity to the destination while it keeps its mind on another entity.
// @fn 0x00447440 void(ecx,s0)
extern "C" void cAI_ControllerGoto_CommandGotoVsEntity_00447440(cAI_ControllerGoto* self, int32_t targetId)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerGoto_SetTargetEntityId_00447050(self, self->currentSlot, targetId);
    if (self->moveSpeed == 0) {
        cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoMoving0);
    } else if (self->moveSpeed == 1) {
        cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoMoving1);
    }

    CAutoPed* target = g_AiPeds_006E5A70[targetId];
    AITaskParams_t* command = CreateCommand_0046D670(kCommandGoto);
    SetupCommand_0043BB20(command, 0x10, 0, 2, (word_t)target, 1);
    AT(int32_t, command, 0x60) = self->commandParam60;
    AITaskParams_t_SetNode_004272B0(command, self->destination);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, self->moveSpeed);
    AITaskParams_t_SetRadius_00427DB0(command, self->arriveRadius);
    if (self->hasVia) {
        AITaskParams_t_SetPosition_00427460(command, &self->via);
    }

    int32_t entityId = CurrentEntityId(self);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command,
                                         aAI_Controller_GetCommandId_0043B640(self, self->currentSlot));
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], kDebugGoto);
}

// Virtual 0x18: the slot's command is done. Notes an arrival; an entity that joined only just now
// turns to the player and says something.
// @fn 0x004476D0 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_OnCommandSucceeded_004476D0(cAI_ControllerGoto* self, uint8_t slot)
{
    bool wasMoving0 = cAI_ControllerGoto_GetState_00446FF0(self, slot) == kGotoMoving0;
    bool arrived = wasMoving0 || cAI_ControllerGoto_GetState_00446FF0(self, slot) == kGotoMoving1;
    cAI_ControllerGoto_ClearArriveTimer_00447010(self, slot);
    cAI_ControllerGoto_ClearRetryTimer_00447030(self, slot);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, kStatusSucceeded);
    if (arrived) {
        self->anyFinished = 1;
        self->arrived = 1;
    }
    if (wasMoving0 && self->useHighLimit && cAI_ControllerGoto_WasAddedRecently_00447200(self, slot)) {
        int32_t entityId = self->ids[slot];
        FaceEntity_0043CA80(entityId, kPlayerAiId, false);
        aAI_Controller_SpeakTracked_007B92C0(self, entityId, 0x22, 0x35);
        cAI_ControllerGoto_ClearAddedFrame_004471E0(self, slot);
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (entity) {
        AIEntity_t_ClaimEnvironmentalExecution_00425500(entity, nullptr);
    }
}

// Virtual 0x0C: the slot's entity leaves. If it was the last one that had not finished, the
// coordinator gets the signal for the last of the others.
// @fn 0x00447890 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_OnEntityRemoved_00447890(cAI_ControllerGoto* self, uint8_t slot)
{
    if (self->alertOnAdd) {
        AIEntity_t_SetAlertState_00421130(g_AiEntities_006E5B74[self->ids[slot]], 4);
    }
    if (self->count == 1 || cAI_ControllerGoto_IsSlotFinished_004470B0(self, slot)) {
        return;
    }
    uint8_t lastFinished = 0;
    uint8_t seen = 0;
    for (uint8_t other = 0; other < kMaxSlots; other++) {
        if (seen == self->count) {
            break;
        }
        if (other == slot || self->ids[other] == 0) {
            continue;
        }
        seen++;
        if (!cAI_ControllerGoto_IsSlotFinished_004470B0(self, other)) {
            return;
        }
        lastFinished = other;
    }
    if (self->finishAtDestination) {
        cAI_ControllerGoto_FinishAtDestination_00447550(self, lastFinished);
    }
    aAI_Controller_SignalCoordinatorSlot_0043BA50(self, lastFinished);
}

// Ends the slot's forced stand animation (the turn at the destination) once the ped faces within
// 20 degrees of the wanted direction, or if there is none.
// @fn 0x004481B0 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_StopTurnWhenFacing_004481B0(cAI_ControllerGoto* self, uint8_t slot)
{
    CAutoPed* ped = g_AiPeds_006E5A70[self->ids[slot]];
    if ((ped->classFlags & 0xF) != 0xF || ped->forcedStandAnim == kAnimNone) {
        return;
    }
    Vec4 facing = AT(const Vec4, *(uint8_t**)ped->clump, 0x60);
    if (!IsNearlyZero(facing.x, facing.y, facing.z)) {
        Vec3_Scale_0060D860(&facing, &facing, (float)(1.0 / Vec3_Length_0060DA40(&facing)));
    }
    if (Vec3IsZero_0041A300(&self->turnDirection.x)
        || fabs(AngleBetweenVectorsDeg_00422760(&self->turnDirection.x, &facing.x)) < 20.0f) {
        CPed_SetForcedStandAnim_004F9420(ped, false, 0xB);
    }
}

// Virtual 0x2C: takes over the order in params (and frees it). Slots start again if the destination
// or the speed is a new one; otherwise those that wait there just wait anew.
// @fn 0x004483E0 void(ecx,s0,s1)
extern "C" void cAI_ControllerGoto_ReadParams_004483E0(cAI_ControllerGoto* self, AITaskParams_t* params,
                                                       aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    bool changed = false;
    float* destination = AITaskParams_t_GetNode_00427330(params);
    if (destination != self->destination) {
        changed = true;
        cAI_ControllerGoto_ClearVia_00446ED0(self);
    }
    int32_t moveSpeed = AITaskParams_t_GetMoveSpeedKind_004277C0(params);
    if (moveSpeed != self->moveSpeed) {
        changed = true;
    }
    const Vec4* via = AITaskParams_t_GetPosition_00427510(params);
    if (via) {
        self->via.x = via->x;
        self->via.y = via->y;
        self->via.z = via->z;
        AT(float, self, 0x6B0) = via->w;
    }
    self->hasVia = !(self->via.x == 0.0f && self->via.y == 0.0f && self->via.z == 0.0f);
    self->finishAtDestination = AITaskParams_t_GetReversePath_00427690(params);
    self->arriveRadius = AITaskParams_t_GetRadius_00427E50(params);

    uint8_t seen = 0;
    for (uint8_t slot = 0; slot < kMaxSlots; slot++) {
        if (seen == self->count) {
            break;
        }
        if (self->ids[slot] == 0) {
            continue;
        }
        seen++;
        if (aAI_Controller_GetSlotStatus_0043B5F0(self, slot) == 0) {
            continue;
        }
        cAI_ControllerGoto_ClearArriveTimer_00447010(self, slot);
        if (changed) {
            aAI_Controller_AbortSlotCommand_0043C970(self, slot);
            aAI_Controller_SetSlotStatus_0043B5D0(self, slot, kStatusPending);
            cAI_ControllerGoto_ClearRetryTimer_00447030(self, slot);
            cAI_ControllerGoto_SetSlotFinished_00447090(self, slot, 0);
        } else if (cAI_ControllerGoto_GetState_00446FF0(self, slot) == kGotoWaiting) {
            cAI_ControllerGoto_StartArriveTimer_00454A20(self, slot);
        }
    }
    if (changed) {
        self->destination = destination;
        self->moveSpeed = moveSpeed;
    }
    self->commandParam60 = AT(int32_t, params, 0x60);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// The current entity has arrived: starts its wait there and turns it to the place it should look at.
// @fn 0x004487C0 void(ecx)
extern "C" void cAI_ControllerGoto_BeginWaitAtDestination_004487C0(cAI_ControllerGoto* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoWaiting);
    cAI_ControllerGoto_StartArriveTimer_00454A20(self, self->currentSlot);
    cAI_ControllerGoto_TurnAtDestination_00447E20(self, self->currentSlot, 1);

    AIEntity_t* entity = g_AiEntities_006E5B74[CurrentEntityId(self)];
    if (self->hasArriveFacing && !cAI_ControllerGoto_GetTargetEntityId_00447070(self, self->currentSlot)) {
        const Vec4* position = EntityPosition(g_AiPeds_006E5A70[entity->id]);
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        // arriveFacing is a place, not a direction.
        Vec3_Sub_0060D830(&direction, &self->arriveFacing.x, (const float*)position);
        AIEntity_t_SetHeading_00422B80(entity, &direction, 0);
    }
    AIEntity_t_SetDebugState_004207B0(entity, kDebugWaitAtDestination);
}

// Handles a succeeded command of the current entity. Returns 0 if there is none.
// An arrival starts the wait; the slot finishes after the wait (once its reaction is over) or a retry.
// @fn 0x007BE710 eax(ecx)
extern "C" int32_t cAI_ControllerGoto_UpdateOnSucceeded_007BE710(cAI_ControllerGoto* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != kStatusSucceeded) {
        return 0;
    }
    int32_t state = cAI_ControllerGoto_GetState_00446FF0(self, self->currentSlot);
    cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoDone);
    if (state != kGotoWaiting && state != kGotoWaitRetry) {
        cAI_ControllerGoto_BeginWaitAtDestination_004487C0(self);
        cAI_ControllerGoto_ClearStaggerTimer_004471A0(self, self->currentSlot);
        cAI_ControllerGoto_StaggerOthers_004CFC70(self, self->currentSlot);
        return 1;
    }
    if (state == kGotoWaiting && aAI_Controller_HasReactionTask_0043B7E0(self, self->currentSlot)
        && !aAI_Controller_ConsumeReactionDone_00451540(self, self->currentSlot)) {
        AIEntity_t* entity = g_AiEntities_006E5B74[CurrentEntityId(self)];
        if (!entity || entity->gestureActive) {
            // Still busy with the reaction: go on waiting.
            cAI_ControllerGoto_SetState_00446FD0(self, self->currentSlot, kGotoWaiting);
            return 1;
        }
        aAI_Controller_CancelReaction_007B98D0(self, self->currentSlot);
        aAI_Controller_ClearReactionTaskId_0043B7C0(self, self->currentSlot);
    }
    cAI_ControllerGoto_SetSlotFinished_00447090(self, self->currentSlot, 1);
    cAI_ControllerGoto_FinishAndSignal_0043A3B0(self);
    return 1;
}

// Looks after the running command of the current entity (00448690, which UpdateEntity jumps to).
static void UpdateGotoRunning(cAI_ControllerGoto* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != kStatusRunning) {
        return;
    }
    if (cAI_ControllerGoto_ConsumeArriveTimer_007BE440(self, self->currentSlot)) {
        CommandSucceeded(self);
    }
    if (cAI_ControllerGoto_ConsumeRetryTimer_00447D70(self, self->currentSlot)) {
        CommandSucceeded(self);
    }
    if (cAI_ControllerGoto_ConsumeStaggerTimer_00466090(self, self->currentSlot)) {
        int32_t entityId = CurrentEntityId(self);
        CAutoPed* ped = entityId != 0 ? g_AiPeds_006E5A70[entityId] : nullptr;
        if (ped) {
            CAutoPed_StopAct_0051CD20(ped);
            cAI_ControllerGoto_ClearStaggerTimer_004471A0(self, self->currentSlot);
        }
    }
    cAI_ControllerGoto_StopTurnWhenFacing_004481B0(self, self->currentSlot);

    if (AT(int32_t, self, 0x4CC) != 0
        && (uint32_t)cAI_ControllerGoto_GetState_00446FF0(self, self->currentSlot) <= kGotoMoving1
        && aAI_Controller_IsPathNearlyDone_0043BFC0(self, self->currentSlot)
        && aAI_Controller_IsFacingWallAt_0043CB30(self, self->currentSlot, self->destination)) {
        Sub_0043C020(self);
        CommandSucceeded(self);
        return;
    }
    cAI_ControllerGoto_TrySignalCoordinator_00446F30(self);
    cAI_ControllerGoto_ChooseGotoCommand_00447950(self, 1);
}

// @fn 0x00448990 void(ecx)
extern "C" void cAI_ControllerGoto_UpdateEntity_00448990(cAI_ControllerGoto* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self)
        || aAI_Controller_UpdatePickupSearch_0043D700(self)
        || cAI_ControllerGoto_UpdateOnPending_007BE5E0(self)
        || cAI_ControllerGoto_UpdateOnSucceeded_007BE710(self)
        || cAI_ControllerGoto_UpdateOnFailed_007BE690(self)) {
        return;
    }
    UpdateGotoRunning(self);
}

// ---------------------------------------------------------------- ControllerGotoGunfire

// Sends the current entity to where the shot was heard, unless it is already on its way.
// @fn 0x00448B10 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_CommandRunToGunfire_00448B10(cAI_ControllerGotoGunfire* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == kGunfireRunToShot) {
        return;
    }
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, kStatusRunning);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, kGunfireRunToShot);
    QueueGotoSlotGoal(self, kDebugRunToGunfire);
}

// Works out allWaiting (after waitTimer: a lone member waits, or at least two of several do; then
// it stays set) and playerNear.
// @fn 0x00448F30 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_UpdateReadyState_00448F30(cAI_ControllerGotoGunfire* self)
{
    if (!self->allWaiting && self->waitTimer) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        int32_t passed = cGEN_Timer_t_HasPassed_00569AB0(self->waitTimer);
        cGEN_Timer_t_Dtor_00569B60(&timer);
        if (passed) {
            uint8_t seen = 0;
            uint8_t waiting = 0;
            for (uint8_t slot = 0; slot < kMaxSlots; slot++) {
                if (seen == self->count) {
                    break;
                }
                if (self->ids[slot] != 0) {
                    seen++;
                    if (cAI_ControllerGotoGunfire_GetState_00422891(self, slot) == kGunfireWait) {
                        waiting++;
                    }
                }
            }
            self->allWaiting = (self->count == 1 && waiting == 1) || (self->count >= 2 && waiting >= 2);
        }
    }

    self->playerNear = 0;
    if (IsNearlyZero(self->position[0], self->position[1], self->position[2])) {
        return;
    }
    AIEntity_t* player = g_AiEntities_006E5B74[kPlayerAiId];
    const Vec4* playerPosition = player ? EntityPosition(g_AiPeds_006E5A70[player->id]) : nullptr;
    if (!playerPosition) {
        return;
    }
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &playerPosition->x, self->position);
    self->playerNear = g_GunfirePlayerNearDistSq_00688104 > Vec3_LengthSquared_0060DA30(&offset);
}
