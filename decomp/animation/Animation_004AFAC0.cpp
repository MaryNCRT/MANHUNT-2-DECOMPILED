// Small questions about what a ped's body and torso animations are doing (wall cover, crouching,
// aiming, executions...), the per-frame crouch steps, and helpers that turn single bones for aiming.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BoneAxisMap_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_MOVE1 = 0x06,
    BT_MOVE2 = 0x07,
    BT_PEEK = 0x0F,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_USE = 0x30,
    BT_WALL_MOVE1 = 0x34,
    BT_WALL_MOVE2 = 0x35,
    BT_WALL_PEEK = 0x36,
    BT_WALL_FIRE = 0x37,
    BT_CROUCH_DOWN = 0x43,
    BT_CROUCH = 0x44,
    BT_CRAWL = 0x45,
    BT_CROUCH_IDLE = 0x46,
    BT_CROUCH_TURN = 0x47,
    BT_CROUCH_TURN_180 = 0x48,
    BT_CROUCH_SIDESTEP = 0x49,
    BT_CROUCH_UP = 0x4A,
};

// Body animations; the names are the game's own BAT_ strings.
enum BodyAnim : int32_t {
    BAT_MOVE_GUN_FORWARDS = 0x4D,
    BAT_MOVE_DEADBODY_FORWARDS = 0x55,  // then backwards, left
    BAT_MOVE_DEADBODY_RIGHT = 0x58,
    BAT_MOVE_DEADBODY_FORWARDS_GAS = 0x59,  // then backwards, left
    BAT_MOVE_DEADBODY_RIGHT_GAS = 0x5C,
    BAT_PEEK_L = 0x45B,
    BAT_PEEK_R = 0x45C,
    BAT_PEEK_L_SNEAK = 0x45D,
    BAT_PEEK_R_SNEAK = 0x45E,
    BAT_COMBAT_STANCE_FIRE_OBSTRUCT_MELEE = 0x4ED,  // then 1HANDEDGUN
    BAT_COMBAT_STANCE_FIRE_OBSTRUCT_2HANDEDGUN = 0x4EF,
    BAT_USE_EXECUTE_BAG_JUMP = 0x6CB,
    BAT_WALL_TRANSITION_LEFT = 0x7A7,
    BAT_WALL_TRANSITION_RIGHT = 0x7A8,
    BAT_WALL_TRANSITION_QUICK = 0x7A9,
    BAT_WALL_TRANSITION_CROUCH_LEFT = 0x7AA,
    BAT_WALL_TRANSITION_CROUCH_RIGHT = 0x7AB,
    BAT_WALL_TRANSITION_CROUCH_QUICK = 0x7AC,
    BAT_WALL_TRANSITION_CROUCH2 = 0x7AD,
    BAT_WALL_TRANSITION_CROUCH_180 = 0x7AE,
    BAT_WALL_CROUCH_TO_CROUCH = 0x7AF,
    BAT_WALL_STAND_LEFT = 0x7B1,
    BAT_WALL_STAND_RIGHT = 0x7B2,
    BAT_WALL_CROUCH_LEFT = 0x7B5,
    BAT_WALL_CROUCH_RIGHT = 0x7B6,
    BAT_WALL_MOVE_LEFT = 0x7B7,
    BAT_WALL_MOVE_RIGHT = 0x7B8,
    BAT_WALL_MOVE_CROUCH_LEFT = 0x7B9,
    BAT_WALL_MOVE_CROUCH_RIGHT = 0x7BA,
    // The peeks come in threes: unarmed, one-handed, two-handed.
    BAT_WALL_PEEK_LEFT = 0x7BB,
    BAT_WALL_PEEK_LEFT_TWOHANDED = 0x7BD,
    BAT_WALL_PEEK_RIGHT = 0x7BE,
    BAT_WALL_PEEK_RIGHT_TWOHANDED = 0x7C0,
    BAT_WALL_PEEK_CROUCH_LEFT = 0x7C1,
    BAT_WALL_PEEK_CROUCH_LEFT_TWOHANDED = 0x7C3,
    BAT_WALL_PEEK_CROUCH_RIGHT = 0x7C4,
    BAT_WALL_PEEK_CROUCH_RIGHT_TWOHANDED = 0x7C6,
    BAT_USE_EXECUTE_WALL_LEFT = 0x7CB,
    BAT_USE_EXECUTE_WALL_RIGHT = 0x7CC,
};

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_AIM1 = 0x01,
    TT_AIM2 = 0x02,
    TT_FIRE = 0x03,
    TT_FIRE_CHARGE1 = 0x04,
    TT_FIRE_CHARGE2 = 0x05,
    TT_HOLD1 = 0x0C,
    TT_HOLD2 = 0x0D,
    TT_RELOAD1 = 0x12,
    TT_RELOAD2 = 0x13,
    TT_IDLE1 = 0x1B,
    TT_IDLE2 = 0x1C,
    TT_IDLELOOP1 = 0x1D,
    TT_IDLELOOP2 = 0x1E,
};

// Torso animations; the names are the game's own TAT_ strings.
enum TorsoAnim : int32_t {
    TAT_AIM_ZOOM_NAILGUN = 0x0F,   // first of the zoomed aims
    TAT_FIRE_ZOOM_NAILGUN = 0x46,  // first of the zoomed shots
    TAT_HOLD_WALLSQUASH_END_MELEE_LEFT = 0x107,
    TAT_HOLD_WALLSQUASH_END_MELEE_RIGHT = 0x108,
    TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_LEFT = 0x115,  // the table repeats the 107/108 names here
    TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_RIGHT = 0x116,
    TAT_HOLD_EXECUTE = 0x117,  // first of the poses held before an execution
    TAT_HOLD_JUMP_EXECUTE = 0x11F,
    TAT_RELOAD_SHOTGUN_ZOOMCOCK = 0x161,
    TAT_RELOAD_SHOTGUN_ZOOMCOCK_C = 0x162,  // _C: crouching
    TAT_RELOAD_SNIPER_ZOOMCOCK = 0x164,
    TAT_RELOAD_SNIPER_ZOOMCOCK_C = 0x165,
};

const uint16_t ANIM_LINKED = 1;  // CAnimBlendAssociation::flags

}  // namespace

extern "C" {
extern FixedPool_t g_FramePool_00788BC4;
extern CPlayer* g_Player_00789490;

void Mem_Free_00580EF0(void* memory);
// @abi 0x004AF8E0 void(ecx)
void CEntityAnim_Destructor_004AF8E0(CEntityAnim* self);
// @abi 0x004AF980 void(ecx,s0,s1,s2:w)
void CEntityAnim_StartAnim_004AF980(CEntityAnim* self, CAnimBlendAssociation* anim, float blend, uint16_t flags);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005C0900 eax(ecx)
Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
uint8_t Sub_005152A0(uint8_t* ped);
// @abi 0x00489F50 void(ecx,s0,s1)
void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t untilAnimEnds, int32_t replaceOthers);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
// @abi 0x0057FBC0 void(ecx,s0,s1)
void Quat_SetProduct_0057FBC0(Quat* self, const Quat* a, const Quat* b);
// @abi 0x005BB840 eax(ecx,s0)
HierarchyKey_t* Hierarchy_t_FindBoneKey_005BB840(Hierarchy_t* self, int32_t boneId);
// @abi 0x005BB870 void(s0,s1,s2)
void Hierarchy_t_UnpackBoneKey_005BB870(const HierarchyKey_t* key, Quat* rotation, Vec4* translation);
// @abi 0x005BB8E0 void(s0,s1,s2)
void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const Vec4* translation);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
}

namespace {

int32_t CurrentAnimId(const CPedBodyAnim_t* self)
{
    return self->animIds[self->currentState];
}

// Whether the body is in one of the states that move the ped along.
bool IsInMoveState(const CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    if (state == BT_MOVE1 || state == BT_MOVE2 || state == BT_CROUCH) {
        return true;
    }
    if (Sub_005152A0((uint8_t*)self->m_pPed) != 0) {
        return true;
    }
    return self->currentState == BT_WALL_MOVE1 || self->currentState == BT_WALL_MOVE2;
}

bool IsWallPeekLeftAnim(int32_t anim)
{
    return (anim >= BAT_WALL_PEEK_LEFT && anim <= BAT_WALL_PEEK_LEFT_TWOHANDED) ||
           (anim >= BAT_WALL_PEEK_CROUCH_LEFT && anim <= BAT_WALL_PEEK_CROUCH_LEFT_TWOHANDED);
}

bool IsWallPeekRightAnim(int32_t anim)
{
    return (anim >= BAT_WALL_PEEK_RIGHT && anim <= BAT_WALL_PEEK_RIGHT_TWOHANDED) ||
           (anim >= BAT_WALL_PEEK_CROUCH_RIGHT && anim <= BAT_WALL_PEEK_CROUCH_RIGHT_TWOHANDED);
}

// Asks one of the map's getters for its axis of the matrix; the axis is turned round if the map says so.
Vec4* GetMappedAxis(const BoneAxisMap_t* map, uint32_t getterOffset, uint8_t negateBit, Vec4* out, const Matrix* matrix)
{
    bool negate = (AT(uint8_t, map, 4) & negateBit) != 0;
    const Vec4* axis = CallThis<const Vec4*>(AT(void*, map, getterOffset), matrix);
    if (negate) {
        *out = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(out, axis);
    } else {
        out->x = axis->x;
        out->y = axis->y;
        out->z = axis->z;
        out->w = axis->w;
    }
    return out;
}

}  // namespace

// Destroys the object and, if bit 0 is set, frees its memory.
// @fn 0x004AFAC0 eax(ecx,s0:b)
extern "C" CEntityAnim* CEntityAnim_ScalarDeletingDestructor_004AFAC0(CEntityAnim* self, uint8_t flags)
{
    CEntityAnim_Destructor_004AF8E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Starts an animation with the flags it already has.
// @fn 0x004AFAE0 void(ecx,s0,s1)
extern "C" void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend)
{
    CEntityAnim_StartAnim_004AF980(self, anim, blend, anim->flags);
}

// Makes the animation's movement relative to a frame (a bone), which is brought up to date.
// @fn 0x007D2530 void(ecx,s0)
extern "C" void CEntityAnim_SetMoveRelativeFrame_007D2530(CEntityAnim* self, Frame_t* frame)
{
    self->moveRelativeToEntity = true;
    self->relativeEntity = frame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// Creates a frame; null if the pool gives no memory.
// @fn 0x004F73E0 eax()
extern "C" Frame_t* AllocBoneNode_004F73E0()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, 0xC0);
    return memory ? Frame_t_Construct_005C0900((Frame_t*)memory) : nullptr;
}

// Whether the state before this one moved the ped along.
// @fn 0x004F7530 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_WasMoving_004F7530(CPedBodyAnim_t* self)
{
    int32_t state = self->m_prevState;
    return state == BT_MOVE1 || state == BT_MOVE2 || state == BT_CROUCH || state == BT_WALL_MOVE1 ||
           state == BT_WALL_MOVE2;
}

// Whether the ped is moving along a wall.
// @fn 0x004F7560 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallMoving_004F7560(CPedBodyAnim_t* self)
{
    return self->currentState == BT_WALL_MOVE1 || self->currentState == BT_WALL_MOVE2;
}

// Whether the ped is crouching or crawling; the 180 degree crouch turn is not counted.
// @fn 0x004F7580 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    return state == BT_CROUCH_DOWN || state == BT_CROUCH || state == BT_CRAWL || state == BT_CROUCH_IDLE ||
           state == BT_CROUCH_TURN || state == BT_CROUCH_SIDESTEP || state == BT_CROUCH_UP;
}

// Whether the ped is firing from a wall and the animation has not reached its end.
// @fn 0x004F75C0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallFireInProgress_004F75C0(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_WALL_FIRE) {
        return 0;
    }
    auto* anim = (CAnimBlendAssociation*)self->m_pCurAnim;
    return ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime > anim->currentTime;
}

// Whether the ped is using an object (switch, lever, lock...). Executions and picking up or dropping a body
// are BT_USE too, but their animations come later in the list and give 0.
// @fn 0x004F75F0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsUsingObject_004F75F0(CPedBodyAnim_t* self)
{
    return self->currentState == BT_USE && self->animIds[BT_USE] < BAT_USE_EXECUTE_BAG_JUMP;
}

// Whether the ped is peeking round a corner to the left.
// @fn 0x004F7610 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsPeekingLeft_004F7610(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_PEEK) {
        return 0;
    }
    int32_t anim = self->animIds[BT_PEEK];
    return anim == BAT_PEEK_L || anim == BAT_PEEK_L_SNEAK;
}

// Whether the ped is peeking round a corner to the right.
// @fn 0x004F7640 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsPeekingRight_004F7640(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_PEEK) {
        return 0;
    }
    int32_t anim = self->animIds[BT_PEEK];
    return anim == BAT_PEEK_R || anim == BAT_PEEK_R_SNEAK;
}

// Whether the current animation is one of those that go to a wall or change the pose at it.
// @fn 0x004F7670 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallTransitionAnim_004F7670(CPedBodyAnim_t* self)
{
    int32_t anim = CurrentAnimId(self);
    return anim == BAT_WALL_TRANSITION_LEFT || anim == BAT_WALL_TRANSITION_RIGHT ||
           anim == BAT_WALL_TRANSITION_QUICK || anim == BAT_WALL_TRANSITION_CROUCH_LEFT ||
           anim == BAT_WALL_TRANSITION_CROUCH_RIGHT || anim == BAT_WALL_TRANSITION_CROUCH_QUICK ||
           anim == BAT_WALL_TRANSITION_CROUCH2 || anim == BAT_WALL_TRANSITION_CROUCH_180 ||
           anim == BAT_WALL_CROUCH_TO_CROUCH;
}

// Whether the ped is peeking from a wall to the left.
// @fn 0x004F76D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallPeekingLeft_004F76D0(CPedBodyAnim_t* self)
{
    return self->currentState == BT_WALL_PEEK && IsWallPeekLeftAnim(self->animIds[BT_WALL_PEEK]);
}

// Whether the ped is peeking from a wall to the right.
// @fn 0x004F7710 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallPeekingRight_004F7710(CPedBodyAnim_t* self)
{
    return self->currentState == BT_WALL_PEEK && IsWallPeekRightAnim(self->animIds[BT_WALL_PEEK]);
}

// Whether the current animation is an execution from a wall.
// @fn 0x004F7750 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallExecuteAnim_004F7750(CPedBodyAnim_t* self)
{
    int32_t anim = CurrentAnimId(self);
    return anim == BAT_USE_EXECUTE_WALL_LEFT || anim == BAT_USE_EXECUTE_WALL_RIGHT;
}

// Whether the ped at a wall faces left: peeking, standing, crouching or moving that way.
// @fn 0x004F7780 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFacingWallLeft_004F7780(CPedBodyAnim_t* self)
{
    if (self->currentState == BT_WALL_PEEK && IsWallPeekLeftAnim(self->animIds[BT_WALL_PEEK])) {
        return 1;
    }
    int32_t anim = CurrentAnimId(self);
    return anim == BAT_WALL_STAND_LEFT || anim == BAT_WALL_CROUCH_LEFT || anim == BAT_WALL_MOVE_LEFT ||
           anim == BAT_WALL_MOVE_CROUCH_LEFT;
}

// Whether the ped at a wall faces right: peeking, standing, crouching or moving that way.
// @fn 0x004F77E0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFacingWallRight_004F77E0(CPedBodyAnim_t* self)
{
    if (self->currentState == BT_WALL_PEEK && IsWallPeekRightAnim(self->animIds[BT_WALL_PEEK])) {
        return 1;
    }
    int32_t anim = CurrentAnimId(self);
    return anim == BAT_WALL_STAND_RIGHT || anim == BAT_WALL_CROUCH_RIGHT || anim == BAT_WALL_MOVE_RIGHT ||
           anim == BAT_WALL_MOVE_CROUCH_RIGHT;
}

// Whether the torso is idling.
// @fn 0x004F7890 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsAnyIdleState_004F7890(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return state == TT_IDLE1 || state == TT_IDLE2 || state == TT_IDLELOOP1 || state == TT_IDLELOOP2;
}

// Whether the torso is holding a weapon ready.
// @fn 0x004F78C0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsHolding_004F78C0(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_HOLD1 || self->m_state == TT_HOLD2;
}

// Whether the torso holds the weapon ready for an execution.
// @fn 0x004F78E0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsHoldingExecute_004F78E0(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    if (state != TT_HOLD1 && state != TT_HOLD2) {
        return 0;
    }
    int32_t anim = self->stateAnim[state];
    return anim >= TAT_HOLD_EXECUTE && anim <= TAT_HOLD_JUMP_EXECUTE;
}

// Whether the torso holds a melee weapon at the end of a wall.
// @fn 0x004F7910 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsWallSquashEndMelee_004F7910(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    if (state != TT_HOLD1 && state != TT_HOLD2) {
        return 0;
    }
    int32_t anim = self->stateAnim[state];
    return anim == TAT_HOLD_WALLSQUASH_END_MELEE_LEFT || anim == TAT_HOLD_WALLSQUASH_END_MELEE_RIGHT ||
           anim == TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_LEFT ||
           anim == TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_RIGHT;
}

// Whether the ped aims with a zoomed (or any later) aim animation.
// @fn 0x004F7950 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsAimZoomed_004F7950(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    if (state != TT_AIM1 && state != TT_AIM2) {
        return 0;
    }
    return self->stateAnim[state] >= TAT_AIM_ZOOM_NAILGUN;
}

// Whether the ped fires with a zoomed (or any later) fire animation.
// @fn 0x004F7970 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsFiringZoomed_004F7970(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_FIRE && self->stateAnim[TT_FIRE] >= TAT_FIRE_ZOOM_NAILGUN;
}

// Whether the torso is winding up a shot or a throw.
// @fn 0x004F7990 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsFireCharging_004F7990(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_FIRE_CHARGE1 || self->m_state == TT_FIRE_CHARGE2;
}

// Whether the ped moves forwards with a gun.
// @fn 0x0050C7D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsMovingGunForwards_0050C7D0(CPedBodyAnim_t* self)
{
    return IsInMoveState(self) && CurrentAnimId(self) == BAT_MOVE_GUN_FORWARDS;
}

// Whether the ped moves with the _GAS versions of the body dragging animations.
// @fn 0x0050C830 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(CPedBodyAnim_t* self)
{
    if (!IsInMoveState(self)) {
        return 0;
    }
    int32_t anim = CurrentAnimId(self);
    return anim >= BAT_MOVE_DEADBODY_FORWARDS_GAS && anim <= BAT_MOVE_DEADBODY_RIGHT_GAS;
}

// Whether the ped moves with a dead body.
// @fn 0x0050C890 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsMovingDeadBody_0050C890(CPedBodyAnim_t* self)
{
    if (!IsInMoveState(self)) {
        return 0;
    }
    int32_t anim = CurrentAnimId(self);
    return anim >= BAT_MOVE_DEADBODY_FORWARDS && anim <= BAT_MOVE_DEADBODY_RIGHT;
}

// Whether the ped attacks in combat stance with something in the way of the weapon.
// @fn 0x0050C8F0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFiringObstructed_0050C8F0(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    if (state != BT_COMBAT_STANCE_FIRE1 && state != BT_COMBAT_STANCE_FIRE2) {
        return 0;
    }
    int32_t anim = self->animIds[state];
    return anim >= BAT_COMBAT_STANCE_FIRE_OBSTRUCT_MELEE && anim <= BAT_COMBAT_STANCE_FIRE_OBSTRUCT_2HANDEDGUN;
}

// The first of the (up to four) blended animations that is set, or null.
// @fn 0x0050C920 eax(ecx)
extern "C" void* CPedBodyAnim_t_GetFirstBlendAnim_0050C920(CPedBodyAnim_t* self)
{
    for (void* anim : self->m_pBlendAnims) {
        if (anim != nullptr) {
            return anim;
        }
    }
    return nullptr;
}

// Whether the ped works the action of a shotgun or sniper rifle while zoomed.
// @fn 0x0050C950 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsReloadZoomCocking_0050C950(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    if (state != TT_RELOAD1 && state != TT_RELOAD2) {
        return 0;
    }
    int32_t anim = self->stateAnim[state];
    return anim == TAT_RELOAD_SHOTGUN_ZOOMCOCK || anim == TAT_RELOAD_SHOTGUN_ZOOMCOCK_C ||
           anim == TAT_RELOAD_SNIPER_ZOOMCOCK || anim == TAT_RELOAD_SNIPER_ZOOMCOCK_C;
}

// Turns a bone of the entity's skeleton by a rotation matrix; its translation stays.
// The callers pass two more words that are not used.
// @fn 0x00512D30 void(s0,s1,s2,s3,s4)
extern "C" void RotateBone_00512D30(CEntity* entity, int32_t boneId, const Matrix* matrix, int32_t /*unused*/, int32_t /*unused*/)
{
    Quat turn;
    Quat_SetFromMatrix_0057F770(&turn, matrix);

    HierarchyKey_t* key = Hierarchy_t_FindBoneKey_005BB840((Hierarchy_t*)entity->clump, boneId);
    Quat oldRotation;
    Hierarchy_t_UnpackBoneKey_005BB870(key, &oldRotation, nullptr);

    Quat newRotation;
    Quat_SetProduct_0057FBC0(&newRotation, &turn, &oldRotation);
    Hierarchy_t_PackBoneKey_005BB8E0(key, &newRotation, nullptr);
}

// How fast the player's upper body turns towards the aim (degrees per second (?)); slower with a throwable.
// @fn 0x00512E40 st0()
extern "C" float CPedAimTwist_t_GetTwistRate_00512E40()
{
    return CPed_IsHoldingThrowable_004F8A20((CPed*)g_Player_00789490) ? 190.0f : 260.0f;
}

// The matrix axis that serves as this skeleton's X axis.
// @fn 0x00513090 eax(ecx,s0,s1)
extern "C" Vec4* BoneAxisMap_t_GetAxisX_00513090(BoneAxisMap_t* self, Vec4* out, const Matrix* matrix)
{
    return GetMappedAxis(self, 0x8, 1, out, matrix);
}

// The matrix axis that serves as this skeleton's Y axis.
// @fn 0x005130F0 eax(ecx,s0,s1)
extern "C" Vec4* BoneAxisMap_t_GetAxisY_005130F0(BoneAxisMap_t* self, Vec4* out, const Matrix* matrix)
{
    return GetMappedAxis(self, 0xC, 2, out, matrix);
}

// The matrix axis that serves as this skeleton's Z axis.
// @fn 0x00513150 eax(ecx,s0,s1)
extern "C" Vec4* BoneAxisMap_t_GetAxisZ_00513150(BoneAxisMap_t* self, Vec4* out, const Matrix* matrix)
{
    return GetMappedAxis(self, 0x10, 4, out, matrix);
}

// Whether the ped's current and previous body animations are both linked in, so one still fades into the other.
// @fn 0x00515340 al(s0)
extern "C" bool AreBothAnimsPlaying_00515340(CPed* ped)
{
    CPedBodyAnim_t* body = ped->m_pBodyAnim;
    auto* current = (CAnimBlendAssociation*)body->m_pCurAnim;
    auto* previous = (CAnimBlendAssociation*)body->m_pPrevAnim;
    return current != nullptr && (current->flags & ANIM_LINKED) != 0 &&
           previous != nullptr && (previous->flags & ANIM_LINKED) != 0;
}

// Per-frame step of BT_CROUCH_UP: done as soon as another state is asked for.
// @fn 0x00515460 void(s0)
extern "C" void AdvanceCrouchUp_00515460(CPedBodyAnim_t* body)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(body, 0, 1);
    if (body->requestedState != BT_CROUCH_UP) {
        body->m_blendDone = 1;
        body->m_skipBlend = 0;
    }
}

// Per-frame step of BT_CROUCH_DOWN; only runs while the ped's state is 6.
// @fn 0x005166A0 void(s0)
extern "C" void AdvanceCrouchDown_005166A0(CPedBodyAnim_t* body)
{
    if (body->m_pPed->pedState == 6) {
        CPedBodyAnim_t_UpdateBlend_00489F50(body, 1, 0);
    }
}

// Per-frame step of BT_CROUCH: may end at once when another crouch state, standing up or moving is asked for.
// @fn 0x005166C0 void(s0)
extern "C" void AdvanceCrouch_005166C0(CPedBodyAnim_t* body)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(body, 1, 0);
    int32_t wanted = body->requestedState;
    if (wanted == BT_CROUCH_UP || wanted == BT_MOVE1 || wanted == BT_CRAWL || wanted == BT_CROUCH_IDLE ||
        wanted == BT_CROUCH_TURN || wanted == BT_CROUCH_TURN_180 || wanted == BT_CROUCH_SIDESTEP) {
        body->m_blendDone = 1;
    }
}

// Per-frame step of BT_CROUCH_IDLE: may end at once when another crouch state, standing up or moving is asked for.
// @fn 0x00516710 void(s0)
extern "C" void AdvanceCrouchIdle_00516710(CPedBodyAnim_t* body)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(body, 1, 0);
    int32_t wanted = body->requestedState;
    if (wanted == BT_CROUCH_UP || wanted == BT_MOVE1 || wanted == BT_CRAWL || wanted == BT_CROUCH ||
        wanted == BT_CROUCH_TURN || wanted == BT_CROUCH_TURN_180 || wanted == BT_CROUCH_SIDESTEP) {
        body->m_blendDone = 1;
    }
}
