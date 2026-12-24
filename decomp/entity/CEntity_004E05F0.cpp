// Entity base class, third part: contacts, the entity grid's cell lookup, sector lookup, placement,
// attachment, ambient light, script animations, and the entities spawned by damage and smashing.
// Also the constructor of the collectable type record.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/DamageLevel_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WorldSector_t.h"

enum EntityFlags : uint32_t {
    kEntityVisible = 0x1,
    kEntityForcedRender = 0x10,
    kEntityGridExcluded = 0x800,
    kEntityForceRenderRequested = 0x200000,
};

// Sets of class bits, as CEntity::classFlags holds them.
enum EntityClass : uint32_t {
    kClassPed = 0x7,
    kClassPlayer = 0x20F,
    kClassLight = 0x401,
    kClassCollectable = 0x1001,
    kClassUseable = 0x20001,
    kClassPedHead = 0x1000001,
};

enum ContactKind { kContactShapeIgnored = 0xC, kContactEntity = 8, kContactWorld = 10 };

enum { kGridSize = 32, kNumDecals = 16 };

const float kNoRotation = 3.4028235e38f;  // FLT_MAX in the first component: not set

// One cell of the entity grid: a std::vector<CEntity*>.
struct EntityGridCell {
    uint32_t unk_0;
    CEntity** begin;
    CEntity** end;
    CEntity** capacityEnd;
    uint32_t unk_10[2];
};
MH2_SIZE(EntityGridCell, 0x18);

// A checked std::vector iterator.
struct EntityGridIterator {
    EntityGridCell* container;
    CEntity** position;
};
MH2_SIZE(EntityGridIterator, 0x8);

struct FxBounds {
    float minX, maxX;
    float minY, maxY;
    float minZ, maxZ;
};
MH2_SIZE(FxBounds, 0x18);

// What a world hit leaves in the result where an entity hit has its entity.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};
MH2_SIZE(WorldTriangle, 0x20);

extern "C" {
extern uint8_t vt_CCollectableTypeData_0065BC08[];
extern float g_IdentityQuatX_0076CAA0;
extern float g_IdentityQuatY_0076CAA4;
extern float g_IdentityQuatZ_0076CAA8;
extern float g_IdentityQuatW_0076CAAC;

extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern FixedPool_t g_AnimAssociationPool_006EB448;
extern uint8_t g_AiSoundManager_006E4B28[];
extern ColResult_t** g_LineContacts_00705138;
extern uint32_t g_LineContactCount_0070513C;
extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern float g_GridMinX_007064F8;
extern float g_GridMinZ_007064FC;
extern float g_GridCellsPerUnitZ_00706500;
extern float g_GridCellsPerUnitX_00706504;
extern EntityGridCell g_EntityGrid_00706520[kGridSize * kGridSize];
extern int32_t g_InstFileLoaded_00757584;
extern FxManager_t g_FxManager_0076BF38;
extern uint8_t g_Unknown_0076F4BC;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern CEntity* g_CameraBoneEntity_0077E714;  // the entity whose animation has a camera bone
extern int32_t g_CutsceneRunning_0078D584;                    // no splats on the screen while set
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern float g_ScreenMinX_007894FC;
extern float g_ScreenMinY_00789500;
extern float g_ScreenMaxX_00789504;
extern float g_ScreenMaxY_00789508;

// @abi 0x004F54D0 eax(ecx,s0)
CUseableTypeData* CUseableTypeData_Constructor_004F54D0(CUseableTypeData* self, word_t classId);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(void* self);

// @abi 0x0057F720 void(ecx,s0,s1,s2,s3)
void Quat_Set_0057F720(void* self, float x, float y, float z, float w);
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x0057E480 void(ecx,s0)
void Matrix_SetTranslate_0057E480(Matrix* self, const Vec4* position);
// @abi 0x0057E4B0 eax(ecx,s0)
word_t Matrix_Translate_0057E4B0(void* self, const Vec4* offset);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00401000 eax()
int32_t Random_00401000();

// @abi 0x004DB030 eax()
int32_t HasLineContacts_004DB030();
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004A17C0 eax(ecx,s0)
CSphere_t* CSphere_t_operatorAssign_004A17C0(CSphere_t* self, const CSphere_t* other);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005BC090 eax(s0)
Clump_t* Clump_t_CreateWithFrame_005BC090(const Vec3* position);
// @abi 0x005BB600 eax(ecx,s0)
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// Only stores its argument at +4; the original shares this body between many classes.
// @abi 0x0045EB20 void(ecx,s0)
void cAI_Goal_t_SetField04_0045EB20(void* self, word_t value);
// @abi 0x005C3BE0 eax(s0)
StreamedLevelSector* GetWorldSectorData_005C3BE0(int32_t sector);
// @abi 0x005C3C00 eax(s0)
StreamedLevelSector* GetWorldSectorDataAlt_005C3C00(const Vec4* point);
// @abi 0x005CFAE0 eax(ecx,s0,s1)
Vec4* WorldSector_t_GetTriangleColour_005CFAE0(WorldSector_t* self, Vec4* colour, int32_t triangle);
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* camera, Matrix* out);
// @abi 0x005C3EE0 eax(s0,s1)
int32_t WorldToScreen_005C3EE0(const Vec4* point, Vec4* screen);

// @abi 0x0057CA30 eax(ecx)
word_t FxSystem_t_GetPlayStatus_0057CA30(FxSystem_t* self);
// @abi 0x0057CB70 eax(ecx)
word_t FxSystem_t_GetFlagBit1_0057CB70(FxSystem_t* self);
// @abi 0x0057D480 void(ecx,s0)
void FxSystem_t_GetBoundingBox_0057D480(FxSystem_t* self, FxBounds* out);
// @abi 0x0057D780 eax(ecx)
word_t FxSystem_t_Kill_0057D780(FxSystem_t* self);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint,
                                                           const Vec4* position, Matrix* parentMatrix, word_t a4);
// @abi 0x005B78B0 al(ecx,s0,s1,s2)
bool ScreenSplatPool_t_AddSplat_005B78B0(ScreenSplatPool_t* self, const Vec4* position, float radius, int32_t a3);

// @abi 0x00432931 eax(s0,s1,s2:b)
CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* group, bool searchAllGroups);
// @abi 0x004CD580 void(ecx)
void CAnimBlendClumpData_t_UnlinkAll_004CD580(void* self);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x004AA890 eax(ecx,s0,s1)
CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(CAnimBlendAssociation* self, Clump_t* clump,
                                                                            CAnimBlendHierarchy_t* hierarchy);
// @abi 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(void* self, CAnimBlendAssociation* association,
                                                                     uint16_t flags, float startTime, float blendAmount);
// @abi 0x004AAB80 eax(ecx,s0)
word_t CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x004ADEA0 void(ecx,s0:b)
void Sub_004ADEA0(Hierarchy_t* self, uint8_t a1);
// @abi 0x0041CC06 void(ecx)
void Hierarchy_t_UpdateMatrices_0041CC06(Hierarchy_t* self);

// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004EEB70 eax(ecx,s0)
DamageLevel_t* CTypeData_GetDamageLevel_004EEB70(CTypeData* self, word_t level);
// @abi 0x004E1950 eax(ecx)
char* CTypeData_GetDamageSpawnName_004E1950(CTypeData* self);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x004E9340 void(s0)
void SetupEntityLods_004E9340(CEntity* entity);
// @abi 0x004E1C80 void(ecx)
void CEntity_RefreshMatrixPointers_004E1C80(CEntity* self);
// @abi 0x004E2900 void(ecx,s0)
void CEntity_SetForcedRender_004E2900(CEntity* self, int32_t forced);
// @abi 0x004E4D90 void(ecx)
void CEntity_UpdateLightMatrix_004E4D90(CEntity* self);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x005343A0 void(ecx,s0)
void CUseable_SetFocusOverride_005343A0(CUseable* self, Vec4* focus);
// @abi 0x0052D490 void(ecx)
void CEntityLight_TurnOff_0052D490(CEntityLight* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8D50 eax(ecx)
int32_t CPed_IsCarryingDeadBody_004F8D50(CPed* self);
// @abi 0x005DF910 eax(s0)
CEScriptManager* FindManager_005DF910(CEntity* entity);

// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample,
                                                 int32_t volume, int32_t radius);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);

// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x007D0540 void(ecx,s0,s1,s2,s3)
void VectorInsert4_007D0540(EntityGridCell* self, EntityGridIterator* result, EntityGridCell* container,
                            CEntity** position, CEntity* const* value);
}

static inline Clump_t* ClumpOf(const CEntity* entity)
{
    return (Clump_t*)entity->clump;
}

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ClumpOf(entity)->rootFrame;
}

static inline CTypeData* TypeDataOf(const CEntity* entity)
{
    return (CTypeData*)entity->typeData;
}

static inline CPointMassPhysics* PhysicsOf(const CEntity* entity)
{
    return (CPointMassPhysics*)entity->physics;
}

static inline Vec4* TranslationOf(Matrix* matrix)
{
    return (Vec4*)matrix->m[3];
}

static inline Vec4* PositionOf(CEntity* entity)
{
    return TranslationOf(&RootFrame(entity)->local);
}

// The frame's world matrix, brought up to date first when needed.
static inline Matrix* CurrentWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// True when the entity is of the class (a set of bits that must all be there).
static inline bool IsClass(const CEntity* entity, uint32_t classBits)
{
    return (entity->classFlags & classBits) == classBits;
}

// All zero but for the last element, which is what the original starts its local matrices with.
static inline Matrix BlankMatrix()
{
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    return matrix;
}

// The select delay and the two strap rotations are left as they were.
// @fn 0x004E05F0 eax(ecx,s0)
extern "C" CCollectableTypeData* CCollectableTypeData_Constructor_004E05F0(CCollectableTypeData* self, word_t classId)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};

    CUseableTypeData_Constructor_004F54D0(self, classId);
    self->vtable = (void**)vt_CCollectableTypeData_0065BC08;
    self->collectableType = 0;
    self->holsterSlot = 0;
    String_t_String_t_005FDA60(&self->trapModel);
    self->trapClump = nullptr;
    String_t_String_t_005FDA60(&self->modelUseAnim);
    String_t_String_t_005FDA60(&self->handAnim);
    self->useDelay = 0.0f;
    self->attachable = 0;
    self->maxArmPitch = 60.0f;
    String_t_String_t_005FDA60(&self->modelHolsterAnim);

    self->holsterRotation.x = g_IdentityQuatX_0076CAA0;
    self->holsterRotation.y = g_IdentityQuatY_0076CAA4;
    self->holsterRotation.z = g_IdentityQuatZ_0076CAA8;
    self->holsterRotation.w = g_IdentityQuatW_0076CAAC;
    *(Vec4*)&self->holsterTranslation = zero;
    Quat_Set_0057F720(&self->crouchHolsterRotation, kNoRotation, 0.0f, 0.0f, 0.0f);
    self->crouchHolsterTranslation.x = kNoRotation;
    self->crouchHolsterTranslation.y = 0.0f;
    self->crouchHolsterTranslation.z = 0.0f;
    AT(float, self, 0x26C) = 0.0f;
    *(Vec4*)&self->strap1Translation = zero;
    *(Vec4*)&self->strap2Translation = zero;

    self->torchLight = 0;
    String_t_String_t_005FDA60(&self->holsterModel);
    self->holsterClump = nullptr;
    *(Vec4*)&self->torchLightPos = zero;
    *(Vec4*)&self->torchLightOrien = zero;
    self->displayScale = 1.0f;
    String_t_String_t_005FDA60(&self->modelDisplayAnim);
    *(Vec4*)&self->groundTranslation = zero;
    *(Vec4*)&self->groundRotationEuler = zero;
    return self;
}

// Hands every line contact to the physics. Contacts it turns down come off the soft count.
// @fn 0x004E1E80 void(ecx,s0,s1)
extern "C" void CEntity_ResolveLineContacts_004E1E80(CEntity* self, int32_t* hardContacts, int32_t* softContacts)
{
    if (!HasLineContacts_004DB030()) {
        return;
    }
    for (uint32_t i = 0; i < g_LineContactCount_0070513C; i++) {
        ColResult_t* contact = g_LineContacts_00705138[i];
        if (contact->hitShapeType == kContactShapeIgnored) {
            continue;
        }
        CPointMassPhysics* physics = PhysicsOf(self);
        if (contact->noResponse) {
            CallThis<void>(VFUNC(physics, 0x30), physics, contact, *hardContacts);
            float excess = PhysicsOf(self)->maxWorldImpulse - TypeDataOf(self)->impulseLimit;
            if (excess > 0.0f && self == g_Player_00789490) {
                char message[200];  // a debug text nothing shows any more
                sprintf(message, "*[ impulse %f ]*", (double)excess);
            }
        } else if (CallThis<int32_t>(VFUNC(physics, 0x34), physics, contact, 0) == 0) {
            --*softContacts;
        }
    }
}

// The same for the mesh contacts; here the hard ones can be turned down too.
// @fn 0x004E1F80 void(ecx,s0,s1)
extern "C" void CEntity_ResolveMeshContacts_004E1F80(CEntity* self, int32_t* hardContacts, int32_t* softContacts)
{
    uint32_t count = g_MeshContactCount_00705260;
    bool hasContacts = count == 1 ? g_MeshContacts_0070525C[0]->hitShapeType != kContactShapeIgnored : count != 0;
    if (!hasContacts) {
        return;
    }
    for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
        ColResult_t* contact = g_MeshContacts_0070525C[i];
        if (contact->hitShapeType == kContactShapeIgnored) {
            continue;
        }
        CPointMassPhysics* physics = PhysicsOf(self);
        if (contact->noResponse) {
            if (CallThis<int32_t>(VFUNC(physics, 0x30), physics, contact, *hardContacts) == 0) {
                --*hardContacts;
            }
        } else if (CallThis<int32_t>(VFUNC(physics, 0x34), physics, contact, 0) == 0) {
            --*softContacts;
        }
    }
}

static inline int32_t GridCellAt(double distance, float cellsPerUnit)
{
    float cell = (float)(distance * cellsPerUnit);
    return (int32_t)(float)floor(cell);
}

static inline void ClampToGrid(int32_t* cell)
{
    if (*cell < 0) {
        *cell = 0;
    } else if (*cell > kGridSize - 1) {
        *cell = kGridSize - 1;
    }
}

// Which grid cells a sphere touches, kept inside the grid.
// @fn 0x004E24B0 void(s0,s1,s2,s3,s4)
extern "C" void Grid_GetCellRange_004E24B0(const CSphere_t* sphere, int32_t* minX, int32_t* minZ, int32_t* maxX,
                                           int32_t* maxZ)
{
    float x = sphere->centre.x;
    float z = sphere->centre.z;
    float radius = sphere->radius;
    *minX = GridCellAt((double)x - g_GridMinX_007064F8 - radius, g_GridCellsPerUnitX_00706504);
    *minZ = GridCellAt((double)z - g_GridMinZ_007064FC - radius, g_GridCellsPerUnitZ_00706500);
    *maxX = GridCellAt((double)x - g_GridMinX_007064F8 + radius, g_GridCellsPerUnitX_00706504);
    *maxZ = GridCellAt((double)z - g_GridMinZ_007064FC + radius, g_GridCellsPerUnitZ_00706500);
    ClampToGrid(minX);
    ClampToGrid(minZ);
    ClampToGrid(maxX);
    ClampToGrid(maxZ);
}

// The sphere the grid files an entity under: its collision's, a useable's hotspot, its own bounding
// sphere, or else 2 m around its position.
// @fn 0x004E2620 void(s0,s1)
extern "C" void GetEntityBoundingSphere_004E2620(CEntity* entity, CSphere_t* out)
{
    CColData* collision = (CColData*)entity->collisionObject;
    if (collision) {
        CColData_UpdateFromMatrix_004D1FE0(collision);
        collision = (CColData*)entity->collisionObject;
        CSphere_t_operatorAssign_004A17C0(out, (const CSphere_t*)collision->instance->boundSphere);
        return;
    }
    if (IsClass(entity, kClassUseable)) {
        const Vec4* hotspot = CallThis<const Vec4*>(VFUNC(entity, 0x80), entity);
        *(Vec4*)&out->centre = *hotspot;
        float radius = ((CUseableTypeData*)entity->typeData)->hotspotRadius;
        out->radius = radius;
        out->radiusSquared = radius * radius;
        return;
    }
    if (entity->boundRadius > 0.0f) {
        CSphere_t_operatorAssign_004A17C0(out, (const CSphere_t*)&entity->boundCentre);
        return;
    }
    *(Vec4*)&out->centre = *PositionOf(entity);
    out->radius = 2.0f;
    out->radiusSquared = 4.0f;
}

// Counts down to dropping the full clump, then puts the placeholder (or a new empty clump) back at
// the same place in the same world.
// @fn 0x004E2C70 void(ecx)
extern "C" void CEntity_UpdateClumpUnload_004E2C70(CEntity* self)
{
    if ((self->clumpFlags & 7) != 2 || --self->lodFadeTimer != 0) {
        return;
    }
    Matrix place = BlankMatrix();
    Matrix_Assign_0057E6F0(&place, &RootFrame(self)->local);
    word_t world = (word_t)ClumpOf(self)->world;
    Clump_t_Destroy_005BC140(ClumpOf(self));

    Vec4 origin = {0.0f, 0.0f, 0.0f, 0.0f};
    Clump_t* clump = (Clump_t*)self->placeholderClump;
    if (!clump) {
        // The original also passes a radius of 1.0, which the callee does not take.
        clump = Clump_t_CreateWithFrame_005BC090((const Vec3*)&origin);
    }
    self->clump = clump;
    clump->entity = self;
    SetupEntityLods_004E9340(self);
    Matrix_Assign_0057E6F0(&RootFrame(self)->local, &place);
    cAI_Goal_t_SetField04_0045EB20(self->clump, world);
    self->clumpFlags |= 1;
    CEntity_RefreshMatrixPointers_004E1C80(self);
}

// Drops the entity's finished effects. Of those still playing, the ones flagged for it splat the
// screen when near, unless g_Unknown_0076F4BC is set.
// @fn 0x004E3300 void(ecx)
extern "C" void CEntity_UpdateDecals_004E3300(CEntity* self)
{
    FxSystem_t** slots = (FxSystem_t**)self->decals;
    if (g_Unknown_0076F4BC) {
        for (int32_t i = 0; i < kNumDecals; i++) {
            if (slots[i] && FxSystem_t_GetPlayStatus_0057CA30(slots[i]) == 1) {
                FxSystem_t_Kill_0057D780(slots[i]);
                slots[i] = nullptr;
            }
        }
        return;
    }

    for (int32_t i = 0; i < kNumDecals; i++) {
        if (!slots[i]) {
            continue;
        }
        word_t status = FxSystem_t_GetPlayStatus_0057CA30(slots[i]);
        if (status == 1) {
            FxSystem_t_Kill_0057D780(slots[i]);
            slots[i] = nullptr;
        } else if (status == 0 && FxSystem_t_GetFlagBit1_0057CB70(slots[i])) {
            FxBounds bounds;
            FxSystem_t_GetBoundingBox_0057D480(slots[i], &bounds);
            Vec4 size = {bounds.maxX - bounds.minX, bounds.maxY - bounds.minY, bounds.maxZ - bounds.minZ, 0.0f};
            float diagonal = Vec3_Length_0060DA40(&size);
            Vec4 centre = {(float)(size.x * 0.5 + bounds.minX), (float)(size.y * 0.5 + bounds.minY),
                           (float)(size.z * 0.5 + bounds.minZ), 0.0f};
            if (g_CutsceneRunning_0078D584 == 0) {
                ScreenSplatPool_t_AddSplat_005B78B0(&g_ScreenSplatPool_0077D788, &centre, (float)(diagonal * 0.5), 0);
            }
        }
    }
}

// The level sector the entity is in: that of whoever it belongs to, or the one at its position.
// The player falls back on the sector it was last in.
// @fn 0x004E34D0 eax(ecx)
extern "C" StreamedLevelSector* CEntity_FindSector_004E34D0(CEntity* self)
{
    const Vec4* position = nullptr;
    const CEntity* host = nullptr;
    Frame_t* frame = AT(Frame_t*, self, 0x148);

    if (IsClass(self, kClassPlayer)) {
        Frame_t* bone = (Frame_t*)CPed_GetBoneNode_004F7E00((CPed*)self, 0x448);
        position = TranslationOf(CurrentWorldMatrix(bone));
    } else if (IsClass(self, kClassPed)) {
        if (CPed_IsCarryingDeadBody_004F8D50((CPed*)self)) {
            host = g_Player_00789490;
        } else {
            position = (const Vec4*)&self->boundCentre;
        }
    } else if (IsClass(self, kClassPedHead)) {
        host = (const CEntity*)((CPedHead*)self)->ownerPed;
    } else if (IsClass(self, kClassLight)) {
        position = PositionOf(self);
    } else if (frame) {
        position = TranslationOf(GetSyncedMatrix_0044FB40(frame));
    } else {
        position = (const Vec4*)&self->boundCentre;
    }

    StreamedLevelSector* sector = nullptr;
    if (!host) {
        sector = GetWorldSectorDataAlt_005C3C00(position);  // null for a head without an owner
    } else if (host->sectorId >= 0) {
        sector = GetWorldSectorData_005C3BE0(host->sectorId);
    }
    if (!sector && IsClass(self, kClassPlayer) && self->sectorId >= 0) {
        sector = GetWorldSectorData_005C3BE0(self->sectorId);
    }
    return sector;
}

// Puts the entity at a position with a rotation (which may be null). While g_InstFileLoaded is
// set the rotation comes with other axes: y and z are swapped, and x and the new y negated.
// @fn 0x004E35F0 void(ecx,s0,s1)
extern "C" void CEntity_SetRotation_004E35F0(CEntity* self, Vec4* position, const Quat* rotation)
{
    position->w = 1.0f;
    if (g_InstFileLoaded_00757584 == 0 && rotation) {
        Quat turn = *rotation;
        Quat_ToMatrix_0057FAB0(&turn, &RootFrame(self)->local);
        Matrix_Translate_0057E4B0(&RootFrame(self)->local, position);
    } else {
        Matrix_SetTranslate_0057E480(&RootFrame(self)->local, position);
        if (rotation) {
            Quat turn = {-rotation->x, -rotation->z, rotation->y, rotation->w};
            Quat_ToMatrix_0057FAB0(&turn, &RootFrame(self)->local);
        }
    }
    Matrix place;
    Matrix_t_operatorAssign_004ADEE0(&place, &RootFrame(self)->local);
    CallThis<void>(VFUNC(self, 0x40), self, &place);
}

// Animates the entity's bones when it is seen (or `force` is set) and moves what is attached to one
// of them along.
// @fn 0x004E39C0 void(ecx,s0)
extern "C" void CEntity_UpdateAttachment_004E39C0(CEntity* self, int32_t force)
{
    Hierarchy_t* hierarchy = ClumpOf(self)->hierarchy;
    if (!(self->flags & (kEntityVisible | kEntityForcedRender)) && !force) {
        return;
    }
    if (!hierarchy) {
        return;
    }
    Hierarchy_t_UpdateMatrices_0041CC06(hierarchy);
    // The header calls it attachParent, but it is the entity that follows this one's frame.
    if (!self->attachParent || !self->attachFrame) {
        return;
    }
    CEntity_SetForcedRender_004E2900(self->attachParent, (self->flags & kEntityForceRenderRequested) != 0);

    Matrix* place = &RootFrame(self->attachParent)->local;
    Matrix_t_operatorAssign_004ADEE0(place, CurrentWorldMatrix((Frame_t*)self->attachFrame));
    Vec4* position = TranslationOf(place);
    CallThis<void>(VFUNC(self->attachParent, 0x3C), self->attachParent, position, 1);
    Frame_t_MarkDirty_005C0820(RootFrame(self->attachParent));
    if (IsClass(self->attachParent, kClassUseable)) {
        CUseable_SetFocusOverride_005343A0((CUseable*)self->attachParent, position);
    }
}

// False when the world or another entity is right below the entity's collision sphere.
// @fn 0x004E46F0 al(ecx)
extern "C" bool CEntity_IsSpaceBelowClear_004E46F0(CEntity* self)
{
    const CColData* collision = (const CColData*)self->collisionObject;
    float reach = (float)(((const CSphere_t*)collision->instance->boundSphere)->radius + 0.2);
    Vec4 down = {0.0f, -1.0f, 0.0f, 0.0f};
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &down, reach);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, PositionOf(self), &offset);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, PositionOf(self), &end);
    if (ColLine_t_HitAll_00434A8C(&line, 0xFBFBFFFE, 0, 1, 0, 0)) {
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            const ColResult_t* hit = g_QueryResults_00705268[i];
            if (hit->hitKind == kContactWorld || (hit->hitKind == kContactEntity && hit->entity != self)) {
                return false;
            }
        }
    }
    return true;
}

// Square of how far a value lies outside a range.
static inline float SquaredExcess(float value, float min, float max)
{
    float excess = 0.0f;
    if (min > value) {
        excess = value - min;
    } else if (max < value) {
        excess = value - max;
    }
    return excess * excess;
}

// Whether a sphere around `centre` can touch the screen.
// The original mixes up the operands of the second transform: it overwrites `centre` with the
// transformed origin and leaves `viewPoint` at zero, so the entity's radius never counts and the
// sphere always has a radius of 0.1 of the screen.
// @fn 0x004E4800 al(ecx,s0)
extern "C" bool CEntity_IsSphereOnScreen_004E4800(CEntity* self, Vec4* centre)
{
    Vec4 screen = {0.0f, 0.0f, 0.0f, 0.0f};
    WorldToScreen_005C3EE0(centre, &screen);  // the original also passes a 1, which the callee does not take
    screen.y = 1.0f - screen.y;

    Matrix buffer = BlankMatrix();
    const Matrix* screenMatrix = GetScreenMatrix_004E2940(g_Camera_00789488, &buffer);
    Vec4 viewPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_TransformBy_00580410(centre, &viewPoint, screenMatrix);

    float radius = 0.1f;
    if (viewPoint.z > 0.0f) {
        radius = self->boundRadius;
        if (IsClass(self, kClassCollectable) || IsClass(self, kClassPedHead)) {
            radius = 1.0f;
        }
        radius = radius / viewPoint.z;
    }
    float radiusSquared = radius * radius;
    float distanceSquared = SquaredExcess(screen.x, g_ScreenMinX_007894FC, g_ScreenMaxX_00789504);
    distanceSquared = SquaredExcess(screen.y, g_ScreenMinY_00789500, g_ScreenMaxY_00789508) + distanceSquared;
    return radiusSquared >= distanceSquared;
}

// Takes the entity's ambient colour from the world triangle found between it and its type's light
// anchor (usually the ground), then aims its light. Black when there is none.
// @fn 0x0041CDE6 void(ecx)
extern "C" void CEntity_UpdateAmbientLight_0041CDE6(CEntity* self)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 50.0f;

    const CTypeData* typeData = TypeDataOf(self);
    if (typeData->flags & 0x100) {
        self->ambientColour.y = 0.0f;
        self->ambientColour.z = 0.0f;
        self->ambientColour.x = 0.0f;
        return;
    }

    Vec4 anchor = *(const Vec4*)&typeData->lightAnchor;
    if (typeData->flags & 1) {
        Vec3_RotateBy_00580390(&anchor, &anchor, &RootFrame(self)->local);
    }
    Vec3_Add_0060D800(&anchor, &anchor, PositionOf(self));
    Vec4 start = *PositionOf(self);
    start.y = (float)(start.y + (IsClass(self, kClassPed) ? 1.0 : (double)0.3f));

    *(Vec4*)&line.Start = start;
    *(Vec4*)&line.End = anchor;
    ColLine_t_UpdateDirection_00414CD0(&line);
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance)) {
        const WorldTriangle* triangle = (const WorldTriangle*)hit.entity;
        Vec4 colour;
        *(Vec4*)&self->ambientColour =
            *WorldSector_t_GetTriangleColour_005CFAE0((WorldSector_t*)hit.worldSector, &colour, triangle->index);
    } else {
        self->ambientColour.x = 0.0f;
        self->ambientColour.y = 0.0f;
        self->ambientColour.z = 0.0f;
    }
    CEntity_UpdateLightMatrix_004E4D90(self);
}

// Plays a named animation on the entity, in place of the current one or blended over it. Returns 0
// when it has no bones or the animation does not exist.
// @fn 0x004E62C0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CEntity_PlayAnimation_004E62C0(CEntity* self, const char* name, int32_t loop, int32_t blend,
                                                  int32_t makeDynamic)
{
    enum { kAnimRunning = 1, kAnimPlaying = 2, kAnimLoop = 4 };

    if (!ClumpOf(self)->hierarchy) {
        return 0;
    }
    CAnimBlendHierarchy_t* hierarchy = FindHierarchy_00432931(name, TypeDataOf(self)->animationBlock, true);
    if (!hierarchy) {
        char message[100];  // a debug text nothing shows any more
        sprintf(message, "Couldn't find script anim %s", name);
        return 0;
    }

    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->currentAnim;
    if (anim) {
        if (blend) {
            anim->blendTarget = 0.0f;
            anim->blendDelta = -5.0f;
        } else {
            CAnimBlendClumpData_t_UnlinkAll_004CD580(ClumpOf(self)->extraData);
        }
        if (self->previousAnim) {
            QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->previousAnim);
        }
        self->previousAnim = self->currentAnim;
    } else {
        CAnimBlendClumpData_t_UnlinkAll_004CD580(ClumpOf(self)->extraData);
    }

    anim = (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(&g_AnimAssociationPool_006EB448, 0x40);
    if (anim) {
        anim = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(anim, ClumpOf(self), hierarchy);
    }
    self->currentAnim = anim;
    uint16_t flags = loop ? kAnimLoop : 0;
    if (blend && self->previousAnim) {
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(ClumpOf(self)->extraData, anim, flags, 0.0f, 0.0f);
        anim = (CAnimBlendAssociation*)self->currentAnim;
        anim->blendTarget = 1.0f;
        anim->blendDelta = 5.0f;
    } else {
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(ClumpOf(self)->extraData, anim, flags, 0.0f, 1.0f);
    }
    ((CAnimBlendAssociation*)self->currentAnim)->flags |= kAnimRunning;
    CAnimBlendAssociation_Start_004AAB80((CAnimBlendAssociation*)self->currentAnim, 0.0f);
    if (g_GameState_006D3834 != 1) {
        ((CAnimBlendAssociation*)self->currentAnim)->flags &= ~kAnimRunning;
        ((CAnimBlendAssociation*)self->currentAnim)->flags &= ~kAnimPlaying;
    }
    if (makeDynamic) {
        CEntity_SetDynamic_004E60D0(self);
    }
    self->flags |= kEntityVisible;
    if (FindFrame_005BB600(ClumpOf(self), "CameraBone")) {
        g_CameraBoneEntity_0077E714 = self;
        Sub_004ADEA0(ClumpOf(self)->hierarchy, 1);
    }
    return 1;
}

// Creates an entity of the named type at a position and sends it flying. Most types take over this
// entity's rotation; for burnt cars and smashed oil lamps only the last row is replaced, by
// `position` as it is, w included. Null when there is no such type.
// @fn 0x004E64D0 eax(ecx,s0,s1,s2)
extern "C" CEntity* CEntity_SpawnDebris_004E64D0(CEntity* self, const char* typeName, const Vec4* position,
                                                 const Vec4* velocity)
{
    CTypeData* typeData = FindTypeData_00410435(typeName);
    if (!typeData) {
        return nullptr;
    }
    CEntity* debris = CreateEntity_004E12A0(typeData);
    Matrix place = BlankMatrix();
    Matrix_Assign_0057E6F0(&place, &RootFrame(self)->local);

    // The counts include the terminator, so these are whole names.
    if (strncmp(typeName, "burned_car", 11) == 0 || strncmp(typeName, "OilLamp_Smashedx9", 18) == 0 ||
        strncmp(typeName, "OilLamp_Smashed", 16) == 0) {
        *TranslationOf(&place) = *position;
    } else {
        Matrix_SetTranslate_0057E480(&place, position);
    }
    CallThis<void>(VFUNC(debris, 0x40), debris, &place);
    CEntity_SetDynamic_004E60D0(debris);
    CPointMassPhysics* physics = PhysicsOf(debris);
    CallThis<void>(VFUNC(physics, 0x3C), physics);
    CallThis<void>(VFUNC(physics, 0x8), physics);
    CPointMassPhysics_SetVelocity_0058B470(physics, velocity);
    return debris;
}

// Creates an entity of the named type with this entity's rotation, at a world position and with a
// starting velocity. Collectables other than type 0x67 vanish after a minute.
static CEntity* SpawnFromEntity(CEntity* self, const char* typeName, const Vec4* position, const Vec4* velocity)
{
    CTypeData* typeData = FindTypeData_00410435(typeName);
    if (!typeData) {
        return nullptr;
    }
    CEntity* spawned = CreateEntity_004E12A0(typeData);
    Matrix place = BlankMatrix();
    Matrix_Assign_0057E6F0(&place, &RootFrame(self)->local);
    Matrix_SetTranslate_0057E480(&place, position);
    CallThis<void>(VFUNC(spawned, 0x40), spawned, &place);
    CEntity_SetDynamic_004E60D0(spawned);
    CPointMassPhysics_SetVelocity_0058B470(PhysicsOf(spawned), velocity);
    CallThis<void>(VFUNC(spawned->physics, 0x8), spawned->physics);
    if (IsClass(spawned, kClassCollectable) && CCollectable_GetType_00526960((CCollectable*)spawned) != 0x67) {
        ((CCollectable*)spawned)->lifetime = 60.0f;
    }
    return spawned;
}

// Spawns an entity where the type's spawn position and velocity say. Null when there is no such type.
// @fn 0x004E6BF0 eax(ecx,s0)
extern "C" CEntity* CEntity_SpawnDamageEntity_004E6BF0(CEntity* self, const char* typeName)
{
    const CTypeData* typeData = TypeDataOf(self);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_TransformBy_00580410(&position, (const Vec4*)&typeData->spawnPosition, CurrentWorldMatrix(RootFrame(self)));
    Vec3_RotateBy_00580390(&velocity, (const Vec4*)&typeData->spawnVelocity, CurrentWorldMatrix(RootFrame(self)));
    return SpawnFromEntity(self, typeName, &position, &velocity);
}

// The same, with an optional offset added to the type's spawn position.
// @fn 0x004E6D70 eax(ecx,s0,s1)
extern "C" CEntity* CEntity_SpawnSmashedEntity_004E6D70(CEntity* self, const char* typeName, const Vec4* offset)
{
    const CTypeData* typeData = TypeDataOf(self);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    if (offset) {
        Vec3_Add_0060D800(&position, (const Vec4*)&typeData->spawnPosition, offset);
    } else {
        position = *(const Vec4*)&typeData->spawnPosition;
    }
    Vec4 velocity = *(const Vec4*)&typeData->spawnVelocity;
    Vec3_TransformBy_00580410(&position, &position, CurrentWorldMatrix(RootFrame(self)));
    Vec3_RotateBy_00580390(&velocity, &velocity, CurrentWorldMatrix(RootFrame(self)));
    return SpawnFromEntity(self, typeName, &position, &velocity);
}

// Shows the damage once health is below what the current damage level allows: lights go out, and
// unless `quiet` the type's damage effect plays and, one time in three, something is spawned.
// @fn 0x004E6F50 eax(ecx,s0)
extern "C" int32_t CEntity_UpdateDamageState_004E6F50(CEntity* self, int32_t quiet)
{
    uint32_t healthPercent =
        (uint32_t)(int64_t)(self->health * 100.0) / (uint32_t)TypeDataOf(self)->hitPoints;
    const DamageLevel_t* level = CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), self->useLowDetail);
    if (AT(uint8_t, self, 0xE8) == 1 || level->healthPercent <= healthPercent) {
        return 0;
    }

    if (IsClass(self, kClassLight)) {
        CEntityLight_TurnOff_0052D490((CEntityLight*)self);
        cDMAudio_PlayEnvSoundAtPosition_00420776(&PositionOf(self)->x, 5, "GLASSBREAK2", -1, -1);
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 0x14, self, 0, 1);
    }

    if (!quiet) {
        if (AT(FxSystemBP_t*, TypeDataOf(self), 0xF8)) {
            Frame_t* frame = FindFrame_005BB600(ClumpOf(self), "damagefx");
            Vec4 position = frame ? *TranslationOf(GetSyncedMatrix_0044FB40(frame)) : *PositionOf(self);
            FxSystem_t* effect = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(
                &g_FxManager_0076BF38, AT(FxSystemBP_t*, TypeDataOf(self), 0xF8), &position, nullptr, 0);
            if (effect) {
                FxSystem_t_PlayAndKill2_0057C8C0(effect);
            }
        }
        if (TypeDataOf(self)->damageSpawnLen != 0 && TypeDataOf(self)->damageSpawn && !FindManager_005DF910(self) &&
            (uint32_t)Random_00401000() % 3 == 0) {
            CEntity* spawned =
                CEntity_SpawnDamageEntity_004E6BF0(self, CTypeData_GetDamageSpawnName_004E1950(TypeDataOf(self)));
            if (spawned && IsClass(spawned, kClassCollectable)) {
                ((CCollectable*)spawned)->wakeDelay = 1.0f;
            }
        }
    }
    self->smashed = true;
    return 0;
}

// Adds the entity to every grid cell its bounding sphere touches.
// @fn 0x004E80A0 void(s0)
extern "C" void Grid_Add_004E80A0(CEntity* entity)
{
    if (entity->flags & kEntityGridExcluded) {
        return;
    }
    CSphere_t* sphere = (CSphere_t*)&entity->gridSphereCentre;
    GetEntityBoundingSphere_004E2620(entity, sphere);
    int32_t minX, minZ, maxX, maxZ;
    Grid_GetCellRange_004E24B0(sphere, &minX, &minZ, &maxX, &maxZ);

    for (int32_t x = minX; x <= maxX; x++) {
        for (int32_t z = minZ; z <= maxZ; z++) {
            // An inlined push_back.
            EntityGridCell* cell = &g_EntityGrid_00706520[x * kGridSize + z];
            if (cell->begin && cell->end - cell->begin < cell->capacityEnd - cell->begin) {
                *cell->end = entity;
                cell->end++;
            } else {
                if (cell->begin > cell->end) {
                    _invalid_parameter_noinfo_00618954();
                }
                EntityGridIterator inserted;
                VectorInsert4_007D0540(cell, &inserted, cell, cell->end, &entity);
            }
        }
    }
}
