// CPedBodyAnim_t: which full-body animation a ped plays. The "SetState" functions request a body
// state, the "GetNextState" functions turn the request into the state to enter, and the
// "UpdateState" functions advance the current one.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_TURN_BIG = 0x04,
    BT_MOVE1 = 0x06,
    BT_MOVE2 = 0x07,
    BT_SKID = 0x08,
    BT_IDLE1 = 0x09,
    BT_IDLELOOP1 = 0x0B,
    BT_DAMAGE = 0x0D,
    BT_DIE = 0x0E,
    BT_PEEK = 0x0F,
    BT_REACT = 0x11,
    BT_COMBAT_STANCE_TRANSITION = 0x1B,
    BT_COMBAT_STANCE = 0x1C,
    BT_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BT_COMBAT_STANCE_TURN = 0x20,
    BT_WEAPON_SPECIAL = 0x21,
    BT_GRAB = 0x22,
    BT_FALL_LAUNCH = 0x27,
    BT_FALL_FLAIL = 0x28,
    BT_FALL_FLAIL_DEATH = 0x29,
    BT_FALL_LAND = 0x2A,
    BT_FALL_STUN = 0x2B,
    BT_FALL_DAMAGE = 0x2C,
    BT_FALL_DIE = 0x2D,
    BT_FALL_DIE_DAMAGE = 0x2E,
    BT_FALL_GETUP = 0x2F,
    BT_USE = 0x30,
};

const int32_t STATE_NOT_LOCKED = 0x50;
const int32_t ANIM_NONE = 0x820;  // keep the state's present animation
const int32_t CLASS_PLAYER = 0x20F;
const uint32_t PED_IN_COMBAT_STANCE = 0x200;  // (?)

// One entry per body state.
struct BodyStateInfo {
    int32_t firstAnim;  // lowest animation id allowed in the state
    float blendTime;
    int32_t unk_8;
    int32_t blendsMovement;  // (?)
    int32_t isAlternate;  // twin of the state before it, used to blend from one anim to another
    int32_t unk_14;
};

}  // namespace

extern "C" {
extern const BodyStateInfo g_BodyStateInfo_00690008[];
extern const int32_t g_NextStateFromDamage_0064F3F0[];
extern const int32_t g_NextStateFromDie_0064F538[];
extern const int32_t g_NextStateFromFallGetup_00651F80[];
extern void* g_NextStateFunctions_006549F8[];
extern uint32_t g_GameTimeMs_006ECE6C;
extern BloodSplatConfig_t* g_BloodSplatConfig_0076DFBC;

// @abi 0x005167A0 void(s0)
void AdvanceCrouchTurn180_005167A0(CPedBodyAnim_t* bodyAnim);
// @abi 0x005167E0 void(s0)
void AdvanceCrouchSidestep_005167E0(CPedBodyAnim_t* bodyAnim);
// @abi 0x0048C3A0 void(ecx,s0,s1,s2)
void CPedBodyAnim_t_UpdateMoveBlend_0048C3A0(CPedBodyAnim_t* self, int32_t a1, int32_t a2, int32_t a3);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x0042B750 eax(ecx)
int32_t CPedBodyAnim_t_IsState13Anim366To369_0042B750(CPedBodyAnim_t* self);
// @abi 0x007B9F60 eax(ecx)
int32_t CPedBodyAnim_t_IsState13Anim36ATo36B_007B9F60(CPedBodyAnim_t* self);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x00489CB0 eax(ecx)
int32_t CPedBodyAnim_t_GetUseAnimIndex_00489CB0(CPedBodyAnim_t* self);
// @abi 0x004F8D70 al(ecx)
bool CPed_IsCrouching_004F8D70(CPed* self);
word_t Mem_Alloc_00580ED0(word_t size);
void* BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(BloodSplatConfig_t* self);
// @abi 0x005959F0 void(ecx,s0,s1)
void BloodSplatConfig_t_SplatWeaponHit_005959F0(BloodSplatConfig_t* self, CPed* ped, int32_t hitKind);

int32_t CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(CPedBodyAnim_t* self);
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
}

namespace {

CAnimBlendAssociation* CurrentAnim(const CPedBodyAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

float TotalTime(const CAnimBlendAssociation* anim)
{
    return ((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

bool IsMoving(int32_t state)
{
    return state == BT_MOVE1 || state == BT_MOVE2;
}

// Landing with anim 588 and getting up with anim 693 do not count as being down: a ped in them
// is hit and dies like a standing one (IsFallenOrDying leaves the same two out).
bool IsFallAnimOnFeet(const CPedBodyAnim_t* self)
{
    return (self->currentState == BT_FALL_LAND && self->animIds[BT_FALL_LAND] == 0x588)
        || (self->currentState == BT_FALL_GETUP && self->animIds[BT_FALL_GETUP] == 0x693);
}

}  // namespace

// Update of body state 48, turning round while crouched.
// @fn 0x0048B2A0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouchTurn180_0048B2A0(CPedBodyAnim_t* self)
{
    AdvanceCrouchTurn180_005167A0(self);
}

// Update of body state 49, stepping sideways while crouched.
// @fn 0x0048B2B0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCrouchSidestep_0048B2B0(CPedBodyAnim_t* self)
{
    AdvanceCrouchSidestep_005167E0(self);
}

// Damage was requested: picks the state to enter from the current one.
// @fn 0x0048B460 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDamage_0048B460(CPedBodyAnim_t* self)
{
    if (IsFallAnimOnFeet(self)) {
        self->nextState = BT_DAMAGE;
    } else {
        self->nextState = g_NextStateFromDamage_0064F3F0[self->currentState];
    }
}

// Death was requested: picks the state to enter from the current one.
// @fn 0x0048B4B0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDie_0048B4B0(CPedBodyAnim_t* self)
{
    if (IsFallAnimOnFeet(self)) {
        self->nextState = BT_DIE;
    } else {
        self->nextState = g_NextStateFromDie_0064F538[self->currentState];
    }
}

// Getting up was requested: picks the state to enter from the current one. Anim 693 goes
// straight to getting up where the table would stun the ped first.
// @fn 0x0048B900 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallGetup_0048B900(CPedBodyAnim_t* self)
{
    self->nextState = g_NextStateFromFallGetup_00651F80[self->currentState];
    if (self->nextState == BT_FALL_STUN && self->requestedState == BT_FALL_GETUP
        && self->animIds[BT_FALL_GETUP] == 0x693) {
        self->nextState = BT_FALL_GETUP;
    }
}

// True when the ped is down or dying: landing, lying, hit or dying on the ground, in the first
// three quarters of getting up, or dead with its death animation no longer playing (flag 2).
// @fn 0x00427261 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    if (state == BT_FALL_LAND && self->animIds[BT_FALL_LAND] != 0x588) {
        return 1;
    }
    if (state == BT_FALL_STUN || state == BT_FALL_DAMAGE || state == BT_FALL_DIE || state == BT_FALL_DIE_DAMAGE) {
        return 1;
    }
    if (state == BT_FALL_GETUP && self->animIds[BT_FALL_GETUP] != 0x693) {
        const CAnimBlendAssociation* anim = CurrentAnim(self);
        if (TotalTime(anim) * 0.75 > anim->currentTime) {
            return 1;
        }
    }
    if (state == BT_DIE) {
        const CAnimBlendAssociation* anim = CurrentAnim(self);
        if (anim != nullptr && (anim->flags & 2) == 0) {
            return 1;
        }
    }
    return 0;
}

// True when a peek animation (state F or 36) has reached its end.
// @fn 0x0048BDC0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsPeekFinished_0048BDC0(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_PEEK && self->currentState != 0x36) {
        return 0;
    }
    const CAnimBlendAssociation* anim = CurrentAnim(self);
    return TotalTime(anim) <= anim->currentTime;
}

// @fn 0x0048BE00 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsDraggingFromShadows_0048BE00(CPedBodyAnim_t* self)
{
    return self->currentState == BT_USE && self->animIds[BT_USE] == 0x79B;
}

// @fn 0x0048BE20 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(CPedBodyAnim_t* self)
{
    return self->currentState == BT_DAMAGE && self->animIds[BT_DAMAGE] == 0x36C;
}

// @fn 0x0048BE40 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsDeadbodyGasDropAnim_0048BE40(CPedBodyAnim_t* self)
{
    int32_t animId = self->animIds[self->currentState];
    return animId == 0x7A5 || animId == 0x7A6;
}

// True when the ped is dying in an execution.
// The original also tests every fourth anim from 37F and anim 427 by themselves; both lie
// inside the first range.
// @fn 0x0048BEC0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self)
{
    if (self->currentState != BT_DIE) {
        return 0;
    }
    int32_t animId = self->animIds[BT_DIE];
    return (animId >= 0x37F && animId < 0x428) || (animId >= 0x428 && animId < 0x449);
}

// Works out the state to enter for the requested state.
// @fn 0x0048C140 void(ecx)
extern "C" void CPedBodyAnim_t_ComputeNextState_0048C140(CPedBodyAnim_t* self)
{
    CallThis<void>(g_NextStateFunctions_006549F8[self->requestedState], self);

    if ((self->nextState == 0 || self->nextState == BT_COMBAT_STANCE_TRANSITION)
        && (self->m_pPed->pedFlags & PED_IN_COMBAT_STANCE) != 0) {
        self->nextState = BT_COMBAT_STANCE;
    }
    // Damage anims up to 268 do not hold up the combat stance states.
    if (self->currentState == BT_DAMAGE && self->animIds[BT_DAMAGE] <= 0x268
        && self->requestedState >= BT_COMBAT_STANCE_TRANSITION && self->requestedState <= BT_COMBAT_STANCE_TURN) {
        self->nextState = self->requestedState;
    }
}

// Update of body state 05.
// @fn 0x0048C560 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateMoveStart_0048C560(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateMoveBlend_0048C3A0(self, 1, 1, 0);
}

// Update of body state 08: decides when the skid may give way to the requested state.
// @fn 0x0048C570 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateSkid_0048C570(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateMoveBlend_0048C3A0(self, 1, 0, 0);

    int32_t requested = self->requestedState;
    if (IsMoving(requested) || requested == BT_TURN_BIG) {
        // The current anim, else the first blend anim, else the previous anim.
        void* anim = self->m_pCurAnim;
        for (int i = 0; anim == nullptr && i < 4; i++) {
            anim = self->m_pBlendAnims[i];
        }
        if (anim == nullptr) {
            anim = self->m_pPrevAnim;
        }
        if (((CAnimBlendAssociation*)anim)->currentTime > 0.3f) {
            self->m_blendDone = 1;
        }
    }
    if (self->m_moveBlend >= 0.99f && (self->m_pPed->pedFlags & PED_IN_COMBAT_STANCE) != 0) {
        self->m_blendDone = 1;
    }
    if (requested == 0x46) {
        self->m_blendDone = 1;
    }
}

// Update of body state 3B: moves in step with the other ped of the carry, for as long as that
// one is in its move state.
// @fn 0x0048C7E0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDeadcarryMove_0048C7E0(CPedBodyAnim_t* self)
{
    CPed* partner = AT(CPed*, self->m_pPed, 0x340);
    CPedBodyAnim_t* partnerAnim = partner->m_pBodyAnim;
    if (partnerAnim->currentState != BT_MOVE1) {
        self->m_blendDone = 1;
        return;
    }

    self->m_moveDirX = partnerAnim->m_moveDirX;
    self->m_moveDirZ = partnerAnim->m_moveDirZ;
    CPedBodyAnim_t_UpdateMoveBlend_0048C3A0(self, 0, self->m_prevState == 0x38, 0);

    for (int i = 0; i < 4; i++) {
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->m_pBlendAnims[i];
        if (anim != nullptr) {
            float time = CPedBodyAnim_t_GetCurrentAnim_004179DD(partnerAnim)->currentTime;
            CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, time);
        }
    }
}

// True when the ped is being executed or dragged from the shadows.
// The original also tests every fourth anim from 29C and anim 344 by themselves; both lie
// inside the first range.
// @fn 0x007CD8D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self)
{
    if (self->currentState == BT_DAMAGE) {
        int32_t animId = self->animIds[BT_DAMAGE];
        if ((animId >= 0x29C && animId < 0x345) || (animId >= 0x345 && animId < 0x366)) {
            return 1;
        }
    }
    return CPedBodyAnim_t_IsState13Anim366To369_0042B750(self) != 0
        || CPedBodyAnim_t_IsState13Anim36ATo36B_007B9F60(self) != 0
        || CPedBodyAnim_t_IsDraggedFromShadows_0048BE20(self) != 0;
}

// Requests a body state and the animation to play in it (ANIM_NONE keeps the one it has).
// While the state is locked only damage, death and reactions get through, and they unlock it.
// @fn 0x0048C950 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId)
{
    if (AT(int32_t, self->m_pPed, 0x2D0) != 0) {
        return;
    }
    if (self->m_lockedState != STATE_NOT_LOCKED) {
        if (state != BT_DAMAGE && state != BT_DIE && state != BT_REACT) {
            return;
        }
        self->m_lockedState = STATE_NOT_LOCKED;
    }

    if (animId != ANIM_NONE) {
        if (state < 0x4F && g_BodyStateInfo_00690008[state + 1].isAlternate != 0) {
            int32_t current = self->currentState;
            if (self->animIds[current] == animId) {
                // Already playing it.
                self->requestedState = current;
                return;
            }
            if (state == current) {
                // Another anim of the same state: blend to it through the twin state.
                state++;
            }
        }
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self, state, animId);
    }
    self->requestedState = state;
}

// Makes a big turn on the spot; a crouched ped uses its crouched turn instead.
// @fn 0x007CDA20 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateTurnBig_007CDA20(CPedBodyAnim_t* self, int32_t animId)
{
    if (CPed_IsCrouching_004F8D70(self->m_pPed)) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, 0x48, ANIM_NONE);
    } else {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_TURN_BIG, animId);
    }
}

// Starts moving, or changes the way of moving once the last change has blended in.
// @fn 0x0048CA20 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateMove1_0048CA20(CPedBodyAnim_t* self, int32_t animId)
{
    if (self->m_moveBlend < 1.0f && IsMoving(self->currentState)
        && g_BodyStateInfo_00690008[self->m_prevState].blendsMovement != 0) {
        return;
    }
    if (!IsMoving(self->currentState)) {
        AT(uint32_t, self->m_pPed, 0x3B0) = g_GameTimeMs_006ECE6C;  // when it began to move
    }
    if (AT(float, self, 0x1BC) <= 0.0f) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_MOVE1, animId);
    }
}

// Skids to a stop.
// @fn 0x0048CAA0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateSkid_0048CAA0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_SKID, animId);
}

// Plays an idle animation.
// @fn 0x0048CAB0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateIdle1_0048CAB0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_IDLE1, animId);
}

// Plays a looping idle animation.
// @fn 0x0048CAC0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_IDLELOOP1, animId);
}

// Dies. The player has deaths of its own in the wall states (31 to 36) and in a dive (41, 42).
// @fn 0x0046D780 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateDie_0046D780(CPedBodyAnim_t* self, int32_t animId)
{
    if (self->m_pPed->classFlags == CLASS_PLAYER) {
        int32_t state = self->currentState;
        if (state >= 0x31 && state < 0x37) {
            animId = 0x374;
        } else if (state == 0x41 || state == 0x42) {
            animId = 0x375;
        }
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DIE, animId);
}

// Dies with the animation the ped chooses, or, when it answers 81F, with the death that goes
// with its present damage animation.
// @fn 0x0048CB70 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateDieFromDamage_0048CB70(CPedBodyAnim_t* self)
{
    if (CallThis<int32_t>(VFUNC(self->m_pPed, 0x1EC), self->m_pPed) != 0) {
        return;
    }
    if (CallThis<int32_t>(VFUNC(self->m_pPed, 0x1E0), self->m_pPed) == 0x81F) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DIE, self->animIds[BT_DAMAGE] + 0xE3);
    } else {
        int32_t animId = CallThis<int32_t>(VFUNC(self->m_pPed, 0x1E0), self->m_pPed);
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DIE, animId);
    }
}

// Peeks.
// @fn 0x0048CBD0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStatePeek_0048CBD0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_PEEK, animId);
}

// Plays a reaction.
// @fn 0x0048CBE0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateReact_0048CBE0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_REACT, animId);
}

// Charges up a shot in the combat stance.
// @fn 0x0048CCC0 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateCombatStanceFireCharge_0048CCC0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE_FIRE_CHARGE, ANIM_NONE);
}

// Plays a weapon's special move.
// @fn 0x0048CCD0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWeaponSpecial_0048CCD0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WEAPON_SPECIAL, animId);
}

// Grabs.
// @fn 0x0048CCE0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateGrab_0048CCE0(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAB, animId);
}

// Is thrown off the feet.
// @fn 0x0048CE50 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_LAUNCH, animId);
}

// Flails while falling.
// @fn 0x0048CE60 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallFlail_0048CE60(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_FLAIL, animId);
}

// Flails while falling to the death.
// @fn 0x0048CE70 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallFlailDeath_0048CE70(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_FLAIL_DEATH, animId);
}

// Lands after a fall.
// @fn 0x0048CE80 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallLand_0048CE80(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_LAND, animId);
}

// Lies stunned on the ground.
// @fn 0x0048CE90 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallStun_0048CE90(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_STUN, animId);
}

// Is hit while on the ground. Three of the animations also splat blood on the ped.
// @fn 0x0048CEA0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallDamage_0048CEA0(CPedBodyAnim_t* self, int32_t animId)
{
    int32_t hitKind = -1;
    if (animId == 0x5BA) {
        hitKind = 3;
    } else if (animId == 0x5BC) {
        hitKind = 2;
    } else if (animId == 0x5BB) {
        hitKind = 0;
    }
    if (hitKind != -1) {
        if (g_BloodSplatConfig_0076DFBC == nullptr) {
            BloodSplatConfig_t* config = (BloodSplatConfig_t*)Mem_Alloc_00580ED0(0xCDBC);
            if (config != nullptr) {
                config = (BloodSplatConfig_t*)BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(config);
            }
            g_BloodSplatConfig_0076DFBC = config;
        }
        BloodSplatConfig_t_SplatWeaponHit_005959F0(g_BloodSplatConfig_0076DFBC, self->m_pPed, hitKind);
    }

    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_DAMAGE, animId);

    // Hit again in the same state: play the animation from its start.
    if (self->currentState == BT_FALL_DAMAGE) {
        CAnimBlendAssociation* anim = CurrentAnim(self);
        if (anim != nullptr && (anim->flags & 4) == 0) {
            CAnimBlendAssociation_Start_004AAB80(anim, 0.0f);
        }
    }
}

// Dies on the ground.
// @fn 0x0048CF40 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_DIE, animId);
}

// Is hit while dead on the ground; a new hit plays the animation from its start.
// @fn 0x0048CF50 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallDieDamage_0048CF50(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_DIE_DAMAGE, animId);
    if (self->currentState == BT_FALL_DIE_DAMAGE) {
        CAnimBlendAssociation* anim = CurrentAnim(self);
        if (anim != nullptr) {
            CAnimBlendAssociation_Start_004AAB80(anim, 0.0f);
        }
    }
}

// Gets up from the ground.
// @fn 0x0048CF90 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateFallGetup_0048CF90(CPedBodyAnim_t* self, int32_t animId)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_FALL_GETUP, animId);
}

// Uses an object, with the animation for its kind. The player has a crouched version for kind E.
// @fn 0x0048CFA0 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateUseSwitch_0048CFA0(CPedBodyAnim_t* self)
{
    int32_t useIndex = CPedBodyAnim_t_GetUseAnimIndex_00489CB0(self);
    int32_t animId = useIndex + 0x69A;
    if (useIndex == 0xE && self->m_pPed->classFlags == CLASS_PLAYER && CPed_IsCrouching_004F8D70(self->m_pPed)) {
        animId = 0x6BD;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_USE, animId);
}

// Switches an object off, with the animation for its kind.
// @fn 0x007CDBC0 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateUseOffSwitch_007CDBC0(CPedBodyAnim_t* self)
{
    int32_t useIndex = CPedBodyAnim_t_GetUseAnimIndex_00489CB0(self);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_USE, useIndex + 0x6BE);
}
