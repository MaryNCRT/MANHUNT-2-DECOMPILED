// Two pack coordinators: cAI_CoordinateInvestigate (listen, walk or run to a place where something
// was noticed) and parts of cAI_CoordinateKillEnemy (removing controllers, reporting the enemy,
// the lead entity).
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    MAX_MEMBERS = 16,
    MAX_CONTROLLERS = 16,
    SLOT_NOT_FOUND = 16,  // aAI_EntityIDArray_FindSlot: no such member

    // cAI_CoordinateInvestigate::state
    INVESTIGATE_LISTEN = 0,
    INVESTIGATE_RUN = 1,
    INVESTIGATE_WALK = 2,
    INVESTIGATE_START = 3,

    // Indexes of cAI_CoordinateInvestigate's awareness thresholds
    THRESHOLD_RUN = 1,
    THRESHOLD_WALK = 2,
    NUM_INVESTIGATE_THRESHOLDS = 3,

    // cAI_CoordinateKillEnemy::state
    KILL_CHASE = 3,
    KILL_FOLLOW_THROUGH = 5,
    KILL_NONE = 6,

    // Controller kinds, kept beside the controller in the coordinator's list
    CONTROLLER_MELEE = 2,
    CONTROLLER_COMBAT_BLIND = 3,
    CONTROLLER_COVER_FIRST = 4,
    CONTROLLER_COVER_LAST = 6,
    CONTROLLER_ORBIT = 8,
    CONTROLLER_GOTO = 9,  // walking investigation, or chase
    CONTROLLER_GOTO_RUN = 0x0A,
    CONTROLLER_STOP = 0x0B,
    CONTROLLER_SEARCH = 0x0D,
    CONTROLLER_FOLLOW_THROUGH = 0x0F,
    CONTROLLER_GOTO_GUNFIRE = 0x19,

    COMMAND_CONTACT_REPORT = 0x14,
    COMMAND_COORDINATOR = 0x15,

    MOVE_WALK = 0,
    MOVE_RUN = 1,

    AWARENESS_LEVEL_NONE = 9,
    AWARENESS_FLAG_10 = 0x10,  // keeps the default limit of the Goto controller

    BODY_FLAG_800000 = 0x800000,
};

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern float g_DarkLightThreshold_00693878;               // light at or under this is dark
extern int32_t g_InvestigateThresholdSets_006E7AEC;  // counts CreateThresholds calls
extern uint8_t vt_aAI_EntityIDArray_0063D178[];
extern uint8_t vt_cAI_CoordinateInvestigate_0063DA74[];

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
float SampleGroundColour_00423364(const float* position);
float GraphNode_t_ComputeLight_0041A400(void* node);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

void* CreateCommand_0046D670(word_t type);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level);
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
uint8_t AITaskParams_t_GetAreaId_00427C20(AITaskParams_t* self);
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
void AITaskParams_t_SetSearchFlag_00427F50(AITaskParams_t* self, int32_t value);
void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);

void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void AIContactInfo_t_Release_00427180(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* contact);
AIContactInfo_t* AllocFactIfNull_007BBD40(AIContactInfo_t* info);

uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
void aAI_EntityIDArray_Allocate16_00440FF0(aAI_EntityIDArray* self);

void aAI_Coordinator_ResetBase_0043FCE0(aAI_Coordinator* self);
word_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
word_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t slot);
aAI_Controller* aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t slot);
word_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_ReleaseSlotsOfController_00440070(aAI_Coordinator* self, aAI_Controller* controller);
aAI_Controller* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self);
cAI_ControllerSearch* aAI_Coordinator_CreateControllerSearch_004401F0(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerStop_00440220(aAI_Coordinator* self);
void aAI_Coordinator_DeleteControllerAt_004403F0(aAI_Coordinator* self, uint8_t entry);
void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetObjectiveDirty_004406E0(aAI_Coordinator* self);
void aAI_Coordinator_ResetAllSlots_00440B00(aAI_Coordinator* self);
void aAI_Coordinator_DeleteAllControllers_0045BC20(aAI_Coordinator* self);
void aAI_Coordinator_ClearControllerList_007BC000(aAI_Coordinator* self);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t kind);

word_t aAI_Controller_SetSignalFlag_0043B4E0(aAI_Controller* self, word_t flag);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t type);
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);

int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* instruction);
void cAI_LeaderMemoryManager_t_StartMemoryTimer_007B56A0(void* self, int32_t leaderId, int32_t enemyId);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);

void cAI_CoordinateInvestigate_ResetData_00458FF0(cAI_CoordinateInvestigate* self);
int32_t cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(int32_t required, int32_t level);
word_t cAI_CoordinateInvestigate_TakeArrivedFlag_00459350(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_ClearThresholds_00459370(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_SetThreshold_00459390(cAI_CoordinateInvestigate* self, word_t index, word_t threshold);
void cAI_CoordinateInvestigate_RefreshController_0045A180(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness,
                                                          int32_t moveSpeedKind);
int32_t cAI_CoordinateInvestigate_StateToThresholdIndex_007C412C(int32_t state);
int32_t cAI_CoordinateInvestigate_CheckTargetSeenTimer_007C4250(cAI_CoordinateInvestigate* self);
int32_t cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0(cAI_CoordinateKillEnemy* self);
}
// @abi 0x00423364 st0(s0)
// @abi 0x0041A400 st0(ecx)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00428850 void(ecx)
// @abi 0x00427980 void(ecx,s0)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427C20 al(ecx)
// @abi 0x00427D30 eax(ecx)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x00427F10 void(ecx,s0)
// @abi 0x00427F50 void(ecx,s0)
// @abi 0x0045D8D2 void(ecx,s0)
// @abi 0x004AF830 void(s0)
// @abi 0x007BBD40 eax(s0)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x00440FF0 void(ecx)
// @abi 0x0043FCE0 void(ecx)
// @abi 0x00440070 void(ecx,s0)
// @abi 0x00440100 eax(ecx)
// @abi 0x004401F0 eax(ecx)
// @abi 0x00440220 eax(ecx)
// @abi 0x004403F0 void(ecx,s0:b)
// @abi 0x00440690 void(ecx,s0:b)
// @abi 0x004406E0 void(ecx)
// @abi 0x00440B00 void(ecx)
// @abi 0x0045BC20 void(ecx)
// @abi 0x007BC000 void(ecx)
// @abi 0x007BC040 void(ecx,s0,s1)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x004204F0 eax(ecx)
// @abi 0x00420570 eax(ecx)
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
// @abi 0x007B56A0 void(ecx,s0,s1)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x00458FF0 void(ecx)
// @abi 0x00459320 eax(s0,s1)
// @abi 0x0045A180 void(ecx,s0,s1)
// @abi 0x007C412C eax(s0)
// @abi 0x007C4250 eax(ecx)

// The three awareness thresholds: listen, run, walk.
static cAI_Awareness_t** Thresholds(cAI_CoordinateInvestigate* self)
{
    return &AT(cAI_Awareness_t*, self, 0x340);
}

// The entity id in the pack at +10, by which the leader memory is looked up.
static int32_t LeaderId(const aAI_Coordinator* self)
{
    return AT(int32_t, self->pack, 0x10);
}

// Virtual 2C of a controller: carry out a command from its coordinator.
static void GiveCommand(aAI_Controller* controller, AITaskParams_t* command, aAI_Coordinator* sender)
{
    CallThis<void>(VFUNC(controller, 0x2C), controller, command, sender);
}

// ---- cAI_CoordinateInvestigate ----

// Makes the members stand and look at the target position. The awareness is not used.
// @fn 0x00459460 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_CreateStopController_00459460(cAI_CoordinateInvestigate* self,
                                                                         cAI_Awareness_t* /*awareness*/)
{
    aAI_Controller* controller = aAI_Coordinator_CreateControllerStop_00440220(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_STOP);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetPosition_00427460(command, (const Vec4*)self->targetPosition);
    AITaskParams_t_SetStopMode_0045D8D2(command, 1);
    GiveCommand(controller, command, self);
}

// Makes the members search a dark target, in a radius of a quarter of the heard level.
// @fn 0x004594B0 void(ecx,s0,s1)
extern "C" void cAI_CoordinateInvestigate_CreateSearchController_004594B0(cAI_CoordinateInvestigate* self,
                                                                           cAI_Awareness_t* awareness, int32_t moveSpeedKind)
{
    cAI_ControllerSearch* controller = aAI_Coordinator_CreateControllerSearch_004401F0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, CONTROLLER_SEARCH);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetNode_004272B0(command, self->targetNode);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, moveSpeedKind);
    AITaskParams_t_SetSearchFlag_00427F50(command, self->value378);

    float radius = 0.0f;
    if (awareness->heardLevel != AWARENESS_LEVEL_NONE) {
        radius = (float)(awareness->heardLevel * 0.25);
    }
    AITaskParams_t_SetRadius_00427DB0(command, radius);
    GiveCommand(controller, command, self);

    controller->value680 = 1;
    self->isSearching = 1;
}

// Lets one member say that it is going to investigate.
// @fn 0x00429130 void(ecx,s0:b)
extern "C" void cAI_CoordinateInvestigate_SayInvestigateComms_00429130(cAI_CoordinateInvestigate* self, uint8_t slot)
{
    if (self->sayComms == 0) {
        return;
    }
    int32_t entityId = self->ids[slot];
    if (entityId != 0 && aAI_Coordinator_GetSlotValue04_0043FE60(self, slot) != 9) {
        aAI_Controller_Speak_007B91B0(self, entityId, 0x0F, 0x10);
    }
}

// Lets the waiting members say, once, that there was nothing.
// @fn 0x007C4160 void(ecx)
extern "C" void cAI_CoordinateInvestigate_SayFoundNothing_007C4160(cAI_CoordinateInvestigate* self)
{
    if (self->sayFoundNothing == 0) {
        return;
    }
    self->sayFoundNothing = 0;
    if (self->count == 0) {
        return;
    }

    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS; slot++) {
        if (membersSeen == self->count) {
            return;
        }
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        membersSeen++;
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) != 0) {
            continue;
        }
        word_t role = aAI_Coordinator_GetSlotValue04_0043FE60(self, slot);
        if (role == 9) {
            aAI_Controller_Speak_007B91B0(self, entityId, 0x22, 0x0D);
        } else if (role == 10) {
            aAI_Controller_Speak_007B91B0(self, entityId, 0x22, 0x0E);
        }
    }
}

// @fn 0x004597E0 eax(ecx)
extern "C" int32_t cAI_CoordinateInvestigate_IsTargetPositionDark_004597E0(cAI_CoordinateInvestigate* self)
{
    float darkLimit = g_DarkLightThreshold_00693878;
    return SampleGroundColour_00423364(self->targetPosition) <= darkLimit ? 1 : 0;
}

// Frees the member list, the controllers and the thresholds.
// @fn 0x004599D0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_Shutdown_004599D0(cAI_CoordinateInvestigate* self)
{
    aAI_EntityIDArray_FreeArray_00440D40(self);
    aAI_Coordinator_DeleteAllControllers_0045BC20(self);
    self->initialised = 0;

    cAI_Awareness_t** thresholds = Thresholds(self);
    for (int32_t i = 0; i < NUM_INVESTIGATE_THRESHOLDS; i++) {
        AIContactInfo_t* threshold = (AIContactInfo_t*)thresholds[i];
        if (threshold != nullptr) {
            AIContactInfo_t_ClearValid_00427130(threshold);
            DeleteAIContactInfo_004AF830(threshold);
        }
    }
    cAI_CoordinateInvestigate_ClearThresholds_00459370(self);
}

// @fn 0x007C4420 void(ecx,s0,s1)
extern "C" void cAI_CoordinateInvestigate_SetThresholdForState_007C4420(cAI_CoordinateInvestigate* self, int32_t state,
                                                                         AIContactInfo_t* threshold)
{
    int32_t index = cAI_CoordinateInvestigate_StateToThresholdIndex_007C412C(state);
    cAI_CoordinateInvestigate_SetThreshold_00459390(self, index, (word_t)threshold);
}

// Lets go of the members whose controller signalled that they are done.
// @fn 0x007C4460 void(ecx)
extern "C" void cAI_CoordinateInvestigate_ReleaseFinishedMembers_007C4460(cAI_CoordinateInvestigate* self)
{
    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot) != 0) {
            cAI_CoordinateInvestigate_SayInvestigateComms_00429130(self, slot);
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
            aAI_Coordinator_SetObjectiveDirty_004406E0(self);
            AT(int32_t, self, 0x33C) = 0;
        }
        membersSeen++;
        if (membersSeen == self->count) {
            return;
        }
    }
}

// Stops the members to listen for a while: 3 seconds in the dark, else a random time.
// @fn 0x007C452C void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_StartListening_007C452C(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    self->state = INVESTIGATE_LISTEN;
    self->previousState = INVESTIGATE_LISTEN;
    cAI_CoordinateInvestigate_CreateStopController_00459460(self, awareness);

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->minListenTimer = 0;

    uint8_t seconds;
    // The original calls the other coordinator's function; both have the node at the same offset.
    if (cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0((cAI_CoordinateKillEnemy*)self) != 0) {
        seconds = 3;
        self->minListenTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(2);
    } else {
        // Divides by zero if both times are the same, as the original does.
        uint8_t range = (uint8_t)(self->maxListenTime - self->minListenTime);
        uint32_t extra = (uint32_t)Random_00401000() % range;
        seconds = (uint8_t)(extra + self->minListenTime);
    }
    self->listenTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(seconds);
    self->arrived = 0;
    self->seenTimer = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Whether enough was seen or heard to pass a threshold. For walking it depends on the word at 2A4
// of the pack: 1 is never, 2 uses the threshold for running.
// @fn 0x007C4680 eax(ecx,s0,s1)
extern "C" int32_t cAI_CoordinateInvestigate_IsThresholdReached_007C4680(cAI_CoordinateInvestigate* self, int32_t index,
                                                                          cAI_Awareness_t* awareness)
{
    cAI_Awareness_t* threshold = Thresholds(self)[index];
    if (index == THRESHOLD_WALK) {
        int32_t mode = AT(int32_t, self->pack, 0x2A4);
        if (mode == 1) {
            return 0;
        }
        if (mode == 2) {
            threshold = Thresholds(self)[THRESHOLD_RUN];
        }
    }
    if (cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(threshold->seenLevel, awareness->seenLevel) != 0) {
        return 1;
    }
    return cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(threshold->heardLevel, awareness->heardLevel) != 0;
}

// @fn 0x007C4720 void(ecx)
extern "C" void cAI_CoordinateInvestigate_CreateThresholds_007C4720(cAI_CoordinateInvestigate* self)
{
    g_InvestigateThresholdSets_006E7AEC++;

    AIContactInfo_t* threshold = AllocFactIfNull_007BBD40(nullptr);
    threshold->hearingLevel = 1;
    threshold->sightLevel = 0;
    cAI_CoordinateInvestigate_SetThresholdForState_007C4420(self, 5, threshold);

    threshold = AllocFactIfNull_007BBD40(nullptr);
    threshold->hearingLevel = 2;
    threshold->sightLevel = 1;
    cAI_CoordinateInvestigate_SetThresholdForState_007C4420(self, 4, threshold);

    threshold = AllocFactIfNull_007BBD40(nullptr);
    threshold->hearingLevel = 3;
    threshold->sightLevel = 2;
    cAI_CoordinateInvestigate_SetThresholdForState_007C4420(self, 3, threshold);
}

// Sends the members to the target, or has them search it when it is dark there.
static void CreateMoveController(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness, int32_t moveSpeedKind,
                                 int32_t controllerKind, int32_t reactionType)
{
    if (cAI_CoordinateInvestigate_IsTargetPositionDark_004597E0(self) != 0) {
        cAI_CoordinateInvestigate_CreateSearchController_004594B0(self, awareness, moveSpeedKind);
        return;
    }

    aAI_Controller* controller = aAI_Coordinator_CreateControllerGoto_00440100(self);
    aAI_Coordinator_AddController_007BC040(self, controller, controllerKind);
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetNode_004272B0(command, self->targetNode);
    AITaskParams_t_SetPosition_00427460(command, (const Vec4*)self->targetPosition);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, moveSpeedKind);
    GiveCommand(controller, command, self);

    aAI_Controller_SetReactionType_0043B520(controller, reactionType);
    if ((awareness->flags & AWARENESS_FLAG_10) == 0) {
        uint32_t useHighLimit = AT(uint32_t, self, 0x388);
        AT(int32_t, controller, 0x4CC) = 1;
        controller->useHighLimit = useHighLimit;
    }
    self->isSearching = 0;
}

// @fn 0x00459E40 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_CreateWalkController_00459E40(cAI_CoordinateInvestigate* self,
                                                                         cAI_Awareness_t* awareness)
{
    CreateMoveController(self, awareness, MOVE_WALK, CONTROLLER_GOTO, 1);
}

// @fn 0x00459EF0 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_CreateRunController_00459EF0(cAI_CoordinateInvestigate* self,
                                                                        cAI_Awareness_t* awareness)
{
    CreateMoveController(self, awareness, MOVE_RUN, CONTROLLER_GOTO_RUN, 0);
}

// @fn 0x007C47F0 void(ecx)
extern "C" void cAI_CoordinateInvestigate_Destructor_007C47F0(cAI_CoordinateInvestigate* self)
{
    self->vtable = (void**)vt_cAI_CoordinateInvestigate_0063DA74;
    if (self->initialised != 0) {
        cAI_CoordinateInvestigate_Shutdown_004599D0(self);
    }
    AIContactInfo_t_Release_00427180((AIContactInfo_t*)self->initialAwareness);
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// @fn 0x0045A080 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_Init_0045A080(cAI_CoordinateInvestigate* self, cAI_Pack* pack)
{
    cAI_CoordinateInvestigate_ResetData_00458FF0(self);
    aAI_EntityIDArray_Allocate16_00440FF0(self);
    self->pack = pack;
    aAI_Coordinator_ClearControllerList_007BC000(self);
    cAI_CoordinateInvestigate_ClearThresholds_00459370(self);
    self->initialised = 1;
    aAI_Coordinator_ResetAllSlots_00440B00(self);
    cAI_CoordinateInvestigate_CreateThresholds_007C4720(self);
}

// @fn 0x007C4850 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateInvestigate_IsBelowRunThreshold_007C4850(cAI_CoordinateInvestigate* self,
                                                                           cAI_Awareness_t* awareness)
{
    return cAI_CoordinateInvestigate_IsThresholdReached_007C4680(self, THRESHOLD_RUN, awareness) == 0;
}

// @fn 0x0044F380 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_StartWalk_0044F380(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    self->state = INVESTIGATE_WALK;
    self->previousState = INVESTIGATE_WALK;
    cAI_CoordinateInvestigate_CreateWalkController_00459E40(self, awareness);
    self->arrived = 0;
    self->seenTimer = 0;
}

// Starts running to the target; if asked, also the 3 second run timer.
// @fn 0x007C4880 void(ecx,s0,s1)
extern "C" void cAI_CoordinateInvestigate_StartRun_007C4880(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness,
                                                             int32_t startTimer)
{
    self->state = INVESTIGATE_RUN;
    self->previousState = INVESTIGATE_RUN;
    cAI_CoordinateInvestigate_CreateRunController_00459EF0(self, awareness);
    self->arrived = 0;
    self->seenTimer = 0;
    if (startTimer != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        self->runTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(3);
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// @fn 0x0045A280 eax(ecx,s0:b)
extern "C" cAI_CoordinateInvestigate* cAI_CoordinateInvestigate_ScalarDeletingDestructor_0045A280(
    cAI_CoordinateInvestigate* self, uint8_t flags)
{
    cAI_CoordinateInvestigate_Destructor_007C47F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// While walking: ends the investigation when the target has been in view long enough, and on
// arrival renews the controller and says that nothing was found.
// @fn 0x007C4930 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_UpdateWalking_007C4930(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    self->value378 = 0;
    if (awareness->seenLevel == AWARENESS_LEVEL_NONE) {
        self->seenTimer = 0;
    } else if (cAI_CoordinateInvestigate_CheckTargetSeenTimer_007C4250(self) != 0) {
        aAI_Coordinator_SetObjectiveDirty_004406E0(self);
        return;
    }
    if (cAI_CoordinateInvestigate_TakeArrivedFlag_00459350(self) != 0) {
        cAI_CoordinateInvestigate_RefreshController_0045A180(self, awareness, MOVE_WALK);
        cAI_CoordinateInvestigate_SayFoundNothing_007C4160(self);
    }
}

// Chooses the first state from what was noticed: walk, run or listen.
// @fn 0x007C4E90 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_UpdateStart_007C4E90(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness)
{
    if (self->hasInitialAwareness != 0) {
        awareness = (cAI_Awareness_t*)self->initialAwareness;
    }
    // Named hasHeard, but it is the seen level that is tested.
    self->hasHeard = awareness->seenLevel != AWARENESS_LEVEL_NONE;

    if (cAI_CoordinateInvestigate_IsThresholdReached_007C4680(self, THRESHOLD_WALK, awareness) != 0) {
        self->surprised = cAI_CoordinateInvestigate_IsAwarenessAtLeast_00459320(Thresholds(self)[THRESHOLD_WALK]->seenLevel,
                                                                                awareness->seenLevel);
        cAI_CoordinateInvestigate_StartWalk_0044F380(self, awareness);
        return;
    }
    if (cAI_CoordinateInvestigate_IsThresholdReached_007C4680(self, THRESHOLD_RUN, awareness) != 0 || self->forceMove != 0) {
        cAI_CoordinateInvestigate_StartRun_007C4880(self, awareness, 1);
        return;
    }
    cAI_CoordinateInvestigate_StartListening_007C452C(self, awareness);
}

// ---- cAI_CoordinateKillEnemy ----

// Takes over the enemy and the options from the objective's instructions, then deletes them.
// @fn 0x0045AFB0 void(ecx,s0,s1)
extern "C" void cAI_CoordinateKillEnemy_SetInstructions_0045AFB0(cAI_CoordinateKillEnemy* self, AITaskParams_t* instructions,
                                                                  aAI_Objective* objective)
{
    self->objective = objective;
    self->enemyId = AITaskParams_t_GetSubjectId_00427B20(instructions);
    self->value2E8 = (uint8_t)AITaskParams_t_GetDuration_00427D30(instructions);
    self->wantsCombat = AITaskParams_t_GetReversePath_00427690(instructions);
    if (self->wantsCombat != 0) {
        self->longLostTimer = AITaskParams_t_GetAreaId_00427C20(instructions);
    }
    AITaskParams_t_Destroy_00428850(instructions);
    DeleteAITaskParams_007AAFF0(instructions);
}

// @fn 0x0045B020 eax(ecx)
extern "C" int32_t cAI_CoordinateKillEnemy_IsChasing_0045B020(cAI_CoordinateKillEnemy* self)
{
    if (self->state == KILL_FOLLOW_THROUGH) {
        return 1;
    }
    return self->state == KILL_CHASE && self->isVisible == 0;
}

// Sets the starting values, unless the coordinator is in use.
// @fn 0x0045B060 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ResetData_0045B060(cAI_CoordinateKillEnemy* self)
{
    if (self->initialised != 0) {
        return;
    }
    aAI_Coordinator_ResetBase_0043FCE0(self);
    self->enemyId = 0;
    self->targetNode = nullptr;
    for (int32_t i = 0; i < 4; i++) {
        self->targetPosition[i] = 0.0f;
    }
    self->value2E8 = 0;
    self->state = KILL_NONE;
    AT(int32_t, self, 0x380) = 0;
    self->hasLeadEntity = 0;
    self->leadEntityId = 0;
    self->requestComms = 0;
    self->enemyHadGun = 0;
    self->isMelee = 0;
    self->enemyHadGunCopy = 0;
    self->isVisible = 0;
    self->wantsCombat = 0;
    self->longLostTimer = 0;
    self->value3A8 = 1;
    self->lostTimer = 0;
    for (int32_t i = 0; i < 4; i++) {
        self->throughDirection[i] = 0.0f;
        self->backDirection[i] = 0.0f;
        self->sidestepOffset[i] = 0.0f;
    }
    self->sidestepDistance = 0.0f;
}

// Lets go of the members whose controller signalled that they are done.
// @fn 0x007C4FA0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ReleaseFinishedMembers_007C4FA0(cAI_CoordinateKillEnemy* self)
{
    uint8_t membersSeen = 0;
    for (uint8_t slot = 0; slot < MAX_MEMBERS; slot++) {
        int32_t entityId = self->ids[slot];
        if (entityId == 0) {
            continue;
        }
        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot) != 0) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
            aAI_Coordinator_SetObjectiveDirty_004406E0(self);
            cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 0x0C, g_AiPeds_006E5A70[entityId],
                                                           self->enemyId);
        }
        membersSeen++;
        if (membersSeen == self->count) {
            return;
        }
    }
}

// Deletes the first controller of a kind, frees its members and leaves the current state.
static void RemoveController(cAI_CoordinateKillEnemy* self, int32_t kind)
{
    for (uint8_t entry = 0; entry < MAX_CONTROLLERS; entry++) {
        aAI_Controller* controller = self->controllers[entry].controller;
        if (controller != nullptr && self->controllers[entry].type == kind) {
            aAI_Coordinator_ReleaseSlotsOfController_00440070(self, controller);
            aAI_Coordinator_DeleteControllerAt_004403F0(self, entry);
            self->state = KILL_NONE;
            return;
        }
    }
}

// @fn 0x007C5090 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_RemoveBlindController_007C5090(cAI_CoordinateKillEnemy* self)
{
    RemoveController(self, CONTROLLER_COMBAT_BLIND);
}

// @fn 0x007C5130 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_RemoveMeleeOrCoverController_007C5130(cAI_CoordinateKillEnemy* self)
{
    for (uint8_t entry = 0; entry < MAX_CONTROLLERS; entry++) {
        aAI_Controller* controller = self->controllers[entry].controller;
        if (controller == nullptr) {
            continue;
        }
        int32_t kind = self->controllers[entry].type;
        if (kind == CONTROLLER_MELEE || (kind >= CONTROLLER_COVER_FIRST && kind <= CONTROLLER_COVER_LAST)) {
            aAI_Coordinator_ReleaseSlotsOfController_00440070(self, controller);
            aAI_Coordinator_DeleteControllerAt_004403F0(self, entry);
            self->isMelee = 0;
            self->state = KILL_NONE;
            return;
        }
    }
}

// @fn 0x0042AE60 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_RemoveOrbitController_0042AE60(cAI_CoordinateKillEnemy* self)
{
    RemoveController(self, CONTROLLER_ORBIT);
}

// @fn 0x00468CA0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_RemoveChaseController_00468CA0(cAI_CoordinateKillEnemy* self)
{
    RemoveController(self, CONTROLLER_GOTO);
}

// @fn 0x007C51E0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_RemoveGotoGunfireController_007C51E0(cAI_CoordinateKillEnemy* self)
{
    RemoveController(self, CONTROLLER_GOTO_GUNFIRE);
}

// @fn 0x007C5280 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_RemoveFollowThroughController_007C5280(cAI_CoordinateKillEnemy* self)
{
    RemoveController(self, CONTROLLER_FOLLOW_THROUGH);
}

// While chasing, sends the chase controller to the enemy's current node. The command is lost
// (never deleted) when there is no such controller, as in the original.
// @fn 0x0045B450 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_SendChaseTarget_0045B450(cAI_CoordinateKillEnemy* self)
{
    if (self->state != KILL_CHASE) {
        return;
    }
    AITaskParams_t* command = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_COORDINATOR);
    AITaskParams_t_SetNode_004272B0(command, self->targetNode);
    AITaskParams_t_SetMoveSpeedKind_00427720(command, 0);

    for (uint8_t entry = 0; entry < MAX_CONTROLLERS; entry++) {
        aAI_Controller* controller = self->controllers[entry].controller;
        if (controller != nullptr && self->controllers[entry].type == CONTROLLER_GOTO) {
            GiveCommand(controller, command, self);
            return;
        }
    }
}

// @fn 0x0045B610 eax(s0)
extern "C" int32_t cAI_CoordinateKillEnemy_StateToThresholdIndex_0045B610(int32_t state)
{
    switch (state) {
    case 0:
        return 1;
    case 1:
        return 0;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return 6;
    }
}

// @fn 0x0045B660 eax(s0)
extern "C" int32_t cAI_CoordinateKillEnemy_StateToAlertLevel_0045B660(int32_t state)
{
    switch (state) {
    case 0:
        return 1;
    case 1:
        return 0;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return 6;
    }
}

// Whether the pack itself (no other source) sees the enemy fully and the enemy holds a weapon.
// @fn 0x007C5322 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateKillEnemy_IsArmedEnemySeen_007C5322(cAI_CoordinateKillEnemy* self, cAI_Awareness_t* awareness)
{
    if (awareness == nullptr || awareness->sourceEntityId != 0 || awareness->seenLevel != 3) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr) {
        return 0;
    }
    return AIEntity_t_IsHoldingWeapon_004204F0(enemy) != 0;
}

// Whether the enemy holds a gun and has body flag 800000 set.
// @fn 0x007C5370 eax(ecx)
extern "C" int32_t cAI_CoordinateKillEnemy_IsEnemyUsingGun_007C5370(cAI_CoordinateKillEnemy* self)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (enemy == nullptr || AIEntity_t_IsHoldingGun_00420570(enemy) == 0) {
        return 0;
    }
    const CPedPerception_t* perception = AT(CPedPerception_t*, g_AiPeds_006E5A70[self->enemyId], 0xF54);
    return (perception->bodyFlags & BODY_FLAG_800000) != 0;
}

// @fn 0x0045BAD0 eax(ecx)
extern "C" int32_t cAI_CoordinateKillEnemy_IsTargetNodeDark_0045BAD0(cAI_CoordinateKillEnemy* self)
{
    if (self->targetNode == nullptr) {
        return 0;
    }
    float darkLimit = g_DarkLightThreshold_00693878;
    return GraphNode_t_ComputeLight_0041A400(self->targetNode) <= darkLimit ? 1 : 0;
}

// Makes a member the lead entity. The slot is not checked: for an entity that is no member the
// original reads past the slots.
// @fn 0x007C53E0 void(ecx,s0)
extern "C" void cAI_CoordinateKillEnemy_SetLeadEntity_007C53E0(cAI_CoordinateKillEnemy* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (controller == nullptr) {
        return;
    }
    aAI_Controller_SetSignalFlag_0043B4E0(controller, 1);
    self->hasLeadEntity = 1;
    self->requestComms = 0;
    cAI_LeaderMemoryManager_t_StartMemoryTimer_007B56A0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId);
    self->leadEntityId = entityId;
}

// Drops the lead entity; its id stays in leadEntityId.
// @fn 0x007C54C0 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ClearLeadEntity_007C54C0(cAI_CoordinateKillEnemy* self)
{
    self->hasLeadEntity = 0;
    self->requestComms = 0;
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, self->leadEntityId);
    if (slot == SLOT_NOT_FOUND) {
        return;
    }
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (controller != nullptr) {
        aAI_Controller_SetSignalFlag_0043B4E0(controller, 0);
    }
}

// Tells the leader's memory where the enemy is, as if fully seen there.
// @fn 0x007C5540 void(ecx)
extern "C" void cAI_CoordinateKillEnemy_ReportEnemyPosition_007C5540(cAI_CoordinateKillEnemy* self)
{
    if (self->count == 0) {
        return;
    }
    AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(COMMAND_CONTACT_REPORT);
    AITaskParams_t_SetSenseKind_00427F10(report, 0);
    AITaskParams_t_SetContactLevel_00427980(report, 3);
    AITaskParams_t_SetNode_004272B0(report, self->targetNode);
    AITaskParams_t_SetPosition_00427460(report, (const Vec4*)self->targetPosition);
    AITaskParams_t_SetReversePath_004275E0(report, 1);
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId,
                                                         report);
}
