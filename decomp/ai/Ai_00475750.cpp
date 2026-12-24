// Factories of the AI memory module (modAI_Memory). Each allocates one AI object, clears its flags
// and vectors, and runs its reset; the result is null when out of memory. Callers also pass the
// memory module in ecx, which the factories ignore. The original has the constructors inline here.
#include "mh2/types.h"
#include "mh2/classes/AIBlindSlot_t.h"
#include "mh2/classes/AIBoundarySlot_t.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIGotoSlot_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiRoutines_t.h"
#include "mh2/classes/AiSearchSpot_t.h"
#include "mh2/classes/cAI_ActionPerformer_t.h"
#include "mh2/classes/cAI_AnimPlayer_t.h"
#include "mh2/classes/cAI_ControllerBoundary.h"
#include "mh2/classes/cAI_ControllerCamp.h"
#include "mh2/classes/cAI_ControllerCombatBlind.h"
#include "mh2/classes/cAI_ControllerCombatCover.h"
#include "mh2/classes/cAI_ControllerCombatMelee.h"
#include "mh2/classes/cAI_ControllerCoverSeek.h"
#include "mh2/classes/cAI_ControllerFollow.h"
#include "mh2/classes/cAI_ControllerFollowThrough.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cAI_ControllerGotoGunfire.h"
#include "mh2/classes/cAI_ControllerGuard.h"
#include "mh2/classes/cAI_ControllerHide.h"
#include "mh2/classes/cAI_ControllerIdle.h"
#include "mh2/classes/cAI_ControllerOrbit.h"
#include "mh2/classes/cAI_ControllerSearch.h"
#include "mh2/classes/cAI_ControllerStop.h"
#include "mh2/classes/cAI_CoordinateBoundary.h"
#include "mh2/classes/cAI_CoordinateGenericAction.h"
#include "mh2/classes/cAI_CoordinateGenericCombat.h"
#include "mh2/classes/cAI_CoordinateGuard.h"
#include "mh2/classes/cAI_CoordinateIdle.h"
#include "mh2/classes/cAI_CoordinateInvestigate.h"
#include "mh2/classes/cAI_CoordinateKillEnemy.h"
#include "mh2/classes/cAI_CoordinateSearch.h"
#include "mh2/classes/cAI_EntityGame.h"
#include "mh2/classes/cAI_EntityPlayer.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Goal_t.h"
#include "mh2/classes/cAI_GuardEnemy_t.h"
#include "mh2/classes/cAI_GuardMember_t.h"
#include "mh2/classes/cAI_GuardSlot_t.h"
#include "mh2/classes/cAI_GunfireNode_t.h"
#include "mh2/classes/cAI_Pack.h"
#include "mh2/classes/cAI_PerformSequence_t.h"
#include "mh2/classes/cAI_PerformTaskAction.h"
#include "mh2/classes/cAI_PerformTaskAnim.h"
#include "mh2/classes/modAI_Memory.h"

enum { ENTITY_ACTIVE = 1 };

extern "C" {
extern uint8_t vt_cAI_ControllerBoundary_0063D3A4[];
extern uint8_t vt_cAI_ControllerCamp_0063D3E4[];
extern uint8_t vt_cAI_ControllerCombatBlind_0063D444[];
extern uint8_t vt_cAI_ControllerCombatCover_0063D4A4[];
extern uint8_t vt_cAI_ControllerCombatMelee_0063D524[];
extern uint8_t vt_cAI_ControllerCoverSeek_0063D588[];
extern uint8_t vt_cAI_ControllerFollow_0063D5C8[];
extern uint8_t vt_cAI_ControllerFollowThrough_0063D60C[];
extern uint8_t vt_cAI_ControllerGoto_0063D65C[];
extern uint8_t vt_cAI_ControllerGotoGunfire_0063D6A0[];
extern uint8_t vt_cAI_ControllerGuard_0063D6F0[];
extern uint8_t vt_cAI_ControllerHide_0063D740[];
extern uint8_t vt_cAI_ControllerOrbit_0063D7E4[];
extern uint8_t vt_cAI_ControllerSearch_0063D844[];
extern uint8_t vt_cAI_ControllerStop_0063D894[];
extern uint8_t vt_cAI_CoordinateBoundary_0063D8D8[];
extern uint8_t vt_cAI_CoordinateGenericAction_0063D918[];
extern uint8_t vt_cAI_CoordinateGenericCombat_0063D95C[];
extern uint8_t vt_cAI_CoordinateGuard_0063D9E4[];
extern uint8_t vt_cAI_CoordinateIdle_0063DA24[];
extern uint8_t vt_cAI_CoordinateInvestigate_0063DA74[];
extern uint8_t vt_cAI_CoordinateKillEnemy_0063DAC8[];
extern uint8_t vt_cAI_CoordinateSearch_0063DB14[];
extern uint8_t vt_cAI_EntityGame_0063BF2C[];
extern uint8_t vt_cAI_EntityPlayer_0063BFAC[];
extern uint8_t vt_cAI_Pack_0063DCD0[];
extern uint8_t vt_cAI_PerformTaskAction_0063CEF4[];
extern uint8_t vt_cAI_PerformTaskAnim_0063CF20[];

word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// Constructors
// @abi 0x0043DD10 eax(ecx)
aAI_Controller* aAI_Controller_Constructor_0043DD10(aAI_Controller* self);
// @abi 0x0043EA80 eax(ecx)
aAI_ControllerCombat* aAI_ControllerCombat_Constructor_0043EA80(aAI_ControllerCombat* self);
// @abi 0x0044C5C0 eax(ecx)
void* cAI_ControllerIdle_Constructor_0044C5C0(cAI_ControllerIdle* self);
// @abi 0x004408B0 eax(ecx)
aAI_Coordinator* aAI_Coordinator_Constructor_004408B0(aAI_Coordinator* self);
// @abi 0x0041D160 eax(ecx)
void* aAI_EntityInterface_aAI_EntityInterface_0041D160(aAI_EntityInterface* self);
// @abi 0x00427170 eax(ecx)
AIContactInfo_t* AIContactInfo_t_AIContactInfo_t_00427170(AIContactInfo_t* self);
// @abi 0x0045F6E0 eax(ecx)
AiRoutines_t* AiRoutines_t_Ctor_0045F6E0(AiRoutines_t* self);
// @abi 0x00402D80 eax(ecx)
aAI_EntityIDArray* aAI_EntityIDArray_Constructor_00402D80(aAI_EntityIDArray* self);
// @abi 0x00435530 eax(ecx)
aAI_PerformTask* aAI_PerformTask_Construct_00435530(aAI_PerformTask* self);

// Resets to default values
// @abi 0x00414DD0 void(ecx)
void AiSearchSpot_t_Clear_00414DD0(AiSearchSpot_t* self);
// @abi 0x0041D340 void(ecx)
void AITask_t_Reset_0041D340(AITask_t* self);
// @abi 0x00435640 void(ecx)
void cAI_PerformSequence_t_Construct_00435640(cAI_PerformSequence_t* self);
// @abi 0x00436750 void(ecx)
void cAI_AnimPlayer_t_Reset_00436750(cAI_AnimPlayer_t* self);
// @abi 0x004261A0 void(ecx)
void AISpeechRequest_t_Reset_004261A0(AISpeechRequest_t* self);
// @abi 0x00416790 void(ecx)
void cAI_ControllerBoundary_Reset_00416790(cAI_ControllerBoundary* self);
// @abi 0x00442990 void(ecx)
void cAI_ControllerCamp_Reset_00442990(cAI_ControllerCamp* self);
// @abi 0x00443160 void(ecx)
void cAI_ControllerCombatBlind_Reset_00443160(cAI_ControllerCombatBlind* self);
// @abi 0x00444180 void(ecx)
void cAI_ControllerCombatCover_Reset_00444180(cAI_ControllerCombatCover* self);
// @abi 0x007BC8A0 void(ecx)
void cAI_ControllerCombatMelee_Reset_007BC8A0(cAI_ControllerCombatMelee* self);
// @abi 0x00434AB0 void(ecx)
void cAI_ControllerCoverSeek_Reset_00434AB0(cAI_ControllerCoverSeek* self);
// @abi 0x007BD260 void(ecx)
void cAI_ControllerFollow_Reset_007BD260(cAI_ControllerFollow* self);
// @abi 0x00445BC0 void(ecx)
void cAI_ControllerFollowThrough_Reset_00445BC0(cAI_ControllerFollowThrough* self);
// @abi 0x004477E0 void(ecx)
void cAI_ControllerGoto_Reset_004477E0(cAI_ControllerGoto* self);
// @abi 0x00448EC0 void(ecx)
void cAI_ControllerGotoGunfire_ResetData_00448EC0(cAI_ControllerGotoGunfire* self);
// @abi 0x00449BA0 void(ecx)
void cAI_ControllerGuard_ResetData_00449BA0(cAI_ControllerGuard* self);
// @abi 0x0044AC00 void(ecx)
void cAI_ControllerHide_ResetData_0044AC00(cAI_ControllerHide* self);
// @abi 0x0044EB00 void(ecx)
void cAI_ControllerOrbit_ResetData_0044EB00(cAI_ControllerOrbit* self);
// @abi 0x0044F070 void(ecx)
void cAI_ControllerSearch_ResetData_0044F070(cAI_ControllerSearch* self);
// @abi 0x00450DE0 void(ecx)
void cAI_ControllerStop_ResetData_00450DE0(cAI_ControllerStop* self);
// @abi 0x00451CB0 void(ecx)
void cAI_CoordinateBoundary_ResetData_00451CB0(cAI_CoordinateBoundary* self);
// @abi 0x00452530 void(ecx)
void cAI_CoordinateGenericAction_ResetData_00452530(cAI_CoordinateGenericAction* self);
// @abi 0x004530A0 void(ecx)
void cAI_CoordinateGenericCombat_ResetData_004530A0(cAI_CoordinateGenericCombat* self);
// @abi 0x004536E0 void(ecx)
void cAI_CoordinateGuard_ResetData_004536E0(cAI_CoordinateGuard* self);
// @abi 0x00458540 void(ecx)
void cAI_CoordinateIdle_ResetData_00458540(cAI_CoordinateIdle* self);
// @abi 0x00458FF0 void(ecx)
void cAI_CoordinateInvestigate_ResetData_00458FF0(cAI_CoordinateInvestigate* self);
// @abi 0x0045B060 void(ecx)
void cAI_CoordinateKillEnemy_ResetData_0045B060(cAI_CoordinateKillEnemy* self);
// @abi 0x0045DF30 void(ecx)
void cAI_CoordinateSearch_ResetData_0045DF30(cAI_CoordinateSearch* self);
// @abi 0x007AEB60 void(ecx)
void cAI_EntityGame_Reset_007AEB60(cAI_EntityGame* self);
// @abi 0x007AEE50 void(ecx)
void cAI_EntityPlayer_Reset_007AEE50(cAI_EntityPlayer* self);
// @abi 0x0045EB30 void(ecx)
void cAI_Goal_t_ResetData_0045EB30(cAI_Goal_t* self);
// @abi 0x0045ED30 void(ecx)
void cAI_GoalDefinition_t_ResetData_0045ED30(cAI_GoalDefinition_t* self);
// @abi 0x0046B390 void(ecx)
void AiHearing_t_ResetFields_0046B390(AiHearing_t* self);
// @abi 0x0046D360 void(ecx)
void AiSenses_t_ResetFields_0046D360(void* self);
// @abi 0x007CAC90 void(ecx)
void cAI_Pack_ResetFields_007CAC90(cAI_Pack* self);
// @abi 0x0044B570 void(ecx)
void cAI_PerformTaskAction_Reset_0044B570(cAI_PerformTaskAction* self);
// @abi 0x007B8AE0 void(ecx)
void cAI_PerformTaskAnim_Reset_007B8AE0(cAI_PerformTaskAnim* self);
}

// Clears a position or direction, stored as four floats.
static void ClearVector(void* vector)
{
    float* v = (float*)vector;
    v[3] = 0.0f;
    v[2] = 0.0f;
    v[1] = 0.0f;
    v[0] = 0.0f;
}

// Marks the AI memory as no longer in use; what it once released is an empty function now.
// @fn 0x00475750 void(ecx)
extern "C" void modAI_Memory_Term_00475750(modAI_Memory* self)
{
    if (self->IsInitialised) {
        NullStub_004E1150();
        self->IsInitialised = 0;
    }
}

// ---- Search spots, tasks, performing and speech ----

// @fn 0x0041BEC0 eax()
extern "C" AiSearchSpot_t* AiSearchSpot_t_Alloc_0041BEC0()
{
    AiSearchSpot_t* self = (AiSearchSpot_t*)Mem_Alloc_00580ED0(sizeof(AiSearchSpot_t));
    if (!self) {
        return nullptr;
    }
    self->IsUsed = 0;
    AiSearchSpot_t_Clear_00414DD0(self);
    return self;
}

// @fn 0x0041BEE0 eax()
extern "C" AITask_t* modAI_Memory_NewTask_0041BEE0()
{
    AITask_t* self = (AITask_t*)Mem_Alloc_00580ED0(sizeof(AITask_t));
    if (!self) {
        return nullptr;
    }
    self->active = 0;
    AITask_t_Reset_0041D340(self);
    return self;
}

// @fn 0x0041BF00 eax()
extern "C" cAI_PerformSequence_t* CreateAIPerformSequence_0041BF00()
{
    cAI_PerformSequence_t* self = (cAI_PerformSequence_t*)Mem_Alloc_00580ED0(sizeof(cAI_PerformSequence_t));
    if (!self) {
        return nullptr;
    }
    self->initialised = 0;
    cAI_PerformSequence_t_Construct_00435640(self);
    return self;
}

// @fn 0x0041BF40 eax()
extern "C" cAI_AnimPlayer_t* CreateAIAnimPlayer_0041BF40()
{
    cAI_AnimPlayer_t* self = (cAI_AnimPlayer_t*)Mem_Alloc_00580ED0(sizeof(cAI_AnimPlayer_t));
    if (!self) {
        return nullptr;
    }
    self->active = 0;
    AT(int32_t, self, 0x0C) = 0;
    AT(int32_t, self, 0x18) = 0;
    AT(int32_t, self, 0x1C) = 0;
    self->finished = 0;
    self->initialised = 0;
    cAI_AnimPlayer_t_Reset_00436750(self);
    return self;
}

// @fn 0x0041BF60 eax()
extern "C" AISpeechRequest_t* modAI_Memory_NewSpeechRequest_0041BF60()
{
    AISpeechRequest_t* self = (AISpeechRequest_t*)Mem_Alloc_00580ED0(sizeof(AISpeechRequest_t));
    if (!self) {
        return nullptr;
    }
    self->active = 0;
    AISpeechRequest_t_Reset_004261A0(self);
    return self;
}

// ---- Controllers ----

// @fn 0x0041BF80 eax()
extern "C" cAI_ControllerBoundary* cAI_ControllerBoundary_Create_0041BF80()
{
    cAI_ControllerBoundary* self = (cAI_ControllerBoundary*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerBoundary));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerBoundary_0063D3A4;
    for (AIBoundarySlot_t& slot : self->boundarySlots) {
        slot.waited = 0;
        slot.targetVisible = 0;
        AT(int32_t, &slot, 0x10) = 0;
    }
    self->initialised = 0;
    cAI_ControllerBoundary_Reset_00416790(self);
    return self;
}

// @fn 0x0041BFA0 eax()
extern "C" cAI_ControllerCamp* cAI_ControllerCamp_Create_0041BFA0()
{
    cAI_ControllerCamp* self = (cAI_ControllerCamp*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerCamp));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerCamp_0063D3E4;
    self->initialised = 0;
    cAI_ControllerCamp_Reset_00442990(self);
    return self;
}

// @fn 0x0041BFC0 eax()
extern "C" cAI_ControllerCombatBlind* cAI_ControllerCombatBlind_Create_0041BFC0()
{
    cAI_ControllerCombatBlind* self = (cAI_ControllerCombatBlind*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerCombatBlind));
    if (!self) {
        return nullptr;
    }
    aAI_ControllerCombat_Constructor_0043EA80(self);
    self->vtable = (void**)vt_cAI_ControllerCombatBlind_0063D444;
    for (AIBlindSlot_t& slot : self->blindSlots) {
        slot.failed = 0;
        slot.attacking = 0;
    }
    ClearVector(&self->lastTargetPosition);
    AT(int32_t, self, 0xBDC) = 0;
    AT(int32_t, self, 0xBE0) = 0;
    AT(int32_t, self, 0xBE4) = 0;
    AT(int32_t, self, 0xBE8) = 0;
    self->targetNearAnnounced = 0;
    AT(int32_t, self, 0xBF0) = 0;
    AT(int32_t, self, 0xBF4) = 0;
    AT(int32_t, self, 0xBFC) = 0;
    AT(int32_t, self, 0xC00) = 0;
    self->initialised = 0;
    cAI_ControllerCombatBlind_Reset_00443160(self);
    return self;
}

// @fn 0x0041BFE0 eax()
extern "C" cAI_ControllerCombatCover* cAI_ControllerCombatCover_Create_0041BFE0()
{
    cAI_ControllerCombatCover* self = (cAI_ControllerCombatCover*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerCombatCover));
    if (!self) {
        return nullptr;
    }
    aAI_ControllerCombat_Constructor_0043EA80(self);
    self->vtable = (void**)vt_cAI_ControllerCombatCover_0063D4A4;
    self->hasCoverPosition = 0;
    AT(int32_t, self, 0xB18) = 0;
    self->initialised = 0;
    cAI_ControllerCombatCover_Reset_00444180(self);
    return self;
}

// @fn 0x0041C000 eax()
extern "C" cAI_ControllerCombatMelee* cAI_ControllerCombatMelee_Create_0041C000()
{
    cAI_ControllerCombatMelee* self = (cAI_ControllerCombatMelee*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerCombatMelee));
    if (!self) {
        return nullptr;
    }
    aAI_ControllerCombat_Constructor_0043EA80(self);
    self->vtable = (void**)vt_cAI_ControllerCombatMelee_0063D524;
    self->useStrongAttack = 0;
    self->initialised = 0;
    cAI_ControllerCombatMelee_Reset_007BC8A0(self);
    return self;
}

// @fn 0x0041C020 eax()
extern "C" cAI_ControllerCoverSeek* cAI_ControllerCoverSeek_Create_0041C020()
{
    cAI_ControllerCoverSeek* self = (cAI_ControllerCoverSeek*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerCoverSeek));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerCoverSeek_0063D588;
    self->initialised = 0;
    cAI_ControllerCoverSeek_Reset_00434AB0(self);
    return self;
}

// @fn 0x0041C040 eax()
extern "C" cAI_ControllerFollow* cAI_ControllerFollow_Create_0041C040()
{
    cAI_ControllerFollow* self = (cAI_ControllerFollow*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerFollow));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerFollow_0063D5C8;
    self->initialised = 0;
    cAI_ControllerFollow_Reset_007BD260(self);
    return self;
}

// @fn 0x0041C060 eax()
extern "C" cAI_ControllerFollowThrough* cAI_ControllerFollowThrough_Create_0041C060()
{
    cAI_ControllerFollowThrough* self = (cAI_ControllerFollowThrough*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerFollowThrough));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerFollowThrough_0063D60C;
    self->checkZones = 0;
    AT(int32_t, self, 0x570) = 0;
    self->initialised = 0;
    cAI_ControllerFollowThrough_Reset_00445BC0(self);
    return self;
}

// @fn 0x0041C080 eax()
extern "C" cAI_ControllerGoto* cAI_ControllerGoto_Create_0041C080()
{
    cAI_ControllerGoto* self = (cAI_ControllerGoto*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerGoto));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerGoto_0063D65C;
    for (AIGotoSlot_t& slot : self->gotoSlots) {
        slot.finished = 0;
    }
    ClearVector(&self->via);
    self->hasVia = 0;
    ClearVector(&self->arriveFacing);
    self->hasArriveFacing = 0;
    self->finishAtDestination = 0;
    self->avoidEnemies = 0;
    AT(int32_t, self, 0x6DC) = 0;
    self->staggered = 0;
    self->anyFinished = 0;
    self->arrived = 0;
    ClearVector(&self->turnDirection);
    self->initialised = 0;
    cAI_ControllerGoto_Reset_004477E0(self);
    return self;
}

// @fn 0x0041C0A0 eax()
extern "C" cAI_ControllerGotoGunfire* cAI_ControllerGotoGunfire_Create_0041C0A0()
{
    cAI_ControllerGotoGunfire* self = (cAI_ControllerGotoGunfire*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerGotoGunfire));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerGotoGunfire_0063D6A0;
    ClearVector(self->position);
    self->playerNear = 0;
    self->allWaiting = 0;
    self->saidComms29 = 0;
    self->saidComms0D = 0;
    self->saidComms10 = 0;
    cAI_GunfireNode_t* nodes = (cAI_GunfireNode_t*)self->nodes;
    for (int32_t i = 0; i < 16; i++) {
        nodes[i].visited = 0;
    }
    self->initialised = 0;
    cAI_ControllerGotoGunfire_ResetData_00448EC0(self);
    return self;
}

// @fn 0x0041C0C0 eax()
extern "C" cAI_ControllerGuard* cAI_ControllerGuard_Create_0041C0C0()
{
    cAI_ControllerGuard* self = (cAI_ControllerGuard*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerGuard));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerGuard_0063D6F0;
    cAI_GuardSlot_t* slots = (cAI_GuardSlot_t*)self->slotData;
    for (int32_t i = 0; i < 16; i++) {
        slots[i].wandering = 0;
    }
    ClearVector(self->facePosition);
    self->hasFacePosition = 0;
    self->initialised = 0;
    cAI_ControllerGuard_ResetData_00449BA0(self);
    return self;
}

// @fn 0x0041C0E0 eax()
extern "C" cAI_ControllerHide* cAI_ControllerHide_Create_0041C0E0()
{
    cAI_ControllerHide* self = (cAI_ControllerHide*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerHide));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerHide_0063D740;
    self->initialised = 0;
    cAI_ControllerHide_ResetData_0044AC00(self);
    return self;
}

// @fn 0x0041C100 eax()
extern "C" cAI_ControllerIdle* cAI_ControllerIdle_Create_0041C100()
{
    cAI_ControllerIdle* self = (cAI_ControllerIdle*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerIdle));
    if (!self) {
        return nullptr;
    }
    return (cAI_ControllerIdle*)cAI_ControllerIdle_Constructor_0044C5C0(self);
}

// @fn 0x0041C120 eax()
extern "C" cAI_ControllerOrbit* cAI_ControllerOrbit_Create_0041C120()
{
    cAI_ControllerOrbit* self = (cAI_ControllerOrbit*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerOrbit));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerOrbit_0063D7E4;
    self->initialised = 0;
    cAI_ControllerOrbit_ResetData_0044EB00(self);
    return self;
}

// @fn 0x0041C140 eax()
extern "C" cAI_ControllerSearch* cAI_ControllerSearch_Create_0041C140()
{
    cAI_ControllerSearch* self = (cAI_ControllerSearch*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerSearch));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerSearch_0063D844;
    self->value66C = 0;
    self->value680 = 0;
    self->initialised = 0;
    cAI_ControllerSearch_ResetData_0044F070(self);
    return self;
}

// @fn 0x0041C160 eax()
extern "C" cAI_ControllerStop* cAI_ControllerStop_Create_0041C160()
{
    cAI_ControllerStop* self = (cAI_ControllerStop*)Mem_Alloc_00580ED0(sizeof(cAI_ControllerStop));
    if (!self) {
        return nullptr;
    }
    aAI_Controller_Constructor_0043DD10(self);
    self->vtable = (void**)vt_cAI_ControllerStop_0063D894;
    ClearVector(self->position);
    self->initialised = 0;
    cAI_ControllerStop_ResetData_00450DE0(self);
    return self;
}

// ---- Coordinators ----

// @fn 0x0041C180 eax()
extern "C" cAI_CoordinateBoundary* cAI_CoordinateBoundary_Create_0041C180()
{
    cAI_CoordinateBoundary* self = (cAI_CoordinateBoundary*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateBoundary));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateBoundary_0063D8D8;
    self->initialised = 0;
    cAI_CoordinateBoundary_ResetData_00451CB0(self);
    return self;
}

// @fn 0x0041C1A0 eax()
extern "C" cAI_CoordinateGenericAction* cAI_CoordinateGenericAction_Create_0041C1A0()
{
    cAI_CoordinateGenericAction* self = (cAI_CoordinateGenericAction*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateGenericAction));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateGenericAction_0063D918;
    ClearVector(self->position);
    self->hasPosition = 0;
    AT(int32_t, self, 0x308) = 0;
    AT(int32_t, self, 0x318) = 0;
    AT(int32_t, self, 0x31C) = 0;
    AT(int32_t, self, 0x320) = 0;
    self->initialised = 0;
    cAI_CoordinateGenericAction_ResetData_00452530(self);
    return self;
}

// @fn 0x0041C1C0 eax()
extern "C" cAI_CoordinateGenericCombat* cAI_CoordinateGenericCombat_Create_0041C1C0()
{
    cAI_CoordinateGenericCombat* self = (cAI_CoordinateGenericCombat*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateGenericCombat));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateGenericCombat_0063D95C;
    self->initialised = 0;
    cAI_CoordinateGenericCombat_ResetData_004530A0(self);
    return self;
}

// @fn 0x0041C1E0 eax()
extern "C" cAI_CoordinateGuard* cAI_CoordinateGuard_Create_0041C1E0()
{
    cAI_CoordinateGuard* self = (cAI_CoordinateGuard*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateGuard));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateGuard_0063D9E4;
    self->isLargeRadius = 0;
    ClearVector(self->facePosition);
    self->hasFacePosition = 0;
    self->value304 = 0;
    self->blindCombat = 0;
    cAI_GuardEnemy_t* enemies = (cAI_GuardEnemy_t*)self->enemies;
    for (int32_t i = 0; i < 16; i++) {
        cAI_GuardEnemy_t* enemy = &enemies[i];
        enemy->seen = 0;
        enemy->active = 0;
        enemy->leaveTimerSet = 0;
        AT(int32_t, enemy, 0x24) = 0;
        AT(int32_t, enemy, 0x28) = 0;
        ClearVector(enemy->position);
        ClearVector(&AT(float, enemy, 0x44));
        enemy->intercept = 0;
    }
    cAI_GuardMember_t* members = (cAI_GuardMember_t*)self->members;
    for (int32_t i = 0; i < 16; i++) {
        members[i].engaged = 0;
        members[i].announced = 0;
    }
    AT(int32_t, self, 0xA5C) = 0;
    self->initialised = 0;
    cAI_CoordinateGuard_ResetData_004536E0(self);
    return self;
}

// @fn 0x0041C200 eax()
extern "C" cAI_CoordinateIdle* cAI_CoordinateIdle_Create_0041C200()
{
    cAI_CoordinateIdle* self = (cAI_CoordinateIdle*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateIdle));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateIdle_0063DA24;
    for (int32_t& flag : self->slotFlags) {
        flag = 0;
    }
    self->initialised = 0;
    cAI_CoordinateIdle_ResetData_00458540(self);
    return self;
}

// @fn 0x0041C220 eax()
extern "C" cAI_CoordinateInvestigate* cAI_CoordinateInvestigate_Create_0041C220()
{
    cAI_CoordinateInvestigate* self = (cAI_CoordinateInvestigate*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateInvestigate));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateInvestigate_0063DA74;
    ClearVector(self->targetPosition);
    self->isSearching = 0;
    ClearVector(self->trackedPosition);
    ClearVector(self->firstPosition);
    self->hasFirstPosition = 0;
    self->arrived = 0;
    self->sayFoundNothing = 0;
    self->surprised = 0;
    self->hasHeard = 0;
    self->resetSpeech = 0;
    AT(int32_t, self, 0x33C) = 0;
    self->sayComms = 0;
    self->forceMove = 0;
    AIContactInfo_t_AIContactInfo_t_00427170((AIContactInfo_t*)self->initialAwareness);
    self->hasInitialAwareness = 0;
    self->value378 = 0;
    AT(int32_t, self, 0x380) = 0;
    AT(int32_t, self, 0x388) = 0;
    self->initialised = 0;
    cAI_CoordinateInvestigate_ResetData_00458FF0(self);
    return self;
}

// @fn 0x0041C240 eax()
extern "C" cAI_CoordinateKillEnemy* cAI_CoordinateKillEnemy_Create_0041C240()
{
    cAI_CoordinateKillEnemy* self = (cAI_CoordinateKillEnemy*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateKillEnemy));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateKillEnemy_0063DAC8;
    ClearVector(self->targetPosition);
    AT(int32_t, self, 0x380) = 0;
    self->hasLeadEntity = 0;
    self->requestComms = 0;
    self->isMelee = 0;
    self->enemyHadGun = 0;
    self->enemyHadGunCopy = 0;
    self->isVisible = 0;
    self->wantsCombat = 0;
    self->longLostTimer = 0;
    self->value3A8 = 0;
    ClearVector(self->throughDirection);
    ClearVector(self->backDirection);
    ClearVector(self->sidestepOffset);
    self->initialised = 0;
    cAI_CoordinateKillEnemy_ResetData_0045B060(self);
    return self;
}

// @fn 0x0041C260 eax()
extern "C" cAI_CoordinateSearch* cAI_CoordinateSearch_Create_0041C260()
{
    cAI_CoordinateSearch* self = (cAI_CoordinateSearch*)Mem_Alloc_00580ED0(sizeof(cAI_CoordinateSearch));
    if (!self) {
        return nullptr;
    }
    aAI_Coordinator_Constructor_004408B0(self);
    self->vtable = (void**)vt_cAI_CoordinateSearch_0063DB14;
    self->runFlag = 0;
    self->restrictToArea = 0;
    self->initialised = 0;
    cAI_CoordinateSearch_ResetData_0045DF30(self);
    return self;
}

// ---- The entity's link to the game ----

// @fn 0x0041C280 eax()
extern "C" cAI_EntityGame* cAI_EntityGame_Create_0041C280()
{
    cAI_EntityGame* self = (cAI_EntityGame*)Mem_Alloc_00580ED0(sizeof(cAI_EntityGame));
    if (!self) {
        return nullptr;
    }
    aAI_EntityInterface_aAI_EntityInterface_0041D160(self);
    self->vtable = (void**)vt_cAI_EntityGame_0063BF2C;
    cAI_EntityGame_Reset_007AEB60(self);
    return self;
}

// @fn 0x0041C2A0 eax()
extern "C" cAI_EntityPlayer* cAI_EntityPlayer_Create_0041C2A0()
{
    cAI_EntityPlayer* self = (cAI_EntityPlayer*)Mem_Alloc_00580ED0(sizeof(cAI_EntityPlayer));
    if (!self) {
        return nullptr;
    }
    aAI_EntityInterface_aAI_EntityInterface_0041D160(self);
    self->vtable = (void**)vt_cAI_EntityPlayer_0063BFAC;
    self->isCrouching = 0;
    self->crouchHintState = 0;
    AT(int32_t, self, 0x1C) = 0;
    for (int32_t i = 0; i < 6; i++) {
        self->moveHintsDone[i] = 0;
        self->lookHintsDone[i] = 0;
        self->actionHintsDone[i] = 0;
        AT(int32_t, self, 0x70 + i * 4) = 0;
    }
    self->flags &= ~ENTITY_ACTIVE;
    cAI_EntityPlayer_Reset_007AEE50(self);
    return self;
}

// ---- Goals, senses and routines ----

// The class header is larger than the 0x88 bytes the original allocates.
// @fn 0x0041C2C0 eax()
extern "C" cAI_Goal_t* CreateAIGoal_0041C2C0()
{
    cAI_Goal_t* self = (cAI_Goal_t*)Mem_Alloc_00580ED0(0x88);
    if (!self) {
        return nullptr;
    }
    AT(int32_t, self, 0x2C) = 0;
    AT(int32_t, self, 0x30) = 0;
    ClearVector(self->position);
    self->hasPosition = 0;
    AT(int32_t, self, 0x74) = 0;
    AT(int32_t, self, 0x78) = 0;
    AT(int32_t, self, 0x80) = 0;
    AT(int32_t, self, 0x84) = 0;
    self->active = 0;
    cAI_Goal_t_ResetData_0045EB30(self);
    return self;
}

// @fn 0x0041C2E0 eax()
extern "C" cAI_GoalDefinition_t* AllocGoalDefinition_0041C2E0()
{
    cAI_GoalDefinition_t* self = (cAI_GoalDefinition_t*)Mem_Alloc_00580ED0(sizeof(cAI_GoalDefinition_t));
    if (!self) {
        return nullptr;
    }
    self->valueB8 = 0;
    self->valueBC = 0;
    self->valueC0 = 0;
    self->valueC4 = 0;
    self->active = 0;
    cAI_GoalDefinition_t_ResetData_0045ED30(self);
    return self;
}

// @fn 0x0041C300 eax()
extern "C" AiHearing_t* CreateAIHearing_0041C300()
{
    AiHearing_t* self = (AiHearing_t*)Mem_Alloc_00580ED0(sizeof(AiHearing_t));
    if (!self) {
        return nullptr;
    }
    self->enabled = 0;
    AT(int32_t, self, 0x0C) = 0;
    ClearVector(self->heardPos);
    self->deaf = 0;
    self->reactionEnabled = 0;
    ClearVector(self->reactionPos);
    self->reactionTriggered = 0;
    ClearVector(self->pendingSoundPos);
    AT(int32_t, self, 0x74) = 0;
    AT(int32_t, self, 0x78) = 0;
    ClearVector(self->pendingReactionPos);
    self->active = 0;
    AiHearing_t_ResetFields_0046B390(self);
    return self;
}

// @fn 0x0041C320 eax()
extern "C" AiRoutines_t* CreateAIIdleModule_0041C320()
{
    AiRoutines_t* self = (AiRoutines_t*)Mem_Alloc_00580ED0(sizeof(AiRoutines_t));
    if (!self) {
        return nullptr;
    }
    return AiRoutines_t_Ctor_0045F6E0(self);
}

// Its reset shares its code with the one of AiSenses_t.
// @fn 0x0041C340 eax()
extern "C" cAI_ActionPerformer_t* CreateAIActionPerformer_0041C340()
{
    cAI_ActionPerformer_t* self = (cAI_ActionPerformer_t*)Mem_Alloc_00580ED0(sizeof(cAI_ActionPerformer_t));
    if (!self) {
        return nullptr;
    }
    for (int32_t i = 0; i < 4; i++) {
        AT(int32_t, self->idleNodes, i * 4) = 0;
    }
    self->initialised = 0;
    AiSenses_t_ResetFields_0046D360(self);
    return self;
}

// ---- Packs and perform tasks ----

// @fn 0x0041C3E0 eax()
extern "C" cAI_Pack* CreateAIPack_0041C3E0()
{
    cAI_Pack* self = (cAI_Pack*)Mem_Alloc_00580ED0(sizeof(cAI_Pack));
    if (!self) {
        return nullptr;
    }
    aAI_EntityIDArray_Constructor_00402D80(self);
    self->vtable = (void**)vt_cAI_Pack_0063DCD0;
    for (int32_t i = 0; i < 8; i++) {
        self->areaAlarms[i * 4 + 3] = 0;
    }
    self->active = 0;
    cAI_Pack_ResetFields_007CAC90(self);
    return self;
}

// @fn 0x0041C400 eax()
extern "C" cAI_PerformTaskAction* CreateAIPerformTaskAction_0041C400()
{
    cAI_PerformTaskAction* self = (cAI_PerformTaskAction*)Mem_Alloc_00580ED0(sizeof(cAI_PerformTaskAction));
    if (!self) {
        return nullptr;
    }
    aAI_PerformTask_Construct_00435530(self);
    self->vtable = (void**)vt_cAI_PerformTaskAction_0063CEF4;
    self->owner = nullptr;
    cAI_PerformTaskAction_Reset_0044B570(self);
    return self;
}

// @fn 0x0041C420 eax()
extern "C" cAI_PerformTaskAnim* CreateAIPerformTaskAnim_0041C420()
{
    cAI_PerformTaskAnim* self = (cAI_PerformTaskAnim*)Mem_Alloc_00580ED0(sizeof(cAI_PerformTaskAnim));
    if (!self) {
        return nullptr;
    }
    aAI_PerformTask_Construct_00435530(self);
    self->vtable = (void**)vt_cAI_PerformTaskAnim_0063CF20;
    AT(int32_t, self, 0x24) = 0;
    self->owner = nullptr;
    cAI_PerformTaskAnim_Reset_007B8AE0(self);
    return self;
}
