// The base AI controller (aAI_Controller): members come and go, their commands end, and events
// about them are reported. Below it the shared slot timers and target queries of the combat
// controllers (aAI_ControllerCombat).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AICombatSlot_t.h"
#include "mh2/classes/AIControllerSlot_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_ControllerCombat.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/aAI_EntityIDArray.h"
#include "mh2/classes/cAI_Subpack.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_aAI_Controller_0063D1B4[];
extern CAutoPed* g_AiPeds_006E5A70[];        // by entity id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by entity id
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern uint32_t g_AiFrameCounter_0075F71C;

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(Vec4* out, const Vec3* a, const Vec3* b);
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* in);
float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
int32_t IsLineBlocked_00416420(const Vec3* from, const Vec3* to, bool seeThrough);
GraphNode_t* Graph_GetNeighbourInDirection_00416070(GraphNode_t* node, const Vec3* from, const Vec3* to, int32_t a4);
word_t Sub_0051D2F0(CAutoPed* self);
word_t Sub_004F6300(CAutoPed* self);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTime_00569AA0();

aAI_EntityIDArray* aAI_EntityIDArray_Constructor_00402D80(aAI_EntityIDArray* self);
void aAI_EntityIDArray_Reset_00440D60(aAI_EntityIDArray* self);
void aAI_EntityIDArray_Allocate_007BC080(aAI_EntityIDArray* self, uint8_t capacity);
void aAI_EntityIDArray_FreeArray_00440D40(aAI_EntityIDArray* self);
uint8_t aAI_EntityIDArray_FindFreeSlot_00440E00(aAI_EntityIDArray* self);
uint8_t aAI_EntityIDArray_FindSlot_00440DB0(aAI_EntityIDArray* self, int32_t entityId);
void aAI_EntityIDArray_SetId_00440D70(aAI_EntityIDArray* self, uint8_t slot, word_t entityId);
void aAI_EntityIDArray_ClearId_00440D90(aAI_EntityIDArray* self, uint8_t slot);

word_t aAI_Controller_GetSignalFlag_0043B500(aAI_Controller* self);
word_t aAI_Controller_IsSignalSent_0043BCD0(aAI_Controller* self);
void aAI_Controller_SetSignalSent_0043BCC0(aAI_Controller* self, word_t sent);
void aAI_Controller_SetSlotStatus_0043B5D0(aAI_Controller* self, uint8_t slot, word_t status);
word_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearCommandId_0043B620(aAI_Controller* self, uint8_t slot);
word_t aAI_Controller_GetCommandId_0043B640(aAI_Controller* self, uint8_t slot);
void aAI_Controller_SetSlotValue30_0043BA10(aAI_Controller* self, uint8_t slot, word_t entityClass);
word_t aAI_Controller_GetSlotValue30_0043BA30(aAI_Controller* self, uint8_t slot);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_RemoveCommand_0043BBF0(aAI_Controller* self, uint8_t index);
void aAI_Controller_InitNoticeRanges_0043C040(aAI_Controller* self);
void aAI_Controller_RefreshSlotFlags_007B97C0(aAI_Controller* self, uint8_t slot);
void aAI_Controller_StartReaction_0043C220(aAI_Controller* self, uint8_t slot);
void aAI_Controller_CancelReaction_007B98D0(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_ClassifyCurrentEntity_007B9940(aAI_Controller* self);
void aAI_Controller_Speak_007B91B0(aAI_Controller* self, int32_t entityId, int32_t animPurpose, int32_t phrase);
// The original also passes the controller in ecx to these three; they do not use it.
void aAI_Controller_ReportEvent420670_0043C0F0(AIEntity_t* entity, int32_t targetId);
void aAI_Controller_ReportEvent420690_007B9760(AIEntity_t* entity, int32_t targetId);
void aAI_Controller_ReportEvent4206B0_00469A50(AIEntity_t* entity, int32_t targetId);

void aAI_ControllerCombat_SetSlotFlag28_0043E0D0(aAI_ControllerCombat* self, uint8_t slot, word_t value);
word_t aAI_ControllerCombat_ClearTravelTimer_0043E110(aAI_ControllerCombat* self, uint8_t slot);
word_t aAI_ControllerCombat_ClearTimer3C_0043E220(aAI_ControllerCombat* self, uint8_t slot);
void aAI_ControllerCombat_MarkAttackFrame_0043E2F0(aAI_ControllerCombat* self, uint8_t slot);
word_t aAI_ControllerCombat_GetAttackFrame_0043E310(aAI_ControllerCombat* self, uint8_t slot);
int32_t aAI_ControllerCombat_PollAttackType_007BA560(aAI_ControllerCombat* self, uint8_t slot, int32_t* attackType);

Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
GraphNode_t* AIEntity_t_GetCurrentNode_004204B0(AIEntity_t* self);
void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle);
void AIEntity_t_AbortTask_007AD8F0(void* self, word_t taskId, int32_t entityId);
void AIEntity_t_SayGrunt_007AE720(AIEntity_t* self, int32_t attackType);
void AIEntity_t_CancelSpeechWithAnim_00420A90(AIEntity_t* self, int32_t animPurpose);

void* CreateCommand_0046D670(word_t type);
void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense);
void AITask_t_Shutdown_0041D2A0(AITask_t* self);
void DeleteAITask_0045E340(AITask_t* task);
void cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(void* self, int32_t leaderId, int32_t enemyId,
                                                          AITaskParams_t* report);
void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(void* self, int32_t sound, CAutoPed* ped, int32_t targetId);
}
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x00415C60 st0(ecx,s0)
// @abi 0x00416420 eax(s0,s1,s2:b)
// @abi 0x00416070 eax(s0,s1,s2,s3)
// @abi 0x0051D2F0 eax(ecx)
// @abi 0x004F6300 eax(ecx)
// @abi 0x00402D80 eax(ecx)
// @abi 0x007BC080 void(ecx,s0:b)
// @abi 0x00440E00 al(ecx)
// @abi 0x00440DB0 al(ecx,s0)
// @abi 0x0043C040 void(ecx)
// @abi 0x007B97C0 void(ecx,s0:b)
// @abi 0x0043C220 void(ecx,s0:b)
// @abi 0x007B98D0 void(ecx,s0:b)
// @abi 0x007B9940 eax(ecx)
// @abi 0x007B91B0 void(ecx,s0,s1,s2)
// @abi 0x0043C0F0 void(s0,s1)
// @abi 0x007B9760 void(s0,s1)
// @abi 0x00469A50 void(s0,s1)
// @abi 0x007BA560 eax(ecx,s0:b,s1)
// @abi 0x0041D3F0 eax(ecx)
// @abi 0x004204B0 eax(ecx)
// @abi 0x00422B80 void(ecx,s0,s1)
// @abi 0x007AD8F0 void(ecx,s0,s1)
// @abi 0x007AE720 void(ecx,s0)
// @abi 0x00420A90 void(ecx,s0)
// @abi 0x0046D670 eax(s0)
// @abi 0x00427F10 void(ecx,s0)
// @abi 0x0041D2A0 void(ecx)
// @abi 0x0045E340 void(s0)
// @abi 0x0041F3C0 void(ecx,s0,s1,s2)
// @abi 0x007AFB90 void(ecx,s0,s1,s2)
// @abi 0x0044F420 void(s0,s1)

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Working data of a path search (?): only its vectors are known.
struct PathSearchState {
    StdVector<StdVector<word_t>> paths;
    StdVector<word_t> vectors[3];
};

namespace {
const uint8_t kNumSlots = 16;  // also "not found" for FindSlot
const int32_t kAnimPurposeSpeech = 0x22;  // (?)
const int32_t kAiSoundAttackHit = 0xC;    // (?)
const int32_t kCommandReportSense = 0x14;  // (?)
const int32_t kEntityClassNone = 5;
const int32_t kReactionNone = 7;
const int32_t kAnimPurposeOpeningWait = 6;  // (?)
const int32_t kNoAnim = 0x820;

// AIControllerSlot_t::status
enum SlotStatus {
    STATUS_IDLE = 0,
    STATUS_PENDING = 1,
    STATUS_RUNNING = 2,
};

const Vec3* PositionOf(const CAutoPed* ped)
{
    uint8_t* frame = AT(uint8_t*, ped->clump, 0x0);
    return &AT(Vec3, frame, 0x70);
}

template <class T> void ClearVector(StdVector<T>* vector)
{
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
}
}  // namespace

extern "C" void DestroyVectorRange_0044F420(StdVector<word_t>* first, StdVector<word_t>* last);
extern "C" void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
extern "C" void aAI_Controller_RemoveEntity_0043D2D0(aAI_Controller* self, int32_t entityId);

// ---- aAI_Controller ----

// Whether a member other than the current one is picking something up.
// @fn 0x0043C4A0 eax(ecx)
extern "C" int32_t aAI_Controller_IsOtherSlotPickingUp_0043C4A0(aAI_Controller* self)
{
    for (int i = 0; i < kNumSlots; i++) {
        if (i != self->currentSlot && self->ids[i] != 0 && self->slots[i].pickupActive) {
            return 1;
        }
    }
    return 0;
}

// The animation id that belongs to the chosen idle animation (1..19).
// @fn 0x0043C500 eax(ecx)
extern "C" int32_t aAI_Controller_GetIdleAnimId_0043C500(aAI_Controller* self)
{
    switch (self->idleAnim) {
    case 1:
    case 3:
        return 0x87;
    case 2:
        return 0x89;
    case 4:
        return 0x86;
    case 5:
        return 0x8A;
    case 6:
        return 0x8B;
    case 7:
        return 0x8C;
    case 8:
        return 0x8D;
    case 9:
        return 0x8E;
    case 10:
        return 0x8F;
    case 11:
        return 0x90;
    case 12:
        return 0x91;
    case 13:
        return 0x92;
    case 14:
        return 0x93;
    case 15:
        return 0x94;
    case 16:
        return 0x95;
    case 17:
        return 0x96;
    case 18:
        return 0x97;
    case 19:
        return 0x98;
    default:
        return kNoAnim;
    }
}

// Puts an entity into a free slot and lets the derived controller set the slot up. With
// `keepStatus` the slot's status is left as the slot reset made it.
// @fn 0x0043C690 void(ecx,s0,s1)
extern "C" void aAI_Controller_AddEntity_0043C690(aAI_Controller* self, int32_t entityId, int32_t keepStatus)
{
    uint8_t slot = aAI_EntityIDArray_FindFreeSlot_00440E00(self);
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
    CallThis<void>(VFUNC(self, 0x10), self, slot);  // reset the slot
    self->slots[slot].flag08 = 0;
    self->slots[slot].hasGunFlag = 0;
    aAI_EntityIDArray_SetId_00440D70(self, slot, entityId);
    self->count++;
    if (!keepStatus) {
        aAI_Controller_SetSlotStatus_0043B5D0(self, slot, STATUS_IDLE);
    }
    aAI_Controller_RefreshSlotFlags_007B97C0(self, slot);
    CallThis<void>(VFUNC(self, 0x8), self, slot);  // entity added
    aAI_Controller_StartReaction_0043C220(self, slot);
}

// Lets an idle member start its command again. An entity that is not a member is not caught.
// @fn 0x007B9A10 void(ecx,s0)
extern "C" void aAI_Controller_RestartIfIdle_007B9A10(aAI_Controller* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, slot) == STATUS_IDLE) {
        aAI_Controller_SetSlotStatus_0043B5D0(self, slot, STATUS_PENDING);
    }
}

// @fn 0x0043C740 void(ecx,s0,s1)
extern "C" void aAI_Controller_OnCommandFailed_0043C740(aAI_Controller* self, int32_t entityId, word_t commandId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (slot != kNumSlots && aAI_Controller_GetCommandId_0043B640(self, slot) == commandId) {
        CallThis<void>(VFUNC(self, 0x14), self, slot);
    }
}

// @fn 0x0043C780 void(ecx,s0,s1)
extern "C" void aAI_Controller_OnCommandSucceeded_0043C780(aAI_Controller* self, int32_t entityId, word_t commandId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    if (slot != kNumSlots && aAI_Controller_GetCommandId_0043B640(self, slot) == commandId) {
        CallThis<void>(VFUNC(self, 0x18), self, slot);
    }
}

// @fn 0x007B9A80 void(ecx,s0,s1,s2,s3)
extern "C" void aAI_Controller_OnCommandResult_007B9A80(aAI_Controller* self, word_t commandId, int32_t entityId,
                                                       word_t /*unused*/, int32_t succeeded)
{
    if (succeeded) {
        aAI_Controller_OnCommandSucceeded_0043C780(self, entityId, commandId);
    } else {
        aAI_Controller_OnCommandFailed_0043C740(self, entityId, commandId);
    }
}

// Does nothing to a controller that is in use.
// @fn 0x0043C7F0 void(ecx)
extern "C" void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self)
{
    if (self->initialised) {
        return;
    }
    aAI_EntityIDArray_Reset_00440D60(self);
    self->pack = nullptr;
    self->coordinator = nullptr;
    self->currentSlot = 0;
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    self->signalCoordinator = 0;
    self->signalSent = 0;
    self->numSlotFlag08 = 0;
    self->numSlotFlag0C = 0;
    self->alertOnAdd = 0;
    self->commandParam60 = 0;
    self->reactionType = kReactionNone;
    self->unk4CC = 0;
    self->useHighLimit = 0;
    aAI_Controller_InitNoticeRanges_0043C040(self);
    self->pickedAnimTime = 0.0f;
    self->lastIdleAnim = 0;
    self->idleAnim = 0;
}

// Reports what just happened to the current member (three kinds of recent event) as AI sounds
// concerning the target.
// @fn 0x004CC990 void(ecx,s0)
extern "C" void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId)
{
    if (!targetId) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    if (!entity) {
        return;
    }
    aAI_Controller_ReportEvent420670_0043C0F0(entity, targetId);
    aAI_Controller_ReportEvent420690_007B9760(entity, targetId);
    aAI_Controller_ReportEvent4206B0_00469A50(entity, targetId);
}

// Lets the current member say something when its class (which gun cover role it holds) changed.
// @fn 0x0043C8D0 void(ecx)
extern "C" void aAI_Controller_SpeakOnClassChange_0043C8D0(aAI_Controller* self)
{
    int32_t oldClass = (int32_t)aAI_Controller_GetSlotValue30_0043BA30(self, self->currentSlot);
    int32_t newClass = aAI_Controller_ClassifyCurrentEntity_007B9940(self);
    if (oldClass == newClass) {
        return;
    }
    aAI_Controller_SetSlotValue30_0043BA10(self, self->currentSlot, newClass);
    if (newClass == kEntityClassNone) {
        return;
    }

    int32_t phrase;
    switch (newClass) {
    case 0:
        phrase = 0x36;
        break;
    case 1:
        phrase = 0x22;
        break;
    case 2:
        phrase = 0x23;
        break;
    case 3:
        phrase = 0x24;
        break;
    case 4:
        phrase = 0x25;
        break;
    default:
        phrase = 0x45;
        break;
    }
    int32_t entityId = self->ids[self->currentSlot];
    if (entityId) {
        aAI_Controller_Speak_007B91B0(self, entityId, kAnimPurposeSpeech, phrase);
    }
}

// Cancels the slot's running command and tells the derived controller.
// @fn 0x0043C970 void(ecx,s0:b)
extern "C" void aAI_Controller_AbortSlotCommand_0043C970(aAI_Controller* self, uint8_t slot)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, slot) != STATUS_RUNNING) {
        return;
    }
    int32_t entityId = self->ids[slot];
    word_t commandId = aAI_Controller_GetCommandId_0043B640(self, slot);
    // The callee is a method of AIEntity_t: the field typed as a pack seems to be the leader's
    // entity (?). 007BABE0 also uses its +10, the entity id, as a leader id.
    AIEntity_t_AbortTask_007AD8F0(self->pack, commandId, entityId);
    CallThis<void>(VFUNC(self, 0x1C), self, slot);
}

// @fn 0x004926C0 void(ecx,s0:b,s1)
extern "C" void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status)
{
    aAI_Controller_SetSlotStatus_0043B5D0(self, slot, status);
    aAI_Controller_ClearCommandId_0043B620(self, slot);
}

// Turns an entity towards another one, or away from it.
// @fn 0x0043CA80 void(s0,s1,s2:b)
extern "C" void FaceEntity_0043CA80(int32_t entityId, int32_t otherId, bool faceAway)
{
    if (!entityId || !otherId) {
        return;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (!ped) {
        return;
    }
    const Vec3* position = PositionOf(ped);
    if (!g_AiEntities_006E5B74[otherId]) {
        return;
    }
    const Vec3* otherPosition = AIEntity_t_GetPosition_0041D3F0(g_AiEntities_006E5B74[otherId]);
    if (!otherPosition) {
        return;
    }
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, otherPosition, position);
    if (faceAway) {
        Vec3_Negate_0060D8C0(&direction, &direction);
    }
    AIEntity_t_SetHeading_00422B80(entity, &direction, 0);
}

// Whether the slot's entity is FURTHER from the point than the radius plus one unit. False when
// the point or the entity's position is missing.
// @fn 0x0043CE20 eax(ecx,s0:b,s1,s2)
extern "C" int32_t aAI_Controller_IsEntityBeyondRadius_0043CE20(aAI_Controller* self, uint8_t slot, const Vec3* point,
                                                               float radius)
{
    if (!point) {
        return 0;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (!entity) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (!ped) {
        return 0;
    }
    double limit = (float)(radius + 1.0);
    double distanceSq = Vec3DistanceSquared_00415C60(PositionOf(ped), point);
    float limitSq = (float)(limit * limit);
    return limitSq < distanceSq ? 1 : 0;
}

// @fn 0x0043DD10 eax(ecx)
extern "C" aAI_Controller* aAI_Controller_Constructor_0043DD10(aAI_Controller* self)
{
    aAI_EntityIDArray_Constructor_00402D80(self);
    self->vtable = (void**)vt_aAI_Controller_0063D1B4;
    for (int i = 0; i < kNumSlots; i++) {
        AIControllerSlot_t* slot = &self->slots[i];
        slot->flag08 = 0;
        slot->hasGunFlag = 0;
        AT(int32_t, slot, 0x14) = 0;
        AT(int32_t, slot, 0x20) = 0;
        slot->pickupActive = 0;
    }
    self->signalCoordinator = 0;
    self->signalSent = 0;
    self->alertOnAdd = 0;
    self->commandParam60 = 0;
    self->unk4CC = 0;
    self->useHighLimit = 0;
    self->initialised = 0;
    aAI_Controller_ResetBase_0043C7F0(self);
    return self;
}

// Stops what the entity is doing for this controller and frees its slot.
// @fn 0x0043D2D0 void(ecx,s0)
extern "C" void aAI_Controller_RemoveEntity_0043D2D0(aAI_Controller* self, int32_t entityId)
{
    uint8_t slot = aAI_EntityIDArray_FindSlot_00440DB0(self, entityId);
    aAI_Controller_AbortSlotCommand_0043C970(self, slot);
    CallThis<void>(VFUNC(self, 0xC), self, slot);  // entity removed
    aAI_Controller_CancelReaction_007B98D0(self, slot);
    aAI_EntityIDArray_ClearId_00440D90(self, slot);
    CallThis<void>(VFUNC(self, 0x10), self, slot);  // reset the slot
    self->count--;
}

// Removes the first member there is and returns its id, or 0.
// @fn 0x0043D320 eax(ecx)
extern "C" int32_t aAI_Controller_RemoveFirstEntity_0043D320(aAI_Controller* self)
{
    if (self->count == 0) {
        return 0;
    }
    for (uint8_t i = 0; i < kNumSlots; i++) {
        int32_t entityId = self->ids[i];
        if (entityId) {
            aAI_Controller_RemoveEntity_0043D2D0(self, entityId);
            return entityId;
        }
    }
    return 0;
}

// Frees the four vectors of a path search, the last one first.
// @fn 0x004CBC00 void(ecx)
extern "C" void DestroySearchState_004CBC00(PathSearchState* self)
{
    for (int i = 2; i >= 0; i--) {
        if (self->vectors[i].first) {
            Mem_Free_00580EF0(self->vectors[i].first);
        }
        ClearVector(&self->vectors[i]);
    }
    if (self->paths.first) {
        DestroyVectorRange_0044F420(self->paths.first, self->paths.last);
        Mem_Free_00580EF0(self->paths.first);
    }
    ClearVector(&self->paths);
}

// Deletes the commands still queued, then the id array. Only as many places are looked at as
// there are commands, so one behind a gap would be missed.
// @fn 0x0043C620 void(ecx)
extern "C" void aAI_Controller_Shutdown_0043C620(aAI_Controller* self)
{
    uint8_t numCommands = self->numQueuedCommands;  // RemoveCommand counts the field down
    for (uint8_t i = 0; i < numCommands; i++) {
        AITask_t* command = (AITask_t*)self->queuedCommands[i];
        if (command) {
            aAI_Controller_RemoveCommand_0043BBF0(self, i);
            AITask_t_Shutdown_0041D2A0(command);
            DeleteAITask_0045E340(command);
        }
    }
    aAI_EntityIDArray_FreeArray_00440D40(self);
}

// @fn 0x00440FF0 void(ecx)
extern "C" void aAI_EntityIDArray_Allocate16_00440FF0(aAI_EntityIDArray* self)
{
    aAI_EntityIDArray_Allocate_007BC080(self, 16);
}

// ---- aAI_ControllerCombat ----

// Does nothing to a controller that is in use.
// @fn 0x00486060 void(ecx)
extern "C" void aAI_ControllerCombat_ResetCombat_00486060(aAI_ControllerCombat* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->targetId = 0;
    self->targetPosition = nullptr;
    self->openingWait = 0;
    self->openingWaitEntityId = 0;
    AT(int32_t, self, 0xAC0) = 0;
    AT(int32_t, self, 0xAC4) = 0;
}

// Reports the target to the memory of the current member's leader while the ped has the flag
// tested by 0051D2F0 (?).
// @fn 0x0043DCA0 void(ecx)
extern "C" void aAI_ControllerCombat_ReportAttackState_0043DCA0(aAI_ControllerCombat* self)
{
    int32_t entityId = self->ids[self->currentSlot];
    if (!Sub_0051D2F0(g_AiPeds_006E5A70[entityId])) {
        return;
    }
    int32_t leaderId = g_AiEntities_006E5B74[entityId]->leaderId;
    if (!leaderId) {
        return;
    }
    AITaskParams_t* report = (AITaskParams_t*)CreateCommand_0046D670(kCommandReportSense);
    AITaskParams_t_SetSenseKind_00427F10(report, 3);
    cAI_LeaderMemoryManager_t_ReportInstruction_0041F3C0(g_AiLeaderMemoryManager_006E6D80, leaderId, self->targetId,
                                                         report);
}

// @fn 0x007B9F90 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_ResetCombatSlot_007B9F90(aAI_ControllerCombat* self, uint8_t slotIndex)
{
    AICombatSlot_t* slot = &self->combatSlots[slotIndex];
    slot->speechTimerB = 0;
    slot->state = 0x12;   // none
    slot->rangeZone = 7;  // none
    AT(int32_t, slot, 0x8) = 0;
    slot->speechFrame = 0;
    slot->speechTaskId = 0;
    slot->speechTimerA = 0;
    slot->value1C = 0;
    slot->gloatTimer = 0;
    slot->gloatDone = 0;
    slot->reportHit = 0;
    slot->travelTimer = 0;
    slot->lostTargetDone = 0;
    slot->shortWaitTimer = 0;
    slot->openingWaitDone = 0;
    slot->tauntTimer = 0;
    AT(int32_t, slot, 0x30) = 0;
    slot->attackFrame = 0;
    slot->attackLatched = 0;
    AT(int32_t, slot, 0x4C) = 0;
    slot->zone6Timer = 0;
    slot->zone6Phase = 0;
    slot->zone6Count = 0;
}

// Whether the slot last spoke before the previous frame.
// @fn 0x0043DE50 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_IsSpeechFrameOld_0043DE50(aAI_ControllerCombat* self, uint8_t slot)
{
    return (uint32_t)self->combatSlots[slot].speechFrame < g_AiFrameCounter_0075F71C - 1 ? 1 : 0;
}

// Whether the slot's second speech timer has run out; if so it is set again, 1 to 3 seconds ahead.
// @fn 0x004C11D0 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ConsumeTimer18_004C11D0(aAI_ControllerCombat* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t* speechTimer = &self->combatSlots[slot].speechTimerB;
    if (!cGEN_Timer_t_HasPassed_00569AB0(*speechTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    uint32_t delay = (uint32_t)Random_00401000() % 2001 + 1000;
    *speechTimer = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Sets the slot's gloat timer 1 to 8 seconds ahead.
// @fn 0x007BA220 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_StartGloatTimer_007BA220(aAI_ControllerCombat* self, uint8_t slot)
{
    uint32_t delay = (uint32_t)Random_00401000() % 7000 + 1000;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->combatSlots[slot].gloatTimer = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + delay;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// True once: the first time the slot's gloat timer has run out. The timer is set again each time.
// @fn 0x007BA2C0 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ConsumeGloatTimer_007BA2C0(aAI_ControllerCombat* self, uint8_t slotIndex)
{
    AICombatSlot_t* slot = &self->combatSlots[slotIndex];
    uint32_t gloatTime = slot->gloatTimer;
    if (gloatTime == 0) {
        return 0;
    }
    int32_t gloat = 0;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(gloatTime)) {
        aAI_ControllerCombat_StartGloatTimer_007BA220(self, slotIndex);
        if (!slot->gloatDone) {
            slot->gloatDone = 1;
            gloat = 1;
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return gloat;
}

// Returns the slot's "report a hit" flag and clears it.
// @fn 0x0042E340 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_TakeSlotFlag28_0042E340(aAI_ControllerCombat* self, uint8_t slot)
{
    int32_t reportHit = (int32_t)self->combatSlots[slot].reportHit;
    aAI_ControllerCombat_SetSlotFlag28_0043E0D0(self, slot, 0);
    return reportHit;
}

// Whether the slot's travel timer was set and has run out; if so it is cleared.
// @fn 0x007BA3B0 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ConsumeTravelTimer_007BA3B0(aAI_ControllerCombat* self, uint8_t slot)
{
    uint32_t* travelTimer = &self->combatSlots[slot].travelTimer;
    if (*travelTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(*travelTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    aAI_ControllerCombat_ClearTravelTimer_0043E110(self, slot);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// Sets the slot's short wait timer 0.7 seconds ahead.
// @fn 0x0048F540 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_StartTimer3C_0048F540(aAI_ControllerCombat* self, uint8_t slot)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->combatSlots[slot].shortWaitTimer = (uint32_t)cGEN_Timer_t_GetTime_00569AA0() + 700;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Whether the slot's short wait timer was set and has run out; if so it is cleared.
// @fn 0x007BA490 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_ConsumeTimer3C_007BA490(aAI_ControllerCombat* self, uint8_t slot)
{
    uint32_t* shortWaitTimer = &self->combatSlots[slot].shortWaitTimer;
    if (*shortWaitTimer == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(*shortWaitTimer)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    aAI_ControllerCombat_ClearTimer3C_0043E220(self, slot);
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x00425D4C eax(ecx)
extern "C" CAutoPed* aAI_ControllerCombat_GetTargetEntity_00425D4C(aAI_ControllerCombat* self)
{
    return g_AiPeds_006E5A70[self->targetId];
}

// Whether nothing stands between the slot's entity and the target position.
// @fn 0x007BA660 eax(ecx,s0:b)
extern "C" int32_t aAI_ControllerCombat_HasTargetLineOfSight_007BA660(aAI_ControllerCombat* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    if (!entity) {
        return 0;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (!ped) {
        return 0;
    }
    return IsLineBlocked_00416420(PositionOf(ped), (const Vec3*)self->targetPosition, false) == 0;
}

// When the slot's entity begins an attack: grunts and makes the AI sound for it, unless the last
// attack was noted in the previous frame.
// @fn 0x0043E470 void(ecx,s0:b)
extern "C" void aAI_ControllerCombat_UpdateAttackHit_0043E470(aAI_ControllerCombat* self, uint8_t slot)
{
    int32_t attackType = 2;
    if (!aAI_ControllerCombat_PollAttackType_007BA560(self, slot, &attackType)) {
        return;
    }
    uint32_t lastFrame = (uint32_t)aAI_ControllerCombat_GetAttackFrame_0043E310(self, slot);
    bool wasPreviousFrame = lastFrame == g_AiFrameCounter_0075F71C - 1;
    aAI_ControllerCombat_MarkAttackFrame_0043E2F0(self, slot);
    if (wasPreviousFrame) {
        return;
    }
    int32_t entityId = self->ids[slot];
    AIEntity_t_SayGrunt_007AE720(g_AiEntities_006E5B74[entityId], attackType);
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    int32_t targetId = CallThis<int32_t>(VFUNC(self, 0x20), self);
    cAI_SoundManager_t_TriggerWeaponSound_007AFB90(g_AiSoundManager_006E4B28, kAiSoundAttackHit, ped, targetId);
}

// Cancels the current member's speech if it plays with animation purpose 6. The callers pass the
// current slot, which is not used.
// @fn 0x0043E740 void(ecx,s0)
extern "C" void aAI_ControllerCombat_CancelCurrentSpeech_0043E740(aAI_ControllerCombat* self, word_t /*slot*/)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[self->currentSlot]];
    if (entity) {
        AIEntity_t_CancelSpeechWithAnim_00420A90(entity, kAnimPurposeOpeningWait);
    }
}

// Signals the coordinator about the current member, if that is wanted and was not done before.
// @fn 0x0043E770 eax(ecx)
extern "C" int32_t aAI_ControllerCombat_TrySignalCoordinator_0043E770(aAI_ControllerCombat* self)
{
    if (!aAI_Controller_GetSignalFlag_0043B500(self) || aAI_Controller_IsSignalSent_0043BCD0(self)) {
        return 0;
    }
    int32_t entityId = self->ids[self->currentSlot];
    CallThis<void>(VFUNC(self->coordinator, 0x30), self->coordinator, entityId);
    aAI_Controller_SetSignalSent_0043BCC0(self, 1);
    return 1;
}

// The neighbour of the entity's navigation node that lies in the direction of the target, or null.
// @fn 0x007BAA00 eax(ecx,s0:b)
extern "C" GraphNode_t* aAI_ControllerCombat_FindNodeTowardsTarget_007BAA00(aAI_ControllerCombat* self, uint8_t slot)
{
    AIEntity_t* entity = g_AiEntities_006E5B74[self->ids[slot]];
    GraphNode_t* node = AIEntity_t_GetCurrentNode_004204B0(entity);
    if (!node) {
        return nullptr;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (!ped) {
        return nullptr;
    }
    return Graph_GetNeighbourInDirection_00416070(node, PositionOf(ped), (const Vec3*)self->targetPosition, 0);
}

// Sets one of the subpack's three distances; other values of `which` do nothing.
// @fn 0x0043E7DC void(ecx,s0,s1)
extern "C" void cAI_Subpack_SetDistance_0043E7DC(cAI_Subpack* self, int32_t which, word_t distance)
{
    // The distance is a float, passed on as a plain word.
    if (which == 0) {
        AT(uint32_t, &self->distance0, 0) = (uint32_t)distance;
    } else if (which == 1) {
        AT(uint32_t, &self->distance1, 0) = (uint32_t)distance;
    } else if (which == 2) {
        AT(uint32_t, &self->distance2, 0) = (uint32_t)distance;
    }
}

// @fn 0x0043E820 void(ecx)
extern "C" void aAI_ControllerCombat_UpdateTargetPosition_0043E820(aAI_ControllerCombat* self)
{
    AIEntity_t* target = g_AiEntities_006E5B74[self->targetId];
    CAutoPed* ped = g_AiPeds_006E5A70[target->id];
    self->targetPosition = ped ? (float*)PositionOf(ped) : nullptr;
}

// Whether 004F6300 is true for the target (?).
// @fn 0x007BAAA0 al(ecx)
extern "C" bool aAI_ControllerCombat_IsTargetBusy_007BAAA0(aAI_ControllerCombat* self)
{
    CAutoPed* target = g_AiPeds_006E5A70[self->targetId];
    return target && Sub_004F6300(target) != 0;
}
