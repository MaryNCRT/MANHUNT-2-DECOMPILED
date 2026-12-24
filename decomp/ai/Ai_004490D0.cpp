// Commands that the AI's entity controllers give to their members: running to gunfire, guarding
// a node, hiding and idling; and how the idle controller picks where to go next.
// A controller keeps 16 slots, one per entity; currentSlot is the slot being updated.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiRoutine_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cAI_ControllerGuard.h"
#include "mh2/classes/cAI_ControllerHide.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_GunfireNode_t.h"
#include "mh2/classes/cAI_HelpRequest_t.h"
#include "mh2/classes/cAI_IdleDefinition_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    // AIControllerSlot_t::status
    SLOT_PENDING = 1,
    SLOT_RUNNING = 2,
    SLOT_FAILED = 3,

    // cAI_GunfireSlot_t::subState
    GUNFIRE_RUN_TO_SHOT = 0,
    GUNFIRE_WAIT = 1,
    GUNFIRE_MOVE_TO_NODE = 2,
    GUNFIRE_REACTION = 3,
    GUNFIRE_NONE = 4,

    // cAI_GuardSlot_t::subState
    GUARD_GOTO_NODE = 0,
    GUARD_WANDER = 1,
    GUARD_STAND = 2,

    // cAI_HideSlot_t::subState
    HIDE_HIDING = 0,

    // cAI_IdleSlot_t::subState
    IDLE_STAND = 2,
    IDLE_NODE_LOOK = 6,
    IDLE_GOTO_NODE = 0x0B,
    IDLE_TURN_AROUND = 0x0C,
    IDLE_GOTO_EVENT = 0x0E,
    IDLE_STAND_BLOCKED = 0x11,

    // Types of the commands that go to the entities
    COMMAND_STAND = 0,
    COMMAND_GOTO = 5,
    COMMAND_HIDE = 9,
    COMMAND_GOTO_COMBAT = 0x0D,

    // AIEntity_t::debugState
    DEBUG_STATE_GUARD_GOTO_NODE = 0x13,
    DEBUG_STATE_IDLE_STAND = 0x15,
    DEBUG_STATE_GUARD_WANDER = 0x18,
    DEBUG_STATE_IDLE_NODE_LOOK = 0x29,
    DEBUG_STATE_HIDE = 0x2E,
    DEBUG_STATE_IDLE_GOTO_NODE = 0x35,
    DEBUG_STATE_IDLE_TURN_AROUND = 0x36,
    DEBUG_STATE_IDLE_GOTO_EVENT = 0x38,
    DEBUG_STATE_GUNFIRE_WAIT = 0x3B,
    DEBUG_STATE_GUNFIRE_MOVE_TO_NODE = 0x3C,
    DEBUG_STATE_GUNFIRE_REACTION = 0x3D,
    DEBUG_STATE_IDLE_STAND_BLOCKED = 0x4A,

    CONNECTION_OPEN = 3,  // both kinds of open connection

    MAX_GUNFIRE_NODES = 16,
    MAX_CANDIDATES = 8,
};

const float NO_DISTANCE = 99999.99f;

extern "C" {
extern uint8_t vt_CGraphPath_0063BC8C[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern cAI_Manager_t g_AiManager_006E5F78;
extern float g_DarkLightThreshold_00693878;  // light under this is dark

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);

void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
int32_t CGraphPath_FindPath_0041A180(CGraphPath* self, GraphNode_t* from, GraphNode_t* to, int32_t connectionFlags,
                                     void* request);
int32_t CGraphPath_GetTotalCost_0042A9A0(CGraphPath* self);
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
void Graph_GetNodesInRadius_0041BAC0(EntityList_t* out, const void* position, float radius);
CEntity* EntityList_t_First_007D8970(EntityList_t* self);  // a list of any kind of pointer
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
GraphNode_t* CPedSpace_FindNearestNodeToPoint_004A1F10(CPedSpace* self, PtrList_t* path);

void* CreateCommand_0046D670(word_t type);
void SetupCommand_0043BB20(void* command, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetSecondPosition_00427570(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void* AITaskParams_t_PopAction_0043765C(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);

void AIEntity_t_SetDebugState_004207B0(AIEntity_t* self, int32_t state);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_FaceEntity_00422BB0(AIEntity_t* self, int32_t otherId);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
AITaskParams_t* AIEntity_t_PickRandomIdleAction_00420F60(AIEntity_t* self, int32_t wantFlag10);

word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
void aAI_Controller_AssignNewCommandId_0043B600(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_QueueCommand_0043CA30(aAI_Controller* self, word_t entityId, void* command, word_t commandId);
void aAI_Controller_SignalCoordinatorSlot_0043BA50(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
void aAI_Controller_StartNoticeTimer_007B9AD0(aAI_Controller* self, uint8_t slot, word_t unused);

// Shared by the follow-through, gunfire and hide controllers: writes the slot's sub state.
void cAI_ControllerFollowThrough_SetState_00445C00(aAI_Controller* self, uint8_t slot, word_t state);

int32_t cAI_ControllerGotoGunfire_GetState_00422891(cAI_ControllerGotoGunfire* self, uint8_t slot);
void* cAI_ControllerGotoGunfire_PickRandomUnvisitedNode_007BEBB0(cAI_ControllerGotoGunfire* self);
int32_t cAI_ControllerGotoGunfire_HasReactionTimerExpired_007BEA60(cAI_ControllerGotoGunfire* self);
void cAI_ControllerGotoGunfire_StartReactionTimer_00404B70(cAI_ControllerGotoGunfire* self);
void cAI_ControllerGotoGunfire_StartSayTimer_007BE980(cAI_ControllerGotoGunfire* self, uint8_t slot);
int32_t cAI_ControllerGotoGunfire_IsSayTimerExpired_007BEB20(cAI_ControllerGotoGunfire* self, word_t slot);
void cAI_ControllerGotoGunfire_SayComms08_0043F870(cAI_ControllerGotoGunfire* self, uint8_t slot);
void cAI_ControllerGotoGunfire_SayComms0DOnce_007BEAE0(cAI_ControllerGotoGunfire* self, uint8_t slot);
void cAI_ControllerGotoGunfire_SayComms29_0041F340(cAI_ControllerGotoGunfire* self, uint8_t slot);
int32_t cAI_ControllerGotoGunfire_HandleBegin_007BEEB0(cAI_ControllerGotoGunfire* self);
int32_t cAI_ControllerGotoGunfire_HandleTaskSucceeded_007BEC60(cAI_ControllerGotoGunfire* self);

// The search controller's slots have the same layout as the guard's, and the linker folded
// their accessors: sub state at +0, and at +C "anim started" there, the chosen speech here.
word_t cAI_ControllerSearch_GetSubState_0044F140(aAI_Controller* self, uint8_t slot);
void* cAI_ControllerSearch_GetAnimStarted_0044F300(aAI_Controller* self, uint8_t slot);
void cAI_ControllerSearch_SetAnimStarted_0044F2E0(aAI_Controller* self, uint8_t slot, void* speech);

void cAI_ControllerGuard_SetSubState_00456F80(aAI_Controller* self, uint8_t slot, word_t subState);
word_t cAI_ControllerGuard_GetIsWandering_00449CA0(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_ToggleWandering_007BF5B0(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_StartWaitTimer_0045CEC0(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_ClearWaitTimer_00449D10(cAI_ControllerGuard* self, uint8_t slot);
int32_t cAI_ControllerGuard_CheckSpeechTimer_007BF0D0(cAI_ControllerGuard* self, uint8_t slot);
int32_t cAI_ControllerGuard_DecrementSpeechCount_00449DC0(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_SetRandomSpeechCount_007BF030(cAI_ControllerGuard* self, uint8_t slot);
void cAI_ControllerGuard_SayIdleSpeech_007BF190(cAI_ControllerGuard* self, int32_t timerExpired);
int32_t cAI_ControllerGuard_IsAwayFromGuardNode_0044A370(cAI_ControllerGuard* self, uint8_t slot);
int32_t cAI_ControllerGuard_ShouldRun_0044A900(cAI_ControllerGuard* self);
void cAI_ControllerGuard_StartStand_007BF7D0(cAI_ControllerGuard* self);

word_t cAI_ControllerHide_GetTargetPed_0044AD60(cAI_ControllerHide* self);
void cAI_ControllerHide_StartTimer_0045C130(cAI_ControllerHide* self, uint8_t slot);

void cAI_ControllerIdle_SetSubState_0044B400(cAI_ControllerIdle* self, uint8_t slot, word_t subState);
void cAI_ControllerIdle_SetNode_0044B810(cAI_ControllerIdle* self, uint8_t slot, void* node);
void* cAI_ControllerIdle_GetNode_0044B870(cAI_ControllerIdle* self, uint8_t slot);
word_t cAI_ControllerIdle_IsPhase0_0044BB60(cAI_ControllerIdle* self, uint8_t slot);
word_t cAI_ControllerIdle_IsPhase1_0044BB80(cAI_ControllerIdle* self, uint8_t slot);
word_t cAI_ControllerIdle_IsPhase2_0044BBA0(cAI_ControllerIdle* self, uint8_t slot);
void cAI_ControllerIdle_ClearTaskSpeech_0044C740(cAI_ControllerIdle* self);
void cAI_ControllerIdle_RemoveCandidateEntity_0044C320(cAI_ControllerIdle* self, word_t entity);
void cAI_ControllerIdle_RemoveCandidateNode_0044C360(cAI_ControllerIdle* self, word_t node);
int32_t cAI_ControllerIdle_IsEventUrgent_0044C410(uint32_t eventType);
float cAI_ControllerIdle_GetEventRadius_0044C450(uint32_t eventType);
int32_t cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(cAI_CoordinateIdle* self, word_t entity);
int32_t cAI_CoordinateIdle_IsNodeRecentlyUsed_00458480(cAI_CoordinateIdle* self, void* node);

cAI_HelpRequest_t* cAI_Manager_t_GetRequestByHelper_00453A90(cAI_Manager_t* self, int32_t helperId);
int32_t cAI_Manager_t_TakeRequestPosition_007B4B70(cAI_Manager_t* self, int32_t helperId, GraphNode_t** node,
                                                   Vec4** position);
void cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(cAI_Manager_t* self);
}
// @abi 0x00401000 eax()
// @abi 0x00580EF0 void(s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x0041A180 eax(ecx,s0,s1,s2,s3)
// @abi 0x0042A9A0 eax(ecx)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x0041BAC0 void(ecx,s0,s1)
// @abi 0x007D8970 eax(ecx)
// @abi 0x007D8A30 eax(ecx)
// @abi 0x004A1F10 eax(ecx,s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x0043BB20 void(s0,s1,s2,s3,s4,s5)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x004273A0 void(ecx,s0)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00427570 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x0043765C eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x004207B0 void(ecx,s0)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x00422BB0 void(ecx,s0)
// @abi 0x004204B0 eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x00420F60 eax(ecx,s0)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043B5D0 void(ecx,s0:b,s1)
// @abi 0x0043B600 void(ecx,s0:b)
// @abi 0x0043B640 eax(ecx,s0:b)
// @abi 0x0043CA30 void(ecx,s0,s1,s2)
// @abi 0x0043BA50 void(ecx,s0:b)
// @abi 0x004346A0 eax(ecx)
// @abi 0x007B9AD0 void(ecx,s0:b,s1)
// @abi 0x00445C00 void(ecx,s0:b,s1)
// @abi 0x00422891 eax(ecx,s0:b)
// @abi 0x007BEBB0 eax(ecx)
// @abi 0x007BEA60 eax(ecx)
// @abi 0x00404B70 void(ecx)
// @abi 0x007BE980 void(ecx,s0:b)
// @abi 0x007BEB20 eax(ecx,s0)
// @abi 0x0043F870 void(ecx,s0:b)
// @abi 0x007BEAE0 void(ecx,s0:b)
// @abi 0x0041F340 void(ecx,s0:b)
// @abi 0x007BEEB0 eax(ecx)
// @abi 0x007BEC60 eax(ecx)
// @abi 0x0044F140 eax(ecx,s0:b)
// @abi 0x0044F300 eax(ecx,s0:b)
// @abi 0x0044F2E0 void(ecx,s0:b,s1)
// @abi 0x00456F80 void(ecx,s0:b,s1)
// @abi 0x00449CA0 eax(ecx,s0:b)
// @abi 0x007BF5B0 void(ecx,s0:b)
// @abi 0x0045CEC0 void(ecx,s0:b)
// @abi 0x00449D10 void(ecx,s0:b)
// @abi 0x007BF0D0 eax(ecx,s0:b)
// @abi 0x00449DC0 eax(ecx,s0:b)
// @abi 0x007BF030 void(ecx,s0:b)
// @abi 0x007BF190 void(ecx,s0)
// @abi 0x0044A370 eax(ecx,s0:b)
// @abi 0x0044A900 eax(ecx)
// @abi 0x007BF7D0 void(ecx)
// @abi 0x0044AD60 eax(ecx)
// @abi 0x0045C130 void(ecx,s0:b)
// @abi 0x0044B400 void(ecx,s0:b,s1)
// @abi 0x0044B810 void(ecx,s0:b,s1)
// @abi 0x0044B870 eax(ecx,s0:b)
// @abi 0x0044BB60 eax(ecx,s0:b)
// @abi 0x0044BB80 eax(ecx,s0:b)
// @abi 0x0044BBA0 eax(ecx,s0:b)
// @abi 0x0044C740 void(ecx)
// @abi 0x0044C320 void(ecx,s0)
// @abi 0x0044C360 void(ecx,s0)
// @abi 0x0044C410 eax(s0)
// @abi 0x0044C450 st0(s0)
// @abi 0x004584E0 eax(ecx,s0)
// @abi 0x00458480 eax(ecx,s0)
// @abi 0x00453A90 eax(ecx,s0)
// @abi 0x007B4B70 eax(ecx,s0,s1,s2)
// @abi 0x004344F0 void(ecx)

// Where an entity stands: the translation of its clump's frame matrix.
static inline const Vec4* EntityPosition(const CEntity* entity)
{
    return entity ? &AT(const Vec4, *(uint8_t**)entity->clump, 0x70) : nullptr;
}

static inline const Vec4* MemberPosition(const AIEntity_t* member)
{
    return EntityPosition(g_AiPeds_006E5A70[member->id]);
}

static inline AIEntity_t* CurrentMember(aAI_Controller* self)
{
    return g_AiEntities_006E5B74[self->ids[self->currentSlot]];
}

// Marks the current slot as running a new command.
static inline void BeginCommand(aAI_Controller* self)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, self->currentSlot, SLOT_RUNNING);
    aAI_Controller_AssignNewCommandId_0043B600(self, self->currentSlot);
}

static inline AITaskParams_t* NewCommand(word_t type, word_t a2, word_t a3, word_t a4, word_t target)
{
    void* command = CreateCommand_0046D670(type);
    SetupCommand_0043BB20(command, a2, a3, a4, target, 0);
    return (AITaskParams_t*)command;
}

// Queues the command for the member in the current slot; returns the member's id.
static inline int32_t QueueForCurrentMember(aAI_Controller* self, AITaskParams_t* command)
{
    int32_t entityId = self->ids[self->currentSlot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    return entityId;
}

// ---------------------------------------------------------------- cAI_ControllerGotoGunfire

static inline void FaceGunfire(cAI_ControllerGotoGunfire* self, AIEntity_t* member)
{
    const Vec4* position = MemberPosition(member);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, self->position, position);
    AIEntity_t_SetHeading_00422B80(member, &direction, 0);
}

// Makes the current member stand and look to where the shot came from. The first one to do so
// says something and starts the three seconds before the group moves on.
// @fn 0x004490D0 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_StartWait_004490D0(cAI_ControllerGotoGunfire* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == GUNFIRE_WAIT) {
        return;
    }
    BeginCommand(self);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, GUNFIRE_WAIT);
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0, 1, 2, 0);
    AIEntity_t* member = g_AiEntities_006E5B74[QueueForCurrentMember(self, command)];
    AIEntity_t_SetDebugState_004207B0(member, DEBUG_STATE_GUNFIRE_WAIT);
    FaceGunfire(self, member);

    if (self->saidComms29 == 0) {
        cAI_ControllerGotoGunfire_SayComms29_0041F340(self, self->currentSlot);
        self->saidComms29 = 1;
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        self->waitTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(3);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// Sends the current member, ready to fight, to a random node near the shot that nobody visited yet.
// (007BEC60 only seems to use a result: its "lea eax, [eax]" after the call is protection filler.)
// @fn 0x00449200 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_StartMoveToNode_00449200(cAI_ControllerGotoGunfire* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == GUNFIRE_MOVE_TO_NODE) {
        return;
    }
    BeginCommand(self);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, GUNFIRE_MOVE_TO_NODE);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO_COMBAT, 0x0F, 2, 2, 0);

    const GraphNode_t* node = (const GraphNode_t*)cAI_ControllerGotoGunfire_PickRandomUnvisitedNode_007BEBB0(self);
    AITaskParams_t_SetNode_004272B0(command, (void*)node);
    Vec4 position = {node->Position.x, node->Position.y, node->Position.z, node->PositionW};
    position.y -= 1.0f;
    AITaskParams_t_SetPosition_00427460(command, &position);
    AITaskParams_t_SetSecondPosition_00427570(command, (const Vec4*)self->position);
    AITaskParams_t_SetRadius_00427DB0(command, 100.0f);

    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_GUNFIRE_MOVE_TO_NODE);
}

// Makes the current member stand and look to where the shot came from, for its reaction.
// @fn 0x00449300 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_StartReaction_00449300(cAI_ControllerGotoGunfire* self)
{
    if (cAI_ControllerGotoGunfire_GetState_00422891(self, self->currentSlot) == GUNFIRE_REACTION) {
        return;
    }
    BeginCommand(self);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, GUNFIRE_REACTION);
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0, 1, 2, 0);
    AIEntity_t* member = g_AiEntities_006E5B74[QueueForCurrentMember(self, command)];
    AIEntity_t_SetDebugState_004207B0(member, DEBUG_STATE_GUNFIRE_REACTION);
    FaceGunfire(self, member);
}

// Handles a current member whose command failed: after the run it waits, after the wait it moves
// on if everybody waits, and after anything else the coordinator hears of it. Returns whether it did.
// @fn 0x007BED90 eax(ecx)
extern "C" int32_t cAI_ControllerGotoGunfire_HandleTaskFailed_007BED90(cAI_ControllerGotoGunfire* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_FAILED) {
        return 0;
    }
    uint8_t slot = self->currentSlot;
    int32_t failedState = cAI_ControllerGotoGunfire_GetState_00422891(self, slot);
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, GUNFIRE_NONE);
    switch (failedState) {
    case GUNFIRE_RUN_TO_SHOT:
        cAI_ControllerGotoGunfire_StartWait_004490D0(self);
        break;
    case GUNFIRE_WAIT:
        if (self->allWaiting != 0) {
            cAI_ControllerGotoGunfire_StartMoveToNode_00449200(self);
        } else {
            cAI_ControllerGotoGunfire_StartWait_004490D0(self);
        }
        break;
    default:
        aAI_Controller_SignalCoordinatorSlot_0043BA50(self, self->currentSlot);
        break;
    }
    return 1;
}

static inline PtrList_t* PathNodes(CGraphPath* path)
{
    return (PtrList_t*)path->Nodes;
}

static inline void DestroyPath(CGraphPath* path)
{
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    String_t_Dtor_005FDB40((String_t*)&path->Name);
    PtrList_t_Clear_00605A80(PathNodes(path));
}

// Finds the node on the member's way to the shot from which the rest of the way costs less than 20:
// the last one dropped from the front of the path. Null when there is no way, or it is that short.
// @fn 0x0043F690 eax(ecx,s0:b)
extern "C" GraphNode_t* cAI_ControllerGotoGunfire_FindPathNodeNearTarget_0043F690(cAI_ControllerGotoGunfire* self,
                                                                                  uint8_t slot)
{
    const uint32_t maxRestCost = 20;

    GraphNode_t* from = AIEntity_t_GetCurrentNode_004204B0(g_AiEntities_006E5B74[self->ids[slot]]);
    if (!from) {
        return nullptr;
    }

    CGraphPath path;
    path.vtable = (void**)vt_CGraphPath_0063BC8C;
    PtrList_t* nodes = PathNodes(&path);
    nodes->count = 0;
    nodes->head = nullptr;
    nodes->tail = nullptr;
    nodes->cursor = nullptr;
    String_t_String_t_005FDA60((String_t*)&path.Name);
    path.IsNamed = 0;
    path.IsOpen = 1;
    path.TotalCost = 0;
    if (!CGraphPath_FindPath_0041A180(&path, from, (GraphNode_t*)self->node, CONNECTION_OPEN, nullptr)) {
        DestroyPath(&path);
        return nullptr;
    }

    GraphNode_t* dropped = nullptr;
    while ((uint32_t)CGraphPath_GetTotalCost_0042A9A0(&path) >= maxRestCost) {
        PtrListNode_t* head = nodes->head;
        dropped = head ? (GraphNode_t*)head->data : nullptr;
        LinkedList_t_Remove_004EBA80(nodes, head);
        path.TotalCost = 0;  // to be worked out again
    }
    DestroyPath(&path);
    return dropped;
}

// Watches a current member that is carrying out its command.
static inline void UpdateRunningGunfireSlot(cAI_ControllerGotoGunfire* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_RUNNING) {
        return;
    }
    uint8_t slot = self->currentSlot;
    int32_t state = cAI_ControllerGotoGunfire_GetState_00422891(self, slot);
    switch (state) {
    case GUNFIRE_WAIT:
        if (self->allWaiting != 0) {
            CallThis<void>(VFUNC(self, 0x18), self, (int32_t)slot);  // the command succeeded
        }
        break;
    case GUNFIRE_MOVE_TO_NODE:
        cAI_ControllerGotoGunfire_SayComms0DOnce_007BEAE0(self, slot);
        cAI_ControllerGotoGunfire_StartSayTimer_007BE980(self, self->currentSlot);
        if (cAI_ControllerGotoGunfire_IsSayTimerExpired_007BEB20(self, self->currentSlot)) {
            cAI_ControllerGotoGunfire_StartReaction_00449300(self);
            cAI_ControllerGotoGunfire_StartReactionTimer_00404B70(self);
        }
        if (self->saidComms10 != 0) {
            cAI_ControllerGotoGunfire_StartReaction_00449300(self);
        }
        break;
    case GUNFIRE_REACTION:
        if (cAI_ControllerGotoGunfire_HasReactionTimerExpired_007BEA60(self)) {
            CallThis<void>(VFUNC(self, 0x18), self, (int32_t)self->currentSlot);
            cAI_ControllerGotoGunfire_SayComms08_0043F870(self, self->currentSlot);
        }
        break;
    }

    AIEntity_t* member = CurrentMember(self);
    if (member) {
        bool looking = state >= GUNFIRE_RUN_TO_SHOT && state <= GUNFIRE_MOVE_TO_NODE;
        AT(int32_t, member, 0x24C) = looking && self->playerNear != 0;
    }
}

// Updates the current member: starts what it does first, reacts to the end of its command, or
// watches it carry the command out.
// @fn 0x00449870 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_UpdateSlot_00449870(cAI_ControllerGotoGunfire* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self) || cAI_ControllerGotoGunfire_HandleBegin_007BEEB0(self) ||
        cAI_ControllerGotoGunfire_HandleTaskSucceeded_007BEC60(self) ||
        cAI_ControllerGotoGunfire_HandleTaskFailed_007BED90(self)) {
        return;
    }
    UpdateRunningGunfireSlot(self);
}

static inline cAI_GunfireNode_t* GunfireNodes(cAI_ControllerGotoGunfire* self)
{
    return (cAI_GunfireNode_t*)self->nodes;
}

// Collects the lit nodes within 5 units of the shot that have a free line to it, up to 16; and the
// target node itself if that gives fewer than two.
// @fn 0x00449920 void(ecx)
extern "C" void cAI_ControllerGotoGunfire_GatherNodes_00449920(cAI_ControllerGotoGunfire* self)
{
    EntityList_t nearby;  // of GraphNode_t*
    nearby.begin = nullptr;
    nearby.end = nullptr;
    nearby.capacityEnd = nullptr;
    nearby.iterOwner = nullptr;
    nearby.iterPos = nullptr;
    const Vec4* target = (const Vec4*)self->position;
    Graph_GetNodesInRadius_0041BAC0(&nearby, target, 5.0f);

    GraphNode_t* node = (GraphNode_t*)EntityList_t_First_007D8970(&nearby);
    while (node) {
        if (node != self->node) {
            float light = node->ForceLit ? 1.0f : node->Light;
            if (!(g_DarkLightThreshold_00693878 > light)) {
                Vec4 eye = {node->Position.x, node->Position.y, node->Position.z, node->PositionW};
                eye.y = (float)(eye.y + (double)0.8f);
                if (!IsLineBlocked_00416420(&eye, target, false)) {
                    GunfireNodes(self)[self->numNodes].node = node;
                    self->numNodes++;
                }
            }
        }
        if (self->numNodes >= MAX_GUNFIRE_NODES) {
            break;
        }
        node = (GraphNode_t*)EntityList_t_Next_007D8A30(&nearby);
    }

    if (self->numNodes <= 1) {
        GunfireNodes(self)[self->numNodes].node = self->node;
        self->numNodes++;
    }
    if (nearby.begin) {
        Mem_Free_00580EF0(nearby.begin);
    }
}

// ---------------------------------------------------------------- cAI_ControllerGuard

// Picks a random node next to the one the member is at, inside the guarded radius. Null when the
// radius is under 1 or none turned up in as many tries as there are connections.
// The original does not check that the member has a current node.
// @fn 0x0044A440 eax(ecx,s0:b)
extern "C" GraphNode_t* cAI_ControllerGuard_PickRandomNeighbourNode_0044A440(cAI_ControllerGuard* self, uint8_t slot)
{
    GraphNode_t* current = AIEntity_t_GetCurrentNode_004204B0(g_AiEntities_006E5B74[self->ids[slot]]);
    if (1.0f > self->radiusSq) {
        return nullptr;
    }
    uint32_t numConnections = current->NumConnections;
    for (uint32_t i = 0; i < numConnections; i++) {
        uint32_t index = (uint32_t)Random_00401000() % numConnections;
        const GraphConnection_t* connection =
            (const GraphConnection_t*)GraphNode_t_GetConnection_0041A380(current, index);
        if (!connection || connection->Flags == 0 || !connection->Node) {
            continue;
        }
        GraphNode_t* neighbour = (GraphNode_t*)connection->Node;
        if (self->radiusSq > Vec3DistanceSquared_00415C60((const Vec3*)self->guardNodeCopy, &neighbour->Position)) {
            return neighbour;
        }
    }
    return nullptr;
}

// Sends the current member to a random node next to it. False when there is none.
// @fn 0x0044A4F0 eax(ecx)
extern "C" int32_t cAI_ControllerGuard_StartWander_0044A4F0(cAI_ControllerGuard* self)
{
    GraphNode_t* node = cAI_ControllerGuard_PickRandomNeighbourNode_0044A440(self, self->currentSlot);
    if (!node) {
        return 0;
    }
    BeginCommand(self);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, GUARD_WANDER);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10, 2, 2, 0);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 1);
    AITaskParams_t_SetRadius_00427DB0(command, 0.4f);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_GUARD_WANDER);
    return 1;
}

// Lets a current member that stands on guard say something now and then: when its countdown of
// stands or its speech timer has run out, and it is not busy with speech, a gesture or a script.
// @fn 0x007BF5F0 void(ecx)
extern "C" void cAI_ControllerGuard_UpdateSpeech_007BF5F0(cAI_ControllerGuard* self)
{
    uint8_t slot = self->currentSlot;
    if (cAI_ControllerSearch_GetAnimStarted_0044F300(self, slot) != nullptr ||
        cAI_ControllerSearch_GetSubState_0044F140(self, slot) != GUARD_STAND) {
        return;
    }
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (member->gestureActive != 0 || member->idleScriptedWeapon != 0) {
        return;
    }

    int32_t timerExpired = cAI_ControllerGuard_CheckSpeechTimer_007BF0D0(self, slot);
    int32_t countedDown = cAI_ControllerGuard_DecrementSpeechCount_00449DC0(self, self->currentSlot);
    if (!countedDown && !timerExpired) {
        return;
    }
    cAI_ControllerGuard_SetRandomSpeechCount_007BF030(self, self->currentSlot);
    AITaskParams_t* action = AIEntity_t_PickRandomIdleAction_00420F60(member, 1);
    if (!action) {
        return;
    }
    void* speech = AITaskParams_t_PopAction_0043765C(action);
    cAI_ControllerSearch_SetAnimStarted_0044F2E0(self, self->currentSlot, speech);
    cAI_ControllerGuard_SayIdleSpeech_007BF190(self, timerExpired);
    AITaskParams_t_Destroy_00428850(action);
    DeleteAITaskParams_007AAFF0(action);
}

// Turns a member that is within 2.5 units of the guard node to the position or the entity that the
// instructions name.
// @fn 0x0044A690 void(ecx,s0:b)
extern "C" void cAI_ControllerGuard_FaceGuardDirection_0044A690(cAI_ControllerGuard* self, uint8_t slot)
{
    if (self->hasFacePosition == 0 && self->faceEntityId == 0) {
        return;
    }
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return;
    }
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    Vec4 position = *MemberPosition(member);
    position.y = (float)(position.y + 1.0);
    Vec4 toNode = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toNode, self->guardNodeCopy, &position);
    if (Vec3_LengthSquared_0060DA30(&toNode) > 6.25f) {
        return;
    }
    if (self->hasFacePosition != 0) {
        AIEntity_t_SetHeading_00422B80(member, self->facePosition, 0);
    } else {
        AIEntity_t_FaceEntity_00422BB0(member, self->faceEntityId);
    }
}

// Sends the current member to the guard node.
// @fn 0x0044A970 void(ecx)
extern "C" void cAI_ControllerGuard_StartGotoGuardNode_0044A970(cAI_ControllerGuard* self)
{
    BeginCommand(self);
    cAI_ControllerGuard_SetSubState_00456F80(self, self->currentSlot, GUARD_GOTO_NODE);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10, 2, 2, 0);
    AITaskParams_t_SetNode_004272B0(command, self->guardNode);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, cAI_ControllerGuard_ShouldRun_0044A900(self));
    AITaskParams_t_SetRadius_00427DB0(command, 0.8f);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_GUARD_GOTO_NODE);
}

// Handles a current member that waits for a command: it goes back to the guard node when it is away
// from it, else it wanders and stands in turn. Returns whether it did.
// @fn 0x007BF8E0 eax(ecx)
extern "C" int32_t cAI_ControllerGuard_HandleBegin_007BF8E0(cAI_ControllerGuard* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != SLOT_PENDING) {
        return 0;
    }
    if (cAI_ControllerGuard_IsAwayFromGuardNode_0044A370(self, self->currentSlot)) {
        cAI_ControllerGuard_StartGotoGuardNode_0044A970(self);
        return 1;
    }

    uint8_t slot = self->currentSlot;
    if (!cAI_ControllerGuard_GetIsWandering_00449CA0(self, slot)) {
        const AiRoutine_t* speech = (const AiRoutine_t*)cAI_ControllerSearch_GetAnimStarted_0044F300(self, slot);
        if (speech && speech->flag10 != 0) {
            return 1;  // stays while it is still speaking
        }
        cAI_ControllerGuard_ClearWaitTimer_00449D10(self, slot);
        cAI_ControllerGuard_ToggleWandering_007BF5B0(self, self->currentSlot);
        if (cAI_ControllerGuard_StartWander_0044A4F0(self)) {
            return 1;
        }
    }
    cAI_ControllerGuard_StartWaitTimer_0045CEC0(self, self->currentSlot);
    cAI_ControllerGuard_ToggleWandering_007BF5B0(self, self->currentSlot);
    cAI_ControllerGuard_StartStand_007BF7D0(self);
    cAI_ControllerGuard_UpdateSpeech_007BF5F0(self);
    return 1;
}

// ---------------------------------------------------------------- cAI_ControllerHide

// Makes the current member hide from the target ped, and starts the time it hides for.
// @fn 0x007BFB40 void(ecx)
extern "C" void cAI_ControllerHide_StartHide_007BFB40(cAI_ControllerHide* self)
{
    BeginCommand(self);
    cAI_ControllerFollowThrough_SetState_00445C00(self, self->currentSlot, HIDE_HIDING);
    word_t target = cAI_ControllerHide_GetTargetPed_0044AD60(self);
    AITaskParams_t* command = NewCommand(COMMAND_HIDE, 8, 2, 2, target);
    AITaskParams_t_SetTarget_004273A0(command, (void*)cAI_ControllerHide_GetTargetPed_0044AD60(self));
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_HIDE);
    cAI_ControllerHide_StartTimer_0045C130(self, self->currentSlot);
}

// ---------------------------------------------------------------- cAI_ControllerIdle

// Makes the current member stand; blocked: because it cannot do what it was going to (?).
// @fn 0x0041B610 void(ecx,s0:b)
extern "C" void cAI_ControllerIdle_StartStand_0041B610(cAI_ControllerIdle* self, bool blocked)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, blocked ? IDLE_STAND_BLOCKED : IDLE_STAND);
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0, 2, 2, 0);
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId],
                                      blocked ? DEBUG_STATE_IDLE_STAND_BLOCKED : DEBUG_STATE_IDLE_STAND);
}

// Sends the current member to the node and remembers the node in its slot.
// @fn 0x0044BE70 void(ecx,s0)
extern "C" void cAI_ControllerIdle_StartGotoNode_0044BE70(cAI_ControllerIdle* self, void* node)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_GOTO_NODE);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10, 2, 2, 0);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);
    AITaskParams_t_SetRadius_00427DB0(command, -1.0f);
    int32_t entityId = QueueForCurrentMember(self, command);
    cAI_ControllerIdle_SetNode_0044B810(self, self->currentSlot, node);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_IDLE_GOTO_NODE);
}

// Makes the current member crouch where it is and turn to look behind it.
// @fn 0x0044BF30 void(ecx)
extern "C" void cAI_ControllerIdle_StartTurnAround_0044BF30(cAI_ControllerIdle* self)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_TURN_AROUND);
    AITaskParams_t* command = NewCommand(COMMAND_STAND, 0, 2, 2, 0);
    command->crouch = 1;
    int32_t entityId = QueueForCurrentMember(self, command);
    AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    AIEntity_t_SetDebugState_004207B0(member, DEBUG_STATE_IDLE_TURN_AROUND);

    const CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (ped) {
        Vec4 behind = AT(const Vec4, *(uint8_t**)ped->clump, 0x60);  // the frame's forward axis
        behind.x = -behind.x;
        behind.z = -behind.z;
        AIEntity_t_SetHeading_00422B80(member, &behind, 1);
    }
}

// The current member stays where it is, says nothing and looks to the node of its slot.
// @fn 0x0044C870 void(ecx)
extern "C" void cAI_ControllerIdle_StartNodeLook_0044C870(cAI_ControllerIdle* self)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_NODE_LOOK);
    cAI_ControllerIdle_ClearTaskSpeech_0044C740(self);
    aAI_Controller_StartNoticeTimer_007B9AD0(self, self->currentSlot, 0);
    AIEntity_t* member = CurrentMember(self);
    AIEntity_t_SetDebugState_004207B0(member, DEBUG_STATE_IDLE_NODE_LOOK);

    const void* node = cAI_ControllerIdle_GetNode_0044B870(self, self->currentSlot);
    if (!node) {
        return;
    }
    const Vec4* position = MemberPosition(member);
    if (position) {
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&direction, node, position);
        AIEntity_t_SetHeading_00422B80(member, &direction, 1);
    }
}

// Sends the current member to look into the help request that the manager gave it.
// The original does not check that there is one.
// @fn 0x0044C940 void(ecx)
extern "C" void cAI_ControllerIdle_StartGotoEvent_0044C940(cAI_ControllerIdle* self)
{
    BeginCommand(self);
    cAI_ControllerIdle_SetSubState_0044B400(self, self->currentSlot, IDLE_GOTO_EVENT);
    int32_t entityId = self->ids[self->currentSlot];
    const cAI_HelpRequest_t* request = cAI_Manager_t_GetRequestByHelper_00453A90(&g_AiManager_006E5F78, entityId);
    AITaskParams_t* command = NewCommand(COMMAND_GOTO, 0x10, 2, 2, 0);

    GraphNode_t* node = nullptr;
    Vec4* position = nullptr;
    cAI_Manager_t_TakeRequestPosition_007B4B70(&g_AiManager_006E5F78, entityId, &node, &position);
    AITaskParams_t_SetNode_004272B0(command, node);
    AITaskParams_t_SetPosition_00427460(command, position);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, cAI_ControllerIdle_IsEventUrgent_0044C410(request->state));
    AITaskParams_t_SetRadius_00427DB0(command, cAI_ControllerIdle_GetEventRadius_0044C450(request->state));

    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, self->currentSlot);
    aAI_Controller_QueueCommand_0043CA30(self, entityId, command, commandId);
    AIEntity_t_SetDebugState_004207B0(g_AiEntities_006E5B74[entityId], DEBUG_STATE_IDLE_GOTO_EVENT);
}

// Which way the member walks the path; the result goes to SetReversePath. The first two tries take
// 1 and then 0, the third 1. After that it depends on the ends of the path that are within 6 units
// of the member: 1 when the first node is the nearer one, 0 for the last, either when both are far.
// @fn 0x0044CCE0 eax(ecx,s0,s1:b)
extern "C" int32_t cAI_ControllerIdle_PickPathDirection_0044CCE0(cAI_ControllerIdle* self, CGraphPath* path,
                                                                uint8_t slot)
{
    const float maxDistanceSq = 36.0f;
    const float tooFar = -1.0f;

    if (!path || cAI_ControllerIdle_IsPhase0_0044BB60(self, slot)) {
        return 1;
    }
    if (cAI_ControllerIdle_IsPhase1_0044BB80(self, slot)) {
        return 0;
    }
    if (cAI_ControllerIdle_IsPhase2_0044BBA0(self, slot)) {
        cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(&g_AiManager_006E5F78);
        return 1;
    }

    int32_t entityId = self->ids[slot];
    if (entityId == 0 || !g_AiEntities_006E5B74[entityId]) {
        return 1;
    }
    const Vec3* position = AIEntity_t_GetPosition_0041D3F0(g_AiEntities_006E5B74[entityId]);
    if (!position) {
        return 1;
    }

    float toFirst = tooFar;
    float toLast = tooFar;
    const PtrListNode_t* head = PathNodes(path)->head;
    if (!head || !head->data) {
        return 1;
    }
    float distanceSq = Vec3DistanceSquared_00415C60(position, (const Vec3*)head->data);
    if (distanceSq < maxDistanceSq) {
        toFirst = distanceSq;
    }
    const PtrListNode_t* tail = PathNodes(path)->tail;
    if (!tail || !tail->data) {
        return 1;
    }
    distanceSq = Vec3DistanceSquared_00415C60(position, (const Vec3*)tail->data);
    if (distanceSq < maxDistanceSq) {
        toLast = distanceSq;
    }

    if (toFirst >= 0.0f && toLast >= 0.0f) {
        return toFirst <= toLast;
    }
    if (toFirst == tooFar && toLast == tooFar) {
        return ~Random_00401000() & 1;
    }
    return toFirst != tooFar;
}

// Finds the candidate entity nearest to the current member. One that the coordinator used lately
// is taken off the list and the search starts again. Null, at 99999.99, when none is left.
// @fn 0x0044CE70 eax(ecx,s0)
extern "C" CEntity* cAI_ControllerIdle_FindNearestCandidateEntity_0044CE70(cAI_ControllerIdle* self,
                                                                         float* outDistanceSq)
{
    *outDistanceSq = NO_DISTANCE;
    if (self->numCandidateEntities == 0) {
        return nullptr;
    }

    const Vec4* position = MemberPosition(CurrentMember(self));
    CEntity** candidates = &AT(CEntity*, self, 0x918);
    CEntity* nearest = nullptr;
    float nearestDistanceSq = NO_DISTANCE;
    uint8_t numSeen = 0;
    for (uint8_t i = 0; i < MAX_CANDIDATES && numSeen != self->numCandidateEntities; i++) {
        CEntity* candidate = candidates[i];
        if (!candidate) {
            continue;
        }
        numSeen++;
        Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&delta, position, EntityPosition(candidate));
        float distanceSq = Vec3_LengthSquared_0060DA30(&delta);
        if (!nearest || nearestDistanceSq > distanceSq) {
            nearestDistanceSq = distanceSq;
            nearest = candidate;
        }
    }

    cAI_CoordinateIdle* coordinator = (cAI_CoordinateIdle*)self->coordinator;
    if (cAI_CoordinateIdle_IsEntityRecentlyUsed_004584E0(coordinator, (word_t)nearest)) {
        cAI_ControllerIdle_RemoveCandidateEntity_0044C320(self, (word_t)nearest);
        nearest = cAI_ControllerIdle_FindNearestCandidateEntity_0044CE70(self, &nearestDistanceSq);
    }
    *outDistanceSq = nearestDistanceSq;
    return nearest;
}

// The same for the candidate nodes.
// @fn 0x0044CFC0 eax(ecx,s0)
extern "C" GraphNode_t* cAI_ControllerIdle_FindNearestCandidateNode_0044CFC0(cAI_ControllerIdle* self,
                                                                             float* outDistanceSq)
{
    *outDistanceSq = NO_DISTANCE;
    if (self->numCandidateNodes == 0) {
        return nullptr;
    }

    const Vec4* position = MemberPosition(CurrentMember(self));
    GraphNode_t** candidates = &AT(GraphNode_t*, self, 0x93C);
    GraphNode_t* nearest = nullptr;
    float nearestDistanceSq = NO_DISTANCE;
    uint8_t numSeen = 0;
    for (uint8_t i = 0; i < MAX_CANDIDATES && numSeen != self->numCandidateNodes; i++) {
        GraphNode_t* candidate = candidates[i];
        if (!candidate) {
            continue;
        }
        numSeen++;
        Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&delta, position, candidate);
        float distanceSq = Vec3_LengthSquared_0060DA30(&delta);
        if (!nearest || nearestDistanceSq > distanceSq) {
            nearestDistanceSq = distanceSq;
            nearest = candidate;
        }
    }

    cAI_CoordinateIdle* coordinator = (cAI_CoordinateIdle*)self->coordinator;
    if (cAI_CoordinateIdle_IsNodeRecentlyUsed_00458480(coordinator, nearest)) {
        cAI_ControllerIdle_RemoveCandidateNode_0044C360(self, (word_t)nearest);
        nearest = cAI_ControllerIdle_FindNearestCandidateNode_0044CFC0(self, &nearestDistanceSq);
    }
    *outDistanceSq = nearestDistanceSq;
    return nearest;
}

// Looks for a node near the member that is worth going to: not the node of the idle definition,
// and at least 5.7 units from the node of its slot. Also forgets the slot's node when the member
// is 11.4 units or more from it. Returns whether *outNode is such a node.
// @fn 0x0044D0F0 eax(ecx,s0:b,s1)
extern "C" int32_t cAI_ControllerIdle_FindNewNodeNearMember_0044D0F0(cAI_ControllerIdle* self, uint8_t slot,
                                                                   GraphNode_t** outNode)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return 0;
    }
    const CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped || !ped->pedSpace) {
        return 0;
    }
    GraphNode_t* node = CPedSpace_FindNearestNodeToPoint_004A1F10(ped->pedSpace, nullptr);
    *outNode = node;
    if (!node || node == ((const cAI_IdleDefinition_t*)self->definition)->node) {
        return 0;
    }

    const GraphNode_t* slotNode = (const GraphNode_t*)cAI_ControllerIdle_GetNode_0044B870(self, self->currentSlot);
    if (node == slotNode) {
        return 0;
    }
    if (slotNode) {
        float minDistance = (float)(5.2f + 0.5);
        float minDistanceSq = (float)((double)minDistance * minDistance);
        if (minDistanceSq > Vec3DistanceSquared_00415C60(&node->Position, &slotNode->Position)) {
            return 0;
        }
        float maxDistance = minDistance + minDistance;
        float maxDistanceSq = (float)((double)maxDistance * maxDistance);
        if (maxDistanceSq <= Vec3DistanceSquared_00415C60((const Vec3*)EntityPosition(ped), &slotNode->Position)) {
            cAI_ControllerIdle_SetNode_0044B810(self, self->currentSlot, nullptr);
        }
    }
    return 1;
}

// Is the member within 4 units of the node of the current slot, with a free line to it?
// @fn 0x0044D290 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerIdle_IsNearSlotNode_0044D290(cAI_ControllerIdle* self, uint8_t slot)
{
    int32_t entityId = self->ids[slot];
    if (entityId == 0) {
        return 0;
    }
    const AIEntity_t* member = g_AiEntities_006E5B74[entityId];
    if (!member) {
        return 0;
    }
    const Vec4* node = (const Vec4*)cAI_ControllerIdle_GetNode_0044B870(self, self->currentSlot);
    if (!node) {
        return 0;
    }
    const Vec4* position = MemberPosition(member);
    if (!position || Vec3DistanceSquared_00415C60((const Vec3*)position, (const Vec3*)node) > 16.0f) {
        return 0;
    }
    Vec4 eye = *position;
    eye.y = (float)(eye.y + 1.0);
    return IsLineBlocked_00416420(&eye, node, false) == 0;
}
