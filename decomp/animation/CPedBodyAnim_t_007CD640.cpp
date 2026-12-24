// CPedBodyAnim_t: picking animations by held weapon or used object, creating, deleting and fading
// the ped's animations, and the "UpdateState" functions that advance the current body state.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/TvGlitch_t.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_STAND1 = 0x00,
    BT_DAMAGE = 0x0D,
    BT_KICK = 0x12,
    BT_COMBAT_STANCE = 0x1C,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BT_GRAPPLE_BREAK = 0x26,
    BT_FALL_LAND = 0x2A,
    BT_FALL_DIE = 0x2D,
    BT_FALL_GETUP = 0x2F,
    BT_USE = 0x30,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_PEEK = 0x36,
    BT_WALL_FIRE = 0x37,
    BT_DEADCARRY_PICKUP = 0x38,
};

// Body animations; the names are the game's own BAT_ strings.
enum BodyAnim : int32_t {
    BAT_IDLE_ATT_GRILL_PART2_PLAYER = 0xBE,
    BAT_IDLE_AMBUSH_FWD = 0xC3,
    BAT_IDLE_AMBUSH_LEFT = 0xC4,
    BAT_IDLE_AMBUSH_RIGHT = 0xC5,
    BAT_IDLE_ATT_CERB_1_SC1 = 0xCC,
    BAT_IDLE_ATT_CERB_2_SC1 = 0xCD,
    BAT_IDLE_ATT_CERB_3_SC1 = 0xCE,
    BAT_IDLE_ATT_CERB_4_SC1 = 0xCF,
    BAT_IDLE_ATT_CERB_5_SC1 = 0xD0,
    BAT_IDLE_ATT_CERB_1_SC2 = 0xD2,
    BAT_IDLE_ATT_CERB_2_SC2 = 0xD3,
    BAT_IDLE_ATT_CERB_3_SC2 = 0xD4,
    BAT_IDLE_ATT_CERB_4_SC2 = 0xD5,
    BAT_IDLE_ATT_CERB_5_SC2 = 0xD6,
    BAT_IDLE_ATT_CERB_P_SC3 = 0xD7,
    BAT_IDLE_ATT_CERB_P_SC5 = 0xD8,
    BAT_IDLE_ATT_CERB_P_SC6 = 0xD9,
    BAT_HIT_FRONT_A = 0x26B,  // first and last of the hits that can blend into moving
    BAT_HIT_LEFT_E = 0x27E,
    BAT_KICK_OBSTRUCT_1HANDEDGUN_DOOR = 0x46D,
    BAT_KICK_OBSTRUCT_2HANDEDGUN_DOOR = 0x46E,
    BAT_GRAPPLED_BREAK_ATTACK3_FISTS = 0x55C,
    BAT_FALL_FLAIL_UPRIGHT = 0x582,
    BAT_USE_EXECUTE_BAG_JUMP = 0x6CB,  // first of the execution animations
    BAT_USE_DEADBODY_PICKUP_FWD = 0x79E,  // first one after them
    BAT_WALL_TRANSITION_QUICK = 0x7A9,
    BAT_WALL_TRANSITION_CROUCH_QUICK = 0x7AC,
};

const uint32_t CLASS_WEAPON = 0x3001;  // CEntity::classFlags

// CWeapon_GetClass; 0 and 1 are melee weapons
const int32_t WEAPON_CLASS_GUN = 3;

const int32_t MELEE_NONE = 5;  // CWeaponCollectable_GetAmmoCategory
const int32_t GUN_NONE = 14;   // CWeaponCollectable_GetGunAnimGroup
const int32_t USE_NONE = 0x23;

// CAnimBlendAssociation::flags
const uint16_t ANIM_LINKED = 1;
const uint16_t ANIM_PLAYING = 2;
const uint16_t ANIM_MOVES_BODY = 0x80;  // the root bone's movement is taken out and moves the ped

// One entry per body state.
struct BodyStateInfo {
    int32_t firstAnim;
    float blendTime;
    int32_t unk_8;
    int32_t blendsMovement;  // (?)
    int32_t isAlternate;
    uint16_t animFlags;  // given to every animation created for the state
    uint16_t unk_16;
};
MH2_SIZE(BodyStateInfo, 0x18);

// From when on a hit animation may blend into moving.
struct DamageAnimInfo {
    int32_t animId;
    float moveBlendTime;
};
MH2_SIZE(DamageAnimInfo, 0x8);

}  // namespace

extern "C" {
extern const BodyStateInfo g_BodyStateInfo_00690008[];
extern DamageAnimInfo g_DamageAnimInfo_00690788[];       // from BAT_HIT_FRONT_A on
extern DamageAnimInfo g_DefaultDamageAnimInfo_00690828;  // every other animation: never
extern uint32_t g_DefaultDamageAnimInfoReady_006EAEAC;   // bit 0: the entry above is filled in
extern FixedPool_t g_AnimAssociationPool_006EB448;

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x005272E0 eax(ecx)
int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self);
// @abi 0x00527590 eax(ecx)
int32_t CWeaponCollectable_GetGunAnimGroup_00527590(CWeaponCollectable* self);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x004F7AF0 eax(ecx)
void* CPed_GetClump_004F7AF0(CPed* self);
// @abi 0x004AA890 eax(ecx,s0,s1)
CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(
    CAnimBlendAssociation* self, void* clump, CAnimBlendHierarchy_t* hierarchy);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AF950 void(ecx,s0)
void CEntityAnim_RemoveAssociation_004AF950(CEntityAnim* self, CAnimBlendAssociation* anim);
// @abi 0x004AF910 void(ecx,s0,s1,s2)
void CEntityAnim_SetFadeOut_004AF910(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target);
// @abi 0x004AF960 void(ecx)
void CEntityAnim_RemoveNonPartialAnims_004AF960(CEntityAnim* self);
// @abi 0x004AFAE0 void(ecx,s0,s1)
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
// @abi 0x00489F50 void(ecx,s0,s1)
void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant);
// @abi 0x0048A7E0 void(ecx)
void CPedBodyAnim_t_UpdateStateStand1_0048A7E0(CPedBodyAnim_t* self);
// @abi 0x0054FEA0 void(ecx,s0)
void TvGlitch_t_SetHeight_0054FEA0(TvGlitch_t* self, float height);
// @abi 0x005179C0 void(s0)
void AdvanceJumpLaunch_005179C0(CPedBodyAnim_t* bodyAnim);
// @abi 0x00517570 void(s0)
void AdvanceJumpGlide_00517570(CPedBodyAnim_t* bodyAnim);
// @abi 0x005175B0 void(s0)
void AdvanceJumpLand_005175B0(CPedBodyAnim_t* bodyAnim);
// @abi 0x00514590 void(s0)
void AdvanceClimbDismount_00514590(CPedBodyAnim_t* bodyAnim);
// @abi 0x005145A0 void(s0)
void AdvanceClimbMove_005145A0(CPedBodyAnim_t* bodyAnim);
// @abi 0x005146A0 void(s0)
void AdvanceClimbMount_005146A0(CPedBodyAnim_t* bodyAnim);
// @abi 0x00517140 void(s0)
void AdvanceDive_00517140(CPedBodyAnim_t* bodyAnim);
// @abi 0x005173E0 void(s0)
void AdvanceDiveUp_005173E0(CPedBodyAnim_t* bodyAnim);
// @abi 0x005166A0 void(s0)
void AdvanceCrouchDown_005166A0(CPedBodyAnim_t* bodyAnim);
// @abi 0x00515460 void(s0)
void AdvanceCrouchUp_00515460(CPedBodyAnim_t* bodyAnim);
// @abi 0x005166C0 void(s0)
void AdvanceCrouch_005166C0(CPedBodyAnim_t* bodyAnim);
// @abi 0x00516710 void(s0)
void AdvanceCrouchIdle_00516710(CPedBodyAnim_t* bodyAnim);
// @abi 0x00516760 void(s0)
void AdvanceCrouchTurn_00516760(CPedBodyAnim_t* bodyAnim);
}

namespace {

CAnimBlendAssociation* CurrentAnim(const CPedBodyAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

CAnimBlendAssociation* PreviousAnim(const CPedBodyAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

CEntityAnim* EntityAnim(const CPedBodyAnim_t* self)
{
    return (CEntityAnim*)self->m_pPed->entityAnim;
}

// The current animation's own movement moves the ped.
void MoveBodyWithAnim(CPedBodyAnim_t* self)
{
    CurrentAnim(self)->flags |= ANIM_MOVES_BODY;
    EntityAnim(self)->applyMovement = true;
}

}  // namespace

// Type of the melee weapon in the ped's hands (0 to 4), which is its place in each group of melee
// animations; -1 if it holds none.
// @fn 0x007CD640 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(CPedBodyAnim_t* self)
{
    if (self->m_pPed == nullptr) {
        return -1;
    }
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed);
    if (item == nullptr || item->classFlags != CLASS_WEAPON) {
        return -1;
    }
    CWeapon* weapon = (CWeapon*)item->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) != 0 && CWeapon_GetClass_00603490(weapon) != 1) {
        return -1;
    }
    int32_t type = CWeaponCollectable_GetAmmoCategory_005272E0(item);
    return type == MELEE_NONE ? -1 : type;
}

// Animation group of the gun in the ped's hands (0 to 13), -1 if it holds none.
// @fn 0x007CD700 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(CPedBodyAnim_t* self)
{
    if (self->m_pPed == nullptr) {
        return -1;
    }
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed);
    if (item == nullptr || item->classFlags != CLASS_WEAPON) {
        return -1;
    }
    if (CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) != WEAPON_CLASS_GUN) {
        return -1;
    }
    int32_t group = CWeaponCollectable_GetGunAnimGroup_00527590(item);
    return group == GUN_NONE ? -1 : group;
}

// Use type of the object the ped is using, which picks the use animation; -1 if it has none.
// @fn 0x00489CB0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_GetUseAnimIndex_00489CB0(CPedBodyAnim_t* self)
{
    if (self->m_pPed == nullptr) {
        return -1;
    }
    void* useable = self->m_pPed->useable;
    int32_t useType = CallThis<int32_t>(VFUNC(useable, 0x88), useable);
    return useType == USE_NONE ? -1 : useType;
}

// Creates an instance of an animation with the flags of the body state it is for. An animation that
// is not loaded is replaced by the upright fall; null if that is not loaded either.
// Like the original, this does not survive a full pool.
// @fn 0x00489CF0 eax(ecx,s0,s1)
extern "C" CAnimBlendAssociation* CPedBodyAnim_t_CreateAnimInstance_00489CF0(
    CPedBodyAnim_t* self, int32_t state, int32_t animId)
{
    CAnimBlendHierarchy_t** anims = (CAnimBlendHierarchy_t**)self->m_pAnims;
    CAnimBlendHierarchy_t* hierarchy = anims[animId];
    if (hierarchy == nullptr) {
        hierarchy = anims[BAT_FALL_FLAIL_UPRIGHT];
        if (hierarchy == nullptr) {
            return nullptr;
        }
    }

    CAnimBlendAssociation* anim =
        (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(&g_AnimAssociationPool_006EB448, 0x40);
    if (anim != nullptr) {
        anim = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(
            anim, CPed_GetClump_004F7AF0(self->m_pPed), hierarchy);
    }
    anim->flags |= g_BodyStateInfo_00690008[state].animFlags;

    // Dying on the ground straight from getting up: play a next to empty animation slowly.
    if (self->currentState == BT_FALL_DIE && self->m_prevState == BT_FALL_GETUP && hierarchy->totalTime < 0.05f) {
        CAnimBlendAssociation_SetSpeed_004AABA0(anim, 0.1f, 0);
    }
    return anim;
}

// The weapon data of the item in the ped's hands, null if that is not a weapon.
// @fn 0x007CD790 eax(ecx)
extern "C" CWeapon* CPedBodyAnim_t_GetHeldWeaponInfo_007CD790(CPedBodyAnim_t* self)
{
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed) == nullptr) {
        return nullptr;
    }
    if ((CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed)->classFlags & CLASS_WEAPON) != CLASS_WEAPON) {
        return nullptr;
    }
    return (CWeapon*)CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed)->primaryShot;
}

// Takes an animation off the ped, queues it for deletion and clears the caller's pointer.
// @fn 0x00489DE0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_DeleteAnim_00489DE0(CPedBodyAnim_t* self, CAnimBlendAssociation** anim)
{
    if (((*anim)->flags & ANIM_LINKED) != 0) {
        CEntityAnim_RemoveAssociation_004AF950(EntityAnim(self), *anim);
    }
    QueueAnimDelete_007D1270(*anim);
    *anim = nullptr;
}

// Deletes every animation of the ped that plays the given data.
// @fn 0x007CD810 void(ecx,s0)
extern "C" void CPedBodyAnim_t_RemoveAnimsUsing_007CD810(CPedBodyAnim_t* self, CAnimBlendHierarchy_t* hierarchy)
{
    CAnimBlendAssociation** previous = (CAnimBlendAssociation**)&self->m_pPrevAnim;
    if (*previous != nullptr && (*previous)->hierarchy == hierarchy) {
        CPedBodyAnim_t_DeleteAnim_00489DE0(self, previous);
        *previous = nullptr;
    }
    CAnimBlendAssociation** current = (CAnimBlendAssociation**)&self->m_pCurAnim;
    if (*current != nullptr && (*current)->hierarchy == hierarchy) {
        CPedBodyAnim_t_DeleteAnim_00489DE0(self, current);
        *current = nullptr;
    }
    for (void*& slot : self->m_pBlendAnims) {
        CAnimBlendAssociation** blend = (CAnimBlendAssociation**)&slot;
        if (*blend != nullptr && (*blend)->hierarchy == hierarchy) {
            CPedBodyAnim_t_DeleteAnim_00489DE0(self, blend);
            *blend = nullptr;
        }
    }
}

// Fades out what played before the current animation: the previous one, or the four movement
// animations, which are also stopped, if those were playing.
// @fn 0x00489EB0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_FadeOutOldAnims_00489EB0(CPedBodyAnim_t* self, float time)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    bool fadeMovement =
        self->m_prevState == BT_DAMAGE ? self->m_damageMoveBlend : self->m_pPrevAnim == nullptr;
    if (!fadeMovement) {
        CEntityAnim_SetFadeOut_004AF910(entityAnim, PreviousAnim(self), time, 0.0f);
        return;
    }
    for (void*& slot : self->m_pBlendAnims) {
        if (slot != nullptr) {
            CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)slot, 0.0f, 0);
            CEntityAnim_SetFadeOut_004AF910(entityAnim, (CAnimBlendAssociation*)slot, time, 0.0f);
        }
    }
}

// When a hit animation may blend into moving. The entry for all others is filled in on first use.
// @fn 0x0048A7A0 eax(ecx,s0)
extern "C" DamageAnimInfo* CPedBodyAnim_t_GetDamageAnimInfo_0048A7A0(CPedBodyAnim_t* /*self*/, int32_t animId)
{
    if (animId >= BAT_HIT_FRONT_A && animId <= BAT_HIT_LEFT_E) {
        return &g_DamageAnimInfo_00690788[animId - BAT_HIT_FRONT_A];
    }
    if ((g_DefaultDamageAnimInfoReady_006EAEAC & 1) == 0) {
        g_DefaultDamageAnimInfoReady_006EAEAC |= 1;
        g_DefaultDamageAnimInfo_00690828.moveBlendTime = 3.4028234663852886e+38f;  // FLT_MAX
    }
    return &g_DefaultDamageAnimInfo_00690828;
}

// Update of body state 02.
// @fn 0x0048A950 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateTurn1_0048A950(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 0);
}

// Update of body state 09. In the scripted ambush and attack scenes the animation moves the ped.
// @fn 0x0048A960 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateIdle1_0048A960(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, self->m_skipBlend);

    switch (self->animIds[self->currentState]) {
    case BAT_IDLE_ATT_GRILL_PART2_PLAYER:
    case BAT_IDLE_AMBUSH_FWD:
    case BAT_IDLE_AMBUSH_LEFT:
    case BAT_IDLE_AMBUSH_RIGHT:
    case BAT_IDLE_ATT_CERB_1_SC1:
    case BAT_IDLE_ATT_CERB_2_SC1:
    case BAT_IDLE_ATT_CERB_3_SC1:
    case BAT_IDLE_ATT_CERB_4_SC1:
    case BAT_IDLE_ATT_CERB_5_SC1:
    case BAT_IDLE_ATT_CERB_1_SC2:
    case BAT_IDLE_ATT_CERB_2_SC2:
    case BAT_IDLE_ATT_CERB_3_SC2:
    case BAT_IDLE_ATT_CERB_4_SC2:
    case BAT_IDLE_ATT_CERB_5_SC2:
    case BAT_IDLE_ATT_CERB_P_SC3:
    case BAT_IDLE_ATT_CERB_P_SC5:
    case BAT_IDLE_ATT_CERB_P_SC6:
        MoveBodyWithAnim(self);
        break;
    default:
        break;
    }
}

// Update of body state 0E.
// @fn 0x0048A9F0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDie_0048A9F0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
}

// Update of body state 04.
// @fn 0x0048AB40 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateTurnBig_0048AB40(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
}

// Update of body state 12. The two gun kicks against a door start at once and move the ped.
// @fn 0x0048AB50 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateKick_0048AB50(CPedBodyAnim_t* self)
{
    int32_t animId = self->animIds[BT_KICK];
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, animId >= BAT_KICK_OBSTRUCT_1HANDEDGUN_DOOR);
    if (animId == BAT_KICK_OBSTRUCT_1HANDEDGUN_DOOR || animId == BAT_KICK_OBSTRUCT_2HANDEDGUN_DOOR) {
        MoveBodyWithAnim(self);
    }
}

// Update of body state 13.
// @fn 0x0048ABA0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateJumpLaunch_0048ABA0(CPedBodyAnim_t* self)
{
    AdvanceJumpLaunch_005179C0(self);
}

// Update of body state 14.
// @fn 0x0048ABB0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateJumpGlide_0048ABB0(CPedBodyAnim_t* self)
{
    AdvanceJumpGlide_00517570(self);
}

// Update of body state 15.
// @fn 0x0048ABC0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateJumpLand_0048ABC0(CPedBodyAnim_t* self)
{
    AdvanceJumpLand_005175B0(self);
}

// Update of body state 17.
// @fn 0x0048ABD0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateClimableBaseDismount_0048ABD0(CPedBodyAnim_t* self)
{
    AdvanceClimbDismount_00514590(self);
}

// Update of body state 18.
// @fn 0x0048ABE0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateClimableMove_0048ABE0(CPedBodyAnim_t* self)
{
    AdvanceClimbMove_005145A0(self);
}

// Update of body state 16.
// @fn 0x0048ABF0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateClimableBaseMount_0048ABF0(CPedBodyAnim_t* self)
{
    AdvanceClimbMount_005146A0(self);
}

// Update of body state 1D. Coming from the stance or a charge, the shot starts at once.
// @fn 0x0048AE00 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCombatStanceFire1_0048AE00(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim == nullptr) {
        self->m_blendDone = 1;
        return;
    }
    bool instant = self->m_prevState == BT_COMBAT_STANCE || self->m_prevState == BT_COMBAT_STANCE_FIRE_CHARGE;
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, instant);
}

// Update of body state 1F. Coming from a shot, the charge starts at once.
// @fn 0x0048AE40 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCombatStanceFireCharge_0048AE40(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, self->m_prevState == BT_COMBAT_STANCE_FIRE1);
}

// Update of body state 20.
// @fn 0x0048AE60 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCombatStanceTurn_0048AE60(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim == nullptr) {
        self->m_blendDone = 1;
        return;
    }
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 1);
}

// Update of body state 26: ends the grapple. The breaks from the third attack move the ped.
// @fn 0x0048AE90 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateGrappleBreak_0048AE90(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    self->m_grappleIndex = -1;
    if (self->currentState == BT_GRAPPLE_BREAK
        && self->animIds[BT_GRAPPLE_BREAK] >= BAT_GRAPPLED_BREAK_ATTACK3_FISTS) {
        MoveBodyWithAnim(self);
    }
}

// Update of body state 27: starts the animation without a blend and waits for its end.
// @fn 0x0048AEE0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallLaunch_0048AEE0(CPedBodyAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    if ((CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
        CEntityAnim_RemoveNonPartialAnims_004AF960(entityAnim);
        CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 1.0f);
    }
    if ((CurrentAnim(self)->flags & ANIM_PLAYING) == 0) {
        self->m_blendDone = 1;
    }
}

// Update of body state 28: lasts until landing is requested.
// @fn 0x0048AF30 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallFlail_0048AF30(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 0);
    if (self->requestedState == BT_FALL_LAND) {
        self->m_blendDone = 1;
    }
}

// Update of body state 2D. Without an animation of its own the ped keeps the previous one.
// @fn 0x0048AF60 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallDie_0048AF60(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim == nullptr) {
        self->m_pCurAnim = self->m_pPrevAnim;
        self->m_pPrevAnim = nullptr;
        CurrentAnim(self)->flags |= ANIM_PLAYING;
        return;
    }
    if (self->m_skipBlend != 0) {
        CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
        return;
    }
    if ((CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
        // Sets blendAmount: the linker merged this setter with the one of TvGlitch_t.
        TvGlitch_t_SetHeight_0054FEA0((TvGlitch_t*)self->m_pPrevAnim, 1.0f);
    }
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
}

// Update of body state 2E. Blends only if the previous animation is fully blended in.
// @fn 0x0048AFD0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallDieDamage_0048AFD0(CPedBodyAnim_t* self)
{
    bool blend = self->m_pPrevAnim != nullptr && PreviousAnim(self)->blendAmount > 0.99f;
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, !blend);
}

// Update of body state 30. After an execution the next state starts without a blend.
// @fn 0x0048B000 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateUse_0048B000(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    if (self->currentState == BT_USE) {
        int32_t animId = self->animIds[BT_USE];
        if (animId >= BAT_USE_EXECUTE_BAG_JUMP && animId < BAT_USE_DEADBODY_PICKUP_FWD) {
            self->m_skipBlend = 1;
        }
    }
}

// Update of body state 31. Coming from another wall state the ped is leaving the wall: except for the
// quick transitions, the animation then plays backwards from its end.
// @fn 0x0048B040 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateWallTransition_0048B040(CPedBodyAnim_t* self)
{
    if (self->m_prevState < BT_WALL_TRANSITION || self->m_prevState > BT_WALL_FIRE) {
        CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
        self->m_skipBlend = 1;
        return;
    }

    bool starting = (CurrentAnim(self)->flags & ANIM_LINKED) == 0;
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    if (!starting) {
        return;
    }
    if (self->currentState == BT_WALL_TRANSITION
        && (self->animIds[BT_WALL_TRANSITION] == BAT_WALL_TRANSITION_QUICK
            || self->animIds[BT_WALL_TRANSITION] == BAT_WALL_TRANSITION_CROUCH_QUICK)) {
        return;
    }
    CAnimBlendAssociation* anim = CurrentAnim(self);
    CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime);
    CAnimBlendAssociation_SetSpeed_004AABA0(CurrentAnim(self), -1.0f, 0);
}

// Update of body state 32: standing, without a blend after a peek.
// @fn 0x0048B0D0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateWallStand1_0048B0D0(CPedBodyAnim_t* self)
{
    if (self->m_prevState == BT_WALL_PEEK) {
        self->m_skipBlend = 1;
    }
    CPedBodyAnim_t_UpdateStateStand1_0048A7E0(self);
}

// Update of body state 36: holds the peek until something other than peeking or firing is requested.
// Another wall state first plays the peek backwards to its start.
// @fn 0x0048B0F0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateWallPeek_0048B0F0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 1);

    int32_t requested = self->requestedState;
    if (requested != BT_WALL_FIRE) {
        self->m_blendDone = 0;
    }
    if (requested == BT_WALL_PEEK || requested == BT_WALL_FIRE) {
        return;
    }
    // Only the lowest number of the wall states is checked, so every later state counts too.
    if (requested > BT_WALL_TRANSITION) {
        CurrentAnim(self)->flags |= ANIM_PLAYING;
        CAnimBlendAssociation_SetSpeed_004AABA0(CurrentAnim(self), -1.0f, 0);
        if (CurrentAnim(self)->currentTime > 0.0f) {
            return;
        }
    }
    self->m_blendDone = 1;
}

// Update of body state 39: while the other ped of the carry stands too, keeps in time with it.
// @fn 0x0048B160 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDeadcarryStand_0048B160(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, self->m_prevState == BT_DEADCARRY_PICKUP);

    CPed* partner = AT(CPed*, self->m_pPed, 0x340);
    CPedBodyAnim_t* partnerAnim = partner->m_pBodyAnim;
    if (partnerAnim->currentState != BT_STAND1) {
        return;
    }
    // Its current anim, else the first blend anim, else the previous anim.
    void* anim = partnerAnim->m_pCurAnim;
    for (int i = 0; anim == nullptr && i < 4; i++) {
        anim = partnerAnim->m_pBlendAnims[i];
    }
    if (anim == nullptr) {
        anim = partnerAnim->m_pPrevAnim;
    }
    CAnimBlendAssociation_SetCurrentTime_004AAA10(CurrentAnim(self), ((CAnimBlendAssociation*)anim)->currentTime);
}

// Update of body state 41.
// @fn 0x0048B230 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDive_0048B230(CPedBodyAnim_t* self)
{
    AdvanceDive_00517140(self);
}

// Update of body state 42.
// @fn 0x0048B240 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDiveUp_0048B240(CPedBodyAnim_t* self)
{
    AdvanceDiveUp_005173E0(self);
}

// Update of body state 43.
// @fn 0x0048B250 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouchDown_0048B250(CPedBodyAnim_t* self)
{
    AdvanceCrouchDown_005166A0(self);
}

// Update of body state 4A.
// @fn 0x0048B260 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouchUp_0048B260(CPedBodyAnim_t* self)
{
    AdvanceCrouchUp_00515460(self);
}

// Update of body state 44.
// @fn 0x0048B270 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouch_0048B270(CPedBodyAnim_t* self)
{
    AdvanceCrouch_005166C0(self);
}

// Update of body state 46.
// @fn 0x0048B280 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouchIdle_0048B280(CPedBodyAnim_t* self)
{
    AdvanceCrouchIdle_00516710(self);
}

// Update of body state 47.
// @fn 0x0048B290 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouchTurn_0048B290(CPedBodyAnim_t* self)
{
    AdvanceCrouchTurn_00516760(self);
}
