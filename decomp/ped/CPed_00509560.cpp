// CPed: taking damage. CPed_TakeDamage works out how much a hit hurts and from which side it came,
// CPed_ReactToHit picks the head explosion, tranquiliser effect or animation that shows it.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AttackAnimMap_t.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/PlayerConfig_t.h"

// Animations of a fall for the body states 27, 2A, 2B and 2F; the last one is not used here.
struct FallAnims {
    int32_t anims[5];
};
MH2_SIZE(FallAnims, 0x14);

extern "C" {
extern CPlayer* g_Player_00789490;
extern BloodSplatConfig_t* g_BloodSplatConfig_0076DFBC;
extern FxManager_t g_FxManager_0076BF38;
extern PlayerConfig_t g_PlayerConfig_0076E608;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];

extern const int32_t g_HitExplosionSwitch_00667520;  // build switch (?), read-only and 0
extern const int32_t g_PlayerMeleeFallSwitch_00667528;     // the same (?): the player's fists kill at once
extern uint8_t g_Unknown_0076F4BC;                           // the player and pedFlags 10 peds are only hurt while set
extern int32_t g_HeadExplodingItems_00699374[10];    // collectable types whose close hits blow a head off
extern float g_HeadExplodeRange_006991C0;            // 10
extern float g_BlockAnimMinBlend_00699338;           // 0.75, how far the blocking animation must be blended in
extern float g_DownedTranqDamage_006991EC;           // 1000
extern float g_QuickAttackDamageScale_0076EA7C;
extern float g_DownedDamageScale_0076EA80;
extern Vec4 g_SeveredHeadVelocity_00699344;          // 0, 3, 0

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x0048BF40 eax(ecx)
BloodSplatConfig_t* BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(BloodSplatConfig_t* self);
// @abi 0x00595D00 void(ecx,s0,s1)
void BloodSplatConfig_t_SetDirection_00595D00(BloodSplatConfig_t* self, uint32_t weaponType, void* attacker);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self);
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CCharacter* self);  // CCharacterPhysics::climbing
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// @abi 0x005272E0 eax(ecx)
int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x00603870 eax(ecx,s0)
int32_t CAmmoWeapon_LimitShotgunDamage_00603870(CAmmoWeapon* self, float* amount);
// @abi 0x00570020 st0(ecx,s0,s1)
float PlayerConfig_t_GetDamageMultiplier_00570020(PlayerConfig_t* self, int32_t ammoCategory, int32_t meleeClass);
// @abi 0x00533880 eax(ecx,s0)
int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force);

// @abi 0x005FE420 eax(ecx)
word_t CShot_IsProjectile_005FE420(CShot* self);
// @abi 0x005FE430 eax(ecx)
int32_t CShot_IsMelee_005FE430(CShot* self);
// @abi 0x005FE450 eax(ecx)
word_t Sub_005FE450(CShot* self);  // shot class 7
// @abi 0x005FE460 eax(ecx)
word_t Sub_005FE460(CShot* self);  // the attack strength this shot was given, 0 for none yet
// @abi 0x005FE470 void(ecx,s0)
void Sub_005FE470(CShot* self, word_t strength);
// @abi 0x005FE480 eax(ecx,s0)
Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out);
// @abi 0x004F73C0 eax(ecx)
int32_t Damage_IsKind1To3_004F73C0(void* self);

// @abi 0x004F7E40 al(s0)
bool CPed_IsWeaponKickAnim_004F7E40(int32_t animId);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x00500F20 eax(ecx,s0,s1,s2)
int32_t CPed_ApplyTranq_00500F20(CPed* self, float duration, int32_t boneId, int32_t weaponType);
// @abi 0x004F8FA0 eax(ecx)
int32_t CPed_CanBeTranqed_004F8FA0(CPed* self);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x00503050 void(ecx,s0,s1,s2)
void CPed_ExplodeHead_00503050(CPed* self, const Vec4* direction, int32_t headNumber, word_t fxArg);
// @abi 0x004F7C50 void(ecx,s0)
void CPed_CreateSeveredHead_004F7C50(CPed* self, const Vec4* velocity);
// @abi 0x005118E0 void(ecx)
void CPed_UpdateLiesForwards_005118E0(CPed* self);
// @abi 0x004F8020 void(ecx,s0)
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
// @abi 0x00500D50 eax(ecx)
int32_t CPed_IsBlockingWithWeapon_00500D50(CPed* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F8AC0 eax(ecx)
int32_t CPed_IsHoldingResponder_004F8AC0(CPed* self);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A00 eax(ecx)
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x00500BD0 void(ecx,s0,s1)
void CPed_EndGrapple_00500BD0(CPed* self, int32_t returnToStand, int32_t changeStateArg);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x004F9F70 void(ecx,s0,s1,s2)
void CPed_ReactToGunHit_004F9F70(CPed* self, CShot* shot, int32_t boneId, int32_t fromFront);
// @abi 0x0051E770 eax(ecx,s0)
int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);

// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x00598110 void(ecx)
void CPlayer_StopScope_00598110(CPlayer* self);
// @abi 0x00414B46 void(ecx,s0)
void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t quick);
// @abi 0x005A5D40 void(ecx,s0,s1,s2)
void CPlayer_DropCarried_005A5D40(CPlayer* self, int32_t quick, int32_t keepBodyAnim, int32_t bodyOnly);
// @abi 0x00598160 al(ecx)
bool CPlayer_CanRepeatAction_00598160(CPlayer* self);

// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x004E23E0 void(ecx,s0)
void CEntity_SetScriptFlag40000_004E23E0(CEntity* self, int32_t set);
// @abi 0x004E2150 eax(ecx)
int32_t CEntity_FindFreeDecalSlot_004E2150(CEntity* self);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);

// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
// @abi 0x004F7750 eax(ecx)
int32_t CPedBodyAnim_t_IsWallExecuteAnim_004F7750(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x0048F250 void(ecx)
void CPedBodyAnim_t_StartStumble_0048F250(CPedBodyAnim_t* self);
// @abi 0x0048F290 void(ecx,s0,s1)
void CPedBodyAnim_t_SetDamage_0048F290(CPedBodyAnim_t* self, int32_t animId, float startTime);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CE50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE90 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallStun_0048CE90(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CEA0 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDamage_0048CEA0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDieDamage_0048CF50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00489CE0 void(ecx,s0)
void CPedBodyAnim_t_SetHoldTimer_00489CE0(CPedBodyAnim_t* self, float seconds);

// @abi 0x00493500 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartDamage_00493500(CPedTorsoAnim_t* self, int32_t anim);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
// @abi 0x00488B20 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(CPedTorsoAnim_t* self);
// @abi 0x004849E0 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack1Quick_004849E0(CPedTorsoAnim_t* self);
// @abi 0x0041DF00 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(CPedTorsoAnim_t* self);
// @abi 0x00484A00 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(CPedTorsoAnim_t* self);
// @abi 0x00484A40 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(CPedTorsoAnim_t* self);
// @abi 0x00484A80 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(CPedTorsoAnim_t* self);
// @abi 0x007CE7D0 al(ecx)
bool CPedTorsoAnim_t_IsAimingOrFiring_007CE7D0(CPedTorsoAnim_t* self);
// @abi 0x004F7950 eax(ecx)
int32_t CPedTorsoAnim_t_IsAimZoomed_004F7950(CPedTorsoAnim_t* self);
// @abi 0x004F7970 eax(ecx)
int32_t CPedTorsoAnim_t_IsFiringZoomed_004F7970(CPedTorsoAnim_t* self);
// @abi 0x00402540 eax(ecx)
int32_t CPedTorsoAnim_t_IsAiming_00402540(CPedTorsoAnim_t* self);

// The tables that turn an attack, the strength of the victim and its health into an animation.
// @abi 0x004EF440 eax(ecx)
AttackAnimMap_t* CPedTypeData_GetAttackAnimMap_004EF440(CPedTypeData* self);
// @abi 0x00512360 eax(ecx,s0)
int32_t AttackAnimMap_t_FindAttackType_00512360(AttackAnimMap_t* self, int32_t animId);
// @abi 0x00512880 al(s0,s1)
uint8_t GetAttackStrength_00512880(const uint8_t* strengths, int32_t attackAnim);
// @abi 0x00512440 eax(s0)
int32_t GetAttackKind_00512440(int32_t attackAnim);
// @abi 0x005124D0 eax(s0)
int32_t GetAttackIndexFromAnim_005124D0(int32_t animId);
// @abi 0x00512570 eax(s0,s1,s2)
int32_t LookupDamageReaction_00512570(int32_t row, int32_t attackIndex, uint32_t meleeClass);
// @abi 0x00512620 eax(s0)
int32_t NextDamageReaction_00512620(int32_t reaction);
// @abi 0x00512640 eax(s0)
int32_t GetHealthBand_00512640(float health);
// @abi 0x005126B0 eax(s0,s1)
word_t Sub_005126B0(word_t healthBand, word_t reaction);  // row of the hit animation table
// @abi 0x005126D0 eax(s0,s1)
word_t Sub_005126D0(word_t healthBand, word_t reaction);  // row of the block animation table
// @abi 0x005126F0 eax(s0,s1)
word_t Sub_005126F0(word_t meleeClass, word_t row);  // block animation
// @abi 0x00512C80 eax(s0,s1)
word_t Sub_00512C80(word_t row, word_t attackType);  // hit animation
// @abi 0x00512CA0 eax(s0,s1)
FallAnims* GetGunFallAnims_00512CA0(FallAnims* out, int32_t variant);

// @abi 0x0042C190 eax(ecx,s0)
void* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
// @abi 0x00420BB0 eax(ecx,s0)
int32_t AIEntity_t_HasEnemy_00420BB0(AIEntity_t* self, int32_t enemyId);
// @abi 0x007B5710 void(ecx,s0,s1,s2,s3,s4)
void cAI_LeaderMemoryManager_t_GetMemoryD8_007B5710(void* self, int32_t leaderId, int32_t enemyId, int32_t* outD8,
                                                    int32_t* outDC, uint8_t* outE0);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x004202B0 void(s0,s1,s2)
void ClampFloat_004202B0(float* value, float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);

// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green,
                               int32_t blue, int32_t alpha, float depth, int32_t type, uint8_t flag,
                               float parameter, float life);

// @abi 0x0057B360 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemAtPos_0057B360(FxManager_t* self, const char* name, const Vec4* position,
                                                     const Matrix* matrix, word_t a4);
// @abi 0x0057B880 void(ecx,s0)
void FxManager_t_DestroyFxSystem_0057B880(FxManager_t* self, FxSystem_t* system);
// @abi 0x0057C810 void(ecx)
void FxSystem_t_PlayAndKill_0057C810(FxSystem_t* self);

int32_t CPed_ReactToHit_00509560(CPed* self, CShot* shot, int32_t boneId, int32_t fromFront);
}

enum {
    kClassPlayer = 0x20F,
    kClassHunter = 0x1F,    // low bits of classFlags
    kClassWeapon = 0x3001,

    kNoAnim = 0x820,

    // CPedBodyAnim_t states
    kBodyDamage = 0x0D,     // (?) SetDamage requests it
    kBodyDead = 0x0E,
    kBodyJumpGlide = 0x14,
    kBodyJumpFirst = 0x16,
    kBodyJumpLast = 0x1A,
    kBodyFallLaunch = 0x27,
    kBodyFallLand = 0x2A,
    kBodyFallStun = 0x2B,
    kBodyFallDamage = 0x2C,
    kBodyFallDie = 0x2D,
    kBodyFallDieDamage = 0x2E,
    kBodyFallLast = 0x2F,
    kBodyWallFirst = 0x31,
    kBodyWallFire = 0x37,

    kTorsoState3 = 3,       // part of aiming (?)
    kPedStateCarry = 0x13,  // (?) the player puts the body down only in this state

    // CPed::pedFlags
    kPedFlag10 = 0x10,        // protected like the player (?)
    kPedFinished = 0x2000,    // the hit that sets it is meant to kill (?)
    kPedGrappling = 0x40000,
    kPedGrappled = 0x80000,

    // CPed::flags308
    kPedHeadless = 1,  // (?) already dead for good; further hits can only blow the head off

    // CPed::events328
    kEventHitMelee = 1,
    kEventHitOther = 2,
    kEventHitHard = 4,

    // CPlayer::playerFlags
    kPlayerCarrying = 0x200000,

    // CWeapon_GetClass
    kWeaponThrown = 2,
    kWeaponGun = 3,
    kWeaponExploder = 4,

    // collectable types
    kItemChainsaw = 0x6E,
    kItemFlareGun = 0x7F,
    kItemNone = 0x8F,

    // bones
    kBoneHead = 0x3E9,
    kBoneHeadB = 0x448,   // counts as the head for explosions but as torso for gun damage
    kBoneLegA1 = 0x3EA,
    kBoneLegA2 = 0x3FB,
    kBoneLegB1 = 0x420,
    kBoneLegB2 = 0x431,
    kBoneArmA1 = 0x3FC,
    kBoneArmA2 = 0x40F,
    kBoneArmB1 = 0x432,
    kBoneArmB2 = 0x445,
    kBoneTorso = 0x415,   // (?) damaged like the torso

    kActType19 = 0x19,
};

static inline Matrix* RootMatrix(CEntity* entity) { return &((Clump_t*)entity->clump)->rootFrame->local; }
static inline const Vec4* Row(const Matrix* matrix, int32_t row) { return (const Vec4*)matrix->m[row]; }
static inline CPed* Attacker(CShot* shot) { return (CPed*)shot->weapon->ped; }
static inline uint8_t& HitStrength(CPed* self) { return AT(uint8_t, self, 0x6A8); }
static inline FxSystem_t*& FlareFx(CPed* self) { return AT(FxSystem_t*, self, 0x454); }

// The health a ped of this type starts with; the original reads it unsigned.
static inline float FullHealth(CTypeData* type) { return (float)(uint32_t)type->hitPoints; }

static void SetAnim(CPed* self, int32_t state, int32_t animId)
{
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, state, animId);
}

static void ChangeState(CPed* self)
{
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

static void PlayDamage(CPed* self, int32_t animId)
{
    CPedBodyAnim_t_SetDamage_0048F290(self->m_pBodyAnim, animId, 0.0f);
}

static void PlayTorsoDamage(CPed* self, int32_t animId)
{
    CPedTorsoAnim_t_StartDamage_00493500(self->m_pTorsoAnim, animId);
}

// Makes the ped fall over with these animations for launch, landing, lying and the last stage.
static void StartFall(CPed* self, int32_t launch, int32_t land, int32_t lie, int32_t last)
{
    SetAnim(self, kBodyFallLaunch, launch);
    SetAnim(self, kBodyFallLand, land);
    SetAnim(self, kBodyFallStun, lie);
    SetAnim(self, kBodyFallLast, last);
    CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kNoAnim);
    ChangeState(self);
}

// Ends every reaction that got as far as an animation.
static int32_t FinishReaction(CPed* self)
{
    CEntityAnim_Update_004033CC(self->entityAnim, self);
    return 1;
}

static int32_t FinishTorsoReaction(CPed* self)
{
    CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
    return FinishReaction(self);
}

// A ped pressed to a wall faces the wrong way for the hit animations.
static void TurnFromWall(CPed* self)
{
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsInWallState_00402B00(body) && body->currentState != kBodyWallFire &&
        body->animIds[body->currentState] != 0x7B4) {
        CPed_TurnBy180_004F8020(self, 1);
    }
}

static int32_t FindReaction(int32_t attack, uint32_t meleeClass)
{
    int32_t kind = GetAttackKind_00512440(attack);
    int32_t index = GetAttackIndexFromAnim_005124D0(attack);
    return LookupDamageReaction_00512570(kind, index, meleeClass);
}

static int32_t FindHitAnim(CPed* self, int32_t reaction, int32_t attackType)
{
    int32_t band = GetHealthBand_00512640(self->health);
    return (int32_t)Sub_00512C80(Sub_005126B0(band, reaction), attackType);
}

// Distance from where the shot came from to a bone.
static float DistanceToBone(CPed* self, CShot* shot, int32_t boneId)
{
    Vec4 origin, delta;
    const Vec4* bone = Row(GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, boneId)), 3);
    Vec3Sub_00415CA0(&delta, bone, CShot_GetOrigin_005FE480(shot, &origin));
    return Vec3_Length_0060DA40(&delta);
}

// Blows the ped's head off when the shot was made for that. itemType is the collectable that fired it.
static void TryExplodeHead(CPed* self, CShot* shot, int32_t boneId, int32_t itemType, void* itemTypeData,
                           bool isProtected)
{
    Vec4 direction;

    if (self->flags308 & kPedHeadless) {
        if (CShot_IsProjectile_005FE420(shot)) {
            CPed_ExplodeHead_00503050(self, CShot_GetOrigin_005FE480(shot, &direction), -1, 1);
        }
        return;
    }
    if (isProtected) {
        return;
    }

    bool explodesHeads = false;
    for (int32_t type : g_HeadExplodingItems_00699374) {
        if (type == itemType) {
            explodesHeads = true;
            break;
        }
    }

    if (explodesHeads && boneId != 0) {
        // These need a hit on the head from near, and a head type that allows it.
        if (!(DistanceToBone(self, shot, boneId) <= g_HeadExplodeRange_006991C0) || boneId != kBoneHead ||
            self->head == nullptr || AT(int32_t, self->head->typeData, 0x190) != 0) {
            return;
        }
        if (!(DistanceToBone(self, shot, kBoneHead) <= g_HeadExplodeRange_006991C0)) {
            return;
        }
        CPed_ExplodeHead_00503050(self, CShot_GetOrigin_005FE480(shot, &direction), -1, 0);
        return;
    }

    if (boneId == kBoneHead) {
        if (itemType == 0x32) {
            CPed_ExplodeHead_00503050(self, CShot_GetOrigin_005FE480(shot, &direction), -1, 0);
            return;
        }
    } else if (boneId != kBoneHeadB) {
        return;
    }

    // Heavy melee weapons crush the head of a ped that is already dead.
    if (itemTypeData != nullptr && AT(int32_t, itemTypeData, 0x5DC) != 0) {
        return;
    }
    switch (itemType) {
    case 0x23:
    case 0x24:
    case 0x72:
    case 0x25:
    case 0x27:
    case 0x7B:
    case 0x73:
        break;
    default:
        return;
    }
    if (!(self->health <= 0.0f)) {
        return;
    }

    const Vec4* root = Row(RootMatrix(self), 3);
    Vec3Sub_00415CA0(&direction, CPed_GetHeadBonePosition_004F9A80(self), root);
    direction.y = -1.5f;
    Vec3Normalise_0041A840(&direction);
    Vec4 source;
    Vec3Sub_00415CA0(&source, CPed_GetHeadBonePosition_004F9A80(self), &direction);

    // Leave a stain on the ground under the head.
    Vec4 above, below;
    Vec4 offset = {0.0f, 0.2f, 0.0f, 0.0f};
    VectorAdd_004308D0(&above, CPed_GetHeadBonePosition_004F9A80(self), &offset);
    offset = {0.0f, 0.2f, 0.0f, 0.0f};
    Vec3Sub_00415CA0(&below, CPed_GetHeadBonePosition_004F9A80(self), &offset);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &above, &below);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 3.4028234663852886e+38f;
    if (ColLine_t_FindClosestHit_004D6410(&line, 0xFFFFFFFE, &hit, &distance)) {
        CDecals_t_Add_005E6190((const Vec4*)&hit.point, nullptr, nullptr, 1.0f, 1.0f, 0.0f, 359.0f, -1, -1, -1, -1,
                               -1.0f, 1, 1, 1.0f, 90.0f);
    }
    CPed_ExplodeHead_00503050(self, &source, -1, 1);
}

// Hit while already lying on the ground, or dying.
static int32_t ReactFallen(CPed* self, CShotTypeData* shotType)
{
    if (self->health <= 0.0f) {
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        int32_t state = body->currentState;
        if (state != kBodyDead && state != kBodyFallDie && state != kBodyFallDieDamage) {
            return 0;
        }
        if ((self->classFlags & 0x1F) == kClassHunter && AT(uint8_t, self, 0x1044) != 0) {
            return 0;
        }
        CPedBodyAnim_t_SetStateFallDieDamage_0048CF50(body, body->m_liesForwards ? 0x691 : 0x692);
        ChangeState(self);
        return 1;
    }

    if (shotType->shotClass == 2) {
        CPed_UpdateLiesForwards_005118E0(self);
        if (!AT(uint8_t, self->m_pBodyAnim, 0x1A5)) {  // already turned round
            CPed_TurnBy180_004F8020(self, 1);
            AT(uint8_t, self->m_pBodyAnim, 0x1A5) = 1;
        }

        CPedBodyAnim_t* body = self->m_pBodyAnim;
        int32_t state = body->currentState;
        bool justLanded = state == kBodyFallLand || (body->m_liesForwards && state == kBodyFallLast) ||
                          (state == kBodyFallStun && body->animIds[kBodyFallStun] != 0x5B4);
        if (!justLanded) {
            CPedBodyAnim_t_SetStateFallDamage_0048CEA0(body, 0x5BC);
            ChangeState(self);
        } else {
            if (body->m_liesForwards) {
                CPedBodyAnim_t_SetStateFallDamage_0048CEA0(body, 0x5BA);
                int32_t landAnim = self->m_pBodyAnim->animIds[kBodyFallLand];
                if (landAnim == 0x5A7 || landAnim == 0x5AB) {
                    CPed_TurnBy180_004F8020(self, 1);
                    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
                }
                self->m_pBodyAnim->m_turnRoundAtEnd = true;
            } else {
                CPedBodyAnim_t_SetStateFallDamage_0048CEA0(body, 0x5BB);
            }
            ChangeState(self);
            CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
        }
        SetAnim(self, kBodyFallStun, 0x5B4);
        self->events328 |= kEventHitHard;
        return 1;
    }

    if (shotType->shotClass == 5) {
        SetAnim(self, kBodyFallDamage, self->m_pBodyAnim->m_liesForwards ? 0x5B8 : 0x5B9);
        CPedBodyAnim_t_SetStateFallDamage_0048CEA0(self->m_pBodyAnim, kNoAnim);
        ChangeState(self);
        if (self->m_pBodyAnim->currentState == kBodyFallDamage) {
            self->m_pTorsoAnim->lockTimer = 0.2f;
            CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->flags |= 4;
        }
    } else {
        SetAnim(self, kBodyFallDamage, self->m_pBodyAnim->m_liesForwards ? 0x5B6 : 0x5B7);
        CPedBodyAnim_t_SetStateFallDamage_0048CEA0(self->m_pBodyAnim, kNoAnim);
        ChangeState(self);
    }
    SetAnim(self, kBodyFallStun, self->m_pBodyAnim->m_liesForwards ? 0x5B0 : 0x5B1);
    CPedBodyAnim_t_SetStateFallStun_0048CE90(self->m_pBodyAnim, kNoAnim);
    return 1;
}

// Whether a hunter is attacked out of the shadow by somebody his group does not hunt at present.
static bool IsAmbushed(CPed* self, CPed* attacker)
{
    if (attacker == nullptr || !CCharacter_IsInShadow_00411EE7(attacker) ||
        (self->classFlags & 0x1F) != kClassHunter || (self->pedFlags & kPedFlag10)) {
        return false;
    }

    void* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, self);
    int32_t leaderId = AT(int32_t, aiEntity, 0xB0);
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    int32_t attackerId = attacker->aiIdentifier;
    if (leader != nullptr && AIEntity_t_HasEnemy_00420BB0(leader, attackerId)) {
        int32_t memoryD8 = 4;
        int32_t memoryDC;
        uint8_t memoryE0;
        cAI_LeaderMemoryManager_t_GetMemoryD8_007B5710(g_AiLeaderMemoryManager_006E6D80, leaderId, attackerId,
                                                       &memoryD8, &memoryDC, &memoryE0);
        if (memoryD8 != 4) {
            return false;
        }
    }
    return true;
}

// Whether the ped holds something it can parry with.
static bool CanParry(CPed* self)
{
    if (self->classFlags != kClassPlayer) {
        return CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0;
    }
    return CPed_IsHoldingMeleeWeapon_004FDFC0(self) || (uint8_t)CPed_IsHoldingResponder_004F8AC0(self) ||
           CPed_IsHoldingItemType6_004F8AA0(self) || CPed_HasFirearm_004F89A0(self);
}

// Hit by a fist or a melee weapon.
static int32_t ReactToMelee(CPed* self, CShot* shot, CShotTypeData* shotType, int32_t fromFront)
{
    CPed* attacker = Attacker(shot);
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    int32_t currentAnim = body->animIds[body->currentState];
    bool ambushed = IsAmbushed(self, attacker);

    if ((currentAnim >= 0x83 && currentAnim <= 0x85) || ambushed) {
        PlayDamage(self, 0x370);
        return 1;
    }

    // From here on the original follows the attacker without a null check.
    bool attackFromWall = attacker->m_pBodyAnim->currentState == kBodyWallFire;
    if (!attackFromWall && shotType->shotClass == 2) {
        return 0;
    }

    if (self->pedFlags & kPedFlag10) {
        PlayDamage(self, 0x36D + RandomIntInRange_0057DBB0(0, 2));
        ChangeState(self);
        return 1;
    }

    TurnFromWall(self);

    CWeapon* weapon = shot->weapon;
    int32_t attackAnim = attacker->m_pTorsoAnim->stateAnim[((CPed*)weapon->ped)->m_pTorsoAnim->m_state];
    int32_t meleeClass = ((CMeleeWeaponTypeData*)weapon->typeData)->meleeClass;
    int32_t attack = attackAnim - meleeClass;  // the attack without the weapon
    int32_t attackType = AttackAnimMap_t_FindAttackType_00512360(
        CPedTypeData_GetAttackAnimMap_004EF440((CPedTypeData*)self->typeData), attackAnim);

    if (Sub_005FE460(shot) == 0) {
        uint8_t strength = GetAttackStrength_00512880((const uint8_t*)shot->typeData->knockdownHit, attack);
        HitStrength(self) = strength;
        Sub_005FE470(shot, strength);
    }
    if (attackType == 4) {
        attackType = fromFront ? 0 : 3;
    }

    if (attackFromWall) {
        FallAnims fall;
        GetGunFallAnims_00512CA0(&fall, fromFront ? 0 : 3);
        StartFall(self, fall.anims[0], fall.anims[1], fall.anims[2], fall.anims[3]);
        return 1;
    }

    if (fromFront && CPed_IsBlockingWithWeapon_00500D50(self) &&
        attacker->m_pBodyAnim->currentState != kBodyWallFire &&
        g_BlockAnimMinBlend_00699338 < ((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim)->blendAmount) {
        if (!CanParry(self)) {
            return 0;
        }

        int32_t ownMeleeClass = 0;
        if (CPed_IsHoldingMeleeWeapon_004FDFC0(self)) {
            CWeaponCollectable* item = (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self);
            ownMeleeClass = ((CMeleeWeaponTypeData*)((CWeapon*)item->primaryShot)->typeData)->meleeClass;
        }

        int32_t reaction = FindReaction(attack, 0);
        if (self->classFlags == kClassPlayer) {
            reaction = NextDamageReaction_00512620(reaction);
        }
        int32_t band = GetHealthBand_00512640(self->health);
        PlayDamage(self, (int32_t)Sub_005126F0(ownMeleeClass, Sub_005126D0(band, reaction)));
        bool quick = CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(attacker->m_pTorsoAnim) != 0;
        PlayTorsoDamage(self, quick ? 0x17A : 0x17F);
        ChangeState(self);
        return FinishTorsoReaction(self);
    }

    if (self->classFlags == kClassPlayer && !CPlayer_CanRepeatAction_00598160((CPlayer*)self) &&
        CPedTorsoAnim_t_IsAimingOrFiring_007CE7D0(self->m_pTorsoAnim)) {
        return 1;
    }

    if (HitStrength(self) != 0) {
        // Knocked over.
        FallAnims fall;
        if (fromFront) {
            GetGunFallAnims_00512CA0(&fall, attackType);
            StartFall(self, fall.anims[0], fall.anims[1], fall.anims[2], fall.anims[3]);
        } else {
            GetGunFallAnims_00512CA0(&fall, 3);
            StartFall(self, fall.anims[0], fall.anims[1], 0x5B2, 0x698);
        }
        return FinishReaction(self);
    }

    if (fromFront) {
        if (shotType->shotClass == 3) {
            PlayDamage(self, 0x299);
        } else {
            int32_t reaction = FindReaction(attack, meleeClass);
            PlayDamage(self, FindHitAnim(self, reaction, attackType));
        }
    } else {
        int32_t reaction = NextDamageReaction_00512620(FindReaction(attack, meleeClass));
        int32_t animId = FindHitAnim(self, reaction, 3);
        bool stumble = self->classFlags == kClassPlayer &&
                       (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) ||
                        CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim));
        PlayDamage(self, animId);
        if (stumble) {
            CPedBodyAnim_t_StartStumble_0048F250(self->m_pBodyAnim);
        }
    }
    ChangeState(self);
    return FinishReaction(self);
}

// Hit by something thrown: the shot type says how likely it is that the ped falls over.
static int32_t ReactToThrown(CPed* self, CShot* shot, int32_t fromFront)
{
    TurnFromWall(self);
    double probability = shot->typeData->knockdownProbability;
    if (RandomFloatInRange_0057DC70(0.0f, 100.0f) < probability) {
        if (fromFront) {
            StartFall(self, 0x57A, 0x5A7, 0x5B3, 0x699);
        } else {
            StartFall(self, 0x57D, 0x5AA, 0x5B2, 0x698);
        }
    } else {
        PlayDamage(self, 0x370);
    }
    ChangeState(self);  // the second time after a fall, as in the original
    self->events328 |= kEventHitHard;
    return FinishReaction(self);
}

// The body part of a gun hit: a ped that stands still plays a full body animation as well.
static void FinishBodyHit(CPed* self, bool standing, bool inWallState, int32_t animId)
{
    if (standing) {
        if (!inWallState) {
            PlayDamage(self, animId);
        }
        ChangeState(self);
    }
}

// A leg hit always plays its body animation, except against a wall.
static void FinishLegHit(CPed* self, bool standing, bool inWallState, int32_t animId)
{
    if (!inWallState) {
        PlayDamage(self, animId);
        CPed_StopTorsoAction_004FE010(self, 1);
        ChangeState(self);
    } else if (standing) {
        ChangeState(self);
    }
}

// Hit by a gun, or anything else that is neither a melee attack nor an explosion.
static int32_t ReactToGun(CPed* self, int32_t boneId, int32_t fromFront, int32_t itemType)
{
    bool torsoDone = false;
    if (self->classFlags == kClassPlayer && !CPlayer_CanRepeatAction_00598160((CPlayer*)self) &&
        CPedTorsoAnim_t_IsAimingOrFiring_007CE7D0(self->m_pTorsoAnim)) {
        return 1;
    }

    if (CPed_HasFirearm_004F89A0(self) &&
        CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) != kItemChainsaw) {
        CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
        if (CPedTorsoAnim_t_IsAimZoomed_004F7950(torso) || CPedTorsoAnim_t_IsFiringZoomed_004F7970(torso)) {
            PlayTorsoDamage(self, CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 0x174 : 0x171);
            torsoDone = true;
        } else if (CPedTorsoAnim_t_IsAiming_00402540(torso) || torso->m_state == kTorsoState3) {
            PlayTorsoDamage(self, CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 0x173 : 0x170);
            torsoDone = true;
        }
    }

    if (self->classFlags == kClassPlayer) {
        if ((uint8_t)CPed_IsCrouching_004F8D70(self)) {
            PlayTorsoDamage(self, CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 0x172 : 0x16F);
        } else {
            PlayTorsoDamage(self, CPed_IsHoldingTwoHandedGun_004F8A00(self) ? 0x173 : 0x16E);
        }
        return FinishTorsoReaction(self);
    }

    bool standing = !CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim);
    bool inWallState = CPedBodyAnim_t_IsInWallState_00402B00(self->m_pBodyAnim) != 0;
    if (itemType == kItemChainsaw) {
        PlayDamage(self, 0x298);
        ChangeState(self);
        if (self->m_pBodyAnim->currentState == kBodyDamage) {
            CPedBodyAnim_t_SetHoldTimer_00489CE0(self->m_pBodyAnim, 0.2f);
            CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->flags |= 4;
        }
        standing = false;
    }

    switch (boneId) {
    case kBoneHead:
        PlayTorsoDamage(self, fromFront ? 0x166 : 0x167);
        FinishBodyHit(self, standing, inWallState, fromFront ? 0x293 : 0x295);
        break;
    case kBoneLegA1:
    case kBoneLegA2:
        FinishLegHit(self, standing, inWallState, 0x296);
        break;
    case kBoneLegB1:
    case kBoneLegB2:
        FinishLegHit(self, standing, inWallState, 0x297);
        break;
    default:
        if (!fromFront) {
            if (!torsoDone) {
                PlayTorsoDamage(self, 0x16C);
            }
            FinishBodyHit(self, standing, inWallState, 0x295);
        } else if (RandomIntInRange_0057DBB0(0, 1) == 0) {
            if (!torsoDone) {
                PlayTorsoDamage(self, 0x168 + RandomIntInRange_0057DBB0(0, 2));
            }
            FinishBodyHit(self, standing, inWallState, 0x293);
        } else {
            if (!torsoDone) {
                PlayTorsoDamage(self, 0x16A + RandomIntInRange_0057DBB0(0, 2));
            }
            FinishBodyHit(self, standing, inWallState, 0x294);
        }
        break;
    }
    return FinishTorsoReaction(self);
}

// Applies the tranquiliser of a shot; true when the ped went down from it.
static bool Tranquilise(CPed* self, CShot* shot, int32_t boneId, int32_t itemType)
{
    return CPed_ApplyTranq_00500F20(self, shot->typeData->tranqTime, boneId, itemType) != 0;
}

// Shows a hit on the ped: blood, an exploding head, a tranquiliser effect, falling over or a flinch.
// Returns 0 when the ped did not react.
// @fn 0x00509560 eax(ecx,s0,s1,s2)
extern "C" int32_t CPed_ReactToHit_00509560(CPed* self, CShot* shot, int32_t boneId, int32_t fromFront)
{
    CShotTypeData* shotType = shot->typeData;
    CPed* attacker = nullptr;
    if (shot->weapon != nullptr) {
        attacker = (CPed*)shot->weapon->ped;
    }

    // A kick with a weapon in hand bleeds like the weapon.
    int32_t decalType = shotType->decalType;
    if (decalType == 0 && attacker != nullptr) {
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(attacker);
        CPedBodyAnim_t* body = attacker->m_pBodyAnim;
        if (item != nullptr && (item->classFlags & kClassWeapon) == kClassWeapon &&
            CPed_IsWeaponKickAnim_004F7E40(body->animIds[body->currentState])) {
            CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)item)->primaryShot;
            if (weapon->shots != nullptr) {
                decalType = weapon->shots[0]->typeData->decalType;
            }
        }
    }
    if (g_BloodSplatConfig_0076DFBC == nullptr) {
        BloodSplatConfig_t* config = (BloodSplatConfig_t*)Mem_Alloc_00580ED0(0xCDBC);
        if (config != nullptr) {
            config = BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(config);
        }
        g_BloodSplatConfig_0076DFBC = config;
    }
    BloodSplatConfig_t_SetDirection_00595D00(g_BloodSplatConfig_0076DFBC, decalType, attacker);

    int32_t oldState = self->m_pBodyAnim->currentState;
    int32_t itemType = kItemNone;
    void* itemTypeData = nullptr;
    if (shot->weapon != nullptr && shot->weapon->collectable != nullptr) {
        itemType = CCollectable_GetType_00526960((CCollectable*)shot->weapon->collectable);
        itemTypeData = ((CCollectable*)shot->weapon->collectable)->typeData;
    }

    if (self->classFlags == kClassPlayer) {
        CPlayer* player = (CPlayer*)self;
        if (IsScopeOverlayActive_00598150()) {
            if (self->tranqHits != 0 || shot->typeData->tranqTime == 0.0f) {
                return 1;
            }
            Tranquilise(self, shot, boneId, itemType);
            CPlayer_StopScope_00598110(player);
        }
        if (player->playerFlags & kPlayerCarrying) {
            if (self->pedState == kPedStateCarry && player->carriedEntity != nullptr) {
                CPlayer_PutDownBody_00414B46(player, 1);
            } else {
                CPlayer_DropCarried_005A5D40(player, 1, 0, 0);
                if (self->tranqHits == 0 && shot->typeData->tranqTime != 0.0f) {
                    Tranquilise(self, shot, boneId, itemType);
                }
                return 1;
            }
        }
    } else if (g_HitExplosionSwitch_00667520 != 0 &&
               CWeapon_GetClass_00603490(shot->weapon) != kWeaponExploder) {
        CPed* shooter = Attacker(shot);
        if (shooter != nullptr && shooter->classFlags == kClassPlayer) {
            return 1;
        }
    }

    bool isProtected = self->classFlags == kClassPlayer || (self->pedFlags & kPedFlag10) != 0;
    TryExplodeHead(self, shot, boneId, itemType, itemTypeData, isProtected);

    if ((self->classFlags != kClassPlayer || itemType != kItemFlareGun) && shot->typeData->tranqTime != 0.0f &&
        self->health > 0.0f) {
        if (Tranquilise(self, shot, boneId, itemType)) {
            return 1;
        }
        // The head counts twice, and so does a ped on the ground.
        if ((boneId == kBoneHead || CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) &&
            Tranquilise(self, shot, boneId, itemType)) {
            return 1;
        }
    }

    if (CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
        return ReactFallen(self, shotType);
    }

    if (oldState != kBodyJumpGlide) {
        int32_t state = self->m_pBodyAnim->currentState;
        if (state >= kBodyJumpFirst && state <= kBodyJumpLast) {
            PlayTorsoDamage(self, 0x16E);
            CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
            return 1;
        }
    }

    if (self->health <= 0.0f) {
        return 0;
    }

    int32_t shotClass = shotType->shotClass;
    if (shotClass == 1 || shotClass == 3 || shotClass == 2) {
        return ReactToMelee(self, shot, shotType, fromFront);
    }

    if (CWeapon_GetClass_00603490(shot->weapon) == kWeaponThrown) {
        CPedBodyAnim_t* playerBody = g_Player_00789490->m_pBodyAnim;
        if (!CPedBodyAnim_t_IsInWallState_00402B00(playerBody) &&
            !(uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerBody)) {
            return ReactToThrown(self, shot, fromFront);
        }
    }
    if (CWeapon_GetClass_00603490(shot->weapon) == kWeaponExploder) {
        return FinishReaction(self);
    }
    return ReactToGun(self, boneId, fromFront, itemType);
}

// What a melee attack does before blocking and the like: a hard attack may be a lucky hit, the
// first quick attack is scaled.
static float GetBaseDamage(CShot* shot, CShotTypeData* shotType, CPed* attacker)
{
    CPedTorsoAnim_t* torso = attacker->m_pTorsoAnim;
    float damage = 0.0f;
    bool lucky = false;

    if (Damage_IsKind1To3_004F73C0(shotType) && CPedTorsoAnim_t_IsMeleeAttackHard_0041DF00(torso)) {
        uint32_t stage;
        if (CPedTorsoAnim_t_IsMeleeAttack1Hard_00484A00(torso)) {
            stage = 0;
        } else if (CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(torso)) {
            stage = 1;
        } else if (CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(torso)) {
            stage = 2;
        } else {
            // Cannot happen after the test above. The original has no value here and uses what is
            // left in the variable's stack slot, which it shares with the shot argument.
            stage = (uint32_t)(uintptr_t)shot;
        }
        // three pairs of luckyHitDamage and luckyHitProbability
        double probability = AT(float, shotType, 0x48u + stage * 8u);
        if (RandomFloatInRange_0057DC70(0.0f, 100.0f) < probability) {
            damage = AT(float, shotType, 0x44u + stage * 8u);
            lucky = true;
        }
    }
    if (!lucky) {
        damage = shotType->damage;
    }
    if (Damage_IsKind1To3_004F73C0(shotType) && CPedTorsoAnim_t_IsMeleeAttack1Quick_004849E0(torso)) {
        damage = g_QuickAttackDamageScale_0076EA7C * damage;
    }
    return damage;
}

// Guns: the damage depends on the bone.
static float ScaleGunDamage(CPed* self, CAmmoWeaponTypeData* gun, int32_t boneId, float damage)
{
    switch (boneId) {
    case kBoneHead:
        if (self->classFlags != kClassPlayer && !(self->pedFlags & kPedFlag10) &&
            !(((CTypeData*)self->typeData)->flags & 0x800000)) {
            int32_t numHeadShots = gun->numHeadShots;
            if (numHeadShots == 0) {
                return damage;
            }
            return (float)((double)(uint32_t)((CTypeData*)self->typeData)->hitPoints / (double)numHeadShots);
        }
        return gun->torsoDamageMultiplier * damage;
    case kBoneTorso:
    case kBoneHeadB:
        return gun->torsoDamageMultiplier * damage;
    case kBoneArmA1:
    case kBoneArmA2:
    case kBoneArmB1:
    case kBoneArmB2:
        return gun->armDamageMultiplier * damage;
    case kBoneLegA1:
    case kBoneLegA2:
    case kBoneLegB1:
    case kBoneLegB2:
        return gun->legDamageMultiplier * damage;
    default:
        return damage;
    }
}

// Burns the flare into the ped: a flare effect on the bone that was hit, replacing an older one.
static void AttachFlare(CPed* self, int32_t boneId)
{
    Matrix* matrix = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, boneId));
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};

    FxSystem_t* old = FlareFx(self);
    if (old != nullptr) {
        for (int32_t i = 0; i < 16; i++) {
            if (self->decals[i] == old) {
                self->decals[i] = nullptr;
                break;
            }
        }
        FxManager_t_DestroyFxSystem_0057B880(&g_FxManager_0076BF38, FlareFx(self));
        FlareFx(self) = nullptr;
    }

    int32_t slot = CEntity_FindFreeDecalSlot_004E2150(self);
    if (slot != -1) {
        FxSystem_t* fx = FxManager_t_CreateFxSystemAtPos_0057B360(&g_FxManager_0076BF38, "flagun", &position, matrix, 0);
        FlareFx(self) = fx;
        if (fx != nullptr) {
            self->decals[slot] = fx;
            FxSystem_t_PlayAndKill_0057C810(FlareFx(self));
        }
    }
}

// Turns the ped to face the hit, or its back to it when it came from behind.
static void FaceHit(CPed* self, const Vec4* direction, int32_t fromFront)
{
    Vec4 axis = {0.0f, 0.0f, 1.0f, 0.0f};
    float cosine = Vec3_Dot_0060D8E0(direction, &axis);
    ClampFloat_004202B0(&cosine, -1.0f, 1.0f);
    float angle = (float)((double)ACos_004226E0(cosine) * 180.0 / 3.1415927410125732);

    axis = {1.0f, 0.0f, 0.0f, 0.0f};
    if (Vec3_Dot_0060D8E0(direction, &axis) < 0.0f) {
        angle = -angle;
    }
    if (!fromFront) {
        angle = (float)((double)angle + 180.0);
    }
    CallThis<void>(VFUNC(self, 0x1C0), self, angle, (int32_t)1);  // SetHeading
}

// A shot hit the ped: works out the damage, lets the ped react, and takes the health off.
// attacker may be null, then the one holding the weapon is meant. Returns 1 when the ped died of
// it or was dead already.
// @fn 0x0050AAD0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPed_TakeDamage_0050AAD0(CPed* self, CShot* shot, int32_t boneId, CPed* attacker)
{
    if (self->flags & 0x100) {
        return 0;
    }

    int32_t state = self->m_pBodyAnim->currentState;
    bool mayReact = state != kBodyFallLaunch && state != kBodyFallLast;

    if (CWeapon_GetClass_00603490(shot->weapon) == kWeaponGun) {
        CEntity_SetScriptFlag40000_004E23E0(self, 1);
    }
    if (self->pedFlags & kPedGrappling) {
        CPed_EndGrapple_00500BD0(self, 1, 0);
    }
    if (self->pedFlags & kPedGrappled) {
        CPed_EndGrapple_00500BD0(self->grapplePartner, 1, 0);
    }
    if (Sub_005FE450(shot) && (self->pedFlags & kPedFlag10)) {
        return 0;
    }

    bool tranquilises = shot->typeData->tranqTime > 0.0f;
    if (self->tranqHits != 0 && !tranquilises && self->classFlags != kClassPlayer &&
        !CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
        CPed_ClearTranqEffect_004F8F50(self);
    }
    if ((self->classFlags == kClassPlayer || (self->pedFlags & kPedFlag10)) && g_Unknown_0076F4BC == 0) {
        return 0;
    }

    if (self->health <= 0.0f) {
        if (!(self->flags308 & kPedHeadless)) {
            CPed_SetPedFlag_004F95C0(self, 0x4000000, 0);
            CPed_LeaveWallCover_00505360(self, 0, 0);
            CPed_ReactToHit_00509560(self, shot, boneId, 0);
        }
        return 1;
    }

    if (CWeapon_GetClass_00603490(shot->weapon) != kWeaponGun || tranquilises) {
        CPed_LeaveWallCover_00505360(self, self->classFlags != kClassPlayer, 1);
    }
    self->lastAttacker = attacker != nullptr ? attacker : shot->weapon->ped;

    // The damage before anything about the victim counts.
    CTypeData* ownType = (CTypeData*)self->typeData;
    CShotTypeData* shotType = shot->typeData;
    CPed* shooter = Attacker(shot);
    bool finished = false;
    float damage;
    if (self->classFlags == kClassPlayer || (self->pedFlags & kPedFlag10) || (self->flags308 & kPedHeadless)) {
        damage = shotType->playerDamage;
        if (self->classFlags == kClassPlayer) {
            uint32_t bits;
            memcpy(&bits, &damage, sizeof(bits));
            aAI_EntityInterface_NullStub_ret4_004670B0(bits);  // empty in this build
        }
    } else if (shooter != nullptr) {
        damage = GetBaseDamage(shot, shotType, shooter);
    } else {
        damage = shotType->damage;
    }

    // Where it came from, level and with length 1.
    Vec4 toSource, scratch;
    const Vec4* source;
    CEntity* lastAttacker = (CEntity*)self->lastAttacker;
    if (lastAttacker != nullptr) {
        source = Vec3Sub_00415CA0(&scratch, Row(RootMatrix(lastAttacker), 3), Row(RootMatrix(self), 3));
    } else {
        CEntity* projectile = nullptr;
        if (Sub_005FE450(shot)) {
            projectile = AT(CEntity*, shot, 0x28);
        }
        if (projectile != nullptr) {
            source = Vec3Negate_0043E9D0(&scratch, &AT(Vec4, projectile->physics, 0x2C));  // against its velocity
        } else {
            const Vec4* root = Row(RootMatrix(self), 3);
            source = Vec3Sub_00415CA0(&toSource, CShot_GetOrigin_005FE480(shot, &scratch), root);
        }
    }
    Vec4 direction = *source;
    direction.y = 0.0f;
    float distance = Vec3_Length_0060DA40(&direction);
    if (distance > 0.0f) {
        Vec3Normalise_0041A840(&direction);
    }

    // A ped pressed to a wall has its back to the front.
    float facing = Vec3_Dot_0060D8E0(Row(RootMatrix(self), 2), &direction);
    state = self->m_pBodyAnim->currentState;
    bool backToWall = state >= kBodyWallFirst && state < kBodyWallFire;
    int32_t fromFront = backToWall ? facing < 0.0f : facing > 0.0f;

    int32_t oldRequestedState = self->m_pBodyAnim->requestedState;

    if (CWeapon_GetClass_00603490(shot->weapon) == kWeaponGun) {
        CWeapon* weapon = shot->weapon;
        damage = ScaleGunDamage(self, (CAmmoWeaponTypeData*)weapon->typeData, boneId, damage);
        if (self->classFlags == kClassPlayer && weapon->collectable != nullptr &&
            CCollectable_IsShotgun_00526B20((CCollectable*)weapon->collectable)) {
            CAmmoWeapon_LimitShotgunDamage_00603870((CAmmoWeapon*)weapon, &damage);
            if (damage < 9.999999747378752e-05) {
                return 0;
            }
        }
        if (self->tranqHits != 0 && !tranquilises && CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
            damage = FullHealth(ownType);
        }
    } else if (CWeaponData_t_IsMeleeType_007AEAE0(shot->weapon)) {
        CWeapon* weapon = shot->weapon;
        CPed* holder = (CPed*)weapon->ped;
        CPedBodyAnim_t* holderBody = holder->m_pBodyAnim;
        CPedTorsoAnim_t* holderTorso = holder->m_pTorsoAnim;
        CMeleeWeaponTypeData* melee = (CMeleeWeaponTypeData*)weapon->typeData;

        if (CPed_IsBlockingWithWeapon_00500D50(self)) {
            bool quick = CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(holderTorso) != 0;
            damage = (quick ? melee->blockDamage.x : melee->blockDamage.y) * damage;

            int32_t meleeClass = melee->meleeClass;
            CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
            int32_t category = 0;
            if (item != nullptr && (item->classFlags & kClassWeapon) == kClassWeapon) {
                category = CWeaponCollectable_GetAmmoCategory_005272E0((CWeaponCollectable*)item);
                if (category == 5) {
                    category = 0;
                }
            }
            damage = (float)((double)PlayerConfig_t_GetDamageMultiplier_00570020(&g_PlayerConfig_0076E608, category,
                                                                                meleeClass) * damage);
        }

        if (self->classFlags != kClassPlayer && CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim) &&
            shot->typeData->shotClass == 2) {
            if (self->tranqHits != 0) {
                damage = g_DownedTranqDamage_006991EC;
            } else if (!(self->pedFlags & kPedFinished)) {
                uint32_t& downedHits = AT(uint32_t, self, 0xF00);
                downedHits += 1;
                damage = g_DownedDamageScale_0076EA80 * damage;
                if (downedHits >= (uint32_t)((CPedTypeData*)self->typeData)->downedHitMax) {
                    self->scale314 = 0.0f;  // the time left on the ground
                    return 0;
                }
            }
        }

        if (CPedBodyAnim_t_IsWallExecuteAnim_004F7750(holderBody)) {
            int32_t itemType =
                CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->lastAttacker));
            switch (itemType) {
            case kItemChainsaw:
            case 0x89:
            case 0x25:
            case 0x1B:
            case 0x7B:
            case 0x72:
                damage = FullHealth(ownType);
                CPed_SetPedFlag_004F95C0(self, kPedFinished, 1);
                CPed_CreateSeveredHead_004F7C50(self, &g_SeveredHeadVelocity_00699344);
                break;
            default: {
                CWeaponCollectable* item =
                    (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->lastAttacker);
                CShot* wallShot = ((CWeapon*)item->primaryShot)->shots[1];
                CPed* wallShooter = Attacker(wallShot);
                if (wallShooter->classFlags == kClassPlayer) {
                    damage = ((CPlayerTypeData*)wallShooter->typeData)->wallAttackDamageMultiplier *
                             wallShot->typeData->damage;
                } else {
                    damage = wallShot->typeData->damage + wallShot->typeData->damage;
                }
                break;
            }
            }
            finished = true;
        }

        CPed* last = (CPed*)self->lastAttacker;
        if (last != nullptr && last->classFlags == kClassPlayer && g_PlayerMeleeFallSwitch_00667528 != 0 &&
            melee->meleeClass == 0) {
            damage = FullHealth(ownType);
            CPed_SetPedFlag_004F95C0(self, kPedFinished, 1);
        }
    } else if (CWeapon_GetClass_00603490(shot->weapon) == kWeaponExploder) {
        // Full damage up to half the radius, then falling to nothing at its edge.
        float part = FloatMin_00489140(1.0f, distance / shot->typeData->size);
        float scale = part < 0.5f ? 1.0f : (float)((1.0 - part) * 2.0);
        damage = scale * damage;
    }

    bool turnToHit = false;
    word_t climbing = Sub_004F6300(self);
    if (damage > 0.0f) {
        if (finished) {
            self->events328 |= kEventHitHard;
        } else if (Damage_IsKind1To3_004F73C0(shotType)) {
            self->events328 |= kEventHitMelee;
        } else {
            self->events328 |= kEventHitOther;
        }
    }

    if (mayReact && !CPed_ReactToHit_00509560(self, shot, boneId, fromFront)) {
        ChangeState(self);
        return 0;
    }

    // Whatever the ped was doing ends here.
    if (!CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    }
    CPed_EndMatrixBlend_004FF260(self, 1);
    CUseable* useable = (CUseable*)self->useable;
    if (useable != nullptr && useable->user == self) {
        CUseable_TryAbortUse_00533880(useable, 1);
    }

    if (fromFront && self->classFlags != kClassPlayer &&
        (CWeaponData_t_IsMeleeType_007AEAE0(shot->weapon) ||
         CWeapon_GetClass_00603490(shot->weapon) == kWeaponThrown)) {
        int32_t requested = self->m_pBodyAnim->requestedState;
        if (requested == kBodyDamage || requested == kBodyFallLaunch) {
            turnToHit = true;
        }
    }

    if ((self->classFlags & 0x1F) == kClassHunter && shot->weapon->collectable != nullptr &&
        CCollectable_GetType_00526960((CCollectable*)shot->weapon->collectable) == kItemFlareGun &&
        shotType->shotClass != 3) {
        AttachFlare(self, boneId);
    }

    // The last hit, or any hit from behind on a ped busy with act 19.
    bool surprised = shot->typeData->shotClass == 1 && !fromFront &&
                     CAutoPed_HasActiveAct_0051E770((CAutoPed*)self, kActType19);
    if (surprised || (double)self->health - damage <= 0.0) {
        if (surprised && (self->pedFlags & kPedFinished)) {
            damage = self->health;
        }
        CPed_ReactToGunHit_004F9F70(self, shot, boneId, fromFront);

        int32_t wallExecution = 0;
        CPed* last = (CPed*)self->lastAttacker;
        if (last != nullptr) {
            wallExecution = CPedBodyAnim_t_IsWallExecuteAnim_004F7750(last->m_pBodyAnim);
        }
        if ((shot->typeData->shotClass == 1 || wallExecution) && !(self->pedFlags & kPedFinished) &&
            CPed_CanBeTranqed_004F8FA0(self)) {
            // Survives this one, but only just.
            CPed_SetPedFlag_004F95C0(self, kPedFinished, 1);
            float health = (float)((double)RandomFloatInRange_0057DC70(6.0f, 14.0f) + damage);
            CEntity_SetHealth_004E1D20(self, health);
        }
    }

    if ((self->m_pBodyAnim->requestedState == kBodyFallLaunch && climbing == 0 && self->tranqHits == 0) || turnToHit) {
        FaceHit(self, &direction, fromFront);
    }

    bool isMelee = CShot_IsMelee_005FE430(shot) != 0;
    if (CallThis<int32_t>(VFUNC(self, 0x54), self, damage, shotType->damageClass, self->lastAttacker, isMelee)) {
        return 1;
    }
    // Not dead: back to the state from before the hit.
    CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, oldRequestedState, kNoAnim);
    return 0;
}
