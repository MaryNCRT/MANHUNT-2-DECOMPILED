// Torso animation states (requests, updates and queries), body animation queries, bone drivers, and the
// lifetime of blend associations: linking, finishing, and the queue of animations waiting to be deleted.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendFrameData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimBlendNode_t.h"
#include "mh2/classes/CCompDriver.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CHeadDriver.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"

// Torso states, as GetTorsoStateName calls them.
enum {
    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_AIM2 = 2,
    TT_FIRE = 3,
    TT_WALLTAP = 11,
    TT_PICKUP = 14,
    TT_DROP = 15,
    TT_HOLSTER = 16,
    TT_SELECT = 17,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,
    TT_DAMAGE = 20,
    TT_BLOCK = 21,
    TT_BLOCK_RIGHT = 23,
    TT_READY = 25,
    TT_USE = 26,
    TT_IDLE1 = 27,
    TT_IDLELOOP1 = 29,
    TT_NONE = 32,
};

// Torso animation ids, named after the table at 00690DE0.
enum {
    TAT_WALLTAP_OBSTRUCT_ONEHANDED = 0xB3,
    TAT_DROP = 0x136,
    TAT_RELOAD_NAILGUN = 0x151,  // first of one reload animation per gun type
    TAT_RELOAD_SHOTGUN_COCK = 0x160,
    TAT_RELOAD_SHOTGUN_ZOOMCOCK = 0x161,
    TAT_RELOAD_SHOTGUN_ZOOMCOCK_C = 0x162,  // _C: crouching
    TAT_RELOAD_SNIPER_COCK = 0x163,
    TAT_RELOAD_SNIPER_ZOOMCOCK = 0x164,
    TAT_RELOAD_SNIPER_ZOOMCOCK_C = 0x165,
    TAT_DAMAGE_MELEE_BLOCK_QUICK_FISTS = 0x17A,  // first of the reactions to a blocked blow
    TAT_READY = 0x196,
};

// Body animation ids, named after the table at 00689E78. Each kind of blow has one per melee weapon type.
enum {
    BAT_FIRE_MELEE_HARD1_FIRST = 0x4A6,
    BAT_FIRE_MELEE_QUICK2_FIRST = 0x4B4,
    BAT_FIRE_MELEE_HARD2_FIRST = 0x4BE,
    BAT_FIRE_MELEE_QUICK2_FISTS_START_LEFT = 0x4C8,
    BAT_FIRE_MELEE_QUICK3_FIRST = 0x4C9,
    BAT_FIRE_MELEE_HARD3_FIRST = 0x4D3,
    BAT_FIRE_MELEE_QUICK3_FISTS_START_LEFT = 0x4DD,
    NUM_MELEE_WEAPON_TYPES = 5,
};

enum {
    // body states, as GetBodyStateName calls them
    BT_IDLE1 = 9,
    BT_IDLELOOP2 = 12,
    BT_PEEK = 15,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,  // these two play melee blows
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_WALL_PEEK = 54,

    CLASS_PLAYER = 0x20F,  // CEntity::classFlags

    GUN_SNIPER = 8,  // CPedTorsoAnim_t_GetGunType
    GUN_SHOTGUN = 10,

    // CAnimBlendAssociation::flags
    ANIM_LINKED = 1,
    ANIM_PLAYING = 2,
    ANIM_LOOP = 4,
    ANIM_UNLINK_WHEN_FINISHED = 0x10,
    ANIM_REVERSED = 0x200,
    ANIM_REVERSED_KEYS = 0x400,
    ANIM_FORCE_FINISH = 0x800,

    // CAnimBlendFrameData_t::flags
    // UpdateFrame (004AC450) fills up with the frame's own pose where animations give no movement or too little weight
    FRAME_BASE_POSE_FULL = 8,  // for full-body animations
    FRAME_BASE_POSE_PARTIAL = 0x10,  // for partial ones (association flag 0x20)

    BONE_WRITE_POSITION = 1,
    BONE_WRITE_ROTATION = 2,

    MAX_DELETED_ANIMS = 256,
};

struct TorsoStateInfo {
    int32_t firstAnim;  // first animation id that belongs to the state
    float blendTime;
    int32_t interrupts;
    int32_t unk_0C;
    int32_t isSecondHalf;  // second state of a pair such as TT_AIM1 / TT_AIM2
    int32_t unk_14;
};

extern "C" {
extern TorsoStateInfo g_TorsoStates_006922F0[32];
extern int32_t g_NumDeletedAnims_006EB040;
extern CAnimBlendAssociation* g_DeletedAnims_006EB048[MAX_DELETED_ANIMS];
extern FixedPool_t g_AnimAssociationPool_006EB448;
extern uint8_t vt_CAnimBlendAssociation_00659520[];

CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
bool CPed_IsCrouching_004F8D70(CPed* self);
int32_t CPedTorsoAnim_t_GetGunType_00431940(CPedTorsoAnim_t* self);
CWeapon* CPedTorsoAnim_t_GetCurrentWeapon_00490600(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
int32_t CPedTorsoAnim_t_StartAim_00491AD0(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_UpdateBlendIn_00490750(CPedTorsoAnim_t* self, int32_t waitForEnd, int32_t snap);
void CPedTorsoAnim_t_CheckCurrentAnim_004906D0(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
void CPedTorsoAnim_t_UpdateCurrentState_0041D416(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(CPedTorsoAnim_t* self, int32_t resetLastInput);
void CEntityAnim_RemovePartialAnims_004AF970(CEntityAnim* self);
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
void CAnimBlendHierarchy_t_Release_004ACAF0(CAnimBlendHierarchy_t* self);
void CAnimBlendNode_t_FindKeyFrame_004AD5A0(CAnimBlendNode_t* self);
// Stores a float at offset 0x18. The linker merged it with other setters: here it sets the blend amount.
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);
HierarchyKey_t* Hierarchy_t_FindBoneKey_005BB840(Clump_t* clump, int32_t boneId);
void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const Vec4* translation);
Heap_t* GetHeap_00580E30();
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
}
// @abi 0x00421A6F eax(ecx)
// @abi 0x004F8D70 al(ecx)
// @abi 0x00431940 eax(ecx)
// @abi 0x00490600 eax(ecx)
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
// @abi 0x0041F300 eax(ecx,s0)
// @abi 0x00491AD0 eax(ecx)
// @abi 0x00490750 void(ecx,s0,s1)
// @abi 0x004906D0 void(ecx)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x0041D416 void(ecx)
// @abi 0x004904E0 void(ecx,s0)
// @abi 0x004AF970 void(ecx)
// @abi 0x004AFAE0 void(ecx,s0,s1)
// @abi 0x004AAB80 void(ecx,s0)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x004ACAF0 void(ecx)
// @abi 0x004AD5A0 void(ecx)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x005BB840 eax(ecx,s0)
// @abi 0x005BB8E0 void(s0,s1,s2)
// @abi 0x00580E30 eax()
// @abi 0x00580D80 void(ecx,s0)
// @abi 0x005810C0 al(ecx,s0)

static inline CAnimBlendAssociation* CurAnim(CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

static inline CAnimBlendAssociation* PrevAnim(CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

static inline float TotalTime(CAnimBlendAssociation* anim)
{
    return ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

// The first state of a pair (TT_AIM1 ...) takes over the animation its second state was playing.
static inline void CopyAnimToFirstHalf(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    if (g_TorsoStates_006922F0[state].isSecondHalf) {
        self->stateAnim[state - 1] = self->stateAnim[state];
    }
}

// Drops the item in hand.
// @fn 0x00492920 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartDrop_00492920(CPedTorsoAnim_t* self)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_DROP, TAT_DROP, 0);
}

// Reloads the gun in hand; 0 if it is not a gun.
// @fn 0x00492B30 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartReload_00492B30(CPedTorsoAnim_t* self)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType == -1) {
        return 0;
    }
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_RELOAD1, TAT_RELOAD_NAILGUN + gunType, 0);
}

// Cocks a shotgun or sniper rifle after a shot; 0 for other guns.
// @fn 0x007CF180 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartShotgunCock_007CF180(CPedTorsoAnim_t* self)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType == GUN_SHOTGUN) {
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_RELOAD1, TAT_RELOAD_SHOTGUN_COCK, 0);
    }
    if (gunType == GUN_SNIPER) {
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_RELOAD1, TAT_RELOAD_SNIPER_COCK, 0);
    }
    return 0;
}

// The same while aiming zoomed in, standing or crouching.
// @fn 0x007CF200 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartShotgunCockAlternate_007CF200(CPedTorsoAnim_t* self)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType == GUN_SHOTGUN) {
        int32_t anim = CPed_IsCrouching_004F8D70(self->ped) ? TAT_RELOAD_SHOTGUN_ZOOMCOCK_C : TAT_RELOAD_SHOTGUN_ZOOMCOCK;
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_RELOAD1, anim, 0);
    }
    if (gunType == GUN_SNIPER) {
        int32_t anim = CPed_IsCrouching_004F8D70(self->ped) ? TAT_RELOAD_SNIPER_ZOOMCOCK_C : TAT_RELOAD_SNIPER_ZOOMCOCK;
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_RELOAD1, anim, 0);
    }
    return 0;
}

// @fn 0x00492C30 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartReady_00492C30(CPedTorsoAnim_t* self)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_READY, TAT_READY, 0);
}

// @fn 0x00402040 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartUse_00402040(CPedTorsoAnim_t* self, int32_t anim)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_USE, anim, 0);
}

// @fn 0x00492C60 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartIdle_00492C60(CPedTorsoAnim_t* self, int32_t anim)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_IDLE1, anim, 0);
}

// @fn 0x00492C80 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartIdleLoop_00492C80(CPedTorsoAnim_t* self, int32_t anim)
{
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_IDLELOOP1, anim, 0);
}

// TT_FIRE: plays the shot at the weapon's fire speed, then goes back to aiming.
// @fn 0x00492CA0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateFire_00492CA0(CPedTorsoAnim_t* self)
{
    CAnimBlendAssociation* anim = CurAnim(self);
    if ((anim->flags & ANIM_LINKED) && !(anim->flags & ANIM_PLAYING) && anim->currentTime == 0.0f) {
        CAnimBlendAssociation_Start_004AAB80(anim, 0.0f);
    } else {
        CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 1);
    }

    if (CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)) {
        CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
        float fireSpeed = ((CWeaponCollectableTypeData*)item->typeData)->fireSpeed;
        CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), fireSpeed, 0);
    }

    if (!self->stateDone) {
        return;
    }
    int32_t requested = self->m_requestedState;
    if (requested != TT_FIRE && requested != TT_AIM1 && requested != TT_AIM2) {
        return;
    }
    if (!CPedTorsoAnim_t_GetCurrentWeapon_00490600(self)) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    } else if (self->m_requestedState == TT_FIRE) {
        CPedTorsoAnim_t_StartAim_00491AD0(self);
    }
}

// TT_PICKUP
// @fn 0x00492D60 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStatePickup_00492D60(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 0);
    if (self->stateDone && self->m_requestedState == TT_PICKUP) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    }
}

// TT_DAMAGE: starts the reaction without a blend. A looping one goes on until the lock timer runs out.
// @fn 0x00492E70 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateDamage_00492E70(CPedTorsoAnim_t* self)
{
    CEntityAnim* entityAnim = (CEntityAnim*)self->ped->entityAnim;
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);

    if (!self->stateDone) {
        if (!(CurAnim(self)->flags & ANIM_LINKED)) {
            CEntityAnim_RemovePartialAnims_004AF970(entityAnim);
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), 1.0f);
        }
        uint16_t flags = CurAnim(self)->flags;
        if ((flags & ANIM_LOOP) || !(flags & ANIM_PLAYING)) {
            self->stateDone = 1;
        }
        if (!self->stateDone) {
            return;
        }
    }
    if (self->m_requestedState == TT_DAMAGE && (!(CurAnim(self)->flags & ANIM_LOOP) || self->lockTimer == 0.0f)) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
    }
}

// TT_WALLTAP: the player's one-handed tap skips the first tenth of a second and also ends that much early.
// @fn 0x00493330 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateWallTap_00493330(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 1);
    if (self->ped->classFlags != CLASS_PLAYER || self->stateAnim[TT_WALLTAP] != TAT_WALLTAP_OBSTRUCT_ONEHANDED) {
        return;
    }
    CAnimBlendAssociation* anim = CurAnim(self);
    if (anim->currentTime == 0.0f) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, 0.1f);
        return;
    }
    double timeLeft = (double)TotalTime(anim) - anim->currentTime;
    if (timeLeft < 0.1f) {
        self->stateDone = 1;
        CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
    }
}

// Plays a damage reaction, except while the ped changes weapons or reloads. Returns whether it did.
// @fn 0x00493500 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartDamage_00493500(CPedTorsoAnim_t* self, int32_t anim)
{
    int32_t state = self->m_state;
    int32_t requested = self->m_requestedState;
    if (state == TT_RELOAD1 || requested == TT_RELOAD1 || state == TT_RELOAD2 || requested == TT_RELOAD2 ||
        state == TT_SELECT || requested == TT_SELECT || state == TT_HOLSTER || requested == TT_HOLSTER) {
        return 0;
    }

    self->disabled = 0;
    CPedTorsoAnim_t_RequestState_004919C0(self, TT_DAMAGE, anim, 0);
    if (self->m_state == TT_DAMAGE && !(CurAnim(self)->flags & ANIM_LOOP)) {
        // already reacting: start over
        CAnimBlendAssociation_Start_004AAB80(CurAnim(self), 0.0f);
        return 1;
    }
    CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
    CPedTorsoAnim_t_UpdateCurrentState_0041D416(self);
    return 1;
}

// Returns to TT_DEFAULT and refuses new states; endBlends drops the running blend at once.
// @fn 0x00493680 void(ecx,s0)
extern "C" void CPedTorsoAnim_t_Disable_00493680(CPedTorsoAnim_t* self, int32_t endBlends)
{
    if (self->disabled) {
        return;
    }
    CopyAnimToFirstHalf(self);
    if (endBlends) {
        if (self->m_pCurAnim) {
            TvGlitch_t_SetHeight_0054FEA0(CurAnim(self), 1.0f);
        }
        if (self->m_pPrevAnim) {
            TvGlitch_t_SetHeight_0054FEA0(PrevAnim(self), 0.0f);
        }
        self->stateDone = 1;
        if (self->m_state != TT_DEFAULT) {
            self->skipBlend = 1;
        }
    }
    CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
    self->lockTimer = 0.0f;
    self->m_requestedState = TT_DEFAULT;
    CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
    self->disabled = 1;
    self->lockedState = TT_NONE;
}

// Goes to the requested state now, without waiting for the current one. Returns 0 if it is already there.
// @fn 0x00493740 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend)
{
    if (self->m_requestedState == self->m_state) {
        return 0;
    }
    if (self->m_pCurAnim) {
        TvGlitch_t_SetHeight_0054FEA0(CurAnim(self), 1.0f);
        CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 0.0f, 0);
    }
    if (self->m_pPrevAnim) {
        TvGlitch_t_SetHeight_0054FEA0(PrevAnim(self), 0.0f);
    }
    self->skipBlend = skipBlend;
    self->stateDone = 1;
    CPedTorsoAnim_t_AdvanceState_004930C0(self, 1);
    return 1;
}

// Chooses the bone the driver turns.
// @fn 0x0042E2A0 void(ecx,s0,s1)
extern "C" void CCompDriver_SetBone_0042E2A0(CCompDriver* self, int32_t boneId, CPed* ped)
{
    // the header calls these two fields clump and boneIndex
    AT(int32_t, self, 0x10) = boneId;
    self->ped = ped;
    AT(HierarchyKey_t*, self, 0x14) = Hierarchy_t_FindBoneKey_005BB840((Clump_t*)ped->clump, boneId);
}

// @fn 0x00448BE0 void(ecx,s0,s1,s2)
extern "C" void CHeadDriver_Init_00448BE0(CHeadDriver* self, int32_t boneId, CPed* ped, void* owner)
{
    CCompDriver_SetBone_0042E2A0(self, boneId, ped);
    self->owner = owner;
}

// Whether the body is in one of the melee attack states.
static inline bool IsMeleeAttackState(int32_t state)
{
    return state == BT_COMBAT_STANCE_FIRE1 || state == BT_COMBAT_STANCE_FIRE2;
}

// Whether the body plays one of the five blows (one per weapon type) that start at firstAnim.
static inline bool IsPlayingBlow(CPedBodyAnim_t* self, int32_t firstAnim)
{
    if (!IsMeleeAttackState(self->currentState)) {
        return false;
    }
    int32_t anim = self->animIds[self->currentState];
    return anim >= firstAnim && anim < firstAnim + NUM_MELEE_WEAPON_TYPES;
}

// @fn 0x007CF2F0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsQuick2Attack_007CF2F0(CPedBodyAnim_t* self)
{
    // the left-handed variant counts in any state
    return IsPlayingBlow(self, BAT_FIRE_MELEE_QUICK2_FIRST) ||
           self->animIds[self->currentState] == BAT_FIRE_MELEE_QUICK2_FISTS_START_LEFT;
}

// @fn 0x007CF330 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsQuick3Attack_007CF330(CPedBodyAnim_t* self)
{
    return IsPlayingBlow(self, BAT_FIRE_MELEE_QUICK3_FIRST) ||
           self->animIds[self->currentState] == BAT_FIRE_MELEE_QUICK3_FISTS_START_LEFT;
}

// @fn 0x0042B910 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsHard1Attack_0042B910(CPedBodyAnim_t* self)
{
    return IsPlayingBlow(self, BAT_FIRE_MELEE_HARD1_FIRST);
}

// @fn 0x004393A0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsHard2Attack_004393A0(CPedBodyAnim_t* self)
{
    return IsPlayingBlow(self, BAT_FIRE_MELEE_HARD2_FIRST);
}

// @fn 0x004606E0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsHard3Attack_004606E0(CPedBodyAnim_t* self)
{
    return IsPlayingBlow(self, BAT_FIRE_MELEE_HARD3_FIRST);
}

// Whether the body plays an idle animation (BT_IDLE1/2, BT_IDLELOOP1/2).
// @fn 0x0043E1F0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self)
{
    return self->currentState >= BT_IDLE1 && self->currentState <= BT_IDLELOOP2;
}

// Whether the ped is reacting to a blow it blocked.
// @fn 0x004947D0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsBlockDamageReaction_004947D0(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_DAMAGE && self->stateAnim[TT_DAMAGE] >= TAT_DAMAGE_MELEE_BLOCK_QUICK_FISTS;
}

// @fn 0x00402100 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsBlocking_00402100(CPedTorsoAnim_t* self)
{
    return self->m_state >= TT_BLOCK && self->m_state <= TT_BLOCK_RIGHT;
}

// @fn 0x0041B1D0 eax(s0)
extern "C" int32_t IsBlockState_0041B1D0(int32_t torsoState)
{
    return torsoState >= TT_BLOCK && torsoState <= TT_BLOCK_RIGHT;
}

// Whether the ped reloads; cocking the gun uses the same states but does not count.
// @fn 0x004A7700 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsReloading_004A7700(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    return (state == TT_RELOAD1 || state == TT_RELOAD2) && self->stateAnim[state] < TAT_RELOAD_SHOTGUN_COCK;
}

// Whether the ped peeks round a corner.
// @fn 0x00402E80 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsState15Or54_00402E80(CPedBodyAnim_t* self)
{
    return self->currentState == BT_PEEK || self->currentState == BT_WALL_PEEK;
}

// Deletes all animations that QueueAnimDelete collected.
// @fn 0x004AA840 void()
extern "C" void FlushDeletedAnims_004AA840()
{
    for (int32_t i = 0; i != g_NumDeletedAnims_006EB040; i++) {
        CAnimBlendAssociation* anim = g_DeletedAnims_006EB048[i];
        if (anim) {
            CallThis<void*>(VFUNC(anim, 0x0), anim, 1);  // deleting destructor
        }
    }
    g_NumDeletedAnims_006EB040 = 0;
}

// Takes the association out of its list without touching its links.
static inline void DetachNeighbours(CAnimBlendAssociation* self)
{
    if (self->prev) {
        ((CAnimBlendAssociation*)self->prev)->next = self->next;
    }
    if (self->next) {
        ((CAnimBlendAssociation*)self->next)->prev = self->prev;
    }
}

// @fn 0x004AA990 void(ecx)
extern "C" void CAnimBlendAssociation_Destructor_CAnimBlendAssociation_004AA990(CAnimBlendAssociation* self)
{
    void* nodes = self->nodes;
    self->vtable = (void**)vt_CAnimBlendAssociation_00659520;
    Heap_t_Free_00580D80(GetHeap_00580E30(), nodes);
    DetachNeighbours(self);
    self->next = nullptr;
    self->prev = nullptr;
    CAnimBlendHierarchy_t_Release_004ACAF0((CAnimBlendHierarchy_t*)self->hierarchy);
}

// @fn 0x004AA9E0 void(ecx)
extern "C" void CAnimBlendAssociation_Unlink_004AA9E0(CAnimBlendAssociation* self)
{
    DetachNeighbours(self);
    self->flags &= ~ANIM_LINKED;
    self->next = nullptr;
    self->prev = nullptr;
}

// Stops an animation that has reached its end (or was told to finish) and calls its finish callback once.
// The two arguments, the caller's list of animations, are not used.
// @fn 0x004AAC40 void(ecx,s0,s1)
extern "C" void CAnimBlendAssociation_UpdateFinished_004AAC40(CAnimBlendAssociation* self, int32_t numAnims,
                                                             CAnimBlendAssociation** anims)
{
    (void)numAnims;
    (void)anims;
    uint16_t flags = self->flags;
    if (!(flags & ANIM_FORCE_FINISH)) {
        if (!(flags & ANIM_PLAYING) || (flags & ANIM_LOOP)) {
            return;
        }
        bool atEnd = (flags & ANIM_REVERSED) ? self->currentTime <= 0.0f : TotalTime(self) <= self->currentTime;
        if (!atEnd) {
            return;
        }
    }

    self->flags = flags & ~(ANIM_FORCE_FINISH | ANIM_PLAYING);
    if (self->callbackArg) {
        CallC<void>(self->finishCallback, self, self->callbackArg);
        self->callbackArg = nullptr;
    }
    bool unlink = (self->flags & ANIM_UNLINK_WHEN_FINISHED) != 0;
    self->currentTime = (self->flags & ANIM_REVERSED) ? 0.0f : TotalTime(self);
    if (unlink) {
        CAnimBlendAssociation_Unlink_004AA9E0(self);
    }
}

// Sets or clears flag 0x400; setting it makes every node look up its key frames again.
// @fn 0x007D11F0 void(ecx,s0)
extern "C" void CAnimBlendAssociation_SetReversedKeys_007D11F0(CAnimBlendAssociation* self, int32_t enable)
{
    if (!enable) {
        self->flags &= ~ANIM_REVERSED_KEYS;
        return;
    }
    if (self->flags & ANIM_REVERSED_KEYS) {
        return;
    }
    self->flags |= ANIM_REVERSED_KEYS;
    for (int32_t i = 0; i < self->numNodes; i++) {
        CAnimBlendNode_t* node = &((CAnimBlendNode_t*)self->nodes)[i];
        if (node->sequence) {
            CAnimBlendNode_t_FindKeyFrame_004AD5A0(node);
        }
    }
}

// Whether the time is at the end, or at the start for an animation that plays backwards.
// @fn 0x004AAE50 eax(ecx)
extern "C" int32_t CAnimBlendAssociation_HasFinished_004AAE50(CAnimBlendAssociation* self)
{
    if (self->flags & ANIM_REVERSED) {
        return self->currentTime <= 0.0f;
    }
    float timeLeft = (float)((double)TotalTime(self) - self->currentTime);
    return timeLeft <= 0.00001f;
}

// Puts an animation on the list that FlushDeletedAnims empties; a full list is emptied first.
// @fn 0x007D1270 void(s0)
extern "C" void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim)
{
    if (g_NumDeletedAnims_006EB040 == MAX_DELETED_ANIMS) {
        FlushDeletedAnims_004AA840();
    }
    g_DeletedAnims_006EB048[g_NumDeletedAnims_006EB040] = anim;
    g_NumDeletedAnims_006EB040++;
}

// @fn 0x004AAED0 eax(ecx,s0:b)
extern "C" CAnimBlendAssociation* CAnimBlendAssociation_ScalarDeletingDestructor_004AAED0(CAnimBlendAssociation* self,
                                                                                        uint8_t deleteFlags)
{
    CAnimBlendAssociation_Destructor_CAnimBlendAssociation_004AA990(self);
    if (deleteFlags & 1) {
        FixedPool_t_Free_005810C0(&g_AnimAssociationPool_006EB448, self);
    }
    return self;
}

// Stores the base pose of one bone, and for which kinds of animation it is blended in.
// @fn 0x004AB540 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CAnimBlendClumpData_t_SetFrame_004AB540(CAnimBlendClumpData_t* self, int32_t index, const Quat* rotation,
                                                        const Vec4* position, int32_t useForFull, int32_t useForPartial)
{
    CAnimBlendFrameData_t* frame = &((CAnimBlendFrameData_t*)self->frames)[index];
    // the header has these two fields the wrong way round: position is at 0, rotation at 0x10
    Vec4& framePosition = AT(Vec4, frame, 0x0);
    framePosition.x = position->x;
    framePosition.y = position->y;
    framePosition.z = position->z;
    framePosition.w = position->w;
    Quat& frameRotation = AT(Quat, frame, 0x10);
    frameRotation.x = rotation->x;
    frameRotation.y = rotation->y;
    frameRotation.z = rotation->z;
    frameRotation.w = rotation->w;
    if (useForFull) {
        ((CAnimBlendFrameData_t*)self->frames)[index].flags |= FRAME_BASE_POSE_FULL;
    }
    if (useForPartial) {
        ((CAnimBlendFrameData_t*)self->frames)[index].flags |= FRAME_BASE_POSE_PARTIAL;
    }
}

// Unlinks every animation of the model.
// @fn 0x004CD580 void(ecx)
extern "C" void CAnimBlendClumpData_t_UnlinkAll_004CD580(CAnimBlendClumpData_t* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->firstAssociation;
    while (anim) {
        CAnimBlendAssociation* next = (CAnimBlendAssociation*)anim->next;
        CAnimBlendAssociation_Unlink_004AA9E0(anim);
        anim = next;
    }
    self->firstAssociation = nullptr;
}

// Unlinks one animation, if it is in the model's list.
// @fn 0x004AB660 void(ecx,s0)
extern "C" void CAnimBlendClumpData_t_RemoveAssociation_004AB660(CAnimBlendClumpData_t* self,
                                                                 CAnimBlendAssociation* association)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->firstAssociation;
    while (anim && anim != association) {
        anim = (CAnimBlendAssociation*)anim->next;
    }
    if (!anim) {
        return;
    }
    if (anim == self->firstAssociation) {
        self->firstAssociation = anim->next;
    }
    CAnimBlendAssociation_Unlink_004AA9E0(anim);
}

// Writes the rotation and / or position of one bone key, as writeFlags says.
// @fn 0x007D12E0 void(s0,s1,s2:b,s3,s4)
extern "C" void SetBoneTransform_007D12E0(int32_t boneIndex, Hierarchy_t* hierarchy, uint8_t writeFlags,
                                          const Quat* rotation, const Vec4* position)
{
    HierarchyKey_t* key = &hierarchy->keys[boneIndex];
    Hierarchy_t_PackBoneKey_005BB8E0(key, (writeFlags & BONE_WRITE_ROTATION) ? rotation : nullptr,
                                     (writeFlags & BONE_WRITE_POSITION) ? position : nullptr);
}
