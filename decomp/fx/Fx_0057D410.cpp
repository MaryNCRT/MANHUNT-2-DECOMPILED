// Particle system bounds, blood splat set-up, blood on the screen, and blood on characters.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/BloodSplatList_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CharDamageEntry_t.h"
#include "mh2/classes/CharDamageSplat_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxFrustumInfo_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxMemoryPool_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/Texture_t.h"

// What FxSystem_t_GetBoundingBox collects.
struct FxBounds {
    float minX, maxX;
    float minY, maxY;
    float minZ, maxZ;
};
MH2_SIZE(FxBounds, 0x18);

// One splat of blood on the screen, linked into either the active or the free list.
struct ScreenSplat_t {
    float unk_0[4];
    uint8_t unk_10[0xC];
    ScreenSplat_t* next;
    ScreenSplat_t* prev;
};
MH2_SIZE(ScreenSplat_t, 0x24);

const int32_t NUM_SCREEN_SPLATS = 100;

// Layout of ScreenSplatPool_t. The list heads are splats of which only the links are used.
struct ScreenSplatPoolData {
    ScreenSplat_t splats[NUM_SCREEN_SPLATS];
    ScreenSplat_t activeHead;
    ScreenSplat_t freeHead;
    uint8_t unk_E58[0x4];
    float unk_E5C[4];
    // Settings.
    float unk_E6C;
    float unk_E70;
    float unk_E74;
    float unk_E78;
    float unk_E7C;
    int32_t unk_E80;
    float unk_E84;
    int32_t unk_E88;
    int32_t unk_E8C;
    int32_t unk_E90;
    int32_t unk_E94;
    float unk_E98;
    int32_t unk_E9C;
    float cameraRadius;  // a splat within this distance of the camera lands on the screen
    float unk_EA4;
    float unk_EA8;
    float unk_EAC;
    float unk_EB0;
    int32_t unk_EB4;
};
MH2_OFFSET(ScreenSplatPoolData, activeHead, 0xE10);
MH2_OFFSET(ScreenSplatPoolData, freeHead, 0xE34);
MH2_OFFSET(ScreenSplatPoolData, unk_E6C, 0xE6C);
MH2_OFFSET(ScreenSplatPoolData, cameraRadius, 0xEA0);
MH2_SIZE(ScreenSplatPoolData, 0xEB8);

// The lists at the start of BloodSplatConfig_t: [weapon kind][side of the body][variant].
// The second six weapon kinds are for the blood that lands on the attacker.
enum {
    NUM_BLOOD_WEAPON_KINDS = 6,
    NUM_BLOOD_SIDES = 5,
    NUM_BLOOD_VARIANTS = 3,
};
typedef BloodSplatList_t BloodSplatLists[NUM_BLOOD_WEAPON_KINDS][NUM_BLOOD_SIDES][NUM_BLOOD_VARIANTS];

// BloodSplatConfig_t::direction, which is really the kind of weapon.
enum {
    BLOOD_BLUNT_HARD = 0,
    BLOOD_BLADE_HARD = 1,
    BLOOD_FIST_HARD = 2,
    BLOOD_BLUNT_LIGHT = 3,
    BLOOD_BLADE_LIGHT = 4,
    BLOOD_FIST_LIGHT = 5,
    BLOOD_NONE = 7,
};

const int32_t DEFAULT_HIT_BONE = 1001;

const int32_t NUM_DAMAGE_ENTRIES = 100;
const int32_t NUM_DAMAGE_SURFACES = 8;
const int32_t MAX_DAMAGE_SPLATS = 60;
const int32_t DAMAGE_SURFACE_SIZE = 512;                   // pixels, both ways
const uint32_t PLAYER_BACKUP_SIZE = 512 * 512 * 4;

// CharDamageEntry_t::flags
enum {
    DAMAGE_ENTRY_REDRAW = 1,
    DAMAGE_ENTRY_REMOVED = 4,
};

const uint32_t CLASS_PED_HEAD = 0x1000001;  // CEntity::classFlags

extern "C" {
extern FxManager_t g_FxManager_0076BF38;
extern Vec4 g_ZeroVector_0076CAC0;
extern uint32_t g_GameTimeMs_006ECE6C;

// Statics of CharDamage_t.
extern CharDamage_t* g_CharDamage_0077E848;
extern int32_t g_PlayerBackupSize_0077E84C;
extern TextureDictionary_t* g_CharDamageTextures_0077E850;
extern void* g_PlayerBackupMemory_0077E854;
extern Texture_t g_PlayerBackupTexture_0077E858;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0061B31D eax(s0,s1,s2,s3)
size_t fread(void* buffer, size_t size, size_t count, void* file);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* out, const Matrix* a, const Matrix* b);
// @abi 0x0060D950 void(s0,s1,s2,s3)
void Vec3_TransformPointArray_0060D950(Vec4* out, const Vec4* in, int32_t count, const Matrix* matrix);

// @abi 0x0057CA40 eax(ecx,s0,s1)
int32_t FxSystem_t_ForAllParticles_0057CA40(FxSystem_t* self, void* callback, void* argument);
// @abi 0x0057CAB0 void(s0,s1,s2)
void CalcBoundsCallback_0057CAB0(FxParticle_t* particle, int32_t kind, FxBounds** argument);
// @abi 0x0057CA00 void(ecx,s0)
void FxSystem_t_GetCompositeMatrix_0057CA00(FxSystem_t* self, Matrix* out);
// @abi 0x0057D5F0 eax(ecx,s0)
FxSphere_t* FxMemoryPool_t_AllocSphere_0057D5F0(FxMemoryPool_t* self, int32_t count);
// @abi 0x0057CE40 eax(ecx)
void* FxSphere_t_FxSphere_t_0057CE40(FxSphere_t* self);
// @abi 0x0057A2D0 eax(ecx)
void* FxManager_t_GetFrustumInfo_0057A2D0(FxManager_t* self);
// @abi 0x0057CEF0 eax(ecx,s0)
int32_t FxFrustumInfo_t_IsCollision_0057CEF0(const FxFrustumInfo_t* self, FxSphere_t* sphere);

// @abi 0x00595DE0 eax(ecx,s0,s1,s2)
word_t BloodSplatList_t_Add_00595DE0(BloodSplatList_t* self, word_t textureName, float u, float v);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x005CA850 eax(ecx)
void* Texture_t_Construct_005CA850(Texture_t* self);
// @abi 0x005CA810 al(ecx)
bool Texture_t_DestroyRaster_005CA810(Texture_t* self);
// @abi 0x005CA6C0 al(ecx,s0,s1,s2,s3)
bool Texture_t_CreateRaster_005CA6C0(Texture_t* self, int32_t width, int32_t height, int32_t depth, uint32_t flags);
// @abi 0x005CA510 eax(ecx,s0)
Texture_t* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name);
// @abi 0x005CA550 al(s0,s1)
bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t unused);
// Shared code: sets the name at 8 of a texture.
// @abi 0x0042AD60 void(ecx,s0)
void cAI_Goal_t_SetName_0042AD60(Texture_t* self, const char* name);
// Shared code: reads the D3D texture at 2C of a texture.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(Texture_t* self);
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// Whether DXUT is being shut down.
// @abi 0x0043C3A0 al()
bool DXUTIsShuttingDown_0043C3A0();

// @abi 0x005B8D30 void()
void CharDamage_t_LoadTextures_005B8D30();
// @abi 0x005B8EE0 void(ecx,s0)
void CharDamage_t_BackupPlayerSurface_005B8EE0(CharDamage_t* self, void* memory);
// @abi 0x005B9000 void(ecx,s0)
void CharDamage_t_RestorePlayerSurface_005B9000(CharDamage_t* self, void* memory);
// @abi 0x005B9770 void(ecx)
void CharDamage_t_ResetEntries_005B9770(CharDamage_t* self);
// @abi 0x005BAD70 void(ecx)
void CharDamage_t_AssignSurfaces_005BAD70(CharDamage_t* self);
}

// ---------------------------------------------------------------- particle systems

// Makes the system keep its own copy of the parent matrix, for when the parent goes away.
// @fn 0x0057D410 void(ecx)
extern "C" void FxSystem_t_CopyParentMatrix_0057D410(FxSystem_t* self)
{
    const Matrix* parent = self->parentMatrix;
    if (!parent) {
        return;
    }
    Matrix* copy = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (copy) {
        *copy = Matrix{};
        copy->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(copy);
    self->parentMatrix = copy;
    Matrix_t_operatorAssign_004ADEE0(copy, parent);
    self->ownsParentMatrix = 1;
}

// The box around all particles, or just the system's position if it has none.
// @fn 0x0057D480 void(ecx,s0)
extern "C" void FxSystem_t_GetBoundingBox_0057D480(FxSystem_t* self, FxBounds* out)
{
    out->minX = out->minY = out->minZ = 999999.0f;
    out->maxX = out->maxY = out->maxZ = -999999.0f;
    if (FxSystem_t_ForAllParticles_0057CA40(self, (void*)CalcBoundsCallback_0057CAB0, out) != 0) {
        return;
    }

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    FxSystem_t_GetCompositeMatrix_0057CA00(self, &matrix);
    out->minX = out->maxX = matrix.m[3][0];
    out->minY = out->maxY = matrix.m[3][1];
    out->minZ = out->maxZ = matrix.m[3][2];
}

// The blueprint's bounding sphere moved into the world. Returns 0 if there is none.
// @fn 0x0057D530 eax(ecx,s0)
extern "C" int32_t FxSystem_t_GetBoundingSphere_0057D530(FxSystem_t* self, FxSphere_t* out)
{
    if (!self->boundingSphere) {
        return 0;
    }

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    if (self->parentMatrix) {
        Matrix_Multiply_00403418(&matrix, &self->localMatrix, self->parentMatrix);
    } else {
        Matrix_t_operatorAssign_004ADEE0(&matrix, &self->localMatrix);
    }
    Vec3_TransformPointArray_0060D950((Vec4*)out->centre, (const Vec4*)self->boundingSphere->centre, 1, &matrix);
    out->radius = self->boundingSphere->radius;
    return 1;
}

// Gives the blueprint a bounding sphere, once, if the radius is more than 0.
// @fn 0x0057D730 void(ecx,s0,s1)
extern "C" void FxSystemBP_t_SetBoundingSphere_0057D730(FxSystemBP_t* self, const Vec4* centre, float radius)
{
    if (self->boundingSphere || !(radius > 0.0f)) {
        return;
    }
    const int32_t SPHERE_POOL = 10;
    FxSphere_t* sphere = FxMemoryPool_t_AllocSphere_0057D5F0(&g_FxManager_0076BF38.pools[SPHERE_POOL], 1);
    self->boundingSphere = sphere;
    sphere->centre[0] = centre->x;
    sphere->centre[1] = centre->y;
    sphere->centre[2] = centre->z;
    sphere->centre[3] = centre->w;
    self->boundingSphere->radius = radius;
}

// A system without a bounding sphere always counts as visible.
// @fn 0x0057D7A0 eax(ecx)
extern "C" int32_t FxSystem_t_IsVisible_0057D7A0(FxSystem_t* self)
{
    FxSphere_t sphere;
    FxSphere_t_FxSphere_t_0057CE40(&sphere);
    if (FxSystem_t_GetBoundingSphere_0057D530(self, &sphere)) {
        const FxFrustumInfo_t* frustum =
            (const FxFrustumInfo_t*)FxManager_t_GetFrustumInfo_0057A2D0(&g_FxManager_0076BF38);
        if (!FxFrustumInfo_t_IsCollision_0057CEF0(frustum, &sphere)) {
            return 0;
        }
    }
    return 1;
}

// @fn 0x0057DB50 al(s0,s1,s2)
extern "C" bool FxFread_0057DB50(void* file, void* buffer, uint32_t size)
{
    return fread(buffer, size, 1, file) != 0;
}

// ---------------------------------------------------------------- blood splat set-up

// @fn 0x00595950 void(ecx)
extern "C" void BloodSplatConfig_t_Init_00595950(BloodSplatConfig_t* self)
{
    AT(int32_t, self, 0xCD50) = 0;
    AT(uint8_t, self, 0xCD54) = 0;
    AT(float, self, 0xCDA0) = g_ZeroVector_0076CAC0.x;
    AT(float, self, 0xCDA4) = g_ZeroVector_0076CAC0.y;
    AT(float, self, 0xCDA8) = g_ZeroVector_0076CAC0.z;
    AT(float, self, 0xCDAC) = g_ZeroVector_0076CAC0.w;
    AT(CPed*, self, 0xCDB0) = nullptr;
    self->direction = BLOOD_NONE;

    BloodSplatLists* onVictim = (BloodSplatLists*)self;
    BloodSplatLists* onAttacker = onVictim + 1;
    for (int32_t kind = 0; kind < NUM_BLOOD_WEAPON_KINDS; kind++) {
        for (int32_t side = 0; side < NUM_BLOOD_SIDES; side++) {
            for (int32_t variant = 0; variant < NUM_BLOOD_VARIANTS; variant++) {
                (*onVictim)[kind][side][variant].count = 0;
                (*onAttacker)[kind][side][variant].count = 0;
            }
        }
    }
}

// The angle of (x, y) as a fraction of a full turn, 0 to 1.
// @fn 0x00595B80 st0(s0,s1)
extern "C" float BloodSplatConfig_t_AngleToUnit_00595B80(float x, float y)
{
    const double TWO_PI = 6.2831854820251465;  // the float value

    float angle = 0.0f;
    if (y != 0.0f || x != 0.0f) {
        angle = (float)atan2(y, x);
    }
    if (angle >= TWO_PI) {
        angle = (float)(angle - TWO_PI);
    } else if (angle < 0.0f) {
        angle = (float)(angle + TWO_PI);
    }
    return (float)(angle / TWO_PI);
}

// Notes the weapon and the attacker of the hit whose blood is about to be added. The attacker
// gets blood too. (The name is a guess from before this was clear.)
// @fn 0x00595D00 void(ecx,s0,s1)
extern "C" void BloodSplatConfig_t_SetDirection_00595D00(BloodSplatConfig_t* self, uint32_t weaponType, void* attacker)
{
    switch (weaponType) {
    case 0: self->direction = BLOOD_NONE; break;
    case 1: self->direction = BLOOD_BLUNT_LIGHT; break;
    case 2: self->direction = BLOOD_BLUNT_HARD; break;
    case 3: self->direction = BLOOD_BLADE_LIGHT; break;
    case 4: self->direction = BLOOD_BLADE_HARD; break;
    case 5: self->direction = BLOOD_FIST_LIGHT; break;
    case 6: self->direction = BLOOD_FIST_HARD; break;
    }
    self->pendingClump = attacker;
}

// Adds one splat, as read from the text file, to the list it belongs to.
// @fn 0x00595E20 void(ecx,s0,s1,s2,s3,s4,s5:b,s6)
extern "C" void BloodSplatConfig_t_AddSplatEntry_00595E20(BloodSplatConfig_t* self, int32_t weaponKind, int32_t side,
                                                          word_t textureName, float u, float v, bool onAttacker,
                                                          int32_t variant)
{
    if (onAttacker) {
        weaponKind += NUM_BLOOD_WEAPON_KINDS;
    }
    int32_t index = (weaponKind * NUM_BLOOD_SIDES + side) * NUM_BLOOD_VARIANTS + variant;
    BloodSplatList_t* lists = (BloodSplatList_t*)self;
    BloodSplatList_t_Add_00595DE0(&lists[index], textureName, u, v);
}

// The world matrix of the bone that was hit last, or of a default bone if that was another ped.
// @fn 0x00596720 eax(ecx,s0)
extern "C" Matrix* BloodSplatConfig_t_GetBoneMatrix_00596720(BloodSplatConfig_t* self, CPed* ped)
{
    CPed* hitPed = AT(CPed*, self, 0xCDB0);
    int32_t boneId = DEFAULT_HIT_BONE;
    if (hitPed && hitPed == ped) {
        boneId = AT(int32_t, self, 0xCD9C);
    }
    Frame_t* bone = (Frame_t*)CPed_GetBoneNode_004F7E00(ped, boneId);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    return &bone->world;
}

// ---------------------------------------------------------------- blood on the screen

// Takes the splat out of the list it is in and puts it at the front of another.
static void MoveToFront(ScreenSplat_t* head, ScreenSplat_t* splat)
{
    ScreenSplat_t* first = head->next;
    if (splat->prev) {
        splat->prev->next = splat->next;
    }
    if (splat->next) {
        splat->next->prev = splat->prev;
    }
    head->next = splat;
    splat->prev = head;
    splat->next = first;
    if (first) {
        first->prev = splat;
    }
}

// @fn 0x005B7300 void(ecx,s0)
extern "C" void ScreenSplatPool_t_MoveToFree_005B7300(ScreenSplatPool_t* self, ScreenSplat_t* splat)
{
    MoveToFront(&((ScreenSplatPoolData*)self)->freeHead, splat);
}

// @fn 0x005B7350 void(ecx,s0)
extern "C" void ScreenSplatPool_t_MoveToActive_005B7350(ScreenSplatPool_t* self, ScreenSplat_t* splat)
{
    MoveToFront(&((ScreenSplatPoolData*)self)->activeHead, splat);
}

// Takes the first free splat, or returns null.
// @fn 0x005B73A0 eax(ecx)
extern "C" ScreenSplat_t* ScreenSplatPool_t_PopFree_005B73A0(ScreenSplatPool_t* self)
{
    ScreenSplat_t* head = &((ScreenSplatPoolData*)self)->freeHead;
    ScreenSplat_t* splat = head->next;
    if (splat) {
        head->next = splat->next;
        if (splat->next) {
            splat->next->prev = head;
        }
        splat->next = nullptr;
        splat->prev = nullptr;
    }
    return splat;
}

// Wipes the screen: every splat goes to the free list.
// @fn 0x005B73E0 void(ecx)
extern "C" void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self)
{
    ScreenSplatPoolData* pool = (ScreenSplatPoolData*)self;
    pool->freeHead.prev = nullptr;
    pool->freeHead.next = nullptr;
    pool->activeHead.prev = nullptr;
    pool->activeHead.next = nullptr;
    for (int32_t i = 0; i < NUM_SCREEN_SPLATS; i++) {
        pool->splats[i].prev = nullptr;
        pool->splats[i].next = nullptr;
    }
    for (int32_t i = 0; i < NUM_SCREEN_SPLATS; i++) {
        ScreenSplatPool_t_MoveToFree_005B7300(self, &pool->splats[i]);
    }
}

// @fn 0x005B89C0 eax(ecx)
extern "C" void* ScreenSplatPool_t_Ctor_005B89C0(ScreenSplatPool_t* self)
{
    ScreenSplatPoolData* pool = (ScreenSplatPoolData*)self;
    for (int32_t i = 0; i < NUM_SCREEN_SPLATS; i++) {
        for (int32_t j = 0; j < 4; j++) {
            pool->splats[i].unk_0[j] = 0.0f;
        }
    }
    for (int32_t j = 0; j < 4; j++) {
        pool->activeHead.unk_0[j] = 0.0f;
        pool->freeHead.unk_0[j] = 0.0f;
        pool->unk_E5C[j] = 0.0f;
    }
    ScreenSplatPool_t_Reset_005B73E0(self);

    pool->unk_E6C = 10.0f;
    pool->unk_E70 = 95.0f;
    pool->unk_E74 = 50.0f;
    pool->unk_E78 = 0.15f;
    pool->unk_E7C = 0.15f;
    pool->unk_E80 = 4;
    pool->unk_E84 = -0.005f;
    pool->unk_E88 = 104;
    pool->unk_E8C = 1;
    pool->unk_E90 = 1;
    pool->unk_E94 = 45;
    pool->unk_E98 = 0.33f;
    pool->unk_E9C = 1;
    pool->cameraRadius = 0.5f;
    pool->unk_EA4 = 0.03f;
    pool->unk_EA8 = 0.03f;
    pool->unk_EAC = 30000.0f;
    pool->unk_EB0 = 3.0f;
    pool->unk_EB4 = 15;
    return self;
}

// ---------------------------------------------------------------- blood on characters

// @fn 0x005BB230 eax(ecx)
extern "C" void* CharDamageEntry_t_Ctor_005BB230(CharDamageEntry_t* self)
{
    for (int32_t i = 0; i < MAX_DAMAGE_SPLATS; i++) {
        CharDamageSplat_t* splat = &self->splats[i];
        splat->texture = nullptr;
        splat->raster = nullptr;
        splat->u = 0;
        splat->v = 0;
        splat->angle = 0;
    }
    return self;
}

// The eight textures that characters' blood is drawn into; the first is the player's.
static Texture_t* DamageSurfaces(CharDamage_t* self)
{
    return (Texture_t*)self->unk_11FC4;
}

// @fn 0x005B8C60 eax(ecx)
extern "C" void* CharDamage_t_Ctor_005B8C60(CharDamage_t* self)
{
    for (int32_t i = 0; i < NUM_DAMAGE_ENTRIES; i++) {
        CharDamageEntry_t_Ctor_005BB230(&self->entries[i]);
    }
    for (int32_t i = 0; i < NUM_DAMAGE_SURFACES; i++) {
        Texture_t_Construct_005CA850(&DamageSurfaces(self)[i]);
    }
    return self;
}

// @fn 0x005B8CB0 al(ecx)
extern "C" bool CharDamage_t_ReleaseSurfaces_005B8CB0(CharDamage_t* self)
{
    Texture_t_DestroyRaster_005CA810(&g_PlayerBackupTexture_0077E858);
    for (int32_t i = 0; i < NUM_DAMAGE_SURFACES; i++) {
        Texture_t_DestroyRaster_005CA810(&DamageSurfaces(self)[i]);
    }
    return true;
}

// The one CharDamage_t, made on first use.
// @fn 0x005B8D00 eax()
extern "C" CharDamage_t* CharDamage_t_GetInstance_005B8D00()
{
    if (!g_CharDamage_0077E848) {
        CharDamage_t* damage = (CharDamage_t*)Mem_Alloc_00580ED0(sizeof(CharDamage_t));
        if (damage) {
            damage = (CharDamage_t*)CharDamage_t_Ctor_005B8C60(damage);
        }
        g_CharDamage_0077E848 = damage;
    }
    return g_CharDamage_0077E848;
}

// @fn 0x005B8D50 void()
extern "C" void CharDamage_t_FreeTextures_005B8D50()
{
    if (g_CharDamageTextures_0077E850) {
        TextureDictionary_t_Destroy_005CA550(g_CharDamageTextures_0077E850, 0);
        g_CharDamageTextures_0077E850 = nullptr;
    }
}

// Remembers the viewport, render target and depth buffer before drawing into a texture.
// @fn 0x005B8D70 al(ecx)
extern "C" bool CharDamage_t_SaveRenderTarget_005B8D70(CharDamage_t* self)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0xC0), device, (void*)self->unk_0);  // GetViewport

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x98), device, (uint32_t)0, &self->savedSurface);  // GetRenderTarget

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0xA0), device, &self->savedDepth);  // GetDepthStencilSurface

    self->renderTargetSet = true;
    return true;
}

// @fn 0x005B8DC0 al(ecx)
extern "C" bool CharDamage_t_RestoreRenderTarget_005B8DC0(CharDamage_t* self)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0xBC), device, (void*)self->unk_0);  // SetViewport

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x9C), device, (void*)nullptr);  // SetDepthStencilSurface

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x94), device, (uint32_t)0, self->savedSurface);  // SetRenderTarget

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x9C), device, self->savedDepth);  // SetDepthStencilSurface

    CallStd<uint32_t>(VFUNC(self->savedSurface, 0x8), self->savedSurface);  // Release
    CallStd<uint32_t>(VFUNC(self->savedDepth, 0x8), self->savedDepth);
    self->savedSurface = nullptr;
    self->savedDepth = nullptr;
    self->renderTargetSet = false;
    return true;
}

// Clears one of the damage textures to nothing.
static void ClearDamageSurface(CharDamage_t* self, Texture_t* texture)
{
    CharDamage_t_SaveRenderTarget_005B8D70(self);

    void* d3dTexture = cAI_GoalDefinition_t_GetType_0045EC60(texture);
    void* surface = nullptr;
    CallStd<int32_t>(VFUNC(d3dTexture, 0x48), d3dTexture, (uint32_t)0, &surface);  // GetSurfaceLevel

    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x94), device, (uint32_t)0, surface);  // SetRenderTarget

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x9C), device, (void*)nullptr);  // SetDepthStencilSurface

    const uint32_t CLEAR_TARGET = 1;  // D3DCLEAR_TARGET
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0xAC), device, (uint32_t)0, (void*)nullptr, CLEAR_TARGET, (uint32_t)0, 1.0f,
                     (uint32_t)0);  // Clear

    CallStd<uint32_t>(VFUNC(surface, 0x8), surface);  // Release
    CharDamage_t_RestoreRenderTarget_005B8DC0(self);
}

// @fn 0x005B8E40 void(ecx)
extern "C" void CharDamage_t_ClearAllSurfaces_005B8E40(CharDamage_t* self)
{
    for (int32_t i = 0; i < NUM_DAMAGE_SURFACES; i++) {
        ClearDamageSurface(self, &DamageSurfaces(self)[i]);
    }
}

// Clears the player's texture only.
// @fn 0x005B9110 void(ecx)
extern "C" void CharDamage_t_ClearSurface_005B9110(CharDamage_t* self)
{
    ClearDamageSurface(self, &DamageSurfaces(self)[0]);
}

static bool IsEntryOf(const CharDamageEntry_t* entry, const void* entity)
{
    return !(entry->flags & DAMAGE_ENTRY_REMOVED) && entry->entity == entity;
}

// Picks the blood texture to draw the entity with, or none. A head uses its ped's.
// @fn 0x005B91A0 void(ecx,s0)
extern "C" void CharDamage_t_SelectEntity_005B91A0(CharDamage_t* self, CEntity* entity)
{
    AT(void*, self, 0x12324) = nullptr;
    if (!entity) {
        return;
    }
    if ((entity->classFlags & CLASS_PED_HEAD) == CLASS_PED_HEAD) {
        CEntity* owner = (CEntity*)((CPedHead*)entity)->ownerPed;
        if (owner) {
            entity = owner;
        }
    }
    for (uint32_t i = 0; i < self->activeCount; i++) {
        if (IsEntryOf(self->activeEntries[i], entity)) {
            AT(void*, self, 0x12324) = self->activeEntries[i]->surface;
            return;
        }
    }
}

// @fn 0x005B9250 eax(s0)
extern "C" Texture_t* CharDamage_t_FindTexture_005B9250(const char* name)
{
    if (!g_CharDamageTextures_0077E850) {
        return nullptr;
    }
    return TextureDictionary_t_FindTexture_005CA510(g_CharDamageTextures_0077E850, name);
}

// Where on the texture the splat goes, in 1/256ths.
// @fn 0x005BB170 void(ecx,s0,s1)
extern "C" void CharDamageSplat_t_SetUv_005BB170(CharDamageSplat_t* self, float u, float v)
{
    self->u = (uint8_t)(int32_t)(u * 256.0);
    self->v = (uint8_t)(int32_t)(v * 256.0);
}

// Sets the splat's texture and finds the "funky" one of the same size that goes with it.
// @fn 0x005BB1D0 void(ecx,s0)
extern "C" void CharDamageSplat_t_SetTexture_005BB1D0(CharDamageSplat_t* self, Texture_t* texture)
{
    char name[64];
    self->texture = texture;
    sprintf(name, "funky_%u_%u", texture->width, texture->height);
    CharDamage_t_GetInstance_005B8D00();
    self->raster = CharDamage_t_FindTexture_005B9250(name);
}

// Does nothing once the entry is full.
// @fn 0x005BB290 void(ecx,s0,s1,s2,s3:w)
extern "C" void CharDamageEntry_t_AddSplat_005BB290(CharDamageEntry_t* self, float u, float v, Texture_t* texture,
                                                    int16_t angle)
{
    if (self->splatCount >= MAX_DAMAGE_SPLATS) {
        return;
    }
    CharDamageSplat_t_SetUv_005BB170(&self->splats[self->splatCount], u, v);
    CharDamageSplat_t_SetTexture_005BB1D0(&self->splats[self->splatCount], texture);
    self->splats[self->splatCount].angle = angle;
    self->splatCount++;
}

// True if it must be redrawn or has splats that are not drawn yet.
// @fn 0x005BB300 eax(ecx)
extern "C" int32_t CharDamageEntry_t_NeedsRender_005BB300(const CharDamageEntry_t* self)
{
    return (self->flags & DAMAGE_ENTRY_REDRAW) || self->drawnCount < self->splatCount ? 1 : 0;
}

// Puts a splat of blood on the entity. Nothing happens while the first entry (the player's) has
// no texture to draw into. The original does not check that there is room for a new entry.
// @fn 0x0042E79E void(ecx,s0,s1,s2,s3,s4)
extern "C" void CharDamage_t_AddDamage_0042E79E(CharDamage_t* self, void* entity, float u, float v,
                                                const char* textureName, int32_t angle)
{
    if (!self->entries[0].surface) {
        return;
    }

    CharDamageEntry_t* entry = nullptr;
    for (uint32_t i = 0; i < self->entryCount; i++) {
        if (IsEntryOf(&self->entries[i], entity)) {
            entry = &self->entries[i];
            break;
        }
    }
    if (!entry) {
        entry = &self->entries[self->entryCount];
        entry->entity = entity;
        self->entryCount++;
    }

    Texture_t* texture = TextureDictionary_t_FindTexture_005CA510(g_CharDamageTextures_0077E850, textureName);
    CharDamageEntry_t_AddSplat_005BB290(entry, u, v, texture, (int16_t)angle);
}

// Marks the entity's entry as removed, when the entity is destroyed.
// @fn 0x005B9320 void(ecx,s0)
extern "C" void CharDamage_t_FindEntry_005B9320(CharDamage_t* self, void* entity)
{
    for (uint32_t i = 0; i < self->entryCount; i++) {
        if (IsEntryOf(&self->entries[i], entity)) {
            self->entries[i].flags |= DAMAGE_ENTRY_REMOVED;
            return;
        }
    }
}

// @fn 0x005B9700 void()
extern "C" void CharDamage_t_Shutdown_005B9700()
{
    CharDamage_t_FreeTextures_005B8D50();
    if (g_PlayerBackupMemory_0077E854) {
        Mem_Free_00580EF0(g_PlayerBackupMemory_0077E854);
        g_PlayerBackupMemory_0077E854 = nullptr;
    }
}

// Copies the player's blood texture to memory, so that it survives a lost device.
// @fn 0x005B9730 void(ecx)
extern "C" void CharDamage_t_BackupPlayer_005B9730(CharDamage_t* self)
{
    if (!cAI_GoalDefinition_t_GetType_0045EC60(&DamageSurfaces(self)[0])) {
        return;
    }
    if (!DXUTIsShuttingDown_0043C3A0() && g_PlayerBackupMemory_0077E854) {
        CharDamage_t_BackupPlayerSurface_005B8EE0(self, g_PlayerBackupMemory_0077E854);
    }
}

// @fn 0x005B9760 void(ecx)
extern "C" void CharDamage_t_RestorePlayer_005B9760(CharDamage_t* self)
{
    if (g_PlayerBackupMemory_0077E854) {
        CharDamage_t_RestorePlayerSurface_005B9000(self, g_PlayerBackupMemory_0077E854);
    }
}

// @fn 0x005B9840 void(ecx,s0:b)
extern "C" void CharDamage_t_Reset_005B9840(CharDamage_t* self, bool clearPlayer)
{
    self->entryCount = 0;
    self->activeCount = 0;
    AT(void*, self, 0x12324) = nullptr;
    AT(uint32_t, self, 0x1232C) = 0;
    CharDamage_t_ResetEntries_005B9770(self);
    if (clearPlayer) {
        CharDamage_t_ClearSurface_005B9110(self);
    }
}

// (Re)creates the player's backup texture and the eight damage textures.
// @fn 0x005B9B50 al(ecx)
extern "C" bool CharDamage_t_CreateSurfaces_005B9B50(CharDamage_t* self)
{
    CharDamage_t_ReleaseSurfaces_005B8CB0(self);

    // The depth of 1 is what the original passes.
    cAI_Goal_t_SetName_0042AD60(&g_PlayerBackupTexture_0077E858, "sm_oPlayerBackup");
    Texture_t_CreateRaster_005CA6C0(&g_PlayerBackupTexture_0077E858, DAMAGE_SURFACE_SIZE, DAMAGE_SURFACE_SIZE, 1, 0x40001);
    for (int32_t i = 0; i < NUM_DAMAGE_SURFACES; i++) {
        Texture_t* surface = &DamageSurfaces(self)[i];
        cAI_Goal_t_SetName_0042AD60(surface, "Char Damage Blood X");
        Texture_t_CreateRaster_005CA6C0(surface, DAMAGE_SURFACE_SIZE, DAMAGE_SURFACE_SIZE, 1, 0x10001);
    }

    CharDamage_t_ClearAllSurfaces_005B8E40(self);
    CharDamage_t_RestorePlayer_005B9760(self);
    return true;
}

// @fn 0x005B9BD0 void(ecx)
extern "C" void CharDamage_t_Init_005B9BD0(CharDamage_t* self)
{
    CharDamage_t_LoadTextures_005B8D30();
    g_PlayerBackupSize_0077E84C = PLAYER_BACKUP_SIZE;
    self->savedSurface = nullptr;
    self->savedDepth = nullptr;
    self->renderTargetSet = false;
    AT(uint32_t, self, 0x1232C) = 0;
    CharDamage_t_CreateSurfaces_005B9B50(self);
    if (!g_PlayerBackupMemory_0077E854) {
        g_PlayerBackupMemory_0077E854 = Mem_Alloc_00580ED0(PLAYER_BACKUP_SIZE);
        memset(g_PlayerBackupMemory_0077E854, 0, PLAYER_BACKUP_SIZE);
    }
}

// Shares out the damage textures, and backs up the player's when the time set for it has come.
// @fn 0x005BB160 void(ecx)
extern "C" void CharDamage_t_Update_005BB160(CharDamage_t* self)
{
    CharDamage_t_AssignSurfaces_005BAD70(self);
    uint32_t backupTime = AT(uint32_t, self, 0x1232C);
    if (backupTime != 0 && backupTime < g_GameTimeMs_006ECE6C) {
        AT(uint32_t, self, 0x1232C) = 0;
        CharDamage_t_BackupPlayer_005B9730(self);
    }
}
