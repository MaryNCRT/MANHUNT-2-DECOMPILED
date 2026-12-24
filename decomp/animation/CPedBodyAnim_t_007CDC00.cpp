// CPedBodyAnim_t: requests for the use, wall, dead-body and grapple states, and the updates of the
// grapple, fall and dodge states. At the end, small checks for the player's punch combos and the
// torso animation, and the frame count of an animation sequence.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendSequence_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CWeaponCollectable.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_KICK = 0x12,
    BT_GRAPPLE_ATTACK1 = 0x23,
    BT_GRAPPLE_ATTACK2 = 0x24,
    BT_GRAPPLE_ATTACK3 = 0x25,
    BT_FALL_LAND = 0x2A,
    BT_FALL_DIE = 0x2D,
    BT_USE = 0x30,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_STAND1 = 0x32,
    BT_WALL_MOVE1 = 0x34,
    BT_WALL_PEEK = 0x36,
    BT_WALL_FIRE = 0x37,
    BT_DEADCARRY_PICKUP = 0x38,
    BT_DEADCARRY_STAND = 0x39,
    BT_DEADCARRY_TURN = 0x3A,
    BT_DEADCARRY_MOVE = 0x3B,
    BT_DEADCARRY_DROP = 0x3C,
    BT_DODGE_LEFT = 0x3E,
    BT_DODGE_CENTER = 0x3F,
    BT_DODGE_RIGHT = 0x40,
};

// Body animations; the names are the game's own BAT_ strings.
enum BodyAnim : int32_t {
    BAT_MOVE_STUMBLE_FORWARDS = 0x5D,
    BAT_KICK = 0x466,
    BAT_KICK_STOMP = 0x467,
    BAT_KICK_FISTS = 0x468,  // BAT_KICK again in the game's table; first of one per melee weapon type
    BAT_KICK_OBSTRUCT_1HANDEDGUN_DOOR = 0x46D,
    BAT_KICK_OBSTRUCT_2HANDEDGUN_DOOR = 0x46E,
    BAT_GRAPPLE_ATTACK1_FISTS = 0x4F8,  // GRAPPLE: the attacker, GRAPPLED: the victim;
    BAT_GRAPPLED_ATTACK1_FISTS = 0x4FD,  // each is the first of one per melee weapon type
    BAT_GRAPPLE_ATTACK2_FISTS = 0x520,
    BAT_GRAPPLED_ATTACK2_FISTS = 0x525,
    BAT_GRAPPLE_ATTACK3_FISTS = 0x52A,
    BAT_GRAPPLED_ATTACK3_FISTS = 0x52F,
    BAT_FALL_LAND_UPRIGHT = 0x588,
    BAT_FALL_DIE_POSE_BKW = 0x5C1,
    BAT_FALL_GETUP_UPRIGHT = 0x693,
    BAT_USE_EXECUTE_BAG_JUMP = 0x6CB,  // first of the execution animations
    BAT_USE_DEADBODY_PICKUP_FWD = 0x79E,
    BAT_USE_DEADBODY_PICKUP_BKW = 0x79F,
    BAT_USE_DEADBODY_PICKUP_180_FWD = 0x7A0,
    BAT_USE_DEADBODY_PICKUP_180_BKW = 0x7A1,
    BAT_USE_DEADBODY_PICKUP_GAS = 0x7A2,
    BAT_USE_DEADBODY_DROP = 0x7A3,
    BAT_USE_DEADBODY_DROP_QUICK = 0x7A4,
    BAT_USE_DEADBODY_DROP_GAS = 0x7A5,
    BAT_USE_DEADBODY_DROP_GAS_QUICK = 0x7A6,
    BAT_WALL_PEEK_LEFT = 0x7BB,
    BAT_WALL_PEEK_LEFT_ONEHANDED = 0x7BC,
    BAT_WALL_PEEK_LEFT_TWOHANDED = 0x7BD,
    BAT_WALL_PEEK_RIGHT = 0x7BE,
    BAT_WALL_PEEK_RIGHT_ONEHANDED = 0x7BF,
    BAT_WALL_PEEK_RIGHT_TWOHANDED = 0x7C0,
    BAT_WALL_FIRE_CROUCH_UP_ONEHANDED = 0x7CF,
    BAT_WALL_FIRE_CROUCH_UP_ONEHANDED2 = 0x7D0,
    BAT_WALL_FIRE_CROUCH_UP_TWOHANDED = 0x7D1,
    BAT_WALL_FIRE_CROUCH_UP_TWOHANDED2 = 0x7D2,
    BAT_WALL_FIRE_CROUCH_UP_THROWER = 0x7D5,
    // The carried body's own animations. The game's table repeats the carrier's names for them.
    BAT_BODY_PICKUP_FWD = 0x7D6,
    BAT_BODY_PICKUP_BKW = 0x7D7,
    BAT_BODY_PICKUP_180_FWD = 0x7D8,
    BAT_BODY_PICKUP_180_BKW = 0x7D9,
    BAT_BODY_DROP = 0x7E0,
    BAT_BODY_DROP_QUICK = 0x7E1,
    ANIM_NONE = 0x820,  // end of the table: keep the state's present animation, or "not found"
};

// The crouched wall peeks come this many after the standing ones.
const int32_t WALL_PEEK_CROUCH_OFFSET = 6;

// CPedBodyAnim_t_GetGunWeaponAnimIndex
const int32_t GUN_NONE = -1;
const int32_t GUN_FIRST_TWOHANDED = 8;
const int32_t GUN_CHAINSAW = 13;

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_AIM1 = 0x01,
    TT_AIM2 = 0x02,
    TT_RELOAD1 = 0x12,
    TT_RELOAD2 = 0x13,
};

// Torso animations; the names are the game's own TAT_ strings.
enum TorsoAnim : int32_t {
    TAT_MELEE_ATTACK1_QUICK = 0x65,
    TAT_MELEE_ATTACK1_QUICK_START_LEFT = 0x7C,
    TAT_MELEE_ATTACK2_QUICK = 0x7D,
    TAT_MELEE_ATTACK2_QUICK_START_LEFT = 0x91,
    TAT_MELEE_ATTACK3_QUICK = 0x92,
    TAT_MELEE_ATTACK3_QUICK_START_LEFT = 0xA6,
    TAT_RELOAD_SHOTGUN_COCK = 0x160,
};

// CPedTorsoAnim_t::comboStep: odd steps are the quick attacks, even ones the hard attacks.
enum ComboStep : int32_t {
    COMBO_ATTACK1_QUICK = 1,
    COMBO_ATTACK2_QUICK = 3,
    COMBO_ATTACK3_QUICK = 5,
};

// CAnimBlendAssociation::flags
const uint16_t ANIM_LINKED = 1;
const uint16_t ANIM_PLAYING = 2;
const uint16_t ANIM_LOOP = 4;

const uint32_t PED_AIMING = 0x200;  // CPed::pedFlags (?)
const uint32_t MOUSE_LEFT = 1;

}  // namespace

// Which of the six bare-handed punches the player threw last; part of CPedTorsoAnim_t, at 104.
struct PlayerPunchCombo {
    int32_t unk_0;
    int32_t lastPunch;  // 1 to 6, 0 none
    int32_t nextPunch;
};
MH2_OFFSET(PlayerPunchCombo, lastPunch, 0x4);
MH2_SIZE(PlayerPunchCombo, 0xC);

extern "C" {
extern int32_t g_InputEnabled_006B17C4;   // set to 1 when the frontend is left
extern uint32_t g_MouseButtons_0076BE6C;  // mouse button bits

// @abi 0x00402C00 eax(s0,s1)
int32_t CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(int32_t kind, int32_t variant);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x007CD700 eax(ecx)
int32_t CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(CPedBodyAnim_t* self);
// @abi 0x007CD640 eax(ecx)
int32_t CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(CPedBodyAnim_t* self);
// @abi 0x0048CA20 void(ecx,s0)
void CPedBodyAnim_t_SetStateMove1_0048CA20(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CAA0 void(ecx,s0)
void CPedBodyAnim_t_SetStateSkid_0048CAA0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CCF0 void(ecx)
void CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(CPedBodyAnim_t* self);
// @abi 0x0048CE90 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallStun_0048CE90(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF90 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallGetup_0048CF90(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t force);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t force);
// @abi 0x00489F50 void(ecx,s0,s1)
void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t a1, int32_t a2);
// @abi 0x004AF960 void(ecx)
void CEntityAnim_RemoveNonPartialAnims_004AF960(CEntityAnim* self);
// @abi 0x004AFAE0 void(ecx,s0,s1)
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x007D1D10 eax(ecx,s0)
void* FindInHashBucket_007D1D10(void* table, const char** name);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F8A00 eax(ecx)
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
}

namespace {

CAnimBlendAssociation* CurrentAnim(const CPedBodyAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

// Set while a body lies on its front; it then uses the _FWD animations.
bool LiesForwards(const CPedBodyAnim_t* self)
{
    return AT(uint8_t, self, 0x1A4) != 0;
}

// Peeks round a wall; the animation depends on the gun in hand.
void PeekFromWall(CPedBodyAnim_t* self, bool crouched, int32_t unarmed, int32_t oneHanded, int32_t twoHanded)
{
    int32_t gun = CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(self);
    int32_t crouchOffset = crouched ? WALL_PEEK_CROUCH_OFFSET : 0;

    int32_t anim = ANIM_NONE;
    if (gun == GUN_NONE || gun == GUN_CHAINSAW) {
        anim = unarmed + crouchOffset;
    } else if (gun >= GUN_FIRST_TWOHANDED) {
        anim = twoHanded + crouchOffset;
    } else if (gun >= 0) {
        anim = oneHanded + crouchOffset;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_PEEK, anim);
}

// Goes on to the next of the three grapple attacks, or starts the first. The first one must take
// effect at once: if it does not, the old request is put back and the answer is 0.
int32_t StartNextGrappleAttack(CPedBodyAnim_t* self, int32_t attack1Anim, int32_t attack2Anim, int32_t attack3Anim)
{
    if (self->currentState == BT_GRAPPLE_ATTACK1) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_ATTACK2, attack2Anim);
        return 1;
    }
    if (self->currentState == BT_GRAPPLE_ATTACK2) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_ATTACK3, attack3Anim);
        return 1;
    }

    int32_t oldRequest = self->requestedState;
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_ATTACK1, attack1Anim);
    CPedBodyAnim_t_TryChangeState_0048F5D0(self, 0);
    if (self->requestedState != self->currentState) {
        self->requestedState = oldRequest;
        return 0;
    }
    return 1;
}

bool IsLeftMouseDown()
{
    return g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & MOUSE_LEFT) != 0;
}

}  // namespace

// Plays an execution.
// @fn 0x007CDC00 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetStateUseExecute_007CDC00(CPedBodyAnim_t* self, int32_t kind, int32_t variant)
{
    int32_t offset = CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(kind, variant);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_USE, BAT_USE_EXECUTE_BAG_JUMP + offset);
    AT(int32_t, self, 0x1CC) = variant;
}

// Picks up something other than a body (named after a gas can).
// @fn 0x0048D030 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateUseDeadbodyPickupGas_0048D030(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_USE, BAT_USE_DEADBODY_PICKUP_GAS);
}

// Picks up a dead body, which lies forwards or backwards, the right way round or turned by 180 degrees.
// @fn 0x0048D040 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetStateUseDeadbody1_0048D040(CPedBodyAnim_t* self, int32_t liesForwards, int32_t turned)
{
    int32_t anim;
    if (liesForwards != 0) {
        anim = turned != 0 ? BAT_USE_DEADBODY_PICKUP_180_FWD : BAT_USE_DEADBODY_PICKUP_FWD;
    } else {
        anim = turned != 0 ? BAT_USE_DEADBODY_PICKUP_180_BKW : BAT_USE_DEADBODY_PICKUP_BKW;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_USE, anim);
}

// Drops the body that is carried, or the other thing (named after a gas can).
// @fn 0x0048D0A0 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetStateUseDeadbody2_0048D0A0(CPedBodyAnim_t* self, int32_t quick, int32_t isGas)
{
    int32_t anim;
    if (isGas != 0) {
        anim = quick != 0 ? BAT_USE_DEADBODY_DROP_GAS_QUICK : BAT_USE_DEADBODY_DROP_GAS;
    } else {
        anim = quick != 0 ? BAT_USE_DEADBODY_DROP_QUICK : BAT_USE_DEADBODY_DROP;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_USE, anim);
}

// Goes to a wall or leaves it.
// @fn 0x0048D100 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallTransition_0048D100(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_TRANSITION, animId);
}

// Stands against a wall.
// @fn 0x0048D110 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallStand1_0048D110(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_STAND1, animId);
}

// Moves along a wall.
// @fn 0x0048D120 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallMove1_0048D120(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_MOVE1, animId);
}

// Peeks round the left end of a wall.
// @fn 0x0048D130 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallPeekLeft_0048D130(CPedBodyAnim_t* self, int32_t crouched)
{
    PeekFromWall(self, crouched != 0, BAT_WALL_PEEK_LEFT, BAT_WALL_PEEK_LEFT_ONEHANDED, BAT_WALL_PEEK_LEFT_TWOHANDED);
}

// Peeks round the right end of a wall.
// @fn 0x007CDC50 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallPeekRight_007CDC50(CPedBodyAnim_t* self, int32_t crouched)
{
    PeekFromWall(self, crouched != 0, BAT_WALL_PEEK_RIGHT, BAT_WALL_PEEK_RIGHT_ONEHANDED, BAT_WALL_PEEK_RIGHT_TWOHANDED);
}

// Rises from a crouch to fire over the wall; each kind of gun has two animations for it.
// @fn 0x004B2F90 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallFireVariant_004B2F90(CPedBodyAnim_t* self, int32_t second)
{
    int32_t gun = CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(self);
    int32_t anim;
    if (gun == GUN_NONE) {
        anim = BAT_WALL_FIRE_CROUCH_UP_THROWER;
    } else if (gun < GUN_FIRST_TWOHANDED) {
        anim = second != 0 ? BAT_WALL_FIRE_CROUCH_UP_ONEHANDED2 : BAT_WALL_FIRE_CROUCH_UP_ONEHANDED;
    } else {
        anim = second != 0 ? BAT_WALL_FIRE_CROUCH_UP_TWOHANDED2 : BAT_WALL_FIRE_CROUCH_UP_TWOHANDED;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_FIRE, anim);
}

// The dead body's side of being picked up.
// @fn 0x007CDD10 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateDeadcarryPickup_007CDD10(CPedBodyAnim_t* self, int32_t turned)
{
    int32_t anim;
    if (LiesForwards(self)) {
        anim = turned != 0 ? BAT_BODY_PICKUP_180_FWD : BAT_BODY_PICKUP_FWD;
    } else {
        anim = turned != 0 ? BAT_BODY_PICKUP_180_BKW : BAT_BODY_PICKUP_BKW;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DEADCARRY_PICKUP, anim);
}

// The dead body's side of being carried by someone who stands still.
// @fn 0x0048D470 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateDeadcarryStand_0048D470(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DEADCARRY_STAND, ANIM_NONE);
}

// The dead body's side of being carried by someone who turns.
// @fn 0x0048D480 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateDeadcarryTurn_0048D480(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DEADCARRY_TURN, ANIM_NONE);
}

// The dead body's side of being carried by someone who walks.
// @fn 0x0048D490 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateDeadcarryMove_0048D490(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DEADCARRY_MOVE, ANIM_NONE);
}

// The dead body's side of being dropped.
// @fn 0x007CDDA0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateDeadcarryDrop_007CDDA0(CPedBodyAnim_t* self, int32_t quick)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DEADCARRY_DROP, quick != 0 ? BAT_BODY_DROP_QUICK : BAT_BODY_DROP);
}

// Once the ped has been idle for long enough and is not aiming, tries to switch state by way of a skid while leaving
// the request as it was. Returns whether it did.
// @fn 0x0048D4D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_TryStartIdle_0048D4D0(CPedBodyAnim_t* self)
{
    if (self->m_idleLimit <= self->m_idleTimer && (self->m_pPed->pedFlags & PED_AIMING) == 0) {
        int32_t oldRequest = self->requestedState;
        CPedBodyAnim_t_SetStateSkid_0048CAA0(self, ANIM_NONE);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        self->requestedState = oldRequest;
        return 1;
    }
    return 0;
}

// First grapple attack: when the attacker's animation ends and nothing else was asked for, lets go.
// @fn 0x0048D9B0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateGrappleAttack1_0048D9B0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    if (self->m_blendDone != 0 && self->animIds[BT_GRAPPLE_ATTACK1] < BAT_GRAPPLED_ATTACK1_FISTS
        && self->requestedState == BT_GRAPPLE_ATTACK1) {
        CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(self);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    }
}

// Second grapple attack, like the first.
// @fn 0x0048D9F0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateGrappleAttack2_0048D9F0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    if (self->m_blendDone == 0) {
        return;
    }
    if (self->animIds[BT_GRAPPLE_ATTACK2] < BAT_GRAPPLED_ATTACK2_FISTS && self->requestedState == BT_GRAPPLE_ATTACK2) {
        CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(self);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    }
    if (self->m_blendDone != 0) {
        AT(int32_t, self, 0x164) = 0;
    }
}

// Third grapple attack, like the first.
// @fn 0x0048DA40 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateGrappleAttack3_0048DA40(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    if (self->m_blendDone != 0 && self->animIds[BT_GRAPPLE_ATTACK3] < BAT_GRAPPLED_ATTACK3_FISTS
        && self->requestedState == BT_GRAPPLE_ATTACK3) {
        CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(self);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    }
}

// Lies stunned after a fall. A ped that landed on its feet gets up straight away.
// @fn 0x0048DA80 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallStun_0048DA80(CPedBodyAnim_t* self)
{
    if (self->m_prevState == BT_FALL_LAND && self->animIds[BT_FALL_LAND] == BAT_FALL_LAND_UPRIGHT) {
        self->m_blendDone = 1;
        CPedBodyAnim_t_SetStateFallGetup_0048CF90(self, ANIM_NONE);
        return;
    }
    if (self->m_pCurAnim == nullptr) {
        // Stay in the previous animation.
        self->m_pCurAnim = self->m_pPrevAnim;
        self->m_pPrevAnim = nullptr;
        return;
    }
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 1);
}

// Hit while on the ground: plays the animation without blending, then goes back to lying stunned.
// @fn 0x0048DAE0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallDamage_0048DAE0(CPedBodyAnim_t* self)
{
    CEntityAnim* entityAnim = (CEntityAnim*)self->m_pPed->entityAnim;

    if (self->m_blendDone == 0) {
        if ((CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
            CEntityAnim_RemoveNonPartialAnims_004AF960(entityAnim);
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 1.0f);
        }
        CAnimBlendAssociation* anim = CurrentAnim(self);
        if ((anim->flags & ANIM_LOOP) != 0 || (anim->flags & ANIM_PLAYING) == 0) {
            self->m_blendDone = 1;
            if (self->requestedState != self->currentState && (anim->flags & ANIM_LOOP) != 0) {
                anim->flags &= ~ANIM_LOOP;
            }
        }
        if (self->m_blendDone == 0) {
            return;
        }
    }
    if ((CurrentAnim(self)->flags & ANIM_LOOP) == 0) {
        CPedBodyAnim_t_SetStateFallStun_0048CE90(self, ANIM_NONE);
    }
}

// The dead body falls from the carrier's shoulder and then stays in its death pose.
// @fn 0x0048DB80 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDeadcarryDrop_0048DB80(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    if (self->animIds[BT_DEADCARRY_DROP] == BAT_BODY_DROP_QUICK) {
        CurrentAnim(self)->flags |= 0x80;  // the animation's own movement moves the body (?)
        ((CEntityAnim*)self->m_pPed->entityAnim)->applyMovement = true;
    }
    if (self->requestedState == BT_FALL_DIE) {
        self->m_blendDone = 1;
    }
    if (self->m_blendDone != 0) {
        CPedBodyAnim_t_SetStateFallDie_0048CF40(self, BAT_FALL_DIE_POSE_BKW);
    }
}

// Keeps asking for the dodge to the left.
// @fn 0x0048DBE0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDodgeLeft_0048DBE0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DODGE_LEFT, ANIM_NONE);
}

// Keeps asking for the dodge on the spot.
// @fn 0x0048DBF0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDodgeCenter_0048DBF0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DODGE_CENTER, ANIM_NONE);
}

// Keeps asking for the dodge to the right.
// @fn 0x0048DC00 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDodgeRight_0048DC00(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DODGE_RIGHT, ANIM_NONE);
}

// Lands from a fall; stands up unless something else was asked for.
// @fn 0x0048E0C0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallLand_0048E0C0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    if (self->requestedState == self->currentState) {
        CPed_SetCollisionShape_004F9130(self->m_pPed, 0);
        CPedBodyAnim_t_SetStateStand1_0048DC10(self, ANIM_NONE);
    }
}

// Gets up after a fall and then stands, unless something else was asked for.
// @fn 0x0048E100 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateFallGetup_0048E100(CPedBodyAnim_t* self)
{
    int32_t isUpright = self->animIds[self->currentState] == BAT_FALL_GETUP_UPRIGHT;
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, isUpright);
    if (self->m_blendDone != 0 && self->requestedState == self->currentState) {
        CPedBodyAnim_t_SetStateStand1_0048DC10(self, ANIM_NONE);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    }
}

// Looks up a body animation by name; ANIM_NONE when there is none.
// @fn 0x004AE400 eax(ecx,s0)
extern "C" int32_t CPedBodyAnim_t_FindAnimIndexByName_004AE400(CPedBodyAnim_t* self, const char* name)
{
    void* entry = FindInHashBucket_007D1D10(AT(void*, self, 0x144), &name);
    if (entry == nullptr) {
        return ANIM_NONE;
    }
    return *(int32_t*)entry;
}

// Makes the ped stumble forwards for a moment, unless it did so just now.
// @fn 0x0048F250 void(ecx)
extern "C" void CPedBodyAnim_t_StartStumble_0048F250(CPedBodyAnim_t* self)
{
    if (AT(float, self, 0x1BC) <= 0.0f) {
        CPedBodyAnim_t_SetStateMove1_0048CA20(self, BAT_MOVE_STUMBLE_FORWARDS);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        AT(float, self, 0x1BC) = 0.5f;
        self->m_holdTimer = 0.25f;
    }
}

// Kicks. The kind picks the animation: 1 stomp, 2 plain kick, 3 kick with the melee weapon in hand,
// 4 kick at a door with a gun in hand.
// @fn 0x007CE1C0 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetStateKick_007CE1C0(CPedBodyAnim_t* self, int32_t kind, int32_t /*unused*/)
{
    CCharacter_GetCurrentInventoryItem_00421A6F(self->m_pPed);  // result unused

    // Original bug: any other kind, and a door kick without a gun, uses the kind itself as animation.
    int32_t anim = kind;
    if (kind == 1) {
        anim = BAT_KICK_STOMP;
    } else if (kind == 2) {
        anim = BAT_KICK;
    } else if (kind == 3) {
        anim = BAT_KICK_FISTS;
        if (CPed_IsHoldingMeleeWeapon_004FDFC0(self->m_pPed) != 0) {
            anim = CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self) + BAT_KICK_FISTS;
        }
    } else if (kind == 4) {
        if (CPed_IsHoldingTwoHandedGun_004F8A00(self->m_pPed) != 0) {
            anim = BAT_KICK_OBSTRUCT_2HANDEDGUN_DOOR;
        } else if (CPed_HasFirearm_004F89A0(self->m_pPed) != 0) {
            anim = BAT_KICK_OBSTRUCT_1HANDEDGUN_DOOR;
        }
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_KICK, anim);
    CPedBodyAnim_t_ChangeState_0048E970(self, 0);
}

// The attacker's side of the next grapple attack, with the weapon it holds. Returns whether it started.
// @fn 0x007CE300 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_StartGrappleAttack_007CE300(CPedBodyAnim_t* self)
{
    int32_t weapon = CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self);
    self->m_grappleIndex = -1;
    return StartNextGrappleAttack(self, BAT_GRAPPLE_ATTACK1_FISTS + weapon, BAT_GRAPPLE_ATTACK2_FISTS + weapon,
                                  BAT_GRAPPLE_ATTACK3_FISTS + weapon);
}

// The victim's side of the next grapple attack. The weapon is the attacker's melee weapon type;
// a negative one means the same as last time. Returns whether it started.
// @fn 0x007CE3E0 eax(ecx,s0)
extern "C" int32_t CPedBodyAnim_t_StartGrappleAttackIndex_007CE3E0(CPedBodyAnim_t* self, int32_t weapon)
{
    if (weapon >= 0) {
        self->m_grappleIndex = weapon;
    }
    weapon = self->m_grappleIndex;
    return StartNextGrappleAttack(self, BAT_GRAPPLED_ATTACK1_FISTS + weapon, BAT_GRAPPLED_ATTACK2_FISTS + weapon,
                                  BAT_GRAPPLED_ATTACK3_FISTS + weapon);
}

// Whether the left mouse button is down; never while input is off.
// @fn 0x0048FC10 eax()
extern "C" int32_t IsLeftMouseButtonDown_0048FC10()
{
    return IsLeftMouseDown();
}

// Whether the player may throw the next punch: the attack button is held, or the last punch was
// the final one of a combo (3) or there was none.
// @fn 0x007CE4D0 al(ecx)
extern "C" bool PlayerPunchCombo_CanPunch_007CE4D0(PlayerPunchCombo* self)
{
    bool canPunch = false;
    if (IsLeftMouseDown()) {
        canPunch = self->lastPunch >= 1 && self->lastPunch <= 6;
    }
    if (self->lastPunch == 0 || self->lastPunch == 3) {
        canPunch = true;
    }
    return canPunch;
}

// Whether the left mouse button is up; always while input is off.
// @fn 0x0048FC80 al()
extern "C" bool IsLeftMouseButtonUp_0048FC80()
{
    return !IsLeftMouseDown();
}

// The torso animation of each of the player's six punches; 0 for any other number.
// @fn 0x0048FCB0 eax(s0)
extern "C" int32_t GetPunchAnim_0048FCB0(int32_t punch)
{
    switch (punch) {
    case 1:
        return TAT_MELEE_ATTACK1_QUICK_START_LEFT;
    case 2:
        return TAT_MELEE_ATTACK2_QUICK;
    case 3:
        return TAT_MELEE_ATTACK3_QUICK_START_LEFT;
    case 4:
        return TAT_MELEE_ATTACK1_QUICK;
    case 5:
        return TAT_MELEE_ATTACK2_QUICK_START_LEFT;
    case 6:
        return TAT_MELEE_ATTACK3_QUICK;
    default:
        return 0;
    }
}

// Whether a punch animation belongs to the given step of the attack chain. Always so for the hard attacks.
// @fn 0x0048FD10 al(s0,s1)
extern "C" bool IsPunchAnimOfComboStep_0048FD10(int32_t anim, int32_t comboStep)
{
    switch (comboStep) {
    case COMBO_ATTACK1_QUICK:
        return anim == TAT_MELEE_ATTACK1_QUICK_START_LEFT || anim == TAT_MELEE_ATTACK1_QUICK;
    case COMBO_ATTACK2_QUICK:
        return anim == TAT_MELEE_ATTACK2_QUICK_START_LEFT || anim == TAT_MELEE_ATTACK2_QUICK;
    case COMBO_ATTACK3_QUICK:
        return anim == TAT_MELEE_ATTACK3_QUICK_START_LEFT || anim == TAT_MELEE_ATTACK3_QUICK;
    default:
        return true;
    }
}

// Whether the torso is aiming.
// @fn 0x00402540 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsAiming_00402540(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_AIM1 || self->m_state == TT_AIM2;
}

// Whether the torso is in a reload state with one of the later animations of the list, which start
// with cocking the shotgun.
// @fn 0x00437890 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsCockingGun_00437890(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return (state == TT_RELOAD1 || state == TT_RELOAD2) && self->stateAnim[state] >= TAT_RELOAD_SHOTGUN_COCK;
}

// The number of key frames in the sequence; a single frame counts as two.
// @fn 0x0048FDC0 eax(ecx)
extern "C" int32_t CAnimBlendSequence_t_GetNumFramesMinTwo_0048FDC0(CAnimBlendSequence_t* self)
{
    int32_t numFrames = (self->info >> 14) & 0x7FFF;
    return numFrames == 1 ? 2 : numFrames;
}
