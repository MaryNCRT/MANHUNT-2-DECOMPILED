// Pack coordinators, continued: cAI_CoordinateGuard (what the members can see of an enemy, and the
// controllers sent after it), cAI_CoordinateIdle (idle controllers for one member) and
// cAI_CoordinateInvestigate (the place being investigated).
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_Awareness_t.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cGEN_Timer_t.h"

// A member's request for help, kept by cAI_Manager_t.
struct AIHelpRequest {
    int32_t ownerId;
    int32_t type;
    int32_t state;
    void* node;
    Vec4 position;
    int32_t active;
    int32_t helperId;
    int32_t unk_28;
    int32_t candidateId;
    float candidateDistSq;
    uint32_t candidateFrame;
};
MH2_SIZE(AIHelpRequest, 0x38);

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint8_t g_AiManager_006E5F78[];

int32_t Random_00401000();
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);

int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
void ColLine_t_Set_00414D40(ColLine_t* self, const Vec4* start, const Vec4* end);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
int32_t CollisionLineTest_0044EE70(ColLine_t* line, uint32_t mask, ColResult_t* result, float* distance, word_t a4);
void DropPointToGround_0049D170(Vec4* point);

int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
int32_t GraphConnection_t_GetCost_004152F0(GraphConnection_t* self);
void* Graph_FindNearestVisibleNode_00417740(const void* target, void* start, float maxDistanceSq);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// Positive durations are seconds; -1 to -6 are presets below two seconds.
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t duration);

AITaskParams_t* CreateCommand_0046D670(int32_t type);
void DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void* AITaskParams_t_PopAction_0043765C(AITaskParams_t* self);
void AITaskParams_t_PushAction_00422913(AITaskParams_t* self, void* action);
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode);
void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id);
void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId);

void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(void* self, int32_t leaderId, int32_t enemyId,
                                                                 AIContactInfo_t* info);
AIHelpRequest* cAI_Manager_t_GetRequestByOwner_00463B30(void* self, int32_t ownerId, uint8_t start,
                                                        uint8_t* foundIndex);

int32_t AIEntity_t_IsHoldingWeapon_004204F0(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingWeaponKind32_007AD840(AIEntity_t* self);
int32_t AIEntity_t_IsHoldingGun_00420570(AIEntity_t* self);
uint32_t IsWithinThreeFrames_00401A2C(void* self);
int32_t AIEntity_t_HasPerceptionFlag200_00420650(AIEntity_t* self);
const Vec4* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
AITaskParams_t* AIEntity_t_GetIdleParams_00420F20(AIEntity_t* self);
AITaskParams_t* AIEntity_t_CreateIdleRoutineCommand_00420F00(AIEntity_t* self);
AITaskParams_t* AIEntity_t_CreateLongWaitCommand_00420F40(AIEntity_t* self);

uint8_t aAI_EntityIDArray_GetCount_00440F50(aAI_EntityIDArray* self);
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus);
void aAI_Controller_SetAlertOnAdd_0043B510(aAI_Controller* self, word_t alert);
void aAI_Controller_SetReactionType_0043B520(aAI_Controller* self, int32_t reactionType);
void aAI_Controller_Speak_007B91B0(void* self, int32_t speakerId, int32_t animPurpose, int32_t phrase);
void cAI_ControllerGoto_SetArriveFacing_00446E70(aAI_Controller* self, const Vec4* facing);
void cAI_ControllerGoto_SetAvoidEnemies_00446E60(aAI_Controller* self, uint32_t avoid);

int32_t aAI_Coordinator_GetSubpackValue20_0041BE56(aAI_Coordinator* self);
void aAI_Coordinator_AddController_007BC040(aAI_Coordinator* self, aAI_Controller* controller, int32_t type);
aAI_Controller* aAI_Coordinator_CreateControllerIdle_004400D0(aAI_Coordinator* self);
cAI_ControllerGoto* aAI_Coordinator_CreateControllerGoto_00440100(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerCombatCover_004401C0(aAI_Coordinator* self);
aAI_Controller* aAI_Coordinator_CreateControllerStop_00440220(aAI_Coordinator* self);
void aAI_Coordinator_SetSlotState_0043FE10(aAI_Coordinator* self, uint8_t slot, int32_t state);
void aAI_Coordinator_SetSlotValue04_0043FE40(aAI_Coordinator* self, uint8_t slot, int32_t value);
void aAI_Coordinator_SetSlotController_0043FE70(aAI_Coordinator* self, uint8_t slot, aAI_Controller* controller);

void cAI_CoordinateGuard_SetMemberSpeechTimer_004539A0(cAI_CoordinateGuard* self, uint8_t slot, int32_t time);
void cAI_CoordinateGuard_SetMemberFaceSpeechTimer_00453A40(cAI_CoordinateGuard* self, uint8_t slot, int32_t time);
int32_t cAI_CoordinateGuard_GetMemberFaceSpeechTimer_00453A60(cAI_CoordinateGuard* self, uint8_t slot);
uint8_t cAI_CoordinateGuard_UpdateEnemyTimers_007C2B50(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_GetMemberCountRange_007C2A10(cAI_CoordinateGuard* self, uint8_t* minOut, uint8_t* maxOut);
uint8_t cAI_CoordinateGuard_CountFreeMembers_007C3390(cAI_CoordinateGuard* self);
uint8_t cAI_CoordinateGuard_FindEnemyWithMemberCount_00453DD0(cAI_CoordinateGuard* self, uint8_t numMembers);
uint8_t cAI_CoordinateGuard_FindFreeMember_004552D0(cAI_CoordinateGuard* self);
void cAI_CoordinateGuard_AnnounceEngagement_007C3260(cAI_CoordinateGuard* self, uint8_t slot);
int32_t cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(cAI_CoordinateGuard* self, int32_t enemyId);
void cAI_CoordinateGuard_ResetEnemyController_00454530(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void cAI_CoordinateGuard_StartApproach_00456840(cAI_CoordinateGuard* self, uint8_t enemyIndex);
void* cAI_CoordinateGuard_FindGuardEdgePoint_00456310(cAI_CoordinateGuard* self, const Vec4* point, Vec4* out);
void* cAI_CoordinateGuard_GetGuardEdgePoint_00455640(cAI_CoordinateGuard* self, const Vec4* position, void* node,
                                                     Vec4* out);

int32_t cAI_CoordinateIdle_GetSlotFlag_004585A0(cAI_CoordinateIdle* self, uint8_t slot);
void cAI_CoordinateIdle_SetSlotFlag_00458580(cAI_CoordinateIdle* self, uint8_t slot, int32_t flag);
void cAI_CoordinateIdle_StopEventIdle_004588E0(cAI_CoordinateIdle* self, uint8_t slot);

int32_t cAI_CoordinateInvestigate_IsTargetPositionDark_004597E0(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_RemoveRunController_007C3FD0(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_RemoveWalkController_007C3F20(cAI_CoordinateInvestigate* self);
void cAI_CoordinateInvestigate_StartRun_007C4880(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness,
                                                 int32_t startTimer);
void cAI_CoordinateInvestigate_StartWalk_0044F380(cAI_CoordinateInvestigate* self, cAI_Awareness_t* awareness);
}
// @abi 0x00401000 eax()
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0057DE70 al(s0,s1,s2)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414D40 void(ecx,s0,s1)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004D5BC0 eax(ecx,s0,s1)
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
// @abi 0x0044EE70 eax(ecx,s0,s1,s2,s3)
// @abi 0x0049D170 void(s0)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x004152F0 eax(ecx)
// @abi 0x00417740 eax(s0,s1,s2)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B60 void(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B70 eax(s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x007AAFF0 void(s0)
// @abi 0x00428850 void(ecx)
// @abi 0x0043765C eax(ecx)
// @abi 0x00422913 void(ecx,s0)
// @abi 0x004272B0 void(ecx,s0)
// @abi 0x00427460 void(ecx,s0)
// @abi 0x00427720 void(ecx,s0)
// @abi 0x00427DB0 void(ecx,s0)
// @abi 0x0045D8D2 void(ecx,s0)
// @abi 0x00427AB0 void(ecx,s0)
// @abi 0x00427BA0 void(ecx,s0:b)
// @abi 0x00427130 void(ecx)
// @abi 0x004AF830 void(s0)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x00463B30 eax(ecx,s0,s1:b,s2)
// @abi 0x004204F0 eax(ecx)
// @abi 0x007AD840 eax(ecx)
// @abi 0x00420570 eax(ecx)
// @abi 0x00401A2C eax(ecx)
// @abi 0x00420650 eax(ecx)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x00420F20 eax(ecx)
// @abi 0x00420F00 eax(ecx)
// @abi 0x00420F40 eax(ecx)
// @abi 0x00440F50 al(ecx)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x0043C690 void(ecx,s0,s1)
// @abi 0x0043B510 void(ecx,s0)
// @abi 0x0043B520 void(ecx,s0)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x00446E70 void(ecx,s0)
// @abi 0x00446E60 void(ecx,s0)
// @abi 0x0041BE56 eax(ecx)
// @abi 0x007BC040 void(ecx,s0,s1)
// @abi 0x004400D0 eax(ecx)
// @abi 0x00440100 eax(ecx)
// @abi 0x004401C0 eax(ecx)
// @abi 0x00440220 eax(ecx)
// @abi 0x0043FE10 void(ecx,s0:b,s1)
// @abi 0x0043FE40 void(ecx,s0:b,s1)
// @abi 0x0043FE70 void(ecx,s0:b,s1)
// @abi 0x004539A0 void(ecx,s0:b,s1)
// @abi 0x00453A40 void(ecx,s0:b,s1)
// @abi 0x00453A60 eax(ecx,s0:b)
// @abi 0x007C2B50 al(ecx)
// @abi 0x007C2A10 void(ecx,s0,s1)
// @abi 0x007C3390 al(ecx)
// @abi 0x00453DD0 al(ecx,s0:b)
// @abi 0x004552D0 al(ecx)
// @abi 0x007C3260 void(ecx,s0:b)
// @abi 0x007C2F50 eax(ecx,s0)
// @abi 0x00454530 void(ecx,s0:b)
// @abi 0x00456840 void(ecx,s0:b)
// @abi 0x00456310 eax(ecx,s0,s1)
// @abi 0x00455640 eax(ecx,s0,s1,s2)
// @abi 0x004585A0 eax(ecx,s0:b)
// @abi 0x00458580 void(ecx,s0:b,s1)
// @abi 0x004588E0 void(ecx,s0:b)
// @abi 0x004597E0 eax(ecx)
// @abi 0x007C3FD0 void(ecx)
// @abi 0x007C3F20 void(ecx)
// @abi 0x007C4880 void(ecx,s0,s1)
// @abi 0x0044F380 void(ecx,s0)

namespace {

const uint8_t kNumSlots = 16;
const float kNoHitDistance = 3.4028234663852886e+38f;
const uint32_t kLineTestMask = 0x210;
const double kEyeHeight = 1.75;
const int32_t kCommandParams = 0x15;
const uint8_t kConnectionFlagMask = 0x15;  // (?) flag 1 is open, 4 and 10 are blocked

// Controller kinds, kept beside the controller in the coordinator's list
enum {
    kControllerIdle = 0,
    kControllerEventIdle = 1,
    kControllerCombatCover = 5,
    kControllerCombatResponse = 7,  // only as a guard enemy's controllerType
    kControllerGoto = 9,
    kControllerGotoRun = 10,
    kControllerStop = 11,
};

// cAI_GuardEnemy_t::state
enum { kEnemyCombat = 1, kEnemyApproach = 2, kEnemyGotoPoint = 3 };

// cAI_CoordinateInvestigate::state
enum { kInvestigateRun = 1, kInvestigateWalk = 2 };

cAI_GuardEnemy_t& Enemy(cAI_CoordinateGuard* self, uint8_t index)
{
    return ((cAI_GuardEnemy_t*)self->enemies)[index];
}

Vec4* EnemyPosition(cAI_GuardEnemy_t& enemy)
{
    return (Vec4*)enemy.position;
}

// Where the entity's ped stands; null when it has no ped.
const Vec4* PedPosition(const AIEntity_t* entity)
{
    const CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    return ped ? &AT(const Vec4, *(uint8_t**)ped->clump, 0x70) : nullptr;
}

Vec4 RaisedBy(const Vec4* position, double height)
{
    Vec4 raised = *position;
    raised.y = (float)(raised.y + height);
    return raised;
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

}  // namespace

// ---- cAI_CoordinateGuard ----

// Picks how near the members let the enemy come: a random distance that is larger the further
// the enemy is from the nearest member. Stored squared.
// @fn 0x00455440 void(ecx,s0:b,s1)
extern "C" void cAI_CoordinateGuard_RandomiseEnemyDistance_00455440(cAI_CoordinateGuard* self, uint8_t enemyIndex,
                                                                    const Vec4* enemyPosition)
{
    if (enemyIndex >= self->numEnemies || !enemyPosition) {
        return;
    }
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    enemy.stopDistanceSq = 1.0f;

    float nearestSq = 900.0f;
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
        const AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(member);
        if (!memberPosition) {
            continue;
        }
        float distanceSq = Vec3DistanceSquared_00415C60(enemyPosition, memberPosition);
        if (nearestSq > distanceSq) {
            nearestSq = distanceSq;
        }
    }

    float distance = 1.0f;
    float step = 0.0f;
    if (nearestSq > 576.0f) {
        distance = 4.4f;
        step = 0.45f;
    } else if (nearestSq > 144.0f) {
        distance = 2.9f;
        step = 0.4f;
    } else if (nearestSq > 36.0f) {
        distance = 1.6f;
        step = 0.3f;
    }
    for (int numSteps = Random_00401000() & 3; numSteps > 0; numSteps--) {
        distance = (float)((double)distance + step);
    }
    enemy.stopDistanceSq = (float)((double)distance * distance);
}

// Whether a member within 40 units has a clear line to the enemy, eye to eye. With onlyIfArmed
// the enemy counts only while it holds a weapon.
// @fn 0x00455840 eax(ecx,s0,s1)
extern "C" int32_t cAI_CoordinateGuard_CanAnyMemberSeeEnemy_00455840(cAI_CoordinateGuard* self, int32_t enemyId,
                                                                     int32_t onlyIfArmed)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return 0;
    }
    if (onlyIfArmed && !AIEntity_t_IsHoldingWeapon_004204F0(enemy)) {
        return 0;
    }
    const Vec4* enemyPosition = PedPosition(enemy);
    Vec4 enemyEye = RaisedBy(enemyPosition, kEyeHeight);

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        const AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(member);
        Vec4 memberEye = RaisedBy(memberPosition, kEyeHeight);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, enemyPosition, memberPosition);
        if (Vec3_LengthSquared_0060DA30(&offset) > 1600.0f) {
            continue;
        }
        if (!IsLineBlocked_00416420(&enemyEye, &memberEye, false)) {
            return 1;
        }
    }
    return 0;
}

// The same for members holding a weapon of kind 32, within 80 units.
// @fn 0x004559B0 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateGuard_HasLineOfSightToEnemy_004559B0(cAI_CoordinateGuard* self, int32_t enemyId)
{
    const AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return 0;
    }
    const Vec4* enemyPosition = PedPosition(enemy);
    Vec4 enemyEye = RaisedBy(enemyPosition, kEyeHeight);

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member || !AIEntity_t_IsHoldingWeaponKind32_007AD840(member)) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(member);
        Vec4 memberEye = RaisedBy(memberPosition, kEyeHeight);
        if (Vec3DistanceSquared_00415C60(enemyPosition, memberPosition) > 6400.0f) {
            continue;
        }
        if (!IsLineBlocked_00416420(&enemyEye, &memberEye, false)) {
            return 1;
        }
    }
    return 0;
}

// Whether a member holding a gun is within 20 units of the enemy.
// @fn 0x00455B00 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateGuard_IsArmedMemberNear_00455B00(cAI_CoordinateGuard* self, int32_t enemyId)
{
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy || !IsWithinThreeFrames_00401A2C(enemy)) {
        return 0;
    }
    const Vec4* enemyPosition = PedPosition(enemy);
    if (!enemyPosition) {
        return 0;
    }

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member || !AIEntity_t_IsHoldingGun_00420570(member)) {
            continue;
        }
        const Vec4* memberPosition = AIEntity_t_GetPosition_0041D3F0(member);
        if (!(Vec3DistanceSquared_00415C60(enemyPosition, memberPosition) > 400.0f)) {
            return 1;
        }
    }
    return 0;
}

// Whether a member stands within half a unit of the guarded position (which is one unit up).
// @fn 0x00455BC0 eax(ecx)
extern "C" int32_t cAI_CoordinateGuard_IsAnyMemberAtGuardPoint_00455BC0(cAI_CoordinateGuard* self)
{
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        const AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(member);
        if (!memberPosition) {
            continue;
        }
        Vec4 raised = RaisedBy(memberPosition, 1.0);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, self->guardPosition, &raised);
        if (Vec3_LengthSquared_0060DA30(&offset) <= 0.25f) {
            return 1;
        }
    }
    return 0;
}

// False when some member has a clear line to the point, past both the world and entities.
// @fn 0x00455CB0 eax(ecx,s0)
extern "C" int32_t cAI_CoordinateGuard_IsPointFreeOfMembers_00455CB0(cAI_CoordinateGuard* self, const Vec4* point)
{
    if (self->count == 0) {
        return 1;
    }
    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 1;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        const AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        const Vec4* memberPosition = PedPosition(member);
        if (!memberPosition) {
            continue;
        }
        Vec4 from = RaisedBy(memberPosition, 1.0);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &from, point);
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float distance = kNoHitDistance;
        if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
            continue;
        }
        ColLine_t_Set_00414D40(&line, &from, point);
        distance = kNoHitDistance;
        if (!CollisionLineTest_0044EE70(&line, kLineTestMask, &result, &distance, 0)) {
            return 0;
        }
    }
    return 1;
}

// Turns all members to the enemy. Those within 5 units that react to enemies also speak to it,
// if their timer allows; the others make a different call. Does nothing in subpack modes 0 and 3.
// @fn 0x00455E00 void(ecx,s0)
extern "C" void cAI_CoordinateGuard_FaceMembersToEnemy_00455E00(cAI_CoordinateGuard* self, int32_t enemyId)
{
    if (self->count == 0) {
        return;
    }
    int32_t subpackMode = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    if (subpackMode == 0 || subpackMode == 3) {
        return;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[enemyId];
    if (!enemy) {
        return;
    }
    const Vec4* enemyPosition = AIEntity_t_GetPosition_0041D3F0(enemy);
    if (!enemyPosition) {
        return;
    }

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        cAI_CoordinateGuard_SetMemberSpeechTimer_004539A0(self, slot, cGEN_Timer_t_GetTimeFromNow_00569B70(-5));

        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        const Vec4* memberPosition = PedPosition(member);
        Vec4 toEnemy = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toEnemy, enemyPosition, memberPosition);
        AIEntity_t_SetHeading_00422B80(member, &toEnemy, 0);

        if (Vec3_LengthSquared_0060DA30(&toEnemy) < 25.0f && member->reactToEnemies) {
            cGEN_Timer_t speechTimer;
            cGEN_Timer_t_Ctor_00569A90(&speechTimer);
            int32_t speechTime = cAI_CoordinateGuard_GetMemberFaceSpeechTimer_00453A60(self, slot);
            if (speechTime == 0 || cGEN_Timer_t_HasPassed_00569AB0(speechTime)) {
                aAI_Controller_Speak_007B91B0(self, memberId, 4, 0x35);
            }
            cGEN_Timer_t_Dtor_00569B60(&speechTimer);
        } else {
            aAI_Controller_Speak_007B91B0(self, memberId, 0x22, 0x36);
        }

        cAI_CoordinateGuard_SetMemberFaceSpeechTimer_00453A40(self, slot, cGEN_Timer_t_GetTimeFromNow_00569B70(30));
        numSeen++;
        bool isLast = numSeen == self->count;
        cGEN_Timer_t_Dtor_00569B60(&timer);
        if (isLast) {
            return;
        }
    }
}

// Gives every free member to the enemy with the fewest members, then moves members from the enemy
// with the most to the one with the fewest until the two differ by no more than one.
// @fn 0x00456100 void(ecx)
extern "C" void cAI_CoordinateGuard_BalanceMembers_00456100(cAI_CoordinateGuard* self)
{
    if (self->numEnemies == 0 || cAI_CoordinateGuard_UpdateEnemyTimers_007C2B50(self) == 0) {
        return;
    }
    for (uint8_t i = 0; i < self->numEnemies; i++) {
        cAI_GuardEnemy_t& enemy = Enemy(self, i);
        enemy.numMembers = aAI_EntityIDArray_GetCount_00440F50((aAI_EntityIDArray*)enemy.controller);
    }

    uint8_t fewest = 0;
    uint8_t most = 0;
    cAI_CoordinateGuard_GetMemberCountRange_007C2A10(self, &fewest, &most);

    for (uint8_t numFree = cAI_CoordinateGuard_CountFreeMembers_007C3390(self); numFree > 0; numFree--) {
        cAI_GuardEnemy_t& enemy = Enemy(self, cAI_CoordinateGuard_FindEnemyWithMemberCount_00453DD0(self, fewest));
        auto* controller = (aAI_Controller*)enemy.controller;
        uint8_t slot = cAI_CoordinateGuard_FindFreeMember_004552D0(self);
        aAI_Controller_AddEntity_0043C690(controller, self->ids[slot], 1);
        enemy.numMembers++;
        aAI_Coordinator_SetSlotState_0043FE10(self, slot, 0);
        aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
        aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, enemy.controllerType);
        cAI_CoordinateGuard_AnnounceEngagement_007C3260(self, slot);
        cAI_CoordinateGuard_GetMemberCountRange_007C2A10(self, &fewest, &most);
    }

    if (self->numEnemies < 2) {
        return;
    }
    while (fewest + 1 < most) {
        cAI_GuardEnemy_t& from = Enemy(self, cAI_CoordinateGuard_FindEnemyWithMemberCount_00453DD0(self, most));
        auto* fromController = (aAI_Controller*)from.controller;
        cAI_GuardEnemy_t& to = Enemy(self, cAI_CoordinateGuard_FindEnemyWithMemberCount_00453DD0(self, fewest));
        auto* toController = (aAI_Controller*)to.controller;

        // The controller chooses which member it gives up.
        int32_t memberId = CallThis<int32_t>(VFUNC(fromController, 0x34), fromController);
        aAI_Controller_AddEntity_0043C690(toController, memberId, 1);
        from.numMembers--;
        to.numMembers++;
        uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, memberId);
        aAI_Coordinator_SetSlotController_0043FE70(self, slot, toController);
        aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, to.controllerType);
        cAI_CoordinateGuard_GetMemberCountRange_007C2A10(self, &fewest, &most);
    }
}

// Finds the node to use for going to a point: the guard node when the guarded position has a clear
// line to the point, else a visible node near the point, else one at the edge of the guarded area.
// out gets the place to go to, but stays as it is when the point is the guarded position itself or
// a visible node was found.
// @fn 0x00456700 eax(ecx,s0,s1)
extern "C" void* cAI_CoordinateGuard_IsGuardPointValid_00456700(cAI_CoordinateGuard* self, const Vec4* point, Vec4* out)
{
    Vec4 raised = *point;
    DropPointToGround_0049D170(&raised);
    raised.y = (float)(raised.y + 1.0);
    if (Vec4NearlyEqual_0057DE70((const Vec4*)self->guardPosition, &raised, 1e-5f)) {
        return self->guardNode;
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, (const Vec4*)self->guardPosition, &raised);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = kNoHitDistance;
    if (!ColLine_t_FindClosestHit_004D6410(&line, kLineTestMask, &result, &distance)) {
        *out = *point;
        return self->guardNode;
    }

    void* node = Graph_FindNearestVisibleNode_00417740(&raised, self->guardNode, self->engageRadiusSq);
    if (!node) {
        node = cAI_CoordinateGuard_FindGuardEdgePoint_00456310(self, point, out);
    }
    return node;
}

// Sends a controller to the point, or one that stops the members there when the guarded area is
// small. useHighLimit only matters for the first.
// @fn 0x00456AC0 void(ecx,s0:b,s1,s2)
extern "C" void cAI_CoordinateGuard_StartGotoPoint_00456AC0(cAI_CoordinateGuard* self, uint8_t enemyIndex,
                                                            const Vec4* position, int32_t useHighLimit)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    *EnemyPosition(enemy) = *position;

    aAI_Controller* controller;
    int32_t leaveDelay;
    if (self->isLargeRadius) {
        cAI_ControllerGoto* gotoController = aAI_Coordinator_CreateControllerGoto_00440100(self);
        controller = gotoController;
        aAI_Coordinator_AddController_007BC040(self, controller, kControllerGotoRun);
        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
        void* node = cAI_CoordinateGuard_IsGuardPointValid_00456700(self, position, &target);
        DropPointToGround_0049D170(&target);
        AITaskParams_t_SetNode_004272B0(params, node);
        AITaskParams_t_SetPosition_00427460(params, &target);
        AITaskParams_t_SetMoveSpeedKind_00427720(params, 1);
        AITaskParams_t_SetRadius_00427DB0(params, 0.4f);
        SetInstructions(controller, params, self);
        aAI_Controller_SetAlertOnAdd_0043B510(controller, 1);
        aAI_Controller_SetReactionType_0043B520(controller, 0);
        gotoController->goDirectly = 0;
        if (useHighLimit) {
            controller->unk4CC = 1;
            controller->useHighLimit = (uint32_t)useHighLimit;
        }
        leaveDelay = 0x78;
    } else {
        controller = aAI_Coordinator_CreateControllerStop_00440220(self);
        aAI_Coordinator_AddController_007BC040(self, controller, kControllerStop);
        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        AITaskParams_t_SetStopMode_0045D8D2(params, 3);
        AITaskParams_t_SetPosition_00427460(params, EnemyPosition(enemy));
        SetInstructions(controller, params, self);
        leaveDelay = 5;
    }

    enemy.leaveTimer = TimeFromNow(leaveDelay);
    enemy.leaveTimerSet = 0;
    enemy.controller = controller;
    enemy.controllerType = kControllerGotoRun;  // for the stop controller too
    enemy.state = kEnemyGotoPoint;
    enemy.seen = 1;
}

// Sends the enemy's controller after the enemy's latest known position. Starts the approach anew
// when the guarded area is small or the enemy has no node yet.
// @fn 0x00456C80 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_UpdateApproach_00456C80(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    if (!self->isLargeRadius) {
        cAI_CoordinateGuard_ResetEnemyController_00454530(self, enemyIndex);
        cAI_CoordinateGuard_StartApproach_00456840(self, enemyIndex);
        return;
    }
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    void* node = enemy.node;
    if (!node) {
        cAI_CoordinateGuard_ResetEnemyController_00454530(self, enemyIndex);
        cAI_CoordinateGuard_StartApproach_00456840(self, enemyIndex);
        return;
    }

    // The pack's word at 10 is used as the leader's id here.
    AIContactInfo_t* info = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
        g_AiLeaderMemoryManager_006E6D80, self->pack->active, enemy.entityId, &g_AiContactInfo_006E4AFC);
    if (!info) {
        return;
    }
    const Vec4* knownPosition = (const Vec4*)info->position;
    AIContactInfo_t_ClearValid_00427130(info);
    DeleteAIContactInfo_004AF830(info);
    *EnemyPosition(enemy) = *knownPosition;

    auto* controller = (aAI_Controller*)enemy.controller;
    if (!controller) {
        return;
    }
    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
    node = cAI_CoordinateGuard_GetGuardEdgePoint_00455640(self, EnemyPosition(enemy), node, &target);
    enemy.node = node;
    DropPointToGround_0049D170(&target);
    AITaskParams_t_SetNode_004272B0(params, node);
    AITaskParams_t_SetPosition_00427460(params, &target);
    AITaskParams_t_SetMoveSpeedKind_00427720(params, 0);
    SetInstructions(controller, params, self);
    aAI_Controller_SetAlertOnAdd_0043B510(controller, 1);
    cAI_ControllerGoto_SetArriveFacing_00446E70(controller, EnemyPosition(enemy));
    cAI_ControllerGoto_SetAvoidEnemies_00446E60(controller, 1);
    *(Vec4*)enemy.position44 = target;

    enemy.leaveTimer = TimeFromNow(0x78);
    enemy.leaveTimerSet = 0;
    enemy.controller = controller;
    enemy.controllerType = kControllerGoto;
    enemy.state = kEnemyApproach;
    enemy.seen = 1;
}

// Fights the enemy from cover when the members notice it or could shoot it. Otherwise, in subpack
// modes 0 and 3, or with the weapon response off, only approaches it.
// @fn 0x00456FB0 void(ecx,s0:b)
extern "C" void cAI_CoordinateGuard_StartWeaponResponse_00456FB0(cAI_CoordinateGuard* self, uint8_t enemyIndex)
{
    cAI_GuardEnemy_t& enemy = Enemy(self, enemyIndex);
    int32_t subpackMode = aAI_Coordinator_GetSubpackValue20_0041BE56(self);
    if (subpackMode == 0 || subpackMode == 3 || self->value304 == 0) {
        cAI_CoordinateGuard_StartApproach_00456840(self, enemyIndex);
        enemy.intercept = 0;
        return;
    }

    int32_t enemyId = enemy.entityId;
    int32_t isAware = cAI_CoordinateGuard_IsAnyMemberAware_007C2F50(self, enemyId);
    int32_t canSee = cAI_CoordinateGuard_CanAnyMemberSeeEnemy_00455840(self, enemyId, 0);
    int32_t hasLineOfSight = cAI_CoordinateGuard_HasLineOfSightToEnemy_004559B0(self, enemyId);
    int32_t isArmedNear = cAI_CoordinateGuard_IsArmedMemberNear_00455B00(self, enemyId);
    if (!isAware && !canSee && !hasLineOfSight && !isArmedNear) {
        cAI_CoordinateGuard_StartApproach_00456840(self, enemyIndex);
        enemy.intercept = 0;
        return;
    }

    aAI_Controller* controller = aAI_Coordinator_CreateControllerCombatCover_004401C0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, kControllerCombatCover);
    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    AITaskParams_t_SetSubjectId_00427AB0(params, enemyId);
    AITaskParams_t_SetAreaId_00427BA0(params, 3);
    AITaskParams_t_SetNode_004272B0(params, self->guardNode);
    AITaskParams_t_SetRadius_00427DB0(params, self->edgeRadius);
    enemy.controllerType = kControllerCombatResponse;
    SetInstructions(controller, params, self);
    enemy.controller = controller;
    enemy.state = kEnemyCombat;
    enemy.seen = 1;
    enemy.leaveTimer = TimeFromNow(4);
    enemy.leaveTimerSet = 0;
}

// ---- cAI_CoordinateIdle ----

// Gives the member an idle controller with the action of its own idle command, or of its routines
// when it has none or the slot's flag is already set.
// @fn 0x004585B0 void(ecx,s0:b)
extern "C" void cAI_CoordinateIdle_CreateIdleController_004585B0(cAI_CoordinateIdle* self, uint8_t slot)
{
    aAI_Controller* controller = aAI_Coordinator_CreateControllerIdle_004400D0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, kControllerIdle);
    int32_t memberId = self->ids[slot];
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];

    AITaskParams_t* idleParams = nullptr;
    if (!cAI_CoordinateIdle_GetSlotFlag_004585A0(self, slot)) {
        idleParams = AIEntity_t_GetIdleParams_00420F20(member);
        if (idleParams || !member->idleScripted || !member->lookAtActive) {
            cAI_CoordinateIdle_SetSlotFlag_00458580(self, slot, 1);
        }
    }
    if (!idleParams) {
        idleParams = AIEntity_t_CreateIdleRoutineCommand_00420F00(member);
    }
    void* action = AITaskParams_t_PopAction_0043765C(idleParams);
    AITaskParams_t_Destroy_00428850(idleParams);
    DeleteAITaskParams_007AAFF0(idleParams);

    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    AITaskParams_t_PushAction_00422913(params, action);
    SetInstructions(controller, params, self);
    aAI_Controller_AddEntity_0043C690(controller, memberId, 1);
    aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, 0);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kControllerIdle);
}

// Gives the member an idle controller that makes it wait where it is, and marks it as being in an
// event idle. Ends the event idle when there is no such command.
// @fn 0x00458BB0 void(ecx,s0:b)
extern "C" void cAI_CoordinateIdle_StartEventIdle_00458BB0(cAI_CoordinateIdle* self, uint8_t slot)
{
    int32_t memberId = self->ids[slot];
    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    AITaskParams_t* waitParams = AIEntity_t_CreateLongWaitCommand_00420F40(member);
    if (!waitParams) {
        cAI_CoordinateIdle_StopEventIdle_004588E0(self, slot);
        return;
    }
    void* action = AITaskParams_t_PopAction_0043765C(waitParams);
    AITaskParams_t_Destroy_00428850(waitParams);
    DeleteAITaskParams_007AAFF0(waitParams);

    aAI_Controller* controller = aAI_Coordinator_CreateControllerIdle_004400D0(self);
    aAI_Coordinator_AddController_007BC040(self, controller, kControllerEventIdle);
    AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
    AITaskParams_t_PushAction_00422913(params, action);
    SetInstructions(controller, params, self);
    aAI_Controller_AddEntity_0043C690(controller, memberId, 1);
    aAI_Coordinator_SetSlotController_0043FE70(self, slot, controller);
    aAI_Coordinator_SetSlotState_0043FE10(self, slot, 0);
    aAI_Coordinator_SetSlotValue04_0043FE40(self, slot, kControllerEventIdle);
    member->inEventIdle = 1;
}

// ---- cAI_CoordinateInvestigate ----

// Whether the enemy's perception flag 200 has been set for a second. The timer starts over
// whenever the flag is off.
// @fn 0x007C4250 eax(ecx)
extern "C" int32_t cAI_CoordinateInvestigate_CheckTargetSeenTimer_007C4250(cAI_CoordinateInvestigate* self)
{
    if (self->enemyId == 0) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (!enemy) {
        return 0;
    }
    int32_t isOver = 0;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!AIEntity_t_HasPerceptionFlag200_00420650(enemy)) {
        self->seenTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(1);
    } else if (self->seenTimer == 0) {
        self->seenTimer = TimeFromNow(1);
    } else if (cGEN_Timer_t_HasPassed_00569AB0(self->seenTimer)) {
        isOver = 1;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return isOver;
}

// Puts the place being investigated into the help requests of all members that have any.
// @fn 0x00459820 void(ecx)
extern "C" void cAI_CoordinateInvestigate_WriteMemberMemory_00459820(cAI_CoordinateInvestigate* self)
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
        if (AT(uint8_t, g_AiEntities_006E5B74[memberId], 0x22C) == 0) {
            continue;
        }
        uint8_t index = 0;
        AIHelpRequest* request = cAI_Manager_t_GetRequestByOwner_00463B30(g_AiManager_006E5F78, memberId, 0, &index);
        while (request) {
            request->node = self->targetNode;
            request->position = *(const Vec4*)self->targetPosition;
            request->active = 1;
            request = cAI_Manager_t_GetRequestByOwner_00463B30(g_AiManager_006E5F78, memberId, (uint8_t)(index + 1),
                                                               &index);
        }
    }
}

// Takes over the position and, if none is set yet, the node of what was noticed. Notes when the
// position has moved since the first one.
// @fn 0x00459BD0 void(ecx,s0)
extern "C" void cAI_CoordinateInvestigate_UpdateTarget_00459BD0(cAI_CoordinateInvestigate* self,
                                                                cAI_Awareness_t* awareness)
{
    const Vec4* position = (const Vec4*)awareness->position;
    if (position) {
        *(Vec4*)self->targetPosition = *position;
    }
    auto* node = (GraphNode_t*)awareness->node;
    if (!node) {
        return;
    }

    if (!self->hasFirstPosition && position) {
        *(Vec4*)self->firstPosition = *position;
        *(Vec4*)self->trackedPosition = *position;
        self->hasFirstPosition = 1;
    }
    if (self->hasFirstPosition && position) {
        float distanceSq = Vec3DistanceSquared_00415C60(position, self->firstPosition);
        if (distanceSq > 3.0f) {
            *(Vec4*)self->firstPosition = *position;
            self->arrived = 1;
        }
        if (distanceSq > 64.0f) {
            self->sayFoundNothing = 1;
        }
    }

    if (self->targetNode) {
        return;
    }
    if (GraphNode_t_IsDark_0041A3D0(node)) {
        // Rates the neighbours of a dark node: lit ones, near ones and ones with many (lit) ways
        // on are best. The original then ignores the winner and uses the dark node after all.
        GraphNode_t* best = nullptr;
        int32_t bestScore = 0;
        for (uint32_t i = 0; i < node->NumConnections; i++) {
            GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(node, i);
            if ((connection->Flags & kConnectionFlagMask) == 0) {
                continue;
            }
            auto* neighbour = (GraphNode_t*)connection->Node;
            int32_t score = GraphNode_t_IsDark_0041A3D0(neighbour) ? 0 : 10;
            int32_t offCost = GraphConnection_t_GetCost_004152F0(connection) - 2;
            int32_t nearness = 2 - (offCost < 0 ? -offCost : offCost);
            if (nearness > 0) {
                score += nearness * 2;
            }
            for (uint32_t j = 0; j < neighbour->NumConnections; j++) {
                GraphConnection_t* next = GraphNode_t_GetConnection_0041A380(neighbour, j);
                if (next->Flags & kConnectionFlagMask) {
                    score += GraphNode_t_IsDark_0041A3D0((GraphNode_t*)next->Node) ? 1 : 2;
                }
            }
            if (!best || score > bestScore) {
                best = neighbour;
                bestScore = score;
            }
        }
    }
    self->targetNode = node;
}

// Whether a member is within 7 units of the enemy while the enemy's perception flag 200 is set.
// @fn 0x00459FA0 eax(ecx)
extern "C" int32_t cAI_CoordinateInvestigate_IsMemberNearTarget_00459FA0(cAI_CoordinateInvestigate* self)
{
    if (self->count == 0 || self->enemyId == 0) {
        return 0;
    }
    AIEntity_t* enemy = g_AiEntities_006E5B74[self->enemyId];
    if (!enemy || !AIEntity_t_HasPerceptionFlag200_00420650(enemy)) {
        return 0;
    }
    const Vec4* enemyPosition = AIEntity_t_GetPosition_0041D3F0(enemy);
    if (!enemyPosition) {
        return 0;
    }

    uint8_t numSeen = 0;
    for (uint8_t slot = 0; slot < kNumSlots; slot++) {
        if (numSeen == self->count) {
            return 0;
        }
        int32_t memberId = self->ids[slot];
        if (memberId == 0) {
            continue;
        }
        numSeen++;
        AIEntity_t* member = g_AiEntities_006E5B74[memberId];
        if (!member) {
            continue;
        }
        const Vec4* memberPosition = AIEntity_t_GetPosition_0041D3F0(member);
        if (memberPosition && Vec3DistanceSquared_00415C60(memberPosition, enemyPosition) < 49.0f) {
            return 1;
        }
    }
    return 0;
}

// Sends the running (moveSpeedKind 1) or walking controllers to the current target. When the target
// has become dark or lit since it was chosen (searching or not), replaces the controller instead.
// @fn 0x0045A180 void(ecx,s0,s1)
extern "C" void cAI_CoordinateInvestigate_RefreshController_0045A180(cAI_CoordinateInvestigate* self,
                                                                     cAI_Awareness_t* awareness, int32_t moveSpeedKind)
{
    const int32_t controllerType = moveSpeedKind == 1 ? kControllerGotoRun : kControllerGoto;

    bool wasDark = self->isSearching != 0;
    bool isDark = cAI_CoordinateInvestigate_IsTargetPositionDark_004597E0(self) != 0;
    if (wasDark != isDark) {
        if (self->state == kInvestigateRun) {
            cAI_CoordinateInvestigate_RemoveRunController_007C3FD0(self);
            cAI_CoordinateInvestigate_StartRun_007C4880(self, awareness, 0);
            return;
        }
        if (self->state == kInvestigateWalk) {
            cAI_CoordinateInvestigate_RemoveWalkController_007C3F20(self);
            cAI_CoordinateInvestigate_StartWalk_0044F380(self, awareness);
            return;
        }
    }

    for (int i = 0; i < 16; i++) {
        aAI_Controller* controller = self->controllers[i].controller;
        if (!controller || self->controllers[i].type != controllerType) {
            continue;
        }
        AITaskParams_t* params = CreateCommand_0046D670(kCommandParams);
        AITaskParams_t_SetNode_004272B0(params, self->targetNode);
        AITaskParams_t_SetPosition_00427460(params, (const Vec4*)self->targetPosition);
        AITaskParams_t_SetMoveSpeedKind_00427720(params, moveSpeedKind);
        cAI_CoordinateInvestigate_WriteMemberMemory_00459820(self);
        SetInstructions(controller, params, self);
    }
}
