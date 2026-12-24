// Items that can be picked up (CCollectable) and the weapons among them (CWeaponCollectable):
// models, own animation, placement in the hand or holster, pick-up and drop. Also the entity of
// a flying shot (CShotEntity), and the choice of the best weapon in an inventory.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WeaponClassConfig_t.h"

// First argument block of the CDebris_t constructor, which copies its two words to +30.
struct DebrisSource {
    bool isWeapon;
    bool ownerIsPlayer;
    bool flag2;
    uint8_t unk_3;
    int32_t soundEntityId;
};

extern "C" {
extern CPlayer* g_Player_00789490;
extern float g_FrameTime_006ECE68;  // seconds
extern int32_t g_FrameCounter_00697ED4;
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_LightsChanged_00788BE0;
extern FixedPool_t g_FramePool_00788BC4;
extern FixedPool_t g_AnimAssociationPool_006EB448;
extern ColResult_t** g_SphereContacts_00705140;
extern int32_t g_HolsterBones_00699320[];  // bone id per inventory slot
extern Vec4 g_UnusedVector_00759074;
extern uint32_t g_UnusedVectorGuard_00759084;
extern uint8_t vt_CWeaponCollectableTypeData_0065E774[];
extern uint8_t vt_CCollectable_00660C4C[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00635F30 void()
void Sub_00635F30();

// @abi 0x004135C0 void(s0,s1)
void LoadModel_004135C0(void** clump, const char* name);
// @abi 0x004F4400 eax(ecx)
word_t CCollectableTypeData_LoadModels_004F4400(CCollectableTypeData* self);
// @abi 0x004E07B0 void(ecx)
void CCollectableTypeData_Destructor_004E07B0(CCollectableTypeData* self);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E420 void(ecx,s0)
void Matrix_SetScale_0057E420(Matrix* self, const Vec4* scale);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* out, const Matrix* a, const Matrix* b);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005BBEC0 eax(ecx)
void* Clump_t_GetSkinData_005BBEC0(Clump_t* self);
// @abi 0x005C9F00 eax(ecx,s0)
word_t SkinMatrices_t_GetBoneMatrix_005C9F00(void* self, word_t bone);
// @abi 0x005BB830 eax(ecx,s0)
word_t Hierarchy_t_GetBoneKey_005BB830(Clump_t* clump, word_t bone);  // really a method of the clump
// @abi 0x005BB8E0 void(s0,s1,s2)
void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const float* translation);
// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool mainWorld);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x005C0C60 eax(ecx,s0)
void* Light_t_Construct_005C0C60(Light_t* self, word_t type);
// @abi 0x005FC3A0 void(ecx)
void LightCone_t_Dtor_005FC3A0(LightCone_t* self);

// @abi 0x004AA890 eax(ecx,s0,s1)
CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(
    CAnimBlendAssociation* self, Clump_t* clump, CAnimBlendHierarchy_t* hierarchy);
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004CD580 void(ecx)
void CAnimBlendClumpData_t_UnlinkAll_004CD580(CAnimBlendClumpData_t* self);
// @abi 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(
    CAnimBlendClumpData_t* self, CAnimBlendAssociation* association, uint16_t flags, float startTime, float blendAmount);
// @abi 0x004AC860 void(ecx,s0,s1,s2)
void CAnimBlendClumpData_t_UpdateAnims_004AC860(
    CAnimBlendClumpData_t* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);

// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x004E4B20 void(ecx)
void CEntity_PreUpdate_004E4B20(CEntity* self);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x004E3000 void(ecx,s0)
void CEntity_CollisionResponse_004E3000(CEntity* self, word_t a1);
// @abi 0x004E5D90 void(ecx)
void CEntity_Render_004E5D90(CEntity* self);
// @abi 0x00434B3C eax(ecx)
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
// @abi 0x004ED210 void(ecx)
void COddEntity_Destructor_004ED210(COddEntity* self);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x007B3CA0 void(s0)
void cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(CEntity* entity);
// @abi 0x0054C210 void()
void Inventory_MarkChanged_0054C210();
// @abi 0x00596C10 eax(ecx,s0)
void* Bouquet_t_GetItemForEntity_00596C10(Bouquet_t* self, CEntity* entity);

// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526970 eax(ecx)
word_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// @abi 0x00527040 void(ecx)
void CCollectable_OnStreamIn_00527040(CCollectable* self);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x00527DC0 eax(ecx,s0)
int32_t CWeaponCollectable_IsStageClumpAttached_00527DC0(CWeaponCollectable* self, word_t stage);
// @abi 0x00528440 eax(ecx,s0,s1,s2,s3)
int32_t CCollectable_TryPickup_00528440(CCollectable* self, CPed* ped, int32_t replaceHeld, int32_t select, word_t a4);
// @abi 0x0052A9A0 eax(ecx)
int32_t CCollectable_Drop_0052A9A0(CCollectable* self);

// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00603530 void(ecx,s0)
void CWeapon_SetPosition_00603530(CWeapon* self, const Vec4* position);
// @abi 0x00603560 void(ecx,s0)
void CWeapon_SetDirection_00603560(CWeapon* self, const float* direction);
// @abi 0x006036D0 eax(ecx,s0)
int32_t CWeapon_TestFire_006036D0(CWeapon* self, int32_t force);
// @abi 0x006037C0 void(ecx,s0)
void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x00603810 eax(ecx)
int32_t CAmmoWeapon_IsReserveFull_00603810(CAmmoWeapon* self);
// @abi 0x00603920 void(ecx)
void CAmmoWeapon_DestroyFlashEffect_00603920(CAmmoWeapon* self);
// @abi 0x00603FF0 eax(ecx,s0,s1)
int32_t CAmmoWeapon_MergeAmmo_00603FF0(CAmmoWeapon* self, CAmmoWeapon* other, int32_t keepRest);
// @abi 0x005FE450 eax(ecx)
word_t Sub_005FE450(CShot* self);  // true when the shot's type is 7, a thrown item
// @abi 0x0042B0B6 al(ecx,s0,s1,s2)
bool CShot_ProcessPedHit_0042B0B6(CShot* self, CPed* ped, int32_t boneId, int32_t a3);

// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(CDebris_t* self, int32_t type, const DebrisSource* source, Clump_t* clump,
    const Vec4* position, const Matrix* matrix, const Vec4* velocity, const Vec4* spin, float radius, float a8, float a9,
    float restTime, float a11, void* a12, bool visible);
// @abi 0x005EDA00 void(ecx,s0,s1)
void CDebris_t_CreateFlareLight_005EDA00(CDebris_t* self, float lifetime, float fadeTime);
// @abi 0x005ECBA0 void(ecx,s0,s1)
void CDebris_t_AttachFx_005ECBA0(CDebris_t* self, word_t unused, const char* fxName);
// @abi 0x005ECCA0 void(ecx,s0)
void Sub_005ECCA0(CDebris_t* self, word_t a1);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);

// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x004D0E70 eax()
int32_t HasAnyContacts_004D0E70();
// @abi 0x00434A82 eax()
uint32_t GetSphereContactCount_00434A82();
}

// CEntity::classFlags: every class has the bits of its bases
enum : uint32_t {
    CLASS_PED_BITS = 0x07,
    CLASS_HUNTER_BITS = 0x1F,
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,
    CLASS_WEAPON_RESPONDER = 0x7001,
};
enum { WEAPON_CLASS_MELEE = 0, WEAPON_CLASS_MELEE_2 = 1, WEAPON_CLASS_AMMO = 3 };
enum { COLLECTABLE_TYPE_PLIERS = 0x22 };
enum { HIT_KIND_ENTITY = 8, HIT_KIND_WORLD = 10 };
enum : uint32_t { TYPE_SMASHABLE = 0x10, TYPE_REMOVED_BY_SHOT = 0x200, TYPE_REMOVED_BY_SHOT_2 = 0x10000000 };
enum { ANIM_LINKED = 1, ANIM_PLAYING = 2, ANIM_LOOP = 4 };
enum { ENTITY_REMOVED = 2, ENTITY_FORCED_RENDER = 0x10 };
enum { LIGHT_ON_MASK = 3 };

static Clump_t* ClumpOf(const CEntity* self)
{
    return (Clump_t*)self->clump;
}

static Vec4* Position(Matrix* matrix)
{
    return (Vec4*)matrix->m[3];
}

// The frame's world matrix, brought up to date first if something above it moved.
static Matrix* UpdatedWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// The length of this frame in seconds, never zero.
static float FrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static uint32_t TypeFlags(const CEntity* entity)
{
    return ((CTypeData*)entity->typeData)->flags;
}

static bool IsAmmoWeapon(void* weapon)
{
    return weapon && CWeapon_GetClass_00603490((CWeapon*)weapon) == WEAPON_CLASS_AMMO;
}

// Loads the models the settings name: torch, shell, muzzle flash, one per execution and, for the
// pliers only, the gore of their executions.
// @fn 0x004F53F0 eax(ecx)
extern "C" word_t CWeaponCollectableTypeData_LoadModels_004F53F0(CWeaponCollectableTypeData* self)
{
    LoadModel_004135C0(&self->torchClump, self->torchModel);
    LoadModel_004135C0(&self->shellClump, self->shellModel);
    // The original loads the shell model here too, not flashModel.
    LoadModel_004135C0(&self->flashClump, self->shellModel);
    const String_t* executeModels = (const String_t*)self->executeModel;
    for (int32_t i = 0; i < 4; i++) {
        LoadModel_004135C0(&self->executeClumps[i], executeModels[i].text);
    }
    if (self->collectableType == COLLECTABLE_TYPE_PLIERS) {
        LoadModel_004135C0(&self->goreEffectExec1Clump, self->goreEffectExec1Model);
        LoadModel_004135C0(&self->goreEffectExec2Clump, self->goreEffectExec2Model);
        LoadModel_004135C0(&self->goreEffectExec3Clump, self->goreEffectExec3Model);
    } else {
        self->goreEffectExec3Clump = nullptr;
        self->goreEffectExec2Clump = nullptr;
        self->goreEffectExec1Clump = nullptr;
    }
    return CCollectableTypeData_LoadModels_004F4400(self);
}

static void DestroyString(char** text)
{
    String_t_Dtor_005FDB40((String_t*)text);
}

static void DestroyStrings(int32_t* strings, int32_t count)
{
    for (int32_t i = count - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40((String_t*)strings + i);
    }
}

// @fn 0x004F5A40 void(ecx)
extern "C" void CWeaponCollectableTypeData_Dtor_004F5A40(CWeaponCollectableTypeData* self)
{
    AT(void*, self, 0) = vt_CWeaponCollectableTypeData_0065E774;
    if (self->shellEjectPositions) {
        Mem_Free_00580EF0((uint8_t*)self->shellEjectPositions - 4);  // the array's length is in front of it
    }
    DestroyString(&self->destructSound);
    DestroyString(&self->destructEffect);
    DestroyString(&self->goreEffectExec3Model);
    DestroyString(&self->goreEffectExec2Model);
    DestroyString(&self->goreEffectExec1Model);
    DestroyString(&self->flareBurnFx);
    DestroyString(&self->flareShotFx);
    DestroyString(&self->flashModel);
    DestroyString(&self->shellModel);
    DestroyStrings(self->executeHeadSwapModel, 4);
    DestroyStrings(self->executeTvp, 4);
    DestroyStrings(self->executeModelAnim, 4);
    DestroyStrings(self->executeModel, 4);
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x330));
    DestroyString(&self->torchModel);
    DestroyString(&self->obstructWeapon);
    DestroyString(&self->kickWeapon);
    DestroyString(&self->weapon);
    CCollectableTypeData_Destructor_004E07B0(self);
}

// The time in seconds at which a damage animation reaches its key frame (30 frames a second);
// 0 for any other animation.
// @fn 0x005129C0 st0(s0)
extern "C" float GetDamageAnimFrame_005129C0(int32_t animId)
{
    float frame;
    switch (animId) {
    case 0x26B:
        frame = 11.0f;
        break;
    case 0x26C:
        frame = 30.0f;
        break;
    case 0x26D:
        frame = 44.0f;
        break;
    case 0x26E:
        frame = 55.0f;
        break;
    case 0x26F:
        frame = 70.0f;
        break;
    case 0x270:
        frame = 12.0f;
        break;
    case 0x271:
        frame = 23.0f;
        break;
    case 0x272:
        frame = 45.0f;
        break;
    case 0x273:
    case 0x274:
        frame = 59.0f;
        break;
    case 0x275:
        frame = 16.0f;
        break;
    case 0x276:
        frame = 29.0f;
        break;
    case 0x277:
    case 0x282:
    case 0x287:
    case 0x291:
        frame = 47.0f;
        break;
    case 0x278:
        frame = 65.0f;
        break;
    case 0x279:
        frame = 88.0f;
        break;
    case 0x27A:
    case 0x289:
        frame = 13.0f;
        break;
    case 0x27B:
    case 0x281:
    case 0x286:
    case 0x290:
        frame = 28.0f;
        break;
    case 0x27C:
    case 0x28B:
        frame = 34.0f;
        break;
    case 0x27D:
        frame = 58.0f;
        break;
    case 0x27E:
        frame = 75.0f;
        break;
    case 0x27F:
    case 0x284:
    case 0x28E:
        frame = 8.0f;
        break;
    case 0x280:
    case 0x285:
    case 0x28F:
        frame = 20.0f;
        break;
    case 0x283:
    case 0x288:
    case 0x292:
        frame = 64.0f;
        break;
    case 0x28A:
        frame = 24.0f;
        break;
    case 0x28C:
        frame = 41.0f;
        break;
    case 0x28D:
        frame = 53.0f;
        break;
    default:
        frame = 0.0f;
        break;
    }
    return (float)(frame / 30.0);
}

// Virtual slot 8. Counts down the delay after which the item may be picked up. After that, an
// item whose physics have come to rest stops colliding, gets its display size back and raises
// event 0x5C.
// @fn 0x00526CF0 void(ecx)
extern "C" void CCollectable_PreUpdate_00526CF0(CCollectable* self)
{
    if (self->wakeDelay > 0.0f) {
        self->wakeDelay = self->wakeDelay - FrameTime();
        CEntity_PreUpdate_004E4B20(self);
        return;
    }
    if (AT(int32_t, self->collisionObject, 0x2C) == 0 && self->physics &&
        CallThis<int32_t>(VFUNC(self->physics, 0x40), self->physics)) {
        AT(int32_t, self->collisionObject, 0x2C) = 1;
        CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);

        Matrix* matrix = &ClumpOf(self)->rootFrame->local;
        const Vec4 position = *Position(matrix);
        const float scale = ((CCollectableTypeData*)self->typeData)->displayScale;
        if (scale != 1.0f || matrix->m[1][1] < 0.98f) {
            const Vec4 scales = {scale, scale, scale, 0.0f};
            Matrix_SetScale_0057E420(matrix, &scales);
        }
        *Position(&ClumpOf(self)->rootFrame->local) = position;
        TriggerEntityEvent_005DFCC0(self, 0x5C);
    }
    CEntity_PreUpdate_004E4B20(self);
}

// Which group of player animations (executions among them) belongs to the weapon; 0x56 for an
// item that has none.
// @fn 0x00527320 eax(ecx)
extern "C" int32_t CWeaponCollectable_GetAnimGroup_00527320(CWeaponCollectable* self)
{
    switch (CCollectable_GetType_00526960(self)) {
    case 0x3C:
        return 0;
    case 0x12:
    case 0x13:
        return 1;
    case 0x1A:
        return 2;
    case 0x23:
    case 0x24:
    case 0x27:
        return 3;
    case 0x1B:
        return 4;
    case 0x5C:
        return 5;
    case 0x18:
    case 0x20:
        return 6;
    case 0x1E:
    case 0x1F:
        return 7;
    case 0x1C:
    case 0x21:
        return 8;
    case 0x63:
        return 9;
    case 0x6E:
        return 0x0A;
    case 0x71:
        return 0x0B;
    case 0x72:
        return 0x0C;
    case 0x73:
        return 0x0D;
    case 0x74:
        return 0x0E;
    case 0x75:
        return 0x0F;
    case 0x76:
        return 0x10;
    case 0x29:
    case 0x30:
        return 0x11;
    case 0x32:
        return 0x12;
    case 0x79:
        return 0x13;
    case 0x7A:
        return 0x14;
    case 0x7B:
        return 0x15;
    case 0x7C:
        return 0x16;
    case 0x7D:
        return 0x17;
    case 0x7E:
        return 0x18;
    case 0x86:
        return 0x19;
    case 0x87:
        return 0x1A;
    case 0x88:
        return 0x1B;
    case 0x89:
        return 0x1C;
    case 0x8A:
        return 0x1D;
    case COLLECTABLE_TYPE_PLIERS:
        return 0x1E;
    case 0x28:
        return 0x1F;
    case 0x31:
        return 0x20;
    case 0x83:
        return 0x21;
    case 0x7F:
        return 0x22;
    case 0x2E:
    case 0x2F:
    case 0x34:
        return 0x23;
    case 0x33:
        return 0x24;
    case 0x2C:
    case 0x2D:
        return 0x25;
    case 0x06:
        return 0x26;
    case 0x25:
        return 0x27;
    case 0x60:
        return 0x29;
    case 0x61:
        return 0x2A;
    case 0x5E:
    case 0x62:
        return 0x2B;
    default:
        return 0x56;
    }
}

// Virtual slot 37: when the part of the level comes in, tells the item's weapons who holds them
// and creates the light of the muzzle flash, switched off, for guns that have one.
// @fn 0x00527EB0 void(ecx)
extern "C" void CWeaponCollectable_OnStreamIn_00527EB0(CWeaponCollectable* self)
{
    CCollectable_OnStreamIn_00527040(self);
    if (self->primaryShot) {
        CallThis<void>(VFUNC(self->primaryShot, 0x1C), self->primaryShot, self->owner);
    }
    if (self->secondaryShot) {
        CallThis<void>(VFUNC(self->secondaryShot, 0x1C), self->secondaryShot, self->owner);
    }
    if (self->thirdShot) {
        CallThis<void>(VFUNC(self->thirdShot, 0x1C), self->thirdShot, self->owner);
    }
    const bool hasFlashLight = CCollectable_GetType_00526960(self) != 0x5B &&
        CCollectable_GetType_00526960(self) != 0x33 && CCollectable_GetType_00526960(self) != 0x83;
    if (!self->muzzleLight && self->muzzleClump && hasFlashLight) {
        Light_t* light = (Light_t*)Mem_Alloc_00580ED0(0x2C);
        if (light) {
            light = (Light_t*)Light_t_Construct_005C0C60(light, 3);
        }
        self->muzzleLight = light;
        light->flags &= ~LIGHT_ON_MASK;
        g_LightsChanged_00788BE0 = 1;
        light->radius = 6.0f;
        g_LightsChanged_00788BE0 = 1;
        light->frame = ((Clump_t*)self->muzzleClump)->rootFrame;
    }
}

// Virtual slot 39: moves the item to the hand of the ped that holds it. During an execution the
// weapon's settings can name another bone, or 1000 for the ped's root. The item is drawn whenever
// its owner is, and its own animation advances if it is visible.
// @fn 0x00528830 void(ecx)
extern "C" void CCollectable_UpdateAttachToHand_00528830(CCollectable* self)
{
    enum { BONE_HAND = 0x433, BONE_NONE_USE_ROOT = 1000 };

    if (!(g_UnusedVectorGuard_00759084 & 1)) {
        g_UnusedVectorGuard_00759084 |= 1;
        g_UnusedVector_00759074.x = 0.0f;
        g_UnusedVector_00759074.y = 0.0f;
        g_UnusedVector_00759074.z = 0.0f;
        g_UnusedVector_00759074.w = 0.0f;
        atexit(Sub_00635F30);
    }

    Matrix* matrix = &ClumpOf(self)->rootFrame->local;
    CPed* owner = (CPed*)self->owner;
    const int32_t stage = owner->m_pBodyAnim->m_executeVariant;
    int32_t bone = BONE_HAND;
    if (self->classFlags == CLASS_WEAPON &&
        CWeaponCollectable_IsStageClumpAttached_00527DC0((CWeaponCollectable*)self, stage)) {
        bone = ((CWeaponCollectableTypeData*)self->typeData)->executeBone[stage];
    }
    Frame_t* frame;
    if (bone == BONE_NONE_USE_ROOT) {
        frame = ClumpOf(owner)->rootFrame;
    } else {
        frame = (Frame_t*)CPed_GetBoneNode_004F7E00(owner, bone);
    }
    Matrix_Assign_0057E6F0(matrix, UpdatedWorldMatrix(frame));
    Frame_t_MarkDirty_005C0820(ClumpOf(self)->rootFrame);

    if (((CEntity*)self->owner)->flags & (ENTITY_FORCED_RENDER | 1)) {
        self->flags |= ENTITY_FORCED_RENDER;
        self->forcedRenderFrame = g_FrameCounter_00697ED4;
    } else {
        self->flags &= ~ENTITY_FORCED_RENDER;
    }

    const CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (anim && (self->flags & (ENTITY_FORCED_RENDER | 1)) && (anim->flags & ANIM_LINKED)) {
        const float timeStep = FrameTime();
        Clump_t* clump = ClumpOf(self);
        CAnimBlendClumpData_t_UpdateAnims_004AC860(
            (CAnimBlendClumpData_t*)clump->extraData, clump->hierarchy, timeStep, 1);
    }
}

// Moves the item to its holster: the bone of its inventory slot on the ped that owns it, turned
// and shifted as its settings say. An item with bones of its own (animKey) sits right on the bone
// and is turned through its root key; the second model follows.
// @fn 0x00528980 void(ecx)
extern "C" void CCollectable_UpdateHolstered_00528980(CCollectable* self)
{
    const CCollectableTypeData* type = (CCollectableTypeData*)self->typeData;
    const int32_t slot = (int32_t)CCollectable_GetSlotClass_00526970(self);
    Frame_t* bone = (Frame_t*)CPed_GetBoneNode_004F7E00((CPed*)self->owner, g_HolsterBones_00699320[slot]);
    if (self->animAssociation) {
        CCollectable_StopAnim_00527140(self);
    }
    if (!bone) {
        return;
    }

    Matrix* matrix = &ClumpOf(self)->rootFrame->local;
    Matrix_t_operatorAssign_004ADEE0(matrix, UpdatedWorldMatrix(bone));
    if (self->animKey) {
        if (self->altClump) {
            const Matrix* boneMatrix = UpdatedWorldMatrix(bone);
            Matrix_Assign_0057E6F0(&((Clump_t*)self->altClump)->rootFrame->local, boneMatrix);
            Frame_t_MarkDirty_005C0820(((Clump_t*)self->altClump)->rootFrame);
        } else {
            const Quat* rotation = &type->holsterRotation;
            const Vec3* translation = &type->holsterTranslation;
            if ((uint8_t)CPed_IsCrouching_004F8D70((CPed*)self->owner)) {
                rotation = &type->crouchHolsterRotation;
                translation = &type->crouchHolsterTranslation;
            }
            Hierarchy_t_PackBoneKey_005BB8E0((HierarchyKey_t*)self->animKey, rotation, &translation->x);
        }
    } else {
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&position, (const Vec4*)&type->holsterTranslation, matrix);
        Vec3_Add_0060D800(&position, &position, Position(matrix));
        Matrix rotation = {};
        rotation.m[3][3] = 1.0f;
        Quat_ToMatrix_0057FAB0(&type->holsterRotation, &rotation);
        Matrix_Multiply_00403418(matrix, &rotation, UpdatedWorldMatrix(bone));
        *Position(matrix) = position;
        if (self->altClump) {
            Frame_t* altFrame = ((Clump_t*)self->altClump)->rootFrame;
            Matrix_t_operatorAssign_004ADEE0(&altFrame->local, matrix);
            Frame_t_MarkDirty_005C0820(altFrame);
        }
    }
    Frame_t_MarkDirty_005C0820(ClumpOf(self)->rootFrame);
}

// Starts an animation on the item's own bones, or only holds its first frame when play is 0.
// Nothing changes if that animation is linked already. With no animation given it just returns
// the current one. Returns null for an item without bones.
// @fn 0x00528B90 eax(ecx,s0,s1)
extern "C" CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(
    CCollectable* self, CAnimBlendHierarchy_t* hierarchy, int32_t play)
{
    if (!ClumpOf(self)->hierarchy) {
        return nullptr;
    }
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (!hierarchy) {
        return anim;
    }
    if (anim && anim->hierarchy != hierarchy) {
        CCollectable_StopAnim_00527140(self);
    }
    if (!self->animAssociation) {
        anim = (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(&g_AnimAssociationPool_006EB448, 0x40);
        if (anim) {
            anim = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(anim, ClumpOf(self), hierarchy);
        }
        self->animAssociation = anim;
    }
    anim = (CAnimBlendAssociation*)self->animAssociation;
    if (anim->flags & ANIM_LINKED) {
        return anim;
    }

    CAnimBlendClumpData_t_UnlinkAll_004CD580((CAnimBlendClumpData_t*)ClumpOf(self)->extraData);
    uint16_t flags = 0x10;
    if (hierarchy == AT(CAnimBlendHierarchy_t*, self, 0x1F8)) {  // the item's looping animation
        flags |= ANIM_LOOP;
    }
    CAnimBlendClumpData_t_AddAssociation_004AB7B0((CAnimBlendClumpData_t*)ClumpOf(self)->extraData,
        (CAnimBlendAssociation*)self->animAssociation, flags, 0.0f, 1.0f);
    ((CAnimBlendAssociation*)self->animAssociation)->blendDelta = 0.0f;
    CAnimBlendAssociation_Start_004AAB80((CAnimBlendAssociation*)self->animAssociation, 0.0f);
    ((CAnimBlendAssociation*)self->animAssociation)->flags |= ANIM_LINKED;
    if (play) {
        CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)self->animAssociation, 1.0f, 0);
    } else {
        ((CAnimBlendAssociation*)self->animAssociation)->flags &= ~ANIM_PLAYING;
    }
    return (CAnimBlendAssociation*)self->animAssociation;
}

// Puts the item's bones back into the pose its skin was made in: each bone's key becomes its
// place relative to its parent, worked out from the skin's matrices.
// @fn 0x00528CB0 void(ecx)
extern "C" void CCollectable_UpdateBoneMatrices_00528CB0(CCollectable* self)
{
    enum { BONE_POP = 1, BONE_PUSH = 2 };

    if (!self->clump) {
        return;
    }
    const Hierarchy_t* hierarchy = ClumpOf(self)->hierarchy;
    void* skin = Clump_t_GetSkinData_005BBEC0(ClumpOf(self));
    if (!hierarchy || !skin) {
        return;
    }
    int32_t parents[128];
    int32_t* top = parents;  // the first element is never used
    int32_t parent = 0;
    for (int32_t bone = 1; bone < hierarchy->numBones; bone++) {
        Matrix relative = {};
        relative.m[3][3] = 1.0f;
        Matrix inverse = {};
        inverse.m[3][3] = 1.0f;
        const Matrix* parentMatrix = (const Matrix*)SkinMatrices_t_GetBoneMatrix_005C9F00(skin, parent);
        Matrix_Invert_0057F450(&inverse, (const Matrix*)SkinMatrices_t_GetBoneMatrix_005C9F00(skin, bone), false);
        Matrix_Multiply_00403418(&relative, &inverse, parentMatrix);
        Quat rotation;
        Quat_SetFromMatrix_0057F770(&rotation, &relative);
        rotation.x = -rotation.x;
        rotation.y = -rotation.y;
        rotation.z = -rotation.z;
        HierarchyKey_t* key = (HierarchyKey_t*)Hierarchy_t_GetBoneKey_005BB830(ClumpOf(self), bone);
        Hierarchy_t_PackBoneKey_005BB8E0(key, &rotation, relative.m[3]);

        const uint16_t flags = AT(uint16_t, &hierarchy->bones[bone], 2);
        if (flags & BONE_PUSH) {
            *++top = parent;
        }
        if (flags & BONE_POP) {
            parent = *top--;
        } else {
            parent = bone;
        }
    }
}

// Attacks with the item's second weapon (the kick) from just above the owner's position, in the
// direction the owner faces. With testOnly it only finds out what the attack would hit.
// The weapon keeps a pointer to a matrix on this function's stack, as in the original.
// @fn 0x00529360 void(ecx,s0)
extern "C" void CWeaponCollectable_AttackAtPosition_00529360(CWeaponCollectable* self, int32_t testOnly)
{
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    if (!testOnly) {
        self->currentShot = self->secondaryShot;
    }
    CWeapon* weapon = (CWeapon*)self->secondaryShot;
    weapon->matrix = &matrix;
    CWeapon_SetDirection_00603560(weapon, ClumpOf((CEntity*)self->owner)->rootFrame->local.m[2]);

    const Vec4 offset = {0.0f, 0.01f, 0.0f, 0.0f};
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, Position(&ClumpOf((CEntity*)self->owner)->rootFrame->local), &offset);
    CWeapon_SetPosition_00603530((CWeapon*)self->secondaryShot, &position);
    weapon = (CWeapon*)self->secondaryShot;
    if (testOnly) {
        CWeapon_TestFire_006036D0(weapon, 0);
    } else {
        CallThis<void>(VFUNC(weapon, 0x08), weapon, 0);
    }
}

// Launches the burning flare of a flare gun, with its light and effects.
// @fn 0x0052A0D0 void(ecx,s0,s1,s2)
extern "C" void CWeaponCollectable_CreateShotTracerFx_0052A0D0(
    CWeaponCollectable* self, const Vec4* position, const Vec4* direction, CShot* shot)
{
    enum { DEBRIS_FLARE = 10 };

    const CWeaponCollectableTypeData* type = (CWeaponCollectableTypeData*)self->typeData;
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&velocity, direction, type->flareSpeed);

    DebrisSource source = {};
    source.isWeapon = (self->classFlags & CLASS_WEAPON) == CLASS_WEAPON;
    const CEntity* user = (const CEntity*)((CWeapon*)self->primaryShot)->ped;
    source.ownerIsPlayer = (user->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
    source.flag2 = false;
    source.soundEntityId = self->soundEntityId;

    CDebris_t* flare = (CDebris_t*)Mem_Alloc_00580ED0(0xEC);
    if (flare) {
        const Matrix* matrix = UpdatedWorldMatrix(ClumpOf(self)->rootFrame);
        flare = CDebris_t_CDebris_t_005ED660(flare, DEBRIS_FLARE, &source, (Clump_t*)self->shellClump, position, matrix,
            &velocity, (const Vec4*)&type->shellSpin, type->shellRadius, 0.15f, 0.0f, type->flareStickTime, 0.0f,
            nullptr, true);
    }
    CDebris_t_CreateFlareLight_005EDA00(flare, type->flareLifetime, type->flareFadeoutTime);
    CDebris_t_AttachFx_005ECBA0(flare, (word_t)type->flareShotFx, type->flareBurnFx);
    Sub_005ECCA0(flare, (word_t)shot);
    if (!CEffectManager_t_AddDebris_005F4140(flare) && flare) {
        CDebris_t_Destructor_005ECCB0(flare);
        Mem_Free_00580EF0(flare);
    }
}

// Virtual slot 30: a ped tries to take the weapon. When the player already carries the same gun,
// or both are shotguns, the ammunition is put together: into the gun he holds, or into this one
// if it is to replace the held one. Hunters always get a full load. Returns whether it was taken.
// @fn 0x0052A260 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CWeaponCollectable_TryPickup_0052A260(
    CWeaponCollectable* self, CPed* ped, int32_t replaceHeld, int32_t select, word_t a4)
{
    const word_t slot = CCollectable_GetSlotClass_00526970(self);
    CWeaponCollectable* held = (CWeaponCollectable*)((CInventory*)ped->inventory)->slots[slot];
    if (held == self) {
        return 0;
    }
    if (held && ped->classFlags == CLASS_PLAYER &&
        CWeapon_GetClass_00603490((CWeapon*)self->primaryShot) == WEAPON_CLASS_AMMO) {
        const int32_t heldType = CCollectable_GetType_00526960(held);
        const bool sameType = heldType == CCollectable_GetType_00526960(self);
        if (sameType || (CCollectable_IsShotgun_00526B20(self) && CCollectable_IsShotgun_00526B20(held))) {
            CAmmoWeapon* heldGun = (CAmmoWeapon*)held->primaryShot;
            CAmmoWeapon* gun = (CAmmoWeapon*)self->primaryShot;
            if (!CAmmoWeapon_IsReserveFull_00603810(heldGun) || replaceHeld) {
                TriggerEntityEvent_005DFCC0(ped, 0x0B);
                AT(int32_t, ped, 0x1C4) = CCollectable_GetType_00526960(self);  // type picked up last (?)
                if (replaceHeld) {
                    CAmmoWeapon_MergeAmmo_00603FF0(gun, heldGun, 1);
                } else {
                    CAmmoWeapon_MergeAmmo_00603FF0(heldGun, gun, 0);
                    if (ped->classFlags == CLASS_PLAYER) {
                        Inventory_MarkChanged_0054C210();
                    }
                }
                cAI_Manager_t_OnEntityInventoryChanged_007B3CA0(ped);
                if (!replaceHeld && sameType) {
                    CEntity_OnRemoved_004E4A00(self);
                }
                if (sameType) {
                    return 1;
                }
            } else if (sameType) {
                return 0;
            }
        }
    }
    if ((ped->classFlags & CLASS_HUNTER_BITS) == CLASS_HUNTER_BITS || CCollectable_GetType_00526960(self) == 0x6E) {
        if (CWeapon_GetClass_00603490((CWeapon*)self->primaryShot) == WEAPON_CLASS_AMMO) {
            CAmmoWeapon_SetTotalAmmo_006037C0((CAmmoWeapon*)self->primaryShot, 1000);
        }
    }
    return CCollectable_TryPickup_00528440(self, ped, replaceHeld, select, a4);
}

// @fn 0x0052A860 void(ecx)
extern "C" void CCollectable_Destructor_0052A860(CCollectable* self)
{
    self->vtable = (void**)vt_CCollectable_00660C4C;
    if (self->responderPed &&
        CallThis<void*>(VFUNC(self->responderPed, 0x1F8), self->responderPed) == (void*)self) {
        CallThis<void>(VFUNC(self->responderPed, 0x1FC), self->responderPed, (void*)nullptr);
        self->responderPed = nullptr;
    }
    if (self->animAssociation) {
        QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->animAssociation);
    }
    if (self->savedAnimKey) {
        Mem_Free_00580EF0(self->savedAnimKey);
    }
    if (self->altClump) {
        aAI_EntityInterface_NullStub_ret4_004670B0((word_t)self->altClump);
        Clump_t_Destroy_005BC140((Clump_t*)self->altClump);
        self->altClump = nullptr;
    }
    Light_t* light = (Light_t*)self->torchLight;
    if (light && light->world) {
        light->flags &= ~LIGHT_ON_MASK;
        World_t_RemoveLight_005CF530(GetWorld_005C31C0(false), light);
        light = (Light_t*)self->torchLight;
        Frame_t* frame = light->frame;
        if (frame) {
            g_LightsChanged_00788BE0 = 1;
            light->frame = nullptr;
            Frame_t_Destruct_005C0750(frame);
            FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
        }
        Mem_Free_00580EF0(self->torchLight);
    }
    if (self->attachMatrix) {
        Mem_Free_00580EF0(self->attachMatrix);
    }
    LightCone_t* cone = AT(LightCone_t*, self, 0x1FC);
    if (cone) {
        LightCone_t_Dtor_005FC3A0(cone);
        Mem_Free_00580EF0(cone);
        AT(LightCone_t*, self, 0x1FC) = nullptr;
    }
    COddEntity_Destructor_004ED210(self);
}

// Virtual slot 32: the owner lets go of the weapon. A gun dropped by the player keeps its
// ammunition; from anyone else it holds what the hunter's Drop_Ammo setting says, or by default
// the amount in the gun's settings.
// @fn 0x0052B310 eax(ecx)
extern "C" int32_t CWeaponCollectable_Drop_0052B310(CWeaponCollectable* self)
{
    const bool fromPlayer = ((CEntity*)self->owner)->classFlags == CLASS_PLAYER;
    uint32_t ammo = 0;
    if (CCollectable_IsScopedWeapon_00526AA0(self)) {
        CAmmoWeapon_DestroyFlashEffect_00603920((CAmmoWeapon*)self->primaryShot);
    }
    if (IsAmmoWeapon(self->primaryShot)) {
        const CAmmoWeapon* gun = (CAmmoWeapon*)self->primaryShot;
        if (fromPlayer) {
            ammo = gun->clipAmmo + gun->reserveAmmo;
        } else {
            const CHunter* owner = (CHunter*)self->owner;
            if ((owner->classFlags & CLASS_HUNTER_BITS) == CLASS_HUNTER_BITS && owner->dropAmmo != -1) {
                ammo = owner->dropAmmo;
            } else {
                ammo = ((CAmmoWeaponTypeData*)gun->typeData)->droppedAmmo;
            }
        }
    }
    const int32_t dropped = CCollectable_Drop_0052A9A0(self);
    if (IsAmmoWeapon(self->primaryShot)) {
        CAmmoWeapon_SetTotalAmmo_006037C0((CAmmoWeapon*)self->primaryShot, ammo);
    }
    LightCone_t* cone = AT(LightCone_t*, self, 0x1FC);
    if (cone) {
        LightCone_t_Dtor_005FC3A0(cone);
        Mem_Free_00580EF0(cone);
        AT(LightCone_t*, self, 0x1FC) = nullptr;
    }
    return dropped;
}

// Virtual slot 26: called for each thing the flying shot touches; returns 1 when the shot must
// pass through it. Some items pass through world surfaces of material 13. Things that break are
// removed and do not stop the shot. A ped other than the thrower is hit once, by a shot that has
// not touched anything yet.
// @fn 0x0052FC40 eax(ecx,s0,s1)
extern "C" int32_t CShotEntity_ShouldCollide_0052FC40(CShotEntity* self, ColResult_t* contact, CEntity* entity)
{
    CProjectileShot* shot = (CProjectileShot*)self->shot;
    CCollectable* item = (CCollectable*)shot->weapon->collectable;
    const CEntity* thrownItem = (const CEntity*)shot->hitEntity;  // despite its name, the item that was thrown
    if (item) {
        const int32_t type = CCollectable_GetType_00526960(item);
        if ((type == 0x67 || type == 0x3A || type == 0x16 || type == 0x5D) && contact->hitKind == HIT_KIND_WORLD &&
            ColResult_t_GetMaterial_004DEBD0(contact) == 0x0D) {
            return 1;
        }
    }

    int32_t passThrough = 0;
    if (entity) {
        if (TypeFlags(entity) & (TYPE_SMASHABLE | TYPE_REMOVED_BY_SHOT | TYPE_REMOVED_BY_SHOT_2)) {
            CEntity_OnRemoved_004E4A00(entity);
            passThrough = 1;
        }
        const CEntity* thrower = AT(CEntity*, self, 0x1BC);
        int32_t& hasHitPed = AT(int32_t, self, 0x1DC);
        if ((entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS && thrower) {
            CPed* ped = (CPed*)entity;
            if (ped == thrower) {
                if (hasHitPed) {
                    passThrough = 1;
                }
            } else if (hasHitPed || ped->classFlags == CLASS_PLAYER || (AT(uint8_t, ped, 0x304) & 0x10) ||
                (AT(uint8_t, ped, 0x308) & 1)) {
                passThrough = 1;
            } else if (self->contactFrames == 0) {
                CShot_ProcessPedHit_0042B0B6(shot, ped, 0x3E9, 0);
                hasHitPed = 1;
            }
        }
    }
    if (TypeFlags(thrownItem) & (TYPE_SMASHABLE | TYPE_REMOVED_BY_SHOT)) {
        CallThis<void>(VFUNC(self, 0x58), self, 0);
    }
    return passThrough;
}

// Virtual slot 28: when a thrown item touches something, tells the item about the entities and
// the surface it hit, breaks what can break and damages what can be damaged.
// @fn 0x0052FD70 void(ecx,s0)
extern "C" void CShotEntity_HandleContacts_0052FD70(CShotEntity* self, word_t a1)
{
    if (Sub_005FE450((CShot*)self->shot)) {
        CCollectableResponderInterface* item =
            (CCollectableResponderInterface*)((CProjectileShot*)self->shot)->hitEntity;  // the thrown item
        if ((item->classFlags & CLASS_WEAPON_RESPONDER) == CLASS_WEAPON_RESPONDER && HasAnyContacts_004D0E70()) {
            bool hitEntity = false;
            bool hitSurface = false;
            for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
                if (hitEntity && hitSurface) {
                    break;
                }
                ColResult_t* contact = g_SphereContacts_00705140[i];
                if (contact->hitKind == HIT_KIND_ENTITY) {
                    hitEntity = true;
                    CallThis<void>(VFUNC(item->responder, 0x28), item->responder, contact->entity, contact);
                    contact = g_SphereContacts_00705140[i];
                    CEntity* entity = contact->hitKind == HIT_KIND_ENTITY ? contact->entity : nullptr;
                    if (TypeFlags(entity) & (TYPE_SMASHABLE | TYPE_REMOVED_BY_SHOT | TYPE_REMOVED_BY_SHOT_2)) {
                        CallThis<void>(VFUNC(entity, 0x58), entity, 0);
                    }
                    if (TypeFlags(entity) & 0x20000000) {
                        CallThis<void>(VFUNC(entity, 0x54), entity, 25.0f, 2, 0, 0);
                    }
                } else if (contact->hitShapeType == 2) {
                    hitSurface = true;
                    CallThis<void>(VFUNC(item->responder, 0x2C), item->responder, contact);
                }
            }
        }
    }
    CEntity_CollisionResponse_004E3000(self, a1);
}

// Virtual slot 12: draws the shot with the centre of its model at the shot's position. Under one
// of the cheats a thrown item is drawn as an item of the player's bouquet instead.
// @fn 0x0052FEC0 void(ecx)
extern "C" void CShotEntity_Render_0052FEC0(CShotEntity* self)
{
    enum { CHEAT_BOUQUET = 0x20 };

    if (self->flags & ENTITY_REMOVED) {
        return;
    }
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(
        &centre, (const Vec4*)&((CTypeData*)self->typeData)->boundCentre, &ClumpOf(self)->rootFrame->local);
    const Vec4 position = *Position(&ClumpOf(self)->rootFrame->local);
    Vec4 drawPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&drawPosition, &position, &centre);
    *Position(&ClumpOf(self)->rootFrame->local) = drawPosition;
    Frame_t_MarkDirty_005C0820(ClumpOf(self)->rootFrame);
    CallThis<void>(VFUNC(self, 0x50), self, 0);

    Bouquet_t* bouquet = (Bouquet_t*)((uint8_t*)g_Player_00789490 + 0x1160);
    CProjectileShot* shot = (CProjectileShot*)self->shot;
    CEntity* thrown = (CEntity*)shot->hitEntity;  // the thrown item
    if (Sub_005FE450(shot) && (thrown->classFlags & CLASS_WEAPON_RESPONDER) == CLASS_WEAPON_RESPONDER &&
        g_ActiveCheats_0076BE40 == CHEAT_BOUQUET && bouquet->ready) {
        CEntity* flower = (CEntity*)Bouquet_t_GetItemForEntity_00596C10(bouquet, thrown);
        const Matrix* matrix = CEntity_GetWorldMatrix_00434B3C(self);
        Matrix_t_operatorAssign_004ADEE0(CEntity_GetWorldMatrix_00434B3C(flower), matrix);
        AT(Vec4, flower, 0xD4) = AT(Vec4, self, 0xD4);  // ambientColour
        CallThis<void>(VFUNC(flower, 0x50), flower, 1);
        CallThis<void>(VFUNC(flower, 0x30), flower);
    } else {
        CEntity_Render_004E5D90(self);
    }
    *Position(&ClumpOf(self)->rootFrame->local) = position;
}

// Default values: twelve settings, each with a value for the three attacks of a combo.
// @fn 0x0056FDC0 eax(ecx)
extern "C" WeaponClassConfig_t* WeaponClassConfig_t_Ctor_0056FDC0(WeaponClassConfig_t* self)
{
    Vec4* settings = (Vec4*)self;
    settings[0] = {0.3f, 0.3f, 0.3f, 0.0f};
    settings[1] = {0.3f, 0.3f, 0.3f, 0.0f};
    settings[2] = {0.2f, 0.2f, 0.2f, 0.0f};
    settings[3] = {0.1f, 0.1f, 0.1f, 0.0f};
    settings[4] = {0.3f, 0.3f, 0.0f, 0.0f};  // only two values
    settings[5] = {0.5f, 0.5f, 0.5f, 0.0f};
    settings[6] = {0.4f, 0.4f, 0.4f, 0.0f};
    settings[7] = {0.0f, 0.0f, 0.0f, 0.0f};  // collisionDelayQuick
    settings[8] = {0.0f, 0.0f, 0.0f, 0.0f};  // collisionDelayHard
    settings[9] = {10.0f, 10.0f, 10.0f, 0.0f};
    settings[10] = {0.07f, 0.07f, 0.07f, 0.0f};
    settings[11] = {0.07f, 0.07f, 0.07f, 0.0f};
    return self;
}

static bool HasLoadedGun(const CInventory* self, int32_t slot)
{
    const CWeaponCollectable* item = (const CWeaponCollectable*)self->slots[slot];
    if (!item || item->classFlags != CLASS_WEAPON) {
        return false;
    }
    CAmmoWeapon* gun = (CAmmoWeapon*)item->primaryShot;
    return CWeapon_GetClass_00603490(gun) == WEAPON_CLASS_AMMO && (gun->reserveAmmo != 0 || gun->clipAmmo != 0);
}

static bool HasMeleeWeapon(const CInventory* self, int32_t slot)
{
    const CWeaponCollectable* item = (const CWeaponCollectable*)self->slots[slot];
    if (!item || item->classFlags != CLASS_WEAPON) {
        return false;
    }
    CWeapon* weapon = (CWeapon*)item->primaryShot;
    return CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_MELEE ||
        CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_MELEE_2;
}

// The slot of the best weapon: a gun with ammunition in slot 1 or 2, else a melee weapon in
// slot 1, 2 or 3; 0 when there is none.
// @fn 0x005727F0 eax(ecx)
extern "C" int32_t CInventory_GetBestWeaponSlot_005727F0(CInventory* self)
{
    for (int32_t slot = 1; slot <= 2; slot++) {
        if (HasLoadedGun(self, slot)) {
            return slot;
        }
    }
    for (int32_t slot = 1; slot <= 3; slot++) {
        if (HasMeleeWeapon(self, slot)) {
            return slot;
        }
    }
    return 0;
}
