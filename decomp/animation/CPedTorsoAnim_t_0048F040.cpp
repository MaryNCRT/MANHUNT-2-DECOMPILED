// The two animation state machines of a ped: CPedBodyAnim_t (whole body: construction, taking
// damage, asking for a state change) and CPedTorsoAnim_t (upper body: blending the animation of a
// state in, and the requests that start aiming, holstering, blocking and so on).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/BodyStateInfo_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/String_t.h"

// Torso states, as GetTorsoStateName calls them.
enum {
    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK2 = 7,
    TT_MELEE_ATTACK3 = 8,
    TT_WALLTAP = 11,
    TT_DROP = 15,
    TT_HOLSTER = 16,
    TT_SELECT = 17,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,
    TT_BLOCK = 21,
    TT_IDLE1 = 27,
    TT_IDLE2 = 28,
    TT_IDLELOOP1 = 29,
    TT_IDLELOOP2 = 30,
    TT_TEST = 31,
    TORSO_STATE_COUNT = 32,  // as lockedState: not locked
};

// Torso animation ids, named after the table at 00690DE0.
enum {
    TAT_AIM_ZOOM_NAILGUN = 0xF,  // first of one animation per gun type
    TAT_AIM_ZOOM_NAILGUN_C = 0x1C,  // _C: crouching; all one-handed guns share it
    TAT_AIM_THROW_C = 0x35,
    TAT_AIM_THROW = 0x36,
    TAT_FIRE_NAILGUN = 0x38,  // first of one per gun type
    TAT_MELEE_ATTACK1_QUICK = 0x65,  // first of one per melee weapon type
    TAT_HOLSTER_BACK = 0x137,
    TAT_HOLSTER_RIGHT_MELEE = 0x138,
    TAT_HOLSTER_RIGHT_GUN = 0x139,
    TAT_HOLSTER_LEFT = 0x13A,
    TAT_HOLSTER_REAR = 0x13B,
    TAT_HOLSTER_SNIPER = 0x13E,  // first of one per two-handed gun type
    TAT_SELECT_BACK = 0x144,  // the table repeats the TAT_HOLSTER names here
    TAT_SELECT_RIGHT_MELEE = 0x145,
    TAT_SELECT_RIGHT_GUN = 0x146,
    TAT_SELECT_LEFT = 0x147,
    TAT_SELECT_REAR = 0x148,
    TAT_SELECT_TWOHANDED = 0x14B,  // first of one per two-handed gun type
    TAT_RELOAD_SHOTGUN_COCK = 0x160,
    TAT_BLOCK_CENTER_FISTS = 0x185,  // first of one per melee weapon type
    TAT_BLOCK_2HANDED = 0x18A,
    TAT_NONE = 0x1C0,  // keep the state's present animation
};

enum {
    BT_DAMAGE = 0x0D,
    BODY_STATE_COUNT = 0x50,  // as m_lockedState: not locked

    GAME_PLAYING = 1,

    CLASS_PLAYER = 0x20F,  // CEntity::classFlags
    CLASS_WEAPON = 0x3001,

    WEAPON_CLASS_THROWN = 2,  // CWeapon_GetClass; 0 and 1 are melee weapons
    WEAPON_CLASS_GUN = 3,

    GUN_FIRST_TWOHANDED = 8,  // gun types 0-7 are one-handed
    GUN_CHAINSAW = 13,
    GUN_NONE = 14,

    MELEE_BEATER1 = 1,

    ANIM_LINKED = 1,  // CAnimBlendAssociation::flags
    ANIM_PLAYING = 2,
    ANIM_LOOP = 4,
};

struct TorsoAnimName {
    const char* name;
    int32_t unk_04;
    int32_t unk_08;
};

struct TorsoStateInfo {
    int32_t firstAnim;  // first animation id that belongs to the state
    float blendTime;
    int32_t interrupts;
    int32_t unk_0C;
    int32_t isSecondHalf;  // second state of a pair such as TT_AIM1 / TT_AIM2
    uint16_t animFlags;  // given to every animation created for the state
    uint16_t unk_16;
};
MH2_SIZE(TorsoStateInfo, 0x18);

// Per melee weapon type, in seconds.
struct MeleeTiming {
    float attackEnd[3];
    uint8_t unk_0C[0x34];
    float chainStart[2];  // when the next blow may be asked for, after the first and second blow
    uint8_t unk_48[0x8];
    float chainLength[2];
    uint8_t unk_58[0x68];
};
MH2_OFFSET(MeleeTiming, chainStart, 0x40);
MH2_OFFSET(MeleeTiming, chainLength, 0x50);
MH2_SIZE(MeleeTiming, 0xC0);

// Which of the six bare-handed punches the player threw last; part of CPedTorsoAnim_t, at 104.
struct PlayerPunchCombo {
    CPed* ped;
    int32_t lastPunch;  // 1 to 6, 0 none
    int32_t nextPunch;
};

extern "C" {
extern const BodyStateInfo_t g_BodyStateInfo_00690008[];
extern TorsoAnimName g_TorsoAnimNames_00690DE0[449];
extern TorsoStateInfo g_TorsoStates_006922F0[32];
extern void* g_TorsoUpdateFunctions_006591A0[32];
extern float g_DefaultTorsoBlendTime_0069083C;  // 0.2 in the file (?)
extern MeleeTiming g_MeleeTimings_0076E610[];
extern CPlayer* g_Player_00789490;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_MouseButtons_0076BE6C;  // bit 0 left button
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_TorsoUpdateDepth_006EAEB0;  // above 0 while a torso state is being updated
extern float g_FrameTime_006ECE68;  // seconds
extern FixedPool_t g_AnimAssociationPool_006EB448;

int32_t Random_00401000();
void NullStub_004E1150();
CAnimGroup_t* FindAnimGroup_004A3F90(const char* name);
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
void* String_t_String_t_005FDA60(String_t* self);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);
BloodSplatConfig_t* BloodSplatConfig_t_GetSingleton_007CD9C0();
void BloodSplatConfig_t_SplatWeaponHit_005959F0(BloodSplatConfig_t* self, CPed* ped, int32_t hitKind);

CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
int32_t CWeapon_GetClass_00603490(CWeapon* self);
int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self);
int32_t CWeaponCollectable_GetGunAnimGroup_00527590(CWeaponCollectable* self);
void CWeaponCollectable_StartThirdAttack_00427FD1(CWeaponCollectable* self);
int32_t CCollectable_GetType_00526960(CWeaponCollectable* self);
int32_t CCollectable_GetSlotClass_00526970(CWeaponCollectable* self);

void* CPed_GetClump_004F7AF0(CPed* self);
bool CPed_IsCrouching_004F8D70(CPed* self);
int32_t CPed_HasFirearm_004F89A0(CPed* self);
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
bool CPed_IsHoldingResponder_004F8AC0(CPed* self);
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);

void CEntityAnim_RemovePartialAnims_004AF970(CEntityAnim* self);
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
void CEntityAnim_SetBlendTo_004AF8F0(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target);

CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(CAnimBlendAssociation* self, void* clump,
                                                                            void* hierarchy);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, void* callback, void* arg);
int32_t CAnimBlendAssociation_ProcessEvents_004AAEF0(CAnimBlendAssociation* self, CPed* ped, int32_t playSounds,
                                                     int32_t playEffects, int32_t reportSoftHit);
// Sets the float at 18; for an animation that is blendAmount.
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);

void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t force);
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
bool CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);

const char* CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(int32_t anim);
CWeapon* CPedTorsoAnim_t_GetCurrentWeapon_00490600(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_GetGunType_00431940(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_DestroyAnimAssociation_00490630(CPedTorsoAnim_t* self, CAnimBlendAssociation** anim);
int32_t CPedTorsoAnim_t_BlendOutPreviousAnim_00490670(CPedTorsoAnim_t* self, float time);
void CPedTorsoAnim_t_CheckCurrentAnim_004906D0(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
int32_t CPedTorsoAnim_t_StartIdle_00492C60(CPedTorsoAnim_t* self, int32_t anim);
int32_t CPedTorsoAnim_t_StartIdleLoop_00492C80(CPedTorsoAnim_t* self, int32_t anim);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
}
// @abi 0x00401000 eax()
// @abi 0x004E1150 void()
// @abi 0x004A3F90 eax(s0)
// @abi 0x005811B0 eax(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x007CD9C0 eax()
// @abi 0x005959F0 void(ecx,s0,s1)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00603490 eax(ecx)
// @abi 0x005272E0 eax(ecx)
// @abi 0x00527590 eax(ecx)
// @abi 0x00427FD1 void(ecx)
// @abi 0x00526960 eax(ecx)
// @abi 0x00526970 eax(ecx)
// @abi 0x004F7AF0 eax(ecx)
// @abi 0x004F8D70 al(ecx)
// @abi 0x004F89A0 eax(ecx)
// @abi 0x004F8A00 eax(ecx)
// @abi 0x004F8AA0 eax(ecx)
// @abi 0x004F8AC0 al(ecx)
// @abi 0x004F9130 void(ecx,s0)
// @abi 0x004AF970 void(ecx)
// @abi 0x004AFAE0 void(ecx,s0,s1)
// @abi 0x004AF8F0 void(ecx,s0,s1,s2)
// @abi 0x004AA890 eax(ecx,s0,s1)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x004AAB80 void(ecx,s0)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004AADD0 void(ecx,s0,s1)
// @abi 0x004AAEF0 eax(ecx,s0,s1,s2,s3)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x00410BA9 void(ecx)
// @abi 0x0048C950 void(ecx,s0,s1)
// @abi 0x004179DD eax(ecx)
// @abi 0x007CD8D0 eax(ecx)
// @abi 0x0048BEC0 eax(ecx)
// @abi 0x007CD380 al(ecx)
// @abi 0x0048FF60 eax(s0)
// @abi 0x00490600 eax(ecx)
// @abi 0x00431940 eax(ecx)
// @abi 0x007CE700 eax(ecx)
// @abi 0x00490630 void(ecx,s0)
// @abi 0x00490670 eax(ecx,s0)
// @abi 0x004906D0 void(ecx)
// @abi 0x0041F300 eax(ecx,s0)
// @abi 0x00492C60 eax(ecx,s0)
// @abi 0x00492C80 eax(ecx,s0)
// @abi 0x004930C0 void(ecx,s0)

static inline CAnimBlendAssociation* CurAnim(CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

static inline CAnimBlendAssociation* CurAnim(CPedBodyAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

static inline CEntityAnim* EntityAnim(CPedTorsoAnim_t* self)
{
    return (CEntityAnim*)self->ped->entityAnim;
}

// Name of the animation group a ped uses.
static inline const char* AnimGroupName(CPed* ped)
{
    return ((CTypeData*)ped->typeData)->animationBlock;
}

static inline bool IsMeleeAttackState(int32_t state)
{
    return state == TT_MELEE_ATTACK1 || state == TT_MELEE_ATTACK2 || state == TT_MELEE_ATTACK3;
}

static inline float StateBlendTime(CPedTorsoAnim_t* self)
{
    return g_TorsoStates_006922F0[self->m_state].blendTime;
}

// The frame time, never 0.
static inline float TimerStep()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

// Puts the state's animation on the ped at no weight, blends it in and the previous one out.
static inline void StartBlendIn(CPedTorsoAnim_t* self, CEntityAnim* entityAnim)
{
    CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), 0.0f);
    CEntityAnim_SetBlendTo_004AF8F0(entityAnim, CurAnim(self), StateBlendTime(self), 1.0f);
    CPedTorsoAnim_t_BlendOutPreviousAnim_00490670(self, StateBlendTime(self));
}

// Constructor. Takes the ped's animation group and gives every state its first animation.
// @fn 0x0048F040 eax(ecx,s0)
extern "C" CPedBodyAnim_t* CPedBodyAnim_t_CPedBodyAnim_t_0048F040(CPedBodyAnim_t* self, CPed* ped)
{
    self->m_holdTimer = 0.0f;
    self->m_pPed = ped;
    self->requestedState = 0;
    self->currentState = 0;
    self->nextState = 0;
    self->m_prevState = 0;
    self->m_lockedState = BODY_STATE_COUNT;
    self->m_blendDone = 0;
    AT(int32_t, self, 0x164) = 0;
    self->m_moveDirX = 0.0f;
    self->m_moveDirZ = 0.0f;
    self->m_wantedDirX = 0.0f;
    self->m_wantedDirZ = 0.0f;
    AT(float, self, 0x17C) = 0.0f;
    AT(float, self, 0x180) = 0.0f;
    AT(float, self, 0x184) = 0.0f;
    AT(float, self, 0x188) = 0.0f;
    self->m_skipBlend = 1;
    self->m_moveBlend = 0.0f;
    self->m_idleTimer = 0.0f;
    self->m_idleLimit = 0.0f;
    AT(float, self, 0x19C) = 0.0f;
    AT(float, self, 0x1A0) = 0.0f;
    AT(float, self, 0x1A8) = 0.0f;
    self->m_liesForwards = false;
    AT(bool, self, 0x1A5) = true;
    self->m_speedScale = 1.0f;
    self->m_turnRoundAtEnd = false;
    AT(int32_t, self, 0x1AC) = 0;
    AT(int32_t, self, 0x1B4) = 0;
    AT(float, self, 0x1B8) = 0.0f;
    self->m_grappleIndex = -1;
    self->m_stumbleTimer = 0.0f;
    self->m_executeVariant = 0;
    AT(float, self, 0x1C0) = 0.0f;
    AT(int32_t, self, 0x1D4) = 0;
    AT(float, self, 0x1C4) = 0.0f;
    AT(int32_t, self, 0x1D8) = 0;
    AT(float, self, 0x1D0) = 0.0f;
    self->m_damageMoveBlend = false;
    self->m_pCurAnim = nullptr;
    self->m_pPrevAnim = nullptr;
    AT(int32_t, self, 0x1FC) = 0;

    CAnimGroup_t* group = FindAnimGroup_004A3F90(AnimGroupName(self->m_pPed));
    if (!group) {
        if (g_GameState_006D3834 != GAME_PLAYING) {
            return self;
        }
        // The message goes nowhere, and the original then uses the null group all the same.
        char message[100];
        sprintf(message, "Can't find anim association group %s", AnimGroupName(self->m_pPed));
    }
    self->m_pAnims = group->bodyTable;
    self->m_pAnimNameTable = (uint8_t*)group + 0x418;
    for (int32_t state = 0; state < BODY_STATE_COUNT; state++) {
        self->animIds[state] = g_BodyStateInfo_00690008[state].firstAnim;
    }
    for (int32_t i = 0; i < 4; i++) {
        self->m_pBlendAnims[i] = nullptr;
    }
    self->m_idleLimit = ped->classFlags == CLASS_PLAYER ? AT(float, ped->typeData, 0x1520) : 0.5f;
    self->m_skipBlend = 1;
    CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    return self;
}

// Plays a hit reaction, with blood for the four groups of five animations that show where the ped was hit.
// @fn 0x0048F290 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetDamage_0048F290(CPedBodyAnim_t* self, int32_t animId, float startTime)
{
    CPed* ped = self->m_pPed;
    if (AT(int32_t, ped, 0x2C4) != 0 || AT(int32_t, ped, 0x2D0) != 0) {
        return;
    }

    // Once after the flag is set, the player gets one of the last two animations of the group instead.
    if (ped->classFlags == CLASS_PLAYER && AT(uint8_t, g_Player_00789490, 0x1042) != 0) {
        uint32_t percent = (uint32_t)(((uint64_t)(uint32_t)Random_00401000() * 100) >> 31);
        int32_t useLast = percent < 40 ? 0 : 1;
        if (animId >= 0x26B && animId <= 0x26E) {
            animId = 0x26E + useLast;
        } else if (animId >= 0x275 && animId <= 0x278) {
            animId = 0x278 + useLast;
        } else if (animId >= 0x27A && animId <= 0x27D) {
            animId = 0x27D + useLast;
        } else if (animId >= 0x270 && animId <= 0x273) {
            animId = 0x273 + useLast;
        }
        AT(uint8_t, g_Player_00789490, 0x1042) = 0;
    }

    int32_t hitKind = -1;
    if (animId >= 0x26B && animId <= 0x26F) {
        hitKind = 0;
    } else if (animId >= 0x275 && animId <= 0x279) {
        hitKind = 1;
    } else if (animId >= 0x27A && animId <= 0x27E) {
        hitKind = 2;
    } else if (animId >= 0x270 && animId <= 0x274) {
        hitKind = 3;
    }
    if (hitKind != -1) {
        ped = self->m_pPed;
        BloodSplatConfig_t_SplatWeaponHit_005959F0(BloodSplatConfig_t_GetSingleton_007CD9C0(), ped, hitKind);
    }

    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DAMAGE, animId);
    if (self->currentState == BT_DAMAGE && !(CurAnim(self)->flags & ANIM_LOOP)) {
        // hit again while still reacting: play it from the start
        CAnimBlendAssociation_Start_004AAB80(CurAnim(self), 0.0f);
    } else {
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        if (self->currentState == BT_DAMAGE) {
            CPedBodyAnim_t_Update_00410BA9(self);
            if (CurAnim(self)) {
                CAnimBlendAssociation_Start_004AAB80(CurAnim(self), startTime);
            }
        }
    }

    float speed = 1.0f;
    bool clearCallback = false;
    switch (self->animIds[BT_DAMAGE]) {
    case 0x245: case 0x246: case 0x247: case 0x248: case 0x249:
        speed = 1.1f;
        break;
    case 0x24F: case 0x250: case 0x251: case 0x252: case 0x253:
    case 0x25F: case 0x260:
        speed = 1.1f;
        clearCallback = true;
        break;
    case 0x25E: case 0x261: case 0x262:
        speed = 1.16f;
        clearCallback = true;
        break;
    case 0x299:
        speed = 1.16f;
        break;
    }
    if (clearCallback) {
        ped = self->m_pPed;
        if (ped != g_Player_00789490) {
            CAnimBlendAssociation_SetFinishCallback_004AADD0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self),
                                                             (void*)NullStub_004E1150, ped);
        }
    }
    CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), speed, 0);
}

// Enters the requested state, finishing any blend that is under way first. Returns 0 when the ped is
// being executed, unless the player at 32C has the byte at 102C set.
// @fn 0x0048F5D0 eax(ecx,s0)
extern "C" int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend)
{
    CPed* other = AT(CPed*, self->m_pPed, 0x32C);
    bool allowed = false;
    if (other && other->classFlags == CLASS_PLAYER) {
        allowed = AT(uint8_t, other, 0x102C) != 0;
    }
    if ((CPedBodyAnim_t_IsExecuteDamage_007CD8D0(self) || CPedBodyAnim_t_IsExecuteDeath_0048BEC0(self)) && !allowed) {
        return 0;
    }
    if (self->requestedState == self->currentState && !skipBlend) {
        return 1;
    }

    if (!self->m_blendDone) {
        CAnimBlendAssociation** blendAnims = (CAnimBlendAssociation**)self->m_pBlendAnims;
        if (self->m_pCurAnim) {
            TvGlitch_t_SetHeight_0054FEA0(CurAnim(self), 1.0f);
            CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 0.0f, 0);
        } else {
            // scale the movement animations up so that their weights add up to 1
            float total = 0.0f;
            for (int32_t i = 0; i < 4; i++) {
                if (blendAnims[i]) {
                    total = blendAnims[i]->blendAmount + total;
                }
            }
            if (total < 1.0f) {
                for (int32_t i = 0; i < 4; i++) {
                    if (blendAnims[i]) {
                        TvGlitch_t_SetHeight_0054FEA0(blendAnims[i], blendAnims[i]->blendAmount / total);
                    }
                }
            }
        }
        if (self->m_pPrevAnim) {
            TvGlitch_t_SetHeight_0054FEA0((CAnimBlendAssociation*)self->m_pPrevAnim, 0.0f);
        } else if (!g_BodyStateInfo_00690008[self->currentState].blendsMovement) {
            for (int32_t i = 0; i < 4; i++) {
                if (blendAnims[i]) {
                    TvGlitch_t_SetHeight_0054FEA0(blendAnims[i], 0.0f);
                }
            }
        }
    }

    if (self->requestedState != self->currentState) {
        self->m_blendDone = 1;
        self->m_skipBlend = skipBlend;
        if (skipBlend) {
            self->m_holdTimer = 0.0f;
        }
        CPedBodyAnim_t_ChangeState_0048E970(self, 1);
    }
    return 1;
}

// Per-frame update: the current state, its two timers, then any requested state change.
// @fn 0x0048F7A0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateState_0048F7A0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_Update_00410BA9(self);
    if (self->m_holdTimer > 0.0f) {
        self->m_holdTimer = self->m_holdTimer - TimerStep();
        if (self->m_holdTimer < 0.0f) {
            self->m_holdTimer = 0.0f;
        }
    }
    if (self->m_stumbleTimer > 0.0f) {
        self->m_stumbleTimer = self->m_stumbleTimer - TimerStep();
        if (self->m_stumbleTimer < 0.0f) {
            self->m_stumbleTimer = 0.0f;
        }
    }
    CPedBodyAnim_t_ChangeState_0048E970(self, 0);
}

// Whether the player's animation group has the attack or fire animation of a weapon. Always so for
// thrown weapons, and while no game is running.
// @fn 0x007CE580 eax(s0)
extern "C" int32_t CPedTorsoAnim_t_IsPlayerTorsoAnimLoaded_007CE580(CWeaponCollectable* item)
{
    if (g_GameState_006D3834 != GAME_PLAYING) {
        return 1;
    }
    CAnimGroup_t* group = FindAnimGroup_004A3F90("PlayerAnims");
    CWeapon* weapon = (CWeapon*)item->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1) {
        int32_t meleeType = CWeaponCollectable_GetAmmoCategory_005272E0(item);
        return ((void**)group->torsoTable)[TAT_MELEE_ATTACK1_QUICK + meleeType] != nullptr;
    }
    if (CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) != WEAPON_CLASS_GUN) {
        return 1;
    }
    int32_t gunType = CWeaponCollectable_GetGunAnimGroup_00527590(item);
    if (g_ActiveCheats_0076BE40 == 0x20 && CCollectable_GetType_00526960(item) == 0x8F) {
        return 1;
    }
    return ((void**)group->torsoTable)[TAT_FIRE_NAILGUN + gunType] != nullptr;
}

// Puts the name of a torso state in a string; leaves it alone for state 14 (pickup) and unknown ones.
// @fn 0x0048FF80 void(s0,s1)
extern "C" void GetTorsoStateName_0048FF80(int32_t state, String_t* out)
{
    static const char* const names[TORSO_STATE_COUNT] = {
        "TT_DEFAULT",
        "TT_AIM1",
        "TT_AIM2",
        "TT_FIRE",
        "TT_FIRE_CHARGE1",
        "TT_FIRE_CHARGE2",
        "TT_MELEE_ATTACK1",
        "TT_MELEE_ATTACK2",
        "TT_MELEE_ATTACK3",
        "TT_MELEE_HARD_HOLD",
        "TT_GRAB",
        "TT_WALLTAP",
        "TT_HOLD1",
        "TT_HOLD2",
        nullptr,
        "TT_DROP",
        "TT_HOLSTER",
        "TT_SELECT",
        "TT_RELOAD1",
        "TT_RELOAD2",
        "TT_DAMAGE",
        "TT_BLOCK",
        "TT_BLOCK_LEFT",
        "TT_BLOCK_RIGHT",
        "TT_BLOCK_GRAPPLE",
        "TT_READY",
        "TT_USE",
        "TT_IDLE1",
        "TT_IDLE2",
        "TT_IDLELOOP1",
        "TT_IDLELOOP2",
        "TT_TEST",
    };
    if (state >= 0 && state < TORSO_STATE_COUNT && names[state]) {
        CStrId_t_SetString_005FDD60(out, names[state]);
    }
}

// Makes a new instance of a torso animation, with the flags of the state it is for.
// @fn 0x007CE890 eax(ecx,s0,s1)
extern "C" CAnimBlendAssociation* CPedTorsoAnim_t_CreateAnimAssociation_007CE890(CPedTorsoAnim_t* self, int32_t state,
                                                                                  int32_t anim)
{
    void* hierarchy = ((void**)self->animTable)[anim];
    if (!hierarchy) {
        char message[152];
        String_t stateName;
        String_t_String_t_005FDA60(&stateName);
        GetTorsoStateName_0048FF80(state, &stateName);
        sprintf(message, "Can't find torso anim %s for state %s (ped = %s)", g_TorsoAnimNames_00690DE0[anim].name,
                stateName.text, self->ped->name);
        String_t_Dtor_005FDB40(&stateName);
    }
    CAnimBlendAssociation* association =
        (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(&g_AnimAssociationPool_006EB448, 0x40);
    if (association) {
        void* clump = CPed_GetClump_004F7AF0(self->ped);
        association = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(association, clump, hierarchy);
    }
    association->flags |= g_TorsoStates_006922F0[state].animFlags;
    return association;
}

// The usual state update: starts the state's animation, at once (snap) or blended, and sets stateDone
// when it has stopped playing (waitForEnd) or is fully blended in.
// @fn 0x00490750 void(ecx,s0,s1)
extern "C" void CPedTorsoAnim_t_UpdateBlendIn_00490750(CPedTorsoAnim_t* self, int32_t waitForEnd, int32_t snap)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    if (!self->m_pCurAnim) {
        char message[100];
        String_t stateName;
        String_t_String_t_005FDA60(&stateName);
        GetTorsoStateName_0048FF80(self->m_state, &stateName);
        const char* stateText = stateName.text;
        const char* animName = CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(self->stateAnim[self->m_state]);
        sprintf(message, "Can't find anim %s for torso state %s", animName, stateText);
        String_t_Dtor_005FDB40(&stateName);
    }
    if (self->stateDone) {
        return;
    }
    if (!(CurAnim(self)->flags & ANIM_LINKED)) {
        if (snap) {
            CEntityAnim_RemovePartialAnims_004AF970(entityAnim);
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), 1.0f);
        } else {
            StartBlendIn(self, entityAnim);
        }
    }
    bool done;
    if (waitForEnd) {
        done = !(CurAnim(self)->flags & ANIM_PLAYING);
    } else {
        done = CurAnim(self)->blendAmount > 0.99f;
    }
    if (done) {
        self->stateDone = 1;
    }
}

// TT_HOLSTER: blends the last frame of the animation in, then plays it backwards to its start.
// @fn 0x00490AC0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateHolster_00490AC0(CPedTorsoAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    if (!self->stateDone && !(CurAnim(self)->flags & ANIM_LINKED)) {
        StartBlendIn(self, entityAnim);
        CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), -1.0f, 0);
        CAnimBlendAssociation_SetCurrentTime_004AAA10(CurAnim(self),
                                                      ((CAnimBlendHierarchy_t*)CurAnim(self)->hierarchy)->totalTime);
        CurAnim(self)->flags &= ~ANIM_PLAYING;
    }
    CAnimBlendAssociation* anim = CurAnim(self);
    if (anim->blendAmount >= 0.99f && !(anim->flags & ANIM_PLAYING)) {
        if (anim->currentTime < 0.01f) {
            self->stateDone = 1;
        } else {
            anim->flags |= ANIM_PLAYING;
        }
    }
}

// TT_SELECT: blends the first frame of the animation in, then plays it.
// @fn 0x00490BD0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateSelect_00490BD0(CPedTorsoAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    if (!self->stateDone && !(CurAnim(self)->flags & ANIM_LINKED)) {
        CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), 0.0f);
        float blendTime = self->previousState == TT_HOLSTER ? 0.2f : StateBlendTime(self);
        CEntityAnim_SetBlendTo_004AF8F0(entityAnim, CurAnim(self), blendTime, 1.0f);
        CPedTorsoAnim_t_BlendOutPreviousAnim_00490670(self, StateBlendTime(self));
        CurAnim(self)->flags &= ~ANIM_PLAYING;
    }
    CAnimBlendAssociation* anim = CurAnim(self);
    if (anim->blendAmount >= 0.99f && !(anim->flags & ANIM_PLAYING)) {
        if (anim->currentTime < 0.01f) {
            anim->flags |= ANIM_PLAYING;
        } else {
            self->stateDone = 1;
        }
    }
}

// TT_RELOAD1/2: holds the animation still until it is blended in, then plays it. The animations that
// cock a gun start at once instead.
// @fn 0x00490CC0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateReload_00490CC0(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_state;
    if ((state == TT_RELOAD1 || state == TT_RELOAD2) && self->stateAnim[state] >= TAT_RELOAD_SHOTGUN_COCK) {
        CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 1);
        return;
    }
    CEntityAnim* entityAnim = EntityAnim(self);
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    if (self->stateDone) {
        return;
    }
    if (!(CurAnim(self)->flags & ANIM_LINKED)) {
        StartBlendIn(self, entityAnim);
        CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 0.0f, 0);
    }
    CAnimBlendAssociation* anim = CurAnim(self);
    if (anim->blendAmount > 0.99f) {
        if (anim->speed == 0.0f) {
            CAnimBlendAssociation_SetSpeed_004AABA0(anim, 1.0f, 0);
        } else if (!(anim->flags & ANIM_PLAYING)) {
            self->stateDone = 1;
        }
    }
}

// Picks the punch that follows the last one: left and right hand alternate, and the first is random
// with bare hands (item type 16 counts as such). Also returns it.
// @fn 0x00491230 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_PickPunchType_00491230(PlayerPunchCombo* self)
{
    switch (self->lastPunch) {
    case 0:
        if (g_InputEnabled_006B17C4 && (g_MouseButtons_0076BE6C & 1)) {
            CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
            if (item && CCollectable_GetType_00526960(item) != 0x10) {
                self->nextPunch = 4;
            } else {
                self->nextPunch = rand() % 2 != 0 ? 4 : 1;
            }
        }
        break;
    case 1:
        self->nextPunch = 5;
        break;
    case 2:
        self->nextPunch = 6;
        break;
    case 4:
        self->nextPunch = 2;
        break;
    case 5:
        self->nextPunch = 3;
        break;
    case 3:
    case 6:
        self->nextPunch = 1;
        break;
    }
    return self->nextPunch;
}

// Whether the next blow of a combo may be asked for now.
// @fn 0x00491370 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsInAttackChainWindow_00491370(CPedTorsoAnim_t* self)
{
    if (!self->m_pCurAnim) {
        return 1;
    }
    if (self->queuedAttackAnim) {
        return 0;
    }
    if (self->m_requestedState >= TT_MELEE_ATTACK1 && self->m_requestedState <= TT_MELEE_ATTACK3) {
        return 0;
    }
    CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(self);
    const MeleeTiming* timing = &g_MeleeTimings_0076E610[AT(int32_t, weapon->typeData, 0x28)];
    float start;
    float length;
    switch (self->m_state) {
    case TT_MELEE_ATTACK1:
        start = timing->chainStart[0];
        length = timing->chainLength[0];
        break;
    case TT_MELEE_ATTACK2:
        start = timing->chainStart[1];
        length = timing->chainLength[1];
        break;
    case TT_MELEE_ATTACK3:
        return 0;
    default:
        return 1;
    }
    float time = CurAnim(self)->currentTime;
    if (!(start <= time)) {
        return 0;
    }
    float end = start + length;
    return time <= end ? 1 : 0;
}

// Sets the animation of a state. If the state is playing, the new animation takes over the old
// one's time and blend.
// @fn 0x00491820 void(ecx,s0,s1)
extern "C" void CPedTorsoAnim_t_SetStateAnim_00491820(CPedTorsoAnim_t* self, int32_t state, int32_t anim)
{
    if (anim == self->stateAnim[state]) {
        return;
    }
    self->stateAnim[state] = anim;
    if (self->m_state != state) {
        return;
    }
    CAnimBlendAssociation* old = CurAnim(self);
    if (!old || !(old->flags & ANIM_LINKED)) {
        return;
    }

    float blendAmount = old->blendAmount;
    CEntityAnim* entityAnim = EntityAnim(self);
    float blendTarget = old->blendTarget;
    float blendDelta = old->blendDelta;
    float currentTime = old->currentTime;
    CPedTorsoAnim_t_DestroyAnimAssociation_00490630(self, (CAnimBlendAssociation**)&self->m_pCurAnim);
    self->m_pCurAnim =
        CPedTorsoAnim_t_CreateAnimAssociation_007CE890(self, self->m_state, self->stateAnim[self->m_state]);
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurAnim(self), blendAmount);
    CurAnim(self)->blendTarget = blendTarget;
    CurAnim(self)->blendDelta = blendDelta;
    CAnimBlendAssociation_SetCurrentTime_004AAA10(CurAnim(self), currentTime);
    self->stateDone = 0;

    // (?) a small state of the ped: 4 ends it, any other running one goes to 3
    uint8_t& pedState12D = AT(uint8_t, self->ped, 0x12D);
    if (pedState12D == 4) {
        pedState12D = 0;
    } else if (pedState12D != 0) {
        pedState12D = 3;
    }
}

// Asks for a torso state with an animation (TAT_NONE keeps the one it has). A state that has a second
// half uses that when the first is already playing something else. Returns 0 if the torso is locked;
// a request that has to wait for holstering or selecting is dropped, but still returns 1.
// @fn 0x004919C0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim,
                                                         int32_t skipBlend)
{
    if (AT(int32_t, self->ped, 0x2D0) != 0 || self->lockedState != TORSO_STATE_COUNT || self->disabled) {
        return 0;
    }
    bool itemHasNoSlot = false;
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)) {
        CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
        itemHasNoSlot = CCollectable_GetSlotClass_00526970(item) == 0;
    }

    int32_t current = self->m_state;
    if (current == TT_HOLSTER && state != TT_SELECT && !itemHasNoSlot) {
        return 1;
    }
    if (current != TT_SELECT && self->m_requestedState == TT_SELECT) {
        return 1;
    }
    if (current != TT_HOLSTER && self->m_requestedState == TT_HOLSTER) {
        return 1;
    }

    if (anim != TAT_NONE) {
        if (state < TORSO_STATE_COUNT - 1 && g_TorsoStates_006922F0[state + 1].isSecondHalf) {
            if (anim == self->stateAnim[current]) {
                self->m_requestedState = current;
                return 1;
            }
            if (state == current) {
                state++;
            }
        }
        CPedTorsoAnim_t_SetStateAnim_00491820(self, state, anim);
    }
    self->m_requestedState = state;
    if (skipBlend) {
        self->skipBlend = skipBlend;
    }
    return 1;
}

// Aims the gun or throwable in hand, guns with the _ZOOM animations.
// @fn 0x00491B70 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartAimAlternate_00491B70(CPedTorsoAnim_t* self)
{
    CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(self);
    if (self->ped->m_pBodyAnim->currentState == 4) {
        return 0;
    }
    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_THROWN) {
        // looks at the player's body, whoever this ped is
        CPedBodyAnim_t* playerBody = g_Player_00789490->m_pBodyAnim;
        int32_t playerState = playerBody->currentState;
        if ((playerState < 0x31 || playerState > 0x37) && !CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerBody)) {
            if (CPed_IsCrouching_004F8D70(self->ped)) {
                return CPedTorsoAnim_t_RequestState_004919C0(self, TT_AIM1, TAT_AIM_THROW_C, 0);
            }
            return CPedTorsoAnim_t_RequestState_004919C0(self, TT_AIM1, TAT_AIM_THROW, 0);
        }
    }
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType == -1) {
        return 0;
    }
    int32_t anim;
    if (!CPed_IsCrouching_004F8D70(self->ped)) {
        anim = TAT_AIM_ZOOM_NAILGUN + gunType;
    } else if (gunType < GUN_FIRST_TWOHANDED) {
        anim = TAT_AIM_ZOOM_NAILGUN_C;
    } else {
        anim = TAT_AIM_ZOOM_NAILGUN_C + 1 + (gunType - GUN_FIRST_TWOHANDED);
    }
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_AIM1, anim, 0);
}

// Puts the item in hand away, to the place on the body where it is carried.
// @fn 0x00492930 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartHolster_00492930(CPedTorsoAnim_t* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
    if (!item) {
        return 0;
    }
    int32_t slotClass = CCollectable_GetSlotClass_00526970(item);
    if (IsMeleeAttackState(self->m_state)) {
        return 0;
    }
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType >= GUN_FIRST_TWOHANDED && gunType <= GUN_CHAINSAW) {
        int32_t anim = TAT_HOLSTER_SNIPER + (gunType - GUN_FIRST_TWOHANDED);
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLSTER, anim, 0);
    }
    switch (slotClass) {
    case 1:
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLSTER, TAT_HOLSTER_BACK, 0);
    case 2:
        if (gunType == -1) {
            return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLSTER, TAT_HOLSTER_RIGHT_MELEE, 0);
        }
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLSTER, TAT_HOLSTER_RIGHT_GUN, 0);
    case 3:
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLSTER, TAT_HOLSTER_LEFT, 0);
    case 4:
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_HOLSTER, TAT_HOLSTER_REAR, 0);
    }
    return 0;
}

// Takes an item out, from the place on the body where it is carried.
// @fn 0x00492A20 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartSelect_00492A20(CPedTorsoAnim_t* self, CWeaponCollectable* item)
{
    if (IsMeleeAttackState(self->m_state)) {
        return 0;
    }
    int32_t slotClass = CCollectable_GetSlotClass_00526970(item);
    int32_t gunType = -1;
    if (item->classFlags == CLASS_WEAPON) {
        gunType = CWeaponCollectable_GetGunAnimGroup_00527590(item);
        if (gunType == GUN_NONE) {
            gunType = -1;
        } else if (gunType >= GUN_FIRST_TWOHANDED && gunType <= GUN_CHAINSAW) {
            int32_t anim = TAT_SELECT_TWOHANDED + (gunType - GUN_FIRST_TWOHANDED);
            return CPedTorsoAnim_t_RequestState_004919C0(self, TT_SELECT, anim, 0);
        }
    }
    switch (slotClass) {
    case 1:
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_SELECT, TAT_SELECT_BACK, 0);
    case 2:
        if (gunType == -1) {
            return CPedTorsoAnim_t_RequestState_004919C0(self, TT_SELECT, TAT_SELECT_RIGHT_MELEE, 0);
        }
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_SELECT, TAT_SELECT_RIGHT_GUN, 0);
    case 3:
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_SELECT, TAT_SELECT_LEFT, 0);
    case 4:
        return CPedTorsoAnim_t_RequestState_004919C0(self, TT_SELECT, TAT_SELECT_REAR, 0);
    }
    return 0;
}

// TT_DROP: holds the animation still until it is blended in, plays it and goes back to TT_DEFAULT.
// @fn 0x00492D90 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateDrop_00492D90(CPedTorsoAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    if (self->stateDone) {
        return;
    }
    if (!(CurAnim(self)->flags & ANIM_LINKED)) {
        StartBlendIn(self, entityAnim);
        CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 0.0f, 0);
    } else if (CurAnim(self)->blendAmount > 0.99f) {
        CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 1.0f, 0);
    }
    if (!(CurAnim(self)->flags & ANIM_PLAYING)) {
        self->stateDone = 1;
        if (self->m_requestedState == TT_DROP) {
            CPedTorsoAnim_t_RequestDefault_0041F300(self, 0);
        }
    }
}

// Runs the update function of the current state and the events of its animation (sounds and so on).
// @fn 0x0041D416 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateCurrentState_0041D416(CPedTorsoAnim_t* self)
{
    if (g_GameState_006D3834 != GAME_PLAYING) {
        return;
    }
    g_TorsoUpdateDepth_006EAEB0++;
    if (!self->m_pCurAnim && self->m_state != TT_DEFAULT) {
        self->m_pCurAnim =
            CPedTorsoAnim_t_CreateAnimAssociation_007CE890(self, self->m_state, self->stateAnim[self->m_state]);
    }
    CallThis<void>(g_TorsoUpdateFunctions_006591A0[self->m_state], self);

    // in the second half of a pair, the first half gets the same animation
    int32_t state = self->m_state;
    if (g_TorsoStates_006922F0[state].isSecondHalf && self->m_requestedState != state - 1) {
        self->stateAnim[state - 1] = self->stateAnim[state];
    }

    CAnimBlendAssociation* anim = CurAnim(self);
    if (anim) {
        int32_t isWallTap = self->m_state == TT_WALLTAP;
        int32_t playEffects = AT(int32_t, self, 0xEC) == 0;
        if (CAnimBlendAssociation_ProcessEvents_004AAEF0(anim, self->ped, 1, playEffects, isWallTap)
            && self->m_state == TT_WALLTAP) {
            CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
            if (item && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON) {
                CWeaponCollectable_StartThirdAttack_00427FD1(item);
            }
        }
    }
    g_TorsoUpdateDepth_006EAEB0--;
}

// Constructor. Takes the ped's animation group and gives every state its first animation.
// @fn 0x004933B0 eax(ecx,s0)
extern "C" CPedTorsoAnim_t* CPedTorsoAnim_t_Init_004933B0(CPedTorsoAnim_t* self, CPed* ped)
{
    self->lockTimer = 0.0f;
    self->ped = ped;
    self->m_requestedState = TT_DEFAULT;
    self->m_state = TT_DEFAULT;
    self->transition = 0;
    self->previousState = TT_DEFAULT;
    self->lockedState = TORSO_STATE_COUNT;
    self->stateDone = 0;
    self->m_pCurAnim = nullptr;
    self->m_pPrevAnim = nullptr;
    AT(float, self, 0xAC) = g_DefaultTorsoBlendTime_0069083C;
    self->skipBlend = 1;
    self->fireChargeFraction = 0.0f;
    self->disabled = 0;
    self->timer = 0.0f;
    self->inputIndex = -1;
    AT(float, self, 0xD8) = 0.0f;
    self->lastInput = -1;
    AT(float, self, 0xE0) = 0.0f;
    self->comboStep = 0;
    AT(float, self, 0xE4) = 0.0f;
    AT(int32_t, self, 0xDC) = 0;
    AT(int32_t, self, 0xE8) = 0;
    self->blendTime = 0.07f;
    AT(int32_t, self, 0xEC) = 0;
    self->activeBlendTime = 0.07f;
    self->queuedAttackAnim = 0;
    self->movedToRecovery = false;
    AT(CPed*, self, 0x104) = ped;
    self->playerComboType = 0;

    CAnimGroup_t* group = FindAnimGroup_004A3F90(AnimGroupName(self->ped));
    // while playing, a missing group is used all the same
    if (group || g_GameState_006D3834 == GAME_PLAYING) {
        self->animTable = group->torsoTable;
        for (int32_t state = 0; state < TORSO_STATE_COUNT; state++) {
            self->stateAnim[state] = g_TorsoStates_006922F0[state].firstAnim;
        }
        self->inputQueue[0] = 0;
        self->inputQueue[1] = 0;
        self->inputQueue[2] = 0;
        CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
    }
    return self;
}

// Raises the guard with whatever is in the player's hands. Not while crouching or attacking.
// @fn 0x004935A0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_StartBlock_004935A0(CPedTorsoAnim_t* self)
{
    int32_t meleeType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self);
    if (IsMeleeAttackState(self->m_state)) {
        return 0;
    }

    // asks about the player, whoever this ped is
    CPed* player = g_Player_00789490;
    bool twoHandedGun = false;
    if (CPed_HasFirearm_004F89A0(player)) {
        if (CPed_IsHoldingTwoHandedGun_004F8A00(player)) {
            twoHandedGun = true;
        } else {
            meleeType = MELEE_BEATER1;
        }
    } else if (CPed_IsHoldingItemType6_004F8AA0(player) || CPed_IsHoldingResponder_004F8AC0(player)) {
        meleeType = MELEE_BEATER1;
    }
    if (meleeType == -1 && !twoHandedGun) {
        return 0;
    }
    if (CPed_IsCrouching_004F8D70(player)) {
        return 0;
    }

    int32_t anim = twoHandedGun ? TAT_BLOCK_2HANDED : TAT_BLOCK_CENTER_FISTS + meleeType;
    bool accepted = CPedTorsoAnim_t_RequestState_004919C0(self, TT_BLOCK, anim, 1) != 0;
    self->stateDone = 1;
    CPedTorsoAnim_t_AdvanceState_004930C0(self, 1);
    CPed_SetCollisionShape_004F9130(self->ped, 0);
    return accepted;
}

// Plays an idle animation of a hunter and gives its length. Returns 0, with the earlier request
// restored, if the torso could not go to the idle state.
// @fn 0x004937C0 eax(ecx,s0,s1)
extern "C" int32_t CPedTorsoAnim_t_PlayIdleAnim_004937C0(CPedTorsoAnim_t* self, int32_t anim, float* length)
{
    int32_t oldRequest = self->m_requestedState;
    if (!((void**)self->animTable)[anim]) {
        char message[152];
        sprintf(message, "Can't find hunter torso idle anim %s (ped = %s)", g_TorsoAnimNames_00690DE0[anim].name,
                self->ped->name);
    }

    if (anim >= g_TorsoStates_006922F0[TT_IDLE1].firstAnim && anim < g_TorsoStates_006922F0[TT_IDLELOOP1].firstAnim) {
        *length = ((CAnimBlendHierarchy_t**)self->animTable)[anim]->totalTime;
        CPedTorsoAnim_t_StartIdle_00492C60(self, anim);
        CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
        if (self->m_state != TT_IDLE1 && self->m_state != TT_IDLE2) {
            self->m_requestedState = oldRequest;
            return 0;
        }
    } else if (anim >= g_TorsoStates_006922F0[TT_IDLELOOP1].firstAnim
               && anim < g_TorsoStates_006922F0[TT_TEST].firstAnim) {
        *length = ((CAnimBlendHierarchy_t**)self->animTable)[anim]->totalTime;
        CPedTorsoAnim_t_StartIdleLoop_00492C80(self, anim);
        CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
        if (self->m_state != TT_IDLELOOP1 && self->m_state != TT_IDLELOOP2) {
            self->m_requestedState = oldRequest;
            return 0;
        }
    }
    CPedTorsoAnim_t_UpdateCurrentState_0041D416(self);
    return 1;
}
