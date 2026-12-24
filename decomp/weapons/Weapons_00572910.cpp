// Weapons and what they fire: which gun or blade the inventory offers first, the traces of the
// free aim, gas puddles, shots (CShot, CProjectileShot, CAreaShot), the constructors and muzzle
// positions of the weapon classes, and reading the weapon types' values.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAreaShot.h"
#include "mh2/classes/CAreaShotTypeData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableResponder.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CMeleeWeapon.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/DecalType_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/GasPuddle.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

extern "C" {
extern uint8_t vt_CWeapon_0066D024[];
extern uint8_t vt_CAmmoWeapon_0066D084[];

extern int32_t g_WeaponPriority_0075CF20[4];  // inventory slot numbers
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern int32_t g_Unknown_007894A4;  // set when a level starts without a player
extern float g_FrameTime_006ECE68;  // seconds
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int16_t g_MaterialTypes_0077E918[];              // material id to material type
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type
extern DecalType_t g_DecalTypes_0078FCA0[];
extern int32_t g_NextGasPuddle_0076E600;
extern CTypeData g_GasPuddleTypeData_0076F0A0;
extern uint32_t g_GasPuddleTypeDataGuard_0076F21C;  // bit 0: constructed
extern uint8_t g_AiSoundManager_006E4B28[];
extern PtrList_t g_ActiveShots_00797F88;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_WeaponTypesFileName_007595FC;

// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x004D0DA0 st0(s0,s1)
float Float_Max_004D0DA0(float a, float b);
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);

// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FE030 eax(ecx,s0:b)
String_t* String_t_AppendChar_005FE030(String_t* self, char c);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005B6F40 eax(s0)
const String_t* ReturnArgument_005B6F40(const String_t* value);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D59C0 eax(ecx)
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
// @abi 0x004D5C20 eax(ecx,s0,s1,s2,s3)
int32_t ColLine_t_HitEntitiesAll_004D5C20(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                          int32_t boundsOnly);
// @abi 0x004D6680 eax(ecx,s0,s1)
int32_t ColLine_t_FindClosestHitDefault_004D6680(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004945B0 eax(ecx,s0)
ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005BC090 eax(s0)
Clump_t* Clump_t_CreateWithFrame_005BC090(const Vec4* position);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);

// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x004ED3A0 eax(ecx,s0)
CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, uint32_t classId);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F9C30 eax(ecx,s0,s1,s2,s3)
int32_t CPed_TestHitZones_004F9C30(CPed* self, void* sphere, float distance, int32_t* boneId, int32_t byPlayer);

// @abi 0x00536390 void(ecx,s0)
void EnvironmentalExecution_Spawn_00536390(EnvironmentalExecution* self, word_t a1);
// @abi 0x00419B70 eax(s0)
void* Graph_FindNearestNode_00419B70(const Vec4* position);
// @abi 0x0059A360 void(ecx)
void GasPuddle_StartGrowing_0059A360(GasPuddle* self);
// @abi 0x0059A3A0 void(ecx)
void GasPuddle_StopGrowing_0059A3A0(GasPuddle* self);
// @abi 0x005A09E0 eax(ecx,s0)
void* GasPuddle_Ctor_005A09E0(GasPuddle* self, CTypeData* typeData);
void StaticDtorGasPuddleTypeData_00636C40();
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green,
                               int32_t blue, int32_t alpha, float depth, int32_t type, bool a13, float a14,
                               float a15);
// @abi 0x005F3870 eax(s0)
CSpecialEffect* CEffectManager_t_CreateFromTemplate_005F3870(CSpecialEffect* effectTemplate);

// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00603500 eax(ecx,s0,s1)
Vec4* CWeapon_GetMuzzlePosition_00603500(CWeapon* self, Vec4* out, int32_t exact);
// @abi 0x006037C0 void(ecx,s0)
void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x006038C0 eax(ecx)
uint32_t CAmmoWeapon_GetMaxAmmo_006038C0(CAmmoWeapon* self);
// @abi 0x005FEBF0 al(ecx,s0,s1)
bool CShot_ProcessWorldHit_005FEBF0(CShot* self, ColResult_t* hit, float a2);
// @abi 0x006053E0 eax(s0)
CShot* CWeaponManager_t_CreateShot_006053E0(const String_t* typeName);
// @abi 0x00605060 eax(s0)
CWeaponTypeData* CWeaponManager_t_FindWeaponType_00605060(const String_t* name);
}

// CEntity::classFlags
enum : uint32_t {
    kClassPlayer = 0x20F,
    kClassWeapon = 0x3001,
    kClassResponder = 0x7001,  // has a CCollectableResponder
};

// CEntity::flags
enum : uint32_t { kEntityForcedRender = 0x10 };

// CTypeData::flags
enum : uint32_t { kTypeSmashable = 0x10 };

// CWeaponTypeData::weaponClass
enum : int32_t {
    kWeaponMelee = 0,
    kWeaponMeleeKick = 1,
    kWeaponThrowing = 2,
    kWeaponAmmo = 3,
};

// ColResult_t::hitKind for an entity
enum : int32_t { kHitEntity = 8 };

// Slots of CInventory used by the weapon priority
enum : int32_t {
    kSlot1 = 1,
    kSlot2 = 2,
    kSlot4 = 4,
    kNoSlot = 0,
};

enum : int32_t {
    kDecalShadow = 8,
    kBoneMuzzle = 0x432,  // the bone the player's shots start from
    kCollectableChainsaw = 0x6E,
    kPedAiming = 0x200,           // CPed::pedFlags
    kPedStateE = 0xE,             // CPed::pedState
    kBodyWallFire = 0x37,         // CPedBodyAnim_t::currentState
};

// The frame's length in seconds, never zero or negative.
static inline float FrameTimeOrMinimum()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline const Vec4* Row(const Matrix* matrix, int row)
{
    return (const Vec4*)matrix->m[row];
}

static inline const Vec4* PositionOf(const CEntity* entity)
{
    return Row(&((Clump_t*)entity->clump)->rootFrame->local, 3);
}

static inline const Matrix* UpdatedWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// ---------------------------------------------------------------------------------------------
// Inventory

// The weapon in an inventory slot, or null when the slot is empty or holds something else.
static inline CWeapon* WeaponInSlot(const CInventory* inventory, int32_t slot)
{
    CEntity* item = (CEntity*)inventory->slots[slot];
    if (item == nullptr || item->classFlags != kClassWeapon) {
        return nullptr;
    }
    return (CWeapon*)((CWeaponCollectable*)item)->primaryShot;
}

static inline bool IsGun(CWeapon* weapon)
{
    return weapon != nullptr && CWeapon_GetClass_00603490(weapon) == kWeaponAmmo;
}

static inline bool HasAmmo(CWeapon* weapon)
{
    CAmmoWeapon* gun = (CAmmoWeapon*)weapon;
    return gun->reserveAmmo != 0 || gun->clipAmmo != 0;
}

static inline bool IsMelee(CWeapon* weapon)
{
    return weapon != nullptr && (CWeapon_GetClass_00603490(weapon) == kWeaponMelee ||
                                 CWeapon_GetClass_00603490(weapon) == kWeaponMeleeKick);
}

// Lists the slots of up to three things to fight with, best first: loaded guns, melee weapons,
// slot 4, then empty guns. The list's positions are filled in the order 3, 0, 1; position 2 always
// holds slot 3.
// @fn 0x00572910 void(ecx)
extern "C" void CInventory_BuildWeaponPriority_00572910(CInventory* self)
{
    static const int32_t kFillOrder[3] = {3, 0, 1};

    g_WeaponPriority_0075CF20[0] = kNoSlot;
    g_WeaponPriority_0075CF20[1] = kNoSlot;
    g_WeaponPriority_0075CF20[2] = 3;
    g_WeaponPriority_0075CF20[3] = kNoSlot;

    int32_t count = 0;

    CWeapon* weapon = WeaponInSlot(self, kSlot1);
    if (IsGun(weapon) && HasAmmo(weapon)) {
        g_WeaponPriority_0075CF20[kFillOrder[count++]] = kSlot1;
    }
    weapon = WeaponInSlot(self, kSlot2);
    if (IsGun(weapon) && HasAmmo(weapon)) {
        g_WeaponPriority_0075CF20[kFillOrder[count++]] = kSlot2;
        if (count == 3) {
            return;
        }
    }

    if (IsMelee(WeaponInSlot(self, kSlot1))) {
        g_WeaponPriority_0075CF20[kFillOrder[count++]] = kSlot1;
        if (count == 3) {
            return;
        }
    }
    if (IsMelee(WeaponInSlot(self, kSlot2))) {
        g_WeaponPriority_0075CF20[kFillOrder[count++]] = kSlot2;
        if (count == 3) {
            return;
        }
    }

    if (self->slots[kSlot4] != nullptr) {
        g_WeaponPriority_0075CF20[kFillOrder[count++]] = kSlot4;
        if (count == 3) {
            return;
        }
    }

    weapon = WeaponInSlot(self, kSlot1);
    if (IsGun(weapon) && !HasAmmo(weapon)) {
        g_WeaponPriority_0075CF20[kFillOrder[count++]] = kSlot1;
        if (count == 3) {
            return;
        }
    }
    weapon = WeaponInSlot(self, kSlot2);
    if (IsGun(weapon) && !HasAmmo(weapon)) {
        g_WeaponPriority_0075CF20[kFillOrder[count]] = kSlot2;
    }
}

// ---------------------------------------------------------------------------------------------
// Free aim

// FreeAim_t fields the header does not have yet.
static inline CWeapon* AimWeapon(FreeAim_t* self)
{
    return AT(CWeapon*, self, 0x60);
}
static inline const Vec4* AimStart(FreeAim_t* self)
{
    return &AT(Vec4, self, 0x64);
}

// Does the hit's material stop a shot (not a fence, foliage and so on)?
static inline bool MaterialStopsShot(ColResult_t* hit)
{
    int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
    return g_MaterialStopsFilteredLine_0066A7F8[g_MaterialTypes_0077E918[material]] != 0;
}

// Traces the aim line through the world. The nearest hit that stops a shot goes to *result and
// its distance to *distance. Returns whether *result holds a hit.
// @fn 0x00592C90 eax(ecx,s0,s1,s2)
extern "C" int32_t FreeAim_t_TraceWorld_00592C90(FreeAim_t* self, ColResult_t* result, float range, float* distance)
{
    Vec4 start = *AimStart(self);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, (const Vec4*)&self->direction, range);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &offset);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ClearQueryResults_004DD7B0();
    if (ColLine_t_HitWorldAll_004D59C0(&line) != 0) {
        SortQueryResults_004DD7E0();
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            if (MaterialStopsShot(g_QueryResults_00705268[i])) {
                CopyStruct54_004945B0(result, g_QueryResults_00705268[i]);
                *distance = (float)sqrt(result->distance);  // it was squared
                break;
            }
        }
    }
    return result->hitShape != nullptr;
}

// The same for entities, leaving out the shooter and smashable things. Original bug: a hit that
// is not on an entity would read through null.
// @fn 0x00592DC0 eax(ecx,s0,s1,s2)
extern "C" int32_t FreeAim_t_TraceShot_00592DC0(FreeAim_t* self, ColResult_t* result, float range, float* distance)
{
    Vec4 start = *AimStart(self);
    ClearQueryResults_004DD7B0();
    CEntity* shooter = (CEntity*)AimWeapon(self)->ped;
    if (shooter != nullptr) {
        MarkIgnoreEntity_004D1040(shooter);
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, (const Vec4*)&self->direction, range);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &offset);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);

    uint32_t mask = 0x7210;
    if (String_t_Equals_005FDA80(&AimWeapon(self)->typeData->name, "heligun")) {
        mask = 0x7310;
    }
    ClearQueryResults_004DD7B0();
    ColLine_t_HitEntitiesAll_004D5C20(&line, mask, 1, 1, 0);
    SortQueryResults_004DD7E0();

    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        if (!MaterialStopsShot(g_QueryResults_00705268[i])) {
            continue;
        }
        ColResult_t* hit = g_QueryResults_00705268[i];
        CEntity* entity = hit->hitKind == kHitEntity ? hit->entity : nullptr;
        if ((((CTypeData*)entity->typeData)->flags & kTypeSmashable) == 0) {
            CopyStruct54_004945B0(result, hit);
            *distance = (float)sqrt(result->distance);  // it was squared
            break;
        }
    }

    int32_t found = result->hitShape != nullptr;
    PopIgnoreEntity_004D1030();
    return found;
}

// Tests the aim against a ped's hit zones, for guns only. On a hit *boneId is the bone and
// *distance how far it is. A bone between the gun's minimum and maximum fire range is refused:
// only those nearer or farther count here.
// @fn 0x00592F60 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t FreeAim_t_GetShotTarget_00592F60(FreeAim_t* self, CPed* ped, float range, float* distance,
                                                    int32_t* boneId)
{
    if (CWeapon_GetClass_00603490(AimWeapon(self)) != kWeaponAmmo) {
        return 0;
    }
    int32_t byPlayer = AimWeapon(self)->ped == g_Player_00789490;
    if (CPed_TestHitZones_004F9C30(ped, nullptr, range, boneId, byPlayer) == 0) {
        return 0;
    }

    const Vec4* start = AimStart(self);
    Vec4 bonePosition = *Row(UpdatedWorldMatrix(CPed_GetBoneNode_004F7E00(ped, *boneId)), 3);
    Vec4 toBone;
    Vec3Sub_00415CA0(&toBone, &bonePosition, start);
    float boneDistance = Vec3_Length_0060DA40(&toBone);
    const CAmmoWeaponTypeData* type = (const CAmmoWeaponTypeData*)AimWeapon(self)->typeData;
    if (type->minFireRange < boneDistance && type->maxFireRange > boneDistance) {
        return 0;
    }

    const Matrix* bone = UpdatedWorldMatrix(CPed_GetBoneNode_004F7E00(ped, *boneId));
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, Row(bone, 3), start);
    *distance = Vec3_Length_0060DA40(&difference);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Gas puddles

// Sets the puddle up where it was spawned: the area in which the execution can be started, the
// nearest navigation node, and the decal it is drawn with.
// @fn 0x0059A3B0 void(ecx,s0)
extern "C" void GasPuddle_Place_0059A3B0(GasPuddle* self, word_t a1)
{
    EnvironmentalExecution_Spawn_00536390(self, a1);

    // The execution's cylinder: centre, radius and height.
    AT(Vec4, self, 0x1CC) = *PositionOf(self);
    self->executionType = 0x16;
    AT(float, self, 0x1DC) = 1.3f;
    AT(float, self, 0x1E0) = 2.0f;

    self->navNode = Graph_FindNearestNode_00419B70(PositionOf(self));
    self->enabled = true;
    CEntity_SetDynamic_004E60D0(self);

    Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
    self->size = 0.02f;
    GasPuddle_StopGrowing_0059A3A0(self);
    self->angle = (float)(RandomFloat_00401040() * 359.0);

    g_DecalTypes_0078FCA0[kDecalShadow].alpha = 0;
    self->shadowIndex = CDecals_t_Add_005E6190(PositionOf(self), &up, nullptr, 2.7f, 2.7f, self->angle, self->angle,
                                               -1, -1, -1, -1, 0.0f, kDecalShadow, true, 1.0f, 90.0f);
    GasPuddle_StartGrowing_0059A360(self);
}

// Pours a new puddle a step in front of a position. There are three at most, "gaspuddle0" to
// "gaspuddle2": a new one replaces the oldest. Original bug: running out of memory is not checked.
// @fn 0x005A0AD0 void(s0,s1)
extern "C" void CreateGasPuddle_005A0AD0(const Vec4* position, float heading)
{
    String_t name;
    String_t_String_t_005FDE50(&name, "gaspuddle");
    String_t_AppendChar_005FE030(&name, (char)(g_NextGasPuddle_0076E600 + '0'));
    g_NextGasPuddle_0076E600 = (g_NextGasPuddle_0076E600 + 1) % 3;

    CEntity* oldPuddle = FindEntityByName_004EC530(name.text);
    if (oldPuddle != nullptr) {
        CallThis<void>(VFUNC(oldPuddle, 0x0), oldPuddle, (int32_t)1);  // delete it
    }

    // The type data is a static of this function, made on the first call.
    if ((g_GasPuddleTypeDataGuard_0076F21C & 1) == 0) {
        g_GasPuddleTypeDataGuard_0076F21C |= 1;
        CTypeData_Constructor_004ED3A0(&g_GasPuddleTypeData_0076F0A0, 0x80000001);
        atexit(StaticDtorGasPuddleTypeData_00636C40);
    }
    g_GasPuddleTypeData_0076F0A0.flags |= 8;
    g_GasPuddleTypeData_0076F0A0.hasModel = false;
    g_GasPuddleTypeData_0076F0A0.hasCollisionData = false;

    void* memory = Mem_Alloc_00580ED0(sizeof(GasPuddle));
    GasPuddle* puddle =
        memory != nullptr ? (GasPuddle*)GasPuddle_Ctor_005A09E0((GasPuddle*)memory, &g_GasPuddleTypeData_0076F0A0)
                          : nullptr;

    Vec4 place = *position;
    float angle = (float)((double)heading * 3.1415927410125732 / 180.0);
    float sine = (float)sin(angle);
    place.x = (float)((double)sine * 0.6f + place.x);
    float cosine = (float)cos(angle);
    place.z = (float)((double)cosine * 0.6f + place.z);
    place.y = (float)((double)place.y + 0.1f);

    Clump_t* clump = Clump_t_CreateWithFrame_005BC090(&place);
    CallThis<void>(VFUNC(puddle, 0xC), puddle, clump);
    Clump_t_Destroy_005BC140(clump);
    CEntity_SetName_004E1D10(puddle, name.text);
    puddle->flags &= ~(uint32_t)kEntityForcedRender;

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&matrix);
    *(Vec4*)matrix.m[3] = place;
    CallThis<void>(VFUNC(puddle, 0x40), puddle, &matrix);

    String_t_Dtor_005FDB40(&name);
}

// ---------------------------------------------------------------------------------------------
// Shots

// Tells the AI that a shot has struck something, depending on what fired it and on what it
// struck. Nothing for material 13 or a weapon without an owner.
// @fn 0x005FE620 void(ecx,s0,s1:w)
extern "C" void CShot_RegisterAISound_005FE620(CShot* self, CWeapon* weapon, int16_t material)
{
    enum { kAiSoundImpact16 = 0x16, kAiSoundImpact17 = 0x17, kAiSoundImpact1B = 0x1B };

    if (material == 0xD) {
        return;
    }
    void* shooter = weapon->ped;
    if (shooter == nullptr) {
        return;
    }
    CCollectable* item = (CCollectable*)weapon->collectable;
    bool isItem10 = item != nullptr && CCollectable_GetType_00526960(item) == 0x10;

    int32_t sound;
    int32_t shotClass = self->typeData->shotClass;
    if (shotClass == 3 || shotClass == 1) {
        sound = isItem10 ? kAiSoundImpact17 : kAiSoundImpact16;
    } else if (shotClass == 2) {
        sound = material == 4 || material == 9 ? kAiSoundImpact1B : kAiSoundImpact17;
    } else {
        return;
    }
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, sound, shooter, 1, 1);
}

// The responder of the object in flight, or null when it has none.
static inline CCollectableResponder* ResponderOf(void* entity)
{
    if ((((CEntity*)entity)->classFlags & kClassResponder) != kClassResponder) {
        return nullptr;
    }
    return ((CCollectableResponderInterface*)entity)->responder;
}

static inline bool IsAwake(void* entity)
{
    return ((CPointMassPhysics*)((CEntity*)entity)->physics)->isAwake != 0;
}

// Each frame of a thrown object: lets its responder work, and tells it when the time is up, or
// else when the shot's entity has come to rest. A time of -1 never runs out.
// @fn 0x005FE810 void(ecx)
extern "C" void CProjectileShot_Update_005FE810(CProjectileShot* self)
{
    CCollectableResponder* responder = ResponderOf(self->hitEntity);
    if (responder != nullptr) {
        CallThis<void>(VFUNC(responder, 0x24), responder);
    }
    if (self->timeLeft != -1.0f) {
        self->timeLeft -= FrameTimeOrMinimum();
    }

    if (self->timeLeft != -1.0f && self->timeLeft <= 0.0f) {
        responder = self->hitEntity != nullptr ? ResponderOf(self->hitEntity) : nullptr;
        if (responder != nullptr) {
            CallThis<void>(VFUNC(responder, 0x34), responder);
        }
        return;
    }
    if (!IsAwake(self->shotEntity)) {
        responder = ((CCollectableResponderInterface*)self->hitEntity)->responder;
        CallThis<void>(VFUNC(responder, 0x38), responder);
    }
}

// The area reaches further while the weapon keeps firing (growing is set again each time). After
// that the reach runs on to its full time, then timeLeft runs down and the shot stops.
// @fn 0x005FE8B0 void(ecx)
extern "C" void CAreaShot_Update_005FE8B0(CAreaShot* self)
{
    const CAreaShotTypeData* type = (const CAreaShotTypeData*)self->typeData;
    if (self->growing != 0) {
        self->timeLeft = FrameTimeOrMinimum() + self->timeLeft;
        if (self->timeLeft >= type->expansionTime) {
            self->timeLeft = type->expansionTime;
        }
        self->reachTime = self->timeLeft;
    } else if (type->expansionTime == self->reachTime) {
        self->timeLeft -= FrameTimeOrMinimum();
        if (self->timeLeft <= 0.0f) {
            self->timeLeft = 0.0f;
        }
    } else {
        self->reachTime = FrameTimeOrMinimum() + self->reachTime;
        if (self->reachTime >= type->expansionTime) {
            self->reachTime = type->expansionTime;
        }
    }

    if (self->timeLeft == 0.0f) {
        CallThis<void>(VFUNC(self, 0xC), self, (int32_t)1);  // stop
    } else {
        CallThis<int32_t>(VFUNC(self, 0x14), self);  // fire
    }
    self->growing = 0;
}

// Draws the streak of a bullet: a piece of random length, starting a random way down the path
// from the muzzle.
// @fn 0x005FEA20 void(ecx,s0,s1)
extern "C" void CShot_CreateTracer_005FEA20(CShot* self, const Vec4* path, float length)
{
    // The type's streakFxId holds the effect's template.
    CParticleEffect* effect =
        (CParticleEffect*)CEffectManager_t_CreateFromTemplate_005F3870(AT(CSpecialEffect*, self->typeData, 0xB4));

    Vec4 direction = *path;
    bool isTiny = fabs(direction.x) <= 0.00001f && fabs(direction.y) <= 0.00001f && fabs(direction.z) <= 0.00001f;
    if (!isTiny) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }
    *(Vec4*)effect->direction = direction;

    float distance = RandomFloatInRange_0057DC70((float)((double)length * 0.03f), (float)((double)length * 0.3f));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &direction, distance);
    Vec4 muzzleBuffer;
    CWeapon* weapon = self->weapon;
    const Vec4* muzzle = CallThis<const Vec4*>(VFUNC(weapon, 0x14), weapon, &muzzleBuffer, (int32_t)0);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, muzzle, &offset);
    *(Vec4*)effect->position = start;

    effect->width = RandomFloatInRange_0057DC70((float)((double)length * 0.6f), (float)((double)length * 0.95f));
    CallThis<void>(VFUNC(effect, 0x10), effect);
}

// Fires the area: works out the stretch the area covers now, ahead of the weapon. The original
// then does nothing with it and passes on an empty hit. Returns 0 for a type without damage.
// @fn 0x00600E40 eax(ecx)
extern "C" int32_t CAreaShot_Fire_00600E40(CAreaShot* self)
{
    const CAreaShotTypeData* type = (const CAreaShotTypeData*)self->typeData;
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    const Matrix* matrix = self->weapon->matrix;
    if (type->damage == 0.0f) {
        return 0;
    }

    float nearPart = (float)(((double)self->reachTime - self->timeLeft) / type->expansionTime);
    float farPart = self->reachTime / type->expansionTime;

    Vec4 axisZ = {0.0f, 0.0f, 1.0f, 0.0f};
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&direction, &axisZ, matrix);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &direction, type->size * nearPart);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, Row(matrix, 3), &offset);

    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &direction, type->size * farPart);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &offset);

    return CShot_ProcessWorldHit_005FEBF0(self, &hit, 0.0f);
}

// Ends the flight. The stand-in entity is hidden and let go; the thrown object either appears in
// its place (putBack) or is switched off as well.
// @fn 0x006032D0 void(ecx,s0)
extern "C" void CProjectileShot_Stop_006032D0(CProjectileShot* self, int32_t putBack)
{
    if (self->detached == 0) {
        Matrix place = {};
        place.m[3][3] = 1.0f;

        CEntity* shotEntity = (CEntity*)self->shotEntity;
        if (shotEntity != nullptr) {
            Matrix_t_operatorAssign_004ADEE0(&place, UpdatedWorldMatrix(((Clump_t*)shotEntity->clump)->rootFrame));
            ((CEntity*)self->shotEntity)->flags &= ~(uint32_t)kEntityForcedRender;
            CEntity_OnRemoved_004E4A00((CEntity*)self->shotEntity);
            AT(uint8_t, ((CEntity*)self->shotEntity)->collisionObject, 0x36) |= 1;
            self->shotEntity = nullptr;
        }

        if (putBack != 0) {
            void* physics = ((CEntity*)self->hitEntity)->physics;
            CallThis<void>(VFUNC(physics, 0x3C), physics);
            AT(int32_t, ((CEntity*)self->hitEntity)->collisionObject, 0x2C) = 0;
            CallThis<void>(VFUNC(self->hitEntity, 0x40), self->hitEntity, &place);
        } else {
            AT(uint8_t, ((CEntity*)self->hitEntity)->collisionObject, 0x36) |= 1;
        }

        if (self->listNode != nullptr) {
            LinkedList_t_Remove_004EBA80(&g_ActiveShots_00797F88, self->listNode);
        }
        self->listNode = nullptr;
    }
    self->timeLeft = 0.0f;
    self->detached = 1;
}

// ---------------------------------------------------------------------------------------------
// Weapons

// new CShot*[count], with the compiler's guard against overflow.
static inline CShot** NewShotArray(uint32_t count)
{
    uint64_t size = (uint64_t)count * sizeof(CShot*);
    if (size > 0xFFFFFFFFu) {
        size = 0xFFFFFFFFu;
    }
    return (CShot**)Mem_Alloc_00580ED0((word_t)size);
}

// Creates a shot of the named type as the weapon's next one.
static inline void AddShot(CWeapon* self, const String_t* typeName)
{
    CShot* shot = CWeaponManager_t_CreateShot_006053E0(typeName);
    self->shots[self->numShots] = shot;
    shot = self->shots[self->numShots];
    self->numShots++;
    CallThis<void>(VFUNC(shot, 0x10), shot, self);  // attach it to the weapon
}

static inline bool HasFirstShot(const CWeaponTypeData* type)
{
    return type->weaponClass != kWeaponAmmo && type->shotType1[0] != '\0';
}

// Creates the one or two shots the type names. A gun has its first kind of shot in its own pool
// instead.
// @fn 0x00603A80 eax(ecx,s0,s1)
extern "C" CWeapon* CWeapon_CWeapon_00603A80(CWeapon* self, CWeaponTypeData* type, void* collectable)
{
    self->typeData = type;
    self->collectable = collectable;
    self->vtable = (void**)vt_CWeapon_0066D024;
    self->ped = nullptr;
    self->listNode = nullptr;
    self->matrix = nullptr;
    AT(Vec4, self, 0x18) = {0.0f, 0.0f, 0.0f, 0.0f};
    self->shots = nullptr;
    AT(int32_t, self, 0x2C) = 0;
    self->currentShot = nullptr;
    self->direction[0] = 0.0f;
    self->direction[1] = 0.0f;
    self->direction[2] = 0.0f;
    self->direction[3] = 0.0f;
    self->testFire = 0;
    self->testHitEntity = nullptr;
    self->fired = 0;

    self->numShots = 0;
    if (HasFirstShot(self->typeData)) {
        self->numShots = 1;
    }
    if (self->typeData->shotType2[0] != '\0') {
        self->numShots++;
    }
    if (self->numShots != 0) {
        self->shots = NewShotArray(self->numShots);
        self->numShots = 0;
        if (HasFirstShot(self->typeData)) {
            AddShot(self, (const String_t*)&self->typeData->shotType1);
        }
        if (self->typeData->shotType2[0] != '\0') {
            AddShot(self, (const String_t*)&self->typeData->shotType2);
        }
    }
    return self;
}

// Where a blow starts: at the weapon while its owner fires from a wall, else above the
// owner's feet, lower in ped state 14. A kick uses the weapon's own position.
// @fn 0x00603C90 eax(ecx,s0,s1)
extern "C" Vec4* CMeleeWeapon_GetMuzzlePosition_00603C90(CMeleeWeapon* self, Vec4* out, int32_t exact)
{
    if (self->typeData->weaponClass == kWeaponMeleeKick) {
        CWeapon_GetMuzzlePosition_00603500(self, out, exact);
        return out;
    }

    CPed* ped = (CPed*)self->ped;
    float height;
    if ((int32_t)ped->pedState == kPedStateE) {
        height = 0.5f;
    } else if (self->matrix != nullptr &&
               (int32_t)((CPedBodyAnim_t*)ped->m_pBodyAnim)->currentState == kBodyWallFire) {
        *out = *Row(self->matrix, 3);
        return out;
    } else {
        height = 1.5f;
    }

    Vec4 offset = {0.0f, height, 0.0f, 0.0f};
    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(out, PositionOf(ped), &offset);
    return out;
}

// Where a throw starts: at the weapon, or above its owner when something is in the way between
// the two (so that nothing is thrown from inside a wall).
// @fn 0x00603D60 eax(ecx,s0,s1)
extern "C" Vec4* CThrowingWeapon_GetMuzzlePosition_00603D60(CThrowingWeapon* self, Vec4* out, int32_t exact)
{
    CEntity* ped = (CEntity*)self->ped;
    if (ped == nullptr) {
        CWeapon_GetMuzzlePosition_00603500(self, out, exact);
        return out;
    }

    Vec4 atWeapon = *Row(self->matrix, 3);
    Vec4 atPed = *PositionOf(ped);
    atPed.y = atWeapon.y;

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &atPed, &atWeapon);
    MarkIgnoreEntity_004D1040((CEntity*)self->ped);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 3.4028234663852886e+38f;
    bool isBlocked = ColLine_t_FindClosestHitDefault_004D6680(&line, &hit, &distance) != 0;
    *out = isBlocked ? atPed : atWeapon;
    PopIgnoreEntity_004D1030();
    return out;
}

// Adds a pool of the first kind of shot, as many as the type allows in flight.
// @fn 0x00603EA0 eax(ecx,s0,s1)
extern "C" CAmmoWeapon* CAmmoWeapon_CAmmoWeapon_00603EA0(CAmmoWeapon* self, CAmmoWeaponTypeData* type,
                                                         void* collectable)
{
    CWeapon_CWeapon_00603A80(self, type, collectable);
    self->fireDelay = 0.0f;
    self->reloadDelay = 0.0f;
    self->vtable = (void**)vt_CAmmoWeapon_0066D084;
    self->shotPool = nullptr;
    self->reserveAmmo = 0;
    self->clipAmmo = 0;
    self->nextShot = 0;
    AT(Vec4, self, 0x78) = {0.0f, 0.0f, 0.0f, 0.0f};
    self->spread = 0.0f;
    AT(int32_t, self, 0x8C) = 0;
    AT(int32_t, self, 0x98) = 0;
    AT(int32_t, self, 0x9C) = 0;
    AT(int32_t, self, 0xA0) = 0;
    AT(int32_t, self, 0xA4) = 0;
    AT(int32_t, self, 0xA8) = 0;
    self->flashEffect = nullptr;

    if (self->typeData->shotType1[0] != '\0') {
        self->shotPoolSize = (uint32_t)type->maxShots;
        self->shotPool = NewShotArray(self->shotPoolSize);
        for (uint32_t i = 0; i < self->shotPoolSize; i++) {
            self->shotPool[i] = CWeaponManager_t_CreateShot_006053E0((const String_t*)&type->shotType1);
            CShot* shot = self->shotPool[i];
            CallThis<void>(VFUNC(shot, 0x10), shot, (CWeapon*)self);  // attach it to the weapon
        }
    }
    return self;
}

// Takes the ammunition out of another gun, as much as fits. With refillClip the clip and the
// reserve are filled anew from the total; otherwise it all goes to the reserve, with a sound.
// Returns whether something stayed behind in the other gun.
// @fn 0x00603FF0 eax(ecx,s0,s1)
extern "C" int32_t CAmmoWeapon_MergeAmmo_00603FF0(CAmmoWeapon* self, CAmmoWeapon* other, int32_t refillClip)
{
    const CAmmoWeaponTypeData* type = (const CAmmoWeaponTypeData*)self->typeData;
    uint32_t maxReserve = ((uint32_t)type->maxClips - 1) * (uint32_t)type->clipAmmo;
    uint32_t left = 0;

    if (refillClip != 0) {
        uint32_t total = other->clipAmmo + other->reserveAmmo + self->clipAmmo + self->reserveAmmo;
        uint32_t maxAmmo = CAmmoWeapon_GetMaxAmmo_006038C0(self);
        if (total > maxAmmo) {
            left = total - maxAmmo;
            total = maxAmmo;
        }
        CAmmoWeapon_SetTotalAmmo_006037C0(self, total);
        CAmmoWeapon_SetTotalAmmo_006037C0(other, left);
        return left != 0;
    }

    uint32_t offered = other->clipAmmo + other->reserveAmmo;
    uint32_t reserve = self->reserveAmmo + offered;
    if (reserve > maxReserve) {
        left = reserve - maxReserve;
        reserve = maxReserve;
    }
    self->reserveAmmo = reserve;
    if (offered != left) {
        CAmmoWeapon_SetTotalAmmo_006037C0(other, left);
        cDMAudio_PlayFrontEndSound_004C5540(5, -1.0f);
    }
    return left != 0;
}

// Where a bullet starts. Without an owner, or when the exact place is asked for: at the weapon.
// For the player: at the camera while aiming (not with the chainsaw), else at a bone. For
// everybody else: at the position their aim keeps.
// @fn 0x006040A0 eax(ecx,s0,s1)
extern "C" Vec4* CAmmoWeapon_GetMuzzlePosition_006040A0(CAmmoWeapon* self, Vec4* out, int32_t exact)
{
    CPed* ped = (CPed*)self->ped;
    if (ped == nullptr || exact != 0) {
        CWeapon_GetMuzzlePosition_00603500(self, out, exact);
        return out;
    }

    Vec4 muzzle;
    if ((ped->classFlags & kClassPlayer) != kClassPlayer) {
        muzzle = AT(Vec4, ((CAutoPed*)ped)->m_pAim, 0x74);
    } else if ((ped->pedFlags & kPedAiming) != 0 && g_Unknown_007894A4 == 0 &&
               CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(ped)) !=
                   kCollectableChainsaw) {
        const Frame_t* cameraFrame = (const Frame_t*)((Camera_t*)((CPlayer*)self->ped)->camera)->frame;
        Vec4 cameraPosition = *Row(&cameraFrame->local, 3);
        Vec4 cameraDirection = *Row(&cameraFrame->local, 2);

        // The point on the camera's line nearest to the player. The original works it out and then
        // uses the camera's own position.
        Vec4 toPed;
        Vec3Sub_00415CA0(&toPed, PositionOf(ped), &cameraPosition);
        float ahead = Float_Max_004D0DA0(Vec3_Dot_0060D8E0(&toPed, &cameraDirection), 0.1f);
        Vec4 offset;
        Vec4 nearestPoint;
        VectorAdd_004308D0(&nearestPoint, &cameraPosition,
                           VectorScale_00430900(&offset, &cameraDirection, ahead));

        muzzle = *Row(GetSyncedMatrix_0044FB40((Frame_t*)g_Camera_00789488->frame), 3);
    } else {
        Vec4 atWeapon;
        float w = CWeapon_GetMuzzlePosition_00603500(self, &atWeapon, 0)->w;
        const Matrix* bone = UpdatedWorldMatrix(CPed_GetBoneNode_004F7E00((CPed*)self->ped, kBoneMuzzle));
        muzzle = *Row(bone, 3);
        muzzle.w = w;
    }
    *out = muzzle;
    return out;
}

// ---------------------------------------------------------------------------------------------
// Weapon types

// Gives every weapon type its values: one RECORD per type, each key handed to the type itself.
// The caller may have the file open already.
// @fn 0x00605120 void(s0:b)
extern "C" void CWeaponManager_t_LoadWeaponTypes_00605120(bool fileIsOpen)
{
    String_t section;
    String_t key;
    String_t path;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, &g_WeaponTypesFileName_007595FC);
    if (!fileIsOpen) {
        CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &path, 0);
    }

    while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section)) {
        CWeaponTypeData* type = CWeaponManager_t_FindWeaponType_00605060(&section);
        while (CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key)) {
            CallThis<void>(VFUNC(type, 0x4), type, &key);  // read this key's value
        }
    }

    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}
