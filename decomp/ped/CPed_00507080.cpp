// CPed: per-frame processing, collision filtering, picking up collectables, and the handlers of
// some body and torso states (called through the ped's state table) with their finish callbacks.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_FrameCounter_00697ED4;
extern CPlayer* g_Player_00789490;
extern uint8_t g_Unknown_0076F4BC;
extern uint8_t g_0076F4BD;
extern int32_t g_FootstepAlignDelayMs_00699924;  // 650 (?)
extern const Vec3 g_AxisY_006B3228;

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004F65A0 void(ecx)
void CCharacter_PreProcess_004F65A0(CPed* self);
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8050 void(ecx)
void CPed_UpdateHeading_004F8050(CPed* self);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x004F8AE0 void(ecx)
void CPed_DropAllInventory_004F8AE0(CPed* self);
// @abi 0x004F8B20 void(ecx,s0)
void CPed_SetUseable_004F8B20(CPed* self, void* useable);
// @abi 0x004F8D50 eax(ecx)
int32_t CPed_IsCarryingDeadBody_004F8D50(CPed* self);
// @abi 0x004F9500 al(ecx)
bool CPed_IsFallTimedOut_004F9500(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FAD30 void(ecx)
void CPed_UpdateCombatStanceTimer_004FAD30(CPed* self);
// @abi 0x004FC120 void(ecx,s0)
void CPed_AlignToWall_004FC120(CPed* self, int32_t a1);
// @abi 0x004FC840 eax(ecx)
int32_t CPed_PreProcessLedgeShape_004FC840(CPed* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004FF370 void(ecx,s0)
void CPed_StartSeparateCollisionMatrix_004FF370(CPed* self, int32_t a1);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x0042B011 void(ecx,s0)
void CPed_UpdateModelOffset_0042B011(CPed* self, int32_t a1);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately);
// @abi 0x00508680 void(ecx)
void CPed_MeleeAttackHitTest_00508680(CPed* self);
// @abi 0x00509180 void(ecx,s0:b)
void CPed_UpdateShadowGeometry_00509180(CPed* self, bool force);
// @abi 0x00514010 void(ecx)
void CPedPushback_t_Update_00514010(CPedPushback_t* self);
// @abi 0x00517B00 void(s0)
void LaunchJump_00517B00(CPed* ped);
// @abi 0x0051CCE0 eax(ecx,s0)
int32_t CAutoPed_StartIdle_0051CCE0(CAutoPed* self, void* direction);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x00474020 eax(ecx)
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

// The original also passes a range (float 00699194, 2.0) that the function never reads.
// @abi 0x004A1D40 eax(s0)
CUseable* FindNearestUsableEntity_004A1D40(CPed* ped);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x00525D60 void(s0,s1)
void Collectable_RecordNameFromType_00525D60(int32_t type, char* name);
// @abi 0x005726A0 eax(ecx,s0,s1)
CCollectable* CInventory_FindItemByTypeId_005726A0(CInventory* self, int32_t type, uint32_t* slot);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x00527200 void(ecx)
void CCollectable_DisableLightCone_00527200(CCollectable* self);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, void* hierarchy, int32_t a2);
// @abi 0x00427FD1 void(ecx)
void CWeaponCollectable_StartThirdAttack_00427FD1(CWeaponCollectable* self);
// @abi 0x00529360 void(ecx,s0)
void CWeaponCollectable_AttackAtPosition_00529360(CWeaponCollectable* self, const Vec4* position);
// @abi 0x00533720 void(ecx)
void CUseable_ReleaseUser_00533720(CUseable* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);

// @abi 0x00401FD0 eax(ecx)
int32_t CPedBodyAnim_t_IsInGrapple_00401FD0(CPedBodyAnim_t* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x00410BB5 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(CPedBodyAnim_t* self);
// The current body animation, or the first one still blending.
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x0048BE00 eax(ecx)
int32_t CPedBodyAnim_t_IsDraggingFromShadows_0048BE00(CPedBodyAnim_t* self);
// @abi 0x0048BEC0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
// @abi 0x0048CCC0 void(ecx)
void CPedBodyAnim_t_SetStateCombatStanceFireCharge_0048CCC0(CPedBodyAnim_t* self);
// @abi 0x0048CCE0 void(ecx,s0)
void CPedBodyAnim_t_SetStateGrab_0048CCE0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE80 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLand_0048CE80(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x004F7750 eax(ecx)
int32_t CPedBodyAnim_t_IsWallExecuteAnim_004F7750(CPedBodyAnim_t* self);
// @abi 0x0050C920 eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetFirstBlendAnim_0050C920(CPedBodyAnim_t* self);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
// @abi 0x007CDA20 void(ecx,s0)
void CPedBodyAnim_t_SetStateTurnBig_007CDA20(CPedBodyAnim_t* self, int32_t animId);

// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x007CEC70 eax(ecx,s0,s1)
int32_t CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(CPedTorsoAnim_t* self, int32_t crouching, int32_t second);
// @abi 0x007CED40 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CEDE0 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(CPedTorsoAnim_t* self, int32_t crouching);

// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x007D2530 void(ecx,s0)
void CEntityAnim_SetMoveRelativeFrame_007D2530(void* self, Frame_t* frame);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x005BB800 eax(ecx,s0)
int32_t Hierarchy_t_FindBoneIndex_005BB800(Clump_t* clump, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x00580050 st0(ecx,s0:4)
float Vec3_HorizontalAngleTo_00580050(const Vec4* self, Vec4 target);

// Finish callbacks that live in other files.
// @abi 0x0050DDC0 void(s0,s1)
void OnWallTransitionEnd_0050DDC0(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x0050E060 void(s0,s1)
void OnDeadCarryDropEnd_0050E060(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x0050E200 void(s0,s1)
void OnTorsoHolsterEnd_0050E200(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x00510DF0 void(s0,s1)
void OnDieEnd_00510DF0(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x00511060 void(s0,s1)
void OnDamageEnd_00511060(CAnimBlendAssociation* anim, CPed* ped);
}

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,

    ANIM_NONE = 0x820,  // keep the state's present animation
};

// CPed::pedFlags
enum : uint32_t {
    PED_FLAG_1 = 0x1,
    PED_FLAG_ITEM_CHANGED = 0x2,  // the attack, drop or weapon switch has been done (?)
    PED_FLAG_4 = 0x4,
    PED_FLAG_SEPARATE_MATRIX = 0x100,  // (?)
    PED_FLAG_200 = 0x200,
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_4000 = 0x4000,
    PED_FLAG_8000 = 0x8000,
    PED_FLAG_10000 = 0x10000,
    PED_FLAG_20000 = 0x20000,
    PED_FLAG_40000 = 0x40000,
    PED_FLAG_4000000 = 0x4000000,
    PED_FLAG_WALL_LEFT = 0x10000000,
    PED_FLAG_WALL_RIGHT = 0x20000000,
};

// CAnimBlendAssociation::flags
static const uint16_t ANIM_PLAYING = 0x2;

static const uint32_t ENTITY_FORCED_RENDER = 0x10;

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

static inline float TotalTime(const CAnimBlendAssociation* anim)
{
    return AT(float, anim->hierarchy, 0x10);
}

static inline int32_t CurrentAnimId(const CPedBodyAnim_t* bodyAnim)
{
    return bodyAnim->animIds[bodyAnim->currentState];
}

static inline CCharacterPhysics* Physics(CPed* ped)
{
    return (CCharacterPhysics*)ped->physics;
}

static inline void StopHorizontalMovement(CPed* ped)
{
    Physics(ped)->velocity[0] = 0.0f;
    Physics(ped)->velocity[2] = 0.0f;
}

static inline Frame_t* RootFrame(CPed* ped)
{
    return ((Clump_t*)ped->clump)->rootFrame;
}

static inline void UpdateFrame(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

static inline bool IsPlayer(const CPed* ped)
{
    return ped->classFlags == CLASS_PLAYER;
}

static inline bool IsWeapon(const CCollectable* item)
{
    return item != nullptr && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON;
}

// True for weapon classes 0 and 1.
static inline bool IsWeaponClass0Or1(CWeapon* weapon)
{
    return CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1;
}

// Starts a big turn on the spot. The sign of the angle gives the side; the target heading is the
// present heading plus the pending turn. The player has turns of its own.
// @fn 0x00507080 void(ecx,s0,s1,s2)
extern "C" void CPed_StartTurnAnim_00507080(CPed* self, float angle, int32_t turnRound, int32_t playerTurnRound)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    AT(float, self, 0x688) = angle;
    if (bodyAnim->currentState == 0x37) {
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
        if (TotalTime(anim) <= anim->currentTime) {
            CPed_LeaveWallCover_00505360(self, 0, 1);
        }
    }
    if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0) == 0) {
        if (IsPlayer(self)) {
            ((CPlayer*)self)->playerFlags &= ~0x10000u;
        }
        return;
    }
    if (IsPlayer(self)) {
        CPlayer_ClearLockTarget_005A7150((CPlayer*)self);
    }
    if (self->m_pBodyAnim->currentState == 4) {
        return;
    }

    int32_t timedState = 0;
    PedCondition_t* condition = (PedCondition_t*)((CAutoPed*)self)->aiTimers;
    if (condition != nullptr) {
        timedState = PedCondition_t_IsTimedStateActive_00474020(condition);
    }
    AT(float, self, 0x684) = self->heading;
    AT(float, self, 0x680) = (float)((double)self->turnDelta + self->heading);

    int32_t turnAnim;
    if (IsPlayer(self)) {
        if (playerTurnRound != 0) {
            turnAnim = 0x18;
        } else {
            turnAnim = angle < 0.0f ? 0x11 : 0x10;
        }
    } else if (turnRound != 0) {
        turnAnim = angle < 0.0f ? 0x17 : 0x16;
    } else if (angle < 0.0f) {
        turnAnim = timedState != 0 ? 0x15 : 0x13;
    } else {
        turnAnim = timedState != 0 ? 0x14 : 0x12;
    }
    CPedBodyAnim_t_SetStateTurnBig_007CDA20(self->m_pBodyAnim, turnAnim);

    if (IsPlayer(self)) {
        bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->requestedState != bodyAnim->currentState) {
            bodyAnim->m_lockedState = bodyAnim->requestedState;
        }
    }
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 1);
}

// Whether the ped passes through what it touched: collectables, objects of some types when it is
// down or dead, and peds that are down or dead. A ped in a wall, grapple or fallen state is still
// touched but gives no response. Walking into a living ped takes the player out of wall cover.
// @fn 0x0050BC10 eax(ecx,s0,s1)
extern "C" int32_t CPed_IgnoreCollisionWith_0050BC10(CPed* self, ColResult_t* contact, CEntity* other)
{
    if (other == nullptr) {
        return 0;
    }
    if ((other->classFlags & 0x1001) == 0x1001) {
        return 1;
    }
    if ((((CTypeData*)other->typeData)->flags & 0x10000) != 0) {
        if (CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim) != 0 || self->health <= 0.0f ||
            (self->blockedCount != 0 && g_0076F4BD != 0)) {
            return 1;
        }
    }

    if ((other->classFlags & 7) != 7) {  // not a ped
        if (AT(int32_t, self, 0x424) != 0) {
            return 1;
        }
        CEntity* hit = contact->hitKind == 8 ? contact->entity : nullptr;
        return hit == other && other->health < 0.0f;
    }

    CPed* ped = (CPed*)other;
    if ((ped->flags308 & 1) != 0) {
        return 0;
    }
    if (ped->health <= 0.0f && !IsPlayer(ped)) {
        return 1;
    }
    if (CPedBodyAnim_t_IsFallenOrDying_00427261(ped->m_pBodyAnim) != 0 && ped->m_pBodyAnim->currentState != 0x2F) {
        return 1;
    }
    CEntity* hit = contact->hitKind == 8 ? contact->entity : nullptr;
    if (hit == ped) {
        CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
        if (CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) != 0 ||
            CPedBodyAnim_t_IsInGrapple_00401FD0(bodyAnim) != 0 || Sub_004F6300(ped) != 0 ||
            ped->m_pBodyAnim->currentState == 0x2F) {
            contact->noResponse = 1;
        }
    }
    if (IsPlayer(self) && self->m_pBodyAnim->currentState == 0x37 &&
        CPedBodyAnim_t_IsWallExecuteAnim_004F7750(self->m_pBodyAnim) == 0) {
        CPed_LeaveWallCover_00505360(self, 0, 1);
    }
    return 0;
}

static inline void ForceRenderThisFrame(CPed* self)
{
    self->flags |= ENTITY_FORCED_RENDER;
    self->forcedRenderFrame = g_FrameCounter_00697ED4;
}

// First half of the ped's frame: heading, useable object in reach, body state, push from outside,
// a pending jump, and the offset between model and collision.
// @fn 0x0050BD90 void(ecx)
extern "C" void CPed_PreProcess_0050BD90(CPed* self)
{
    if ((self->pedFlags & PED_FLAG_4000000) != 0) {
        return;
    }
    if (g_Unknown_0076F4BC == 0 && (self->flags308 & 1) != 0) {
        ForceRenderThisFrame(self);
    }
    CPed_UpdateShadowGeometry_00509180(self, false);

    if (self->health > 0.0f) {
        CPed_UpdateHeading_004F8050(self);
        CUseable* useable = (CUseable*)self->useable;
        if (useable == nullptr || useable->user != self) {
            CUseable* nearest = nullptr;
            if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0) != 0 || self->pedState == 0x13) {
                nearest = FindNearestUsableEntity_004A1D40(self);
            }
            CPed_SetUseable_004F8B20(self, nearest);
        }
        CallThis<void>(VFUNC(self, 0x1AC), self);  // UpdateBodyState
    } else if (CPed_IsCarryingDeadBody_004F8D50(self) != 0) {
        ForceRenderThisFrame(self);
    }

    CCharacter_PreProcess_004F65A0(self);
    float* extraVelocity = &AT(float, self, 0x354);
    float* velocity = Physics(self)->velocity;
    Vec3_Add_0060D800(velocity, velocity, extraVelocity);
    CPed_PreProcessLedgeShape_004FC840(self);
    CPedPushback_t_Update_00514010(self->pushback);
    extraVelocity[0] = 0.0f;
    extraVelocity[1] = 0.0f;
    extraVelocity[2] = 0.0f;
    extraVelocity[3] = 0.0f;
    if (AT(int32_t, self, 0x3CC) != 0) {
        LaunchJump_00517B00(self);
        AT(int32_t, self, 0x3CC) = 0;
    }
    CPed_UpdateModelOffset_0042B011(self, 1);
    CPed_UpdateCombatStanceTimer_004FAD30(self);
    self->lastAttacker = nullptr;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_8000, 0);
}

// Puts a collectable of the given type in the ped's hand: nothing to do when it is held already,
// a slot switch when it is in the inventory, else (if allowed) a new one is made and given.
// @fn 0x0050C630 eax(ecx,s0,s1)
extern "C" int32_t CPed_AddCollectable_0050C630(CPed* self, int32_t type, int32_t createIfMissing)
{
    uint32_t slot;
    CCollectable* owned = CInventory_FindItemByTypeId_005726A0((CInventory*)self->inventory, type, &slot);
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr &&
        CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == type) {
        return 1;
    }
    if (owned != nullptr) {
        return CPed_SwitchToInventorySlot_00506BE0(self, (int32_t)slot, 0);
    }
    if (createIfMissing != 0) {
        char recordName[40];
        Collectable_RecordNameFromType_00525D60(type, recordName);
        CEntity* item = CreateEntity_004E12A0(FindTypeData_00410435(recordName));
        if (CallThis<int32_t>(VFUNC(item, 0x78), item, self, (int32_t)0, (int32_t)1, (int32_t)0) != 0) {
            return 1;
        }
        // The message is built and never shown. It does not fit the original's 64-byte buffer, which
        // would end the game through the stack check; the buffer is larger here.
        char message[512];
        sprintf(message,
                "not able to add collectable, for entity: %s, you are trying to add more than 1 pickup item into 1 "
                "holster slot!",
                self->name);
        CallThis<void>(VFUNC(item, 0x0), item, (int32_t)1);  // delete
    }
    return 0;
}

// Standing. After coming to rest from a move, movement is measured relative to a foot bone: 436
// during the part of the animation given in the type data, 400 for the rest.
// @fn 0x0050C990 void(ecx)
extern "C" void CPed_UpdateBodyStand_0050C990(CPed* self)
{
    if (self->m_pBodyAnim->m_blendDone != 0) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, self->pedState >= 10 || (self->pedFlags & PED_FLAG_200) != 0);
    StopHorizontalMovement(self);
    if (!IsPlayer(self) || (((CPlayer*)self)->playerFlags & 0x40000) == 0) {
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    }
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if ((self->flags & 0x11) == 0 || bodyAnim->m_blendDone != 0 ||
        (bodyAnim->m_prevState != 6 && bodyAnim->m_prevState != 7)) {
        self->moveStartTime = g_GameTimeMs_006ECE6C;
        return;
    }
    if ((int32_t)(g_GameTimeMs_006ECE6C - self->moveStartTime) <= g_FootstepAlignDelayMs_00699924 ||
        (self->pedFlags & PED_FLAG_4) != 0) {
        return;
    }

    float phaseStart = AT(float, self->typeData, 0x13BC);
    float phaseEnd = AT(float, self->typeData, 0x13C0);
    if (phaseStart == phaseEnd) {
        return;
    }
    int32_t boneId = 0x400;
    CAnimBlendAssociation* anim = CPedBodyAnim_t_GetFirstBlendAnim_0050C920(bodyAnim);
    if (anim != nullptr) {
        float phase = (float)((double)anim->currentTime / TotalTime(anim));
        bool inRange;
        if (phaseEnd > phaseStart) {
            inRange = phase >= phaseStart && phase < phaseEnd;
        } else {  // the range runs over the end of the loop
            inRange = phase >= phaseStart || phase < phaseEnd;
        }
        if (inRange) {
            boneId = 0x436;
        }
    }
    int32_t bone = Hierarchy_t_FindBoneIndex_005BB800((Clump_t*)self->clump, boneId);
    CEntityAnim_SetMoveRelativeFrame_007D2530(self->entityAnim, ((Frame_t**)self->boneNodes)[bone]);
}

// Kicking (or stamping): the attack is launched once, when the animation passes the shot's time.
// @fn 0x0050CC80 void(ecx)
extern "C" void CPed_UpdateBodyKick_0050CC80(CPed* self)
{
    int32_t kickAnim = self->m_pBodyAnim->animIds[18];
    bool thirdAttack = false;
    CWeapon* shot = nullptr;
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (IsWeapon(item)) {
        if (kickAnim >= 0x46D) {
            shot = (CWeapon*)item->thirdShot;
            thirdAttack = true;
        } else {
            shot = (CWeapon*)item->secondaryShot;
        }
    }
    // Without a weapon in hand this reads through a null pointer, as in the original.
    float hitTime = kickAnim == 0x467 ? AT(float, shot->typeData, 0x64) : AT(float, shot->typeData, 0x60);
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->animIds[18] == 0x466 || bodyAnim->animIds[18] == 0x467) {
        hitTime = 0.3f;
    }

    if (hitTime < GetActiveAnim(bodyAnim)->currentTime) {
        if ((self->pedFlags & PED_FLAG_1) == 0) {
            if (IsWeapon(item)) {
                if (thirdAttack) {
                    CWeaponCollectable_StartThirdAttack_00427FD1(item);
                } else {
                    CWeaponCollectable_AttackAtPosition_00529360(item, nullptr);
                }
                if (IsPlayer(self)) {
                    aAI_EntityInterface_NullStub_ret4_004670B0(1);
                }
            }
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 1);
        }
    } else {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 0);
    }
    CPed_StopTorsoAction_004FE010(self, 1);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
}

// Moving along a wall: follows the wall, notes the side the ped faces, and leaves the wall when
// the stick is pulled back.
// @fn 0x0050D2C0 void(ecx)
extern "C" void CPed_UpdateBodyWallMove_0050D2C0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
    self->m_pBodyAnim->m_wantedDirX = self->moveX;
    self->m_pBodyAnim->m_wantedDirZ = self->moveY;

    int32_t pedState = self->pedState;
    if (pedState == 0x11 || pedState == 0xD || pedState == 0xA || pedState == 0xE) {
        int32_t atWallEnd;  // set by FindWallCover
        int32_t foundWall = CallThis<int32_t>(VFUNC(self, 0x1A8), self, &atWallEnd, (int32_t)0);  // FindWallCover
        CPed_SetPedState_004F84F0(self, atWallEnd != 0 ? 0xE : 0xA);
        if (foundWall != 0) {
            CPed_AlignToWall_004FC120(self, 0);
        }
    }

    switch (CurrentAnimId(self->m_pBodyAnim)) {
    case 0x7B7:
    case 0x7B9:
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_WALL_LEFT, 1);
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_WALL_RIGHT, 0);
        if ((self->pedFlags & PED_FLAG_10000) != 0) {
            ((CEntityAnim*)self->entityAnim)->applyMovement = false;
        }
        break;
    case 0x7B8:
    case 0x7BA:
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_WALL_LEFT, 0);
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_WALL_RIGHT, 1);
        if ((self->pedFlags & PED_FLAG_20000) != 0) {
            ((CEntityAnim*)self->entityAnim)->applyMovement = false;
        }
        break;
    }

    if (self->moveY < -0.6f) {
        CPed_LeaveWallCover_00505360(self, 1, 0);
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (torso->m_state == 0xC || torso->m_state == 0xD) {
        float bodyTime = GetActiveAnim(self->m_pBodyAnim)->currentTime;
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)torso->m_pCurAnim, bodyTime);
    }
    AT(float, self, 0x3A8) = 0.0f;
}

// Charging an attack: the torso animation runs once it is blended in, with the body in step, and
// the held melee weapon is told each frame.
// @fn 0x0050D560 void(ecx)
extern "C" void CPed_UpdateTorsoFireCharge_0050D560(CPed* self)
{
    CAnimBlendAssociation* torsoAnim = TorsoAnim(self);
    CAnimBlendAssociation_SetSpeed_004AABA0(torsoAnim, torsoAnim->blendAmount < 0.99f ? 0.0f : 1.0f, 0);
    CPed_SetCombatStanceTimer_00503280(self, 1);

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState == 0x1F) {
        float time = torsoAnim->currentTime;
        float bodyTotalTime = TotalTime(GetActiveAnim(bodyAnim));
        if (bodyTotalTime < time) {
            time = bodyTotalTime;
        }
        CAnimBlendAssociation_SetCurrentTime_004AAA10(GetActiveAnim(bodyAnim), time);
    } else if (CPedBodyAnim_t_IsMoving_00420320(bodyAnim) == 0 && torsoAnim->currentTime < 0.1f &&
               self->m_pBodyAnim->currentState != 0x37) {
        CPedBodyAnim_t_SetStateCombatStanceFireCharge_0048CCC0(self->m_pBodyAnim);
        CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
    }

    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 1);
    if (CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0) {
        CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        CallThis<void>(VFUNC(item, 0x8C), item, (int32_t)1, (int32_t)0, (int32_t)0);
    }
}

// Grabbing: puts the body in the grab state at the start, and tests for a hit once, when the
// animation reaches the weapon's grab time.
// @fn 0x0050D6F0 void(ecx)
extern "C" void CPed_UpdateTorsoGrab_0050D6F0(CPed* self)
{
    CWeapon* weapon = (CWeapon*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->primaryShot;
    if (weapon == nullptr || !IsWeaponClass0Or1(weapon)) {
        return;
    }
    float time = TorsoAnim(self)->currentTime;
    CWeaponTypeData* weaponData = weapon->typeData;
    if (self->m_pBodyAnim->currentState != 0x22 && time < 0.2f &&
        CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0) {
        int32_t grabAnim = self->m_pTorsoAnim->stateAnim[10] == 0xA8 ? 0x4F6 : 0x4F7;
        CPedBodyAnim_t_SetStateGrab_0048CCE0(self->m_pBodyAnim, grabAnim);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    }

    if ((self->pedFlags & PED_FLAG_40000) != 0) {
        return;
    }
    if (time >= AT(float, weaponData, 0xA0)) {
        if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
            CPed_MeleeAttackHitTest_00508680(self);
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
        }
    } else {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 0);
    }
}

// Holding an item: keeps the torso in step with a body in combat stance, or switches off the
// item's light cone.
// @fn 0x0050DA90 void(ecx)
extern "C" void CPed_UpdateTorsoHold_0050DA90(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (self->m_pBodyAnim->currentState == 0x1C && item != nullptr && item->classFlags == CLASS_WEAPON &&
        IsWeaponClass0Or1((CWeapon*)item->primaryShot)) {
        float bodyTime = CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->currentTime;
        CAnimBlendAssociation* torsoAnim = TorsoAnim(self);
        if (TotalTime(torsoAnim) >= bodyTime) {
            CAnimBlendAssociation_SetCurrentTime_004AAA10(torsoAnim, bodyTime);
        }
    } else if (CPed_IsHoldingItemType6_004F8AA0(self) == 0 && item != nullptr &&
               AT(int32_t, item->typeData, 0x2B0) != 0) {
        CCollectable_DisableLightCone_00527200(item);
    }
}

// Finish callback of the animations that step out from a wall to fire. Run to its end, the ped
// stays at the firing position beside the corner; run back to its start, it takes up its old
// position and holds against the wall again.
// @fn 0x0050DE70 void(s0,s1)
extern "C" void OnWallFireEnd_0050DE70(CAnimBlendAssociation* anim, CPed* ped)
{
    CallThis<void>(VFUNC(ped, 0x1C4), ped);  // FinishWeaponSwitch
    const Vec4* wallPosition = &AT(Vec4, ped, 0x384);

    if ((double)TotalTime(anim) - (double)0.01f < anim->currentTime) {
        if (CPed_IsHoldingMeleeWeapon_004FDFC0(ped) == 0 &&
            (CCharacter_GetCurrentInventoryItem_00421A6F(ped) == nullptr ||
             CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(ped)) != 0x6E) &&
            CurrentAnimId(ped->m_pBodyAnim) < 0x7CF) {
            Vec4 position = *wallPosition;
            const Vec4* sideStep = &AT(Vec4, ped, 0x394);
            if (CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(ped->m_pBodyAnim) != 0) {
                Vec3_Add_0060D800(&position, &position, sideStep);
            } else {
                Vec3_Sub_0060D830(&position, &position, sideStep);
            }
            RootFrame(ped)->local.m[3][0] = position.x;
            RootFrame(ped)->local.m[3][2] = position.z;
        }
        if (AT(int32_t, ped, 0x3AC) != 0) {
            float heading = (float)((double)AT(float, ped, 0x3A8) + AT(float, ped, 0x3A4));
            CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // SetHeading
        }
        return;
    }

    if (CurrentAnimId(ped->m_pBodyAnim) < 0x7CF) {
        *(Vec4*)RootFrame(ped)->local.m[3] = *wallPosition;
    }
    CallThis<void>(VFUNC(ped, 0x1C0), ped, AT(float, ped, 0x3A4), (int32_t)1);  // SetHeading
    if ((ped->pedFlags & PED_FLAG_WALL_LEFT) != 0) {
        CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(ped->m_pTorsoAnim, 0);
    } else if ((ped->pedFlags & PED_FLAG_WALL_RIGHT) != 0) {
        CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(ped->m_pTorsoAnim, 0);
    } else {
        CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(ped->m_pTorsoAnim, 0, 0);
    }
    if (ped->m_pTorsoAnim->m_state == 0) {
        CPedTorsoAnim_t_ForceStateChange_00493740(ped->m_pTorsoAnim, 1);
    }
    CEntityAnim_Update_004033CC(ped->entityAnim, ped);
    if (IsPlayer(ped)) {
        ((CPlayer*)ped)->playerFlags &= ~0x4000u;
    }
}

// Going into or out of wall cover: the ped's velocity is cleared each frame, so only the animation moves it.
// @fn 0x0050F350 void(ecx)
extern "C" void CPed_UpdateBodyWallTransition_0050F350(CPed* self)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(self->m_pBodyAnim),
                                                     (word_t)&OnWallTransitionEnd_0050DDC0, (word_t)self);
    CallThis<void>(VFUNC(self->physics, 0x44), self->physics);  // ZeroVelocity

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState != 0x31 || (bodyAnim->animIds[0x31] != 0x7A9 && bodyAnim->animIds[0x31] != 0x7AC)) {
        int32_t atWallEnd;  // not used
        CallThis<int32_t>(VFUNC(self, 0x1A8), self, &atWallEnd, (int32_t)0);  // FindWallCover
        CPed_AlignToWall_004FC120(self, 1);
    }
    int32_t requestedState = self->m_pBodyAnim->requestedState;
    if (requestedState >= 0x31 && requestedState <= 0x37) {  // still at the wall
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 1);
        self->prevMoveMode = self->moveMode;
        self->moveMode = 0;
    } else {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 0);
    }
}

// Gives the collision a copy of the ped's present matrix and marks it with flag 100.
// 004FF610, reached by a tail jump from the function below.
static void StartCollisionMatrixCopy(CPed* self)
{
    if ((self->pedFlags & PED_FLAG_SEPARATE_MATRIX) != 0) {
        return;
    }
    if (self->collisionMatrix == nullptr) {
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix != nullptr) {
            for (int row = 0; row < 4; row++) {
                for (int column = 0; column < 4; column++) {
                    matrix->m[row][column] = 0.0f;
                }
            }
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        self->collisionMatrix = matrix;
        Matrix_SetIdentity_0057E390(matrix);
    }
    Matrix_t_operatorAssign_004ADEE0(self->collisionMatrix, &RootFrame(self)->local);
    AT(int32_t, self, 0x450) = 0;
    AT(int32_t, self, 0x444) = 0;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_SEPARATE_MATRIX, 1);
}

// Dropping a carried body.
// @fn 0x0050FBE0 void(ecx)
extern "C" void CPed_UpdateBodyDeadCarryDrop_0050FBE0(CPed* self)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(self->m_pBodyAnim),
                                                     (word_t)&OnDeadCarryDropEnd_0050E060, (word_t)self);
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->animIds[0x3C] == 0x7E1 && GetActiveAnim(bodyAnim)->currentTime > 0.4f) {
        StartCollisionMatrixCopy(self);
    }
}

// Putting an item away: the item's own animation follows the torso's, and the item changes when
// the time set in its type data has passed (the animation runs backwards here).
// @fn 0x00510640 void(ecx)
extern "C" void CPed_UpdateTorsoHolster_00510640(CPed* self)
{
    CAnimBlendAssociation* torsoAnim = TorsoAnim(self);
    Hierarchy_t_FindBoneIndex_005BB800((Clump_t*)self->clump, 0x445);  // result not used
    CAnimBlendAssociation_SetFinishCallback_004AADD0(TorsoAnim(self), (word_t)&OnTorsoHolsterEnd_0050E200,
                                                     (word_t)self);
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item == nullptr) {
        return;
    }
    if (TorsoAnim(self)->blendAmount > 0.99f) {
        void* itemHolsterAnim = AT(void*, item, 0x1F4);
        if (itemHolsterAnim != nullptr) {
            CCollectable_PlayAnim_00528B90(item, itemHolsterAnim, 0);
        }
        if (item->animAssociation != nullptr) {
            CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)item->animAssociation,
                                                          torsoAnim->currentTime);
            CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)item->animAssociation, 0.0f, 0);
        }
        if (torsoAnim->currentTime <= AT(float, item->typeData, 0x220)) {
            if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
                OnTorsoHolsterEnd_0050E200(TorsoAnim(self), self);
                TorsoAnim(self)->callbackArg = nullptr;
                if (self->m_pTorsoAnim->m_state == 0x10) {
                    CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
                }
            }
            return;
        }
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 0);
}

// Finish callback of using an object. After animations 795 to 79A, or dragging someone from the
// shadows, normal collision is restored and the physics woken with no velocity; after dragging the
// ped is also moved to where its bone 3E8 has ended up, facing the same way.
// @fn 0x005116B0 void(s0,s1)
extern "C" void OnUseEnd_005116B0(CAnimBlendAssociation* anim, CPed* ped)
{
    if (ped->useable != nullptr) {
        CUseable_ReleaseUser_00533720((CUseable*)ped->useable);
    }
    if (CCharacter_GetCurrentInventoryItem_00421A6F(ped) != nullptr &&
        CCharacter_GetCurrentInventoryItem_00421A6F(ped)->animAssociation != nullptr) {
        CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(ped));
    }

    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    int32_t useAnim = bodyAnim->animIds[0x30];
    bool movedByAnim = bodyAnim->currentState == 0x30 && useAnim >= 0x795 && useAnim <= 0x79A;
    if (!movedByAnim && CPedBodyAnim_t_IsDraggingFromShadows_0048BE00(bodyAnim) == 0) {
        return;
    }

    if (CPedBodyAnim_t_IsDraggingFromShadows_0048BE00(ped->m_pBodyAnim) != 0) {
        Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, 0x3E8);
        UpdateFrame(bone);
        Vec4 position = *(const Vec4*)bone->world.m[3];
        position.y = RootFrame(ped)->local.m[3][1];  // keep the height
        UpdateFrame(bone);
        Vec4 forward = *(const Vec4*)bone->world.m[0];
        float heading = Vec3_HorizontalAngleTo_00580050(&forward, Vec4{0.0f, 0.0f, 1.0f, 0.0f});
        ped->m_pBodyAnim->m_skipBlend = 1;
        CallThis<void>(VFUNC(ped, 0x3C), ped, &position, (int32_t)1);  // SetPosition
        *(Vec4*)RootFrame(ped)->local.m[2] = forward;
        CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // SetHeading
        CAutoPed_StartIdle_0051CCE0((CAutoPed*)ped, &forward);
    }
    CPed_SetPedFlag_004F95C0(ped, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(ped, PED_FLAG_800, 0);
    ((CColData*)ped->collisionObject)->useBoxTest = 0;
    CallThis<void>(VFUNC(ped->physics, 0x44), ped->physics);  // ZeroVelocity
    CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);  // Wake
    CColData* colData = (CColData*)ped->collisionObject;
    colData->disabled &= 0xFE;
    colData->ignoreEntities = 0;
    CColData_CollideAllEntities_004D0F00((CColData*)ped->collisionObject);
    ped->ledgeShapeForced = 0;
    ped->inputs[7] = 1;
}

// Works out from three body bones whether the ped lies (or falls) face down or on its back, which
// picks the matching get-up animation.
// @fn 0x005118E0 void(ecx)
extern "C" void CPed_UpdateLiesForwards_005118E0(CPed* self)
{
    Frame_t* base = CPed_GetBoneNode_004F7E00(self, 0x446);
    Frame_t* boneA = CPed_GetBoneNode_004F7E00(self, 0x3EB);
    Frame_t* boneB = CPed_GetBoneNode_004F7E00(self, 0x421);
    UpdateFrame(base);
    UpdateFrame(boneA);
    UpdateFrame(boneB);

    Vec3 toA = {0.0f, 0.0f, 0.0f};
    Vec3 toB = {0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toA, boneA->world.m[3], base->world.m[3]);
    Vec3_Sub_0060D830(&toB, boneB->world.m[3], base->world.m[3]);
    Vec3 normal = {0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&normal, &toB, &toA);
    bool liesForwards = Vec3_Dot_0060D8E0(&g_AxisY_006B3228, &normal) > 0.0f;
    self->m_pBodyAnim->m_liesForwards = liesForwards;
}

// Taking damage: stands still, and stops the torso's action unless the damage animation is one
// that leaves the arms free.
// @fn 0x00511A30 void(ecx)
extern "C" void CPed_UpdateBodyDamage_00511A30(CPed* self)
{
    if (CPedBodyAnim_t_IsExecuteDamage_007CD8D0(self->m_pBodyAnim) != 0) {
        CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(self->m_pBodyAnim),
                                                         (word_t)&OnDamageEnd_00511060, (word_t)self);
    }
    if (AT(uint8_t, g_Player_00789490, 0x102C) != 0 && AT(CPlayer*, self, 0x32C) == g_Player_00789490) {
        CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->flags |= 0x800;
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
    Physics(self)->feetFrictionEnabled = 1;
    StopHorizontalMovement(self);

    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    int32_t wasDisabled = torso->disabled;
    int32_t damageAnim = self->m_pBodyAnim->animIds[13];
    bool stopTorso = wasDisabled == 0;
    if (stopTorso && IsPlayer(self) && torso->m_state >= 0x10 && torso->m_state <= 0x13) {
        stopTorso = false;
    }

    if (damageAnim >= 0x245 && damageAnim <= 0x292) {
        if (CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->currentTime >= 0.33f) {
            // Late enough to attack out of it.
            if (self->inputs[14] != 0 && self->inputs[7] == 0 && self->inputs[8] == 0) {
                torso->disabled = 0;
            }
            stopTorso = false;
        }
    } else if (damageAnim >= 0x293 && damageAnim <= 0x295) {
        // The original also excludes 268 and 269 here, which the range above already covers.
        stopTorso = false;
    }
    if (stopTorso) {
        CPed_StopTorsoAction_004FE010(self, 1);
    }

    if (wasDisabled == 0 && self->m_pTorsoAnim->disabled != 0) {
        CEntityAnim_Update_004033CC(self->entityAnim, self);
    }
    CPed_SetCombatStanceTimer_00503280(self, 0);
}

// Dying: ends at once when the animation has stopped; else keeps the collision apart from the
// model while the body falls, and drops what the ped carried.
// @fn 0x00511BF0 void(ecx)
extern "C" void CPed_UpdateBodyDie_00511BF0(CPed* self)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if ((GetActiveAnim(bodyAnim)->flags & ANIM_PLAYING) == 0) {
        OnDieEnd_00510DF0(GetActiveAnim(bodyAnim), self);
        return;
    }
    if (bodyAnim->currentState != 0x2F) {
        CAnimBlendAssociation_SetFinishCallback_004AADD0(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim),
                                                         (word_t)&OnDieEnd_00510DF0, (word_t)self);
    }
    Physics(self)->feetFrictionEnabled = 1;

    bodyAnim = self->m_pBodyAnim;
    if ((GetActiveAnim(bodyAnim)->flags & ANIM_PLAYING) != 0) {
        int32_t animId = CurrentAnimId(bodyAnim);
        if (animId != 0x5C1 && animId != 0x5C0) {
            CPed_StartSeparateCollisionMatrix_004FF370(self, 1);
        }
    }
    CPed_StopTorsoAction_004FE010(self, 1);
    if (self->m_pBodyAnim->currentState != 0x2D || self->m_pBodyAnim->animIds[0x2D] < 0x5C7) {
        CPed_UpdateLiesForwards_005118E0(self);
    }
    if (CPedBodyAnim_t_IsExecuteDeath_0048BEC0(self->m_pBodyAnim) != 0) {
        if ((self->pedFlags & PED_FLAG_1) == 0) {
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 1);
        }
    } else if (!IsPlayer(self)) {
        CPed_DropAllInventory_004F8AE0(self);
    }
    self->flags |= 1;
}

// Knocked off its feet and flying: lands when it touches the ground or after too long in the air.
// @fn 0x00511D80 void(ecx)
extern "C" void CPed_UpdateBodyFallLaunch_00511D80(CPed* self)
{
    CCharacterPhysics* physics = Physics(self);
    StopHorizontalMovement(self);
    CPed_StopTorsoAction_004FE010(self, 1);
    CPed_StartSeparateCollisionMatrix_004FF370(self, 1);
    physics->feetFrictionEnabled = 1;
    CPed_UpdateLiesForwards_005118E0(self);

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t animId = CurrentAnimId(bodyAnim);
    if (animId == 0x57C || animId == 0x57B || animId == 0x580 || animId == 0x57F) {
        AT(uint8_t, bodyAnim, 0x1A5) = 0;
    }
    if (self->scale314 == 0.0f) {
        self->scale314 = AT(float, self->typeData, 0x1390);
        if (self->scale314 < 2.0f) {
            self->scale314 = 2.0f;
        }
    }
    if ((self->m_pBodyAnim->m_blendDone != 0 && physics->hasGroundContact != 0) ||
        CPed_IsFallTimedOut_004F9500(self)) {
        CPedBodyAnim_t_SetStateFallLand_0048CE80(self->m_pBodyAnim, ANIM_NONE);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    }
    if (!IsPlayer(self) && self->health <= 0.0001f) {
        CPed_DropAllInventory_004F8AE0(self);
    }
    StopHorizontalMovement(self);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 1);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
    CPed_SetCombatStanceTimer_00503280(self, 0);
    self->flags |= 1;
}
