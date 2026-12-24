// Loading of particle system blueprints, blood on characters, breaking glass, clouds, fog patches
// and coronas.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BloodEvent_t.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/BloodSplatList_t.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CFogPatch_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamageEntry_t.h"
#include "mh2/classes/CharDamageSplat_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxMemoryPool_t.h"
#include "mh2/classes/FxPrimBP_c.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/GlassShard_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/WorldSector_t.h"

// The whole of a GlassShard_t: one triangle of a broken pane.
struct GlassShardData {
    Matrix* matrix;
    Vec4 vertices[3];
    Vec4 unk_34;
    Vec2 texCoords[3];
    int32_t falling;
    float groundY;  // the shard stops here
    uint8_t unk_64[0x4];
    bool ignoresGround;  // falls on to y = -1000 (?)
    uint8_t unk_69;
    uint8_t unk_6A;
    uint8_t unk_6B;
    Vec4 unk_6C;
    uint8_t unk_7C[0x4];
};
MH2_OFFSET(GlassShardData, texCoords, 0x44);
MH2_OFFSET(GlassShardData, falling, 0x5C);
MH2_OFFSET(GlassShardData, ignoresGround, 0x68);
MH2_SIZE(GlassShardData, 0x80);

// The look of a corona drawn as a sprite. Each corona has its own copy.
struct CoronaSpriteParams {
    uint8_t unk_0[0x4];
    int32_t red;
    int32_t green;
    int32_t blue;
    float farDistance;
    float minIntensity;
    float maxIntensity;
    float minWidth;
    float width;
    float minHeight;
    float height;
    void* texture;
};
MH2_OFFSET(CoronaSpriteParams, texture, 0x2C);
MH2_SIZE(CoronaSpriteParams, 0x30);

// Where a corona is on the screen, worked out anew for every camera.
struct CoronaView {
    uint8_t unk_0[0x20];
    float unk_20;
    Vec4 position;  // in the world, then moved into the space of the screen (z is the depth)
    Vec4 projected;  // x and y divided by the depth
    float intensity;   // 0 to 255
    int32_t brightness;  // 0 to 255, of the light
    float x;  // the sprite's rectangle
    float y;
    float width;
    float height;
    float distance;  // from the camera
    Vec4 cameraPosition;
};
MH2_OFFSET(CoronaView, position, 0x24);
MH2_OFFSET(CoronaView, intensity, 0x44);
MH2_OFFSET(CoronaView, x, 0x4C);
MH2_OFFSET(CoronaView, distance, 0x5C);
MH2_SIZE(CoronaView, 0x70);

// The whole of a Corona_t.
struct CoronaData {
    const CEntityLight* light;
    int32_t unk_4;
    int32_t active;
    Vec4 position;
    float groundY;
    uint32_t flags;
    uint16_t seed;
    uint8_t unk_26[0x2];
    int32_t unk_28;
    int32_t unk_2C;
    CoronaSpriteParams look;
    CoronaView* view;
};
MH2_OFFSET(CoronaData, position, 0xC);
MH2_OFFSET(CoronaData, look, 0x30);
MH2_OFFSET(CoronaData, view, 0x60);
MH2_SIZE(CoronaData, 0x64);

// What ColResult_t::entity points at when the world was hit.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};
MH2_SIZE(WorldTriangle, 0x20);

struct LockedRect {  // D3DLOCKED_RECT
    int32_t pitch;
    void* bits;
};

enum {
    kPoolPointers = 7,  // FxManager_t::pools
    kPoolEmitterBP = 9,

    kNumBloodSides = 5,
    kNumBloodVariants = 3,
    kBloodOnAttacker = 6,  // added to the weapon kind
    kBloodNone = 7,        // BloodSplatConfig_t::direction, the kind of weapon
    kDefaultHitBone = 1001,

    kExecutionHeadExplosion = 35,
    kExecutionStages = 4,
    kHeadExplosionStage = 2,

    kNumDamageEntries = 100,
    kNumDamageSurfaces = 8,
    kDamageSurfaceSize = 512,  // pixels, both ways
    kPlayerBackupDelay = 1500,  // ms

    kEntryRedraw = 1,  // CharDamageEntry_t::flags
    kEntryForgetSplats = 2,

    kLockReadOnly = 0x10,  // D3DLOCK_READONLY
    kClearTarget = 1,      // D3DCLEAR_TARGET

    kState_DepthTest = 6,  // the game's own numbering of the render states
    kState_DepthWrite = 8,
    kState_Unknown9 = 9,
    kState_AlphaBlend = 12,
    kState_AlphaTest = 14,
    kState_Fog = 21,
    kState_Lighting = 31,
    kState_CullMode = 41,

    kNumGlassPanes = 5,
    kNumFogPoints = 9,
    kNumCoronas = 96,
    kCoronaSprite = 1,  // Corona_t::flags

    kDeleteMemory = 1,  // flags of the deleting destructors
    kDeleteArray = 2,
};

extern "C" {
extern FxManager_t g_FxManager_0076BF38;
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern uint8_t* g_SaveProfile_007604B0;
extern Texture_t g_PlayerBackupTexture_0077E858;
extern bool g_UseSplatRasters_0077E8C4;
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;

extern Vec2 g_GlassTriangles_006D7858[kNumGlassPanes][3];
extern Vec2 g_GlassTriangleCentres_0078FB64[kNumGlassPanes];
extern int32_t g_LastBrokenGlass_0078FB8C;
extern int32_t g_CurrentGlassPane_0078FBA8;
extern GlassShardData* g_GlassPanes_0078FBAC[kNumGlassPanes];

extern Camera_t* g_Camera_00789488;
extern float g_WindStrength_00796158;  // (?)
extern float g_CloudScroll_0078FC84;
extern float g_CloudRotation_0078FC88;

extern int32_t g_NumFogPatches_00790140;
extern CFogPatch_t g_FogPatches_00790148[];

extern CoronaSpriteParams g_CoronaSprite_00791CC8;
extern CoronaData g_Coronas_00791D00[kNumCoronas];
extern float g_ImDepth2D_0079D0EC;  // z given to every 2D vertex

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00414A10 void(s0,s1,s2,s3)
void VectorDestructorIterator_00414A10(void* array, uint32_t stride, int32_t count, void* destructor);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);

// @abi 0x0057DA60 eax(s0,s1,s2)
word_t FxReadFile_0057DA60(void* file, void* buffer, uint32_t size);
// @abi 0x0057CE40 eax(ecx)
void* FxSphere_t_FxSphere_t_0057CE40(FxSphere_t* self);
// @abi 0x0057D730 void(ecx,s0,s1)
void FxSystemBP_t_SetBoundingSphere_0057D730(FxSystemBP_t* self, const Vec4* centre, float radius);
// @abi 0x0057CB80 eax(ecx,s0)
void* FxMemoryPool_t_AllocPointers_0057CB80(FxMemoryPool_t* self, int32_t count);
// @abi 0x0057CC70 eax(ecx,s0)
FxEmitterBP_c* FxMemoryPool_t_AllocEmitterBP_0057CC70(FxMemoryPool_t* self, int32_t count);

// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// @abi 0x005B5B80 eax(ecx,s0,s1,s2)
const BloodEvent_t* ExecutionData_t_GetBloodEvent_005B5B80(
    ExecutionData_t* self, word_t execution, word_t stage, word_t index);

// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x0042E79E void(ecx,s0,s1,s2,s3,s4)
void CharDamage_t_AddDamage_0042E79E(
    CharDamage_t* self, void* entity, float u, float v, const char* textureName, int32_t angle);
// @abi 0x005B8D70 al(ecx)
bool CharDamage_t_SaveRenderTarget_005B8D70(CharDamage_t* self);
// @abi 0x005B8DC0 al(ecx)
bool CharDamage_t_RestoreRenderTarget_005B8DC0(CharDamage_t* self);
// @abi 0x005BB260 void(ecx)
void CharDamageEntry_t_Reset_005BB260(CharDamageEntry_t* self);
// @abi 0x005BB300 eax(ecx)
int32_t CharDamageEntry_t_NeedsRender_005BB300(const CharDamageEntry_t* self);
// Shared code: reads the D3D texture at 2C of a texture.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(Texture_t* self);
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();

// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t sourceBlend, word_t destBlend);
// @abi 0x0060CEA0 void()
void Begin2DMode_0060CEA0();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x00608970 void(s0,s1)
void CIm_t_SetDepthFromDistance_00608970(float distance, const Camera_t* camera);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x005CFAE0 eax(ecx,s0,s1)
Vec4* WorldSector_t_GetTriangleColour_005CFAE0(WorldSector_t* self, Vec4* colour, int32_t triangle);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* camera, Matrix* out);

// @abi 0x005E8850 eax()
int32_t CCoronas_t_FindFreeSlot_005E8850();
// @abi 0x005E8C20 st0()
float CCoronas_t_GetIntensity_005E8C20();
// @abi 0x005E93B0 al(s0,s1)
bool CCoronas_t_ComputeSpriteSize_005E93B0(Camera_t* camera, CoronaData* corona);
}

// ---------------------------------------------------------------- particle system blueprints

// Reads a blueprint and its emitters from the particle project file. Always returns 0.
// @fn 0x0057D940 eax(ecx,s0,s1,s2)
extern "C" int32_t FxSystemBP_t_Load_0057D940(FxSystemBP_t* self, word_t /*unused*/, void* file, void* textures)
{
    int32_t version;  // not looked at (?)
    FxReadFile_0057DA60(file, &version, 4);
    FxReadFile_0057DA60(file, &self->nameHash, 4);
    FxReadFile_0057DA60(file, &self->length, 4);
    FxReadFile_0057DA60(file, &self->cullDistance, 2);
    FxReadFile_0057DA60(file, &self->playMode, 1);

    // The file has a flag here that says whether a bounding sphere follows.
    FxReadFile_0057DA60(file, &self->boundingSphere, 4);
    if (AT(int32_t, &self->boundingSphere, 0) != 0) {
        self->boundingSphere = nullptr;
        FxSphere_t sphere;
        FxSphere_t_FxSphere_t_0057CE40(&sphere);
        FxReadFile_0057DA60(file, sphere.centre, 16);
        FxReadFile_0057DA60(file, &sphere.radius, 4);
        FxSystemBP_t_SetBoundingSphere_0057D730(self, (const Vec4*)sphere.centre, sphere.radius);
    }

    FxReadFile_0057DA60(file, &self->numPrims, 1);
    self->prims =
        (FxPrimBP_c**)FxMemoryPool_t_AllocPointers_0057CB80(&g_FxManager_0076BF38.pools[kPoolPointers], self->numPrims);
    for (int8_t i = 0; i < self->numPrims; i++) {
        self->prims[i] = FxMemoryPool_t_AllocEmitterBP_0057CC70(&g_FxManager_0076BF38.pools[kPoolEmitterBP], 1);
        FxPrimBP_c* prim = self->prims[i];
        CallThis<int32_t>(VFUNC(prim, 0x4), prim, file, textures);  // Load
    }
    return 0;
}

// ---------------------------------------------------------------- blood on characters

// The number of variants in use, at least 1. Only the ones at the end may be empty.
static int32_t CountBloodVariants(const BloodSplatList_t* variants)
{
    int32_t count = kNumBloodVariants;
    while (count > 1 && variants[count - 1].count == 0) {
        count--;
    }
    return count;
}

// Puts blood on a ped that was hit, and on the attacker if there is one. Which splats depends on
// the kind of weapon and the side of the body.
// @fn 0x005959F0 void(ecx,s0,s1)
extern "C" void BloodSplatConfig_t_SplatWeaponHit_005959F0(BloodSplatConfig_t* self, CPed* ped, int32_t side)
{
    int32_t weaponKind = self->direction;
    if (weaponKind == kBloodNone) {
        return;
    }

    const BloodSplatList_t* lists = (const BloodSplatList_t*)self;
    const BloodSplatList_t* splats = &lists[(weaponKind * kNumBloodSides + side) * kNumBloodVariants];
    splats += RandomIntInRange_0057DBB0(0, CountBloodVariants(splats) - 1);
    for (uint32_t i = 0; i < (uint32_t)splats->count; i++) {
        const BloodEvent_t* splat = &splats->events[i];
        CharDamage_t_AddDamage_0042E79E(
            CharDamage_t_GetInstance_005B8D00(), ped, splat->value18, splat->value1C, splat->name, 0);
    }

    if (self->pendingClump) {
        splats = &lists[((weaponKind + kBloodOnAttacker) * kNumBloodSides + side) * kNumBloodVariants];
        // Bug in the original: no -1 here, so it can pick the list after the last one in use.
        splats += RandomIntInRange_0057DBB0(0, CountBloodVariants(splats));
        for (uint32_t i = 0; i < (uint32_t)splats->count; i++) {
            const BloodEvent_t* splat = &splats->events[i];
            CharDamage_t_AddDamage_0042E79E(CharDamage_t_GetInstance_005B8D00(), self->pendingClump, splat->value18,
                                            splat->value1C, splat->name, 0);
        }
        self->pendingClump = nullptr;
    }

    self->hitBoneId = kDefaultHitBone;
    AT(CPed*, self, 0xCDB0) = ped;
}

static ExecutionData_t* GetExecutionData()
{
    if (!g_ExecutionData_0077B4DC) {
        ExecutionData_t* data = (ExecutionData_t*)Mem_Alloc_00580ED0(sizeof(ExecutionData_t));
        g_ExecutionData_0077B4DC = data ? ExecutionData_t_Ctor_005B5AD0(data) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

// Covers a ped whose head explodes with the blood of the execution made for that.
// @fn 0x00595C30 void(ecx,s0)
extern "C" void BloodSplatConfig_t_ApplyExecutionBlood_00595C30(BloodSplatConfig_t* /*self*/, CPed* ped)
{
    if (!ped) {
        return;
    }
    const int32_t index = kExecutionHeadExplosion * kExecutionStages + kHeadExplosionStage;
    uint32_t count = (uint32_t)GetExecutionData()->bloodEventCount[index];
    for (uint32_t i = 0; i < count; i++) {
        const BloodEvent_t* splat = ExecutionData_t_GetBloodEvent_005B5B80(
            GetExecutionData(), kExecutionHeadExplosion, kHeadExplosionStage, i);
        CharDamage_t_AddDamage_0042E79E(
            CharDamage_t_GetInstance_005B8D00(), ped, splat->value18, splat->value1C, splat->name, 0);
    }
}

// The textures the blood is drawn into. The first is the player's.
static Texture_t* DamageSurfaces(CharDamage_t* self)
{
    return &AT(Texture_t, self, 0x11FC4);
}

static void* GetSurface(void* d3dTexture)
{
    void* surface;
    CallStd<int32_t>(VFUNC(d3dTexture, 0x48), d3dTexture, (uint32_t)0, &surface);  // GetSurfaceLevel
    return surface;
}

static void ReleaseSurface(void* surface)
{
    CallStd<uint32_t>(VFUNC(surface, 0x8), surface);  // Release
}

static void DrawInto(void* surface)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x94), device, (uint32_t)0, surface);  // SetRenderTarget
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x9C), device, (void*)nullptr);  // SetDepthStencilSurface
}

// The saved copy of the player's texture is kept behind the save game unless told otherwise.
static uint32_t* PlayerPixels(void* memory)
{
    return (uint32_t*)(memory ? memory : g_SaveProfile_007604B0 + 0x582FC);
}

// Copies the player's blood from the graphics card to memory (null: the save game).
// @fn 0x005B8EE0 void(ecx,s0)
extern "C" void CharDamage_t_BackupPlayerSurface_005B8EE0(CharDamage_t* self, void* memory)
{
    Texture_t* playerTexture = &DamageSurfaces(self)[0];
    if (!cAI_GoalDefinition_t_GetType_0045EC60(playerTexture)) {
        return;
    }
    void* playerSurface = GetSurface(cAI_GoalDefinition_t_GetType_0045EC60(playerTexture));
    void* backupSurface = GetSurface(cAI_GoalDefinition_t_GetType_0045EC60(&g_PlayerBackupTexture_0077E858));

    void* device = GetD3DDevice_00404010();
    int32_t failed =
        CallStd<int32_t>(VFUNC(device, 0x80), device, playerSurface, backupSurface);  // GetRenderTargetData
    if (failed != 0) {
        ReleaseSurface(playerSurface);
        ReleaseSurface(backupSurface);
        return;
    }

    uint32_t* out = PlayerPixels(memory);
    void* backup = cAI_GoalDefinition_t_GetType_0045EC60(&g_PlayerBackupTexture_0077E858);
    LockedRect locked;
    if (CallStd<int32_t>(VFUNC(backup, 0x4C), backup, (uint32_t)0, &locked, (void*)nullptr,
                         (uint32_t)kLockReadOnly) == 0) {  // LockRect
        for (uint32_t y = 0; y < kDamageSurfaceSize; y++) {
            for (uint32_t x = 0; x < kDamageSurfaceSize; x++) {
                *out++ = ((const uint32_t*)locked.bits)[((uint32_t)locked.pitch >> 2) * y + x];
            }
        }
        CallStd<int32_t>(VFUNC(backup, 0x50), backup, (uint32_t)0);  // UnlockRect
    }
    ReleaseSurface(backupSurface);
    ReleaseSurface(playerSurface);
}

// Copies the player's blood from memory (null: the save game) back to the graphics card.
// @fn 0x005B9000 void(ecx,s0)
extern "C" void CharDamage_t_RestorePlayerSurface_005B9000(CharDamage_t* self, void* memory)
{
    Texture_t* playerTexture = &DamageSurfaces(self)[0];
    if (!cAI_GoalDefinition_t_GetType_0045EC60(playerTexture)) {
        return;
    }
    void* playerSurface = GetSurface(cAI_GoalDefinition_t_GetType_0045EC60(playerTexture));
    void* backupSurface = GetSurface(cAI_GoalDefinition_t_GetType_0045EC60(&g_PlayerBackupTexture_0077E858));

    const uint32_t* in = PlayerPixels(memory);
    void* backup = cAI_GoalDefinition_t_GetType_0045EC60(&g_PlayerBackupTexture_0077E858);
    LockedRect locked;
    // The original asks for read-only here too, though it writes.
    if (CallStd<int32_t>(VFUNC(backup, 0x4C), backup, (uint32_t)0, &locked, (void*)nullptr,
                         (uint32_t)kLockReadOnly) == 0) {  // LockRect
        for (uint32_t y = 0; y < kDamageSurfaceSize; y++) {
            for (uint32_t x = 0; x < kDamageSurfaceSize; x++) {
                ((uint32_t*)locked.bits)[((uint32_t)locked.pitch >> 2) * y + x] = *in++;
            }
        }
        CallStd<int32_t>(VFUNC(backup, 0x50), backup, (uint32_t)0);  // UnlockRect
    }

    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x78), device, backupSurface, (void*)nullptr, playerSurface,
                     (void*)nullptr);  // UpdateSurface
    ReleaseSurface(backupSurface);
    ReleaseSurface(playerSurface);
}

// Draws the new splats of one entity into the texture that is the current render target.
// @fn 0x005BB320 void(ecx)
extern "C" void CharDamageEntry_t_Render_005BB320(CharDamageEntry_t* self)
{
    SetRenderState_0060BFC0(kState_Fog, 0);
    if (self->flags & kEntryRedraw) {
        // Start again from an empty texture.
        SetRenderState_0060BFC0(kState_AlphaTest, 0);
        CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, 0, nullptr, false, 0, 0);
    }

    if (self->drawnCount < self->splatCount) {
        uint32_t first = self->drawnCount;
        uint32_t last = self->splatCount - 1u;
        SetBlendFunc_00609480(5, 6);  // source alpha, inverse source alpha
        for (uint32_t i = first; i <= last; i++) {
            const CharDamageSplat_t* splat = &self->splats[i];
            const Texture_t* size = (const Texture_t*)splat->texture;
            float width = (float)(uint32_t)size->width;
            float height = (float)(uint32_t)size->height;

            void* texture = splat->texture;
            if (g_UseSplatRasters_0077E8C4 && splat->raster) {
                texture = splat->raster;
            }

            // u and v are 256ths of the surface; the splat is centred there.
            double centreX = splat->u * (1.0 / 256.0) * kDamageSurfaceSize;
            double centreY = splat->v * (1.0 / 256.0) * kDamageSurfaceSize;
            const double PIXEL = 1.0 / kDamageSurfaceSize;
            CIm_t_DrawSprite_0042041B((float)((centreX - width * 0.5) * PIXEL), (float)((centreY - height * 0.5) * PIXEL),
                                      (float)(width * PIXEL), (float)(height * PIXEL), 255, 255, 255, 255, texture,
                                      false, 0, 0);
        }
        if (self->flags & kEntryForgetSplats) {
            self->splatCount = 0;
        }
        self->drawnCount = self->splatCount;
    }
    self->flags &= (uint8_t)~kEntryRedraw;
}

// Brings the textures of all entities with new blood up to date. The player's is backed up soon after.
// @fn 0x005B9380 void(ecx)
extern "C" void CharDamage_t_RenderSplats_005B9380(CharDamage_t* self)
{
    CharDamageEntry_t* pending[kNumDamageSurfaces] = {};
    uint16_t numPending = 0;
    for (uint32_t i = 0; i < self->activeCount; i++) {
        if (CharDamageEntry_t_NeedsRender_005BB300(self->activeEntries[i])) {
            pending[numPending++] = self->activeEntries[i];
        }
    }
    if (numPending == 0) {
        return;
    }

    bool playerChanged = CharDamageEntry_t_NeedsRender_005BB300(self->activeEntries[0]) != 0;
    CharDamage_t_SaveRenderTarget_005B8D70(self);
    PushSetRenderState_00609600(kState_DepthTest, 0);
    PushSetRenderState_00609600(kState_DepthWrite, 0);
    PushSetRenderState_00609600(kState_CullMode, 1);
    PushSetRenderState_00609600(kState_AlphaTest, 0);
    PushSetRenderState_00609600(kState_AlphaBlend, 1);
    SetRenderState_0060BFC0(kState_Lighting, 0);
    Begin2DMode_0060CEA0();

    for (uint32_t i = 0; i < numPending; i++) {
        CharDamageEntry_t* entry = pending[i];
        void* surface = GetSurface(cAI_GoalDefinition_t_GetType_0045EC60((Texture_t*)entry->surface));
        DrawInto(surface);
        ReleaseSurface(surface);
        CharDamageEntry_t_Render_005BB320(entry);
    }

    End2DMode_0060CEB0();
    PopAllRenderStates_006095E0();
    CharDamage_t_RestoreRenderTarget_005B8DC0(self);
    if (playerChanged && self->backupTime == 0) {
        self->backupTime = g_GameTimeMs_006ECE6C + kPlayerBackupDelay;
    }
}

// Forgets all entities. The player's texture gets the blood of the save game, the others are cleared.
// @fn 0x005B9770 void(ecx)
extern "C" void CharDamage_t_ResetEntries_005B9770(CharDamage_t* self)
{
    for (int32_t i = 0; i < kNumDamageEntries; i++) {
        CharDamageEntry_t_Reset_005BB260(&self->entries[i]);
    }

    for (uint32_t i = 0; i < kNumDamageSurfaces; i++) {
        self->activeEntries[i] = nullptr;
        if (i == 0) {
            CharDamage_t_RestorePlayerSurface_005B9000(self, nullptr);
            self->entries[0].flags &= (uint8_t)~kEntryRedraw;
            continue;
        }

        CharDamage_t_SaveRenderTarget_005B8D70(self);
        void* surface = GetSurface(cAI_GoalDefinition_t_GetType_0045EC60(&DamageSurfaces(self)[i]));
        DrawInto(surface);
        void* device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, 0xAC), device, (uint32_t)0, (void*)nullptr, (uint32_t)kClearTarget, (uint32_t)0,
                         1.0f, (uint32_t)0);  // Clear
        ReleaseSurface(surface);
        CharDamage_t_RestoreRenderTarget_005B8DC0(self);
    }
}

// ---------------------------------------------------------------- glass

// Empties the pane slots and works out the centres of the triangles.
// @fn 0x005E1520 void()
extern "C" void CGlass_t_Init_005E1520()
{
    g_CurrentGlassPane_0078FBA8 = 0;
    g_LastBrokenGlass_0078FB8C = 0;
    for (int32_t i = 0; i < kNumGlassPanes; i++) {
        g_GlassPanes_0078FBAC[i] = nullptr;
    }
    for (int32_t i = 0; i < kNumGlassPanes; i++) {
        const Vec2* corners = g_GlassTriangles_006D7858[i];
        Vec2* centre = &g_GlassTriangleCentres_0078FB64[i];
        centre->x = (float)(((double)corners[0].x + corners[1].x + corners[2].x) / 3.0);
        centre->y = (float)(((double)corners[0].y + corners[1].y + corners[2].y) / 3.0);
    }
}

// @fn 0x005E16C0 eax(ecx)
extern "C" GlassShardData* GlassShard_t_GlassShard_t_005E16C0(GlassShardData* self)
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        *matrix = Matrix{};
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    self->matrix = matrix;

    for (int32_t i = 0; i < 3; i++) {
        self->vertices[i] = Vec4{};
    }
    self->unk_34 = Vec4{};
    for (int32_t i = 0; i < 3; i++) {
        self->texCoords[i] = Vec2{};
    }
    self->unk_6C = Vec4{};
    Matrix_SetIdentity_0057E390(matrix);
    return self;
}

// Destroys one shard, or a whole array with its length in the word before it.
// @fn 0x0041C966 eax(ecx,s0)
extern "C" void* GlassShard_t_DeletingDestructor_0041C966(GlassShardData* self, int32_t flags)
{
    if (flags & kDeleteArray) {
        int32_t* header = (int32_t*)self - 1;
        for (int32_t i = *header - 1; i >= 0; i--) {
            GlassShardData* shard = &self[i];
            if (shard->matrix) {
                Mem_Free_00580EF0(shard->matrix);
            }
            VectorDestructorIterator_00414A10(shard->texCoords, sizeof(Vec2), 3, (void*)NullStub_004E1150);
            VectorDestructorIterator_00414A10(shard->vertices, sizeof(Vec4), 3, (void*)NullStub_004E1150);
        }
        if (flags & kDeleteMemory) {
            Mem_Free_00580EF0(header);
        }
        return header;
    }

    if (self->matrix) {
        Mem_Free_00580EF0(self->matrix);
    }
    if (flags & kDeleteMemory) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

static void ClearResult(ColResult_t* result)
{
    AT(Vec4, result, 0x0) = Vec4{};
    AT(Vec4, result, 0x10) = Vec4{};
    result->distance = 3.4028234663852886e+38f;
    result->queryShape = nullptr;
    result->queryShapeType = 0;
    result->hitShape = nullptr;
    result->hitShapeType = 0;
    result->entity = nullptr;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->blocked = 0;
    result->worldAtomic = nullptr;
}

// Lets a shard of the current pane fall, and finds the ground below it.
// @fn 0x005E1C90 void(s0,s1,s2,s3)
extern "C" void CGlass_t_LaunchShard_005E1C90(float width, float height, int32_t index, float groundY)
{
    GlassShardData* shard = &g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8][index];
    shard->unk_69 = 0;
    shard->unk_6B = 0;
    shard->unk_6A = 1;
    shard->falling = 1;
    for (int32_t i = 0; i < 3; i++) {
        shard->texCoords[i].x *= width;
        shard->texCoords[i].y *= height;
    }
    shard->groundY = groundY;
    if (shard->ignoresGround) {
        shard->groundY = -1000.0f;
        return;
    }

    Vec4 start = {};
    Vec3_TransformBy_00580410(&start, &shard->vertices[0], shard->matrix);
    Vec4 end = {start.x, (float)(start.y - 500.0), start.z, start.w};
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = 500.0f;
    ClearResult(&result);
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        shard->groundY = (float)((double)result.point.y + 0.01f);
    }
}

// ---------------------------------------------------------------- clouds and fog

// Moves the clouds. They turn by the direction the camera looks in.
// @fn 0x005E3A80 void()
extern "C" void CClouds_t_Update_005E3A80()
{
    const float EPSILON = 1e-5f;

    const Frame_t* frame = (const Frame_t*)g_Camera_00789488->frame;
    Vec4 forward = *(const Vec4*)frame->local.m[2];
    forward.y = 0.0f;
    if (forward.x == 0.0f) {
        forward.x = 0.01f;
    }
    bool isZero = (float)fabs(forward.x) <= EPSILON && (float)fabs(forward.z) <= EPSILON;
    if (!isZero) {
        float length = Vec3_Length_0060DA40(&forward);
        Vec3_Scale_0060D860(&forward, &forward, (float)(1.0 / length));
    }

    float angle = 0.0f;
    if (forward.x != 0.0f || forward.z != 0.0f) {
        angle = (float)atan2(forward.x, forward.z);
    }
    angle = (float)((double)angle - 0.85f);
    float turn = (float)sin(angle);
    g_CloudRotation_0078FC88 =
        (float)((double)turn * 0.001f * g_WindStrength_00796158 + g_CloudRotation_0078FC88);

    float frameTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    g_CloudScroll_0078FC84 =
        (float)(((double)g_WindStrength_00796158 * frameTime * 25.0 + 0.3f) * 0.1f + g_CloudScroll_0078FC84);
}

// Looks for the ground within 10 below (x, *y, z), writes its height to *y and, if wanted, its colour.
// @fn 0x00403036 al(s0,s1,s2,s3)
extern "C" bool FindGroundY_00403036(float x, float* y, float z, Vec4* colour)
{
    Vec4 start = {x, *y, z, 0.0f};
    Vec4 end = {x, (float)(*y - 10.0), z, 0.0f};
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    ClearResult(&result);
    float distance = 1000.0f;
    if (!ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        return false;
    }

    *y = result.point.y;
    if (colour) {
        const WorldTriangle* triangle = (const WorldTriangle*)result.entity;
        Vec4 buffer;
        *colour = *WorldSector_t_GetTriangleColour_005CFAE0((WorldSector_t*)result.worldSector, &buffer, triangle->index);
    }
    return true;
}

// Lays the nine points of every fog patch on the ground.
// @fn 0x005E81F0 void()
extern "C" void CFogPatch_t_SnapToGround_005E81F0()
{
    for (int32_t i = 0; i < g_NumFogPatches_00790140; i++) {
        Vec4* points = (Vec4*)g_FogPatches_00790148[i].vectors;
        for (int32_t j = 0; j < kNumFogPoints; j++) {
            FindGroundY_00403036(points[j].x, &points[j].y, points[j].z, nullptr);
        }
    }
}

// ---------------------------------------------------------------- coronas

// Moves the coronas of a light to where the light is now.
// @fn 0x005E8950 void(s0)
extern "C" void CCoronas_t_UpdateFromLight_005E8950(const CEntityLight* light)
{
    for (int32_t i = 0; i < kNumCoronas; i++) {
        CoronaData* corona = &g_Coronas_00791D00[i];
        if (corona->active != 0 && corona->light == light) {
            corona->position.x = light->position[0];
            corona->position.y = light->position[1];
            corona->position.z = light->position[2];
            corona->position.w = light->position[3];
        }
    }
}

// Draws the sprite of a corona, tinted by its colour, at the depth of the corona.
// @fn 0x005E8C30 void(s0,s1,s2,s3)
extern "C" void CCoronas_t_RenderSprite_005E8C30(
    const Camera_t* camera, const CoronaView* view, const uint8_t* colour, void* texture)
{
    Begin2D_0060B610(0);
    float globalIntensity = CCoronas_t_GetIntensity_005E8C20();
    float brightness = (float)(view->brightness / 255.0);
    float intensity = (float)(view->intensity / 255.0 * brightness);
    float scale = (float)((double)globalIntensity * intensity);
    int32_t red = (int32_t)((double)colour[0] * scale);
    int32_t green = (int32_t)((double)colour[1] * scale);
    int32_t blue = (int32_t)((double)colour[2] * scale);

    SetBlendFunc_00609480(2, 2);  // added to what is there
    SetRenderState_0060BFC0(kState_DepthTest, 0);
    SetRenderState_0060BFC0(kState_Unknown9, 0);
    CIm_t_SetDepthFromDistance_00608970(view->position.z, camera);
    CIm_t_DrawSprite_0042041B(
        view->x, view->y, view->width, view->height, red, green, blue, 255, texture, false, 0, 0);
    g_ImDepth2D_0079D0EC = 0.0f;
    Begin2D_0060B610(1);
}

// Takes a free slot for a corona of a light. Returns 0 if there is none.
// @fn 0x005E8D40 eax(s0,s1,s2,s3:w)
extern "C" int32_t CCoronas_t_Register_005E8D40(
    const CEntityLight* light, const Vec4* position, uint32_t flags, uint16_t seed)
{
    int32_t slot = CCoronas_t_FindFreeSlot_005E8850();
    if (slot == -1) {
        return 0;
    }

    CoronaData* corona = &g_Coronas_00791D00[slot];
    corona->light = light;
    corona->active = 1;
    corona->position = *position;
    corona->seed = seed;
    corona->flags = flags;
    corona->unk_28 = 0;
    corona->unk_2C = 0;
    if (flags & kCoronaSprite) {
        corona->look = g_CoronaSprite_00791CC8;
    }

    // Find the ground up to 20 below.
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = 20.0f;
    AT(Vec4, &line, 0x0) = *position;
    Vec4 end = *position;
    end.y = (float)(end.y - 20.0);
    AT(Vec4, &line, 0x10) = end;
    ColLine_t_UpdateDirection_00414CD0(&line);
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        corona->groundY = result.point.y;
    }
    return 1;
}

// Starts the view of a corona: its position, the camera's, and how far apart they are.
// @fn 0x005E92E0 void(s0,s1)
extern "C" void CCoronas_t_UpdateCameraDistance_005E92E0(Camera_t* camera, CoronaData* corona)
{
    corona->view->position = corona->position;

    Frame_t* frame = (Frame_t*)camera->frame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    CoronaView* view = corona->view;
    view->cameraPosition = *(const Vec4*)frame->world.m[3];

    Vec4 difference = {};
    Vec3_Sub_0060D830(&difference, &view->cameraPosition, &view->position);
    corona->view->distance = Vec3_Length_0060DA40(&difference);
}

// Draws a corona that belongs to no light and is not kept.
// @fn 0x005E9610 void(s0,s1,s2,s3,s4)
extern "C" void CCoronas_t_RenderSingle_005E9610(
    const Vec4* position, const uint8_t* colour, float size, void* texture, Camera_t* camera)
{
    // As in the original, the fields not set here are left as they are.
    CoronaView view;
    view.position = Vec4{};
    view.projected = Vec4{};
    view.cameraPosition = Vec4{};
    view.brightness = 255;
    view.unk_20 = 255.0f;

    CoronaData corona;
    corona.view = &view;
    corona.look.red = colour[0];
    corona.look.green = colour[1];
    corona.look.blue = colour[2];
    corona.look.farDistance = 100.0f;
    corona.look.minIntensity = 200.0f;
    corona.look.maxIntensity = 255.0f;
    corona.look.minWidth = size;
    corona.look.width = size;
    corona.look.minHeight = size;
    corona.look.height = size;
    corona.look.texture = texture;
    corona.position = *position;
    corona.unk_28 = 0;
    corona.unk_2C = 0;
    if (!texture) {
        return;
    }

    CCoronas_t_UpdateCameraDistance_005E92E0(camera, &corona);
    Matrix buffer = {};
    buffer.m[3][3] = 1.0f;
    const Matrix* screenMatrix = GetScreenMatrix_004E2940(camera, &buffer);
    Vec3_TransformBy_00580410(&view.position, &view.position, screenMatrix);

    float depth = view.position.z;
    if (camera->nearClip < depth && camera->farClip > depth
        && CCoronas_t_ComputeSpriteSize_005E93B0(camera, &corona)) {
        CCoronas_t_RenderSprite_005E8C30(camera, &view, colour, texture);
    }
}
