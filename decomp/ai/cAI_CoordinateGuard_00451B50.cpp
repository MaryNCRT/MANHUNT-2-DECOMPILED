// AI coordinators, which hand the members of one subpack to controllers: how members are assigned
// (CoordinateBoundary, CoordinateGenericAction, CoordinateGenericCombat), the combat update of
// CoordinateGenericCombat, and the part of CoordinateGuard that deals with single enemies and
// members. Also the update of one member of ControllerStop.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_Objective.h"
#include "mh2/classes/cAI_ControllerBoundary.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_ControllerCombatCover.h"
#include "mh2/classes/cAI_ControllerCombatMelee.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerStop.h"
#include "mh2/classes/cAI_CoordinateBoundary.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_CoordinateGenericCombat.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t g_AiSoundManager_006E4B28[];
extern CAutoPed* g_AiPeds_006E5A70[65];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];

int32_t Random_00401000();
void Vec3_Sub_0060D830(Vec4* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
float Vec3DistanceSquared_00415C60(const void* a, const void* b);
int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
void DropPointToGround_0049D170(Vec4* point);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);

AITaskParams_t* CreateCommand_0046D670(int32_t type);
// The original also passes the AI memory (6E4AF4) in ecx to both Delete functions; it is not used.
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);
int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);

AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                  AIContactInfo_t* info);
void cAI_LeaderMemoryManager_t_SetEnemyTemporaryFlag30_007B5A20(void* self, int32_t leaderId, int32_t enemyId);
void cAI_LeaderMemoryManager_t_UpgradeEnemyKnowledge_007B5A70(void* self, int32_t leaderId, int32_t enemyId,
                                                               int32_t sourceId);
uint8_t aAI_Objective_GetSubpackEntityIds_00440F70(aAI_Objective* self, int32_t* ids);
// The original also passes the identifier manager (6E5968) in ecx; it is not used.
int32_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);

void SetEntityMoodIfValid_004515F0(AIEntity_t* entity);
void RestoreEntityStamina_00440800(int32_t entityId);
uint32_t IsWithinThreeFrames_00401A2C(void* entity);
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
int32_t AIEntity_t_GetHearingLevel_00420CF0(AIEntity_t* self);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t alertState);
int32_t AIEntity_t_IsEnemyVisible_00421F30(AIEntity_t* self, int32_t enemyId);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_SetEnemyVisible_0043E000(AIEntity_t* self, int32_t enemyId, int32_t visible);

void aAI_Controller_SetAlertOnAdd_0043B510(aAI_Controller* self, int32_t alert);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
int32_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus);
void aAI_Controller_RemoveEntity_0043D2D0(aAI_Controller* self, int32_t entityId);
// Called on coordinators too; self is not used.
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
void cAI_ControllerBoundary_SetBoundaryRadiusThunk_00442030(cAI_ControllerBoundary* self, float radius);
int32_t cAI_ControllerStop_HandleTaskFailed_00450E40(cAI_ControllerStop* self);
int32_t cAI_ControllerStop_HandleTaskSucceeded_004517A0(cAI_ControllerStop* self);
int32_t cAI_ControllerStop_HandleBegin_00451AA0(cAI_ControllerStop* self);

int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, int32_t state);
int32_t aAI_Coordinator_GetSlotState_0043FE30(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, int32_t controllerType);
int32_t aAI_Coordinator_GetSlotValue04_0043FE60(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t slot, aAI_Controller* controller);
aAI_Controller* aAI_Coordinator_GetSlotController_0043FEB0(aAI_Coordinator* self, uint8_t slot);
int32_t aAI_Coordinator_TakeSlotSignal_00440050(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_ReleaseSlotsOfController_00440070(aAI_Coordinator* self, aAI_Controller* controller);
cAI_ControllerGoto* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self);
cAI_ControllerCombatMelee* aAI_Coordinator_CreateControllerCombatMelee_00440160(aAI_Coordinator* self);
cAI_ControllerCombatBlind* aAI_Coordinator_CreateControllerCombatBlind_00440190(aAI_Coordinator* self);
cAI_ControllerCombatCover* aAI_Coordinator_CreateControllerCombatCover_004401C0(aAI_Coordinator* self);
cAI_ControllerStop* aAI_Coordinator_CreateControllerStop_00440220(aAI_Coordinator* self);
cAI_ControllerBoundary* aAI_Coordinator_CreateControllerBoundary_00440310(aAI_Coordinator* self);
void aAI_Coordinator_DeleteController_00440620(aAI_Coordinator* self, aAI_Controller* controller);
uint8_t aAI_Coordinator_FindControllerByType_00440640(aAI_Coordinator* self, int32_t type);
void aAI_Coordinator_RemoveEntityFromController_00440690(aAI_Coordinator* self, uint8_t slot);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type);

void* cAI_CoordinateBoundary_FindBoundaryNode_007C2010(cAI_CoordinateBoundary* self, int32_t entityId);

void cAI_CoordinateGuard_ForgetEnemyForMembers_0041EB10(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_SetMemberEngaged_00425020(cAI_CoordinateGuard* self, uint8_t slot, int32_t engaged);
int32_t cAI_CoordinateGuard_GetMemberEngaged_00453980(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_HasMemberSpeechTimer_00453A20(cAI_CoordinateGuard* self, uint8_t slot);
void cAI_CoordinateGuard_SetMemberAnnounced_00453B50(cAI_CoordinateGuard* self, uint8_t slot, int32_t announced);
int32_t cAI_CoordinateGuard_GetMemberAnnounced_00453B70(cAI_CoordinateGuard* self, uint8_t slot);
void cAI_CoordinateGuard_ResetEnemy_00453B90(cAI_CoordinateGuard* self, uint8_t enemyIndex);
cAI_GuardEnemy_t* cAI_GuardEnemy_t_Assign_00453C70(cAI_GuardEnemy_t* self, const cAI_GuardEnemy_t* other);
void cAI_CoordinateGuard_CreateGuardController_00454930(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_StopMemberSpeech_00454B70(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_CheckMemberSpeechTimer_007C2810(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_IsAlertTimerRunning_007C2A90(cAI_CoordinateGuard* self);
int32_t cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_SayGuardWarning_007C3000(cAI_CoordinateGuard* self, uint8_t slot);
}
// @abi 0x00401000 eax()
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x0049D170 void(s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AA0 eax()
// @abi 0x00569B70 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x0046D670 eax(s0)
// @abi 0x007AAFF0 void(s0)
// @abi 0x004AF830 void(s0)
// @abi 0x00427130 void(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00427510 eax(ecx)
// @abi 0x004275E0 void(ecx,s0)
// @abi 0x00427690 eax(ecx)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427A00 eax(ecx)
// @abi 0x00427AB0 void(ecx,s0)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427BA0 void(ecx,s0:b)
// @abi 0x00427D30 eax(ecx)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x00427E50 st0(ecx)
// @abi 0x0045D8D2 void(ecx,s0)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x007B5A20 void(ecx,s0,s1)
// @abi 0x007B5A70 void(ecx,s0,s1,s2)
// @abi 0x00440F70 al(ecx,s0)
// @abi 0x00411442 eax(s0)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x004515F0 void(s0)
// @abi 0x00440800 void(s0)
// @abi 0x00401A2C eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x00420570 eax(ecx)
// @abi 0x00420CD0 eax(ecx,s0)
// @abi 0x00420CF0 eax(ecx)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00421F30 eax(ecx,s0)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x0043E000 void(ecx,s0,s1)
// @abi 0x0043B510 void(ecx,s0)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x0043C690 void(ecx,s0,s1)
// @abi 0x0043D2D0 void(ecx,s0)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x00442030 void(ecx,s0)
// @abi 0x00450E40 eax(ecx)
// @abi 0x004517A0 eax(ecx)
// @abi 0x00451AA0 eax(ecx)
// @abi 0x0041BE56 eax(ecx)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE30 eax(ecx,s0:b)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x0043FE60 eax(ecx,s0:b)
// @abi 0x0043FE70 void(ecx,s0:b,s1)
// @abi 0x0043FEB0 eax(ecx,s0:b)
// @abi 0x00440050 eax(ecx,s0:b)
// @abi 0x00440070 void(ecx,s0)
// @abi 0x00440100 eax(ecx)
// @abi 0x00440160 eax(ecx)
// @abi 0x00440190 eax(ecx)
// @abi 0x004401C0 eax(ecx)
// @abi 0x00440220 eax(ecx)
// @abi 0x00440310 eax(ecx)
// @abi 0x00440620 void(ecx,s0)
// @abi 0x00440640 al(ecx,s0)
// @abi 0x00440690 void(ecx,s0:b)
// @abi 0x007BC040 void(ecx,s0,s1)
// @abi 0x007C2010 eax(ecx,s0)
// @abi 0x0041EB10 void(ecx,s0)
// @abi 0x00425020 void(ecx,s0:b,s1)
// @abi 0x00453980 eax(ecx,s0:b)
// @abi 0x00453A20 eax(ecx,s0:b)
// @abi 0x00453B50 void(ecx,s0:b,s1)
// @abi 0x00453B70 eax(ecx,s0:b)
// @abi 0x00453B90 void(ecx,s0:b)
// @abi 0x00453C70 eax(ecx,s0)
// @abi 0x00454930 void(ecx)
// @abi 0x00454B70 void(ecx,s0:b)
// @abi 0x007C2810 eax(ecx,s0:b)
// @abi 0x007C2A90 eax(ecx)
// @abi 0x007C2F50 eax(ecx,s0)
// @abi 0x007C3000 void(ecx,s0:b)

namespace {

const uint8_t kNumSlots = 16;  // also the "not found" slot

// Controller types, as stored in the coordinator's controller list and slots.
enum {
    kTypeCombatMelee = 2,
    kTypeCombatBlind = 3,
    kTypeCombatOpen = 4,  // (?) 00453290 uses the cover controller for it too
    kTypeCombatCover = 5,
    kTypeWalk = 9,
    kTypeRun = 0xA,
    kTypeStop = 0xB,
    kTypeStand = 0x10,  // the guard coordinator uses it for its guard controller
    kTypeBoundary = 0x13,
};

// Values of a coordinator slot's state.
enum { kSlotAssigned = 0, kSlotFree = 1 };

const int32_t kCommandParams = 0x15;
const int32_t kLevelNone = 9;  // sight and hearing levels
const int32_t kAnimNone = 0x22;

cAI_GuardEnemy_t& Enemy(cAI_CoordinateGuard* self, uint8_t index)
{
    return ((cAI_GuardEnemy_t*)self->enemies)[index];
}

// The pack's word at 10 is used as its leader's AI id.
int32_t LeaderId(const aAI_Coordinator* self)
{
    return self->pack->active;
}

// Where a ped stands (in its clump's frame), null without a ped.
const Vec4* PedPosition(const CAutoPed* ped)
{
    if (!ped) {
        return nullptr;
    }
    uint8_t* frame = *(uint8_t**)ped->clump;
    return (const Vec4*)(frame + 0x70);
}

float DistanceSquared(const void* a, const void* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    return Vec3_LengthSquared_0060DA30(&difference);
}

// Gives a new controller its instructions (virtual SetInstructions).
void SetInstructions(void* controller, AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    CallThis<void>(VFUNC(controller, 0x2C), controller, params, coordinator);
}

void AssignSlot(aAI_Coordinator* self, uint8_t slot, int32_t entityId, aAI_Controller* controller, int32_t type)
{
    aAI_Controller_AddEntity_0043C690(controller, entityId, 1);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, kSlotAssigned);
    aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, type);
}

}  // namespace

// ---- cAI_ControllerStop ----

// What a member does while it stands: takes the alert state or mood of modes 4 to 6, and in mode 5
// turns from the node towards the stop position once it is within 3 m of it.
static void UpdateStanding(cAI_ControllerStop* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != 2) {
        return;
    }
    int32_t id = self->ids[self->currentSlot];
    if (id == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    if (!entity) {
        return;
    }

    if (self->mode == 4 || self->mode == 5) {
        AIEntity_t_SetAlertState_00421130(entity, 1);
    } else if (self->mode == 6) {
        SetEntityMoodIfValid_004515F0(entity);
    }

    if (self->mode != 5) {
        return;
    }
    const Vec3* entityPosition = AIEntity_t_GetPosition_0041D3F0(entity);
    if (entityPosition && Vec3DistanceSquared_00415C60(entityPosition, self->position) < 9.0f) {
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&direction, self->position, self->node);
        AIEntity_t_SetHeading_00422B80(entity, &direction, 1);
    }
}

// Updates the member in the current slot; each step may end the update.
// @fn 0x00451B50 void(ecx)
extern "C" void cAI_ControllerStop_UpdateSlot_00451B50(cAI_ControllerStop* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) == 0) {
        return;
    }
    if (cAI_ControllerStop_HandleBegin_00451AA0(self) || cAI_ControllerStop_HandleTaskSucceeded_004517A0(self) ||
        cAI_ControllerStop_HandleTaskFailed_00450E40(self)) {
        return;
    }
    UpdateStanding(self);
}

// ---- cAI_CoordinateBoundary ----

// Creates a boundary controller for the member in a slot, at the node FindBoundaryNode picks for it
// on the way to the enemy.
// @fn 0x00452040 void(ecx,s0:b)
extern "C" void cAI_CoordinateBoundary_AssignBoundaryController_00452040(cAI_CoordinateBoundary* self, uint8_t slot)
{
    cAI_ControllerBoundary* controller = aAI_Coordinator_CreateControllerBoundary_00440310(self);
    aAI_Coordinator_AddController_007BC040(self, controller, kTypeBoundary);

    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    int32_t id = self->ids[slot];
    AITaskParams_t_SetNode_004272B0(params, cAI_CoordinateBoundary_FindBoundaryNode_007C2010(self, id));
    AITaskParams_t_SetSubjectId_00427AB0(params, self->enemyId);
    SetInstructions(controller, params, self);

    if (self->distance >= 0.0f) {
        cAI_ControllerBoundary_SetBoundaryRadiusThunk_00442030(controller, self->distance);
    }
    aAI_Controller_AddEntity_0043C690(controller, id, 1);
    aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, kSlotAssigned);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kTypeBoundary);
}

// ---- cAI_CoordinateGenericAction ----

// Controller types that free members may join.
static bool IsJoinableActionType(int32_t type)
{
    switch (type) {
    case 0x09: case 0x0A: case 0x0B: case 0x0E: case 0x10: case 0x11: case 0x12:
    case 0x14: case 0x15: case 0x16: case 0x17: case 0x18:
        return true;
    default:
        return false;
    }
}

// Controller types that let their members rest.
static bool IsStaminaRestoringType(int32_t type)
{
    switch (type) {
    case 0x09: case 0x0A: case 0x0B: case 0x0E: case 0x11:
    case 0x14: case 0x15: case 0x16: case 0x17: case 0x18:
        return true;
    default:
        return false;
    }
}

// Takes members that gave a signal out of their controller, lets free members join the first
// suitable controller, and restores the stamina of the members at work.
// @fn 0x004525E0 void(ecx)
extern "C" void cAI_CoordinateGenericAction_AssignIdleMembers_004525E0(cAI_CoordinateGenericAction* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return;
        }
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        numSeen++;

        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotFree) {
            for (uint8_t i = 0; i < 16; i++) {
                aAI_Controller* controller = self->controllers[i].controller;
                if (!controller) {
                    continue;
                }
                int32_t type = self->controllers[i].type;
                if (IsJoinableActionType(type)) {
                    AssignSlot(self, slot, id, controller, type);
                    break;
                }
            }
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotAssigned &&
            aAI_Coordinator_GetSlotController_0043FEB0(self, slot) &&
            IsStaminaRestoringType(aAI_Coordinator_GetSlotValue04_0043FE60(self, slot))) {
            RestoreEntityStamina_00440800(id);
        }
    }
}

// ---- cAI_CoordinateGenericCombat ----

// Takes members that gave a signal out of their controller and lets free members join the first
// combat controller.
// @fn 0x007C2600 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_AssignIdleMembers_007C2600(cAI_CoordinateGenericCombat* self)
{
    if (self->count == 0) {
        return;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }

        if (aAI_Coordinator_TakeSlotSignal_00440050(self, slot)) {
            aAI_Coordinator_RemoveEntityFromController_00440690(self, slot);
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotFree) {
            for (uint8_t i = 0; i < 16; i++) {
                aAI_Controller* controller = self->controllers[i].controller;
                if (!controller) {
                    continue;
                }
                int32_t type = self->controllers[i].type;
                if (type == kTypeCombatMelee || type == kTypeCombatOpen || type == kTypeCombatCover) {
                    AssignSlot(self, slot, id, controller, type);
                    break;
                }
            }
        }

        numSeen++;
        if (numSeen == self->count) {
            return;
        }
    }
}

// Releases the members of a combat controller when none of them is near the enemy any more, or
// when the leader has lost track of the enemy.
// @fn 0x00453390 void(ecx,s0:b)
extern "C" void cAI_CoordinateGenericCombat_UpdateMelee_00453390(cAI_CoordinateGenericCombat* self,
                                                                 uint8_t controllerIndex)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return;
    }

    bool isKnown = info->sightLevel != kLevelNone || (info->hearingLevel != kLevelNone && info->hearingLevel >= 2);
    const Vec3* enemyPosition = isKnown ? info->position : nullptr;
    bool isMemberNear = false;
    if (enemyPosition) {
        uint8_t numSeen = 0;
        for (uint8_t slot = 0; slot < kNumSlots && numSeen != self->count; slot++) {
            int32_t id = self->ids[slot];
            if (id == 0) {
                continue;
            }
            // The original does not check for a member without an AI entity.
            const Vec4* position = PedPosition(g_AiPeds_006E5A70[g_AiEntities_006E5B74[id]->id]);
            numSeen++;
            if (position && self->radiusSq >= Vec3DistanceSquared_00415C60(position, enemyPosition)) {
                isMemberNear = true;
                break;
            }
        }
    }
    if (!isMemberNear) {
        aAI_Coordinator_ReleaseSlotsOfController_00440070(self, self->controllers[controllerIndex].controller);
    }
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
}

static void CreateMeleeController(cAI_CoordinateGenericCombat* self)
{
    cAI_ControllerCombatMelee* controller = aAI_Coordinator_CreateControllerCombatMelee_00440160(self);
    aAI_Coordinator_AddController_007BC040(self, (aAI_Controller*)controller, kTypeCombatMelee);

    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->enemyId);
    AITaskParams_t_SetAreaId_00427BA0(params, 4);
    SetInstructions(controller, params, self);
}

// The controller is always added as type 5, also in mode 4. UpdateCombat looks for type 4 then, so in
// mode 4 it does not find this controller and creates another one (the original's behaviour).
static void CreateCoverController(cAI_CoordinateGenericCombat* self)
{
    cAI_ControllerCombatCover* controller = aAI_Coordinator_CreateControllerCombatCover_004401C0(self);
    aAI_Coordinator_AddController_007BC040(self, (aAI_Controller*)controller, kTypeCombatCover);

    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    AITaskParams_t_SetSubjectId_00427AB0(params, self->enemyId);
    AITaskParams_t_SetAreaId_00427BA0(params, 4);
    if (self->node) {
        AITaskParams_t_SetNode_004272B0(params, self->node);
        AITaskParams_t_SetRadius_00427DB0(params, self->nodeRadius);
    }
    SetInstructions(controller, params, self);
}

// Creates the controller that belongs to the coordinator's mode.
// @fn 0x00453480 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_CreateController_00453480(cAI_CoordinateGenericCombat* self)
{
    switch (self->mode) {
    case kTypeCombatMelee:
        CreateMeleeController(self);
        break;
    case kTypeCombatOpen:
    case kTypeCombatCover:
        CreateCoverController(self);
        break;
    }
}

// Creates the combat controller once a member of the subpack is near the enemy.
static void StartCombatWhenNear(cAI_CoordinateGenericCombat* self)
{
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, LeaderId(self), self->enemyId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return;
    }

    // Unlike UpdateMelee this also wants a sight level of at least 1.
    bool isKnown = (info->sightLevel != kLevelNone && info->sightLevel >= 1) ||
                   (info->hearingLevel != kLevelNone && info->hearingLevel >= 2);
    const Vec3* enemyPosition = isKnown ? info->position : nullptr;
    if (enemyPosition) {
        int32_t memberIds[32];
        uint8_t numMembers = aAI_Objective_GetSubpackEntityIds_00440F70(self->objective, memberIds);
        for (uint8_t i = 0; i < numMembers; i++) {
            const Vec4* position = PedPosition(g_AiPeds_006E5A70[g_AiEntities_006E5B74[memberIds[i]]->id]);
            if (position && self->radiusSq >= DistanceSquared(position, enemyPosition)) {
                cAI_CoordinateGenericCombat_CreateController_00453480(self);
                break;
            }
        }
    }
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
}

// Watches the combat controller of the current mode, or tries to start one.
// @fn 0x00453680 void(ecx)
extern "C" void cAI_CoordinateGenericCombat_UpdateCombat_00453680(cAI_CoordinateGenericCombat* self)
{
    int32_t type = self->mode;
    if (type != kTypeCombatMelee && type != kTypeCombatOpen && type != kTypeCombatCover) {
        return;
    }
    uint8_t controllerIndex = aAI_Coordinator_FindControllerByType_00440640(self, type);
    if (controllerIndex == 16) {
        StartCombatWhenNear(self);
    } else {
        cAI_CoordinateGenericCombat_UpdateMelee_00453390(self, controllerIndex);
    }
}

// ---- cAI_CoordinateGuard ----

// Tells the leader which of the known enemies a member sees.
// @fn 0x00465D60 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_UpdateMemberSight_00465D60(cAI_CoordinateGuard* self, uint8_t slot)
{
    if (self->numEnemies == 0) {
        return;
    }
    int32_t id = self->ids[slot];
    if (id == 0) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    if (!entity || !IsWithinThreeFrames_00401A2C(entity)) {
        return;
    }

    for (uint8_t i = 0; i < self->numEnemies; i++) {
        int32_t enemyId = Enemy(self, i).entityId;
        int32_t sightLevel = AIEntity_t_GetSightLevel_00420CD0(entity, enemyId);
        if (sightLevel == kLevelNone || sightLevel == 0) {
            continue;
        }
        int32_t leaderId = LeaderId(self);
        if (leaderId == 0) {
            continue;
        }
        cAI_LeaderMemoryManager_t_SetEnemyTemporaryFlag30_007B5A20(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyId);
        if (sightLevel == 1) {
            cAI_LeaderMemoryManager_t_UpgradeEnemyKnowledge_007B5A70(g_AiLeaderMemoryManager_006E6D80, leaderId,
                                                                     enemyId, id);
        }
    }
}

// Creates a combat controller against an enemy: blind when the guard is set to that, else melee
// or cover by the subpack's stance.
// @fn 0x00454140 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StartCombat_00454140(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    int32_t enemyId = enemy.entityId;
    aAI_Controller* controller = nullptr;
    AITaskParams_t* params = nullptr;

    if (self->blindCombat) {
        controller = (aAI_Controller*)aAI_Coordinator_CreateControllerCombatBlind_00440190(self);
        aAI_Coordinator_AddController_007BC040(self, controller, kTypeCombatBlind);
        params = CreateCommand_0046D670(kCommandParams);
        AITaskParams_t_SetSubjectId_00427AB0(params, enemyId);
        enemy.controllerType = kTypeCombatBlind;
    } else {
        int32_t stance = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
        switch (stance) {
        case 0:
        case 3:
            controller = (aAI_Controller*)aAI_Coordinator_CreateControllerCombatMelee_00440160(self);
            aAI_Coordinator_AddController_007BC040(self, controller, kTypeCombatMelee);
            params = CreateCommand_0046D670(kCommandParams);
            AITaskParams_t_SetSubjectId_00427AB0(params, enemyId);
            AITaskParams_t_SetReversePath_004275E0(params, stance == 0);
            AITaskParams_t_SetAreaId_00427BA0(params, 3);
            enemy.controllerType = kTypeCombatMelee;
            break;
        case 1:
        case 2:
            controller = (aAI_Controller*)aAI_Coordinator_CreateControllerCombatCover_004401C0(self);
            aAI_Coordinator_AddController_007BC040(self, controller, kTypeCombatCover);
            params = CreateCommand_0046D670(kCommandParams);
            AITaskParams_t_SetSubjectId_00427AB0(params, enemyId);
            AITaskParams_t_SetAreaId_00427BA0(params, 3);
            enemy.controllerType = kTypeCombatCover;
            break;
        }
    }

    // Any other stance would crash here, in the original too.
    SetInstructions(controller, params, self);
    enemy.controller = controller;
    enemy.state = 0;
    enemy.seen = 1;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    enemy.leaveTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(4);
    enemy.leaveTimerSet = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Answers an enemy at a position: sends members there when the guarded area is large, otherwise
// has them stop and face it. Both are recorded as type 0xA.
// @fn 0x004542C0 void(ecx,s0:b,s1,s2,s3)
extern "C" void cAI_CoordinateGuard_StartGotoOrStop_004542C0(cAI_CoordinateGuard* self, uint8_t enemyIndex, void* node,
                                                             const float* position, int32_t useHighLimit)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    enemy.position[0] = position[0];
    enemy.position[1] = position[1];
    enemy.position[2] = position[2];
    enemy.position[3] = position[3];

    aAI_Controller* controller;
    int32_t leaveSeconds;
    if (self->isLargeRadius) {
        cAI_ControllerGoto* gotoController = aAI_Coordinator_CreateControllerGoto_00440100(self);
        controller = gotoController;
        aAI_Coordinator_AddController_007BC040(self, controller, kTypeRun);

        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        Vec4 groundPoint = {position[0], position[1], position[2], position[3]};
        DropPointToGround_0049D170(&groundPoint);
        AITaskParams_t_SetNode_004272B0(params, node);
        AITaskParams_t_SetPosition_00427460(params, &groundPoint);
        AITaskParams_t_SetMoveSpeedKind_00427720(params, 1);
        AITaskParams_t_SetRadius_00427DB0(params, 0.4f);
        SetInstructions(controller, params, self);

        aAI_Controller_SetAlertOnAdd_0043B510(controller, 1);
        aAI_Controller_SetReactionType_0043B520(controller, 0);
        gotoController->goDirectly = 0;
        if (useHighLimit) {
            controller->unk4CC = 1;
            controller->useHighLimit = useHighLimit;
        }
        leaveSeconds = 120;
    } else {
        controller = aAI_Coordinator_CreateControllerStop_00440220(self);
        aAI_Coordinator_AddController_007BC040(self, controller, kTypeStop);

        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        AITaskParams_t_SetStopMode_0045D8D2(params, 3);
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)enemy.position);
        SetInstructions(controller, params, self);
        leaveSeconds = 5;
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    enemy.leaveTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(leaveSeconds);
    enemy.leaveTimerSet = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);

    enemy.controller = controller;
    enemy.controllerType = kTypeRun;
    enemy.state = 4;
    enemy.seen = 1;
}

// Whether the member's controller deals with one of the enemies. The first time it starts the
// enemy's leave timer: 4 to 6 seconds, or 10 to 14 when it is being intercepted.
// @fn 0x007C2DD0 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateGuard_CanLeaveEnemy_007C2DD0(cAI_CoordinateGuard* self, uint8_t slot)
{
    if (self->numEnemies == 0) {
        return 0;
    }
    aAI_Controller* controller = aAI_Coordinator_GetSlotController_0043FEB0(self, slot);
    if (!controller) {
        return 0;
    }

    for (uint8_t i = 0; i < self->numEnemies; i++) {
        cAI_GuardEnemy_t& enemy = Enemy(self, i);
        if (enemy.controller != controller) {
            continue;
        }
        if (enemy.leaveTimerSet == 0) {
            cGEN_Timer_t timer;
            cGEN_Timer_t_Ctor_00569A90(&timer);
            uint32_t minMs = 4000;
            uint32_t maxMs = 6000;
            if (enemy.intercept) {
                minMs = 10000;
                maxMs = 14000;
            }
            uint32_t delayMs = (uint32_t)Random_00401000() % (maxMs - minMs) + minMs;
            enemy.leaveTimer = (int32_t)((uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delayMs);
            enemy.leaveTimerSet = 1;
            cGEN_Timer_t_Dtor_00569B60(&timer);
        }
        return 1;
    }
    return 0;
}

// Whether a member sees or hears one of the enemies, or sees one its leader knows by sight. Such
// an enemy becomes visible to the member.
// @fn 0x00454660 eax(ecx,s0:b)
extern "C" int32_t cAI_CoordinateGuard_IsMemberAwareOfEnemy_00454660(cAI_CoordinateGuard* self, uint8_t slot)
{
    if (self->numEnemies == 0) {
        return 0;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (!entity) {
        return 0;
    }

    for (uint8_t i = 0; i < self->numEnemies; i++) {
        int32_t enemyId = Enemy(self, i).entityId;
        if (AIEntity_t_IsEnemyVisible_00421F30(entity, enemyId)) {
            return 1;
        }
        int32_t hearingLevel = AIEntity_t_GetHearingLevel_00420CF0(entity);
        if (hearingLevel != kLevelNone && hearingLevel >= 2) {
            AIEntity_t_SetEnemyVisible_0043E000(entity, enemyId, 1);
            return 1;
        }

        AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
            g_AiLeaderMemoryManager_006E6D80, LeaderId(self), enemyId, &g_AiContactInfo_006E4AFC);
        if (!info) {
            continue;
        }
        int32_t knownSightLevel = info->sightLevel;
        AIContactInfo_t_ClearValid_00427130(info);
        DeleteAIContactInfo_004AF830(info);
        if (knownSightLevel != kLevelNone && AIEntity_t_GetSightLevel_00420CD0(entity, enemyId) != kLevelNone) {
            AIEntity_t_SetEnemyVisible_0043E000(entity, enemyId, 1);
            return 1;
        }
    }
    return 0;
}

// Whether the guard should take notice of an enemy. Always without anyone to protect, when a member
// is aware of an enemy the leader has seen, or when it was neither seen nor heard; otherwise the
// enemy must be near or clearly noticed, and some member needs a free line to its position.
// isSeen, isHeard, isNear and isCertain are worked out by AddNewEnemy (00458110) from what the
// leader knows.
// @fn 0x00454800 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAI_CoordinateGuard_IsPositionSeenByMembers_00454800(cAI_CoordinateGuard* self, int32_t enemyId,
                                                                        int32_t isSeen, int32_t isHeard, int32_t isNear,
                                                                        int32_t isCertain, const Vec4* position)
{
    if (self->protectedEntityId == 0) {
        return 1;
    }
    if (isSeen) {
        if (cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(self, enemyId)) {
            return 1;
        }
    } else if (!isHeard) {
        return 1;
    }
    if (!isNear && !isCertain) {
        return 0;
    }

    Vec4 target = *position;
    target.y = (float)((double)target.y + 0.7f);

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        numSeen++;
        AIEntity_t* entity = g_AiEntities_006E5B74[id];
        if (!entity) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(g_AiPeds_006E5A70[entity->id]);
        if (!memberPosition) {
            continue;
        }
        Vec4 eye = *memberPosition;
        eye.y = (float)((double)eye.y + 1.0);
        if (!IsLineBlocked_00416420(&target, &eye, false)) {
            return 1;
        }
    }
    return 0;
}

// Has a member that walks to its target call out, and makes the weapon sound that goes with it.
// Only for peds whose perception flag 0x40 is set.
// @fn 0x007C30BC void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_SayEnemyComms_007C30BC(cAI_CoordinateGuard* self, uint8_t slot)
{
    int32_t id = self->ids[slot];
    if (id == 0) {
        return;
    }
    if (aAI_Coordinator_GetSlotValue04_0043FE60(self, slot) != kTypeWalk) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[id];
    if (!ped || (AT(uint8_t, ped->perception, 0) & 0x40) == 0) {
        return;
    }
    CAutoPed* target = ped->target;
    if (!target) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    if (!entity) {
        return;
    }

    int32_t phrase = (uint32_t)Random_00401000() % 3 != 0 ? 0x36 : 0x17;
    int32_t animPurpose = AIEntity_t_IsHoldingGun_00420570(entity) ? kAnimNone : 0x17;
    aAI_Controller_Speak_007B91B0(self, id, animPurpose, phrase);

    int32_t targetId = CEntity_GetAiIdentifier_00411442(target);
    if (targetId != 0) {
        cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, 0xC, ped, targetId);
    }
}

// Has a member call out once what it is about to do.
// @fn 0x007C3260 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_AnnounceEngagement_007C3260(cAI_CoordinateGuard* self, uint8_t slot)
{
    int32_t id = self->ids[slot];
    if (id == 0 || cAI_CoordinateGuard_GetMemberAnnounced_00453B70(self, slot)) {
        return;
    }
    cAI_CoordinateGuard_SetMemberAnnounced_00453B50(self, slot, 1);
    switch (aAI_Coordinator_GetSlotValue04_0043FE60(self, slot)) {
    case kTypeWalk:
        aAI_Controller_Speak_007B91B0(self, id, kAnimNone, 0xD);
        break;
    case kTypeRun:
        aAI_Controller_Speak_007B91B0(self, id, kAnimNone, 0xE);
        break;
    case kTypeStop:
        aAI_Controller_Speak_007B91B0(self, id, kAnimNone, 0xF);
        break;
    }
}

// Takes over the post, the radii, where to face and whom to protect, deletes the instructions and
// creates the guard controller.
// @fn 0x00454BA0 void(ecx,s0,s1)
extern "C" void cAI_CoordinateGuard_SetInstructions_00454BA0(cAI_CoordinateGuard* self, AITaskParams_t* params,
                                                             aAI_Objective* objective)
{
    self->objective = objective;
    self->guardNode = AITaskParams_t_GetNode_00427330(params);
    self->radius = AITaskParams_t_GetRadius_00427E50(params);
    self->guardPosition = self->guardNode;
    const Vec4* facePosition = AITaskParams_t_GetPosition_00427510(params);
    if (facePosition) {
        self->facePosition[0] = facePosition->x;
        self->facePosition[1] = facePosition->y;
        self->facePosition[2] = facePosition->z;
        self->facePosition[3] = facePosition->w;
        self->hasFacePosition = 1;
    }

    // The duration holds the engage radius here.
    float engageRadius = (float)AITaskParams_t_GetDuration_00427D30(params);
    if (self->radius > engageRadius) {
        engageRadius = (float)((double)engageRadius + 1.0);
    } else if (engageRadius == 0.0f) {
        engageRadius = 0.2f;
    }
    self->engageRadiusSq = (float)((double)engageRadius * engageRadius);
    float outerRadius = (float)((double)engageRadius + 1.0);
    self->outerRadiusSq = (float)((double)outerRadius * outerRadius);
    self->edgeRadius = engageRadius;
    if (engageRadius > 2.0f) {
        self->edgeRadius = (float)((double)engageRadius - 1.0);
    }
    self->isLargeRadius = self->edgeRadius > 3.5f;

    self->value304 = AITaskParams_t_GetReversePath_00427690(params);
    self->protectedEntityId = AITaskParams_t_GetSubjectId_00427B20(params);
    self->alertLevel = AITaskParams_t_GetContactLevel_00427A00(params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
    cAI_CoordinateGuard_CreateGuardController_00454930(self);
}

// Works out anew which members are engaged: those that see an enemy within the engage radius.
// While there is such an enemy, the other members give a warning.
// @fn 0x00454FB0 void(ecx)
extern "C" void cAI_CoordinateGuard_EngageIntruders_00454FB0(cAI_CoordinateGuard* self)
{
    if (self->numEnemies == 0 || cAI_CoordinateGuard_IsAlertTimerRunning_007C2A90(self)) {
        return;
    }

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots && numSeen != self->count; slot++) {
        if (self->ids[slot] != 0) {
            numSeen++;
            cAI_CoordinateGuard_SetMemberEngaged_00425020(self, slot, 0);
        }
    }

    bool isIntruderNear = false;
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        int32_t enemyId = Enemy(self, i).entityId;
        AIEntity_t* enemyEntity = g_AiEntities_006E5B74[enemyId];
        if (!enemyEntity) {
            continue;
        }
        const Vec4* enemyPosition = PedPosition(g_AiPeds_006E5A70[enemyEntity->id]);
        if (!enemyPosition) {
            continue;
        }
        float distanceSq = DistanceSquared(self->guardPosition, enemyPosition);
        if (self->engageRadiusSq < distanceSq) {
            continue;
        }

        isIntruderNear = true;
        numSeen = 0;
        for (uint8_t slot = 0; slot < kNumSlots && numSeen != self->count; slot++) {
            int32_t id = self->ids[slot];
            if (id == 0) {
                continue;
            }
            numSeen++;
            if (cAI_CoordinateGuard_GetMemberEngaged_00453980(self, slot)) {
                continue;
            }
            AIEntity_t* member = g_AiEntities_006E5B74[id];
            if (!member) {
                continue;
            }
            int32_t sightLevel = AIEntity_t_GetSightLevel_00420CD0(member, enemyId);
            if (sightLevel != kLevelNone && sightLevel >= 1) {
                cAI_CoordinateGuard_SetMemberEngaged_00425020(self, slot, 1);
            }
        }
    }
    if (!isIntruderNear) {
        return;
    }

    numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots && numSeen != self->count; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        numSeen++;
        if (!cAI_CoordinateGuard_GetMemberEngaged_00453980(self, slot)) {
            cAI_CoordinateGuard_SayGuardWarning_007C3000(self, slot);
        }
    }
}

// Drops the enemies that were not seen in this update, with their controllers, and closes the gaps
// in the array.
// @fn 0x004551F0 void(ecx)
extern "C" void cAI_CoordinateGuard_RemoveUnseenEnemies_004551F0(cAI_CoordinateGuard* self)
{
    uint8_t numKept = 0;
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        cAI_GuardEnemy_t& enemy = Enemy(self, i);
        if (enemy.seen) {
            if (i != numKept) {
                cAI_GuardEnemy_t_Assign_00453C70(&Enemy(self, numKept), &enemy);
            }
            numKept++;
            continue;
        }
        cAI_CoordinateGuard_ForgetEnemyForMembers_0041EB10(self, enemy.entityId);
        aAI_Controller* controller = (aAI_Controller*)enemy.controller;
        if (controller) {
            aAI_Coordinator_ReleaseSlotsOfController_00440070(self, controller);
            aAI_Coordinator_DeleteController_00440620(self, controller);
        }
    }
    for (uint8_t i = numKept; i < self->numEnemies; i++) {
        cAI_CoordinateGuard_ResetEnemy_00453B90(self, i);
    }
    self->numEnemies = numKept;
}

// Whether a member can be given an enemy as far as speech and awareness go. Breaks off its
// warning when that has run its time.
static bool IsMemberReady(cAI_CoordinateGuard* self, uint8_t slot)
{
    if (cAI_CoordinateGuard_HasMemberSpeechTimer_00453A20(self, slot)) {
        if (!cAI_CoordinateGuard_CheckMemberSpeechTimer_007C2810(self, slot)) {
            return false;
        }
        cAI_CoordinateGuard_StopMemberSpeech_00454B70(self, slot);
    }
    return cAI_CoordinateGuard_IsMemberAwareOfEnemy_00454660(self, slot) != 0;
}

// Finds a member to send against an enemy: one without a controller, or one standing guard, which
// is taken off its post. Returns its slot, 16 if there is none.
// @fn 0x004552D0 al(ecx)
extern "C" uint8_t cAI_CoordinateGuard_FindFreeMember_004552D0(cAI_CoordinateGuard* self)
{
    if (self->count == 0) {
        return kNumSlots;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots && numSeen != self->count; slot++) {
        int32_t id = self->ids[slot];
        if (id == 0) {
            continue;
        }
        numSeen++;
        if (!IsMemberReady(self, slot)) {
            continue;
        }
        if (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotFree) {
            return slot;
        }
        if (aAI_Coordinator_GetSlotValue04_0043FE60(self, slot) == kTypeStand) {
            aAI_Controller_RemoveEntity_0043D2D0(aAI_Coordinator_GetSlotController_0043FEB0(self, slot), id);
            CallThis<void>(VFUNC(self, 0x10), self, slot);  // OnEntityRemoved
            return slot;
        }
    }
    return kNumSlots;
}

// Counts the members that FindFreeMember could pick.
// @fn 0x007C3390 al(ecx)
extern "C" uint8_t cAI_CoordinateGuard_CountFreeMembers_007C3390(cAI_CoordinateGuard* self)
{
    if (self->count == 0) {
        return 0;
    }
    uint8_t numFree = 0;
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots && numSeen != self->count; slot++) {
        if (self->ids[slot] == 0) {
            continue;
        }
        numSeen++;
        if (IsMemberReady(self, slot) && (aAI_Coordinator_GetSlotState_0043FE30(self, slot) == kSlotFree ||
                                          aAI_Coordinator_GetSlotValue04_0043FE60(self, slot) == kTypeStand)) {
            numFree++;
        }
    }
    return numFree;
}
