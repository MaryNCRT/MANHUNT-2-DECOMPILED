// Weapons as items: reading a weapon type's class from the settings, the constructors of the
// collectable and of the weapon item's type data, picking an item up, deciding whether an attack
// may start, starting it, the arrows and bolts that stay stuck in what they hit, and the weapon's
// lights while it is held.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"
#include "mh2/classes/cDMAudio.h"

struct CategoryColour {
    int32_t id;  // (?)
    const char* name;
    float r, g, b, a;
};
MH2_SIZE(CategoryColour, 0x18);

// Where a piece of debris came from.
struct DebrisSource {
    bool isWeapon;
    bool ownerIsPlayer;
    bool flag2;
    uint8_t unk_3;
    int32_t soundEntityId;
};
MH2_SIZE(DebrisSource, 8);

extern "C" {
extern uint8_t vt_CWeaponCollectableTypeData_0065E774[];
extern uint8_t vt_CCollectable_00660C4C[];

extern CIniFileHandler g_IniFileHandler_006ECD10;
extern FxManager_t g_FxManager_0076BF38;
extern cAI_SoundManager_t g_AiSoundManager_006E4B28;
extern CategoryColour g_CategoryColours_0069DFB8[];
extern int32_t g_GameState_006D3834;
extern int32_t g_Unknown_0075CF48;       // slot class of the item picked up while type 0x10 was held (?)
extern bool g_FirstShotExact_00797F84;   // the next shotgun blast's first pellet gets no spread
extern int32_t g_LightsChanged_00788BE0;
extern float g_FrameTime_006ECE68;  // seconds

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x004AE020 eax(ecx)
void* Quat_t_SetIdentity_004AE020(void* self);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005BB600 eax(ecx,s0)
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005BC110 eax(ecx)
void* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BB830 eax(ecx,s0)
word_t Hierarchy_t_GetBoneKey_005BB830(Hierarchy_t* self, word_t bone);
// @abi 0x00432931 eax(s0,s1,s2:b)
CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAll);
// @abi 0x005C3BE0 eax(s0)
StreamedLevelSector* GetWorldSectorData_005C3BE0(int32_t sector);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);

// @abi 0x0057B360 eax(ecx,s0,s1,s2,s3)
word_t FxManager_t_CreateFxSystemAtPos_0057B360(
    FxManager_t* self, const char* name, const Vec4* position, const Matrix* parent, word_t a4);
// @abi 0x0057D410 void(ecx)
void FxSystem_t_CopyParentMatrix_0057D410(FxSystem_t* self);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x005FC110 eax(ecx,s0,s1,s2,s3,s4,s5)
LightCone_t* LightCone_t_LightCone_t_005FC110(LightCone_t* self, CEntity* entity, Matrix* matrix, const char* name,
    float length, float angle, const Matrix* localMatrix);
// @abi 0x005FC3A0 void(ecx)
void LightCone_t_Dtor_005FC3A0(LightCone_t* self);

// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(CDebris_t* self, int32_t type, const DebrisSource* source, Clump_t* clump,
    const Vec4* position, const Matrix* matrix, const Vec4* velocity, const Vec4* spin, float radius, float a8, float a9,
    float restTime, float a11, void* a12, bool visible);
// @abi 0x005ED590 void(ecx,s0,s1,s2,s3)
void CDebris_t_AttachToMatrix_005ED590(
    CDebris_t* self, void* owner, void* entity, const Vec4* position, const Vec4* target);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);

// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float a3);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(
    cAI_SoundManager_t* self, int32_t sound, CEntity* source, int32_t tag, int32_t updatePlayerVolume);
// @abi 0x00429F10 void(ecx,s0,s1)
void cAI_SoundManager_t_AddPositionSound_00429F10(cAI_SoundManager_t* self, int32_t sound, const Vec4* position);
// @abi 0x007B3CA0 void(s0)
void cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(CEntity* entity);

// @abi 0x004E05F0 eax(ecx,s0)
CCollectableTypeData* CCollectableTypeData_Constructor_004E05F0(CCollectableTypeData* self, word_t classId);
// @abi 0x004ED1E0 eax(ecx,s0)
void* COddEntity_Constructor_004ED1E0(COddEntity* self, word_t typeData);
// @abi 0x004ED230 void(ecx)
void COddEntity_EnsureEffect_004ED230(COddEntity* self);
// @abi 0x00434B3C eax(ecx)
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
// @abi 0x004E7940 eax(ecx,s0)
StreamedLevelSector* CEntity_LeaveSector_004E7940(CEntity* self, int32_t removeFromGrid);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0054D370 void(s0)
void Map_RemoveMarker_0054D370(const CEntity* entity);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526970 eax(ecx)
word_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x005270B0 eax(ecx)
Matrix* CCollectable_GetAttachMatrix_005270B0(CCollectable* self);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x005271F0 void(ecx)
void CCollectable_EnableLightCone_005271F0(CCollectable* self);
// @abi 0x00527200 void(ecx)
void CCollectable_DisableLightCone_00527200(CCollectable* self);
// @abi 0x00527210 eax(ecx)
int32_t CCollectable_IsLightConeEnabled_00527210(CCollectable* self);
// @abi 0x00528830 void(ecx)
void CCollectable_UpdateAttachToHand_00528830(CCollectable* self);

// @abi 0x00572510 eax(ecx,s0)
int32_t CInventory_AddItem_00572510(CInventory* self, CCollectable* item);
// @abi 0x0054C0B0 void(s0:b)
void WeaponSwap_SetActive_0054C0B0(uint8_t active);
// @abi 0x0054C0F0 void(s0,s1)
void WeaponSwap_SetWeapons_0054C0F0(word_t heldType, word_t foundType);
// @abi 0x0054C130 void(s0)
void WeaponSwap_SetSlot_0054C130(word_t slot);
// @abi 0x0054C1B0 void(s0)
void Inventory_SetSlotQuiet_0054C1B0(word_t slot);
// @abi 0x0054C1E0 void(s0)
void Inventory_ShowWeaponName_0054C1E0(int32_t collectableType);
// @abi 0x0054C210 void()
void Inventory_MarkChanged_0054C210();
// @abi 0x00599CB0 al(eax)
bool IsGunWithAmmo_00599CB0(CWeaponCollectable* item);

// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00603530 void(ecx,s0)
void CWeapon_SetPosition_00603530(CWeapon* self, const Vec4* position);
// @abi 0x004A6310 eax(ecx)
int32_t CAmmoWeapon_IsOutOfAmmo_004A6310(CAmmoWeapon* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004F88E0 eax(ecx)
int32_t CPed_CanChangeWeapon_004F88E0(CPed* self);
// @abi 0x004A5C30 void(ecx)
void CPedSpace_GatherNearbyEntities_004A5C30(CPedSpace* self);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x004F9490 void(ecx,s0:b)
void CPed_NoteWeaponFlag_004F9490(CPed* self, uint8_t isSet);
// @abi 0x00599640 void(ecx)
void CPlayer_UpdateHolsterStraps_00599640(CPlayer* self);
// @abi 0x005983D0 void(ecx,s0,s1,s2)
void CPlayer_StartRecoil_005983D0(CPlayer* self, const Vec2* kick, float duration, int32_t a3);
// @abi 0x00515B80 st0()
float GetPlayerBodyBoneHeight_00515B80();

// @abi 0x00402900 eax(ecx)
int32_t CPedBodyAnim_t_IsFiring_00402900(CPedBodyAnim_t* self);
// @abi 0x004F75C0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireInProgress_004F75C0(CPedBodyAnim_t* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
// @abi 0x004F7910 eax(ecx)
int32_t CPedTorsoAnim_t_IsWallSquashEndMelee_004F7910(CPedTorsoAnim_t* self);
// @abi 0x004F78C0 eax(ecx)
int32_t CPedTorsoAnim_t_IsHolding_004F78C0(CPedTorsoAnim_t* self);
// @abi 0x00402540 eax(ecx)
int32_t CPedTorsoAnim_t_IsAiming_00402540(CPedTorsoAnim_t* self);
// @abi 0x00484A60 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(CPedTorsoAnim_t* self);
// @abi 0x007CE9F0 eax(ecx,s0,s1)
int32_t CPedTorsoAnim_t_StartWallTap_007CE9F0(CPedTorsoAnim_t* self, int32_t crouching, int32_t obstructed);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
// Only the low byte of the input is used.
// @abi 0x004938E0 eax(ecx,s0:b)
int32_t CPedTorsoAnim_t_HandleMeleeInput_004938E0(CPedTorsoAnim_t* self, uint8_t input);
// @abi 0x00491AD0 eax(ecx)
int32_t CPedTorsoAnim_t_StartAim_00491AD0(CPedTorsoAnim_t* self);
// @abi 0x00491B70 eax(ecx)
int32_t CPedTorsoAnim_t_StartAimAlternate_00491B70(CPedTorsoAnim_t* self);
// @abi 0x00493F90 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartFire_00493F90(CPedTorsoAnim_t* self, int32_t zoomed);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
}

static const uint32_t kClass_Player = 0x20F;   // CEntity::classFlags
static const uint32_t kClass_Weapon = 0x3001;  // CEntity::classFlags
static const float kFloatMax = 3.4028234663852886e+38f;
static const float kFloatMin = 1.1754943508222875e-38f;  // the smallest normal float

enum WeaponClass { kWeapon_Melee, kWeapon_MeleeKick, kWeapon_Throwing, kWeapon_Ammo, kWeapon_Exploder };
enum AttackMode { kAttack_None, kAttack_Fire, kAttack_Alternate };

// CWeapon vtable
enum {
    kWeapon_Fire = 0x08,
    kWeapon_AlternateFire = 0x0C,
    kWeapon_GetMuzzlePosition = 0x14,
    kWeapon_CanFire = 0x24,  // (?)
};

enum { kTorso_Attack1 = 6, kTorso_Attack2 = 7, kTorso_Attack3 = 8 };  // CPedTorsoAnim_t::m_state
enum { kBody_WallFire = 0x37 };                                      // CPedBodyAnim_t::currentState (?)
enum { kDebris_Arrow = 0xB };

// The frame's world matrix, brought up to date first.
static Matrix* WorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// Reads one line of a weapon type's settings: its class, its two shot types and the name of its
// special animation. Returns false when the keyword is none of these.
// @fn 0x004F00D0 al(ecx,s0)
extern "C" bool CWeaponTypeData_ParseField_004F00D0(CWeaponTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "CLASS")) {
        String_t value;
        String_t_String_t_005FDA60(&value);
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &value);
        if (String_t_Equals_005FDA80(&value, "WC_MELEE")) {
            self->weaponClass = kWeapon_Melee;
        } else if (String_t_Equals_005FDA80(&value, "WC_MELEE_KICK")) {
            self->weaponClass = kWeapon_MeleeKick;
        } else if (String_t_Equals_005FDA80(&value, "WC_THROWING")) {
            self->weaponClass = kWeapon_Throwing;
        } else if (String_t_Equals_005FDA80(&value, "WC_AMMO")) {
            self->weaponClass = kWeapon_Ammo;
        } else if (String_t_Equals_005FDA80(&value, "WC_EXPLODER")) {
            self->weaponClass = kWeapon_Exploder;
        } else {
            char message[80];  // built but never shown
            sprintf(message, "Unrecognised weapon class %s", value.text);
        }
        String_t_Dtor_005FDB40(&value);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHOT_TYPE_1")) {
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &self->shotType1);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHOT_TYPE_2")) {
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &self->shotType2);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MODEL_SPECIAL_WEAPON_ANIM")) {
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &self->modelSpecialWeaponAnim);
        return true;
    }
    return false;
}

static void ConstructStrings(void* strings, int count)
{
    for (int i = 0; i < count; i++) {
        String_t_String_t_005FDA60((String_t*)strings + i);
    }
}

// @fn 0x004F5DC0 eax(ecx,s0)
extern "C" CWeaponCollectableTypeData* CWeaponCollectableTypeData_Ctor_004F5DC0(
    CWeaponCollectableTypeData* self, word_t classId)
{
    CCollectableTypeData_Constructor_004E05F0(self, classId);
    AT(void*, self, 0) = vt_CWeaponCollectableTypeData_0065E774;
    ConstructStrings(&self->weapon, 1);
    ConstructStrings(&self->kickWeapon, 1);
    ConstructStrings(&self->obstructWeapon, 1);
    ConstructStrings(&self->torchModel, 1);
    self->torchClump = nullptr;
    ConstructStrings(&AT(String_t, self, 0x330), 1);
    ConstructStrings(self->executeModel, 4);
    ConstructStrings(self->executeModelAnim, 4);
    ConstructStrings(self->executeTvp, 4);
    ConstructStrings(self->executeHeadSwapModel, 4);

    self->brokenCollectable = 0x8F;
    self->executeDamage = 1000.0f;
    self->shellNumber = 0;
    self->shellEjectPositions = nullptr;
    self->shellEjectDelayFire = -1.0f;
    self->shellsFired = 0;
    self->shellEjectDelayReload = -1.0f;
    self->shellRandDelay = 0.0f;
    self->shellVelocity.x = 0.0f;
    self->shellVelocity.y = 1.0f;
    self->shellVelocity.z = 0.0f;
    AT(float, self, 0x578) = 0.0f;
    AT(float, self, 0x58C) = 0.0f;
    self->shellSpin.z = 0.0f;
    self->shellSpin.y = 0.0f;
    self->shellSpin.x = 0.0f;
    ConstructStrings(&self->shellModel, 1);
    self->shellClump = nullptr;
    ConstructStrings(&self->flashModel, 1);
    self->flashClump = nullptr;
    AT(float, self, 0x5B8) = 0.0f;
    self->flashPos.z = 0.0f;
    self->flashPos.y = 0.0f;
    self->flashPos.x = 0.0f;
    self->obstructPoint.x = -0.1f;
    self->obstructPoint.y = 0.45f;
    self->obstructPoint.z = 0.9f;
    AT(float, self, 0x5C8) = 0.0f;
    AT(float, self, 0x5D8) = 0.0f;
    self->obstructPointZoom.z = 0.0f;
    self->obstructPointZoom.y = 0.0f;
    self->obstructPointZoom.x = 0.0f;
    self->headChopCorpse = 0;
    ConstructStrings(&self->flareShotFx, 1);
    ConstructStrings(&self->flareBurnFx, 1);
    self->fireSpeed = 1.0f;
    self->fireDelay = 0.0f;
    ConstructStrings(&self->goreEffectExec1Model, 1);
    ConstructStrings(&self->goreEffectExec2Model, 1);
    ConstructStrings(&self->goreEffectExec3Model, 1);
    self->destructAfterNumUses = -1;
    ConstructStrings(&self->destructEffect, 1);
    ConstructStrings(&self->destructSound, 1);
    self->shellPosCount = 0;
    self->numExecutions = 0;
    self->parseCounter668 = 0;

    for (int i = 0; i < 4; i++) {
        self->executeClumps[i] = nullptr;
        self->executeHunterWeaponDropTime[i] = 0.0f;
        self->executeBone[i] = 0;
        self->executePlayerWeaponDestroyTime[i] = 0.0f;
        self->executeNumTvps[i] = 0;
        self->executeStartTime[i] = 0.0f;
        AT(int32_t, &self->executeHeadExplodeType[i], 0) = -1;  // an integer, whatever the header says
        self->executeHeadSeverTime[i] = -1.0f;
        self->executeHeadExplodeTime[i] = -1.0f;
        self->executeHeadSwapTime[i] = 0.0f;
        self->executeDiePoseRotation[i] = 0.0f;
        self->executeDiePoseFacesDown[i] = 0;
        self->executeFaceExpressionTime[i] = -1.0f;
        for (int j = 0; j < 8; j++) {
            self->executeShot[i * 8 + j] = kFloatMax;
        }
        for (int j = 0; j < 5; j++) {
            AT(float, self, 0x4FC + i * 0x14 + j * 4) = kFloatMax;
        }
    }
    return self;
}

// Whether the owner may attack with this weapon now. It also starts the attack's animation: a
// swing, a shot, or a tap against the wall when something is in the way.
// @fn 0x005276A0 eax(ecx,s0,s1:b,s2:b)
extern "C" int32_t CWeaponCollectable_CanAttack_005276A0(
    CWeaponCollectable* self, int32_t attackMode, uint8_t obstructed, uint8_t a3)
{
    CPed* ped = (CPed*)self->owner;
    CPedBodyAnim_t* body = ped->m_pBodyAnim;
    CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
    const int32_t bodyState = body->currentState;
    const int32_t torsoState = torso->m_state;
    const int32_t previousTorsoState = torso->previousState;

    if (!self->primaryShot) {
        return 0;
    }

    if (bodyState >= 0x31 && bodyState < kBody_WallFire && body->requestedState != kBody_WallFire) {
        // against a wall
        if (CPedTorsoAnim_t_IsWallSquashEndMelee_004F7910(torso)) {
            CallThis<void>(VFUNC(ped, 0x1BC), ped);
            return 0;
        }
        if (bodyState == 0x31) {
            return 0;
        }
        if (!CPedTorsoAnim_t_IsHolding_004F78C0(torso) && torsoState != 0 && torsoState != 0xB) {
            return 0;
        }
        if (!CallThis<int32_t>(VFUNC(ped, 0x1D8), ped, (int32_t)0, (int32_t)1)) {
            return 0;
        }
        if (ped->classFlags == kClass_Player && ped->inputs[8] != 0) {
            return 0;
        }
        const uint8_t crouching = (uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(ped->m_pBodyAnim);
        CPedTorsoAnim_t_StartWallTap_007CE9F0(torso, crouching, 0);
        CPedTorsoAnim_t_AdvanceState_004930C0(torso, 0);
        return 0;
    }

    if (bodyState != kBody_WallFire && (ped->pedFlags & 0x1000000) && ped->pedState != 5
        && !IsCrawlingAfterDive_00515260(ped) && !a3) {
        const bool firingWhileHolding =
            (previousTorsoState == kTorso_Attack1 || previousTorsoState == kTorso_Attack2
                || previousTorsoState == kTorso_Attack3)
            && CPedTorsoAnim_t_IsHolding_004F78C0(torso) && CPedBodyAnim_t_IsFiring_00402900(body);
        if (ped->classFlags == kClass_Player) {
            if (GetPedHeldObject_004E8A10(ped) || firingWhileHolding) {
                return 0;
            }
        }
        if ((ped->pedFlags & 0x2000000) || (ped->flags308 & 4)) {
            return 0;
        }
        if (!CallThis<int32_t>(VFUNC(ped, 0x1D8), ped, (int32_t)0, (int32_t)1)) {
            return 0;
        }
        CPedTorsoAnim_t_StartWallTap_007CE9F0(torso, 0, 1);
        CPedTorsoAnim_t_AdvanceState_004930C0(torso, 0);
        return 0;
    }

    CWeapon* weapon = (CWeapon*)self->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) == kWeapon_Melee || CWeapon_GetClass_00603490(weapon) == kWeapon_MeleeKick) {
        if (a3) {
            return 0;
        }
        if (ped->classFlags == kClass_Player && ped->pedState == 0x13 && ((CPlayer*)ped)->carriedEntity) {
            return 0;
        }
        if (bodyState == kBody_WallFire) {
            return 0;
        }
        if (!CPedTorsoAnim_t_HandleMeleeInput_004938E0(ped->m_pTorsoAnim, attackMode)) {
            return 0;
        }
        CPed_SetCombatStanceTimer_00503280(ped, 1);
        return 1;
    }

    if ((uint8_t)attackMode != kAttack_Fire) {
        return 0;
    }
    if (obstructed) {
        CPedTorsoAnim_t_StartWallTap_007CE9F0(torso, 0, 1);
        CPedTorsoAnim_t_AdvanceState_004930C0(torso, 0);
        return 0;
    }

    const int32_t zoomed = (ped->pedFlags & 0x200) == 0x200;
    if (!CallThis<int32_t>(VFUNC(self->primaryShot, kWeapon_CanFire), self->primaryShot)) {
        if (((CPed*)self->owner)->classFlags == kClass_Player
            && CWeapon_GetClass_00603490((CWeapon*)self->primaryShot) == kWeapon_Ammo
            && CAmmoWeapon_IsOutOfAmmo_004A6310((CAmmoWeapon*)self->primaryShot)) {
            // aim only; UpdateAttachToHand plays the empty click
            self->collectableFlags |= 0x20;
            if (!CPedTorsoAnim_t_IsAiming_00402540(torso)) {
                if (zoomed) {
                    CPedTorsoAnim_t_StartAimAlternate_00491B70(torso);
                } else {
                    CPedTorsoAnim_t_StartAim_00491AD0(torso);
                }
                CPedTorsoAnim_t_AdvanceState_004930C0(torso, 0);
            }
            CPed_SetCombatStanceTimer_00503280(ped, 1);
            return 0;
        }
        if (torsoState != 0x12 && torsoState != 0x13) {
            return 0;
        }
    }

    if (torsoState == 3 || CPedBodyAnim_t_IsWallFireInProgress_004F75C0(body)) {
        // already firing: go on once the animation has passed the weapon's cycle time
        if (CWeapon_GetClass_00603490((CWeapon*)self->primaryShot) == kWeapon_Ammo) {
            CAmmoWeaponTypeData* weaponType = (CAmmoWeaponTypeData*)((CWeapon*)self->primaryShot)->typeData;
            if (0.0f < weaponType->fireCycleTime) {
                CAnimBlendAssociation* anim = (CAnimBlendAssociation*)torso->m_pCurAnim;
                if (anim && weaponType->fireCycleTime < anim->currentTime) {
                    CPedTorsoAnim_t_StartFire_00493F90(torso, zoomed);
                    self->attackMode = kAttack_Fire;
                }
            }
        }
        return 1;
    }

    if (zoomed) {
        CPedTorsoAnim_t_StartAimAlternate_00491B70(torso);
        CPedTorsoAnim_t_StartFire_00493F90(torso, 1);
        if (body->currentState == kBody_WallFire && (torso->m_state == 0 || CPedTorsoAnim_t_IsAiming_00402540(torso))) {
            CPedTorsoAnim_t_ForceStateChange_00493740(torso, 0);
        }
    } else if (bodyState != kBody_WallFire) {
        CPedTorsoAnim_t_StartAim_00491AD0(torso);
        CPedTorsoAnim_t_StartFire_00493F90(torso, 0);
    }
    CPedTorsoAnim_t_AdvanceState_004930C0(torso, 0);
    self->attackMode = kAttack_Fire;
    return 1;
}

// @fn 0x005280E0 eax(ecx,s0)
extern "C" CCollectable* CCollectable_CCollectable_005280E0(CCollectable* self, CCollectableTypeData* typeData)
{
    COddEntity_Constructor_004ED1E0(self, (word_t)typeData);
    CCollectableTypeData* ownType = (CCollectableTypeData*)self->typeData;
    self->wakeDelay = 0.0f;
    self->lifetime = kFloatMin;
    self->vtable = (void**)vt_CCollectable_00660C4C;
    self->owner = nullptr;
    self->responderPed = nullptr;
    self->altClump = nullptr;
    self->torchLight = nullptr;
    self->attachMatrix = nullptr;
    self->headTexture = nullptr;
    self->animKey = nullptr;
    self->animAssociation = nullptr;
    AT(CAnimBlendHierarchy_t*, self, 0x1F0) = nullptr;  // use animation
    AT(CAnimBlendHierarchy_t*, self, 0x1F4) = nullptr;  // holster animation
    AT(CAnimBlendHierarchy_t*, self, 0x1F8) = nullptr;  // display animation
    AT(LightCone_t*, self, 0x1FC) = nullptr;
    self->collectableFlags = 2;

    if (typeData->holsterClump) {
        Clump_t* holster = (Clump_t*)Clump_t_Clone_005BC110((Clump_t*)typeData->holsterClump);
        self->altClump = holster;
        holster->entity = self;
    }

    if (((Clump_t*)self->clump)->hierarchy) {
        if (ownType->modelUseAnimLen != 0 && ownType->modelUseAnim) {
            AT(CAnimBlendHierarchy_t*, self, 0x1F0) = FindHierarchy_00432931(
                ownType->modelUseAnim, ((CCollectableTypeData*)self->typeData)->animationBlock, false);
        }
        if (ownType->modelHolsterAnimLen != 0 && ownType->modelHolsterAnim) {
            AT(CAnimBlendHierarchy_t*, self, 0x1F4) = FindHierarchy_00432931(
                ownType->modelHolsterAnim, ((CCollectableTypeData*)self->typeData)->animationBlock, false);
        }
        if (g_GameState_006D3834 == 1 && ownType->modelDisplayAnimLen != 0 && ownType->modelDisplayAnim) {
            AT(CAnimBlendHierarchy_t*, self, 0x1F8) = FindHierarchy_00432931(
                ownType->modelDisplayAnim, ((CCollectableTypeData*)self->typeData)->animationBlock, false);
        }
    }

    if (self->classFlags == kClass_Weapon && ((CCollectableTypeData*)self->typeData)->torchLight) {
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix) {
            for (int row = 0; row < 4; row++) {
                for (int column = 0; column < 4; column++) {
                    matrix->m[row][column] = 0.0f;
                }
            }
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        self->attachMatrix = matrix;
        Matrix_SetIdentity_0057E390(matrix);
    }

    // keep a copy of bone 1's key, for after the model was streamed out
    if (((Clump_t*)self->clump)->hierarchy) {
        // the callee reads the hierarchy out of the clump, despite its name
        self->animKey = (float*)Hierarchy_t_GetBoneKey_005BB830((Hierarchy_t*)self->clump, 1);
        if (self->animKey) {
            float* saved = (float*)Mem_Alloc_00580ED0(8 * sizeof(float));
            if (saved) {
                saved = (float*)Quat_t_SetIdentity_004AE020(saved);
            }
            const float* key = self->animKey;
            self->savedAnimKey = saved;
            for (int i = 0; i < 8; i++) {
                saved[i] = key[i];
            }
        }
    }

    int32_t colour = 0;
    switch (CCollectable_GetType_00526960(self)) {
    case 0x08:
    case 0x09:
    case 0x0A:
    case 0x10:
    case 0x48:
    case 0x6F:
        break;
    case 0x68:
    case 0x69:
    case 0x6A:
    case 0x6B:
    case 0x6C:
    case 0x6D:
    case 0x80:
    case 0x84:
    case 0x85:
        colour = 1;
        break;
    default:
        switch (CCollectable_GetSlotClass_00526970(self)) {
        case 1: colour = 2; break;
        case 2: colour = 4; break;
        case 3: colour = 3; break;
        case 4: colour = 5; break;
        case 5: colour = 6; break;
        }
        break;
    }
    COddEntity_EnsureEffect_004ED230(self);
    ((JitterEffect_t*)self->renderEffect)->colour = &g_CategoryColours_0069DFB8[colour].r;
    return self;
}

// Puts the item into the ped's inventory. With replaceHeld an item already in that slot is
// dropped first; with select the new item is taken in hand. Returns 0 when the ped cannot take it.
// @fn 0x00528440 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CCollectable_TryPickup_00528440(
    CCollectable* self, CPed* ped, int32_t replaceHeld, int32_t select, int32_t playSound)
{
    if (0.0f < self->wakeDelay || self->owner) {
        return 0;
    }

    CCollectable* existing =
        (CCollectable*)((CInventory*)ped->inventory)->slots[CCollectable_GetSlotClass_00526970(self)];
    if (existing) {
        const int32_t existingType = CCollectable_GetType_00526960(existing);
        if (existingType == CCollectable_GetType_00526960(self)) {
            return 0;
        }
    }
    if (CCollectable_GetSlotClass_00526970(self) == 5) {
        select = 0;
    }
    if (CCollectable_GetType_00526960(self) != 0x67) {  // not a severed head
        self->lifetime = kFloatMin;
    }
    self->flags &= ~0x80u;

    if (replaceHeld && existing) {
        if (existing == CCharacter_GetCurrentInventoryItem_00421A6F(ped)) {
            if (!CPed_CanChangeWeapon_004F88E0(ped)) {
                return 0;
            }
            select = 1;
        }
        if (ped->classFlags == kClass_Player) {
            CallThis<int32_t>(VFUNC(existing, 0x80), existing);
            CPedSpace_GatherNearbyEntities_004A5C30((CPedSpace*)((CPlayer*)ped)->pedSpace);
        } else {
            CallThis<int32_t>(VFUNC(ped, 0x80), ped, existing, (int32_t)1);
        }
    }

    if (!CInventory_AddItem_00572510((CInventory*)ped->inventory, self)) {
        if (ped->classFlags == kClass_Player) {
            // the slot is taken: offer the swap on screen
            CCollectable* held =
                (CCollectable*)((CInventory*)ped->inventory)->slots[CCollectable_GetSlotClass_00526970(self)];
            if (held) {
                const int32_t heldType = CCollectable_GetType_00526960(held);
                const int32_t foundType = CCollectable_GetType_00526960(self);
                WeaponSwap_SetActive_0054C0B0(1);
                WeaponSwap_SetWeapons_0054C0F0(heldType, foundType);
                WeaponSwap_SetSlot_0054C130(CCollectable_GetSlotClass_00526970(self));
            }
        }
        return 0;
    }

    cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(ped);
    if (playSound && CCollectable_GetType_00526960(self) != 0x10 && (self->classFlags & kClass_Weapon) == kClass_Weapon) {
        CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)self)->primaryShot;
        if (weapon) {
            cDMAudio_PlayFrontEndSound_004C5540(CWeaponData_t_IsMeleeType_007AEAE0(weapon) ? 6 : 5, -1.0f);
        }
    }
    Map_RemoveMarker_0054D370(self);
    if ((ped->classFlags & kClass_Player) == kClass_Player) {
        Inventory_ShowWeaponName_0054C1E0(CCollectable_GetType_00526960(self));
        CCollectable* current = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
        if (current && CCollectable_GetType_00526960(current) == 0x10) {
            g_Unknown_0075CF48 = (int32_t)CCollectable_GetSlotClass_00526970(self);
        }
    }

    void* responder = self->responderPed;
    self->owner = ped;
    if (responder && CallThis<CCollectable*>(VFUNC(responder, 0x1F8), responder) == self) {
        CallThis<void>(VFUNC(self->responderPed, 0x1FC), self->responderPed, (int32_t)0);
        self->responderPed = nullptr;
    }
    CCollectable_StopAnim_00527140(self);
    self->collectableFlags &= ~2u;
    if (((Clump_t*)self->clump)->world) {
        CEntity_LeaveSector_004E7940(self, 1);
        self->flags |= 4;
    }

    if (select) {
        const int32_t slot = (int32_t)CCollectable_GetSlotClass_00526970(self);
        CallThis<void>(VFUNC(ped, 0x78), ped, slot, (int32_t)1);
    } else if (ped->classFlags == kClass_Player) {
        CPlayer_UpdateHolsterStraps_00599640((CPlayer*)ped);
    }
    TriggerEntityEvent_005DFCC0(ped, 0xB);
    AT(int32_t, ped, 0x1C4) = CCollectable_GetType_00526960(self);  // type of the last item picked up

    LightCone_t* oldCone = AT(LightCone_t*, self, 0x1FC);
    if (oldCone) {
        LightCone_t_Dtor_005FC3A0(oldCone);
        Mem_Free_00580EF0(oldCone);
        AT(LightCone_t*, self, 0x1FC) = nullptr;
    }
    if (((CCollectableTypeData*)self->typeData)->torchLight) {
        Matrix* matrix = nullptr;
        const Matrix* localMatrix = nullptr;
        if (self->clump) {
            Frame_t* spotlight = FindFrame_005BB600((Clump_t*)self->clump, "SPOTLIGHT");
            if (spotlight) {
                matrix = GetSyncedMatrix_0044FB40(spotlight);
            }
        }
        if (!matrix) {
            matrix = &((Clump_t*)self->clump)->rootFrame->local;
            localMatrix = CCollectable_GetAttachMatrix_005270B0(self);
        }
        LightCone_t* cone = (LightCone_t*)Mem_Alloc_00580ED0(sizeof(LightCone_t));
        if (cone) {
            cone = LightCone_t_LightCone_t_005FC110(cone, self, matrix, "torch", 10.0f, 30.0f, localMatrix);
        }
        AT(LightCone_t*, self, 0x1FC) = cone;
    }
    return 1;
}

static int32_t FireWeapon(void* weapon, int32_t vtableOffset)
{
    return CallThis<int32_t>(VFUNC(weapon, vtableOffset), weapon, (int32_t)0);
}

// Swings or fires the weapon, with its sounds and the noise that hunters hear. A mode other than 0
// replaces the pending attack mode. Returns what the weapon returned, 0 when nothing was fired.
// @fn 0x00528E80 eax(ecx,s0)
extern "C" int32_t CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t mode)
{
    int32_t result = 0;
    if (mode) {
        self->attackMode = mode;
    }

    CPed* ped = (CPed*)self->owner;
    if (ped && ped->classFlags == kClass_Player && ped->m_pTorsoAnim->m_state == kTorso_Attack1
        && ped->m_pTorsoAnim->stateAnim[kTorso_Attack1] == 0x7C) {
        self->currentShot = self->fistsShot;
    } else {
        self->currentShot = self->primaryShot;
    }

    CWeapon* weapon = (CWeapon*)self->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) == kWeapon_Melee || CWeapon_GetClass_00603490(weapon) == kWeapon_MeleeKick) {
        CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
        const int32_t torsoState = torso->m_state;
        bool attacks = true;
        bool quick = false;
        if (torsoState == kTorso_Attack1) {
            quick = torso->stateAnim[kTorso_Attack1] < 0x6F;
        } else if (torsoState == kTorso_Attack2) {
            quick = torso->stateAnim[kTorso_Attack2] < 0x87;
        } else if (torsoState == kTorso_Attack3) {
            quick = CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(torso) != 0;
        } else {
            attacks = ped->m_pBodyAnim->currentState == kBody_WallFire;
        }
        if (attacks) {
            result = FireWeapon(self->primaryShot, quick ? kWeapon_Fire : kWeapon_AlternateFire);
            cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0xB, quick ? 1.0f : 0.0f);
        }
        if (torsoState == kTorso_Attack1 && CCollectable_GetType_00526960(self) == 0x74
            && ((CWeapon*)self->primaryShot)->fired) {
            // the electric weapon sparks
            const Matrix* tip = WorldMatrix((Frame_t*)self->stageBone);
            Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
            FxSystem_t* sparks =
                (FxSystem_t*)FxManager_t_CreateFxSystemAtPos_0057B360(&g_FxManager_0076BF38, "elec01", &position, tip, 0);
            if (sparks) {
                FxSystem_t_CopyParentMatrix_0057D410(sparks);
                FxSystem_t_PlayAndKill2_0057C8C0(sparks);
            }
        }
        cAI_SoundManager_t_TriggerSound_007AF940(&g_AiSoundManager_006E4B28, 0x1D, (CEntity*)self->owner, 1, 1);
        return result;
    }

    if (CWeapon_GetClass_00603490((CWeapon*)self->primaryShot) != kWeapon_Ammo) {
        if (self->attackMode == kAttack_Fire) {
            result = FireWeapon(self->primaryShot, kWeapon_Fire);
        } else if (self->attackMode == kAttack_Alternate) {
            result = FireWeapon(self->primaryShot, kWeapon_AlternateFire);
        }
        self->attackMode = kAttack_None;
        return result;
    }

    if (self->attackMode == kAttack_None) {
        return 0;
    }
    if (self->attackMode != kAttack_Fire) {
        result = FireWeapon(self->primaryShot, kWeapon_AlternateFire);
        self->attackMode = kAttack_None;
        return result;
    }

    cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0xB, 0.0f);
    if (CCollectable_GetType_00526960(self) == 0x2A || CCollectable_GetType_00526960(self) == 0x33
        || CCollectable_GetType_00526960(self) == 0x83) {
        cAI_SoundManager_t_TriggerSound_007AF940(&g_AiSoundManager_006E4B28, 8, (CEntity*)self->owner, 1, 1);
    } else if (CCollectable_GetType_00526960(self) != 0x6E) {
        cAI_SoundManager_t_TriggerSound_007AF940(&g_AiSoundManager_006E4B28, 7, (CEntity*)self->owner, 1, 1);
    }

    if (self->muzzleClump) {
        self->muzzleFlashTimer = 0.05f;
    }
    self->collectableFlags &= ~0x10u;
    if (((CPed*)self->owner)->classFlags == kClass_Player) {
        CPed* target = ((CPlayer*)self->owner)->target;
        if (target && (target->pedFlags & 0x8000000) && AT(uint8_t, target, 0xEFC)) {
            g_FirstShotExact_00797F84 = true;
        }
    }

    // the shot starts at the muzzle, or above the ped's origin for hunters and a crawling player
    Vec4 position;
    const Vec4* muzzle = CallThis<const Vec4*>(
        VFUNC(self->primaryShot, kWeapon_GetMuzzlePosition), self->primaryShot, &position, (int32_t)1);
    AT(Vec4, self->primaryShot, 0x18) = *muzzle;
    if (((CPed*)self->owner)->classFlags != kClass_Player) {
        position = *(const Vec4*)((Clump_t*)((CPed*)self->owner)->clump)->rootFrame->local.m[3];
        position.y = 1.83f + position.y;
        CWeapon_SetPosition_00603530((CWeapon*)self->primaryShot, &position);
    } else if (IsCrawlingAfterDive_00515260(ped)) {
        position = *(const Vec4*)((Clump_t*)((CPed*)self->owner)->clump)->rootFrame->local.m[3];
        position.y = GetPlayerBodyBoneHeight_00515B80() + position.y;
        CWeapon_SetPosition_00603530((CWeapon*)self->primaryShot, &position);
    }

    result = FireWeapon(self->primaryShot, kWeapon_Fire);
    if (ped->classFlags == kClass_Player) {
        const CAmmoWeaponTypeData* weaponType = (CAmmoWeaponTypeData*)((CWeapon*)self->primaryShot)->typeData;
        Vec2 kick;
        kick.x = -weaponType->recoilDist[0];
        if (CCollectable_GetType_00526960(self) == 0x2C || CCollectable_GetType_00526960(self) == 0x2D
            || CCollectable_GetType_00526960(self) == 0x31) {
            kick.y = RandomFloatInRange_0057DC70(-weaponType->recoilDist[1], weaponType->recoilDist[1]);
        } else {
            kick.y = weaponType->recoilDist[1];
        }
        CPlayer_StartRecoil_005983D0((CPlayer*)ped, &kick, weaponType->recoilTime, 0);
    }
    TriggerEntityEvent_005DFCC0(ped, 0x60);
    self->attackMode = kAttack_None;
    return result;
}

static DebrisSource MakeDebrisSource(CWeaponCollectable* self)
{
    DebrisSource source = {};
    source.isWeapon = (self->classFlags & kClass_Weapon) == kClass_Weapon;
    source.ownerIsPlayer =
        (((CEntity*)((CWeapon*)self->primaryShot)->ped)->classFlags & kClass_Player) == kClass_Player;
    source.soundEntityId = self->soundEntityId;
    return source;
}

// Leaves the weapon's projectile (the "shell" model of a crossbow, flare gun or nail gun) where the
// shot hit the world, moving in the given direction. With stuck it does not move at all.
// @fn 0x00529AA0 void(ecx,s0,s1,s2)
extern "C" void CWeaponCollectable_CreateMuzzleSmoke_00529AA0(
    CWeaponCollectable* self, const Vec4* position, const Vec4* direction, int32_t stuck)
{
    CWeaponCollectableTypeData* type = (CWeaponCollectableTypeData*)self->typeData;
    if (!type->shellsFired || !self->shellClump) {
        return;
    }

    const float speed = Vec3_Length_0060DA40(&type->shellVelocity);
    Vec4 velocity = *direction;
    Vec3_Scale_0060D860(&velocity, &velocity, speed);
    const DebrisSource source = MakeDebrisSource(self);
    const Vec4* spin = (const Vec4*)&type->shellSpin;

    CDebris_t* debris;
    const int32_t itemType = CCollectable_GetType_00526960(self);
    if (itemType == 0x33 || itemType == 0x5B) {
        debris = (CDebris_t*)Mem_Alloc_00580ED0(sizeof(CDebris_t));
        if (debris) {
            const Matrix* matrix = CEntity_GetWorldMatrix_00434B3C(self);
            debris = CDebris_t_CDebris_t_005ED660(debris, itemType == 0x33 ? 3 : 2, &source, (Clump_t*)self->shellClump,
                position, matrix, &velocity, spin, type->shellRadius, 0.25f, 3.0f, 0.0f, 0.0f, nullptr, true);
        }
    } else if (itemType == 0x83) {
        debris = (CDebris_t*)Mem_Alloc_00580ED0(sizeof(CDebris_t));
        if (debris) {
            const Matrix* matrix = CEntity_GetWorldMatrix_00434B3C(self);
            debris = CDebris_t_CDebris_t_005ED660(debris, kDebris_Arrow, &source, (Clump_t*)self->shellClump, position,
                matrix, &velocity, spin, type->shellRadius, 0.0f, 0.0f, 0.0f, 0.0f, nullptr, true);
        }
        CEntity* owner = (CEntity*)self->owner;
        if (owner && owner->classFlags == kClass_Player) {
            cAI_SoundManager_t_AddPositionSound_00429F10(&g_AiSoundManager_006E4B28, stuck ? 0x18 : 0x1A, position);
        }
    } else {
        // Original bug: the pointer is never set for other types, and what is used is the position.
        debris = (CDebris_t*)position;
    }

    if (!CEffectManager_t_AddDebris_005F4140(debris) && debris) {
        CDebris_t_Destructor_005ECCB0(debris);
        Mem_Free_00580EF0(debris);
    }
    if (stuck) {
        debris->active = 0;  // the original does this even after freeing it, or when it is null
    }
}

// Leaves the weapon's arrow stuck in the body part it hit; it then follows that bone.
// @fn 0x00529D40 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CWeaponCollectable_CreateHitFx_00529D40(CWeaponCollectable* self, const Vec4* direction, CPed* victim,
    Frame_t* bone, int32_t boneId, const ColResult_t* hit)
{
    // from the middle of the hit sphere outwards
    const Vec4* hitPoint = (const Vec4*)&hit->point;
    Vec4 outwards = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&outwards, hitPoint, (const Vec4*)hit->hitShape);
    const float epsilon = 1e-05f;
    const bool isZero = (float)fabs(outwards.x) <= epsilon && (float)fabs(outwards.y) <= epsilon
        && (float)fabs(outwards.z) <= epsilon;
    if (!isZero) {
        const float inverseLength = (float)(1.0 / (double)Vec3_Length_0060DA40(&outwards));
        Vec3_Scale_0060D860(&outwards, &outwards, inverseLength);
    }

    // sink the arrow in, less deep into bone 0x3E9
    float depth = 0.3f;
    if (boneId == 0x3E9) {
        depth = 0.1f;
    }
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &outwards, depth);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&position, hitPoint, &offset);

    CWeaponCollectableTypeData* type = (CWeaponCollectableTypeData*)self->typeData;
    const DebrisSource source = MakeDebrisSource(self);
    CDebris_t* arrow = (CDebris_t*)Mem_Alloc_00580ED0(sizeof(CDebris_t));
    if (arrow) {
        const Matrix* matrix = WorldMatrix(((Clump_t*)self->clump)->rootFrame);
        arrow = CDebris_t_CDebris_t_005ED660(arrow, kDebris_Arrow, &source, (Clump_t*)self->shellClump, &position, matrix,
            direction, (const Vec4*)&type->shellSpin, type->shellRadius, 0.0f, 0.0f, 20.0f, 0.0f, nullptr, true);
    }
    if (!CEffectManager_t_AddDebris_005F4140(arrow) && arrow) {
        CDebris_t_Destructor_005ECCB0(arrow);
        Mem_Free_00580EF0(arrow);  // the original goes on using it below
    }

    // the arrow's two ends relative to the bone
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&start, &position, (const Vec4*)WorldMatrix(bone)->m[3]);
    const Vec4* bonePosition = (const Vec4*)WorldMatrix(bone)->m[3];
    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &position, direction);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&end, &offset, bonePosition);

    Matrix toBone = {};
    toBone.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&toBone, WorldMatrix(bone), false);
    Vec3_RotateBy_00580390(&start, &start, &toBone);
    Vec3_RotateBy_00580390(&end, &end, &toBone);
    CDebris_t_AttachToMatrix_005ED590(arrow, victim, bone, &start, &end);
}

// Selects the player's first gun that still has ammo, looking in slots 1 and 2 (00599CF0).
static void SelectGunWithAmmo(CPlayer* player)
{
    if (IsGunWithAmmo_00599CB0((CWeaponCollectable*)((CInventory*)player->inventory)->slots[1])) {
        Inventory_SetSlotQuiet_0054C1B0(1);
    } else if (IsGunWithAmmo_00599CB0((CWeaponCollectable*)((CInventory*)player->inventory)->slots[2])) {
        Inventory_SetSlotQuiet_0054C1B0(2);
    }
    Inventory_MarkChanged_0054C210();
}

// Each frame while the weapon is held: moves its second model to the hand, fades the muzzle light,
// switches the torch on and off, and handles pulling the trigger of an empty gun.
// @fn 0x0052A4F0 void(ecx)
extern "C" void CWeaponCollectable_UpdateAttachToHand_0052A4F0(CWeaponCollectable* self)
{
    CPed* ped = (CPed*)self->owner;
    CCollectable_UpdateAttachToHand_00528830(self);

    if (self->clumpA) {
        Matrix* local = &((Clump_t*)self->clumpA)->rootFrame->local;
        Frame_t* hand = (Frame_t*)CPed_GetBoneNode_004F7E00(ped, 0x3FD);
        Matrix_Assign_0057E6F0(local, WorldMatrix(hand));
        Frame_t_MarkDirty_005C0820(((Clump_t*)self->clumpA)->rootFrame);
    }

    if (0.0f < self->muzzleFlashTimer) {
        const float brightness = (float)(self->muzzleFlashTimer / (double)0.05f);
        if (self->muzzleLight && self->owner && (((CPed*)self->owner)->flags & 0x11)) {
            if (!(((Light_t*)self->muzzleLight)->flags & 3)) {
                if (ped->sectorId >= 0) {
                    GetWorldSectorData_005C3BE0(ped->sectorId);  // result unused
                }
                ((Light_t*)self->muzzleLight)->flags |= 3;
            }
            Light_t* light = (Light_t*)self->muzzleLight;
            g_LightsChanged_00788BE0 = 1;
            light->colour[0] = (float)((double)0.9f * brightness);
            light->colour[1] = (float)((double)0.8f * brightness);
            light->colour[2] = (float)((double)0.3f * brightness);
            light->colour[3] = 0.0f;  // the original copies an uninitialised local here
        }
        float elapsed = g_FrameTime_006ECE68;
        if (!(elapsed > 0.0f)) {
            elapsed = 0.0001f;
        }
        self->muzzleFlashTimer = self->muzzleFlashTimer - elapsed;
    } else {
        Light_t* light = (Light_t*)self->muzzleLight;
        if (light && (light->flags & 3)) {
            light->flags &= ~3u;
            light = (Light_t*)self->muzzleLight;
            if (light->world) {
                World_t_RemoveLight_005CF530(light->world, light);
            }
        }
    }

    if (((CWeaponCollectableTypeData*)self->typeData)->torchLight && ped->classFlags == kClass_Player
        && CPed_IsHoldingItemType6_004F8AA0(ped)) {
        const int32_t torsoState = ped->m_pTorsoAnim->m_state;
        const int32_t bodyState = ped->m_pBodyAnim->currentState;
        if (bodyState != 0x4C && bodyState != 0x4D) {
            if (CPed_IsCrawling_0042E11D(ped)) {
                CPed_NoteWeaponFlag_004F9490(ped, CCollectable_IsLightConeEnabled_00527210(self) != 0);
                CCollectable_DisableLightCone_00527200(self);
            } else if (torsoState == 0x10 || torsoState == 0x11) {
                CCollectable_DisableLightCone_00527200(self);
            } else if (ped->inputs[48] != 0) {  // the torch button
                if (CCollectable_IsLightConeEnabled_00527210(self)) {
                    CCollectable_DisableLightCone_00527200(self);
                } else {
                    CCollectable_EnableLightCone_005271F0(self);
                }
            }
        }
    }

    if (self->collectableFlags & 0x20) {  // the trigger was pulled on an empty gun
        CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
        if (torso->m_state == 1 || torso->m_state == 2) {
            torso->lockTimer = 0.1f;
            if (!ped->m_pTorsoAnim->stateDone) {
                return;
            }
            cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0xC, 0.0f);
        } else if (torso->m_requestedState == 1 || torso->m_requestedState == 2) {
            return;
        }
        self->collectableFlags &= ~0x20u;
        if (ped->classFlags == kClass_Player) {
            SelectGunWithAmmo((CPlayer*)ped);
        }
    }
}
