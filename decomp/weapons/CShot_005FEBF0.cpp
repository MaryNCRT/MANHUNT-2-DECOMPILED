// What a shot does where it lands: damage and push for the entity or character it meets, sounds,
// bullet holes, blood, sparks and debris.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/HitZone_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"

// CEntity::classFlags; a class has all the bits of the classes it derives from
enum : uint32_t {
    kClassPed = 0x7,  // only the low byte is looked at
    kClassHunter = 0x1F,
    kClassPlayer = 0x20F,
    kClassLight = 0x401,
    kClassCollectable = 0x1001,
    kClassWeapon = 0x3001,
    kClassDoor = 0x60001,
    kClassCrops = 0x100001,
};

enum : uint32_t {
    kEntityMeshCollision = 8,  // CEntity::flags

    kTypeSmashable = 0x10,  // CTypeData::flags
    kTypeFlag200 = 0x200,

    kPedFlag4000000 = 0x4000000,  // CPed::pedFlags
};

// CWeaponTypeData::weaponClass
enum : int32_t {
    kWeaponMelee = 0,
    kWeaponMeleeKick = 1,
    kWeaponAmmo = 3,
    kWeaponExploder = 4,
};

// CShotTypeData::shotClass; 1 to 3 are the close combat ones (CShot_IsMelee)
enum : int32_t {
    kShotClass1 = 1,
    kShotClass2 = 2,
    kShotClass3 = 3,
    kShotClass4 = 4,
    kShotClass5 = 5,
};

// ColResult_t::hitKind
enum : int32_t { kHitEntity = 8, kHitWorld = 10 };

// CCollectableTypeData::collectableType
enum ItemType : int32_t {
    kItemKnife = 0x12,
    kItemCleaver = 0x18,
    kItemCrowbar = 0x1A,
    kItemSickle = 0x1B,
    kItemAxe = 0x1E,
    kItemIcePick = 0x1F,
    kItemMachete = 0x20,
    kItemPliers = 0x22,
    kItemShotgun = 0x2E,
    kItemShotgunTorch = 0x2F,
    kItemTranqRifle = 0x33,
    kItemSawnOff = 0x34,
    kItemHammer = 0x63,
    kItemHead = 0x67,
    kItemChainsaw = 0x6E,
    kItemSyringe = 0x71,
    kItemSledgehammer = 0x73,
    kItemStunProd = 0x74,
    kItemPen = 0x75,
    kItemOneHandFirearm = 0x77,
    kItemTwoHandFirearm = 0x78,
    kItemCutThroatRazor = 0x79,
    kItemBlowtorch = 0x7A,
    kItemMace = 0x7B,
    kItemHedgeTrimmer = 0x7C,
    kItemMetalHook = 0x7D,
    kItemCircularSaw = 0x7E,
    kItemCrossbow = 0x83,
    kItemKatana = 0x89,
    kItemHacksaw = 0x8A,
};

// Sounds the hunters can hear
enum : int32_t { kAiSoundPedHurt = 0x15, kAiSoundImpact17 = 0x17, kAiSoundImpact1B = 0x1B };

enum : int32_t {
    kShapeSphere = 1,        // ColResult_t::hitShapeType
    kBoneHead = 1001,
    kBodyStateWallFire = 0x12,  // CPedBodyAnim_t::currentState (?)
    kDebrisBlood = 4,
    kDecalMelee = 5,
    kDecalSmallBulletHole = 9,   // four of them; 9 is also what a severed head leaves
    kDecalShotgunHole = 13,      // two of them
};

// What a piece of debris came from.
struct DebrisSource {
    bool isWeapon;
    bool ownerIsPlayer;
    bool flag2;
    uint8_t unk_3;
    int32_t soundEntityId;
};

extern "C" {
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_ZeroVector_0076CAC0;
extern Camera_t* g_Camera_00789488;
extern FxManager_t g_FxManager_0076BF38;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern uint8_t g_AiSoundManager_006E4B28[];
extern MaterialType_t g_MaterialTypes_0077E918[];        // material id to material type
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type

// Debug override: every bullet leaves this decal instead of the usual ones.
extern int32_t g_ForceBulletDecal_0079010C;
extern int32_t g_ForcedBulletDecalType_00790110;
extern float g_ForcedBulletDecalSize_006D7C3C;
extern int32_t g_ForcedBulletDecalRotates_006D7C40;

// Heads of dead hunters come off within this reach (1.5) and |cosine| between the facings (0.5).
extern float g_HeadChopReach_006D94EC;
extern float g_HeadChopFacing_006D956C;
// Flying blood of close combat hits.
extern float g_BloodDebrisHeight_006D9A90;  // 20
extern float g_BloodDebrisSpeed_006D9A94;   // 3
extern void* g_BloodDebrisClump_0075866C;

void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004DF850 st0(s0,s1)
float RandomRange_004DF850(float min, float max);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// These four return `out`.
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const void* a, const void* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* a, float scale);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const void* a);
// @abi 0x0044FB10 eax(ecx,s0,s1)
Vec4* CrossProduct_0044FB10(const void* self, Vec4* out, const void* other);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* source);

// @abi 0x004A1C80 eax(s0:b)
Matrix* Matrix_t_CreateMatrixArrayItem_004A1C80(bool identity);
// @abi 0x004A1CE0 void(s0)
void DeletePointer_004A1CE0(void* memory);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);  // constructor of a matrix
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x004DA250 void(s0,s1,s2,s3)
void Segment_ClosestPoint_004DA250(const void* point, const Vec4* start, const Vec4* end, Vec4* closest);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D88E0 eax(s0,s1,s2,s3)
int32_t Line_HitSphere_004D88E0(ColLine_t* line, void* sphere, ColResult_t* result, float* distance);
// @abi 0x00414AE0 eax(ecx)
void* ColSphere_t_Constructor_00414AE0(ColSphere_t* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);

// @abi 0x005BC580 al(ecx)
uint8_t Sub_005BC580(const MaterialType_t* self);  // whether the material shows bullet holes
// @abi 0x005BC5C0 eax(ecx)
word_t Sub_005BC5C0(const MaterialType_t* self);  // its bullet hole decal
// @abi 0x005BC5D0 eax(ecx)
word_t Sub_005BC5D0(const MaterialType_t* self);  // its impact effect
// @abi 0x005BC5F0 eax(s0)
const char* MaterialType_t_GetImpactTextureName_005BC5F0(int32_t type);

// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(
    const Vec4* position, int32_t bank, const char* sample, int32_t volume, int32_t radius);
// @abi 0x004C5570 void(s0,s1,s2,s3,s4,s5,s6)
void cDMAudio_ReportCollision_004C5570(const void* position, const CEntity* entityA, const CEntity* entityB,
    word_t materialA, word_t materialB, float intensity, float a7);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);

// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
    float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue, int32_t alpha,
    float depth, int32_t type, uint8_t flag, float parameter, float life);
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
void* FxManager_t_CreateFxSystem_0057A950(
    FxManager_t* self, const char* name, const Matrix* matrix, Matrix* parentMatrix, word_t a4);
// @abi 0x0057A360 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBP_0057A360(
    FxManager_t* self, FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(void* self);
// @abi 0x007CD9C0 eax()
BloodSplatConfig_t* BloodSplatConfig_t_GetSingleton_007CD9C0();
// @abi 0x00595C20 eax(ecx)
const Vec4* BloodSplatConfig_t_GetPosition_00595C20(BloodSplatConfig_t* self);
// @abi 0x00596720 eax(ecx,s0)
Matrix* BloodSplatConfig_t_GetBoneMatrix_00596720(BloodSplatConfig_t* self, CPed* ped);
// @abi 0x005B78B0 al(ecx,s0,s1,s2)
bool ScreenSplatPool_t_AddSplat_005B78B0(ScreenSplatPool_t* self, const Vec4* position, float radius, int32_t a3);

// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(CDebris_t* self, int32_t type, const DebrisSource* source, void* clump,
    const Vec4* position, const Matrix* matrix, const Vec4* velocity, const Vec4* maxSpin, float radius,
    float bounce, float a9, float restTimer, float renderDelay, void* updateCallback, bool visible);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);
// @abi 0x005FE4D0 void(s0,s1)
void AddBloodPool_005FE4D0(const void* velocity, const void* position);

// @abi 0x00421D36 eax(s0)
CPhysicsTypeData* FindPhysicsTypeData_00421D36(const char* name);
// @abi 0x004DFD60 eax(s0,s1)
void* CreatePhysics_004DFD60(int32_t physicsClass, CEntity* entity);
// @abi 0x004E1970 al(ecx)
bool CPhysicsTypeData_IsRigidBody_004E1970(CPhysicsTypeData* self);
// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);

// @abi 0x004E23A0 void(ecx,s0)
void CEntity_SetScriptFlag10000_004E23A0(CEntity* self, int32_t set);
// @abi 0x004E23E0 void(ecx,s0)
void CEntity_SetScriptFlag40000_004E23E0(CEntity* self, int32_t set);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(const void* self);
// @abi 0x00528E80 eax(ecx,s0)
int32_t CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t mode);
// Launches the spent projectile (arrow, dart, ...) as debris, despite the name.
// @abi 0x00529AA0 void(ecx,s0,s1,s2)
void CWeaponCollectable_CreateMuzzleSmoke_00529AA0(
    CWeaponCollectable* self, const Vec4* position, const Vec4* direction, int32_t sticks);
// @abi 0x00529D40 void(ecx,s0,s1,s2,s3,s4)
void CWeaponCollectable_CreateHitFx_00529D40(CWeaponCollectable* self, const Vec4* direction, CPed* ped,
    Frame_t* bone, int32_t boneId, const ColResult_t* hit);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x005983D0 void(ecx,s0,s1,s2)
void CPlayer_StartRecoil_005983D0(CPlayer* self, const Vec2* kick, float duration, int32_t a3);
// @abi 0x004F7C50 void(ecx,s0)
void CPed_CreateSeveredHead_004F7C50(CPed* self, const Vec4* velocity);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F9C00 eax(ecx,s0)
HitZone_t* CPed_GetHitZoneData_004F9C00(CPed* self, int32_t boneId);
// @abi 0x00500D50 eax(ecx)
int32_t CPed_IsBlockingWithWeapon_00500D50(CPed* self);
// @abi 0x005230B0 void(ecx,s0)
void CPedHead_GetMouthSphere_005230B0(CPedHead* self, ColSphere_t* out);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);

// @abi 0x005FE430 eax(ecx)
int32_t CShot_IsMelee_005FE430(CShot* self);
// @abi 0x005FE480 eax(ecx,s0)
Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out);
// @abi 0x005FE620 void(ecx,s0,s1:w)
void CShot_RegisterAISound_005FE620(CShot* self, CWeapon* weapon, int16_t material);
// @abi 0x005FEA20 void(ecx,s0,s1)
void CShot_CreateTracer_005FEA20(CShot* self, const Vec4* path, float length);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x006034A0 eax(ecx)
const char* CWeapon_GetTypeName_006034A0(CWeapon* self);
// @abi 0x00603560 void(ecx,s0)
void CWeapon_SetDirection_00603560(CWeapon* self, const Vec4* direction);
}

// ---------------------------------------------------------------------------------------------
// Helpers

static inline bool IsClass(const CEntity* entity, uint32_t classBits)
{
    return (entity->classFlags & classBits) == classBits;
}

static inline const CTypeData* TypeOf(const CEntity* entity)
{
    return (const CTypeData*)entity->typeData;
}

static inline CPed* PedOf(const CWeapon* weapon)
{
    return (CPed*)weapon->ped;
}

static inline CCollectable* ItemOf(const CWeapon* weapon)
{
    return (CCollectable*)weapon->collectable;
}

// A row of the entity's matrix: 2 is where it faces, 3 its position.
static inline const Vec4* LocalRow(const CEntity* entity, int row)
{
    return (const Vec4*)((const Clump_t*)entity->clump)->rootFrame->local.m[row];
}

static inline Vec4& Row(Matrix& matrix, int row)
{
    return *(Vec4*)matrix.m[row];
}

static inline Vec4 WorldPosition(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return *(const Vec4*)frame->world.m[3];
}

// Makes a vector one unit long unless it is as good as zero.
static inline void NormaliseUnlessTiny(Vec4& v)
{
    const bool isTiny = fabs(v.x) <= 0.00001f && fabs(v.y) <= 0.00001f && fabs(v.z) <= 0.00001f;
    if (!isTiny) {
        const float scale = (float)(1.0 / Vec3_Length_0060DA40(&v));
        Vec3_Scale_0060D860(&v, &v, scale);
    }
}

static inline bool IsCloseCombat(const CShot* shot)
{
    const int32_t shotClass = shot->typeData->shotClass;
    return shotClass == kShotClass1 || shotClass == kShotClass3 || shotClass == kShotClass2;
}

static inline bool IsMeleeWeapon(CWeapon* weapon)
{
    return CWeapon_GetClass_00603490(weapon) == kWeaponMelee || CWeapon_GetClass_00603490(weapon) == kWeaponMeleeKick;
}

static inline bool IsCrossbow(CWeapon* weapon)
{
    return strcmp(CWeapon_GetTypeName_006034A0(weapon), "crossbow") == 0;
}

static inline void TriggerAiSound(int32_t sound, void* source)
{
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, sound, source, 1, 1);
}

// The camera of the player jolts when his blow lands.
static inline void JoltPlayer(CPed* player)
{
    const Vec2 kick = {-10.0f, 0.0f};
    CPlayer_StartRecoil_005983D0((CPlayer*)player, &kick, 0.2f, 1);
}

// The whistle of a bullet where it passes the camera closest, up to 100 units from the muzzle.
static inline void PlaySwish(const Vec4* muzzle, const Vec4* end)
{
    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    Segment_ClosestPoint_004DA250(((Frame_t*)g_Camera_00789488->frame)->local.m[3], muzzle, end, &closest);
    cDMAudio_PlayEnvSoundAtPosition_00420776(&closest, 7, "BULLET_SWISH", -1, -1);
}

// ---------------------------------------------------------------------------------------------
// Hits on the world and on entities that are no characters

// The shot hit nothing: a gun still whistles past and draws its tracer.
static inline void ProcessMiss(CShot* self)
{
    CWeapon* weapon = self->weapon;
    if (CWeapon_GetClass_00603490(weapon) != kWeaponAmmo) {
        return;
    }
    weapon = self->weapon;
    if (weapon->ped && PedOf(weapon)->classFlags != kClassPlayer) {
        Vec4 muzzle;
        CallThis<void>(VFUNC(weapon, 0x14), weapon, &muzzle, 1);
        Vec4 reach;
        Vec4 end;
        VectorAdd_004308D0(&end, &muzzle, VectorScale_00430900(&reach, self->direction, 100.0f));
        PlaySwish(&muzzle, &end);
    }
    if (self->typeData->streakFxId != 0) {
        const float length = (float)(((CAmmoWeaponTypeData*)self->weapon->typeData)->maxFireRange * 0.5);
        CShot_CreateTracer_005FEA20(self, (const Vec4*)self->direction, length);
    }
}

// Pushes an entity that has physics. A severed head is kicked away as if it were a weapon.
static inline void PushEntity(CShot* self, ColResult_t* hit, CEntity* entity)
{
    CEntity_SetDynamic_004E60D0(entity);

    Vec4 impulse = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->typeData->shotClass == kShotClass2) {
        impulse = *LocalRow(PedOf(self->weapon), 2);
        impulse.y = RandomFloatInRange_0057DC70(0.5f, 2.0f);
        Vec3Normalise_0041A840(&impulse);
    } else {
        Vec4 away;
        impulse = *Vec3Negate_0043E9D0(&away, &hit->normal);
    }

    CPointMassPhysics* physics = (CPointMassPhysics*)entity->physics;
    if (!CPhysicsTypeData_IsRigidBody_004E1970((CPhysicsTypeData*)physics->typeData)) {
        if (IsClass(entity, kClassCollectable) && self->typeData->shotClass == kShotClass2
            && CCollectable_GetType_00526960(entity) == kItemHead) {
            CWeaponCollectable* head = (CWeaponCollectable*)entity;
            Vec3ScaleAssign_00414C60(&impulse, 12.0f);
            CWeapon_SetDirection_00603560((CWeapon*)head->primaryShot, &impulse);
            CWeaponCollectable_StartAttack_00528E80(head, 1);
        } else {
            Vec3ScaleAssign_00414C60(&impulse, self->typeData->shotForce);
            CPointMassPhysics_ApplyImpulse_0058BC80((CPointMassPhysics*)entity->physics, &impulse);
        }
        return;
    }

    if (CWeapon_GetClass_00603490(self->weapon) == kWeaponExploder) {
        // Full force up to half the size of the explosion, then falling to nothing at its edge.
        const Vec4* position = LocalRow(entity, 3);
        Vec4 origin;
        Vec4 toEntity;
        Vec3Sub_00415CA0(&toEntity, position, CShot_GetOrigin_005FE480(self, &origin));
        const float distance = Vec3_Length_0060DA40(&toEntity);
        const CShotTypeData* type = self->typeData;
        const float fraction = FloatMin_00489140(1.0f, (float)((double)distance / type->size));
        const float falloff = fraction < 0.5f ? 1.0f : (float)((1.0 - fraction) * 2.0);
        Vec3ScaleAssign_00414C60(&impulse, (float)((double)type->shotForce * falloff));
    } else {
        Vec3ScaleAssign_00414C60(&impulse, self->typeData->shotForce);
    }
    Vec4 offset;
    Vec3Sub_00415CA0(&offset, &hit->point, LocalRow(entity, 3));
    CallThis<void>(VFUNC(entity->physics, 0x54), entity->physics, &impulse, &offset, 0);

    // A sickle cuts crops: from now on they only sway sideways.
    const CCollectable* item = ItemOf(self->weapon);
    if (item && entity->classFlags == kClassCrops && CCollectable_GetType_00526960(item) == kItemSickle) {
        CPhysicsTypeData* sway = FindPhysicsTypeData_00421D36("SWAY_PHYS_SIDE");
        ((CTypeData*)entity->typeData)->physicsTypeData = sway;  // of the type, so of all its entities
        if (entity->physics) {
            CallThis<void>(VFUNC(entity->physics, 0x00), entity->physics, 1);
        }
        entity->physics = CreatePhysics_004DFD60(TypeOf(entity)->physicsTypeData->physicsClass, entity);
    }
}

static inline void DamageEntity(CShot* self, ColResult_t* hit, CEntity* entity)
{
    enum { kSmashDamage = 25 };

    const CShotTypeData* type = self->typeData;
    if (type->shotClass == kShotClass4 || type->shotClass == kShotClass5) {
        if (type->testShape == 1) {
            CEntity_SetScriptFlag10000_004E23A0(entity, 1);
        } else {
            CEntity_SetScriptFlag40000_004E23E0(entity, 1);
        }
    }

    type = self->typeData;
    float damage = type->damage;
    if (IsClass(entity, kClassLight) && (TypeOf(entity)->flags & kTypeSmashable)) {
        damage = kSmashDamage;
    }
    if (IsClass(entity, kClassDoor) && (TypeOf(entity)->flags & kTypeSmashable)) {
        const CPed* ped = PedOf(self->weapon);
        if (ped && ped->m_pBodyAnim->currentState == kBodyStateWallFire) {
            damage = kSmashDamage;
        }
    }
    CallThis<void>(VFUNC(entity, 0x54), entity, damage, type->damageClass, 0, 0);

    if (entity->physics && !(entity->flags & kEntityMeshCollision)) {
        PushEntity(self, hit, entity);
    }
}

// The mark a hand weapon leaves on the wall behind the point it hit.
static inline void AddMeleeMark(CShot* self, ColResult_t* hit, const CCollectable* item)
{
    Vec4 origin;
    CShot_GetOrigin_005FE480(self, &origin);
    const Vec4 point = *(const Vec4*)&hit->point;
    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&back, &origin, &point);
    if (back.x == 0.0f && back.y == 0.0f && back.z == 0.0f) {
        return;
    }
    Vec3Normalise_0041A840(&back);

    Vec4 mark = {0.0f, 0.0f, 0.0f, 0.0f};
    float distance = 500.0f;
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &origin, &point);
    ColResult_t wall;
    ColResult_t_Constructor_004DEB10(&wall);
    ColResult_t_Reset_00414C80(&wall);
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &wall, &distance)) {
        mark = *(const Vec4*)&wall.point;
    }
    Vec4 jitter = {0.0f, 0.0f, 0.0f, 0.0f};
    jitter.x = RandomRange_004DF850(-0.05f, 0.05f);
    jitter.y = RandomRange_004DF850(-0.05f, 0.05f);
    jitter.z = RandomRange_004DF850(-0.05f, 0.05f);
    Vec3_Add_0060D800(&mark, &mark, &jitter);

    float minSize;
    float maxSize;
    float alpha;
    switch (CCollectable_GetType_00526960(item)) {
    case kItemKnife:
    case kItemSyringe:
    case kItemPen:
    case kItemCutThroatRazor:
        minSize = 0.24f;
        maxSize = 0.36f;
        alpha = 132.0f;
        break;
    case kItemCleaver:
    case kItemSickle:
    case kItemPliers:
    case kItemHammer:
    case kItemOneHandFirearm:
    case kItemTwoHandFirearm:
    case kItemBlowtorch:
    case kItemHedgeTrimmer:
    case kItemCircularSaw:
    case kItemHacksaw:
        minSize = 0.28f;
        maxSize = 0.44f;
        alpha = 132.0f;
        break;
    case kItemCrowbar:
    case kItemAxe:
    case kItemIcePick:
    case kItemMachete:
    case kItemSledgehammer:
    case kItemStunProd:
    case kItemMace:
    case kItemMetalHook:
    case kItemKatana:
        minSize = 0.44f;
        maxSize = 0.72f;
        alpha = 128.0f;
        break;
    default:
        return;
    }
    CDecals_t_Add_005E6190(&mark, &back, nullptr, minSize, maxSize, 0.0f, 359.0f, -1, -1, -1, (int32_t)alpha, -1.0f,
        kDecalMelee, 1, 1.0f, 90.0f);
}

// Materials a dart or an arrow stays stuck in.
static inline bool IsSoftMaterial(int16_t material)
{
    switch (material) {
    case 0x02: case 0x04: case 0x0F: case 0x13: case 0x14: case 0x16: case 0x17: case 0x18:
    case 0x19: case 0x1A: case 0x1B: case 0x1D: case 0x21: case 0x22: case 0x23: case 0x24:
    case 0x25: case 0x26: case 0x2D: case 0x2E: case 0x2F: case 0x35: case 0x36: case 0x3A:
        return true;
    default:
        return false;
    }
}

// Weapons that shoot things (darts, arrows): the thing falls off or stays in what it hit.
static inline void LeaveProjectile(CShot* self, ColResult_t* hit, const Vec4* direction)
{
    if (hit->hitKind == kHitEntity && ((uint8_t)hit->entity->classFlags & kClassPed) == kClassPed) {
        return;
    }
    int32_t sticks = 0;
    if (hit->hitKind != kHitEntity || !hit->entity->physics) {
        sticks = IsSoftMaterial((int16_t)ColResult_t_GetMaterial_004DEBD0(hit));
    }

    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    if (sticks && CCollectable_GetType_00526960(self->weapon->collectable) != kItemTranqRifle) {
        position = *(const Vec4*)&hit->point;
    } else {
        Vec4 step;
        Vec4 before;
        VectorScale_00430900(&step, direction, sticks ? 0.03f : 0.05f);
        position = *Vec3Sub_00415CA0(&before, &hit->point, &step);
    }
    CWeaponCollectable_CreateMuzzleSmoke_00529AA0(
        (CWeaponCollectable*)self->weapon->collectable, &position, direction, sticks);
}

// The sparks, dust or splinters of the material that was hit, flying along the surface's normal.
static inline void CreateImpactFx(const ColResult_t* hit, const char* name)
{
    Matrix* matrix = Matrix_t_CreateMatrixArrayItem_004A1C80(true);
    Vec4 forward;
    Vec3Negate_0043E9D0(&forward, &hit->normal);
    const Vec4 helper = fabs(forward.y) < 0.5f ? g_AxisY_006B3228 : g_AxisX_006B3218;
    Vec4 right;
    CrossProduct_0044FB10(&forward, &right, &helper);
    Vec3Normalise_0041A840(&right);
    Vec4 up;
    CrossProduct_0044FB10(&right, &up, &forward);
    Vec3Normalise_0041A840(&up);
    Row(*matrix, 2) = forward;
    Row(*matrix, 0) = right;
    Row(*matrix, 1) = up;
    Vec4_t_Set_00414BF0(matrix->m[3], &hit->point);

    void* fx = FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, name, matrix, nullptr, 0);
    if (fx) {
        FxSystem_t_PlayAndKill2_0057C8C0(fx);
    }
    DeletePointer_004A1CE0(matrix);
}

// The bullet hole and impact effect of a gun. A positive holeSize asks for a hole of about that
// size, zero for whatever suits the material, a negative one for nothing.
static inline void AddBulletHole(CShot* self, ColResult_t* hit, const Vec4* point, const Vec4* back, float holeSize)
{
    if (g_ForceBulletDecal_0079010C != 0) {
        const float maxAngle = g_ForcedBulletDecalRotates_006D7C40 != 0 ? 359.0f : 0.0f;
        const float size = g_ForcedBulletDecalSize_006D7C3C;
        CDecals_t_Add_005E6190(point, nullptr, nullptr, size, size, 0.0f, maxAngle, -1, -1, -1, -1, -1.0f,
            g_ForcedBulletDecalType_00790110, 1, 1.0f, 90.0f);
        return;
    }

    const CCollectable* item = ItemOf(self->weapon);
    if (holeSize > 0.0f) {
        float minSize = (float)((double)holeSize * 1.3f);
        float maxSize = (float)((double)holeSize * 1.7f);
        int32_t decal;
        if (item
            && (CCollectable_GetType_00526960(item) == kItemShotgun
                || CCollectable_GetType_00526960(item) == kItemShotgunTorch
                || CCollectable_GetType_00526960(item) == kItemSawnOff)) {
            decal = RandomIntInRange_0057DBB0(0, 1) + kDecalShotgunHole;
        } else {
            decal = RandomIntInRange_0057DBB0(0, 3) + kDecalSmallBulletHole;
            minSize = (float)(minSize * 0.5);
            maxSize = (float)(maxSize * 0.5);
        }
        CDecals_t_Add_005E6190(point, back, nullptr, minSize, maxSize, 0.0f, 359.0f, -1, -1, -1, -1, -1.0f, decal, 1,
            1.0f, 90.0f);
        return;
    }
    if (holeSize != 0.0f) {
        return;
    }

    const int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
    const MaterialType_t* materialType = &g_MaterialTypes_0077E918[material];
    item = ItemOf(self->weapon);
    int32_t decal;
    float minSize;
    float maxSize;
    int32_t alpha;
    if (item && CCollectable_GetType_00526960(item) == kItemChainsaw) {
        decal = kDecalMelee;
        minSize = 0.44f;
        maxSize = 0.72f;
        alpha = 220;
    } else {
        decal = (int32_t)Sub_005BC5C0(materialType);
        minSize = -1.0f;
        maxSize = -1.0f;
        alpha = -1;
    }
    if (g_MaterialStopsFilteredLine_0066A7F8[AT(int16_t, materialType, 0)] != 0 && Sub_005BC580(materialType)) {
        CDecals_t_Add_005E6190(point, back, nullptr, minSize, maxSize, 0.0f, 359.0f, -1, -1, -1, alpha, -1.0f, decal,
            1, 1.0f, 90.0f);
    }
    const char* fxName = MaterialType_t_GetImpactTextureName_005BC5F0((int32_t)Sub_005BC5D0(materialType));
    if (fxName) {
        CreateImpactFx(hit, fxName);
    }
}

// A hand weapon hit something: smashable weapons wear, a severed head leaves blood on the wall.
static inline void ProcessHeldItemHit(CShot* self, const ColResult_t* hit)
{
    CCollectable* held = CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self->weapon));
    const uint32_t typeFlags = TypeOf(held)->flags;
    if ((typeFlags & kTypeSmashable) || (typeFlags & kTypeFlag200)) {
        const int32_t shotClass = self->typeData->shotClass;
        if (shotClass != kShotClass3 && shotClass != kShotClass2) {
            CallThis<void>(VFUNC(held, 0x58), held, 0);
        }
        return;
    }
    if (hit->hitKind == kHitWorld && CCollectable_GetType_00526960(held) == kItemHead) {
        const Vec4 position = *LocalRow(held, 3);
        Vec4 back;
        Vec3Negate_0043E9D0(&back, LocalRow(PedOf(self->weapon), 2));
        CDecals_t_Add_005E6190(&position, &back, nullptr, 0.5f, 0.5f, 0.0f, 359.0f, -1, -1, -1, -1, -1.0f,
            kDecalSmallBulletHole, 1, 1.0f, 90.0f);
    }
}

// The shot met the world or an entity that is no character (or, with an empty result, nothing).
// Returns true if something was hit. A test shot only notes what it would hit.
// @fn 0x005FEBF0 al(ecx,s0,s1)
extern "C" bool CShot_ProcessWorldHit_005FEBF0(CShot* self, ColResult_t* hit, float holeSize)
{
    if (!hit->hitShape) {
        ProcessMiss(self);
        return false;
    }
    CallThis<void>(VFUNC(self, 0x20), self, hit);

    CWeapon* weapon = self->weapon;
    if (IsCloseCombat(self) && !weapon->testFire && weapon->ped && PedOf(weapon)->classFlags == kClassPlayer) {
        JoltPlayer(PedOf(weapon));
    }

    if (CWeapon_GetClass_00603490(weapon) == kWeaponAmmo && self->typeData->streakFxId != 0) {
        Vec4 origin;
        const Vec4* start = CShot_GetOrigin_005FE480(self, &origin);
        Vec4 path = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&path, &hit->point, start);
        const float length = Vec3_Length_0060DA40(&path);
        weapon = self->weapon;
        if (!weapon->ped || PedOf(weapon)->classFlags != kClassPlayer) {
            Vec4 muzzle;
            CallThis<void>(VFUNC(weapon, 0x14), weapon, &muzzle, 1);
            Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&reach, self->direction, 100.0f);
            Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&end, &muzzle, &reach);
            PlaySwish(&muzzle, &end);
        }
        if (length > 2.0f) {
            CShot_CreateTracer_005FEA20(self, &path, length);
        }
    }

    if (hit->hitKind == kHitEntity) {
        CEntity* entity = hit->entity;
        if (self->weapon->testFire) {
            self->weapon->testHitEntity = entity;
            return false;
        }
        DamageEntity(self, hit, entity);
    } else if (self->weapon->testFire) {
        return false;
    }

    if (IsCloseCombat(self)) {
        const int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
        CShot_RegisterAISound_005FE620(self, self->weapon, material);
    }

    if (self->weapon->ped) {
        const CCollectable* item = ItemOf(self->weapon);
        const uint16_t itemMaterial = (uint16_t)TypeOf(item)->material;
        const CEntity* entity = hit->hitKind == kHitEntity ? hit->entity : nullptr;
        const uint16_t material = ColResult_t_GetMaterial_004DEBD0(hit);
        cDMAudio_ReportCollision_004C5570(&hit->point, item, entity, itemMaterial, material, 50.0f, 0.0f);
        AddMeleeMark(self, hit, item);
    } else if (hit->hitKind == kHitEntity) {
        const CEntity* entity = hit->entity;
        const uint16_t material = ColResult_t_GetMaterial_004DEBD0(hit);
        cDMAudio_ReportCollision_004C5570(&hit->point, nullptr, entity, 0, material, 50.0f, 0.0f);
    }

    Vec4 origin;
    const Vec4* start = CShot_GetOrigin_005FE480(self, &origin);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &hit->point, start);
    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};  // not normalised
    Vec3_Negate_0060D8C0(&back, &direction);
    NormaliseUnlessTiny(direction);

    if (CWeapon_GetClass_00603490(self->weapon) == kWeaponAmmo) {
        const Vec4 point = *(const Vec4*)&hit->point;
        const CCollectable* item = ItemOf(self->weapon);
        if (item && ((const CWeaponCollectableTypeData*)item->typeData)->shellsFired != 0) {
            LeaveProjectile(self, hit, &direction);
        } else {
            AddBulletHole(self, hit, &point, &back, holeSize);
        }
    } else if (IsMeleeWeapon(self->weapon)) {
        ProcessHeldItemHit(self, hit);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// Hits on characters

// A heavy blow on a dead hunter knocks his head off if the attacker is near and not in line with him.
static inline void TryChopHead(CShot* self, CPed* ped)
{
    if (!self->weapon->collectable) {
        return;
    }
    CWeapon* weapon = self->weapon;
    const CWeaponCollectableTypeData* itemType = (const CWeaponCollectableTypeData*)ItemOf(weapon)->typeData;
    if (!IsMeleeWeapon(weapon) || itemType->headChopCorpse == 0) {
        return;
    }
    if (((uint8_t)ped->classFlags & kClassHunter) != kClassHunter || ped->health > 0.0f) {
        return;
    }
    const CPedHead* head = ped->head;
    if (AT(int32_t, head, 0x1C0) != 0 || head->hidden != 0) {
        return;
    }
    const CPed* attacker = PedOf(self->weapon);
    Vec4 toHead;
    Vec3Sub_00415CA0(&toHead, LocalRow(head, 3), LocalRow(attacker, 3));
    const float distance = Vec3_Length_0060DA40(&toHead);
    const float facing = Vec3_Dot_0060D8E0(LocalRow(ped, 2), LocalRow(attacker, 2));
    if (g_HeadChopReach_006D94EC > distance && g_HeadChopFacing_006D956C > facing
        && -g_HeadChopFacing_006D956C < facing) {
        const Vec4 velocity = {0.0f, 1.0f, 0.0f, 0.0f};
        CPed_CreateSeveredHead_004F7C50(ped, &velocity);
    }
}

// Throws up to two drops of blood away from the attacker; they leave pools where they land.
static inline void ThrowBloodDrops(CShot* self, CPed* ped)
{
    const float speed = g_BloodDebrisSpeed_006D9A94;
    const float restTimer = RandomFloatInRange_0057DC70(0.5f, 1.5f);
    const Vec4 maxSpin = {50.0f, 50.0f, 50.0f, 0.0f};

    Vec4 victim = *LocalRow(ped, 3);
    Vec4 attacker = *LocalRow(PedOf(self->weapon), 3);
    victim.z += g_BloodDebrisHeight_006D9A90;  // both, so it makes no difference
    attacker.z += g_BloodDebrisHeight_006D9A90;
    Vec4 difference;
    Vec4 away = *Vec3Sub_00415CA0(&difference, &victim, &attacker);
    Vec3Normalise_0041A840(&away);
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&side, &away, &g_AxisY_006B3228);
    Matrix matrix;
    Sub_00476DE0(&matrix);
    Matrix_SetIdentity_0057E390(&matrix);

    const int32_t count = RandomIntInRange_0057DBB0(0, 2);
    for (int32_t i = 0; i < count; i++) {
        Vec4 velocity = away;
        const float up = RandomFloatInRange_0057DC70(1.0f, 1.7f);
        Vec4 upward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&upward, &g_AxisY_006B3228, up);
        Vec3_Add_0060D800(&velocity, &velocity, &upward);
        const float sideways = RandomFloatInRange_0057DC70(-0.4f, 0.4f);
        Vec4 sideward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&sideward, &side, sideways);
        Vec3_Add_0060D800(&velocity, &velocity, &sideward);
        Vec3_Scale_0060D860(&velocity, &velocity, speed);

        DebrisSource source = {};
        source.isWeapon = IsClass(ped, kClassWeapon);
        source.ownerIsPlayer = IsClass(ped, kClassPlayer);
        source.flag2 = false;
        source.soundEntityId = ped->soundEntityId;

        CDebris_t* drop = (CDebris_t*)Mem_Alloc_00580ED0(0xEC);
        if (drop) {
            drop = CDebris_t_CDebris_t_005ED660(drop, kDebrisBlood, &source, g_BloodDebrisClump_0075866C,
                LocalRow(ped, 3), &matrix, &velocity, &maxSpin, 0.026f, 0.0f, 0.0f, restTimer, 0.0f,
                (void*)&AddBloodPool_005FE4D0, false);
        }
        if (!CEffectManager_t_AddDebris_005F4140(drop) && drop) {
            CDebris_t_Destructor_005ECCB0(drop);
            Mem_Free_00580EF0(drop);
        }
    }
}

// The spray of blood on the bone that was hit, and the splat on the screen if it was the player.
static inline void CreateBloodFx(CShot* self, CPed* ped)
{
    Matrix* boneMatrix = BloodSplatConfig_t_GetBoneMatrix_00596720(BloodSplatConfig_t_GetSingleton_007CD9C0(), ped);

    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&back, self->direction);
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    const float upness = Vec3_Dot_0060D8E0(&back, &g_AxisY_006B3228);
    if (fabs(upness) == 1.0f) {
        Matrix_SetIdentity_0057E390(&matrix);
    } else {
        Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&right, &back, &g_AxisY_006B3228);
        Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&up, &back, &right);
        Row(matrix, 1) = back;
        Row(matrix, 2) = up;
        Vec4 left = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&left, &right);
        Row(matrix, 0) = left;
    }
    if (CShot_IsMelee_005FE430(self)) {
        Row(matrix, 3) = g_ZeroVector_0076CAC0;
    } else {
        Row(matrix, 3) = *BloodSplatConfig_t_GetPosition_00595C20(BloodSplatConfig_t_GetSingleton_007CD9C0());
    }

    // From world axes to those of the bone.
    Matrix toBone = {};
    toBone.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&toBone, boneMatrix, false);
    Row(toBone, 3) = g_ZeroVector_0076CAC0;
    Matrix_Multiply_00403418(&matrix, &matrix, &toBone);

    const int32_t numSlots = sizeof(ped->decals) / sizeof(ped->decals[0]);
    int32_t slot = 0;
    while (slot < numSlots && ped->decals[slot]) {
        slot++;
    }
    if (slot >= numSlots) {
        return;
    }

    const CShotTypeData* type = self->typeData;
    word_t blueprint = (word_t)type->characterHitFxId;
    if (ped->classFlags == kClassPlayer && type->playerHitFxId != 0) {
        blueprint = (word_t)type->playerHitFxId;
    }
    FxSystem_t* fx = FxManager_t_CreateFxSystemFromBP_0057A360(
        &g_FxManager_0076BF38, (FxSystemBP_t*)blueprint, &matrix, boneMatrix, 0);
    if (fx) {
        FxSystem_t_PlayAndKill2_0057C8C0(fx);
        ped->decals[slot] = fx;
    }

    if (ped->classFlags == kClassPlayer) {
        const Vec4 headPosition = WorldPosition(CPed_GetBoneNode_004F7E00(ped, kBoneHead));
        ScreenSplatPool_t_AddSplat_005B78B0(&g_ScreenSplatPool_0077D788, &headPosition, 1.0f, 1);
    }
}

// The shot hit a character on the given bone; line is the shot's path if the caller has it (only
// used to stick a crossbow's bolt in). Returns true if the character took the hit.
// @fn 0x0042B0B6 al(ecx,s0,s1,s2)
extern "C" bool CShot_ProcessPedHit_0042B0B6(CShot* self, CPed* ped, int32_t boneId, ColLine_t* line)
{
    if (self->weapon->testFire) {
        self->weapon->testHitEntity = ped;
        return false;
    }
    if (IsMeleeWeapon(self->weapon)) {
        CPed* attacker = PedOf(self->weapon);
        if (attacker && attacker->classFlags == kClassPlayer) {
            JoltPlayer(attacker);
        }
    }

    Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, boneId);
    const Vec4 bonePosition = WorldPosition(bone);
    Vec4 origin;
    const Vec4* start = CShot_GetOrigin_005FE480(self, &origin);
    Vec4 path = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&path, &bonePosition, start);
    const float length = Vec3_Length_0060DA40(&path);
    if (CWeapon_GetClass_00603490(self->weapon) == kWeaponAmmo && self->typeData->streakFxId != 0 && length > 2.0f) {
        CShot_CreateTracer_005FEA20(self, &path, length);
    }

    const CEntity* striker = ItemOf(self->weapon);
    if (!IsCrossbow(self->weapon) && self->weapon->ped) {
        const bool isQuiet = ped->tranqHits != 0 || (ped->pedFlags & kPedFlag4000000);
        TriggerAiSound(isQuiet ? kAiSoundImpact1B : kAiSoundImpact17, self->weapon->ped);
    }
    if (!striker) {
        striker = PedOf(self->weapon);
    }
    if (striker) {
        cDMAudio_ReportCollision_004C5570(&bonePosition, striker, ped, (uint16_t)TypeOf(striker)->material,
            (uint16_t)TypeOf(ped)->material, 50.0f, 0.0f);
    }

    const CCollectable* item = ItemOf(self->weapon);
    if (item && CCollectable_GetType_00526960(item) == kItemCrossbow && line) {
        Vec4 direction;
        Vec3Sub_00415CA0(&direction, &line->End, &line->Start);
        Vec3Normalise_0041A840(&direction);
        ColSphere_t mouth;
        ColSphere_t_Constructor_00414AE0(&mouth);
        void* zone;  // HitZone_t starts like a ColSphere_t
        if (boneId == kBoneHead) {
            CPedHead_GetMouthSphere_005230B0(ped->head, &mouth);
            zone = &mouth;
        } else {
            zone = CPed_GetHitZoneData_004F9C00(ped, boneId);
        }
        ColResult_t hit;
        ColResult_t_Constructor_004DEB10(&hit);
        float distance = 3.4028234663852886e+38f;
        if (Line_HitSphere_004D88E0(line, zone, &hit, &distance)) {
            hit.hitShapeType = kShapeSphere;
            hit.hitShape = zone;
            CWeaponCollectable_CreateHitFx_00529D40(
                (CWeaponCollectable*)self->weapon->collectable, &direction, ped, bone, boneId, &hit);
        }
    }

    const bool tookHit = CallThis<int32_t>(VFUNC(ped, 0x204), ped, self, boneId, 0) != 0;
    if (!tookHit) {
        if (IsCrossbow(self->weapon)) {
            TriggerAiSound(kAiSoundImpact1B, self->weapon->ped);
        }
        return false;
    }
    if (IsCrossbow(self->weapon)) {
        if (ped->health > 0.0f) {
            TriggerAiSound(kAiSoundPedHurt, ped);
        } else {
            TriggerAiSound(kAiSoundImpact1B, self->weapon->ped);
        }
    }

    TryChopHead(self, ped);

    // The original works out where the shot came from here but nothing uses the result.
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    if (IsMeleeWeapon(self->weapon)) {
        const Vec4* position = LocalRow(ped, 3);
        Vec4 meleeOrigin;
        const Vec4* from = CShot_GetOrigin_005FE480(self, &meleeOrigin);
        Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&difference, position, from);
        direction = difference;
        if (!CPedBodyAnim_t_IsFallenOrDying_00427261(ped->m_pBodyAnim) && ped->health > 0.0f) {
            ThrowBloodDrops(self, ped);
        }
    } else if (Vec3_LengthSquared_0060DA30(self->direction) < 0.0001f) {
        const Vec4* position = LocalRow(ped, 3);
        Vec4 shotOrigin;
        Vec4 difference;
        direction = *Vec3Sub_00415CA0(&difference, position, CShot_GetOrigin_005FE480(self, &shotOrigin));
        direction.y = 0.0f;
    } else {
        direction = *(const Vec4*)self->direction;
    }
    NormaliseUnlessTiny(direction);

    const bool blocked = CPed_IsBlockingWithWeapon_00500D50(ped) && CShot_IsMelee_005FE430(self);
    if (!blocked && self->typeData->characterHitFxId != 0) {
        CreateBloodFx(self, ped);
    }
    return true;
}
