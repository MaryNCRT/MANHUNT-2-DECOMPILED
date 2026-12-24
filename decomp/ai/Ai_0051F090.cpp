// CAutoPed: starting its acts, scripted animations and target upkeep. CHunter and CLeader: burnt
// head, combat turns, environmental executions, spawning and destruction.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CLeader.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

extern "C" {
extern uint8_t vt_CHunter_0065F5AC[];
extern uint8_t vt_CLeader_0065BCF4[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern uint8_t g_AiManager_006E5F78[];
extern void* g_PlayerEntity_0075752C;
extern CPlayer* g_Player_00789490;
extern PtrList_t g_Hunters_00758834;
extern CHunter* g_TurnShooter_00758820;  // hunter whose turn it is to shoot
extern PtrList_t g_EnvironmentalExecutions_00759304;

void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
word_t CAutoPed_StopAct_0051CD20(void* self);
void CAutoPed_StartAct1B_0051CD60(void* self);
void CAutoPed_PlayScriptedAnimHunter_0051F700(CAutoPed* self, word_t arg, float time, int32_t animIndex);
void CAutoPed_PlayScriptedAnimPlayer_0051DA70(CAutoPed* self, word_t arg, float time, int32_t animIndex);
int32_t CAutoPed_HasChangedNavRoom_0051E660(CAutoPed* self);
word_t CAutoPed_GetActGunCoverCombat_0051D410(CAutoPed* self);
word_t CAutoPed_GetMeleeCombatAct_0051D3F0(CAutoPed* self);
void CAutoPed_Spawn_0051F510(CAutoPed* self, const Matrix* matrix);
void CAutoPed_Dtor_0051EB10(CAutoPed* self);

void CPedActController_StartCoverSeek_00474770(void* self, CAutoPed* target, int32_t mode, int32_t arg);
void CPedActController_StartCoverExit_004747C0(void* self, CNavPoint* threat, CNavPoint* point, int32_t mode, word_t arg);
void CPedActController_StartHide_00474810(void* self, CAutoPed* target);
void CPedActController_StartMeleeCombat_00474540(void* self, CAutoPed* target, int32_t attack);
void CPedActController_StartGunCoverCombat_004745B0(void* self, CAutoPed* target, int32_t mode);
void CPedActController_StartGunCombatAtNode_00474630(void* self, CAutoPed* target, void* node, float maxDistance);
void CPedActController_StartGunCombatAtPed_004746D0(void* self, CAutoPed* target, void* ped, float maxDistance);
int32_t CPedActGunCoverCombat_CanBeInterrupted_007CD240(void* self);
void CPedActGunCoverCombat_ForcePeek_00484060(CPedActGunCoverCombat* self);

void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t flag, int32_t on);
void CPed_SetHead_004F7B80(CPed* self, const char* headName, bool arg);
void CPed_Render_004FCA60(CPed* self);
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
void CPed_Die_005049E0(void* self, bool tryEvent55);
int32_t CPedBodyAnim_t_FindAnimIndexByName_004AE400(void* self, const char* name);
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
void CPedSpace_RemoveDeletedEntities_004A6190(void* self);
void ColResult_t_Reset_00414C80(ColResult_t* self);
void CNavigation_CalculatePath_0049AC40(void* self);

word_t CHunter_IsInactive_005212D0(CHunter* self);
void CHunter_ClearLeader_005206A0(CHunter* self);
void CheckAutoSetupHunter_0043ABA3(void* hunter, word_t classFlags);
void AimAtTarget_005218B0(CHunter* hunter);
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self);
bool Cylinder_ContainsPoint_00584330(void* self, const float* point);

void cAI_Manager_t_OnEntityRemoved_004C69E0(void* self, void* entity);
void cAI_Manager_t_RemoveEntityIfSet_0042E080(void* self, void* entity);
void OnKill_005B3820();
void AddViolence_005B3890(int32_t amount);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
void* FindTypeData_00410435(const char* name);
void* CreateEntity_004E12A0(void* typeData);

void ReleaseModels_004E9080();
void* TextureDictionary_t_FindInCurrent_005CA6A0(const char* name);
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(void* clump);
Material_t* MaterialList_t_GetMaterial_005C2E30(void* self, uint32_t index);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

float RandomFloatInRange_0057DC70(float low, float high);
void Matrix_Assign_0057E6F0(void* self, const void* other);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, void* node);
void PtrList_t_Clear_00605A80(void* self);
void Mem_Free_00580EF0(void* memory);

void CAutoPed_ResetTargetAndAct_0051F4C0(CAutoPed* self);
int32_t CHunter_IsAnimLockActive_00521820(CHunter* self);
bool CHunter_CanUseEnvExecution_005212F0(CHunter* self);
void CHunter_AttachSensesToHead_00521B00(CHunter* self);
void CHunter_FindNearbyEnvExecution_005227B0(CHunter* self);
void CHunter_Dtor_00522A00(CHunter* self);
}
// @abi 0x0051EC10 void(ecx,s0)
// @abi 0x0051CD20 eax(ecx)
// @abi 0x0051CD60 void(ecx)
// @abi 0x0051F700 void(ecx,s0,s1,s2)
// @abi 0x0051DA70 void(ecx,s0,s1,s2)
// @abi 0x0051E660 eax(ecx)
// @abi 0x0051D410 eax(ecx)
// @abi 0x0051D3F0 eax(ecx)
// @abi 0x0051F510 void(ecx,s0)
// @abi 0x0051EB10 void(ecx)
// @abi 0x00474770 void(ecx,s0,s1,s2)
// @abi 0x004747C0 void(ecx,s0,s1,s2,s3)
// @abi 0x00474810 void(ecx,s0)
// @abi 0x00474540 void(ecx,s0,s1)
// @abi 0x004745B0 void(ecx,s0,s1)
// @abi 0x00474630 void(ecx,s0,s1,s2)
// @abi 0x004746D0 void(ecx,s0,s1,s2)
// @abi 0x007CD240 eax(ecx)
// @abi 0x00484060 void(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004F7B80 void(ecx,s0,s1:b)
// @abi 0x004FCA60 void(ecx)
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x005049E0 void(ecx,s0:b)
// @abi 0x004AE400 eax(ecx,s0)
// @abi 0x0048BEC0 eax(ecx)
// @abi 0x004A6190 void(ecx)
// @abi 0x00414C80 void(ecx)
// @abi 0x0049AC40 void(ecx)
// @abi 0x005212D0 eax(ecx)
// @abi 0x005206A0 void(ecx)
// @abi 0x0043ABA3 void(s0,s1)
// @abi 0x005218B0 void(s0)
// @abi 0x005981B0 eax(ecx)
// @abi 0x005981A0 eax(ecx)
// @abi 0x00584330 al(ecx,s0)
// @abi 0x004C69E0 void(ecx,s0)
// @abi 0x0042E080 void(ecx,s0)
// @abi 0x005B3820 void()
// @abi 0x005B3890 void(s0)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00410435 eax(s0)
// @abi 0x004E12A0 eax(s0)
// @abi 0x004E9080 void()
// @abi 0x005CA6A0 eax(s0)
// @abi 0x005BBFE0 eax(ecx)
// @abi 0x005C2E30 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00580EF0 void(s0)

// Values of CAutoPed::actState.
enum {
    ACT_MELEE_ATTACK = 0x0F,
    ACT_MELEE_DEFEND = 0x10,
    ACT_GUN_COMBAT_1 = 0x12,
    ACT_GUN_COMBAT_0 = 0x13,
    ACT_GUN_COVER = 0x14,
    ACT_COVER_SEEK = 0x17,
    ACT_COVER_EXIT = 0x18,
    ACT_HIDE = 0x19,
    ACT_DEAD = 0x1B,
};

enum {
    ENTITY_FLAGS_REMOVED = 6,       // bits 2 and 4
    ENTITY_FLAG_INACTIVE = 0x800,   // the flag CHunter_IsInactive tests; no new acts while set
    CLASS_HUNTER = 0x1F,
    CLASS_PLAYER = 0x20F,
};

// ---- Starting acts ----

static bool ActsBlocked(const CAutoPed* self)
{
    return (self->flags & ENTITY_FLAG_INACTIVE) != 0;
}

static void SetNavigationActStarted(CAutoPed* self)
{
    AT(int32_t, self->navigation, 0x2F8) = 1;
}

// What every start of an act on a target does before it hands over to the act controller.
static void BeginAct(CAutoPed* self, int32_t state, CAutoPed* target)
{
    self->actState = state;
    CAutoPed_SetTarget_0051EC10(self, target);
    SetNavigationActStarted(self);
}

// Starts looking for cover from the target, mode 1.
// @fn 0x0051F090 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActCoverSeek1_0051F090(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_COVER_SEEK, target);
    CPedActController_StartCoverSeek_00474770(self->actController, target, 1, 0);
    return 1;
}

// Starts looking for cover from the target, mode 2.
// @fn 0x0051F0F0 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActCoverSeek2_0051F0F0(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_COVER_SEEK, target);
    CPedActController_StartCoverSeek_00474770(self->actController, target, 2, 0);
    return 1;
}

// Starts leaving cover. The threat becomes the target when it is a ped.
// @fn 0x0051F150 eax(ecx,s0,s1,s2)
extern "C" int32_t CAutoPed_StartActCoverExit_0051F150(CAutoPed* self, CNavPoint* threat, CNavPoint* point, word_t arg)
{
    self->actState = ACT_COVER_EXIT;
    if (threat->type == 0) {
        CAutoPed_SetTarget_0051EC10(self, (CAutoPed*)threat->reference);
    }
    SetNavigationActStarted(self);
    CPedActController_StartCoverExit_004747C0(self->actController, threat, point, arg == 0 ? 2 : 3, arg);
    return 1;
}

// Starts hiding from the target.
// @fn 0x0051F1C0 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActHide_0051F1C0(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_HIDE, target);
    CPedActController_StartHide_00474810(self->actController, target);
    return 1;
}

// Starts attacking the target hand to hand, unless that is already going on.
// @fn 0x0051F210 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActMeleeAttack_0051F210(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    if (self->actState != ACT_MELEE_ATTACK || self->target != target) {
        BeginAct(self, ACT_MELEE_ATTACK, target);
        CPedActController_StartMeleeCombat_00474540(self->actController, self->target, 1);
    }
    return 1;
}

// Starts defending against the target hand to hand.
// @fn 0x0051F280 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActMeleeDefend_0051F280(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_MELEE_DEFEND, target);
    CPedActController_StartMeleeCombat_00474540(self->actController, self->target, 0);
    return 1;
}

// Starts gun combat with the target, mode 0.
// @fn 0x0051F340 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActGunCombat0_0051F340(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_GUN_COMBAT_0, target);
    CPedActController_StartGunCoverCombat_004745B0(self->actController, self->target, 0);
    return 1;
}

// Starts gun combat with the target, mode 1.
// @fn 0x0051F3A0 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActGunCombat1_0051F3A0(CAutoPed* self, CAutoPed* target)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_GUN_COMBAT_1, target);
    CPedActController_StartGunCoverCombat_004745B0(self->actController, self->target, 1);
    return 1;
}

// Starts gun combat with the target around a navigation node.
// @fn 0x0051F400 eax(ecx,s0,s1,s2)
extern "C" int32_t CAutoPed_StartActGunCoverCombatA_0051F400(CAutoPed* self, CAutoPed* target, void* node, float maxDistance)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_GUN_COVER, target);
    CPedActController_StartGunCombatAtNode_00474630(self->actController, self->target, node, maxDistance);
    return 1;
}

// Starts gun combat with the target around a ped.
// @fn 0x0051F460 eax(ecx,s0,s1,s2)
extern "C" int32_t CAutoPed_StartActGunCoverCombatB_0051F460(CAutoPed* self, CAutoPed* target, void* ped, float maxDistance)
{
    if (ActsBlocked(self)) {
        return 0;
    }
    BeginAct(self, ACT_GUN_COVER, target);
    CPedActController_StartGunCombatAtPed_004746D0(self->actController, self->target, ped, maxDistance);
    return 1;
}

// ---- CAutoPed: target, scripted animations, death ----

// Forgets the target, stops the current act and lets the AI run again.
// @fn 0x0051F4C0 void(ecx)
extern "C" void CAutoPed_ResetTargetAndAct_0051F4C0(CAutoPed* self)
{
    AT(int32_t, self->navigation, 0x438) = 0;
    ((CNavTactics*)self->navigation)->avoidanceState = 0;
    self->autoPedFlags |= 1;
    CAutoPed_SetTarget_0051EC10(self, nullptr);
    CAutoPed_StopAct_0051CD20(self);
    CPed_SetPedFlag_004F95C0(self, 0x4000, 1);
}

// Drops references to entities that are about to be deleted: nearby peds, the player's target
// and the entity the aim line hit.
// @fn 0x0051F620 void(ecx)
extern "C" void CAutoPed_UpdateTargetAfterDeletes_0051F620(CAutoPed* self)
{
    if (self->pedSpace) {
        CPedSpace_RemoveDeletedEntities_004A6190(self->pedSpace);
    }
    if ((self->classFlags & CLASS_PLAYER) == CLASS_PLAYER && self->target &&
        (self->target->flags & ENTITY_FLAGS_REMOVED) != 0) {
        CAutoPed_SetTarget_0051EC10(self, nullptr);
    }

    ColResult_t* aimHit = &AT(ColResult_t, self->m_pAim, 0x168);
    if (aimHit->hitShape && aimHit->hitKind == 8 && (aimHit->entity->flags & ENTITY_FLAGS_REMOVED) != 0) {
        ColResult_t_Reset_00414C80(aimHit);
    }
}

// Animation callback: a hunter's scripted animation is over, the AI takes the ped back.
// @fn 0x0051F690 void(s0,s1)
extern "C" void CAutoPed_OnScriptedAnimEndHunter_0051F690(void* /*association*/, CAutoPed* ped)
{
    ped->autoPedFlags &= ~0x1000u;
    // The tests of 0x1000 are always true here; the original has them all the same.
    if ((ped->autoPedFlags & 0x1000) == 0 && (ped->autoPedFlags & 8) != 0) {
        ped->autoPedFlags &= ~0x18u;
    }
    if ((ped->autoPedFlags & 0x1000) == 0) {
        ped->autoPedFlags &= ~0x10u;
    }
    ped->autoPedFlags &= ~0x20u;
    CPed_SetPedFlag_004F95C0(ped, 0x400, 0);
    ped->autoPedFlags |= 2;
    CAutoPed_ResetTargetAndAct_0051F4C0(ped);
}

// Destroys the ped and frees its memory when bit 0 is set.
// @fn 0x0051F840 eax(ecx,s0:b)
extern "C" CAutoPed* CAutoPed_ScalarDeletingDtor_0051F840(CAutoPed* self, uint8_t deleteFlags)
{
    CAutoPed_Dtor_0051EB10(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Plays an animation by name on behalf of a script.
// @fn 0x0051FB60 void(ecx,s0,s1,s2)
extern "C" void CAutoPed_PlayScriptedAnim_0051FB60(CAutoPed* self, word_t arg, float time, const char* animName)
{
    int32_t animIndex = CPedBodyAnim_t_FindAnimIndexByName_004AE400(self->m_pBodyAnim, animName);
    if ((self->classFlags & CLASS_HUNTER) == CLASS_HUNTER) {
        CAutoPed_PlayScriptedAnimHunter_0051F700(self, arg, time, animIndex);
    } else {
        CAutoPed_PlayScriptedAnimPlayer_0051DA70(self, arg, time, animIndex);
    }
}

// Kills the ped. A hunter killed by something other than a hunter, and not in an execution,
// counts as a kill in the statistics.
// @fn 0x0051D570 void(ecx,s0:b)
extern "C" void CAutoPed_Die_0051D570(CAutoPed* self, bool tryEvent55)
{
    if ((self->flags & 0x2000000) != 0) {
        return;
    }
    if (((CPedBodyAnim_t*)self->m_pBodyAnim)->currentState == 0x2F) {
        self->health = 1.0f;
        return;
    }

    cAI_Manager_t_OnEntityRemoved_004C69E0(g_AiManager_006E5F78, self);
    CAutoPed_StartAct1B_0051CD60(self);
    CPed_Die_005049E0(self, tryEvent55);

    if (self->classFlags != CLASS_HUNTER || CHunter_IsAnimLockActive_00521820((CHunter*)self) ||
        (self->pedFlags & 0x10) != 0 || AT(int32_t, self, 0x21C) != 0) {
        return;
    }
    CEntity* killer = (CEntity*)self->lastAttacker;
    if (killer && (killer->classFlags & CLASS_HUNTER) != CLASS_HUNTER) {
        OnKill_005B3820();
        AddViolence_005B3890(0);
    }
}

// Picks one of the four texture variants for the ped and its head; anything else gives variant 0
// and returns 0.
// @fn 0x00520650 eax(ecx,s0)
extern "C" int32_t CAutoPed_SetHeldSlotParam_00520650(CAutoPed* self, uint32_t variant)
{
    bool valid = variant < 4;
    if (!valid) {
        variant = 0;
    }
    self->textureVariant = (int32_t)variant;
    self->head->skinVariant = variant;
    return valid ? 1 : 0;
}

// ---- CHunter: burnt head and body ----

// The game clock in seconds.
static float GameTimeSeconds()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// Swaps in the burnt head once the timer runs out.
// @fn 0x005206B0 void(ecx)
extern "C" void CHunter_UpdateHeadBurn_005206B0(CHunter* self)
{
    if (self->headBurnPending && self->headBurnTime <= GameTimeSeconds()) {
        self->headBurnt = true;
        CPed_SetHead_004F7B80(self, "wat_hed_brn", true);
        self->headBurnPending = false;
    }
}

// Makes the head burn in 1.2 to 1.8 seconds from now.
// @fn 0x00520710 void(ecx)
extern "C" void CHunter_StartHeadBurn_00520710(CHunter* self)
{
    float extraDelay = RandomFloatInRange_0057DC70(0.2f, 0.8f);
    float now = GameTimeSeconds();
    self->headBurnPending = true;
    self->headBurnTime = (float)((double)now + 1.0 + extraDelay);
}

// Draws the hunter, with the burnt body texture in place of its own when the head is burnt.
// @fn 0x005207F0 void(ecx)
extern "C" void CHunter_Render_005207F0(CHunter* self)
{
    void* originalTexture = nullptr;
    Material_t* material = nullptr;

    if (self->headBurnt) {
        ReleaseModels_004E9080();
        void* burntTexture = TextureDictionary_t_FindInCurrent_005CA6A0("wat_bod_brn");
        if (burntTexture) {
            Atomic_t* atomic = Clump_t_GetFirstAtomic_005BBFE0(self->clump);
            material = MaterialList_t_GetMaterial_005C2E30(atomic->geometry, 0);
            originalTexture = material->isResolved ? material->texture : nullptr;
            material->texture = burntTexture;
        }
    }

    CPed_Render_004FCA60(self);

    // An unresolved texture is not put back.
    if (originalTexture && material) {
        material->texture = originalTexture;
    }
}

// ---- CHunter: AI ----

// Fires script event 9 when the hunter has walked into another navigation room.
// @fn 0x00520780 eax(ecx)
extern "C" int32_t CHunter_UpdateNavRoom_00520780(CHunter* self)
{
    int32_t changed = CAutoPed_HasChangedNavRoom_0051E660(self);
    if (changed) {
        TriggerEntityEvent_005DFCC0(self, 9);
    }
    return changed;
}

// Makes a hunter in gun cover peek out if its act can be interrupted.
// @fn 0x005207A0 eax(s0)
extern "C" int32_t CHunter_TryGunCoverShot_005207A0(CHunter* hunter)
{
    if (!CPedActGunCoverCombat_CanBeInterrupted_007CD240((void*)CAutoPed_GetActGunCoverCombat_0051D410(hunter))) {
        return 0;
    }
    CPedActGunCoverCombat_ForcePeek_00484060((CPedActGunCoverCombat*)CAutoPed_GetActGunCoverCombat_0051D410(hunter));
    return 1;
}

// AI auto setup check for a new hunter.
// @fn 0x005207E0 void(ecx)
extern "C" void AutoSetupAI1F_005207E0(CHunter* hunter)
{
    CheckAutoSetupHunter_0043ABA3(hunter, 0x1F);
}

// AI auto setup check for a new leader.
// @fn 0x00522B30 void(ecx)
extern "C" void AutoSetupAI3F_00522B30(CHunter* hunter)
{
    CheckAutoSetupHunter_0043ABA3(hunter, 0x3F);
}

// Can the hunter be the victim of an environmental execution? It must be alive and active, and
// either not be targeting the player, be tranquillised, be in body state 0x11, or have changed
// its targeting state no more than 250 ms ago.
// @fn 0x005212F0 al(ecx)
extern "C" bool CHunter_CanUseEnvExecution_005212F0(CHunter* self)
{
    if (self->health <= 0.0f || CHunter_IsInactive_005212D0(self)) {
        return false;
    }
    return self->target != g_PlayerEntity_0075752C || self->tranqHits != 0 ||
           ((CPedBodyAnim_t*)self->m_pBodyAnim)->currentState == 0x11 ||
           g_GameTimeMs_006ECE6C - self->targetingStateTime <= 250;
}

// Reads byte 0x32E of the navigation, 0 without one.
// @fn 0x00521350 al(ecx)
extern "C" uint8_t CHunter_GetNavTacticsByte32E_00521350(CHunter* self)
{
    return self->navigation ? AT(uint8_t, self->navigation, 0x32E) : 0;
}

// Clears byte 0x32E of the navigation.
// @fn 0x00521370 void(ecx)
extern "C" void CHunter_ClearNavTacticsByte32E_00521370(CHunter* self)
{
    if (self->navigation) {
        AT(uint8_t, self->navigation, 0x32E) = 0;
    }
}

// Moves a list's own cursor to the next node and returns the item passed, null at the end.
static void* NextItem(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* item = node->data;
    list->cursor = node->next;
    return item;
}

// Recalculates the path of every hunter that may act.
// @fn 0x005216F0 void()
extern "C" void UpdateAllHuntersNav_005216F0()
{
    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    while (CHunter* hunter = (CHunter*)NextItem(&g_Hunters_00758834)) {
        if (!ActsBlocked(hunter)) {
            CNavigation_CalculatePath_0049AC40(hunter->navigation);
        }
    }
}

// Is the hunter being killed in an execution?
// @fn 0x00521820 eax(ecx)
extern "C" int32_t CHunter_IsAnimLockActive_00521820(CHunter* self)
{
    return CPedBodyAnim_t_IsExecuteDeath_0048BEC0((CPedBodyAnim_t*)self->m_pBodyAnim) != 0;
}

// May the hunter take a turn in combat? It must be alive, active, and in gun cover combat or
// in armed melee combat.
// @fn 0x00521840 eax(s0)
extern "C" int32_t CanTakeCombatTurn_00521840(CHunter* hunter)
{
    if (!hunter || hunter->actState == ACT_DEAD) {
        return 0;
    }
    word_t act = (word_t)hunter->actController->subAct;
    if (act != CAutoPed_GetActGunCoverCombat_0051D410(hunter)) {
        act = (word_t)hunter->actController->subAct;
        if (act != CAutoPed_GetMeleeCombatAct_0051D3F0(hunter)) {
            return 0;
        }
        if (!((CPedActMeleeCombat*)CAutoPed_GetMeleeCombatAct_0051D3F0(hunter))->m_isArmed) {
            return 0;
        }
    }
    if ((hunter->flags & ENTITY_FLAGS_REMOVED) != 0 || CHunter_IsInactive_005212D0(hunter)) {
        return 0;
    }
    return 1;
}

// Aims at the target if the state of the hunter's combat act allows it.
// @fn 0x00521A60 eax(s0)
extern "C" int32_t UpdateShooterAim_00521A60(CHunter* hunter)
{
    word_t act = (word_t)hunter->actController->subAct;
    if (act == CAutoPed_GetActGunCoverCombat_0051D410(hunter)) {
        int32_t state = ((CPedActGunCoverCombat*)CAutoPed_GetActGunCoverCombat_0051D410(hunter))->m_state;
        if (state == 11 || state == 7 || state == 8 || state == 6) {
            return 0;
        }
    } else {
        act = (word_t)hunter->actController->subAct;
        if (act != CAutoPed_GetMeleeCombatAct_0051D3F0(hunter)) {
            return 0;
        }
        if ((AT(uint8_t, hunter->target->perception, 0x1C) & 1) == 0) {
            return 0;
        }
        int32_t state = ((CPedActMeleeCombat*)CAutoPed_GetMeleeCombatAct_0051D3F0(hunter))->m_state;
        if (state < 0 || state > 4) {
            return 0;
        }
    }
    AimAtTarget_005218B0(hunter);
    return 1;
}

// ---- CHunter and CLeader: spawning ----

static CSenses* GetSenses(CHunter* hunter)
{
    return CallThis<CSenses*>(VFUNC(hunter, 0x5C), hunter);
}

// Makes the hunter's vision follow its head bone, or its root frame when the game state is not 1.
// @fn 0x00521B00 void(ecx)
extern "C" void CHunter_AttachSensesToHead_00521B00(CHunter* self)
{
    if (!GetSenses(self)->vision) {
        return;
    }
    Matrix* matrix;
    if (g_GameState_006D3834 != 1) {
        matrix = &((Clump_t*)self->clump)->rootFrame->local;
    } else {
        Frame_t* head = (Frame_t*)CPed_GetBoneNode_004F7E00(self, 0x3E9);
        if (head->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(head);
        }
        matrix = &head->world;
    }
    AT(Matrix*, GetSenses(self)->vision, 0x5C) = matrix;
}

// Puts the hunter into the world and remembers where.
// @fn 0x00521D90 void(ecx,s0)
extern "C" void CHunter_Spawn_00521D90(CHunter* self, const Matrix* matrix)
{
    Matrix_Assign_0057E6F0(AT(Matrix*, self, 0x1028), matrix);
    CAutoPed_Spawn_0051F510(self, matrix);
    CallThis<void>(VFUNC(self, 0x50), self, (int32_t)0);
    CHunter_AttachSensesToHead_00521B00(self);
}

// Puts the leader into the world and gives him a Colt 45.
// @fn 0x00522AC0 void(ecx,s0)
extern "C" void CLeader_Spawn_00522AC0(CLeader* self, const Matrix* matrix)
{
    CAutoPed_Spawn_0051F510(self, matrix);
    void* coltType = FindTypeData_00410435("colt45");
    if (coltType) {
        void* colt = CreateEntity_004E12A0(coltType);
        CallThis<void>(VFUNC(colt, 0x78), colt, self, (int32_t)0, (int32_t)1, (int32_t)0);
    }
}

// ---- Environmental executions ----

// Finds the environmental execution whose area the hunter stands in and marks it as in use.
// The one found earlier is kept while the player is executing or about to.
// @fn 0x005227B0 void(ecx)
extern "C" void CHunter_FindNearbyEnvExecution_005227B0(CHunter* self)
{
    if ((CPlayer_IsExecuting_005981B0(g_Player_00789490) || CPlayer_IsExecutionPending_005981A0(g_Player_00789490)) &&
        self->envExecution) {
        return;
    }
    self->envExecution = nullptr;
    if (!CHunter_CanUseEnvExecution_005212F0(self)) {
        return;
    }
    for (PtrListNode_t* node = g_EnvironmentalExecutions_00759304.head; node; node = node->next) {
        EnvironmentalExecution* execution = (EnvironmentalExecution*)node->data;
        if (!execution->enabled) {
            continue;
        }
        const float* position = ((Clump_t*)self->clump)->rootFrame->local.m[3];
        if (Cylinder_ContainsPoint_00584330(execution->area, position)) {
            self->envExecution = execution;
            execution->inUse = true;
            return;
        }
    }
}

// Looks for an environmental execution near every hunter.
// @fn 0x00522850 void()
extern "C" void FindAllEnvExecutions_00522850()
{
    for (PtrListNode_t* node = g_Hunters_00758834.head; node; node = node->next) {
        CHunter_FindNearbyEnvExecution_005227B0((CHunter*)node->data);
    }
}

// Is this the execution at a gas puddle?
// @fn 0x005365B0 eax(ecx)
extern "C" int32_t EnvironmentalExecution_IsGasPuddle_005365B0(EnvironmentalExecution* self)
{
    const char gasPuddleName[] = "Executor_gaspuddle_(envex)";
    return strncmp(gasPuddleName, self->name, sizeof(gasPuddleName)) == 0;
}

// ---- CHunter and CLeader: destruction ----

// Destructor: frees the senses and leaves the AI manager, the leader and the hunter list.
// @fn 0x00522A00 void(ecx)
extern "C" void CHunter_Dtor_00522A00(CHunter* self)
{
    Matrix* spawnMatrix = AT(Matrix*, self, 0x1028);
    self->vtable = (void**)vt_CHunter_0065F5AC;
    if (spawnMatrix) {
        Mem_Free_00580EF0(spawnMatrix);
    }
    if (self->senses) {
        CallThis<void>(VFUNC(self->senses, 0x0), self->senses, (int32_t)1);
        self->senses = nullptr;
    }
    cAI_Manager_t_RemoveEntityIfSet_0042E080(g_AiManager_006E5F78, self);
    if (self->leader && self->leaderListNode) {
        LinkedList_t_Remove_004EBA80((PtrList_t*)self->leader->followers, self->leaderListNode);
    }
    if (self->classFlags == CLASS_HUNTER && self->hunterListNode) {
        LinkedList_t_Remove_004EBA80(&g_Hunters_00758834, self->hunterListNode);
    }
    if (g_TurnShooter_00758820 == self) {
        g_TurnShooter_00758820 = nullptr;
    }
    CAutoPed_Dtor_0051EB10(self);
}

// Destroys the hunter and frees its memory when bit 0 is set.
// @fn 0x00522AA0 eax(ecx,s0:b)
extern "C" CHunter* CHunter_ScalarDeletingDtor_00522AA0(CHunter* self, uint8_t deleteFlags)
{
    CHunter_Dtor_00522A00(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destructor: every follower forgets this leader, then the list of them is freed.
// @fn 0x00522B60 void(ecx)
extern "C" void CLeader_Dtor_00522B60(CLeader* self)
{
    PtrList_t* followers = (PtrList_t*)self->followers;
    self->vtable = (void**)vt_CLeader_0065BCF4;
    followers->cursor = followers->head;
    while (CHunter* follower = (CHunter*)NextItem(followers)) {
        CHunter_ClearLeader_005206A0(follower);
    }
    PtrList_t_Clear_00605A80(followers);  // in the destructor's body
    PtrList_t_Clear_00605A80(followers);  // again in the list's own destructor
    CHunter_Dtor_00522A00(self);
}
