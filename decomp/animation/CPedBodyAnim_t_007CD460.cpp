// CPedBodyAnim_t: blending the ped's animations into each other, the "UpdateState" functions of the
// standing, moving, peeking and fighting body states, requests for the standing, fighting, grapple
// and wall fire states, and the update that runs it all every frame.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/String_t.h"

struct Neo_StreamedAnimationManager;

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
    BT_SKID = 0x08,
    BT_DAMAGE = 0x0D,
    BT_DIE = 0x0E,
    BT_JUMP_LAUNCH = 0x13,
    BT_JUMP_GLIDE = 0x14,
    BT_JUMP_LAND = 0x15,
    BT_COMBAT_STANCE_TRANSITION = 0x1B,
    BT_COMBAT_STANCE = 0x1C,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_COMBAT_STANCE_TURN = 0x20,
    BT_GRAPPLE_ATTACK1 = 0x23,
    BT_GRAPPLE_ATTACK2 = 0x24,
    BT_GRAPPLE_ATTACK3 = 0x25,
    BT_GRAPPLE_BREAK = 0x26,
    BT_FALL_LAUNCH = 0x27,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_MOVE1 = 0x34,
    BT_WALL_MOVE2 = 0x35,
    BT_WALL_FIRE = 0x37,
    BT_JUMP_CLIMBOVER = 0x4C,
    BT_JUMP_CLIMBOVERFROMCOVER = 0x4E,
    BT_TEST = 0x4F,  // the last one
};

// Body animations; the names are the game's own BAT_ strings.
enum BodyAnim : int32_t {
    BAT_STAND_SAFEZONE = 0x06,
    BAT_STAND_SAFEZONE_TIRED = 0x07,
    BAT_TURN_SAFEZONE = 0x0D,
    BAT_MOVE_WALK_FIRST = 0x1D,  // first and last of each way of moving
    BAT_MOVE_WALK_LAST = 0x3C,
    BAT_MOVE_RUN_FIRST = 0x3D,
    BAT_MOVE_RUN_LAST = 0x40,
    BAT_MOVE_SPRINT_FIRST = 0x41,
    BAT_MOVE_SPRINT_LAST = 0x44,
    BAT_MOVE_SNEAK_WALK_FIRST = 0x45,
    BAT_MOVE_SNEAK_WALK_LAST = 0x48,
    BAT_MOVE_SNEAK_RUN_FIRST = 0x49,
    BAT_MOVE_SNEAK_RUN_LAST = 0x4C,
    BAT_DAMAGE_FIREARM_TORSO_FWD_LEFT = 0x293,
    BAT_DIE_GRAPPLED_ATTACK1_FISTS = 0x449,  // FISTS: the first of one per melee weapon type
    BAT_DIE_GRAPPLED_ATTACK2_FISTS = 0x44E,
    BAT_DIE_GRAPPLED_ATTACK3_FISTS = 0x453,
    BAT_COMBAT_STANCE_TRANSITION_MELEE = 0x494,
    BAT_COMBAT_STANCE_TRANSITION_HANDGUN = 0x495,
    BAT_COMBAT_STANCE_TRANSITION_RIFLE = 0x496,
    BAT_COMBAT_STANCE_TRANSITION_THROW = 0x497,
    BAT_COMBAT_STANCE_MELEE = 0x498,
    BAT_COMBAT_STANCE_HANDGUN = 0x499,
    BAT_COMBAT_STANCE_RIFLE = 0x49A,
    BAT_COMBAT_STANCE_THROW = 0x49B,
    BAT_COMBAT_STANCE_FIRE_NAILGUN = 0x4DE,  // first of one per gun
    BAT_COMBAT_STANCE_FIRE_THROW = 0x4EC,
    BAT_COMBAT_STANCE_FIRE_OBSTRUCT_MELEE = 0x4ED,
    BAT_COMBAT_STANCE_FIRE_OBSTRUCT_1HANDEDGUN = 0x4EE,
    BAT_COMBAT_STANCE_FIRE_OBSTRUCT_2HANDEDGUN = 0x4EF,
    BAT_COMBAT_STANCE_TURN_MELEE = 0x4F1,
    BAT_COMBAT_STANCE_TURN_HANDGUN = 0x4F2,
    BAT_COMBAT_STANCE_TURN_RIFLE = 0x4F3,
    BAT_GRAPPLE_BREAK_ATTACK1_FISTS = 0x534,
    BAT_GRAPPLE_BREAK_ATTACK2_FISTS = 0x539,
    BAT_GRAPPLE_BREAK_ATTACK3_FISTS = 0x53E,
    BAT_GRAPPLE_BREAK_ATTACK1_DIE_FISTS = 0x543,
    BAT_GRAPPLE_BREAK_ATTACK2_DIE_FISTS = 0x548,
    BAT_GRAPPLE_BREAK_ATTACK3_DIE_FISTS = 0x54D,  // the game's table leaves out the DIE here
    BAT_GRAPPLED_BREAK_ATTACK1_FISTS = 0x552,
    BAT_GRAPPLED_BREAK_ATTACK2_FISTS = 0x557,
    BAT_GRAPPLED_BREAK_ATTACK3_FISTS = 0x55C,
    BAT_USE_PADLOCK = 0x6A1,
    BAT_USE_VANDOORS = 0x6A4,
    BAT_USE_EXECUTE_BAG_JUMP = 0x6CB,  // first of the execution animations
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
    BAT_WALL_FIRE_CROUCH_UP_ONEHANDED = 0x7CF,
    BAT_WALL_FIRE_CROUCH_UP_ONEHANDED2 = 0x7D0,
    BAT_WALL_FIRE_CROUCH_UP_TWOHANDED = 0x7D1,
    BAT_WALL_FIRE_CROUCH_UP_TWOHANDED2 = 0x7D2,
    BAT_USE_EXECUTE_WALL_LEFT2 = 0x7D3,  // same names as 7CB and 7CC in the game's table
    BAT_USE_EXECUTE_WALL_RIGHT2 = 0x7D4,
    ANIM_NONE = 0x820,  // end of the table: keep the state's present animation
};

const uint32_t CLASS_PLAYER = 0x20F;  // CEntity::classFlags

// CWeapon_GetClass; 0 and 1 are melee weapons
const word_t WEAPON_CLASS_THROWN = 2;
const word_t WEAPON_CLASS_GUN = 3;

// CPedBodyAnim_t_GetMeleeWeaponAnimIndex, CPedBodyAnim_t_GetGunWeaponAnimIndex
const int32_t MELEE_NONE = -1;
const int32_t GUN_NONE = -1;
const int32_t GUN_FIRST_TWOHANDED = 8;
const int32_t GUN_CHAINSAW = 13;

// CCollectable_GetType
const int32_t COLLECTABLE_CHAINSAW = 0x6E;  // the one type with gun index GUN_CHAINSAW
const int32_t COLLECTABLE_8F = 0x8F;

const int32_t CHEAT_COMICAL_WEAPONS = 0x20;  // (?)
const int32_t GAME_PLAYING = 1;
const int32_t SOUND_19 = 0x19;

// CAnimBlendAssociation::flags
const uint16_t ANIM_LINKED = 1;
const uint16_t ANIM_PLAYING = 2;
const uint16_t ANIM_MOVES_BODY = 0x80;  // the root bone's movement is taken out and moves the ped

// BodyStateInfo::animFlags
const uint16_t STATE_ANIM_100 = 0x100;

// One entry per body state.
struct BodyStateInfo {
    int32_t firstAnim;  // lowest animation id allowed in the state
    float blendTime;
    int32_t unk_8;
    int32_t blendsMovement;  // plays a mix of animations for different directions
    int32_t isAlternate;     // twin of the state before it
    uint16_t animFlags;      // given to every animation created for the state
    uint16_t unk_16;
};
MH2_SIZE(BodyStateInfo, 0x18);

// One entry of the table of body animation names.
struct BodyAnimName {
    const char* name;
    int32_t unk_4;
    int32_t unk_8;
};

}  // namespace

extern "C" {
extern int32_t g_GameState_006D3834;
extern int32_t g_ActiveCheats_0076BE40;
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;  // seconds
extern CPlayer* g_Player_00789490;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern uint8_t g_AiSoundManager_006E4B28[];
extern const BodyStateInfo g_BodyStateInfo_00690008[];
extern BodyAnimName g_BodyAnimNames_00689E78[];
extern void* g_UpdateStateFunctions_00654B48[];
extern float g_JumpGlideBlendTime_006EAEA8;
extern float g_JumpLandBlendTime_00689974;
extern float g_ClimbOverToStandBlendTime_006898F4;
extern float g_MoveToStandBlendScale_00690830;

// @abi 0x004A3F90 eax(s0)
CAnimGroup_t* FindAnimGroup_004A3F90(const char* name);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00527320 eax(ecx)
int32_t CWeaponCollectable_GetAnimGroup_00527320(CWeaponCollectable* self);
// @abi 0x00402C00 eax(s0,s1)
int32_t CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(int32_t kind, int32_t variant);
// @abi 0x00586570 al(ecx,s0,s1)
uint8_t StreamedAnimationManager_HasAnimation_00586570(Neo_StreamedAnimationManager* self, word_t kind, word_t variant);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526A10 eax(ecx)
int32_t CCollectable_IsTwoHandedGun_00526A10(CCollectable* self);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x004F94D0 void(ecx)
void CPed_StampFallTime_004F94D0(CPed* self);

// @abi 0x004AF960 void(ecx)
void CEntityAnim_RemoveNonPartialAnims_004AF960(CEntityAnim* self);
// @abi 0x004AFAE0 void(ecx,s0,s1)
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
// @abi 0x004AF8F0 void(ecx,s0,s1,s2)
void CEntityAnim_SetBlendTo_004AF8F0(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target);
// Sets blendAmount: the linker merged this setter with the one of TvGlitch_t.
// @abi 0x0054FEA0 void(ecx,s0)
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AAEF0 eax(ecx,s0,s1,s2,s3)
int32_t CAnimBlendAssociation_ProcessEvents_004AAEF0(
    CAnimBlendAssociation* self, CEntity* entity, int32_t a2, int32_t a3, int32_t a4);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CPed* source, int32_t a3, int32_t a4);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);

// @abi 0x00489510 st0()
float Sub_00489510();
// @abi 0x00489540 void(ecx,s0,s1)
void CPedBodyAnim_t_GetBodyStateName_00489540(CPedBodyAnim_t* self, int32_t state, String_t* name);
// @abi 0x00489CF0 eax(ecx,s0,s1)
CAnimBlendAssociation* CPedBodyAnim_t_CreateAnimInstance_00489CF0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x00489DE0 void(ecx,s0)
void CPedBodyAnim_t_DeleteAnim_00489DE0(CPedBodyAnim_t* self, CAnimBlendAssociation** anim);
// @abi 0x00489EB0 void(ecx,s0)
void CPedBodyAnim_t_FadeOutOldAnims_00489EB0(CPedBodyAnim_t* self, float time);
// @abi 0x0048A480 void(ecx,s0,s1,s2,s3:b,s4:b)
void CPedBodyAnim_t_UpdateDirectionalBlend_0048A480(
    CPedBodyAnim_t* self, Vec2* direction, int32_t state, int32_t animId, bool blending, bool a5);
// @abi 0x0048C1B0 void(ecx)
void CPedBodyAnim_t_TurnMoveDir_0048C1B0(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048D4D0 eax(ecx)
int32_t CPedBodyAnim_t_TryStartIdle_0048D4D0(CPedBodyAnim_t* self);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t force);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
// @abi 0x007CD640 eax(ecx)
int32_t CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(CPedBodyAnim_t* self);
// @abi 0x007CD700 eax(ecx)
int32_t CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(CPedBodyAnim_t* self);
// @abi 0x007CD790 eax(ecx)
CWeapon* CPedBodyAnim_t_GetHeldWeaponInfo_007CD790(CPedBodyAnim_t* self);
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

float TotalTime(const CAnimBlendAssociation* anim)
{
    return ((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

// The state's own animation, else the first of the directional ones, else the previous state's.
const CAnimBlendAssociation* AnyAnim(const CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim != nullptr) {
        return CurrentAnim(self);
    }
    for (void* anim : self->m_pBlendAnims) {
        if (anim != nullptr) {
            return (const CAnimBlendAssociation*)anim;
        }
    }
    return PreviousAnim(self);
}

float FrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

// Shows the current animation at once, without a blend.
void StartWithoutBlend(CPedBodyAnim_t* self, CEntityAnim* entityAnim)
{
    CEntityAnim_RemoveNonPartialAnims_004AF960(entityAnim);
    CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 1.0f);
}

void FinishWhenBlendedIn(CPedBodyAnim_t* self)
{
    float missing = 1.0f - CurrentAnim(self)->blendAmount;
    if (__builtin_fabsf(missing) < 0.0001f) {
        self->m_blendDone = 1;
    }
}

bool IsWallState(int32_t state)
{
    return state >= BT_WALL_TRANSITION && state <= BT_WALL_FIRE;
}

bool IsWallCrouchAnim(int32_t anim)
{
    return (anim >= BAT_WALL_CROUCH && anim <= BAT_WALL_CROUCH_RIGHT)
        || anim == BAT_WALL_MOVE_CROUCH_LEFT || anim == BAT_WALL_MOVE_CROUCH_RIGHT;
}

// Whether a thrown weapon is used standing free. It is the player that is looked at, whichever ped
// this is asked for.
bool ThrowsAwayFromWall(CWeapon* weapon)
{
    if (CWeapon_GetClass_00603490(weapon) != WEAPON_CLASS_THROWN) {
        return false;
    }
    CPedBodyAnim_t* playerAnim = g_Player_00789490->m_pBodyAnim;
    return !IsWallState(playerAnim->currentState)
        && (uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerAnim) == 0;
}

bool IsHoldingChainsaw(CPed* ped)
{
    return CCharacter_GetCurrentInventoryItem_00421A6F(ped) != nullptr
        && CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(ped)) == COLLECTABLE_CHAINSAW;
}

// The player takes up the relaxed poses of a safe zone only a while after the first request.
// CPlayer +100C holds the time in seconds from which on they are allowed, 0 when none is asked for.
bool MayRelax(CPlayer* player)
{
    float& relaxTime = AT(float, player, 0x100C);
    if (relaxTime == 0.0f) {
        float delay = Sub_00489510();
        relaxTime = delay + (float)(g_GameTimeMs_006ECE6C / 1000.0);
    }
    return relaxTime <= (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

// Attacks from the wall, by what the ped holds: a gun, a beater (melee type 1 or 2) or the chainsaw,
// which both execute, or something else.
void FireFromWall(CPedBodyAnim_t* self, int32_t second, int32_t oneHanded, int32_t twoHanded,
                  int32_t execute, int32_t execute2, int32_t thrower)
{
    int32_t gun = CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(self);
    bool holdsChainsaw = IsHoldingChainsaw(self->m_pPed);

    if (gun != GUN_NONE && !holdsChainsaw) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_FIRE, gun >= GUN_FIRST_TWOHANDED ? twoHanded : oneHanded);
        return;
    }
    int32_t melee = CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self);
    if (!holdsChainsaw && melee != 1 && melee != 2) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_FIRE, thrower);
        return;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_WALL_FIRE, second != 0 ? execute2 : execute);
}

}  // namespace

// Whether the player's animations for attacking with this weapon are loaded: the execution for a
// melee weapon, being shot and firing from a wall for a gun. Always true outside the game itself.
// @fn 0x007CD460 eax(s0)
extern "C" int32_t CPedBodyAnim_t_IsPlayerExecuteAnimLoaded_007CD460(CWeaponCollectable* weapon)
{
    if (g_GameState_006D3834 != GAME_PLAYING) {
        return 1;
    }
    CAnimGroup_t* group = FindAnimGroup_004A3F90("PlayerAnims");
    CWeapon* shot = (CWeapon*)weapon->primaryShot;

    if (CWeapon_GetClass_00603490(shot) == 0 || CWeapon_GetClass_00603490(shot) == 1) {
        int32_t kind = CWeaponCollectable_GetAnimGroup_00527320(weapon);
        int32_t offset = CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(kind, 1);
        if (offset == -1) {
            return 1;
        }
        bool loaded = ((void**)group->bodyTable)[BAT_USE_EXECUTE_BAG_JUMP + offset] != nullptr;
        bool streamed = StreamedAnimationManager_HasAnimation_00586570(g_StreamedAnimationManager_00789470, kind, 1) != 0;
        return loaded || streamed;
    }

    if (CWeapon_GetClass_00603490((CWeapon*)weapon->primaryShot) != WEAPON_CLASS_GUN) {
        return 1;
    }
    if (g_ActiveCheats_0076BE40 == CHEAT_COMICAL_WEAPONS && CCollectable_GetType_00526960(weapon) == COLLECTABLE_8F) {
        return 1;
    }
    if (((void**)group->bodyTable)[BAT_DAMAGE_FIREARM_TORSO_FWD_LEFT] == nullptr) {
        return 0;
    }
    int32_t wallFire = CCollectable_IsTwoHandedGun_00526A10(weapon) != 0 ? BAT_WALL_FIRE_LEFT_TWOHANDED
                                                                         : BAT_WALL_FIRE_LEFT_ONEHANDED;
    return ((void**)group->bodyTable)[wallFire] != nullptr;
}

// Blends the state's animation in, or shows it at once if "instant". The state is done when the
// animation is fully blended in or, with "waitForEnd", when it has stopped playing.
// @fn 0x00489F50 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    if (self->m_blendDone != 0) {
        return;
    }

    if ((CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
        if (instant != 0) {
            StartWithoutBlend(self, entityAnim);
        } else {
            float time = g_BodyStateInfo_00690008[self->currentState].blendTime;
            if (self->currentState == BT_JUMP_GLIDE) {
                time = g_JumpGlideBlendTime_006EAEA8;
            } else if (self->currentState == BT_JUMP_LAND) {
                time = g_JumpLandBlendTime_00689974;
            }
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 0.0f);
            CEntityAnim_SetBlendTo_004AF8F0(entityAnim, CurrentAnim(self), time, 1.0f);
            CPedBodyAnim_t_FadeOutOldAnims_00489EB0(self, time);
        }
    }

    if (waitForEnd == 0) {
        if (CurrentAnim(self)->blendAmount > 0.99f) {
            self->m_blendDone = 1;
        }
    } else if ((CurrentAnim(self)->flags & ANIM_PLAYING) == 0) {
        TvGlitch_t_SetHeight_0054FEA0(CurrentAnim(self), 1.0f);
        self->m_blendDone = 1;
    }
}

// Gives one of the animations of a directional blend its share, starting it if it is not among the
// four playing. Moving animations play at the ped type's speed for that way of moving. Returns the
// animation, null when the share is too small to matter.
// @fn 0x0048A060 eax(ecx,s0,s1,s2)
extern "C" CAnimBlendAssociation* CPedBodyAnim_t_SetBlendAnim_0048A060(
    CPedBodyAnim_t* self, int32_t state, int32_t animId, float blend)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    if (blend < 0.01f) {
        return nullptr;
    }

    CAnimBlendAssociation* anim = nullptr;
    for (void* slot : self->m_pBlendAnims) {
        CAnimBlendAssociation* playing = (CAnimBlendAssociation*)slot;
        if (playing != nullptr && playing->hierarchy == ((void**)self->m_pAnims)[animId]) {
            anim = playing;
            TvGlitch_t_SetHeight_0054FEA0(anim, blend);
            break;
        }
    }

    if (anim == nullptr) {
        anim = CPedBodyAnim_t_CreateAnimInstance_00489CF0(self, state, animId);
        if (anim == nullptr) {
            // The message is built but shown nowhere, and the missing animation is used all the same.
            String_t stateName;
            char message[256];
            String_t_String_t_005FDA60(&stateName);
            CPedBodyAnim_t_GetBodyStateName_00489540(self, state, &stateName);
            sprintf(message, "Failed to find animation '%s' for state '%s'",
                    g_BodyAnimNames_00689E78[animId].name, stateName.text);
            String_t_Dtor_005FDB40(&stateName);
        }
        CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, anim, blend);
    }

    const CPedTypeData* type = (const CPedTypeData*)self->m_pPed->typeData;
    float speed = self->m_speedScale;
    if (animId >= BAT_MOVE_SNEAK_WALK_FIRST && animId <= BAT_MOVE_SNEAK_WALK_LAST) {
        speed = type->sneakWalkSpeed * self->m_speedScale;
    } else if (animId >= BAT_MOVE_SNEAK_RUN_FIRST && animId <= BAT_MOVE_SNEAK_RUN_LAST) {
        speed = type->sneakRunSpeed * self->m_speedScale;
    } else if (animId >= BAT_MOVE_WALK_FIRST && animId <= BAT_MOVE_WALK_LAST) {
        speed = type->walkSpeed * self->m_speedScale;
    } else if (animId >= BAT_MOVE_RUN_FIRST && animId <= BAT_MOVE_RUN_LAST) {
        speed = type->runSpeed * self->m_speedScale;
    } else if (animId >= BAT_MOVE_SPRINT_FIRST && animId <= BAT_MOVE_SPRINT_LAST) {
        speed = type->sprintSpeed * self->m_speedScale;
    }
    CAnimBlendAssociation_SetSpeed_004AABA0(anim, speed, 0);
    return anim;
}

// Update of body states 00, 01 and, through 0048B0D0, 32 and 33: standing. The player, and any ped
// that was moving, blends in a time that depends on the state before.
// @fn 0x0048A7E0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateStand1_0048A7E0(CPedBodyAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    if (self->m_blendDone != 0) {
        return;
    }

    if ((CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
        if (self->m_skipBlend != 0) {
            StartWithoutBlend(self, entityAnim);
            self->m_skipBlend = 0;
        } else {
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 0.0f);
            float time;
            if (self->m_pPed->classFlags != CLASS_PLAYER
                && g_BodyStateInfo_00690008[self->m_prevState].blendsMovement == 0) {
                time = g_BodyStateInfo_00690008[BT_STAND1].blendTime;
            } else {
                switch (self->m_prevState) {
                case BT_MOVE1:
                case BT_MOVE2:
                case BT_WALL_MOVE1:
                case BT_WALL_MOVE2:
                    time = (float)((double)g_MoveToStandBlendScale_00690830 * 0.2f);
                    break;
                case BT_JUMP_CLIMBOVER:
                case BT_JUMP_CLIMBOVERFROMCOVER:
                    time = g_ClimbOverToStandBlendTime_006898F4;
                    break;
                default:
                    time = 0.2f;
                    break;
                }
            }
            CEntityAnim_SetBlendTo_004AF8F0(entityAnim, CurrentAnim(self), time, 1.0f);
            CPedBodyAnim_t_FadeOutOldAnims_00489EB0(self, time);
        }
    }

    FinishWhenBlendedIn(self);
}

// Update of body state 0F: plays the peek forwards or backwards (faster) to the point asked for, and
// holds it there. In this state m_wantedDirX is that point, as a part of the whole animation.
// @fn 0x0048AA00 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStatePeek_0048AA00(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 0);

    CAnimBlendAssociation* anim = CurrentAnim(self);
    const CAnimBlendAssociation* shown = AnyAnim(self);
    float progress = shown->currentTime / TotalTime(shown);

    if (self->m_wantedDirX < (double)progress - 0.05f) {
        anim->flags |= ANIM_PLAYING;
        CAnimBlendAssociation_SetSpeed_004AABA0(anim, -2.0f, 0);
    } else if (self->m_wantedDirX > (double)progress + 0.05f) {
        anim->flags |= ANIM_PLAYING;
        CAnimBlendAssociation_SetSpeed_004AABA0(anim, 1.0f, 0);
    } else {
        CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, __builtin_fabsf(self->m_wantedDirX) * TotalTime(anim));
        CAnimBlendAssociation_SetSpeed_004AABA0(CurrentAnim(self), 0.0f, 0);
    }
}

// Update of body state 1B, raising or lowering the weapon. Coming from the stance the ped is lowering
// it, and the animation plays backwards from its end.
// @fn 0x0048AC00 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCombatStanceTransition_0048AC00(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim == nullptr) {
        self->m_blendDone = 1;
        return;
    }

    int32_t previous = self->m_prevState;
    bool wasStanding = previous == BT_STAND1 || previous == BT_STAND2;
    if (wasStanding && (self->requestedState == BT_STAND1 || self->requestedState == BT_STAND2)) {
        if (CurrentAnim(self)->blendAmount > 0.99f) {
            self->m_blendDone = 1;
        }
        return;
    }

    if (wasStanding) {
        bool instant = self->m_pPed->classFlags == CLASS_PLAYER && self->animIds[previous] != BAT_STAND_SAFEZONE;
        CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, instant);
    } else if (previous == BT_COMBAT_STANCE) {
        bool starting = (CurrentAnim(self)->flags & ANIM_LINKED) == 0;
        CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
        if (starting) {
            CAnimBlendAssociation* anim = CurrentAnim(self);
            CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, TotalTime(anim));
            CAnimBlendAssociation_SetSpeed_004AABA0(CurrentAnim(self), -1.0f, 0);
        }
    } else {
        CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    }

    // Moving off does not wait for the weapon.
    if (self->requestedState == BT_MOVE1 || self->requestedState == BT_MOVE2) {
        self->m_blendDone = 1;
        TvGlitch_t_SetHeight_0054FEA0(CurrentAnim(self), 1.0f);
    }
}

// Update of body state 1C. Coming from raising the weapon or from a shot, the stance starts at once.
// @fn 0x0048AD00 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateCombatStance_0048AD00(CPedBodyAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    if (self->m_blendDone != 0) {
        return;
    }

    if ((CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
        int32_t previous = self->m_prevState;
        if (previous == BT_COMBAT_STANCE_TRANSITION || previous == BT_COMBAT_STANCE_FIRE1
            || previous == BT_COMBAT_STANCE_FIRE2) {
            self->m_skipBlend = 1;
        }
        if (self->m_skipBlend != 0) {
            StartWithoutBlend(self, entityAnim);
            self->m_skipBlend = 0;
        } else {
            float time = g_BodyStateInfo_00690008[BT_COMBAT_STANCE].blendTime;
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 0.0f);
            CEntityAnim_SetBlendTo_004AF8F0(entityAnim, CurrentAnim(self), time, 1.0f);
            CPedBodyAnim_t_FadeOutOldAnims_00489EB0(self, time);
        }
    }

    FinishWhenBlendedIn(self);
}

// Chooses the animation of a body state. If the ped is in that state, the new animation takes the
// place of the old one, with the same time and blend.
// @fn 0x0048BFC0 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId)
{
    if (self->animIds[state] != animId) {
        // Alternates have the same animations as the state before them.
        int32_t next = state + 1;
        if (state < BT_TEST && g_BodyStateInfo_00690008[next].isAlternate != 0) {
            next = state + 2;
        }
        if (state != BT_TEST
            && (animId < g_BodyStateInfo_00690008[state].firstAnim
                || (state < BT_TEST && animId >= g_BodyStateInfo_00690008[next].firstAnim)
                || animId >= ANIM_NONE)) {
            // The message is built but shown nowhere, and the animation is set all the same.
            String_t message;
            String_t stateName;
            String_t_String_t_005FDA60(&message);
            String_t_String_t_005FDA60(&stateName);
            CStrId_t_SetString_005FDD60(&message, "Tried to set an illegal anim for body state ");
            CPedBodyAnim_t_GetBodyStateName_00489540(self, state, &stateName);
            String_t_AppendString_005FE050(&message, &stateName);
            String_t_Dtor_005FDB40(&stateName);
            String_t_Dtor_005FDB40(&message);
        }

        self->animIds[state] = animId;
        if (self->currentState == state && self->m_pCurAnim != nullptr) {
            CEntityAnim* entityAnim = EntityAnim(self);
            const CAnimBlendAssociation* old = CurrentAnim(self);
            float blendAmount = old->blendAmount;
            float blendTarget = old->blendTarget;
            float blendDelta = old->blendDelta;
            float currentTime = old->currentTime;
            CPedBodyAnim_t_DeleteAnim_00489DE0(self, (CAnimBlendAssociation**)&self->m_pCurAnim);

            self->m_pCurAnim = CPedBodyAnim_t_CreateAnimInstance_00489CF0(
                self, self->currentState, self->animIds[self->currentState]);
            CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), blendAmount);
            CurrentAnim(self)->blendTarget = blendTarget;
            CurrentAnim(self)->blendDelta = blendDelta;
            CAnimBlendAssociation_SetCurrentTime_004AAA10(CurrentAnim(self), currentTime);

            uint8_t& eventState = AT(uint8_t, self->m_pPed, 0x12C);  // ChangeState does the same (?)
            if (eventState == 4) {
                eventState = 0;
            } else if (eventState != 0) {
                eventState = 3;
            }
        }
    }

    if (state == BT_FALL_LAUNCH) {
        CPed_StampFallTime_004F94D0(self->m_pPed);
    }
}

// Update shared by the moving states: blends from the previous animation into the mix of animations
// for the direction of movement. The state is done when the blend is or, with "waitForEnd", when the
// moving animation (+1FC) has stopped playing. "a3" goes on to the directional blend.
// @fn 0x0048C3A0 void(ecx,s0,s1,s2)
extern "C" void CPedBodyAnim_t_UpdateMoveBlend_0048C3A0(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant, int32_t a3)
{
    int32_t state = self->currentState;
    int32_t animId = self->animIds[state];

    if (self->m_skipBlend != 0 || instant != 0) {
        self->m_moveBlend = 1.0f;
    } else if (self->m_moveBlend < 1.0f) {
        float time = g_BodyStateInfo_00690008[state].blendTime;
        if (CPedBodyAnim_t_IsRunning_004757C0(self) != 0 || CPedBodyAnim_t_IsSprinting_004891D0(self) != 0
            || self->m_prevState == BT_SKID || self->m_prevState == BT_TURN_BIG
            || (g_BodyStateInfo_00690008[self->m_prevState].blendsMovement == 0 && self->m_prevState != BT_JUMP_LAND)) {
            time = 0.2f;
        }
        self->m_moveBlend = (float)((double)FrameTime() / time + self->m_moveBlend);
        if (self->m_moveBlend > 1.0f) {
            self->m_moveBlend = 1.0f;
        }
    }

    // Without a single animation to fade out, the directional animations themselves are faded in.
    bool fadeInDirections = false;
    bool fadeOutPrevious = self->m_prevState == BT_DAMAGE ? !self->m_damageMoveBlend : self->m_pPrevAnim != nullptr;
    if (fadeOutPrevious) {
        TvGlitch_t_SetHeight_0054FEA0(PreviousAnim(self), 1.0f - self->m_moveBlend);
    } else if (self->m_moveBlend < 1.0f) {
        fadeInDirections = true;
    }

    Vec2* direction = &AT(Vec2, self, 0x17C);
    direction->x = self->m_moveDirX;
    direction->y = self->m_moveDirZ;
    CPedBodyAnim_t_UpdateDirectionalBlend_0048A480(self, direction, self->currentState, animId, fadeInDirections, a3 != 0);

    if (waitForEnd != 0) {
        if ((AT(CAnimBlendAssociation*, self, 0x1FC)->flags & ANIM_PLAYING) == 0) {
            self->m_blendDone = 1;
        }
    } else if (fadeInDirections || self->m_moveBlend >= 1.0f) {
        self->m_blendDone = 1;
    }

    if (self->m_moveBlend >= 1.0f) {
        AT(float, self, 0x184) = direction->x;
        AT(float, self, 0x188) = direction->y;
    }
}

// Update of body state 37. The crouched shots go on to a second animation, which starts at its end;
// when firing is over it plays backwards to its start, and only then the state is done.
// @fn 0x0048C620 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateWallFire_0048C620(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, 1);
    self->m_blendDone = 0;

    if ((CurrentAnim(self)->flags & ANIM_PLAYING) == 0) {
        if (self->animIds[BT_WALL_FIRE] == BAT_WALL_FIRE_CROUCH_UP_ONEHANDED) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self, BT_WALL_FIRE, BAT_WALL_FIRE_CROUCH_UP_ONEHANDED2);
            CAnimBlendAssociation_SetCurrentTime_004AAA10(CurrentAnim(self), TotalTime(CurrentAnim(self)));
        } else if (self->animIds[BT_WALL_FIRE] == BAT_WALL_FIRE_CROUCH_UP_TWOHANDED) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self, BT_WALL_FIRE, BAT_WALL_FIRE_CROUCH_UP_TWOHANDED2);
            CAnimBlendAssociation_SetCurrentTime_004AAA10(CurrentAnim(self), TotalTime(CurrentAnim(self)));
        }

        if (self->m_wantedDirX <= 0.0001f || self->requestedState != BT_WALL_FIRE) {
            CurrentAnim(self)->flags |= ANIM_PLAYING;
            CAnimBlendAssociation_SetSpeed_004AABA0(CurrentAnim(self), -1.0f, 0);
        }
        if (AnyAnim(self)->currentTime <= 0.0f || self->requestedState < BT_WALL_TRANSITION) {
            self->m_blendDone = 1;
        }
    }

    int32_t animId = self->animIds[BT_WALL_FIRE];
    if (animId == BAT_USE_EXECUTE_WALL_LEFT || animId == BAT_USE_EXECUTE_WALL_RIGHT
        || animId == BAT_USE_EXECUTE_WALL_LEFT2 || animId == BAT_USE_EXECUTE_WALL_RIGHT2) {
        CurrentAnim(self)->flags |= ANIM_MOVES_BODY;
        EntityAnim(self)->applyMovement = true;
    }
    if (!IsHoldingChainsaw(self->m_pPed)) {
        self->m_skipBlend = 1;
    }
}

// Requests an attack from the fighting stance; "obstructed" picks the ones for when something is in
// the way.
// @fn 0x0048CBF0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateCombatStanceFire1_0048CBF0(CPedBodyAnim_t* self, int32_t obstructed)
{
    CWeapon* weapon = CPedBodyAnim_t_GetHeldWeaponInfo_007CD790(self);
    int32_t gun = CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(self);

    if (obstructed != 0) {
        int32_t anim = BAT_COMBAT_STANCE_FIRE_OBSTRUCT_1HANDEDGUN;
        if (gun == GUN_NONE) {
            anim = BAT_COMBAT_STANCE_FIRE_OBSTRUCT_MELEE;
        } else if (gun >= GUN_FIRST_TWOHANDED && gun != GUN_CHAINSAW) {
            anim = BAT_COMBAT_STANCE_FIRE_OBSTRUCT_2HANDEDGUN;
        }
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE_FIRE1, anim);
        return;
    }
    if (ThrowsAwayFromWall(weapon)) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE_FIRE1, BAT_COMBAT_STANCE_FIRE_THROW);
    } else if (gun != GUN_NONE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE_FIRE1, BAT_COMBAT_STANCE_FIRE_NAILGUN + gun);
    }
}

// Requests the end of a grapple, by the attack it is in. m_grappleIndex is set (not negative) on the
// victim, which plays the counterpart for the attacker's weapon type.
// @fn 0x0048CCF0 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateGrappleBreak_0048CCF0(CPedBodyAnim_t* self)
{
    if (self->m_grappleIndex >= 0) {
        int32_t weaponType = self->m_grappleIndex;
        switch (self->currentState) {
        case BT_GRAPPLE_ATTACK1:
            CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLED_BREAK_ATTACK1_FISTS + weaponType);
            break;
        case BT_GRAPPLE_ATTACK2:
            CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLED_BREAK_ATTACK2_FISTS + weaponType);
            break;
        case BT_GRAPPLE_ATTACK3:
            CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLED_BREAK_ATTACK3_FISTS + weaponType);
            break;
        }
        return;
    }

    int32_t weaponType = CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self);
    switch (self->currentState) {
    case BT_GRAPPLE_ATTACK1:
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLE_BREAK_ATTACK1_FISTS + weaponType);
        break;
    case BT_GRAPPLE_ATTACK2:
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLE_BREAK_ATTACK2_FISTS + weaponType);
        break;
    case BT_GRAPPLE_ATTACK3:
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLE_BREAK_ATTACK3_FISTS + weaponType);
        break;
    }
}

// The same for a grapple that ends with the victim's death: the victim goes to the dying state.
// @fn 0x007CDA90 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateGrappleBreakDeath_007CDA90(CPedBodyAnim_t* self)
{
    if (self->m_grappleIndex >= 0) {
        int32_t weaponType = self->m_grappleIndex;
        switch (self->currentState) {
        case BT_GRAPPLE_ATTACK1:
            CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DIE, BAT_DIE_GRAPPLED_ATTACK1_FISTS + weaponType);
            break;
        case BT_GRAPPLE_ATTACK2:
            CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DIE, BAT_DIE_GRAPPLED_ATTACK2_FISTS + weaponType);
            break;
        case BT_GRAPPLE_ATTACK3:
            CPedBodyAnim_t_SetBodyState_0048C950(self, BT_DIE, BAT_DIE_GRAPPLED_ATTACK3_FISTS + weaponType);
            break;
        }
        return;
    }

    int32_t weaponType = CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self);
    switch (self->currentState) {
    case BT_GRAPPLE_ATTACK1:
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLE_BREAK_ATTACK1_DIE_FISTS + weaponType);
        break;
    case BT_GRAPPLE_ATTACK2:
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLE_BREAK_ATTACK2_DIE_FISTS + weaponType);
        break;
    case BT_GRAPPLE_ATTACK3:
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_GRAPPLE_BREAK, BAT_GRAPPLE_BREAK_ATTACK3_DIE_FISTS + weaponType);
        break;
    }
}

// Requests an attack round the left end of the wall; "second" picks the second execution there.
// @fn 0x0048D250 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallFireLeft_0048D250(CPedBodyAnim_t* self, int32_t second)
{
    FireFromWall(self, second, BAT_WALL_FIRE_LEFT_ONEHANDED, BAT_WALL_FIRE_LEFT_TWOHANDED,
                 BAT_USE_EXECUTE_WALL_LEFT, BAT_USE_EXECUTE_WALL_LEFT2, BAT_WALL_FIRE_LEFT_THROWER);
}

// The same round the right end.
// @fn 0x004CB790 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateWallFireRight_004CB790(CPedBodyAnim_t* self, int32_t second)
{
    FireFromWall(self, second, BAT_WALL_FIRE_RIGHT_ONEHANDED, BAT_WALL_FIRE_RIGHT_TWOHANDED,
                 BAT_USE_EXECUTE_WALL_RIGHT, BAT_USE_EXECUTE_WALL_RIGHT2, BAT_WALL_FIRE_RIGHT_THROWER);
}

// Requests standing. A player already standing waits a while before one of the safe zone poses.
// @fn 0x0048DC10 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId)
{
    CPlayer* player = g_Player_00789490;
    if (self->m_pPed != player || (self->currentState != BT_STAND1 && self->currentState != BT_STAND2)) {
        CPedBodyAnim_t_TryStartIdle_0048D4D0(self);
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_STAND1, animId);
        return;
    }
    if ((animId == BAT_STAND_SAFEZONE || animId == BAT_STAND_SAFEZONE_TIRED) && !MayRelax(player)) {
        return;
    }
    CPedBodyAnim_t_TryStartIdle_0048D4D0(self);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_STAND1, animId);
    AT(float, player, 0x100C) = 0.0f;
}

// Requests turning on the spot, with the same wait for a player already turning.
// @fn 0x0048DCF0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetStateTurn1_0048DCF0(CPedBodyAnim_t* self, int32_t animId)
{
    CPlayer* player = g_Player_00789490;
    if (self->m_pPed != player || (self->currentState != BT_TURN1 && self->currentState != BT_TURN2)) {
        CPedBodyAnim_t_TryStartIdle_0048D4D0(self);
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_TURN1, animId);
        return;
    }
    if (animId == BAT_TURN_SAFEZONE && !MayRelax(player)) {
        return;
    }
    CPedBodyAnim_t_TryStartIdle_0048D4D0(self);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_TURN1, animId);
    AT(float, player, 0x100C) = 0.0f;
}

// Requests the fighting stance, with the animations for the weapon in hand. Without a weapon to
// fight with nothing happens.
// @fn 0x007CDDF0 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_TryStartIdle_0048D4D0(self);
    CWeapon* weapon = CPedBodyAnim_t_GetHeldWeaponInfo_007CD790(self);

    int32_t transition;
    int32_t stance;
    if (CPed_IsHoldingItemType6_004F8AA0(self->m_pPed) != 0) {
        transition = BAT_COMBAT_STANCE_TRANSITION_HANDGUN;
        stance = BAT_COMBAT_STANCE_HANDGUN;
    } else if (ThrowsAwayFromWall(weapon)) {
        transition = BAT_COMBAT_STANCE_TRANSITION_THROW;
        stance = BAT_COMBAT_STANCE_THROW;
    } else if (CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self) != MELEE_NONE) {
        transition = BAT_COMBAT_STANCE_TRANSITION_MELEE;
        stance = BAT_COMBAT_STANCE_MELEE;
    } else {
        int32_t gun = CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(self);
        if (gun == GUN_NONE) {
            return;
        }
        if (gun < GUN_FIRST_TWOHANDED) {
            transition = BAT_COMBAT_STANCE_TRANSITION_HANDGUN;
            stance = BAT_COMBAT_STANCE_HANDGUN;
        } else {
            transition = BAT_COMBAT_STANCE_TRANSITION_RIFLE;
            stance = BAT_COMBAT_STANCE_RIFLE;
        }
    }
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self, BT_COMBAT_STANCE_TRANSITION, transition);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self, BT_COMBAT_STANCE, stance);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE, ANIM_NONE);
}

// Requests turning in the fighting stance. There is no such turn with a thrown weapon, unless the
// player is at a wall.
// @fn 0x007CE080 void(ecx)
extern "C" void CPedBodyAnim_t_SetStateCombatStanceTurn_007CE080(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_TryStartIdle_0048D4D0(self);
    if (CWeapon_GetClass_00603490(CPedBodyAnim_t_GetHeldWeaponInfo_007CD790(self)) == WEAPON_CLASS_THROWN) {
        const CPedBodyAnim_t* playerAnim = g_Player_00789490->m_pBodyAnim;
        int32_t state = playerAnim->currentState;
        if (!IsWallState(state) && !IsWallCrouchAnim(playerAnim->animIds[state])) {
            return;
        }
    }

    if (CPedBodyAnim_t_GetMeleeWeaponAnimIndex_007CD640(self) != MELEE_NONE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE_TURN, BAT_COMBAT_STANCE_TURN_MELEE);
        return;
    }
    int32_t gun = CPedBodyAnim_t_GetGunWeaponAnimIndex_007CD700(self);
    if (gun != GUN_NONE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self, BT_COMBAT_STANCE_TURN,
            gun >= GUN_FIRST_TWOHANDED ? BAT_COMBAT_STANCE_TURN_RIFLE : BAT_COMBAT_STANCE_TURN_HANDGUN);
    }
}

// Update of body states 06 and 07, moving. When the wanted direction is square to the present one or
// behind it, the ped stops instead of turning. Running fills m_idleTimer and slower moving empties
// it; TryStartIdle makes a ped that ran for long enough skid.
// @fn 0x0048DF70 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateMove1_0048DF70(CPedBodyAnim_t* self)
{
    bool a3 = self->m_prevState == BT_SKID;
    bool stop = false;

    float lengthSquared = (float)((double)self->m_moveDirZ * self->m_moveDirZ + (double)self->m_moveDirX * self->m_moveDirX);
    if (lengthSquared > 0.0001f) {
        float dot = (float)((double)self->m_moveDirZ * self->m_wantedDirZ + (double)self->m_moveDirX * self->m_wantedDirX);
        stop = dot <= 0.0f;
    }
    if (stop) {
        a3 = true;
    } else {
        CPedBodyAnim_t_TurnMoveDir_0048C1B0(self);
    }
    CPedBodyAnim_t_UpdateMoveBlend_0048C3A0(self, 0, self->m_prevState == BT_COMBAT_STANCE_TRANSITION, a3);

    if (CPedBodyAnim_t_IsRunning_004757C0(self) != 0 || CPedBodyAnim_t_IsSprinting_004891D0(self) != 0) {
        if ((double)self->m_idleLimit + 0.2f > self->m_idleTimer) {
            self->m_idleTimer = FrameTime() + self->m_idleTimer;
        }
    } else {
        self->m_idleTimer = self->m_idleTimer - FrameTime();
    }

    if (stop && CPedBodyAnim_t_TryStartIdle_0048D4D0(self) == 0) {
        CPedBodyAnim_t_SetStateStand1_0048DC10(self, ANIM_NONE);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    }
}

// Runs the current body state: creates its animation if it has none yet, calls the state's update
// function and handles the events of the animation.
// @fn 0x00410BA9 void(ecx)
extern "C" void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self)
{
    if (g_GameState_006D3834 != GAME_PLAYING) {
        return;
    }

    int32_t state = self->currentState;
    if (self->m_pCurAnim == nullptr
        && (state == BT_DAMAGE || g_BodyStateInfo_00690008[state].blendsMovement == 0)) {
        self->m_pCurAnim = CPedBodyAnim_t_CreateAnimInstance_00489CF0(self, state, self->animIds[state]);
    }

    uint16_t animFlags = g_BodyStateInfo_00690008[self->currentState].animFlags;
    EntityAnim(self)->applyMovement = (animFlags & (ANIM_MOVES_BODY | STATE_ANIM_100)) != 0;

    CallThis<void>(g_UpdateStateFunctions_00654B48[self->currentState], self);

    // Only moving and jumping keep the time spent running.
    state = self->currentState;
    if (self->m_idleTimer > 0.0f && state != BT_MOVE1 && state != BT_MOVE2
        && !(state >= BT_JUMP_LAUNCH && state <= BT_JUMP_LAND)) {
        self->m_idleTimer = 0.0f;
    }

    if (self->m_pCurAnim != nullptr
        && CAnimBlendAssociation_ProcessEvents_004AAEF0(CurrentAnim(self), self->m_pPed, 1, 1, 0) != 0) {
        int32_t animId = self->animIds[self->currentState];
        if (animId == BAT_USE_PADLOCK || animId == BAT_USE_VANDOORS) {
            cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, SOUND_19, self->m_pPed, 1, 1);
        }
    }
}
