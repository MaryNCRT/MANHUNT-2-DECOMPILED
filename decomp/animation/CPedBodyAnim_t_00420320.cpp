// Questions about what a ped's body and torso animations are doing at the moment (moving, on a wall,
// diving, attacking...), and a few lookups in the animation tables.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CUseable.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_STAND1 = 0x00,
    BT_STAND2 = 0x01,
    BT_TURN1 = 0x02,
    BT_TURN2 = 0x03,
    BT_TURN_BIG = 0x04,
    BT_MOVE1 = 0x06,
    BT_MOVE2 = 0x07,
    BT_DIE = 0x0E,
    BT_JUMP_LAUNCH = 0x13,
    BT_JUMP_LAND = 0x15,
    BT_COMBAT_STANCE_TRANSITION = 0x1B,
    BT_COMBAT_STANCE = 0x1C,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_COMBAT_STANCE_TURN = 0x20,
    BT_GRAPPLE_ATTACK1 = 0x23,
    BT_GRAPPLE_BREAK = 0x26,
    BT_FALL_DIE = 0x2D,
    BT_FALL_DIE_DAMAGE = 0x2E,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_STAND1 = 0x32,
    BT_WALL_STAND2 = 0x33,
    BT_WALL_MOVE1 = 0x34,
    BT_WALL_MOVE2 = 0x35,
    BT_WALL_FIRE = 0x37,
    BT_DIVE = 0x41,
    BT_DIVE_UP = 0x42,
    BT_CROUCH = 0x44,
    BT_CROUCH_IDLE = 0x46,
    BT_CROUCH_TURN = 0x47,
    BT_CROUCH_TURN_180 = 0x48,
};

// Body animations; the names are the game's own BAT_ strings.
enum BodyAnim : int32_t {
    BAT_MOVE_WALK_FORWARDS_IDLE_S = 0x1D,
    BAT_MOVE_RUN_FORWARDS = 0x3D,
    BAT_MOVE_SPRINT_FORWARDS = 0x41,
    BAT_MOVE_SNEAK_WALK_FORWARDS = 0x45,
    BAT_MOVE_SNEAK_RUN_FORWARDS = 0x49,
    BAT_USE_SWITCH = 0x69A,  // first of the animations for using objects
    BAT_WALL_TRANSITION_QUICK = 0x7A9,
    BAT_WALL_TRANSITION_CROUCH_QUICK = 0x7AC,
    BAT_WALL_CROUCH = 0x7B3,
    BAT_WALL_CROUCH_RIGHT = 0x7B6,
    BAT_WALL_MOVE_CROUCH_LEFT = 0x7B9,
    BAT_WALL_MOVE_CROUCH_RIGHT = 0x7BA,
    BAT_WALL_FIRE_LEFT_ONEHANDED = 0x7C7,
    BAT_WALL_FIRE_RIGHT_ONEHANDED = 0x7C8,
    BAT_WALL_FIRE_LEFT_TWOHANDED = 0x7C9,
    BAT_WALL_FIRE_RIGHT_TWOHANDED = 0x7CA,
    BAT_USE_EXECUTE_WALL_LEFT = 0x7CB,
    BAT_USE_EXECUTE_WALL_RIGHT = 0x7CC,
    BAT_WALL_FIRE_LEFT_THROWER = 0x7CD,
    BAT_WALL_FIRE_RIGHT_THROWER = 0x7CE,
    BAT_USE_EXECUTE_WALL_LEFT_B = 0x7D3,  // same name as 7CB in the game's table
    BAT_USE_EXECUTE_WALL_RIGHT_B = 0x7D4,
};

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_MELEE_ATTACK1 = 0x06,
    TT_MELEE_ATTACK2 = 0x07,
    TT_MELEE_ATTACK3 = 0x08,
    TT_MELEE_HARD_HOLD = 0x09,
    TT_WALLTAP = 0x0B,
};

// In each of the three attack states the quick swings come first in the animation list, then the hard ones.
const int32_t FIRST_HARD_ANIM1 = 0x6F;
const int32_t FIRST_HARD_ANIM2 = 0x87;
const int32_t FIRST_HARD_ANIM3 = 0x9C;

const uint16_t ANIM_PLAYING = 2;

// One entry of the table of body animation names.
struct BodyAnimName {
    const char* name;
    int32_t unk_4;
    int32_t unk_8;
};

}  // namespace

extern "C" BodyAnimName g_BodyAnimNames_00689E78[];

extern "C" uint8_t Sub_00515290(uint8_t* ped);
extern "C" uint8_t Sub_005152A0(uint8_t* ped);
extern "C" word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
// @abi 0x007D1270 void(s0)
extern "C" void QueueAnimDelete_007D1270(void* association);
// @abi 0x004A3F90 eax(s0)
extern "C" CAnimGroup_t* FindAnimGroup_004A3F90(const char* name);

namespace {

// Whether the body is in one of the states that move the ped along.
bool IsInMoveState(CPedBodyAnim_t* self)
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

int32_t CurrentAnim(CPedBodyAnim_t* self)
{
    return self->animIds[self->currentState];
}

}  // namespace

// Whether the body is in a moving state.
// @fn 0x00420320 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self)
{
    return IsInMoveState(self);
}

// Whether the body moves with a walking animation (everything before the runs).
// @fn 0x00420370 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self)
{
    if (!IsInMoveState(self)) {
        return 0;
    }
    int32_t anim = CurrentAnim(self);
    return anim >= BAT_MOVE_WALK_FORWARDS_IDLE_S && anim < BAT_MOVE_RUN_FORWARDS;
}

// Whether the body is dying or lies dead.
// @fn 0x007ACDD0 eax(ecx)
extern "C" int32_t CPedAnim_t_IsInState0E_007ACDD0(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    return state == BT_DIE || state == BT_FALL_DIE || state == BT_FALL_DIE_DAMAGE;
}

// Whether the body is in a death state and its animation no longer plays.
// @fn 0x004412D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsDeathAnimFinished_004412D0(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    if (state != BT_DIE && state != BT_FALL_DIE && state != BT_FALL_DIE_DAMAGE) {
        return 0;
    }
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->m_pCurAnim;
    return anim == nullptr || (anim->flags & ANIM_PLAYING) == 0;
}

// Whether the ped has no melee weapon and its act has switched on the flag at 1EC (gun attack from cover) (?).
// @fn 0x0045BC90 eax(ecx)
extern "C" int32_t CCombat_t_IsFiringFromCover_0045BC90(CCombat_t* self)
{
    if (CCombat_t_HasMeleeWeapon_00496050(self) != 0) {
        return 0;
    }
    return AT(int32_t, self, 0x1EC) != 0;
}

// Whether the body stands or crouches in place, on a wall or in a combat stance included.
// @fn 0x004034F6 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self)
{
    switch (self->currentState) {
    case BT_STAND1:
    case BT_STAND2:
    case BT_COMBAT_STANCE_TRANSITION:
    case BT_COMBAT_STANCE:
    case BT_WALL_STAND1:
    case BT_WALL_STAND2:
    case BT_CROUCH_IDLE:
        return 1;
    default:
        return 0;
    }
}

// Whether the ped walks while sneaking.
// @fn 0x007CCDE0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsSneakWalking_007CCDE0(CPedBodyAnim_t* self)
{
    return IsInMoveState(self) && CurrentAnim(self) == BAT_MOVE_SNEAK_WALK_FORWARDS;
}

// Whether the ped runs while sneaking.
// @fn 0x004903F0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self)
{
    return IsInMoveState(self) && CurrentAnim(self) == BAT_MOVE_SNEAK_RUN_FORWARDS;
}

// Whether the ped sneaks, walking or running.
// @fn 0x004A3570 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsSneaking_004A3570(CPedBodyAnim_t* self)
{
    return CPedBodyAnim_t_IsSneakWalking_007CCDE0(self) != 0 || CPedBodyAnim_t_IsSneakRunning_004903F0(self) != 0;
}

// Whether the ped runs.
// @fn 0x004757C0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self)
{
    return IsInMoveState(self) && CurrentAnim(self) == BAT_MOVE_RUN_FORWARDS;
}

// Whether the ped is against a wall, or getting there.
// @fn 0x00402B00 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self)
{
    return self->currentState >= BT_WALL_TRANSITION && self->currentState <= BT_WALL_FIRE;
}

// Whether the ped is against a wall already.
// @fn 0x004019A0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallStateNotTransition_004019A0(CPedBodyAnim_t* self)
{
    return self->currentState >= BT_WALL_STAND1 && self->currentState <= BT_WALL_FIRE;
}

// Whether the shot from behind a wall has played to its end.
// @fn 0x00475860 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallFireFinished_00475860(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_WALL_FIRE) {
        return 0;
    }
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->m_pCurAnim;
    return ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime <= anim->currentTime;
}

// Whether one of the three melee attacks has been asked for.
// @fn 0x004021C0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttackRequested_004021C0(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_requestedState;
    return state == TT_MELEE_ATTACK1 || state == TT_MELEE_ATTACK2 || state == TT_MELEE_ATTACK3;
}

// Whether the torso swings a weapon or holds it back for a hard swing.
// @fn 0x0042A6D0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return state == TT_MELEE_HARD_HOLD || state == TT_MELEE_ATTACK1 || state == TT_MELEE_ATTACK2 || state == TT_MELEE_ATTACK3;
}

// Whether the body turns on the spot.
// @fn 0x007CD180 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self)
{
    switch (self->currentState) {
    case BT_TURN1:
    case BT_TURN2:
    case BT_TURN_BIG:
    case BT_CROUCH_TURN:
    case BT_CROUCH_TURN_180:
        return 1;
    }
    if (Sub_00515290((uint8_t*)self->m_pPed) != 0) {
        return 1;
    }
    return self->currentState == BT_COMBAT_STANCE_TURN;
}

// Whether the present animation attacks around the left side of a wall.
// @fn 0x00410BB5 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallFireLeftAnim_00410BB5(CPedBodyAnim_t* self)
{
    int32_t anim = CurrentAnim(self);
    return anim == BAT_WALL_FIRE_LEFT_ONEHANDED
        || anim == BAT_WALL_FIRE_LEFT_TWOHANDED
        || anim == BAT_USE_EXECUTE_WALL_LEFT
        || anim == BAT_USE_EXECUTE_WALL_LEFT_B
        || anim == BAT_WALL_FIRE_LEFT_THROWER;
}

// Whether the present animation attacks around the right side of a wall.
// @fn 0x007CD200 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallFireRightAnim_007CD200(CPedBodyAnim_t* self)
{
    int32_t anim = CurrentAnim(self);
    return anim == BAT_WALL_FIRE_RIGHT_ONEHANDED
        || anim == BAT_WALL_FIRE_RIGHT_TWOHANDED
        || anim == BAT_USE_EXECUTE_WALL_RIGHT
        || anim == BAT_USE_EXECUTE_WALL_RIGHT_B
        || anim == BAT_WALL_FIRE_RIGHT_THROWER;
}

// Whether the combo is at an odd step (1 to 6).
// @fn 0x00404060 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsSwingPhaseOdd_00404060(CPedTorsoAnim_t* self)
{
    int32_t step = self->comboStep;
    return step == 1 || step == 3 || step == 5;
}

// Whether the combo is at an even step (1 to 6).
// @fn 0x007CD290 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsSwingPhaseEven_007CD290(CPedTorsoAnim_t* self)
{
    int32_t step = self->comboStep;
    return step == 2 || step == 4 || step == 6;
}

// Whether the torso plays a quick swing in attack state 1.
// @fn 0x004849E0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttack1Quick_004849E0(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_MELEE_ATTACK1 && self->stateAnim[TT_MELEE_ATTACK1] < FIRST_HARD_ANIM1;
}

// Whether the torso plays a hard swing in attack state 1.
// @fn 0x00484A00 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_MELEE_ATTACK1 && self->stateAnim[TT_MELEE_ATTACK1] >= FIRST_HARD_ANIM1;
}

// Whether the torso plays a quick swing in attack state 2.
// @fn 0x00484A20 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttack2Quick_00484A20(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_MELEE_ATTACK2 && self->stateAnim[TT_MELEE_ATTACK2] < FIRST_HARD_ANIM2;
}

// Whether the torso plays a hard swing in attack state 2.
// @fn 0x00484A40 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_MELEE_ATTACK2 && self->stateAnim[TT_MELEE_ATTACK2] >= FIRST_HARD_ANIM2;
}

// Whether the torso plays a quick swing in attack state 3.
// @fn 0x00484A60 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_MELEE_ATTACK3 && self->stateAnim[TT_MELEE_ATTACK3] < FIRST_HARD_ANIM3;
}

// Whether the torso plays a hard swing in attack state 3.
// @fn 0x00484A80 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_MELEE_ATTACK3 && self->stateAnim[TT_MELEE_ATTACK3] >= FIRST_HARD_ANIM3;
}

// Whether the torso plays a quick swing in any of the attack states.
// @fn 0x00488B20 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return (state == TT_MELEE_ATTACK1 && self->stateAnim[TT_MELEE_ATTACK1] < FIRST_HARD_ANIM1)
        || (state == TT_MELEE_ATTACK2 && self->stateAnim[TT_MELEE_ATTACK2] < FIRST_HARD_ANIM2)
        || (state == TT_MELEE_ATTACK3 && self->stateAnim[TT_MELEE_ATTACK3] < FIRST_HARD_ANIM3);
}

// Whether the torso plays a hard swing in any of the attack states.
// @fn 0x0041DF00 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return (state == TT_MELEE_ATTACK1 && self->stateAnim[TT_MELEE_ATTACK1] >= FIRST_HARD_ANIM1)
        || (state == TT_MELEE_ATTACK2 && self->stateAnim[TT_MELEE_ATTACK2] >= FIRST_HARD_ANIM2)
        || (state == TT_MELEE_ATTACK3 && self->stateAnim[TT_MELEE_ATTACK3] >= FIRST_HARD_ANIM3);
}

// Whether the torso plays one of the three "obstructed" animations of the wall tap.
// @fn 0x004224D0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsWallTapObstruct_004224D0(CPedTorsoAnim_t* self)
{
    if (self->m_state != TT_WALLTAP) {
        return 0;
    }
    int32_t anim = self->stateAnim[TT_WALLTAP];
    return anim == 0xB2 || anim == 0xB3 || anim == 0xB4;
}

// Whether the body fires from the combat stance.
// @fn 0x00402900 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFiring_00402900(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    return state == BT_COMBAT_STANCE_FIRE1 || state == BT_COMBAT_STANCE_FIRE2;
}

// Whether the ped sprints.
// @fn 0x004891D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self)
{
    return IsInMoveState(self) && CurrentAnim(self) == BAT_MOVE_SPRINT_FORWARDS;
}

// Whether the ped grapples with another.
// @fn 0x00401FD0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsInGrapple_00401FD0(CPedBodyAnim_t* self)
{
    return self->currentState >= BT_GRAPPLE_ATTACK1 && self->currentState <= BT_GRAPPLE_BREAK;
}

// Whether the ped jumps, from the launch to the landing.
// @fn 0x00402500 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsJumping_00402500(CPedBodyAnim_t* self)
{
    return self->currentState >= BT_JUMP_LAUNCH && self->currentState <= BT_JUMP_LAND;
}

// Whether the ped dives or gets up from a dive.
// @fn 0x00402940 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsDiving_00402940(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    return state == BT_DIVE || state == BT_DIVE_UP;
}

// Whether the present animation crouches against a wall, still or moving.
// @fn 0x007CD380 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self)
{
    int32_t anim = CurrentAnim(self);
    return (anim >= BAT_WALL_CROUCH && anim <= BAT_WALL_CROUCH_RIGHT)
        || anim == BAT_WALL_MOVE_CROUCH_LEFT || anim == BAT_WALL_MOVE_CROUCH_RIGHT;
}

// Whether the ped goes to a wall with one of the quick animations.
// @fn 0x0041F0C0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsQuickWallTransition_0041F0C0(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_WALL_TRANSITION) {
        return 0;
    }
    int32_t anim = self->animIds[BT_WALL_TRANSITION];
    return anim == BAT_WALL_TRANSITION_QUICK || anim == BAT_WALL_TRANSITION_CROUCH_QUICK;
}

// Queues every animation the body still holds for deletion. The pointers are left as they are.
// @fn 0x007CD3B0 void(ecx)
extern "C" void CPedBodyAnim_t_DeleteAnims_007CD3B0(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim != nullptr) {
        QueueAnimDelete_007D1270(self->m_pCurAnim);
    }
    if (self->m_pPrevAnim != nullptr) {
        QueueAnimDelete_007D1270(self->m_pPrevAnim);
    }
    for (int32_t i = 0; i < 4; i++) {
        if (self->m_pBlendAnims[i] != nullptr) {
            QueueAnimDelete_007D1270(self->m_pBlendAnims[i]);
        }
    }
}

// Where an execution's animation lies from the start of a list of execution animations: the first 41
// kinds have four variants each, the kinds after them one. -1 when the kind is out of range.
// @fn 0x00402C00 eax(s0,s1)
extern "C" int32_t CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(int32_t kind, int32_t variant)
{
    const int32_t kindsWithVariants = 0x29;
    if (kind >= 0x56) {
        return -1;
    }
    if (kind >= kindsWithVariants) {
        return kind + 0x7B;  // 4 * 0x29 + (kind - 0x29)
    }
    return variant + kind * 4;
}

// Whether the player's animation for using this object is loaded. If not, returns 0 and hands out the
// object's use type. Type 9 (the generator) and types from 0x23 up are not checked.
// @fn 0x004894C0 eax(s0,s1)
extern "C" int32_t CUseable_IsUseAnimLoaded_004894C0(CUseable* useable, int32_t* missingType)
{
    CAnimGroup_t* group = FindAnimGroup_004A3F90("PlayerAnims");
    int32_t useType = CallThis<int32_t>(VFUNC(useable, 0x88), useable);
    if (useType >= 0x23 || useType == 9) {
        return 1;
    }
    if (((void**)group->bodyTable)[BAT_USE_SWITCH + useType] != nullptr) {
        return 1;
    }
    *missingType = useType;
    return 0;
}

// The BAT_ name of a body animation, or null when the table has an empty name there.
// @fn 0x00489520 eax(s0)
extern "C" const char* CPedBodyAnim_t_GetBodyAnimName_00489520(int32_t animId)
{
    const char* name = g_BodyAnimNames_00689E78[animId].name;
    return name[0] != '\0' ? name : nullptr;
}
