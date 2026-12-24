// CPed: the per-frame handlers of many body and torso states (vtable slots 38-104, called through
// the ped's state table), and the animation finish callbacks these handlers install.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"

extern "C" {
extern Vec3 g_AxisY_006B3228;  // yaw axis (GetYawAxis 494170 returns it)
extern int16_t g_006900F4;
extern int16_t g_0069010C;

// Shared state code, one free function per body state.
// @abi 0x00518080 void(s0)
void UpdateJumpLand_00518080(CPed* ped);
// @abi 0x00514360 void(s0)
void UpdateClimbBaseMount_00514360(CPed* ped);
// @abi 0x00515070 void(s0)
void UpdateClimbBaseDismount_00515070(CPed* ped);
// @abi 0x005150D0 void(s0)
void UpdateClimbTopMount_005150D0(CPed* ped);
// @abi 0x00515150 void(s0)
void UpdateClimbTopDismount_00515150(CPed* ped);
// @abi 0x00514500 void(s0)
void UpdateClimbMove_00514500(CPed* ped);
// @abi 0x005171A0 eax(s0)
word_t UpdateDive_005171A0(CPed* ped);
// @abi 0x005174D0 void(s0)
void UpdateDiveUp_005174D0(CPed* ped);
// @abi 0x00516440 void(s0)
void UpdateCrouchDown_00516440(CPed* ped);
// @abi 0x00515380 void(s0)
void UpdateCrawl_00515380(CPed* ped);
// @abi 0x00516630 void(s0)
void UpdateCrouch_00516630(CPed* ped);
// @abi 0x005164C0 void(s0)
void UpdateCrouchIdle_005164C0(CPed* ped);
// @abi 0x00516520 void(s0)
void UpdateCrouchTurn_00516520(CPed* ped);
// @abi 0x005165C0 void(s0)
void UpdateCrouchSidestep_005165C0(CPed* ped);
// @abi 0x00516590 void(s0)
void UpdateCrouchTurn180_00516590(CPed* ped);
// @abi 0x00515400 void(s0)
void UpdateCrouchUp_00515400(CPed* ped);

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004F64D0 void(ecx)
void CCharacter_DropCurrentItem_004F64D0(CPed* self);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x004F8020 void(ecx,s0)
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x004F8FD0 void(ecx,s0,s1)
void CPed_SyncAnimTimeWithPed_004F8FD0(CPed* self, CPed* other, float offset);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FC120 void(ecx,s0)
void CPed_AlignToWall_004FC120(CPed* self, int32_t a1);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t a1);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t a1, int32_t a2);
// @abi 0x00598100 void(ecx,s0:b)
void Sub_00598100(CPlayer* self, uint8_t a1);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526970 eax(ecx)
int32_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x005271F0 void(ecx)
void CCollectable_EnableLightCone_005271F0(CCollectable* self);
// @abi 0x00527210 eax(ecx)
int32_t CCollectable_IsLightConeEnabled_00527210(CCollectable* self);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, int32_t animId, int32_t a2);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);

// The current body animation, or the first one still blending.
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CCF0 void(ecx)
void CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(CPedBodyAnim_t* self);
// @abi 0x0048CE90 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallStun_0048CE90(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t force);

// @abi 0x00492A20 void(ecx,s0)
void CPedTorsoAnim_t_StartSelect_00492A20(CPedTorsoAnim_t* self, CCollectable* item);
// @abi 0x00492B30 eax(ecx)
int32_t CPedTorsoAnim_t_StartReload_00492B30(CPedTorsoAnim_t* self);
// @abi 0x00493740 void(ecx,s0)
void CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t a1);
// @abi 0x007CEC70 eax(ecx,s0,s1)
int32_t CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(CPedTorsoAnim_t* self, int32_t crouching, int32_t second);
// @abi 0x007CED40 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CEDE0 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CF180 eax(ecx)
int32_t CPedTorsoAnim_t_StartShotgunCock_007CF180(CPedTorsoAnim_t* self);
// @abi 0x007CF200 eax(ecx)
int32_t CPedTorsoAnim_t_StartShotgunCockAlternate_007CF200(CPedTorsoAnim_t* self);

// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float low, float high);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec3* axis, float angle);

// @abi 0x0050DDA0 eax(s0,s1)
word_t OnGrappleBreakEnd_0050DDA0(word_t anim, uint8_t* ped);
}

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,

    ANIM_NONE = 0x820,  // keep the state's present animation
};

// CPed::pedFlags
enum : uint32_t {
    PED_FLAG_1 = 0x1,
    PED_FLAG_ITEM_CHANGED = 0x2,  // the drop or weapon switch has been done (?)
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_2000 = 0x2000,
    PED_FLAG_4000 = 0x4000,
    PED_FLAG_40000 = 0x40000,
    PED_FLAG_WALL_LEFT = 0x10000000,
    PED_FLAG_WALL_RIGHT = 0x20000000,
};

static const uint32_t PED_FLAG308_RELOAD_AGAIN = 0x80;

// Inlined CPedBodyAnim_t::GetActiveAnim: current animation, else the first one blending, else the previous.
static inline CAnimBlendAssociation* GetActiveAnim(CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (bodyAnim->m_pBlendAnims[i] != nullptr) {
            return (CAnimBlendAssociation*)bodyAnim->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

static inline CAnimBlendAssociation* TorsoAnim(CPed* ped)
{
    return (CAnimBlendAssociation*)ped->m_pTorsoAnim->m_pCurAnim;
}

static inline CCharacterPhysics* Physics(CPed* ped)
{
    return (CCharacterPhysics*)ped->physics;
}

// True for weapon classes 0 and 1.
static inline bool IsWeaponClass0Or1(CWeapon* weapon)
{
    return CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1;
}

// --- body state handlers -------------------------------------------------------------------

// @fn 0x0050CDF0 void(ecx)
extern "C" void CPed_UpdateBodyJumpLand_0050CDF0(CPed* self)
{
    UpdateJumpLand_00518080(self);
}

// @fn 0x0050CE00 void(ecx)
extern "C" void CPed_UpdateBodyClimbBaseMount_0050CE00(CPed* self)
{
    UpdateClimbBaseMount_00514360(self);
}

// @fn 0x0050CE10 void(ecx)
extern "C" void CPed_UpdateBodyClimbBaseDismount_0050CE10(CPed* self)
{
    UpdateClimbBaseDismount_00515070(self);
}

// @fn 0x0050CE20 void(ecx)
extern "C" void CPed_UpdateBodyClimbTopMount_0050CE20(CPed* self)
{
    UpdateClimbTopMount_005150D0(self);
}

// @fn 0x0050CE30 void(ecx)
extern "C" void CPed_UpdateBodyClimbTopDismount_0050CE30(CPed* self)
{
    UpdateClimbTopDismount_00515150(self);
}

// @fn 0x0050CE40 void(ecx)
extern "C" void CPed_UpdateBodyClimbMove_0050CE40(CPed* self)
{
    UpdateClimbMove_00514500(self);
}

// Combat stance: keeps the body animation looping and running while a class 0 or 1 weapon is
// held, stops the ped from moving, and finishes any pending weapon switch.
// @fn 0x0050CE50 void(ecx)
extern "C" void CPed_UpdateBodyCombatStance_0050CE50(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item != nullptr && item->classFlags == CLASS_WEAPON && IsWeaponClass0Or1((CWeapon*)item->primaryShot)) {
        CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->flags |= 4;  // loop
        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        if ((CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim)->flags & 2) == 0) {  // not playing
            CAnimBlendAssociation_Start_004AAB80(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim), 0.0f);
        }
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    if (self->classFlags != CLASS_PLAYER || (((CPlayer*)self)->playerFlags & 0x40000) == 0) {
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    }
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
}

// @fn 0x0050CF10 void(ecx)
extern "C" void CPed_UpdateBodyCombatStanceTurn_0050CF10(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x88), self);
}

// Weapon special: plays the weapon's own animation in step with the body's.
// @fn 0x0050CF20 void(ecx)
extern "C" void CPed_UpdateBodyWeaponSpecial_0050CF20(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item != nullptr) {
        if (IsWeaponClass0Or1((CWeapon*)item->primaryShot)) {
            int32_t itemAnim = AT(int32_t, item->primaryShot, 0x54);
            CPed_StopTorsoAction_004FE010(self, 1);
            if (itemAnim != 0) {
                CAnimBlendAssociation* anim = CCollectable_PlayAnim_00528B90(item, itemAnim, 1);
                float bodyTime = CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->currentTime;
                CAnimBlendAssociation_Start_004AAB80(anim, bodyTime);
            }
        } else if (CCollectable_GetType_00526960(item) == 0x2E) {
            ((CEntityAnim*)self->entityAnim)->applyMovement = true;
        }
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
}

// @fn 0x0050CFC0 void(ecx)
extern "C" void CPed_UpdateBodyFallFlail_0050CFC0(CPed* self)
{
    if (CPed_IsHoldingThrowable_004F8A20(self) == 0 &&
        self->m_pBodyAnim->animIds[self->m_pBodyAnim->currentState] == 0x582) {
        CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
    } else {
        CPed_StopTorsoAction_004FE010(self, 1);
    }
    AT(int32_t, self->physics, 0xBC) = 1;
    self->flags &= ~0x100u;
}

// Standing against a wall: pulling back on the stick leaves the wall.
// @fn 0x0050D270 void(ecx)
extern "C" void CPed_UpdateBodyWallStand_0050D270(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
    CPed_AlignToWall_004FC120(self, 1);
    if (self->moveY < -0.9f) {
        CPed_LeaveWallCover_00505360(self, 0, 0);
    }
    if (self->m_pBodyAnim->m_prevState == 0x31) {
        AT(float, self, 0x3A8) = 0.0f;
    }
}

// @fn 0x0050D460 void(ecx)
extern "C" void CPed_UpdateBodyDive_0050D460(CPed* self)
{
    UpdateDive_005171A0(self);
}

// @fn 0x0050D470 void(ecx)
extern "C" void CPed_UpdateBodyDiveUp_0050D470(CPed* self)
{
    UpdateDiveUp_005174D0(self);
}

// @fn 0x0050D480 void(ecx)
extern "C" void CPed_UpdateBodyCrouchDown_0050D480(CPed* self)
{
    UpdateCrouchDown_00516440(self);
}

// @fn 0x0050D490 void(ecx)
extern "C" void CPed_UpdateBodyCrawl_0050D490(CPed* self)
{
    UpdateCrawl_00515380(self);
}

// @fn 0x0050D4A0 void(ecx)
extern "C" void CPed_UpdateBodyCrouch_0050D4A0(CPed* self)
{
    UpdateCrouch_00516630(self);
}

// @fn 0x0050D4B0 void(ecx)
extern "C" void CPed_UpdateBodyCrouchIdle_0050D4B0(CPed* self)
{
    UpdateCrouchIdle_005164C0(self);
}

// @fn 0x0050D4C0 void(ecx)
extern "C" void CPed_UpdateBodyCrouchTurn_0050D4C0(CPed* self)
{
    UpdateCrouchTurn_00516520(self);
}

// @fn 0x0050D4D0 void(ecx)
extern "C" void CPed_UpdateBodyCrouchSidestep_0050D4D0(CPed* self)
{
    UpdateCrouchSidestep_005165C0(self);
}

// @fn 0x0050D4E0 void(ecx)
extern "C" void CPed_UpdateBodyCrouchTurn180_0050D4E0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x8C), self);
    UpdateCrouchTurn180_00516590(self);
}

// @fn 0x0050D500 void(ecx)
extern "C" void CPed_UpdateBodyCrouchUp_0050D500(CPed* self)
{
    UpdateCrouchUp_00515400(self);
}

// --- torso state handlers ------------------------------------------------------------------

// Aiming: once the aim animation is fully blended in, switches on the weapon's light if it has one.
// @fn 0x0050D510 void(ecx)
extern "C" void CPed_UpdateTorsoAim_0050D510(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item != nullptr && AT(int32_t, item->typeData, 0x2B0) != 0 && TorsoAnim(self)->blendAmount > 0.99f &&
        CCollectable_IsLightConeEnabled_00527210(item) == 0) {
        CCollectable_EnableLightCone_005271F0(item);
    }
}

// Dropping an item: it leaves the hand 0.2 s into the animation, once.
// @fn 0x0050DA40 void(ecx)
extern "C" void CPed_UpdateTorsoDrop_0050DA40(CPed* self)
{
    if (TorsoAnim(self)->currentTime >= 0.2f) {
        if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
            CCharacter_DropCurrentItem_004F64D0(self);
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
        }
    } else {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 0);
    }
}

// @fn 0x0050DB50 void(ecx)
extern "C" void CPed_UpdateTorsoBlock_0050DB50(CPed* self)
{
    if (self->pedState < 10) {
        CPed_SetPedState_004F84F0(self, 9);
        CPed_SetCombatStanceTimer_00503280(self, 1);
    }
}

// --- animation finish callbacks: (animation, ped) ------------------------------------------

// End of a large turn: applies the turn to the heading.
// @fn 0x0050DB70 void(s0,s1)
extern "C" void OnTurnBigEnd_0050DB70(CAnimBlendAssociation* anim, CPed* ped)
{
    float heading = AT(float, ped, 0x688) + AT(float, ped, 0x680);
    CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // set heading
    CPed_SetPedFlag_004F95C0(ped, PED_FLAG_4000, 0);
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->currentState == 0x48) {
        CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, 0x46, ANIM_NONE);
    }
}

// @fn 0x0050DBD0 void(s0,s1)
extern "C" void OnIdleEnd_0050DBD0(CAnimBlendAssociation* anim, CPed* ped)
{
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    int32_t state = bodyAnim->currentState;
    if (state == 9 || state == 10) {
        int32_t animId = bodyAnim->animIds[state];
        if (animId >= 0x83 && animId <= 0x85) {
            g_006900F4 = 0;
            g_0069010C = 0;
        }
    }
}

// End of an attack on a grappled ped: the last one kills the victim, otherwise a player whose
// timer (122C) has run out breaks the grapple.
// @fn 0x0050DC10 void(s0,s1)
extern "C" void OnGrappleAttackEnd_0050DC10(CAnimBlendAssociation* anim, CPed* ped)
{
    CPed* partner = ped->grapplePartner;
    if (partner == nullptr) {
        return;
    }
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->requestedState == 0x26 && bodyAnim->animIds[0x26] >= 0x543) {
        ((CAutoPed*)partner)->lastAttacker = ped;
        CallThis<void>(VFUNC(partner, 0x58), partner, (int32_t)0);
        return;
    }
    if (partner->classFlags == CLASS_PLAYER && AT(float, partner, 0x122C) <= 0.0f &&
        bodyAnim->currentState >= 0x23 && bodyAnim->currentState <= 0x25) {
        CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(bodyAnim);
    }
}

// End of a damage fall: turns the ped round if the animation asked for it, and lies stunned.
// @fn 0x0050DCA0 void(s0,s1)
extern "C" void OnFallDamageEnd_0050DCA0(CAnimBlendAssociation* anim, CPed* ped)
{
    if (AT(uint8_t, ped->m_pBodyAnim, 0x1A6) != 0) {
        CPed_TurnBy180_004F8020(ped, 1);
        AT(uint8_t, ped->m_pBodyAnim, 0x1A6) = 0;
        CPedBodyAnim_t_SetStateFallStun_0048CE90(ped->m_pBodyAnim, ANIM_NONE);
        CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 1);
        CPedBodyAnim_t_Update_00410BA9(ped->m_pBodyAnim);
        CEntityAnim_Update_004033CC(ped->entityAnim, ped);
    }
}

// Back on its feet after a fall. With flag 2000 the ped gets 20 to 40 % of its full health.
// @fn 0x0050DD00 void(s0,s1)
extern "C" void OnFallGetupEnd_0050DD00(CAnimBlendAssociation* anim, CPed* ped)
{
    CPed_EndSeparateCollisionMatrix_004FF6D0(ped);
    CPed_SetPedFlag_004F95C0(ped, PED_FLAG_800, 0);
    if (ped->m_pBodyAnim->animIds[0x2F] != 0x693) {
        CPed_ClearTranqEffect_004F8F50(ped);
    }
    if ((ped->pedFlags & PED_FLAG_2000) != 0) {
        float fraction = RandomFloatInRange_0057DC70(0.2f, 0.4f);
        uint32_t fullHealth = (uint32_t)((CTypeData*)ped->typeData)->hitPoints;
        CEntity_SetHealth_004E1D20(ped, (float)((double)fullHealth * fraction));
    }
}

// Turns the ped's collision and physics back on.
// @fn 0x0050DDC0 void(s0,s1)
extern "C" void OnWallTransitionEnd_0050DDC0(CAnimBlendAssociation* anim, CPed* ped)
{
    AT(int32_t, ped->collisionObject, 0x2C) = 0;  // enabled
    CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);
}

// End of a peek round a corner, when the animation has run back to its start: takes up the
// hold against the wall again.
// @fn 0x0050DDE0 void(s0,s1)
extern "C" void OnWallPeekEnd_0050DDE0(CAnimBlendAssociation* anim, CPed* ped)
{
    if (anim->currentTime <= 0.0f) {
        CallThis<void>(VFUNC(ped, 0x1C4), ped);  // FinishWeaponSwitch
        if ((ped->pedFlags & PED_FLAG_WALL_LEFT) != 0) {
            CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(ped->m_pTorsoAnim, 0);
        } else if ((ped->pedFlags & PED_FLAG_WALL_RIGHT) != 0) {
            CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(ped->m_pTorsoAnim, 0);
        } else {
            CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(ped->m_pTorsoAnim, 0, 0);
        }
        if (CPed_HasFirearm_004F89A0(ped) != 0 &&
            CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(ped)) != 0x6E) {
            ped->m_pTorsoAnim->skipBlend = 1;
        }
        CEntityAnim_Update_004033CC(ped->entityAnim, ped);
    }
}

// A carried body has been dropped: lays it down dead, half a turn round unless animation 7E1
// was used, and switches its collision and physics off.
// @fn 0x0050E060 void(s0,s1)
extern "C" void OnDeadCarryDropEnd_0050E060(CAnimBlendAssociation* anim, CPed* ped)
{
    if (ped->m_pBodyAnim->animIds[0x3C] != 0x7E1) {
        Matrix_Rotate_0057F6A0(&((Clump_t*)ped->clump)->rootFrame->local, &g_AxisY_006B3228, 180.0f);
    }
    CPedBodyAnim_t_SetStateFallDie_0048CF40(ped->m_pBodyAnim, 0x5C1);
    CPedBodyAnim_t_TryChangeState_0048F5D0(ped->m_pBodyAnim, 0);
    CPedBodyAnim_t_Update_00410BA9(ped->m_pBodyAnim);
    CEntityAnim_Update_004033CC(ped->entityAnim, ped);
    CallThis<void>(VFUNC(ped, 0x50), ped, (int32_t)0);
    AT(int32_t, ped->collisionObject, 0x2C) = 1;  // disabled
    CallThis<void>(VFUNC(ped->physics, 0x38), ped->physics);
}

// A shot has been fired: cocks the shotgun, if that is what the ped holds.
// @fn 0x0050E0F0 void(s0,s1)
extern "C" void OnTorsoFireEnd_0050E0F0(CAnimBlendAssociation* anim, CPed* ped)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
    if (item != nullptr) {
        CCollectable_StopAnim_00527140(item);
    }
    CPedTorsoAnim_t* torsoAnim = ped->m_pTorsoAnim;
    int32_t started;
    if (torsoAnim->m_state == 3 && torsoAnim->stateAnim[3] >= 0x46) {
        started = CPedTorsoAnim_t_StartShotgunCockAlternate_007CF200(torsoAnim);
    } else {
        started = CPedTorsoAnim_t_StartShotgunCock_007CF180(torsoAnim);
    }
    if (started != 0) {
        CPedTorsoAnim_t_ForceStateChange_00493740(ped->m_pTorsoAnim, 0);
    }
}

// @fn 0x0050E140 void(s0,s1)
extern "C" void OnTorsoDamageEnd_0050E140(CAnimBlendAssociation* anim, CPed* ped)
{
    if (ped->tranqHits != 0 && ped->classFlags != CLASS_PLAYER) {
        CPed_StopTorsoAction_004FE010(ped, 1);
    }
}

// End of a reload animation: starts it again if another round was asked for.
// @fn 0x0050E160 void(s0,s1)
extern "C" void OnTorsoReloadEnd_0050E160(CAnimBlendAssociation* anim, CPed* ped)
{
    if ((ped->flags308 & PED_FLAG308_RELOAD_AGAIN) != 0) {
        CPedTorsoAnim_t* torsoAnim = ped->m_pTorsoAnim;
        int32_t state = torsoAnim->m_state;
        if ((state == 0x12 || state == 0x13) && torsoAnim->stateAnim[state] >= 0x160) {
            CPedTorsoAnim_t_StartReload_00492B30(torsoAnim);
        }
    }
    ped->flags308 &= ~PED_FLAG308_RELOAD_AGAIN;
    if (CCharacter_GetCurrentInventoryItem_00421A6F(ped) != nullptr) {
        CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(ped));
    }
}

// Puts the wanted weapon in the ped's hand, if that has not happened yet.
// @fn 0x0050E1C0 void(s0,s1)
extern "C" void SelectWantedSlotOnAnimEnd_0050E1C0(CAnimBlendAssociation* anim, CPed* ped)
{
    if (CCharacter_GetCurrentInventoryItem_00421A6F(ped) != nullptr) {
        CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(ped));
    }
    if ((ped->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
        CallThis<void>(VFUNC(ped, 0x78), ped, ped->wantedSlot, (int32_t)1);  // select slot
    }
}

// The old weapon has been put away: an item of slot class 0 is selected at once, any other is
// drawn with its own animation from empty hands.
// @fn 0x0050E200 void(s0,s1)
extern "C" void OnTorsoHolsterEnd_0050E200(CAnimBlendAssociation* anim, CPed* ped)
{
    if (ped != nullptr && ped->classFlags == CLASS_PLAYER) {
        Sub_00598100((CPlayer*)ped, 1);
    }
    if (CCharacter_GetCurrentInventoryItem_00421A6F(ped) != nullptr) {
        CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(ped));
    }
    if ((ped->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
        CCollectable* wantedItem = (CCollectable*)((CInventory*)ped->inventory)->slots[ped->wantedSlot];
        if (CCollectable_GetSlotClass_00526970(wantedItem) == 0) {
            CallThis<void>(VFUNC(ped, 0x78), ped, ped->wantedSlot, (int32_t)1);  // select slot
        } else {
            CallThis<void>(VFUNC(ped, 0x78), ped, (int32_t)0, (int32_t)0);  // empty hands
            CPedTorsoAnim_t_StartSelect_00492A20(ped->m_pTorsoAnim, wantedItem);
            CPedTorsoAnim_t_ForceStateChange_00493740(ped->m_pTorsoAnim, 0);
        }
    }
}

// --- body state handlers that install a finish callback ------------------------------------

// Idle: stops the ped; does nothing more while the player is in 32C and 2CC is set.
// @fn 0x0050EB40 void(ecx)
extern "C" void CPed_UpdateBodyIdle_0050EB40(CPed* self)
{
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    CEntity* other = AT(CEntity*, self, 0x32C);
    if (other != nullptr && other->classFlags == CLASS_PLAYER && AT(int32_t, self, 0x2CC) != 0) {
        return;
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(self->m_pBodyAnim), (word_t)&OnIdleEnd_0050DBD0,
                                                     (word_t)self);
}

// Breaking out of a grapple: brings the partner into the break state too, or keeps its
// animation in step when it is already there.
// @fn 0x0050F100 void(ecx)
extern "C" void CPed_UpdateBodyGrappleBreak_0050F100(CPed* self)
{
    CAnimBlendAssociation* anim = GetActiveAnim(self->m_pBodyAnim);
    if ((self->pedFlags & PED_FLAG_40000) != 0) {
        CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)&OnGrappleBreakEnd_0050DDA0, (word_t)self);
        CPed* partner = self->grapplePartner;
        int32_t state = partner->m_pBodyAnim->currentState;
        if (state >= 0x23 && state <= 0x26) {
            if (state == 0x26) {  // the original also tests for state 0E here, which cannot happen
                CPed_SyncAnimTimeWithPed_004F8FD0(self, partner, 0.0f);
            } else {
                CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(partner->m_pBodyAnim);
                CPedBodyAnim_t_ChangeState_0048E970(self->grapplePartner->m_pBodyAnim, 0);
                CPedBodyAnim_t_Update_00410BA9(self->grapplePartner->m_pBodyAnim);
            }
        }
        if (self->grapplePartner->classFlags != CLASS_PLAYER) {
            ((CAutoPed*)self->grapplePartner)->autoPedFlags |= 2;
        }
    }
    CPed_SetCombatStanceTimer_00503280(self, 1);
}

// @fn 0x0050F1E0 void(ecx)
extern "C" void CPed_UpdateBodyFallDamage_0050F1E0(CPed* self)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(self->m_pBodyAnim),
                                                     (word_t)&OnFallDamageEnd_0050DCA0, (word_t)self);
    if (AT(float, self, 0x314) == 0.0f) {
        AT(float, self, 0x314) = 2.0f;
    }
    AT(int32_t, self->physics, 0xBC) = 1;
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
}
