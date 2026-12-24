// AIEntity_t: the AI side of a character. Start-up and shutdown, leader and pack links, facing,
// speech requests, visible enemies, idle aiming and the reaction to tranquiliser darts.
//
// An entity id indexes two tables: the peds (006E5A70) and their AIEntity_t (006E5B74).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/AISpeechSlot_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/classes/cAI_Pack.h"

enum {
    SPEECH_REQUEST_SLOTS = 32,
    NO_SPEECH_REQUEST = 32,  // slot returned when no request holds the task
    MAX_VISIBLE_ENEMIES = 24,
    MAX_PACK_MEMBERS = 48,
    SPEECH_SLOTS = 4,

    SPEECH_TYPE_SPECIFIC_0 = 0x1F,  // first of the "specific" speech types
    ALL_SPEECH_TYPES = 0xFFFFFF,

    // CItemPerception::flags
    ITEM_IS_GUN = 1,
    ITEM_IS_MELEE = 2,

    // CAutoPed::autoPedFlags
    PED_SCRIPTED = 0x08,
    PED_FLAG_10 = 0x10,
    PED_FLAG_20 = 0x20,
    PED_FLAG_1000 = 0x1000,  // keeps PED_FLAG_10 from being cleared
};

// The perception objects the game builds on the stack to look at an item.
struct ItemPerceptionLocal {
    CItemPerception item;
    CGunPerception gun;
};

extern "C" CAutoPed* g_AiPeds_006E5A70[];
extern "C" AIEntity_t* g_AiEntities_006E5B74[];
extern "C" uint8_t g_AiIdentifierManager_006E5968[];
extern "C" uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern "C" uint8_t g_AiUniqueIdManager_006E7250[];
extern "C" AISpeechSlot_t g_AiSpeechSlots_006E7A60[];
extern "C" uint8_t vt_CItemPerception_0063BDD0[];
extern "C" uint8_t vt_CGunPerception_0063BDC8[];

// ---- Called functions ----

// @abi 0x0060D8E0 st0(s0,s1)
extern "C" float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060D830 void(s0,s1,s2)
extern "C" void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
extern "C" float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x004226E0 st0(s0)
extern "C" float ACos_004226E0(float x);

// @abi 0x00420510 void(ecx,s0)
extern "C" void AIEntity_t_SetWeaponDrawn_00420510(AIEntity_t* self, int32_t drawn);
// @abi 0x00421700 void(ecx)
extern "C" void AIEntity_t_ShutdownInterface_00421700(AIEntity_t* self);
// @abi 0x004207A0 void(ecx,s0)
extern "C" void AIEntity_t_CancelSpeechRequestById_004207A0(AIEntity_t* self, word_t requestId);
// @abi 0x007AD350 void(ecx,s0:b)
extern "C" void AIEntity_t_DeleteSpeechRequest_007AD350(AIEntity_t* self, uint8_t slot);
// @abi 0x007AD230 void(ecx)
extern "C" void AIEntity_t_DeleteModules_007AD230(AIEntity_t* self);
// @abi 0x00440840 void(ecx)
extern "C" void AIEntity_t_DeleteIdleModule_00440840(AIEntity_t* self);
// @abi 0x007AD1F0 eax(ecx)
extern "C" cAI_Pack* AIEntity_t_NewPack_007AD1F0(AIEntity_t* self);
// @abi 0x00420C40 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetMemberAvailable_00420C40(AIEntity_t* self, int32_t memberId, int32_t available);
// @abi 0x00421150 eax(ecx)
extern "C" int32_t AIEntity_t_IsInIdleState_00421150(AIEntity_t* self);
// @abi 0x007AD4A0 al(ecx,s0)
extern "C" uint8_t AIEntity_t_FindSpeechRequestByTask_007AD4A0(AIEntity_t* self, word_t taskId);
// @abi 0x00420710 void(ecx,s0,s1)
extern "C" void AIEntity_t_CancelTaskById_00420710(AIEntity_t* self, word_t taskId, int32_t entityId);
// @abi 0x004205B0 eax(ecx)
extern "C" int32_t AIEntity_t_HasPedFlag10_004205B0(AIEntity_t* self);
// @abi 0x00421B00 void(ecx)
extern "C" void AIEntity_t_EndTranqReaction_00421B00(AIEntity_t* self);
// @abi 0x004923E0 void(ecx)
extern "C" void AIEntity_t_StartEnemyReactTimer_004923E0(AIEntity_t* self);
// @abi 0x00420990 void(ecx)
extern "C" void AIEntity_t_StopAllPerforming_00420990(AIEntity_t* self);
// @abi 0x00421F90 eax(s0)
extern "C" uint32_t SpeechTypeToMask_00421F90(int32_t speechType);
// @abi 0x00420A60 eax(ecx)
extern "C" int32_t AIEntity_t_IsWithinFiveFrames_00420A60(AIEntity_t* self);
// @abi 0x00420900 void(ecx)
extern "C" void Sub_00420900(AIEntity_t* self);
// @abi 0x00417A00 eax(ecx,s0)
extern "C" int32_t FindActionAnimByName_00417A00(AIEntity_t* self, const char* name);
// @abi 0x00452DF0 eax(ecx,s0)
extern "C" int32_t FindTatAnimByName_00452DF0(AIEntity_t* self, const char* name);
// @abi 0x007B8890 void(ecx,s0,s1)
extern "C" void cAI_PerformManager_t_CancelScriptAnim_007B8890(AIPerform_t* self, int32_t isActionAnim, int32_t anim);
// @abi 0x007ADFA0 void(ecx,s0,s1)
extern "C" void AIEntity_t_QueueSpeechRequest_007ADFA0(AIEntity_t* self, AISpeechRequest_t* request, int32_t force);
// @abi 0x00420460 void(ecx)
extern "C" void AIEntity_t_ClearLeader_00420460(AIEntity_t* self);
// @abi 0x00420D10 void(ecx)
extern "C" void AIEntity_t_ResetSenses_00420D10(AIEntity_t* self);
// @abi 0x00421DD0 void(ecx)
extern "C" void AIEntity_t_Activate_00421DD0(AIEntity_t* self);
// @abi 0x004225A0 void(ecx)
extern "C" void AIEntity_t_StopLookAt_004225A0(AIEntity_t* self);
// @abi 0x00421170 eax(ecx)
extern "C" int32_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self);
// @abi 0x00421C50 eax(ecx)
extern "C" int32_t AIEntity_t_PlayAimVariantAnim_00421C50(AIEntity_t* self);
// @abi 0x007AD5D0 void(ecx)
extern "C" void AIEntity_t_EndPedGrapple_007AD5D0(AIEntity_t* self);
// @abi 0x00423770 void(ecx)
extern "C" void AIEntity_t_Reset_00423770(AIEntity_t* self);
// @abi 0x0045F1C0 void(ecx)
extern "C" void AIEntity_t_CreatePerform_0045F1C0(AIEntity_t* self);
// @abi 0x0042D0E0 void(ecx)
extern "C" void AIEntity_t_CreateSenses_0042D0E0(AIEntity_t* self);
// @abi 0x007AD520 void(ecx)
extern "C" void AIEntity_t_CreateIdleModule_007AD520(AIEntity_t* self);

// The linker merged several one-line getters and setters of different classes into one copy;
// the names below say what they do for a speech request.
// @abi 0x004902B0 eax()
extern "C" AISpeechRequest_t* AllocSpeechRequest_004902B0();
// @abi 0x0056A9C0 eax(ecx)
extern "C" word_t aGEN_Array_IsAllocated_0056A9C0(AISpeechRequest_t* self);
// @abi 0x00425F90 eax(ecx)
extern "C" int32_t AISpeechRequest_t_HasTasks_00425F90(AISpeechRequest_t* self);
// Returns the unique id and clears it.
// @abi 0x00425FB0 eax(ecx)
extern "C" word_t AISpeechRequest_t_TakeUniqueId_00425FB0(AISpeechRequest_t* self);
// @abi 0x00425F20 void(ecx,s0,s1)
extern "C" void AISpeechRequest_t_SetSpeakerAndPriority_00425F20(AISpeechRequest_t* self, int32_t speakerId, int32_t priority);
// @abi 0x005DF380 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnHunterIdle_005DF380(AISpeechRequest_t* self, int32_t speechType);
// @abi 0x00426020 void(ecx,s0)
extern "C" void AISpeechRequest_t_SetParams_00426020(AISpeechRequest_t* self, word_t params);
// @abi 0x005DF390 eax(ecx,s0)
extern "C" word_t CEScriptManager_SetOnStartStunned_005DF390(AISpeechRequest_t* self, word_t uniqueId);

// @abi 0x007B1E70 void(ecx,s0)
extern "C" void cAI_IdentifierManager_t_FreeIdentifier_007B1E70(void* self, int32_t id);
// @abi 0x00435A80 eax(ecx,s0,s1)
extern "C" int32_t cAI_IdentifierManager_t_RegisterEntity_00435A80(void* self, CAutoPed* ped, AIEntity_t* entity);
// @abi 0x00463DF0 eax(ecx,s0,s1)
extern "C" int32_t cAI_IdentifierManager_t_RegisterPlayer_00463DF0(void* self, CAutoPed* ped, AIEntity_t* entity);
// @abi 0x0040FAA2 eax(s0)
extern "C" int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x00468D60 void(ecx,s0)
extern "C" void cAI_LeaderMemoryManager_t_AddLeader_00468D60(void* self, int32_t leaderId);
// @abi 0x004086A0 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_SetEntityLeader_004086A0(void* self, int32_t leaderId, int32_t entityId);
// @abi 0x00434940 void(ecx,s0,s1)
extern "C" void cAI_LeaderMemoryManager_t_ClearEntityLeader_00434940(void* self, int32_t leaderId, int32_t entityId);
// @abi 0x0045F600 void(ecx,s0)
extern "C" void cAI_UniqueIdManager_t_ReportFinished_0045F600(void* self, word_t uniqueId);
// @abi 0x004351A0 eax(ecx)
extern "C" word_t cAI_UniqueIdManager_t_NewId_004351A0(void* self);
// @abi 0x007CB040 void(ecx,s0,s1)
extern "C" void cAI_Pack_AddMember_007CB040(cAI_Pack* self, int32_t entityId, int32_t subpack);
// @abi 0x00489E30 void(ecx,s0)
extern "C" void cAI_Pack_RemoveMember_00489E30(cAI_Pack* self, int32_t entityId);
// @abi 0x00467E90 al(ecx,s0)
extern "C" uint8_t cAI_Pack_GetMemberIds_00467E90(cAI_Pack* self, int32_t* ids);
// @abi 0x0041C280 eax()
extern "C" aAI_EntityInterface* cAI_EntityGame_Create_0041C280();
// @abi 0x0041C2A0 eax()
extern "C" aAI_EntityInterface* cAI_EntityPlayer_Create_0041C2A0();

// @abi 0x004A6330 void(ecx)
extern "C" void CGunPerception_Clear_004A6330(CGunPerception* self);
// @abi 0x004A6950 void(ecx)
extern "C" void CItemPerception_Clear_004A6950(CItemPerception* self);
// @abi 0x007D0960 void(ecx,s0)
extern "C" void CItemPerception_SetItem_007D0960(CItemPerception* self, void* item);
// @abi 0x004A69A0 eax(ecx)
extern "C" int32_t CItemPerception_IsType10_004A69A0(CItemPerception* self);
// @abi 0x004A6990 eax(ecx)
extern "C" int32_t CItemPerception_IsType32_004A6990(CItemPerception* self);
// @abi 0x00421A6F eax(ecx)
extern "C" void* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004A6E40 eax(ecx)
extern "C" void* CRelativePerception_t_CRelativePerception_004A6E40(CRelativePerception_t* self);
// @abi 0x004A7510 void(ecx)
extern "C" void CRelativePerception_t_Update_004A7510(CRelativePerception_t* self);
// @abi 0x00420370 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
// @abi 0x0048DC10 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t state);
// @abi 0x0048F5D0 eax(ecx,s0)
extern "C" int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t state);

// @abi 0x00569A90 eax(ecx)
extern "C" void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
extern "C" void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// Negative values name a preset length (00569AE0).
// @abi 0x00569B70 eax(s0)
extern "C" int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t preset);

// ---- Helpers ----

// Where the ped stands (in its clump's frame), or null without a ped.
static const uint8_t* PedPosition(const CAutoPed* ped)
{
    return ped ? AT(uint8_t*, ped->clump, 0) + 0x70 : nullptr;
}

// Builds a perception of the item the ped has in hand. False when the hand is empty.
static bool PerceiveItemInHand(ItemPerceptionLocal* perception, CAutoPed* ped)
{
    perception->item.vtable = (void**)vt_CItemPerception_0063BDD0;
    perception->gun.vtable = (void**)vt_CGunPerception_0063BDC8;
    CGunPerception_Clear_004A6330(&perception->gun);
    CItemPerception_Clear_004A6950(&perception->item);

    void* item = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
    if (!item) {
        return false;
    }
    CItemPerception_SetItem_007D0960(&perception->item, item);
    return true;
}

// ---- Angles ----

// The angle in degrees between two unit vectors.
// @fn 0x00422760 st0(ecx,s0)
extern "C" float AngleBetweenVectorsDeg_00422760(const Vec3* a, const Vec3* b)
{
    float cosine = Vec3_Dot_0060D8E0(a, b);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    return (float)((double)ACos_004226E0(cosine) * 180.0 / 3.1415927410125732);
}

// The signed angle, in degrees, from the direction this entity faces to the direction of another one.
// @fn 0x004229C0 st0(ecx,s0)
extern "C" float AIEntity_t_GetAngleToEntity_004229C0(AIEntity_t* self, int32_t otherId)
{
    CRelativePerception_t relative;
    CRelativePerception_t_CRelativePerception_004A6E40(&relative);
    relative.ped = g_AiPeds_006E5A70[self->id];
    relative.target = g_AiPeds_006E5A70[otherId];
    CRelativePerception_t_Update_004A7510(&relative);
    return relative.angleFromTarget;  // +14, which 004A6EA0 measures from the heading of `ped`
}

// True when the other entity is within 15 degrees of straight ahead.
// @fn 0x00423220 eax(ecx,s0)
extern "C" int32_t AIEntity_t_IsFacingEntity_00423220(AIEntity_t* self, int32_t otherId)
{
    float angle = AIEntity_t_GetAngleToEntity_004229C0(self, otherId);
    if (angle < 0.0f) {
        angle = -angle;
    }
    return angle <= 15.0f;
}

// Turns the ped to a direction. With onlyWhenIdle it does nothing unless the entity is idle.
// @fn 0x00422B80 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetHeading_00422B80(AIEntity_t* self, const void* direction, int32_t onlyWhenIdle)
{
    if (onlyWhenIdle && !AIEntity_t_IsInIdleState_00421150(self)) {
        return;
    }
    if (self->entityInterface) {
        CallThis<void>(VFUNC(self->entityInterface, 0x70), self->entityInterface, direction);
    }
}

// Turns the ped towards another AI entity.
// @fn 0x00422BB0 void(ecx,s0)
extern "C" void AIEntity_t_FaceEntity_00422BB0(AIEntity_t* self, int32_t otherId)
{
    AIEntity_t* other = g_AiEntities_006E5B74[otherId];
    if (!other) {
        return;
    }
    const uint8_t* otherPosition = PedPosition(g_AiPeds_006E5A70[other->id]);
    const uint8_t* ownPosition = PedPosition(g_AiPeds_006E5A70[self->id]);

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, otherPosition, ownPosition);
    AIEntity_t_SetHeading_00422B80(self, &direction, 0);
}

// True when the ped has flag 10 and the other entity is within its view distance.
// The other entity must exist; it is not checked.
// @fn 0x00422DC0 eax(ecx,s0)
extern "C" int32_t AIEntity_t_IsEntityInViewDistance_00422DC0(AIEntity_t* self, int32_t otherId)
{
    if (!AIEntity_t_HasPedFlag10_004205B0(self)) {
        return 0;
    }
    const uint8_t* ownPosition = PedPosition(g_AiPeds_006E5A70[self->id]);
    const uint8_t* otherPosition = PedPosition(g_AiPeds_006E5A70[g_AiEntities_006E5B74[otherId]->id]);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, otherPosition, ownPosition);
    float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
    return self->viewDistanceSq >= distanceSq;
}

// ---- Start-up and shutdown ----

// Frees everything the entity owns, gives its id back and marks it unused.
// @fn 0x004227D0 void(ecx)
extern "C" void AIEntity_t_Shutdown_004227D0(AIEntity_t* self)
{
    self->shuttingDown = 1;
    AIEntity_t_SetWeaponDrawn_00420510(self, 0);
    AIEntity_t_ShutdownInterface_00421700(self);

    uint8_t remaining = self->speechRequestCount;
    if (remaining > 0) {
        for (uint8_t slot = 0; slot < SPEECH_REQUEST_SLOTS; slot++) {
            AISpeechRequest_t* request = self->speechRequests[slot];
            if (!request) {
                continue;
            }
            AIEntity_t_CancelSpeechRequestById_004207A0(self, aGEN_Array_IsAllocated_0056A9C0(request));
            AIEntity_t_DeleteSpeechRequest_007AD350(self, slot);
            if (--remaining == 0) {
                break;
            }
        }
    }

    AIEntity_t_DeleteModules_007AD230(self);
    AIEntity_t_DeleteIdleModule_00440840(self);
    cAI_IdentifierManager_t_FreeIdentifier_007B1E70(g_AiIdentifierManager_006E5968, self->id);
    self->id = 0;
    self->shuttingDown = 0;
    self->active = 0;
}

// Shuts the entity down if it is in use (its destructor).
// @fn 0x004248D0 void(ecx)
extern "C" void AIEntity_t_Destroy_004248D0(AIEntity_t* self)
{
    if (self->active) {
        AIEntity_t_Shutdown_004227D0(self);
    }
}

// Sets the entity up for a hunter: id, game interface and AI modules. Without a ped only the id
// is asked for.
// @fn 0x004248E0 void(ecx,s0)
extern "C" void AIEntity_t_Init_004248E0(AIEntity_t* self, CAutoPed* ped)
{
    AIEntity_t_Reset_00423770(self);
    self->id = cAI_IdentifierManager_t_RegisterEntity_00435A80(g_AiIdentifierManager_006E5968, ped, self);
    if (ped) {
        aAI_EntityInterface* entityInterface = cAI_EntityGame_Create_0041C280();
        self->entityInterface = entityInterface;
        CallThis<void>(VFUNC(entityInterface, 0x08), entityInterface, ped);
    }
    self->active = 1;
    if (ped) {
        AIEntity_t_CreatePerform_0045F1C0(self);
        AIEntity_t_CreateSenses_0042D0E0(self);
        AIEntity_t_CreateIdleModule_007AD520(self);
    }
}

// Sets the entity up for the player, who has an id and an interface but no AI modules.
// @fn 0x00424940 void(ecx,s0)
extern "C" void AIEntity_t_InitPlayer_00424940(AIEntity_t* self, CAutoPed* ped)
{
    AIEntity_t_Reset_00423770(self);
    self->id = cAI_IdentifierManager_t_RegisterPlayer_00463DF0(g_AiIdentifierManager_006E5968, ped, self);
    aAI_EntityInterface* entityInterface = cAI_EntityPlayer_Create_0041C2A0();
    self->entityInterface = entityInterface;
    CallThis<void>(VFUNC(entityInterface, 0x04), entityInterface, ped);
    self->active = 1;
}

// Activates the entity and keeps it active wherever the player is.
// @fn 0x00404480 void(ecx)
extern "C" void AIEntity_t_ForceActivate_00404480(AIEntity_t* self)
{
    if (!self->isActivated) {
        AIEntity_t_Activate_00421DD0(self);
    }
    self->forcedActive = 1;
}

// ---- Leaders and packs ----

// Makes the entity a leader: gives it a pack and a leader memory.
// @fn 0x004549D0 void(ecx)
extern "C" void AIEntity_t_MakeLeader_004549D0(AIEntity_t* self)
{
    self->pack = AIEntity_t_NewPack_007AD1F0(self);
    cAI_LeaderMemoryManager_t_AddLeader_00468D60(g_AiLeaderMemoryManager_006E6D80, self->id);
}

// Sets who leads the entity. An entity that is not activated is reported as unavailable.
// @fn 0x007AD720 void(ecx,s0)
extern "C" void AIEntity_t_SetLeader_007AD720(AIEntity_t* self, int32_t leaderId)
{
    self->leaderId = leaderId;
    if (self->isActivated) {
        return;
    }
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (leader) {
        AIEntity_t_SetMemberAvailable_00420C40(leader, self->id, 0);
    }
}

// Puts another entity under this leader, in the given subpack.
// @fn 0x007AE2C0 void(ecx,s0,s1)
extern "C" void AIEntity_t_AddSubordinate_007AE2C0(AIEntity_t* self, int32_t memberId, int32_t subpack)
{
    cAI_LeaderMemoryManager_t_SetEntityLeader_004086A0(g_AiLeaderMemoryManager_006E6D80, self->id, memberId);
    cAI_Pack_AddMember_007CB040(self->pack, memberId, subpack);
    AIEntity_t_SetLeader_007AD720(g_AiEntities_006E5B74[memberId], self->id);
}

// Takes an entity out of this leader's pack; it forgets its leader and what it sensed.
// @fn 0x004234A0 void(ecx,s0)
extern "C" void AIEntity_t_RemoveSubordinate_004234A0(AIEntity_t* self, int32_t memberId)
{
    cAI_Pack_RemoveMember_00489E30(self->pack, memberId);

    AIEntity_t* member = g_AiEntities_006E5B74[memberId];
    if (member) {
        int32_t leaderId = member->leaderId;
        AIEntity_t_ClearLeader_00420460(member);
        AIEntity_t_ResetSenses_00420D10(member);
        cAI_LeaderMemoryManager_t_ClearEntityLeader_00434940(g_AiLeaderMemoryManager_006E6D80, leaderId, memberId);
    }
}

// Empties this leader's pack.
// @fn 0x00424B80 void(ecx)
extern "C" void AIEntity_t_ReleaseAllSubordinates_00424B80(AIEntity_t* self)
{
    int32_t memberIds[MAX_PACK_MEMBERS];
    uint8_t count = cAI_Pack_GetMemberIds_00467E90(self->pack, memberIds);
    for (uint32_t i = 0; i < count; i++) {
        AIEntity_t_RemoveSubordinate_004234A0(self, memberIds[i]);
    }
}

// ---- What the ped holds ----

// True when the ped's hand is empty or holds a melee weapon of kind 0x10.
// @fn 0x007AD770 eax(ecx)
extern "C" int32_t AIEntity_t_IsUnarmedOrHoldingType10_007AD770(AIEntity_t* self)
{
    ItemPerceptionLocal perception;
    if (!PerceiveItemInHand(&perception, g_AiPeds_006E5A70[self->id])) {
        return 1;
    }
    if (AT(uint8_t, &perception.item.flags, 0) & ITEM_IS_MELEE) {
        return CItemPerception_IsType10_004A69A0(&perception.item);
    }
    return 0;
}

// True when the ped holds a gun of kind 0x32.
// @fn 0x007AD840 eax(ecx)
extern "C" int32_t AIEntity_t_IsHoldingWeaponKind32_007AD840(AIEntity_t* self)
{
    ItemPerceptionLocal perception;
    if (!PerceiveItemInHand(&perception, g_AiPeds_006E5A70[self->id])) {
        return 0;
    }
    if (AT(uint8_t, &perception.item.flags, 0) & ITEM_IS_GUN) {
        return CItemPerception_IsType32_004A6990(&perception.item);
    }
    return 0;
}

// ---- Speech ----

// Stops a task. If it belonged to a waiting speech request that has no other task left, the
// request goes too.
// @fn 0x007AD8F0 void(ecx,s0,s1)
extern "C" void AIEntity_t_AbortTask_007AD8F0(AIEntity_t* self, word_t taskId, int32_t entityId)
{
    uint8_t slot = AIEntity_t_FindSpeechRequestByTask_007AD4A0(self, taskId);
    if (slot == NO_SPEECH_REQUEST) {
        AIEntity_t_CancelTaskById_00420710(self, taskId, entityId);
        return;
    }
    AISpeechRequest_t* request = self->speechRequests[slot];
    if (!AISpeechRequest_t_HasTasks_00425F90(request)) {
        AIEntity_t_CancelSpeechRequestById_004207A0(self, aGEN_Array_IsAllocated_0056A9C0(request));
        AIEntity_t_DeleteSpeechRequest_007AD350(self, slot);
    }
}

// True when the entity is the speaker of one of the four lines of speech being played.
// @fn 0x00422C64 eax(s0)
extern "C" int32_t IsEntitySpeaking_00422C64(int32_t entityId)
{
    if (entityId == 0) {
        return 0;
    }
    for (uint8_t i = 0; i < SPEECH_SLOTS; i++) {
        if (g_AiSpeechSlots_006E7A60[i].entityId == entityId) {
            return 1;
        }
    }
    return 0;
}

// Deletes the speech request with this id and reports its unique id, if any, as finished.
// @fn 0x00422D30 void(ecx,s0)
extern "C" void AIEntity_t_RemoveSpeechRequestByIdAlways_00422D30(AIEntity_t* self, word_t requestId)
{
    uint8_t checked = 0;
    for (uint8_t slot = 0; slot < SPEECH_REQUEST_SLOTS; slot++) {
        AISpeechRequest_t* request = self->speechRequests[slot];
        if (!request) {
            continue;
        }
        if (aGEN_Array_IsAllocated_0056A9C0(request) == requestId) {
            word_t uniqueId = AISpeechRequest_t_TakeUniqueId_00425FB0(request);
            if (uniqueId) {
                cAI_UniqueIdManager_t_ReportFinished_0045F600(g_AiUniqueIdManager_006E7250, uniqueId);
            }
            AIEntity_t_DeleteSpeechRequest_007AD350(self, slot);
            return;
        }
        if (++checked == self->speechRequestCount) {
            return;
        }
    }
}

// Allows or forbids one type of speech.
// @fn 0x007ADF00 void(ecx,s0,s1)
extern "C" void AIEntity_t_SetSpeechTypeEnabled_007ADF00(AIEntity_t* self, int32_t speechType, int32_t enabled)
{
    uint32_t mask = SpeechTypeToMask_00421F90(speechType);
    if (enabled) {
        self->speechTypeMask |= mask;
    } else {
        self->speechTypeMask &= ALL_SPEECH_TYPES - mask;
    }
}

// Says a line of the given type.
// @fn 0x0043F980 void(ecx,s0,s1)
extern "C" void AIEntity_t_PlaySpeech_0043F980(AIEntity_t* self, int32_t speechType, int32_t priority)
{
    if (!self->perform) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    int32_t id = self->id;
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, id, priority);
    CEScriptManager_SetOnHunterIdle_005DF380(request, speechType);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[id], request, 1);
}

// Says one of the level's specific lines.
// @fn 0x0046CE90 void(ecx,s0)
extern "C" void AIEntity_t_PlaySpecificSpeech_0046CE90(AIEntity_t* self, int32_t index)
{
    if (!self->perform) {
        return;
    }
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    int32_t id = self->id;
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, id, 0x0C);
    CEScriptManager_SetOnHunterIdle_005DF380(request, index + SPEECH_TYPE_SPECIFIC_0);
    AIEntity_t_QueueSpeechRequest_007ADFA0(g_AiEntities_006E5B74[id], request, 1);
}

// Queues a request with parameters at priority 0B. Returns the unique id to follow it by.
// @fn 0x007AE480 eax(ecx,s0,s1)
extern "C" word_t AIEntity_t_SaySpeechWithParams0B_007AE480(AIEntity_t* self, int32_t speakerId, word_t params)
{
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, speakerId, 0x0B);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    word_t uniqueId = cAI_UniqueIdManager_t_NewId_004351A0(g_AiUniqueIdManager_006E7250);
    CEScriptManager_SetOnStartStunned_005DF390(request, uniqueId);
    AIEntity_t_QueueSpeechRequest_007ADFA0(self, request, 0);
    return uniqueId;
}

// Queues a request with parameters at priority 0E.
// @fn 0x007AE550 void(ecx,s0,s1)
extern "C" void AIEntity_t_SaySpeechWithParams0E_007AE550(AIEntity_t* self, int32_t speakerId, word_t params)
{
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, speakerId, 0x0E);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    AIEntity_t_QueueSpeechRequest_007ADFA0(self, request, 0);
}

// Queues a request with parameters at priority 6.
// @fn 0x007AE5D0 void(ecx,s0,s1)
extern "C" void AIEntity_t_SaySpeechWithParams06_007AE5D0(AIEntity_t* self, int32_t speakerId, word_t params)
{
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, speakerId, 6);
    CEScriptManager_SetOnHunterIdle_005DF380(request, 0);
    AISpeechRequest_t_SetParams_00426020(request, params);
    AIEntity_t_QueueSpeechRequest_007ADFA0(self, request, 0);
}

// Queues a request with parameters and a speech type at priority 0A.
// @fn 0x004218F0 void(ecx,s0,s1,s2)
extern "C" void AIEntity_t_SaySpeechWithParams0A_004218F0(AIEntity_t* self, int32_t speakerId, word_t params, int32_t speechType)
{
    AISpeechRequest_t* request = AllocSpeechRequest_004902B0();
    AISpeechRequest_t_SetSpeakerAndPriority_00425F20(request, speakerId, 0x0A);
    CEScriptManager_SetOnHunterIdle_005DF380(request, speechType);
    AISpeechRequest_t_SetParams_00426020(request, params);
    AIEntity_t_QueueSpeechRequest_007ADFA0(self, request, 0);
}

// ---- Reactions ----

// A dart hit the ped: ends a running reaction and blocks new ones. The player and pack leaders
// without a leader of their own are left alone.
// @fn 0x00423110 void(ecx)
extern "C" void AIEntity_t_OnTranquilised_00423110(AIEntity_t* self)
{
    if (self->id && IsPlayerIdentifier_0040FAA2(self->id)) {
        return;
    }
    if (self->pack && !self->leaderId) {
        return;
    }
    self->tranqReactionBlocked = 1;
    if (self->surpriseActive) {
        AIEntity_t_EndTranqReaction_00421B00(self);
    }
}

// Tells the entity that an execution starts or ends. At the end a victim that is still there
// starts its timer for reacting to enemies.
// @fn 0x00492462 void(ecx,s0)
extern "C" void AIEntity_t_SetExecutionActive_00492462(AIEntity_t* self, int32_t active)
{
    self->executionActive = active;
    if (active) {
        return;
    }
    if (self->beingExecuted) {
        AIEntity_t_StartEnemyReactTimer_004923E0(self);
    }
    self->beingExecuted = 0;
}

// Silences the entity if it is being executed. Returns whether it was.
// @fn 0x00423190 eax(ecx)
extern "C" int32_t AIEntity_t_StopIfBeingExecuted_00423190(AIEntity_t* self)
{
    if (!self->beingExecuted) {
        return 0;
    }
    AIEntity_t_StopAllPerforming_00420990(self);
    self->scriptedCountdown = 0;
    return 1;
}

// Asks for a reaction to another entity, or only raises the flag at +1F4 when the frame stored
// at +260 is less than five frames old.
// @fn 0x007ADF50 void(ecx,s0)
extern "C" void AIEntity_t_RequestReaction_007ADF50(AIEntity_t* self, int32_t targetId)
{
    if (AIEntity_t_IsWithinFiveFrames_00420A60(self)) {
        Sub_00420900(self);
        return;
    }
    AT(int32_t, self, 0x1F0) = 1;
    self->reactionTargetId = targetId;
}

// ---- Visible enemies ----

// @fn 0x00421F30 eax(ecx,s0)
extern "C" int32_t AIEntity_t_IsEnemyVisible_00421F30(AIEntity_t* self, int32_t enemyId)
{
    if (self->visibleEnemyCount == 0 || enemyId == 0) {
        return 0;
    }
    for (uint8_t i = 0; i != self->visibleEnemyCount; i++) {
        if (self->visibleEnemyIds[i] == enemyId) {
            return 1;
        }
    }
    return 0;
}

// Adds an enemy to the visible ones, unless it is there already or the list is full.
// @fn 0x007AE660 void(ecx,s0)
extern "C" void AIEntity_t_AddVisibleEnemy_007AE660(AIEntity_t* self, int32_t enemyId)
{
    if (AIEntity_t_IsEnemyVisible_00421F30(self, enemyId)) {
        return;
    }
    if (self->visibleEnemyCount != MAX_VISIBLE_ENEMIES) {
        self->visibleEnemyIds[self->visibleEnemyCount] = enemyId;
        self->visibleEnemyCount++;
    }
}

// Takes an enemy out of the visible ones and closes the gap.
// @fn 0x007AE6A0 void(ecx,s0)
extern "C" void AIEntity_t_RemoveVisibleEnemy_007AE6A0(AIEntity_t* self, int32_t enemyId)
{
    if (!AIEntity_t_IsEnemyVisible_00421F30(self, enemyId)) {
        return;
    }
    uint8_t to = 0;
    while (self->visibleEnemyIds[to] != enemyId) {
        to++;
    }
    for (uint8_t from = to + 1; from < self->visibleEnemyCount; from++) {
        self->visibleEnemyIds[to] = self->visibleEnemyIds[from];
        to++;
    }
    self->visibleEnemyIds[to] = 0;
    self->visibleEnemyCount--;
}

// ---- Animation and pose ----

// Stops a scripted animation, looked up first among the action and then the torso animations.
// @fn 0x007AE230 void(ecx,s0)
extern "C" void AIEntity_t_StopAnimByName_007AE230(AIEntity_t* self, const char* name)
{
    int32_t isActionAnim = 1;
    int32_t anim = FindActionAnimByName_00417A00(self, name);
    if (anim < 0) {
        isActionAnim = 0;
        anim = FindTatAnimByName_00452DF0(self, name);
        if (anim < 0) {
            return;
        }
    }
    cAI_PerformManager_t_CancelScriptAnim_007B8890(self->perform, isActionAnim, anim);
}

// Makes the entity look at another one; id 0 stops it.
// @fn 0x004D0290 void(ecx,s0)
extern "C" void AIEntity_t_SetLookAt_004D0290(AIEntity_t* self, int32_t targetId)
{
    if (targetId == 0) {
        AIEntity_t_StopLookAt_004225A0(self);
        return;
    }
    if (self->lookAtActive) {
        if (self->lookAtId == targetId) {
            return;
        }
        AIEntity_t_StopLookAt_004225A0(self);
    }
    self->lookAtActive = 1;
    self->lookAtId = targetId;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->lookAtTimer = cGEN_Timer_t_GetTimeFromNow_00569B70(-3);
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Starts the idle aiming animation when the body allows it, and drops the aiming flags when the
// entity has something better to do.
// @fn 0x00423B30 void(ecx)
extern "C" void AIEntity_t_UpdateIdleAim_00423B30(AIEntity_t* self)
{
    if (!self->allowIdleAim) {
        return;
    }
    int32_t bodyAllowsAim = 0;
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (ped && ped->m_pBodyAnim) {
        bodyAllowsAim = CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(ped->m_pBodyAnim);
    }

    if (self->idleAimPlaying) {
        if (bodyAllowsAim && !AIEntity_t_IsInAlertState3_00421170(self) && !self->aimAnimActive) {
            return;
        }
        self->idleAimPlaying = 0;

        ped = g_AiPeds_006E5A70[self->id];
        if (ped && !AT(int32_t, self, 0x120) && !self->aimAnimActive) {
            if (!(ped->autoPedFlags & PED_FLAG_1000)) {
                ped->autoPedFlags &= ~PED_FLAG_10;
            }
            ped->autoPedFlags &= ~PED_FLAG_20;
        }
        return;
    }

    if (!self->idleAimBlocked && bodyAllowsAim && !AIEntity_t_IsInAlertState3_00421170(self) &&
        !self->aimAnimActive && !AT(int32_t, self, 0x120)) {
        self->idleAimPlaying = AIEntity_t_PlayAimVariantAnim_00421C50(self);
    }
}

// Puts the ped into a standing pose under AI control when a script, a combat ban or a surprise
// asks for it and it is not there yet.
// @fn 0x00423BD0 void(ecx)
extern "C" void AIEntity_t_UpdateWeaponPose_00423BD0(AIEntity_t* self)
{
    if (!self->idleScriptedWeapon && self->allowCombat && !self->surpriseActive) {
        return;
    }
    CAutoPed* ped = g_AiPeds_006E5A70[self->id];
    if (!ped || (ped->autoPedFlags & PED_SCRIPTED)) {
        return;
    }
    AIEntity_t_EndPedGrapple_007AD5D0(self);
    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = 0;

    bool keepsPose = self->surpriseActive && (AT(uint8_t, ped->perception, 0) & 0x40);
    if (!keepsPose && !self->tranqReactionBlocked) {
        CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, 2);
    }
    CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 0);
    ped->autoPedFlags |= PED_SCRIPTED | PED_FLAG_10;
}

// ---- Other ----

// The word at +1C8 of an object, or 0 without one. Nothing calls it; the class is not known (?).
// @fn 0x004242B3 eax(s0)
extern "C" word_t GetWord1C8_004242B3(const void* object)
{
    return object ? AT(uint32_t, object, 0x1C8) : 0;
}
