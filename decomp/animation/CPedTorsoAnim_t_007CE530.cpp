// CPedTorsoAnim_t: the state machine for the upper body of a ped (aim, fire, melee, hold ...).
// Each state owns one animation; a state change blends from the previous one to the new one.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/String_t.h"

// Torso states, as GetTorsoStateName calls them.
enum {
    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_AIM2 = 2,
    TT_FIRE = 3,
    TT_FIRE_CHARGE1 = 4,
    TT_FIRE_CHARGE2 = 5,
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK2 = 7,
    TT_MELEE_ATTACK3 = 8,
    TT_MELEE_HARD_HOLD = 9,
    TT_HOLD1 = 12,
    TT_HOLD2 = 13,
    TT_PICKUP = 14,
    TT_IDLE1 = 27,
    TT_TEST = 31,
};

// Torso animation ids, named after the table at 00690DE0.
enum {
    TAT_AIM_NAILGUN = 0x1,  // first of one aim animation per gun type
    TAT_AIM_THROW_C = 0x35,  // _C: crouching
    TAT_AIM_THROW = 0x36,
    TAT_FIRE_THROW_C = 0x60,
    TAT_FIRE_THROW = 0x61,
    TAT_MELEE_ATTACK1_QUICK = 0x65,  // each of these: one per melee weapon type
    TAT_MELEE_ATTACK1_HARD = 0x6F,
    TAT_MELEE_ATTACK1_QUICK_START_LEFT = 0x7C,
    TAT_MELEE_ATTACK2_QUICK = 0x7D,
    TAT_MELEE_ATTACK2_HARD = 0x87,
    TAT_MELEE_ATTACK2_QUICK_START_LEFT = 0x91,
    TAT_MELEE_ATTACK3_QUICK = 0x92,
    TAT_MELEE_ATTACK3_HARD = 0x9C,
    TAT_MELEE_ATTACK3_QUICK_START_LEFT = 0xA6,
    TAT_HOLD_FISTS = 0xB5,  // one per melee weapon type
    TAT_HOLD_CHAINSAW = 0xBA,
    TAT_HOLD_ONEHANDED = 0xBC,
    TAT_HOLD_TWOHANDED = 0xBD,
    TAT_HOLD_TWOHANDED_IDLE = 0xBE,
    TAT_HOLD_TWOHANDED_AWARE = 0xBF,
    TAT_HOLD_SNEAK_TWOHANDED = 0xE1,
    TAT_HOLD_SNEAK_TWOHANDED_C = 0xE2,
    TAT_HOLD_SNEAK_RUN_FISTS = 0xEE,  // one per melee weapon type
    TAT_HOLD_SNEAK_RUN_ONEHANDED = 0xF4,
    TAT_HOLD_SNEAK_RUN_TWOHANDED = 0xF5,
    TAT_HOLD_SNEAK_RUN_ONEHANDED_C = 0xF6,
    TAT_HOLD_SNEAK_RUN_TWOHANDED_C = 0xF7,
    TAT_HOLD_WALLSQUASH_ONEHANDED = 0xFD,
    TAT_HOLD_WALLSQUASH_ONEHANDED_LEFT = 0xFE,
    TAT_HOLD_WALLSQUASH_ONEHANDED_RIGHT = 0xFF,
    TAT_HOLD_WALLSQUASH_TWOHANDED = 0x100,
    TAT_HOLD_WALLSQUASH_TWOHANDED_LEFT = 0x101,
    TAT_HOLD_WALLSQUASH_TWOHANDED_RIGHT = 0x102,
    TAT_HOLD_WALLSQUASH_MOVE_ONEHANDED_LEFT = 0x103,
    TAT_HOLD_WALLSQUASH_MOVE_ONEHANDED_RIGHT = 0x104,
    TAT_HOLD_WALLSQUASH_MOVE_TWOHANDED_LEFT = 0x105,
    TAT_HOLD_WALLSQUASH_MOVE_TWOHANDED_RIGHT = 0x106,
    TAT_HOLD_WALLSQUASH_END_MELEE_LEFT = 0x107,
    TAT_HOLD_WALLSQUASH_END_MELEE_RIGHT = 0x108,
    TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED = 0x109,
    TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED2 = 0x10A,
    TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED_LEFT = 0x10B,
    TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED_RIGHT = 0x10C,
    TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED = 0x10D,
    TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED2 = 0x10E,
    TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED_LEFT = 0x10F,
    TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED_RIGHT = 0x110,
    TAT_HOLD_WALLSQUASH_CROUCH_MOVE_ONEHANDED_LEFT = 0x111,
    TAT_HOLD_WALLSQUASH_CROUCH_MOVE_ONEHANDED_RIGHT = 0x112,
    TAT_HOLD_WALLSQUASH_CROUCH_MOVE_TWOHANDED_LEFT = 0x113,
    TAT_HOLD_WALLSQUASH_CROUCH_MOVE_TWOHANDED_RIGHT = 0x114,
    TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_LEFT = 0x115,  // the table repeats the 107/108 names here
    TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_RIGHT = 0x116,
    TAT_HOLD_OBSTRUCT_MELEE = 0x12C,
    TAT_HOLD_OBSTRUCT_1HANDEDGUN = 0x12D,
    TAT_HOLD_OBSTRUCT_1HANDEDGUN_ZOOM = 0x12E,
    TAT_HOLD_OBSTRUCT_2HANDEDGUN = 0x12F,
    TAT_HOLD_OBSTRUCT_2HANDEDGUN_ZOOM = 0x130,
    TAT_PICKUP = 0x135,
    TAT_NONE = 0x1C0,  // number of animations, used for "not found"
};

enum {
    CLASS_PLAYER = 0x20F,  // CEntity::classFlags
    CLASS_WEAPON = 0x3001,

    WEAPON_CLASS_THROWN = 2,  // CWeapon_GetClass; 0 and 1 are melee weapons
    WEAPON_CLASS_GUN = 3,

    MELEE_NONE = 5,  // melee weapon types: 0 fists, 1 and 2 beaters, 3 and 4 blades
    MELEE_BEATER1 = 1,
    MELEE_BEATER2 = 2,

    GUN_FIRST_TWOHANDED = 8,  // gun types 0-7 are one-handed
    GUN_CHAINSAW = 13,
    GUN_NONE = 14,

    COLLECTABLE_CHAINSAW = 0x6E,

    ANIM_LINKED = 1,  // CAnimBlendAssociation::flags

    PED_AIMING = 0x200,  // CPed::pedFlags (?): picks the _ZOOM animations
};

struct TorsoAnimName {
    const char* name;
    int32_t unk_04;  // -1 in the file
    int32_t unk_08;
};

struct TorsoStateInfo {
    int32_t firstAnim;  // first animation id that belongs to the state
    float blendTime;
    int32_t interrupts;
    int32_t unk_0C;
    int32_t isSecondHalf;  // second state of a pair such as TT_AIM1 / TT_AIM2
    int32_t unk_14;
};

// Per melee weapon type, in seconds.
struct MeleeTiming {
    float attackEnd[3];
    uint8_t unk_0C[0xB4];
};

extern "C" {
extern TorsoAnimName g_TorsoAnimNames_00690DE0[449];
extern TorsoStateInfo g_TorsoStates_006922F0[32];
extern void* g_TorsoTransitions_00659118[32];
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_PlayerConfig_0076E608;
extern MeleeTiming g_MeleeTimings_0076E610[];
extern CPlayer* g_Player_00789490;

void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
int32_t CWeapon_GetClass_00603490(CWeapon* self);
int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self);
int32_t CWeaponCollectable_GetGunAnimGroup_00527590(CWeaponCollectable* self);
int32_t CCollectable_GetType_00526960(CWeaponCollectable* self);
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
int32_t CPed_HasFirearm_004F89A0(CPed* self);
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
int32_t CPed_IsCrouching_004F8D70(CPed* self);
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
int32_t PedCondition_t_IsTimedStateActive_00474020(void* self);
void CEntityAnim_RemoveAssociation_004AF950(CEntityAnim* self, CAnimBlendAssociation* anim);
void CEntityAnim_RemovePartialAnims_004AF970(CEntityAnim* self);
void CEntityAnim_SetFadeOut_004AF910(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target);
void CEntityAnim_SetBlendTo_004AF8F0(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target);
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void GetTorsoStateName_0048FF80(int32_t state, String_t* out);
void CPedTorsoAnim_t_UpdateBlendIn_00490750(CPedTorsoAnim_t* self, int32_t waitForEnd, int32_t snap);
void CPedTorsoAnim_t_UpdateMeleeAttack_00491440(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
void CPedTorsoAnim_t_SetStateAnim_00491820(CPedTorsoAnim_t* self, int32_t state, int32_t anim);
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
}
// @abi 0x007D1270 void(s0)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00603490 eax(ecx)
// @abi 0x005272E0 eax(ecx)
// @abi 0x00527590 eax(ecx)
// @abi 0x00526960 eax(ecx)
// @abi 0x004F8A20 eax(ecx)
// @abi 0x004FDFC0 eax(ecx)
// @abi 0x004F8A00 eax(ecx)
// @abi 0x004F89A0 eax(ecx)
// @abi 0x004F8AA0 eax(ecx)
// @abi 0x004F8D70 eax(ecx)
// @abi 0x007CD380 eax(ecx)
// @abi 0x00474020 eax(ecx)
// @abi 0x004AF950 void(ecx,s0)
// @abi 0x004AF970 void(ecx)
// @abi 0x004AF910 void(ecx,s0,s1,s2)
// @abi 0x004AF8F0 void(ecx,s0,s1,s2)
// @abi 0x004AFAE0 void(ecx,s0,s1)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0048FF80 void(s0,s1)
// @abi 0x00490750 void(ecx,s0,s1)
// @abi 0x00491440 void(ecx)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x00491820 void(ecx,s0,s1)
// @abi 0x004919C0 eax(ecx,s0,s1,s2)

static inline CAnimBlendAssociation* CurAnim(CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

static inline CAnimBlendAssociation* PrevAnim(CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

// Whether the ped's animation group has this torso animation.
static inline bool HasAnim(CPedTorsoAnim_t* self, int32_t anim)
{
    return ((void**)self->animTable)[anim] != nullptr;
}

// Deletes the current and the previous animation.
// @fn 0x007CE530 void(ecx)
extern "C" void CPedTorsoAnim_t_DeleteAnims_007CE530(CPedTorsoAnim_t* self)
{
    if (self->m_pCurAnim) {
        QueueAnimDelete_007D1270(CurAnim(self));
    }
    if (self->m_pPrevAnim) {
        QueueAnimDelete_007D1270(PrevAnim(self));
    }
}

// Finds an idle animation (the ids from TT_IDLE1 up to TT_TEST) by its TAT_ name; TAT_NONE if there is none.
// @fn 0x0048FEF0 eax(s0)
extern "C" int32_t CPedTorsoAnim_t_FindTorsoAnimByName_0048FEF0(const char* name)
{
    int32_t end = g_TorsoStates_006922F0[TT_TEST].firstAnim;
    for (int32_t anim = g_TorsoStates_006922F0[TT_IDLE1].firstAnim; anim < end; anim++) {
        if (strcmp(name, g_TorsoAnimNames_00690DE0[anim].name) == 0) {
            return anim;
        }
    }
    return TAT_NONE;
}

// The TAT_ name of an animation, or null if the name is empty.
// @fn 0x0048FF60 eax(s0)
extern "C" const char* CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(int32_t anim)
{
    const char* name = g_TorsoAnimNames_00690DE0[anim].name;
    return name[0] != '\0' ? name : nullptr;
}

// Type of the melee weapon in the ped's hands (0 fists, 1-2 beaters, 3-4 blades), -1 if it is not one.
// @fn 0x007CE700 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(CPedTorsoAnim_t* self)
{
    if (!self->ped) {
        return -1;
    }
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
    if (!item || item->classFlags != CLASS_WEAPON) {
        return -1;
    }
    CWeapon* weapon = (CWeapon*)item->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) != 0 && CWeapon_GetClass_00603490(weapon) != 1) {
        return -1;
    }
    int32_t type = CWeaponCollectable_GetAmmoCategory_005272E0(item);
    return type == MELEE_NONE ? -1 : type;
}

// Animation group of the gun in the ped's hands (0-7 one-handed, 8-13 two-handed), -1 if it is not one.
// @fn 0x00431940 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_GetGunType_00431940(CPedTorsoAnim_t* self)
{
    if (!self->ped) {
        return -1;
    }
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
    if (!item || item->classFlags != CLASS_WEAPON) {
        return -1;
    }
    if (CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) != WEAPON_CLASS_GUN) {
        return -1;
    }
    int32_t type = CWeaponCollectable_GetGunAnimGroup_00527590(item);
    return type == GUN_NONE ? -1 : type;
}

// Which blow of the melee combo the current animation is:
// 1/2 first quick/hard, 3/4 second quick/hard, 5/6 third quick/hard, 0 none.
// @fn 0x004902F0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_GetMeleeAttackType_004902F0(CPedTorsoAnim_t* self)
{
    if (!self->m_pCurAnim) {
        return 0;
    }
    int32_t weaponType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self);
    if (weaponType == -1) {
        return 0;
    }
    switch (self->stateAnim[self->m_state] - weaponType) {
    case TAT_MELEE_ATTACK1_QUICK:
    case TAT_MELEE_ATTACK1_QUICK_START_LEFT:
        return 1;
    case TAT_MELEE_ATTACK1_HARD:
        return 2;
    case TAT_MELEE_ATTACK2_QUICK:
    case TAT_MELEE_ATTACK2_QUICK_START_LEFT:
        return 3;
    case TAT_MELEE_ATTACK2_HARD:
        return 4;
    case TAT_MELEE_ATTACK3_QUICK:
    case TAT_MELEE_ATTACK3_QUICK_START_LEFT:
        return 5;
    case TAT_MELEE_ATTACK3_HARD:
        return 6;
    }
    return 0;
}

// @fn 0x00412250 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsPlayerComboActive_00412250(CPedTorsoAnim_t* self)
{
    return self->playerComboType >= 1 && self->playerComboType <= 3;
}

// Whether the ped aims or fires, or is about to. Never true with a chainsaw or a throwable.
// @fn 0x007CE7D0 al(ecx)
extern "C" bool CPedTorsoAnim_t_IsAimingOrFiring_007CE7D0(CPedTorsoAnim_t* self)
{
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)) {
        CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
        if (CCollectable_GetType_00526960(item) == COLLECTABLE_CHAINSAW) {
            return false;
        }
    }
    if (CPed_IsHoldingThrowable_004F8A20(self->ped)) {
        return false;
    }
    if (self->m_state == TT_AIM1 || self->m_state == TT_AIM2 || self->m_state == TT_FIRE) {
        return true;
    }
    if (self->ped->pedFlags & 0x1000000) {
        return true;
    }
    return self->m_requestedState == TT_AIM1 || self->m_requestedState == TT_AIM2 || self->m_requestedState == TT_FIRE;
}

// Whether the player has been holding back a hard blow for longer than the configured time.
// @fn 0x00490460 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_HasPlayerHeldHardAttackLong_00490460(CPedTorsoAnim_t* self)
{
    CPed* ped = self->ped;
    if (ped->classFlags != CLASS_PLAYER) {
        return 0;
    }
    float holdStart = AT(float, ped, 0x67C);
    if (!(holdStart > 0.0f)) {
        return 0;
    }
    float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    float held = (float)(now - holdStart);
    return g_PlayerConfig_0076E608 < held && self->m_state == TT_MELEE_HARD_HOLD;
}

// Forgets the queued attack inputs and the combo step.
// @fn 0x004904E0 void(ecx,s0)
extern "C" void CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(CPedTorsoAnim_t* self, int32_t resetCC)
{
    self->inputIndex = -1;
    if (resetCC) {
        AT(int32_t, self, 0xCC) = -1;
    }
    self->inputQueue[0] = 0;
    self->inputQueue[1] = 0;
    self->inputQueue[2] = 0;
    self->comboStep = 0;
}

// The weapon of the item in the ped's hands, null with empty hands.
// @fn 0x00490600 eax(ecx)
extern "C" CWeapon* CPedTorsoAnim_t_GetCurrentWeapon_00490600(CPedTorsoAnim_t* self)
{
    if (!CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)) {
        return nullptr;
    }
    return (CWeapon*)CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)->primaryShot;
}

// Takes an animation off the ped, queues it for deletion and clears the pointer to it.
// @fn 0x00490630 void(ecx,s0)
extern "C" void CPedTorsoAnim_t_DestroyAnimAssociation_00490630(CPedTorsoAnim_t* self, CAnimBlendAssociation** anim)
{
    if ((*anim)->flags & ANIM_LINKED) {
        CEntityAnim_RemoveAssociation_004AF950((CEntityAnim*)self->ped->entityAnim, *anim);
    }
    QueueAnimDelete_007D1270(*anim);
    *anim = nullptr;
}

// Fades out the previous animation; 1 once it is gone.
// @fn 0x00490670 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_BlendOutPreviousAnim_00490670(CPedTorsoAnim_t* self, float time)
{
    CAnimBlendAssociation* anim = PrevAnim(self);
    if (!anim) {
        return 1;
    }
    if (anim->blendDelta >= 0.0f) {
        CEntityAnim_SetFadeOut_004AF910((CEntityAnim*)self->ped->entityAnim, anim, time, 0.0f);
    }
    return PrevAnim(self)->blendAmount > 0.0f ? 0 : 1;
}

// Debug check: builds a message if the state has no animation, and then drops it.
// @fn 0x004906D0 void(ecx)
extern "C" void CPedTorsoAnim_t_CheckCurrentAnim_004906D0(CPedTorsoAnim_t* self)
{
    if (self->m_pCurAnim) {
        return;
    }
    char message[100];
    String_t stateName;
    String_t_String_t_005FDA60(&stateName);
    GetTorsoStateName_0048FF80(self->m_state, &stateName);
    const char* stateText = stateName.text;
    const char* animName = CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(self->stateAnim[self->m_state]);
    sprintf(message, "Can't find anim %s for body state %s", animName, stateText);
    String_t_Dtor_005FDB40(&stateName);
}

// TT_DEFAULT: no torso animation of its own, only fades out the last one.
// @fn 0x004908A0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateDefault_004908A0(CPedTorsoAnim_t* self)
{
    if (self->stateDone) {
        return;
    }
    if (self->skipBlend) {
        CEntityAnim_RemovePartialAnims_004AF970((CEntityAnim*)self->ped->entityAnim);
        self->stateDone = 1;
        self->skipBlend = 0;
        return;
    }
    if (CPedTorsoAnim_t_BlendOutPreviousAnim_00490670(self, g_TorsoStates_006922F0[self->m_state].blendTime)) {
        self->stateDone = 1;
    }
    g_TorsoStates_006922F0[self->m_state].blendTime = 0.2f;
}

// TT_FIRE_CHARGE1/2: tracks how far the throw is charged (0 to 1).
// @fn 0x00490930 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateFireCharge_00490930(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    bool starting = !(CurAnim(self)->flags & ANIM_LINKED);
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 0, 0);
    // going from one charge state to the other carries the charge over
    if (starting && (self->previousState == TT_FIRE_CHARGE1 || self->previousState == TT_FIRE_CHARGE2)) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10(CurAnim(self), PrevAnim(self)->currentTime);
    }
    float fraction = CurAnim(self)->currentTime / ((CAnimBlendHierarchy_t*)CurAnim(self)->hierarchy)->totalTime;
    self->fireChargeFraction = fraction;
    if (fraction > 0.99f) {
        self->fireChargeFraction = 1.0f;
    }
}

// @fn 0x004909D0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateGrab_004909D0(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 0);
}

// TT_HOLD1/2: starts the hold animation, at once or blended, and is done when it is fully in.
// @fn 0x004909E0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateHold_004909E0(CPedTorsoAnim_t* self)
{
    CEntityAnim* entityAnim = (CEntityAnim*)self->ped->entityAnim;
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    if (self->stateDone) {
        return;
    }
    if (!(CurAnim(self)->flags & ANIM_LINKED)) {
        if (self->skipBlend) {
            CEntityAnim_RemovePartialAnims_004AF970(entityAnim);
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), 1.0f);
            self->skipBlend = 0;
        } else {
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), 0.0f);
            CEntityAnim_SetBlendTo_004AF8F0(entityAnim, CurAnim(self), g_TorsoStates_006922F0[self->m_state].blendTime, 1.0f);
            CPedTorsoAnim_t_BlendOutPreviousAnim_00490670(self, g_TorsoStates_006922F0[self->m_state].blendTime);
        }
    }
    if (CurAnim(self)->blendAmount > 0.99f) {
        self->stateDone = 1;
    }
}

// TT_IDLE1/2: done when the animation has ended or is fully blended in.
// @fn 0x00490E00 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateIdle_00490E00(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 0);
    if (CurAnim(self)->blendAmount > 0.99f) {
        self->stateDone = 1;
    }
}

// @fn 0x00490E30 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateBlock_00490E30(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 0, 0);
}

// @fn 0x00490E40 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateTest_00490E40(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 1);
}

// When the current blow of the combo ends, in seconds, for the weapon in hand.
// @fn 0x00491310 st0(ecx)
extern "C" float CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(CPedTorsoAnim_t* self)
{
    CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(self);
    int32_t meleeType = AT(int32_t, weapon->typeData, 0x28);
    const MeleeTiming* timing = &g_MeleeTimings_0076E610[meleeType];
    switch (self->comboStep) {
    case 0:
    case 2:
    case 5:
        return timing->attackEnd[0];
    case 1:
    case 4:
        return timing->attackEnd[1];
    case 3:
    case 6:
        return timing->attackEnd[2];
    }
    return 0.0f;
}

// Runs the requested state's selector, which looks up `transition` for the change from the current state.
// @fn 0x00491920 void(ecx)
extern "C" void CPedTorsoAnim_t_SelectTransition_00491920(CPedTorsoAnim_t* self)
{
    CallThis<void>(g_TorsoTransitions_00659118[self->m_requestedState], self);
}

// Second blow of a combo. A requested fire charge cuts it short.
// @fn 0x00491950 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateMeleeAttack2_00491950(CPedTorsoAnim_t* self)
{
    int32_t snap = self->previousState == TT_HOLD1 || self->previousState == TT_HOLD2;
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, snap);
    if (self->m_requestedState == TT_FIRE_CHARGE1 || self->m_requestedState == TT_FIRE_CHARGE2) {
        self->stateDone = 1;
        CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
        return;
    }
    CPedTorsoAnim_t_UpdateMeleeAttack_00491440(self);
}

// @fn 0x0041F300 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_DEFAULT, 0, skipBlend);
}

// Aims the gun or throwable in hand.
// @fn 0x00491AD0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartAim_00491AD0(CPedTorsoAnim_t* self)
{
    CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(self);
    if (self->ped->m_pBodyAnim->currentState == 4) {
        return 0;
    }
    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_THROWN) {
        // looks at the player's body, whoever this ped is
        CPedBodyAnim_t* playerBody = g_Player_00789490->m_pBodyAnim;
        int32_t playerState = playerBody->currentState;
        if ((playerState < 0x31 || playerState > 0x37) && !(uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerBody)) {
            if ((uint8_t)CPed_IsCrouching_004F8D70(self->ped)) {
                return CPedTorsoAnim_t_RequestState_004919C0(self, TT_AIM1, TAT_AIM_THROW_C, 0);
            }
            return CPedTorsoAnim_t_RequestState_004919C0(self, TT_AIM1, TAT_AIM_THROW, 0);
        }
    }
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType == -1) {
        return 0;
    }
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_AIM1, TAT_AIM_NAILGUN + gunType, 0);
}

// @fn 0x004488A0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartThrow_004488A0(CPedTorsoAnim_t* self)
{
    if ((uint8_t)CPed_IsCrouching_004F8D70(self->ped)) {
        CPedTorsoAnim_t_SetStateAnim_00491820(self, TT_AIM1, TAT_AIM_THROW_C);
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_FIRE, TAT_FIRE_THROW_C, 0);
    }
    CPedTorsoAnim_t_SetStateAnim_00491820(self, TT_AIM1, TAT_AIM_THROW);
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_FIRE, TAT_FIRE_THROW, 0);
}

// @fn 0x00404400 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartFireCharge_00404400(CPedTorsoAnim_t* self, int32_t anim)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_FIRE_CHARGE1, anim, 0);
}

// Goes to TT_HOLD1 with the given animation, or to TT_DEFAULT if the ped does not have it.
static inline int32_t RequestHold(CPedTorsoAnim_t* self, int32_t anim)
{
    if (HasAnim(self, anim)) {
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLD1, anim, 0);
    }
    return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
}

// Holds the weapon in hand the normal way.
// @fn 0x00491F50 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartHold_00491F50(CPedTorsoAnim_t* self)
{
    int32_t anim;
    int32_t meleeType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self);
    if (meleeType != -1) {
        anim = TAT_HOLD_FISTS + meleeType;
        if (anim == TAT_NONE) {
            return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
        }
        return RequestHold(self, anim);
    }

    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType < 0) {
        return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    }
    if (gunType == GUN_CHAINSAW) {
        anim = TAT_HOLD_CHAINSAW;
    } else if (gunType < GUN_FIRST_TWOHANDED) {
        anim = TAT_HOLD_ONEHANDED;
    } else if (self->ped->classFlags == CLASS_PLAYER) {
        anim = TAT_HOLD_TWOHANDED;
    } else {
        void* condition = ((CAutoPed*)self->ped)->aiTimers;
        if (condition && PedCondition_t_IsTimedStateActive_00474020(condition)) {
            anim = TAT_HOLD_TWOHANDED_AWARE;
        } else {
            anim = TAT_HOLD_TWOHANDED_IDLE;
        }
    }
    return RequestHold(self, anim);
}

// Holds the weapon in hand while sneaking fast.
// @fn 0x004922B0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartHoldSneakRun_004922B0(CPedTorsoAnim_t* self)
{
    int32_t anim;
    int32_t meleeType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self);
    // asks about the player, whoever this ped is
    if (CPed_IsHoldingItemType6_004F8AA0(g_Player_00789490)) {
        meleeType = MELEE_BEATER1;
    }
    if (meleeType != -1) {
        anim = TAT_HOLD_SNEAK_RUN_FISTS + meleeType;
        if (anim == TAT_NONE) {
            return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
        }
        return RequestHold(self, anim);
    }

    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType >= GUN_FIRST_TWOHANDED) {
        anim = (uint8_t)CPed_IsCrouching_004F8D70(self->ped) ? TAT_HOLD_SNEAK_RUN_TWOHANDED_C : TAT_HOLD_SNEAK_RUN_TWOHANDED;
    } else if (gunType >= 0) {
        anim = (uint8_t)CPed_IsCrouching_004F8D70(self->ped) ? TAT_HOLD_SNEAK_RUN_ONEHANDED_C : TAT_HOLD_SNEAK_RUN_ONEHANDED;
    } else {
        return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    }
    return RequestHold(self, anim);
}

// Picks the hold animation for a gun against a wall; no gun or a chainsaw goes back to TT_DEFAULT.
static inline int32_t RequestWallHold(CPedTorsoAnim_t* self, int32_t oneHanded, int32_t twoHanded)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType < 0 || gunType == GUN_CHAINSAW) {
        return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    }
    return RequestHold(self, gunType >= GUN_FIRST_TWOHANDED ? twoHanded : oneHanded);
}

// Holds a gun with the back against a wall.
// @fn 0x007CEC70 eax(ecx,s0,s1)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(CPedTorsoAnim_t* self, int32_t crouching, int32_t second)
{
    if (!crouching) {
        return RequestWallHold(self, TAT_HOLD_WALLSQUASH_ONEHANDED, TAT_HOLD_WALLSQUASH_TWOHANDED);
    }
    if (second) {
        return RequestWallHold(self, TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED2, TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED2);
    }
    return RequestWallHold(self, TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED, TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED);
}

// @fn 0x007CED40 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(CPedTorsoAnim_t* self, int32_t crouching)
{
    if (crouching) {
        return RequestWallHold(self, TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED_LEFT, TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED_LEFT);
    }
    return RequestWallHold(self, TAT_HOLD_WALLSQUASH_ONEHANDED_LEFT, TAT_HOLD_WALLSQUASH_TWOHANDED_LEFT);
}

// @fn 0x007CEDE0 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(CPedTorsoAnim_t* self, int32_t crouching)
{
    if (crouching) {
        return RequestWallHold(self, TAT_HOLD_WALLSQUASH_CROUCH_ONEHANDED_RIGHT, TAT_HOLD_WALLSQUASH_CROUCH_TWOHANDED_RIGHT);
    }
    return RequestWallHold(self, TAT_HOLD_WALLSQUASH_ONEHANDED_RIGHT, TAT_HOLD_WALLSQUASH_TWOHANDED_RIGHT);
}

// @fn 0x007CEE70 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquashMoveLeft_007CEE70(CPedTorsoAnim_t* self, int32_t crouching)
{
    if (crouching) {
        return RequestWallHold(self, TAT_HOLD_WALLSQUASH_CROUCH_MOVE_ONEHANDED_LEFT, TAT_HOLD_WALLSQUASH_CROUCH_MOVE_TWOHANDED_LEFT);
    }
    return RequestWallHold(self, TAT_HOLD_WALLSQUASH_MOVE_ONEHANDED_LEFT, TAT_HOLD_WALLSQUASH_MOVE_TWOHANDED_LEFT);
}

// @fn 0x0048FE50 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquashMoveRight_0048FE50(CPedTorsoAnim_t* self, int32_t crouching)
{
    if (crouching) {
        return RequestWallHold(self, TAT_HOLD_WALLSQUASH_CROUCH_MOVE_ONEHANDED_RIGHT, TAT_HOLD_WALLSQUASH_CROUCH_MOVE_TWOHANDED_RIGHT);
    }
    return RequestWallHold(self, TAT_HOLD_WALLSQUASH_MOVE_ONEHANDED_RIGHT, TAT_HOLD_WALLSQUASH_MOVE_TWOHANDED_RIGHT);
}

// Whether this is the player with a beater or a chainsaw, which have their own animations at a wall's end.
static inline bool IsPlayerWithBeater(CPedTorsoAnim_t* self)
{
    int32_t meleeType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self);
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
    if (item && CCollectable_GetType_00526960(item) == COLLECTABLE_CHAINSAW) {
        meleeType = MELEE_BEATER1;
    }
    return self->ped->classFlags == CLASS_PLAYER && (meleeType == MELEE_BEATER1 || meleeType == MELEE_BEATER2);
}

// At the left end of the wall.
// @fn 0x007CEF00 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquashEndLeft_007CEF00(CPedTorsoAnim_t* self, int32_t crouching)
{
    if (IsPlayerWithBeater(self)) {
        return RequestHold(self, crouching ? TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_LEFT : TAT_HOLD_WALLSQUASH_END_MELEE_LEFT);
    }
    return CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(self, crouching);
}

// At the right end of the wall.
// @fn 0x007CF000 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartHoldWallSquashEndRight_007CF000(CPedTorsoAnim_t* self, int32_t crouching)
{
    if (IsPlayerWithBeater(self)) {
        return RequestHold(self, crouching ? TAT_HOLD_WALLSQUASH_CROUCH_END_MELEE_RIGHT : TAT_HOLD_WALLSQUASH_END_MELEE_RIGHT);
    }
    return CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(self, crouching);
}

// Holds a two-handed gun while sneaking; anything else goes back to TT_DEFAULT.
// @fn 0x007CF0F0 al(ecx)
extern "C" bool CPedTorsoAnim_t_StartHoldSneakTwoHanded_007CF0F0(CPedTorsoAnim_t* self)
{
    if (CPedTorsoAnim_t_GetGunType_00431940(self) >= GUN_FIRST_TWOHANDED) {
        int32_t anim = (uint8_t)CPed_IsCrouching_004F8D70(self->ped) ? TAT_HOLD_SNEAK_TWOHANDED_C : TAT_HOLD_SNEAK_TWOHANDED;
        return RequestHold(self, anim) != 0;
    }
    return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0) != 0;
}

// Pulls the weapon in because something is right in front of the ped. Not during a melee attack.
// @fn 0x004927A0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartHoldObstruct_004927A0(CPedTorsoAnim_t* self)
{
    if (self->m_state == TT_MELEE_ATTACK1 || self->m_state == TT_MELEE_ATTACK2 || self->m_state == TT_MELEE_ATTACK3) {
        return 0;
    }
    int32_t anim;
    if (CPed_IsHoldingMeleeWeapon_004FDFC0(self->ped) || CPed_IsHoldingThrowable_004F8A20(self->ped)) {
        anim = TAT_HOLD_OBSTRUCT_MELEE;
    } else if (CPed_IsHoldingTwoHandedGun_004F8A00(self->ped)) {
        anim = (self->ped->pedFlags & PED_AIMING) ? TAT_HOLD_OBSTRUCT_2HANDEDGUN_ZOOM : TAT_HOLD_OBSTRUCT_2HANDEDGUN;
    } else if (CPed_HasFirearm_004F89A0(self->ped)) {
        anim = (self->ped->pedFlags & PED_AIMING) ? TAT_HOLD_OBSTRUCT_1HANDEDGUN_ZOOM : TAT_HOLD_OBSTRUCT_1HANDEDGUN;
    } else {
        return CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    }
    return RequestHold(self, anim);
}

// @fn 0x00492910 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartPickup_00492910(CPedTorsoAnim_t* self)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_PICKUP, TAT_PICKUP, 0);
}
