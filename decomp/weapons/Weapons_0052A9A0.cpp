// Weapon items and what they do: dropping a held item, the constructor and destructor of
// CWeaponCollectable, the fired or thrown shot entity (contact marks, tumbling, coming to rest),
// the readers of the execution and blood decal scripts, and the target search of the free aim.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/BloodSplatList_t.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CMeleeWeapon.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/String_t.h"

// Node of the list of all entities.
struct EntityNode {
    CEntity* entity;
    EntityNode* prev;
    EntityNode* next;
};

enum { kExecutionWeaponNames = 86, kMouseGestureNames = 10 };

extern "C" {
extern uint8_t vt_CWeaponCollectable_00660D0C[];

extern EntityNode* g_EntityListHead_00757628;
extern EntityNode* g_EntityListIter_00757630;
extern int32_t g_LightsChanged_00788BE0;
extern FixedPool_t g_FramePool_00788BC4;
extern const Vec4 g_AxisY_006B3228;
extern float g_FrameTime_006ECE68;  // seconds
extern const char* g_ScriptCursor_0075B0E0;
extern char g_ScriptToken_0075A448[];
extern const char* g_ExecutionWeaponNames_006D1870[kExecutionWeaponNames];  // "BAG", "SHARD", ...
extern const char* g_MouseGestureNames_006D19C8[kMouseGestureNames];        // "MOUSE_NONE", "MOUSE_RIGHT", ...
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern BloodSplatConfig_t* g_BloodSplatConfig_0076DFBC;
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern float g_CrosshairDepth_0075B124;

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00527200 void(ecx)
void CCollectable_DisableLightCone_00527200(CCollectable* self);
// @abi 0x005280E0 eax(ecx,s0)
CCollectable* CCollectable_CCollectable_005280E0(CCollectable* self, CCollectableTypeData* typeData);
// @abi 0x0052A860 void(ecx)
void CCollectable_Destructor_0052A860(CCollectable* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00572590 eax(ecx,s0)
word_t CInventory_ContainsItem_00572590(CInventory* self, CCollectable* item);
// @abi 0x00572540 void(ecx,s0)
void CInventory_RemoveItem_00572540(CInventory* self, CCollectable* item);
// @abi 0x007B3CA0 void(s0)
void cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(CEntity* entity);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);

// @abi 0x004E3B20 void(ecx,s0,s1,s2:b)
void CEntity_FindSafePosition_004E3B20(CEntity* self, CEntity* nearEntity, Matrix* matrix, bool boundSphereOnly);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004E46F0 al(ecx)
bool CEntity_IsSpaceBelowClear_004E46F0(CEntity* self);
// @abi 0x004E8890 void(ecx)
void CEntity_Update_004E8890(CEntity* self);
// @abi 0x004E1DC0 eax(ecx)
String_t* CEntity_GetTypeName_004E1DC0(CEntity* self);
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);

// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);

// @abi 0x005C0900 eax(ecx)
Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BC110 eax(ecx)
Clump_t* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005BBA00 void(ecx,s0,s1)
void Hierarchy_t_AttachFrameToBone_005BBA00(Clump_t* clump, Frame_t* frame, int32_t boneId);
// @abi 0x005BBA30 void(ecx,s0)
void Hierarchy_t_DetachFrameFromBone_005BBA30(Clump_t* clump, int32_t boneId);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
    float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue, int32_t alpha,
    float depth, int32_t type, uint8_t flag, float parameter, float life);

// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0053F310 void()
void TextScript_SkipToken_0053F310();

// @abi 0x00605320 eax(s0,s1)
CWeapon* CWeaponManager_t_CreateWeapon_00605320(const String_t* typeName, void* collectable);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00432931 eax(s0,s1,s2:b)
CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAll);
// @abi 0x007CD460 eax(s0)
int32_t CPedBodyAnim_t_IsPlayerExecuteAnimLoaded_007CD460(CWeaponCollectable* weapon);
// @abi 0x007CE580 eax(s0)
int32_t CPedTorsoAnim_t_IsPlayerTorsoAnimLoaded_007CE580(CWeaponCollectable* item);

// @abi 0x00594680 eax(ecx)
void* ExecutionTutorial_t_Ctor_00594680(void* self);
// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// @abi 0x005B5860 void(ecx,s0,s1,s2,s3,s4,s5:b)
void ExecutionData_t_AddPrompt_005B5860(ExecutionData_t* self, word_t weapon, word_t level, word_t gesture,
    float start, float end, uint8_t earlyAllowed);
// @abi 0x005B58C0 void(ecx,s0,s1,s2,s3,s4)
void ExecutionData_t_AddRumble_005B58C0(ExecutionData_t* self, int32_t weapon, int32_t level, int32_t gesture,
    float start, float end);
// @abi 0x005B5D20 void(ecx,s0,s1,s2)
void ExecutionData_t_SetFailState_005B5D20(ExecutionData_t* self, word_t weapon, word_t level, const char* name);
// @abi 0x005B5C80 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
void ExecutionData_t_AddBloodEvent_005B5C80(ExecutionData_t* self, int32_t weapon, int32_t level, float time,
    const char* name, float a5, float a6, bool isSplat);
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x00594170 void(ecx,s0,s1)
void MouseGesture_t_SetParams_00594170(MouseGesture_t* self, float sampleCount, float threshold);
// @abi 0x0048BF40 eax(ecx)
BloodSplatConfig_t* BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(BloodSplatConfig_t* self);
// @abi 0x00595950 void(ecx)
void BloodSplatConfig_t_Init_00595950(BloodSplatConfig_t* self);
// @abi 0x00595E20 void(ecx,s0,s1,s2,s3,s4,s5:b,s6)
void BloodSplatConfig_t_AddSplatEntry_00595E20(BloodSplatConfig_t* self, int32_t weaponKind, int32_t side,
    const char* textureName, float u, float v, bool onAttacker, int32_t variant);

// @abi 0x00592C90 eax(ecx,s0,s1,s2)
int32_t FreeAim_t_TraceWorld_00592C90(FreeAim_t* self, ColResult_t* result, float range, float* distance);
// @abi 0x00592DC0 eax(ecx,s0,s1,s2)
int32_t FreeAim_t_TraceShot_00592DC0(FreeAim_t* self, ColResult_t* result, float range, float* distance);
// @abi 0x005930D0 eax(ecx,s0,s1,s2)
int32_t FreeAim_t_TraceTargets_005930D0(FreeAim_t* self, int32_t* count, float range, float* distance);

// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x004ADFE0 eax(ecx,s0)
void* CopyStruct20_004ADFE0(float* self, const float* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x0060BDF0 eax()
Matrix* GetViewProjectionMatrix_0060BDF0();
// @abi 0x0060BF50 void(s0,s1)
void MatrixCopy_0060BF50(const Matrix* from, Matrix* to);
// @abi 0x005804B0 void(s0,s1,s2,s3)
void TransformPoints_005804B0(Vec4* out, const Vec4* in, uint32_t count, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* a, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
}

// CEntity::classFlags: every class has the bits of its bases
enum : uint32_t { CLASS_PLAYER = 0x20F, CLASS_COLLECTABLE = 0x1001 };
// CCollectable::collectableFlags
enum : uint32_t { COLLECTABLE_DROPPED = 2, COLLECTABLE_DROPPED_BY_PLAYER = 0x80 };
enum {
    COLLECTABLE_TYPE_FISTS = 0x10,
    COLLECTABLE_TYPE_PLIERS = 0x22,
    COLLECTABLE_TYPE_SEVERED_HEAD = 0x67,
    COLLECTABLE_TYPE_STUNPROD = 0x74,
    COLLECTABLE_TYPE_CASH_BUNDLE = 0x8C,
};
enum { WEAPON_CLASS_AMMO = 3 };
enum { HIT_ENTITY = 8, HIT_WORLD = 10 };
enum { BONE_STAGE_FX = 2, BONE_SCOPE = 10 };
enum : uint32_t { LIGHT_ON_MASK = 3 };

static inline Frame_t* FrameOf(const void* clump)
{
    return ((const Clump_t*)clump)->rootFrame;
}

static inline Vec4& Row(Matrix& matrix, int32_t row)
{
    return *(Vec4*)matrix.m[row];
}

// The frame's world matrix, brought up to date first.
static inline Matrix* WorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

static inline Frame_t* NewFrame()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, sizeof(Frame_t));
    return memory ? Frame_t_Construct_005C0900((Frame_t*)memory) : nullptr;
}

static inline void DeleteFrame(Frame_t* frame)
{
    Frame_t_Destruct_005C0750(frame);
    FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
}

// Lets go of a held item: it is placed where the holder has it, moved to a free spot and starts
// to fall. Fists cannot be dropped. An item of the same type that was dropped earlier and would
// stay for more than a minute (or for ever) gets a minute left. Returns whether it was dropped.
// @fn 0x0052A9A0 eax(ecx)
extern "C" int32_t CCollectable_Drop_0052A9A0(CCollectable* self)
{
    if (CCollectable_GetType_00526960(self) == COLLECTABLE_TYPE_FISTS) {
        return 0;
    }
    if (((CEntity*)self->owner)->classFlags == CLASS_PLAYER) {
        self->collectableFlags |= COLLECTABLE_DROPPED_BY_PLAYER;
    }
    self->collectableFlags |= COLLECTABLE_DROPPED;

    EntityNode* node = g_EntityListHead_00757628;
    g_EntityListIter_00757630 = node;
    while (node != nullptr) {
        CCollectable* other = (CCollectable*)node->entity;
        node = node->next;
        g_EntityListIter_00757630 = node;
        if (other == nullptr) {
            break;
        }
        if ((other->classFlags & CLASS_COLLECTABLE) != CLASS_COLLECTABLE || other->instanceIndex != -1) {
            continue;
        }
        if (CCollectable_GetType_00526960(other) != CCollectable_GetType_00526960(self)) {
            continue;
        }
        const float kStaysForEver = 1.1754943508222875e-38f;  // FLT_MIN
        if ((other->lifetime > 60.0f || other->lifetime == kStaysForEver)
            && !(other->collectableFlags & COLLECTABLE_DROPPED_BY_PLAYER)
            && (other->collectableFlags & COLLECTABLE_DROPPED)) {
            if (CCollectable_GetType_00526960(other) != COLLECTABLE_TYPE_SEVERED_HEAD) {
                other->lifetime = 60.0f;
            }
            break;
        }
    }

    CCollectable_DisableLightCone_00527200(self);
    AT(int32_t, self->collisionObject, 0x2C) = 0;
    CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);  // Wake

    Matrix place = {};
    place.m[3][3] = 1.0f;
    const void* clump = self->clump;
    if (CCharacter_GetCurrentInventoryItem_00421A6F((CCharacter*)self->owner) != self && self->altClump != nullptr) {
        clump = self->altClump;
    }
    Matrix_t_operatorAssign_004ADEE0(&place, WorldMatrix(FrameOf(clump)));
    if (CCollectable_GetType_00526960(self) == COLLECTABLE_TYPE_CASH_BUNDLE && self->owner != nullptr) {
        Matrix_t_operatorAssign_004ADEE0(&place, &FrameOf(((CEntity*)self->owner)->clump)->local);
    }

    CEntity* owner = (CEntity*)self->owner;
    CallThis<void>(VFUNC(owner, 0x80), owner, self, (int32_t)0);  // RemoveInventoryItem
    cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(owner);
    if (((Clump_t*)self->clump)->hierarchy != nullptr && self->animKey != nullptr) {
        CopyStruct20_004ADFE0(self->animKey, self->savedAnimKey);
    }

    CEntity_FindSafePosition_004E3B20(self, owner, &place, true);
    CColData_SetMatrix_004D0DF0((CColData*)self->collisionObject, &FrameOf(self->clump)->local);
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
    CallThis<void>(VFUNC(self, 0x40), self, &place);  // Spawn
    CEntity_SetDynamic_004E60D0(self);
    CallThis<void>(VFUNC(self->physics, 0x8), self->physics);  // ApplyGravity
    self->wakeDelay = 0.0f;
    return 1;
}

static inline bool IsSet(const String_t* name)
{
    return name->length != 0 && name->text != nullptr;
}

// Looks an animation up in the block of the item's type; an empty name leaves *animation alone.
static inline void LoadAnimation(const CWeaponCollectable* self, const String_t* name, void** animation)
{
    const char* text = name->length != 0 ? name->text : nullptr;
    if (text != nullptr) {
        *animation = FindHierarchy_00432931(text, ((const CTypeData*)self->typeData)->animationBlock, false);
    }
}

// Copies the models of the type, creates the weapons (main attack, kick, fists, obstructed attack)
// and loads the animations of the item's own model.
// @fn 0x0052AC20 eax(ecx,s0)
extern "C" CWeaponCollectable* CWeaponCollectable_CWeaponCollectable_0052AC20(CWeaponCollectable* self,
    CWeaponCollectableTypeData* typeData)
{
    CCollectable_CCollectable_005280E0(self, typeData);
    self->muzzleFlashTimer = 0.0f;
    AT(float, self, 0x234) = 0.75f;
    self->vtable = (void**)vt_CWeaponCollectable_00660D0C;
    self->currentShot = nullptr;
    self->clumpA = nullptr;
    self->stageFxStart = 0.0f;
    self->shellClump = nullptr;
    self->stageFxEnd = 0.0f;
    self->muzzleClump = nullptr;
    self->muzzleLight = nullptr;
    AT(Frame_t*, self, 0x230) = nullptr;
    self->stageClump = nullptr;
    self->stageBone = nullptr;
    ExecutionTutorial_t_Ctor_00594680(self->bloodFx);
    self->stageIndex = -1;

    if (typeData->torchClump != nullptr) {
        Clump_t* copy = Clump_t_Clone_005BC110((Clump_t*)typeData->torchClump);
        self->clumpA = copy;
        copy->entity = self;
    }
    if (typeData->shellClump != nullptr) {
        Clump_t* copy = Clump_t_Clone_005BC110((Clump_t*)typeData->shellClump);
        self->shellClump = copy;
        copy->entity = self;
    }
    if (typeData->flashClump != nullptr) {
        Clump_t* copy = Clump_t_Clone_005BC110((Clump_t*)typeData->flashClump);
        self->muzzleClump = copy;
        copy->entity = self;
    }
    for (int32_t i = 0; i < 4; i++) {
        self->stageAnims[i] = nullptr;
        self->stageClumps[i] = nullptr;
    }

    const String_t* weaponName = (const String_t*)&((CWeaponCollectableTypeData*)self->typeData)->weapon;
    if (IsSet(weaponName)) {
        CWeapon* weapon = CWeaponManager_t_CreateWeapon_00605320(weaponName, self);
        self->primaryShot = weapon;
        Frame_t* flashFrame = self->muzzleClump != nullptr ? FrameOf(self->muzzleClump) : nullptr;
        CallThis<void>(VFUNC(weapon, 0x10), weapon, self->clump, flashFrame);  // SetFrame
    } else {
        self->primaryShot = nullptr;
    }

    weaponName = (const String_t*)&((CWeaponCollectableTypeData*)self->typeData)->kickWeapon;
    self->secondaryShot = IsSet(weaponName) ? CWeaponManager_t_CreateWeapon_00605320(weaponName, self) : nullptr;

    String_t fists;
    String_t_String_t_005FDE50(&fists, "fists");
    self->fistsShot = CWeaponManager_t_CreateWeapon_00605320(&fists, self);
    String_t_Dtor_005FDB40(&fists);

    weaponName = (const String_t*)&((CWeaponCollectableTypeData*)self->typeData)->obstructWeapon;
    self->thirdShot = IsSet(weaponName) ? CWeaponManager_t_CreateWeapon_00605320(weaponName, self) : nullptr;

    CPedBodyAnim_t_IsPlayerExecuteAnimLoaded_007CD460(self);
    CPedTorsoAnim_t_IsPlayerTorsoAnimLoaded_007CE580(self);

    CWeapon* weapon = (CWeapon*)self->primaryShot;
    if (((Clump_t*)self->clump)->hierarchy != nullptr && weapon != nullptr) {
        if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO) {
            // reload, reload cock, reload zoom cock, reload empty, fire empty
            const CAmmoWeaponTypeData* ammoType = (const CAmmoWeaponTypeData*)weapon->typeData;
            LoadAnimation(self, (const String_t*)&ammoType->modelReloadAnim, &AT(void*, weapon, 0x98));
            LoadAnimation(self, (const String_t*)&ammoType->modelReloadCockAnim, &AT(void*, weapon, 0x9C));
            LoadAnimation(self, (const String_t*)&ammoType->modelReloadZoomcockAnim, &AT(void*, weapon, 0xA0));
            LoadAnimation(self, (const String_t*)&ammoType->modelReloadEmptyAnim, &AT(void*, weapon, 0xA4));
            LoadAnimation(self, (const String_t*)&ammoType->modelFireEmptyAnim, &AT(void*, weapon, 0xA8));
            if (CCollectable_IsScopedWeapon_00526AA0(self) != 0) {
                Frame_t* frame = NewFrame();
                AT(Frame_t*, self, 0x230) = frame;
                Hierarchy_t_AttachFrameToBone_005BBA00((Clump_t*)self->clump, frame, BONE_SCOPE);
            }
        } else if (CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1) {
            const CMeleeWeaponTypeData* meleeType = (const CMeleeWeaponTypeData*)weapon->typeData;
            LoadAnimation(self, (const String_t*)&meleeType->modelSpecialWeaponAnim, &AT(void*, weapon, 0x54));
            // three quick attacks, then three hard ones
            const String_t* attackNames = (const String_t*)&meleeType->weaponAttackQuick1Anim;
            void** attackAnims = &AT(void*, weapon, 0x58);
            for (int32_t i = 0; i < 6; i++) {
                LoadAnimation(self, &attackNames[i], &attackAnims[i]);
            }
            if (CCollectable_GetType_00526960(self) == COLLECTABLE_TYPE_PLIERS
                || CCollectable_GetType_00526960(self) == COLLECTABLE_TYPE_STUNPROD) {
                Frame_t* frame = NewFrame();
                self->stageBone = frame;
                Hierarchy_t_AttachFrameToBone_005BBA00((Clump_t*)self->clump, frame, BONE_STAGE_FX);
            }
        }
    }

    const String_t* stageNames =
        (const String_t*)((CWeaponCollectableTypeData*)self->typeData)->executeModelAnim;
    for (int32_t i = 0; i < 4; i++) {
        LoadAnimation(self, &stageNames[i], &self->stageAnims[i]);
    }
    return self;
}

// Deletes a weapon, unless it is still in the list of active weapons.
static inline void DeleteWeapon(void* object)
{
    CWeapon* weapon = (CWeapon*)object;
    if (weapon != nullptr && weapon->listNode == nullptr) {
        CallThis<void>(VFUNC(weapon, 0x0), weapon, (int32_t)1);
    }
}

// @fn 0x0052B090 void(ecx)
extern "C" void CWeaponCollectable_Destructor_0052B090(CWeaponCollectable* self)
{
    self->vtable = (void**)vt_CWeaponCollectable_00660D0C;
    CPed* owner = (CPed*)self->owner;
    if (owner != nullptr) {
        CInventory* inventory = (CInventory*)owner->inventory;
        if (inventory != nullptr && CInventory_ContainsItem_00572590(inventory, self) != 0) {
            CInventory_RemoveItem_00572540((CInventory*)((CPed*)self->owner)->inventory, self);
        }
    }

    Light_t* light = (Light_t*)self->muzzleLight;
    if (light != nullptr) {
        if (light->world != nullptr) {
            light->flags &= ~LIGHT_ON_MASK;
            light = (Light_t*)self->muzzleLight;
            World_t_RemoveLight_005CF530(light->world, light);
        }
        // The light may sit on the frame of the muzzle flash, which is deleted with its clump.
        light = (Light_t*)self->muzzleLight;
        Frame_t* frame = light->frame;
        Frame_t* flashFrame = self->muzzleClump != nullptr ? FrameOf(self->muzzleClump) : nullptr;
        if (frame != nullptr && frame != flashFrame) {
            g_LightsChanged_00788BE0 = 1;
            light->frame = nullptr;
            DeleteFrame(frame);
        }
        light = (Light_t*)self->muzzleLight;
        g_LightsChanged_00788BE0 = 1;
        light->frame = nullptr;
        Mem_Free_00580EF0(self->muzzleLight);
    }

    if (self->clumpA != nullptr) {
        Clump_t_Destroy_005BC140((Clump_t*)self->clumpA);
    }
    if (self->shellClump != nullptr) {
        Clump_t_Destroy_005BC140((Clump_t*)self->shellClump);
    }
    if (self->muzzleClump != nullptr) {
        Clump_t_Destroy_005BC140((Clump_t*)self->muzzleClump);
    }
    DeleteWeapon(self->primaryShot);
    DeleteWeapon(self->secondaryShot);
    DeleteWeapon(self->fistsShot);
    DeleteWeapon(self->thirdShot);

    for (int32_t i = 0; i < 4; i++) {
        if (self->stageClumps[i] != nullptr) {
            aAI_EntityInterface_NullStub_ret4_004670B0((word_t)self->stageClumps[i]);
            Clump_t_Destroy_005BC140((Clump_t*)self->stageClumps[i]);
        }
    }

    if (AT(Frame_t*, self, 0x230) != nullptr) {
        Hierarchy_t_DetachFrameFromBone_005BBA30((Clump_t*)self->clump, BONE_SCOPE);
        Frame_t* frame = AT(Frame_t*, self, 0x230);
        if (frame != nullptr) {
            DeleteFrame(frame);
        }
        AT(Frame_t*, self, 0x230) = nullptr;
    }
    if (self->stageClump != nullptr) {
        Clump_t_Destroy_005BC140((Clump_t*)self->stageClump);
        self->stageClump = nullptr;
    }
    if (self->stageBone != nullptr) {
        Hierarchy_t_DetachFrameFromBone_005BBA30((Clump_t*)self->clump, BONE_STAGE_FX);
        Frame_t* frame = (Frame_t*)self->stageBone;
        if (frame != nullptr) {
            DeleteFrame(frame);
        }
        self->stageBone = nullptr;
    }
    CCollectable_Destructor_0052A860(self);
}

// Called for each contact of the shot's body. Standing on something counts as touching, and a
// severed head that hits the world leaves a blood mark whose size grows with its speed.
// @fn 0x00530070 void(ecx,s0,s1)
extern "C" void CShotEntity_OnContact_00530070(CShotEntity* self, ColResult_t* contact, word_t /*unused*/)
{
    bool isHead = false;
    CCollectable* item = (CCollectable*)((CShot*)self->shot)->weapon->collectable;
    if (item != nullptr && CCollectable_GetType_00526960(item) == COLLECTABLE_TYPE_SEVERED_HEAD) {
        isHead = true;
        if (ColResult_t_GetMaterial_004DEBD0(contact) == 0xD) {
            return;
        }
    }
    if (Vec3_Dot_0060D8E0(&contact->normal, &g_AxisY_006B3228) > 0.2f) {
        self->isTouching = 1;
    }
    if (self->flags & 2) {
        return;
    }

    if (contact->hitKind == HIT_WORLD) {
        if (!isHead) {
            return;
        }
        float speed = Vec3_Length_0060DA40(((CPointMassPhysics*)self->physics)->velocity);
        if (!(speed > 1.0f) && self->contactFrames >= 2) {
            return;
        }
        if (self->restFrames > 1) {
            return;
        }

        Vec4 start = *(const Vec4*)((CPointMassPhysics*)self->physics)->position;
        Vec4 end = *(const Vec4*)&contact->point;
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
        ColResult_t hit;
        ColResult_t_Constructor_004DEB10(&hit);
        float distance = 3.4028234663852886e+38f;  // FLT_MAX
        if (ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance) == 0) {
            return;
        }

        Vec4 position = *(const Vec4*)&hit.point;
        Vec4 direction;
        Vec3Sub_00415CA0(&direction, &start, &end);
        Vec3Normalise_0041A840(&direction);
        if (speed > 12.0f) {
            speed = 12.0f;
        }
        // 0.3 at speed 1 up to 0.55 at speed 12
        float size = (float)(((double)speed - 1.0) * 0.25 / 11.0 + (double)0.3f);
        CDecals_t_Add_005E6190(&position, &direction, nullptr, size, size, 0.0f, 359.0f, -1, -1, -1, -1, -1.0f, 9, 1,
            1.0f, 90.0f);
    } else if (contact->hitKind == HIT_ENTITY) {
        if (contact->entity->physics != nullptr) {
            self->isTouching = 0;  // that one can move away
        }
    }
}

// Turns the shot by its spin. While it touches something the spin is disturbed for the first
// frames; after more than three frames in a row it stops and sleeps. The thrown item follows
// the position of this body.
// @fn 0x00530310 void(ecx)
extern "C" void CShotEntity_Update_00530310(CShotEntity* self)
{
    if (self->isTouching != 0) {
        self->contactFrames++;
        self->restFrames++;
        if (self->restFrames > 3) {
            CallThis<void>(VFUNC(self->physics, 0x44), self->physics);  // ZeroVelocity
            CallThis<void>(VFUNC(self->physics, 0x38), self->physics);  // Sleep
        } else if (self->contactFrames < 4) {
            Vec4 change;
            change.x = RandomFloatInRange_0057DC70(-5.0f, 5.0f);
            change.y = RandomFloatInRange_0057DC70(-5.0f, 5.0f);
            change.z = RandomFloatInRange_0057DC70(-5.0f, 5.0f);
            change.w = 0.0f;
            Vec3_Add_0060D800(self->spin, self->spin, &change);
        }
    } else {
        self->restFrames = 0;
    }

    CEntity* item = (CEntity*)((CProjectileShot*)self->shot)->hitEntity;  // despite its name, the thrown item
    Frame_t* itemFrame = FrameOf(item->clump);
    Row(itemFrame->local, 3) = Row(FrameOf(self->clump)->local, 3);
    Frame_t* ownFrame = FrameOf(self->clump);
    Row(*WorldMatrix(itemFrame), 3) = Row(ownFrame->local, 3);

    if (CallThis<float>(VFUNC(self->physics, 0x18), self->physics) <= 5.0f  // GetKineticEnergy
        && !CEntity_IsSpaceBelowClear_004E46F0(self)) {
        CallThis<void>(VFUNC(self, 0x4C), self);  // SetStatic
    }

    // matrix += matrix turned by the small angle spin * time
    Matrix* matrix = &FrameOf(self->clump)->local;
    float time = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    Vec4 angle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&angle, self->spin, time);
    Matrix turn = {{
        {0.0f, angle.z, -angle.y, 0.0f},
        {-angle.z, 0.0f, angle.x, 0.0f},
        {angle.y, -angle.x, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
    Matrix change = {};
    change.m[3][3] = 1.0f;
    Matrix_Multiply_00403418(&change, &turn, matrix);
    Vec3_Add_0060D800(matrix->m[0], matrix->m[0], change.m[0]);
    Vec3_Add_0060D800(matrix->m[1], matrix->m[1], change.m[1]);
    Vec3_Add_0060D800(matrix->m[2], matrix->m[2], change.m[2]);
    Matrix_Orthonormalise_0057EF20(matrix, matrix);
    CEntity_Update_004E8890(self);
}

// Reads the next word of the script into `word` and moves on.
static inline void ReadWord(char* word)
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", word);
    TextScript_SkipToken_0053F310();
}

static inline void ReadFloat(float* value)
{
    sscanf(g_ScriptCursor_0075B0E0, "%f", value);
    TextScript_SkipToken_0053F310();
}

static inline bool Is(const char* word, const char* name)
{
    return strcmp(word, name) == 0;
}

// Index of a word in a table of names, 0 when it is not there.
static inline int32_t FindName(const char* const* names, int32_t count, const char* word)
{
    for (int32_t i = 0; i < count; i++) {
        if (Is(word, names[i])) {
            return i;
        }
    }
    return 0;
}

// Executions with the environment always go under the third level.
static inline bool IsEnvironmental(int32_t weapon)
{
    return (uint32_t)(weapon - 46) <= 32;  // ENVIRONMENTAL_LIQUID_NITROGEN .. ENVIRONMENTAL_TV2_BIG_TV
}

static inline ExecutionData_t* GetExecutionData()
{
    if (g_ExecutionData_0077B4DC == nullptr) {
        void* memory = Mem_Alloc_00580ED0(sizeof(ExecutionData_t));
        g_ExecutionData_0077B4DC = memory ? ExecutionData_t_Ctor_005B5AD0((ExecutionData_t*)memory) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

const double kScriptFramesPerSecond = 30.0;

// Reads PCEXECUTIONDATA.txt: for every weapon and level the mouse gestures the player has to
// make, with their start and end frames, and the rumbles. The first gesture has no times.
// @fn 0x0053F230 void()
extern "C" void ExecutionData_OnToken_0053F230()
{
    ExecutionData_t* data = GetExecutionData();
    char word[128];
    float start = 0.0f;
    float end = 0.0f;

    ReadWord(g_ScriptToken_0075A448);
    while (!Is(g_ScriptToken_0075A448, "<END>")) {
        if (Is(g_ScriptToken_0075A448, "MOUSE_EXECUTION_PARAMETERS")) {
            float sampleCount = 0.0f;
            float threshold = 0.0f;
            ReadFloat(&sampleCount);
            ReadFloat(&threshold);
            MouseGesture_t_SetParams_00594170(MouseGesture_t_GetInstance_00594420(), sampleCount, threshold);
            ReadWord(g_ScriptToken_0075A448);
        }
        int32_t weapon = FindName(g_ExecutionWeaponNames_006D1870, kExecutionWeaponNames, g_ScriptToken_0075A448);

        ReadWord(word);
        int32_t level = 0;
        if (Is(word, "LEVEL_1")) {
            level = 0;
        } else if (Is(word, "LEVEL_2")) {
            level = 1;
        } else if (Is(word, "LEVEL_3")) {
            level = 2;
        } else if (Is(word, "JUMP")) {
            level = 3;
        }
        if (IsEnvironmental(weapon)) {
            level = 2;
        }
        data->promptCount[weapon * 4 + level] = 0;
        data->rumbleCount[weapon * 4 + level] = 0;

        bool isFirst = true;
        bool earlyAllowed = true;
        ReadWord(word);
        while (!Is(word, "END")) {
            bool isRumble = Is(word, "RUMBLE");
            if (Is(word, "FAILSTATE")) {
                ReadWord(word);
                ExecutionData_t_SetFailState_005B5D20(data, weapon, level, word);
            } else {
                if (Is(word, "NO_EARLY")) {
                    earlyAllowed = false;
                    ReadWord(word);
                }
                int32_t gesture =
                    isRumble ? 0 : FindName(g_MouseGestureNames_006D19C8, kMouseGestureNames, word);
                if (isFirst) {
                    start = 0.0f;
                    end = 0.0f;
                    isFirst = false;
                    ExecutionData_t_AddPrompt_005B5860(data, weapon, level, gesture, 0.0f, 0.0f, earlyAllowed);
                } else {
                    ReadFloat(&start);
                    ReadFloat(&end);
                    float startTime = (float)(start / kScriptFramesPerSecond);
                    float endTime = (float)(end / kScriptFramesPerSecond);
                    if (isRumble) {
                        ExecutionData_t_AddRumble_005B58C0(data, weapon, level, gesture, startTime, endTime);
                    } else {
                        ExecutionData_t_AddPrompt_005B5860(data, weapon, level, gesture, startTime, endTime,
                            earlyAllowed);
                    }
                }
                earlyAllowed = true;
            }
            ReadWord(word);
        }
        ReadWord(g_ScriptToken_0075A448);
    }
}

// Reads EXECUTIONDECALDATA.txt: when blood appears during every execution, as drops or, after
// the word SPLAT, as splats on the screen (?).
// @fn 0x0053F270 void()
extern "C" void ExecutionDecal_OnToken_0053F270()
{
    ExecutionData_t* data = GetExecutionData();
    char word[128];
    // Left unset as in the original; it matters only when a number is missing in the file.
    float time;
    float value1;
    float value2;

    ReadWord(g_ScriptToken_0075A448);
    while (!Is(g_ScriptToken_0075A448, "<END>")) {
        bool isSplat = false;
        if (Is(g_ScriptToken_0075A448, "SPLAT")) {
            isSplat = true;
            ReadWord(g_ScriptToken_0075A448);
        }
        int32_t weapon = FindName(g_ExecutionWeaponNames_006D1870, kExecutionWeaponNames, g_ScriptToken_0075A448);

        ReadWord(word);
        int32_t level = 0;
        if (Is(word, "WHITE")) {
            level = 0;
        } else if (Is(word, "YELLOW")) {
            level = 1;
        } else if (Is(word, "RED")) {
            level = 2;
        } else if (Is(word, "JUMP")) {
            level = 3;
        }
        if (IsEnvironmental(weapon)) {
            level = 2;
        }
        if (isSplat) {
            data->splatEventCount[weapon * 4 + level] = 0;
        } else {
            data->bloodEventCount[weapon * 4 + level] = 0;
        }

        ReadWord(word);
        while (!Is(word, "END")) {
            ReadFloat(&time);
            time = (float)(time / kScriptFramesPerSecond);
            ReadFloat(&value1);
            ReadFloat(&value2);
            ExecutionData_t_AddBloodEvent_005B5C80(data, weapon, level, time, word, value1, value2, isSplat);
            ReadWord(word);
        }
        ReadWord(g_ScriptToken_0075A448);
    }
}

// Reads MELEEDECALDATA.txt: the blood textures for each kind of hit and side, in up to three
// sets that are separated by ENDSET. A hit name that starts with P instead of V is the blood on
// the attacker.
// @fn 0x005435D0 void()
extern "C" void MeleeDecal_OnToken_005435D0()
{
    if (g_BloodSplatConfig_0076DFBC == nullptr) {
        void* memory = Mem_Alloc_00580ED0(sizeof(BloodSplatConfig_t));
        g_BloodSplatConfig_0076DFBC =
            memory ? BloodSplatConfig_t_BloodSplatConfig_t_0048BF40((BloodSplatConfig_t*)memory) : nullptr;
    }
    BloodSplatConfig_t* config = g_BloodSplatConfig_0076DFBC;
    BloodSplatConfig_t_Init_00595950(config);
    char word[128];

    ReadWord(g_ScriptToken_0075A448);
    while (!Is(g_ScriptToken_0075A448, "<END>")) {
        bool onAttacker = false;
        if (g_ScriptToken_0075A448[0] == 'P') {
            onAttacker = true;
            g_ScriptToken_0075A448[0] = 'V';
        }

        int32_t kind = 0;
        if (Is(g_ScriptToken_0075A448, "VBLADEHARD")) {
            kind = 1;
        } else if (Is(g_ScriptToken_0075A448, "VBLUNTHARD")) {
            kind = 0;
        } else if (Is(g_ScriptToken_0075A448, "VFISTHARD")) {
            kind = 2;
        } else if (Is(g_ScriptToken_0075A448, "VBLADELIGHT")) {
            kind = 4;
        } else if (Is(g_ScriptToken_0075A448, "VBLUNTLIGHT")) {
            kind = 3;
        } else if (Is(g_ScriptToken_0075A448, "VFISTLIGHT")) {
            kind = 5;
        }

        ReadWord(word);
        int32_t side = 0;
        if (Is(word, "FRONT")) {
            side = 0;
        } else if (Is(word, "BEHIND") || Is(word, "BACK")) {
            side = 3;
        } else if (Is(word, "RIGHT")) {
            side = 1;
        } else if (Is(word, "LEFT")) {
            side = 2;
        }

        // 2 x 6 kinds, 5 sides, 3 sets
        BloodSplatList_t* lists = (BloodSplatList_t*)config;
        int32_t row = (onAttacker ? kind + 6 : kind) * 5 + side;
        for (int32_t i = 0; i < 3; i++) {
            lists[row * 3 + i].count = 0;
        }

        // Original bug: the set number may reach 3, which is the first set of the next side.
        uint32_t variant = 0;
        ReadWord(word);
        while (!Is(word, "END")) {
            if (Is(word, "ENDSET")) {
                variant++;
                if (variant > 3) {
                    variant--;
                }
            } else {
                float u = -1.0f;
                float v = -1.0f;
                ReadFloat(&u);
                ReadFloat(&v);
                BloodSplatConfig_t_AddSplatEntry_00595E20(config, kind, side, word, u, v, onAttacker, variant);
            }
            ReadWord(word);
        }
        ReadWord(g_ScriptToken_0075A448);
    }
}

// Finds what the player's gun points at. Keeps the weapon and the start of the aim line (the
// camera), notes whether a padlock is hit, and works out the depth of the crosshair on the
// screen. Returns whether a target was found.
// @fn 0x00435336 eax(ecx)
extern "C" int32_t FreeAim_t_FindTarget_00435336(FreeAim_t* self)
{
    ColResult_t worldHit;
    ColResult_t entityHit;
    ColResult_t unusedHit;
    ColResult_t_Constructor_004DEB10(&worldHit);
    ColResult_t_Constructor_004DEB10(&entityHit);
    ColResult_t_Constructor_004DEB10(&unusedHit);

    int32_t found = 0;
    int32_t targetCount = 0;
    AT(bool, self, 0x78) = false;
    AT(bool, self, 0x79) = false;  // aims at a padlock
    if (g_Player_00789490 == nullptr) {
        return 0;
    }

    CWeaponCollectable* item =
        (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F((CCharacter*)g_Player_00789490);
    AT(CWeapon*, self, 0x60) = (CWeapon*)item->primaryShot;
    Vec4* aimStart = &AT(Vec4, self, 0x64);
    *aimStart = Row(*WorldMatrix((Frame_t*)g_Camera_00789488->frame), 3);

    float distance = 0.0f;
    CWeapon* weapon = AT(CWeapon*, self, 0x60);
    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO) {
        weapon = AT(CWeapon*, self, 0x60);
        float range = ((CAmmoWeaponTypeData*)weapon->typeData)->maxFireRange;
        FreeAim_t_TraceWorld_00592C90(self, &worldHit, range, &range);
        distance = range;
        if (FreeAim_t_TraceShot_00592DC0(self, &entityHit, range, &range) != 0) {
            // Original bug: a hit that is not on an entity would read through null.
            CEntity* entity = entityHit.hitKind == HIT_ENTITY ? entityHit.entity : nullptr;
            if (String_t_Equals_005FDA80(CEntity_GetTypeName_004E1DC0(entity), "Gen_Padlock")) {
                AT(bool, self, 0x79) = true;
            }
            distance = range;
        }

        float targetDistance = 0.0f;  // the original passes it on without setting it
        found = FreeAim_t_TraceTargets_005930D0(self, &targetCount, range, &targetDistance);
        if (!CPlayer_IsFreeAiming_00599290(g_Player_00789490)) {
            Vec4 offset;
            Vec4 end;
            VectorScale_00430900(&offset, &self->direction, found != 0 ? targetDistance : range);
            AT(Vec4, self, 0xA4) = *VectorAdd_004308D0(&end, aimStart, &offset);
        }
        if (found != 0) {
            distance = targetDistance;
        }
    }

    g_CrosshairDepth_0075B124 = 0.0f;
    Matrix viewProjection = {};
    viewProjection.m[3][3] = 1.0f;
    MatrixCopy_0060BF50(GetViewProjectionMatrix_0060BDF0(), &viewProjection);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &self->direction, distance);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, aimStart, &offset);
    Vec4 projected = {0.0f, 0.0f, 0.0f, 0.0f};
    TransformPoints_005804B0(&projected, &point, 1, &viewProjection);
    g_CrosshairDepth_0075B124 = projected.z / projected.w;
    return found;
}
