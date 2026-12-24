// Drawing an entity's reflection in the current mirror, and the per-frame update of all entities.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

enum EntityFlags : uint32_t {
    kEntityRemovedMask = 0x6,
    kEntityVisibleMask = 0x11,
    kEntityInactive = 0x800,
};

// Sets of class bits, as CEntity::classFlags holds them.
enum EntityClass : uint32_t {
    kClassPed = 0x7,
    kClassAutoPed = 0xF,
    kClassHunter = 0x1F,
    kClassPlayer = 0x20F,
    kClassCollectable = 0x1001,
    kClassCrops = 0x100001,
    kClassPedHead = 0x1000001,
};

enum TypeFlags : uint32_t {
    kTypeDontLight = 0x100,
    kTypeNoDepthWrite = 0x8000000,
};

enum : uint32_t { kPedFrozen = 0x400000 };  // neither updated nor drawn (?)
enum { kBoneHeadAlternative = 0x415 };
enum { kState_DepthWrite = 8 };
enum { kMaxNearLights = 10 };
enum { kClumpUnloadPending = 2 };  // of the low three bits of CEntity::clumpFlags (?)

extern "C" {
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern CEntity* g_Mirror_00789494;  // the mirror whose reflection is drawn

extern PtrList_t g_RemovedEntities_007575DC;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern int32_t g_EntityLightsSetUp_0075754C;
extern bool g_EntityRemovalEnabled_00757548;
extern int32_t g_HuntersFrozen_00757588;  // (?)
extern int32_t g_IncludeClass100001_00704F64;

extern CEntityLight* g_NearLights_00759108[kMaxNearLights];
extern float g_NearLightDistances_00759130[kMaxNearLights];
extern uint32_t g_NumNearLights_0075915C;
extern float g_LightFadeStart_0069E0F4;     // lights further away than this are dimmed,
extern float g_MaxLightDistance_0069E174;   // down to black at this distance
extern int32_t g_LightsChanged_00788BE0;

// @abi 0x004E1DC0 eax(ecx)
String_t* CEntity_GetTypeName_004E1DC0(CEntity* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// The next four clear w of `out` and return `out`.
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x004952D0 eax(s0,s1,s2)
void* Vec4Scale_004952D0(void* out, float scale, const void* v);
// @abi 0x0043E9D0 eax(s0,s1)
void* Vec3Negate_0043E9D0(void* out, const void* v);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const void* self, const void* other);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0044FB10 eax(ecx,s0,s1)
Vec4* CrossProduct_0044FB10(const void* self, Vec4* out, const void* other);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004E4800 al(ecx,s0)
bool CEntity_IsSphereOnScreen_004E4800(CEntity* self, Vec4* centre);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0B20 eax(ecx)
Frame_t* Frame_t_CloneHierarchy_005C0B20(Frame_t* self);
// @abi 0x005C08F0 void(ecx)
void Frame_t_SetAsRoot_005C08F0(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005BB7E0 void(ecx,s0)
void Clump_t_SetFrame_005BB7E0(Clump_t* self, Frame_t* frame);
// @abi 0x005BBFE0 eax(ecx)
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(Clump_t* self);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t, int32_t);
// @abi 0x005B6EE0 void(ecx,s0)
void Atomic_t_SetFrame_005B6EE0(Atomic_t* self, Frame_t* frame);
// Stores its argument at +4; shared by several classes, here it gives a hierarchy its root bone frame.
// @abi 0x00550570 void(ecx,s0)
void Page_SetManager_00550570(void* self, void* value);
// @abi 0x0041CC06 void(ecx)
void Hierarchy_t_UpdateMatrices_0041CC06(Hierarchy_t* self);
// @abi 0x0060BDB0 void(s0)
void UnlockRenderState_0060BDB0(uint32_t state);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(uint32_t state, word_t value);
// @abi 0x0060CA30 void(s0,s1)
void LockRenderState_0060CA30(uint32_t state, word_t value);

// @abi 0x004E5350 void(ecx)
void CEntity_SetupLights_004E5350(CEntity* self);
// @abi 0x0051F620 void(ecx)
void CAutoPed_UpdateTargetAfterDeletes_0051F620(CAutoPed* self);
// @abi 0x004E2C70 void(ecx)
void CEntity_UpdateClumpUnload_004E2C70(CEntity* self);
// @abi 0x005DF990 al(s0)
bool IsAnyLifeEventRunning_005DF990(CEntity* entity);
// @abi 0x00415AC5 eax(s0)
int32_t UpdateOrDeleteEntity_00415AC5(CEntity* entity);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x00536F20 void()
void EnvironmentalExecution_ClearAllInUse_00536F20();
// @abi 0x00522850 void()
void FindAllEnvExecutions_00522850();
// @abi 0x005212D0 eax(ecx)
word_t CHunter_IsInactive_005212D0(CHunter* self);
// @abi 0x005E0080 void(s0)
void ProcessAll_005E0080(int32_t runEntityScripts);
// @abi 0x0052D4D0 void()
void BeginLightFrame_0052D4D0();
// @abi 0x0052D570 void(ecx)
void CEntityLight_AddToChangedList_0052D570(CEntityLight* self);
// @abi 0x0052DDA0 void(ecx)
void CEntityLight_UpdateEffect_0052DDA0(CEntityLight* self);
// @abi 0x0052E8D0 void()
void UpdateHuntersInChangedLights_0052E8D0();
}

static inline bool IsClass(const CEntity* entity, uint32_t classBits)
{
    return (entity->classFlags & classBits) == classBits;
}

static inline Clump_t* ClumpOf(CEntity* entity)
{
    return (Clump_t*)entity->clump;
}

static inline Vec4& Row(Matrix& matrix, int row)
{
    return *(Vec4*)matrix.m[row];
}

// ---------------------------------------------------------------------------------------------
// Reflections
// ---------------------------------------------------------------------------------------------

// The point as the mirror through `mirrorPosition` shows it.
static inline void ReflectPoint(Vec4* out, const Vec4* point, const Vec4* mirrorPosition, const Vec4* normal)
{
    Vec4 scratch;
    float distance = Vec3_Dot_0060D8E0(normal, Vec3Sub_00415CA0(&scratch, point, mirrorPosition));
    Vec3Sub_00415CA0(out, point, Vec4Scale_004952D0(&scratch, distance + distance, normal));
}

// Draws the entity a second time, mirrored in the current mirror, when it is near the mirror and
// its reflection can be on the screen. The clump is hung on a mirrored copy of its frames for the
// draw and put back afterwards.
// @fn 0x00433BA7 void(ecx)
extern "C" void CEntity_RenderReflection_00433BA7(CEntity* self)
{
    CEntity* mirror = g_Mirror_00789494;
    if (mirror == nullptr) {
        return;
    }
    // The atomic of a head has a frame of its own that must be swapped as well.
    bool isHead = IsClass(self, kClassPedHead) ||
                  String_t_Equals_005FDA80(CEntity_GetTypeName_004E1DC0(self), "Severed_Head_(CT)");

    Vec4 mirrorCentre = AT(Vec4, &mirror->boundCentre, 0);
    float range = (float)(mirror->boundRadius + 2.0);
    Vec4 toMirror = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toMirror, &mirrorCentre, &Row(ClumpOf(self)->rootFrame->local, 3));
    if (!(Vec3_LengthSquared_0060DA30(&toMirror) < 100.0)) {
        return;
    }

    // The entity must be at the height of the mirror.
    float mirrorHeight = mirror->boundCentre.y;
    Vec4 centre = AT(Vec4, &self->boundCentre, 0);
    if (IsClass(self, kClassCollectable) || isHead) {
        centre = Row(ClumpOf(self)->rootFrame->local, 3);
    }
    if (IsClass(self, kClassPed)) {
        Frame_t* bone = CPed_GetBoneNode_004F7E00((CPed*)self, kBoneHeadAlternative);
        if (bone != nullptr) {
            if (bone->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(bone);
            }
            centre = Row(bone->world, 3);
        }
    }
    if (!((double)mirrorHeight + range > centre.y) || !((double)mirrorHeight - range < centre.y)) {
        return;
    }

    Vec4 normal = Row(ClumpOf(mirror)->rootFrame->local, 2);
    Vec4 mirrorPosition = Row(ClumpOf(mirror)->rootFrame->local, 3);
    Vec4 position = Row(ClumpOf(self)->rootFrame->local, 3);
    Vec4 reflectedPosition;
    ReflectPoint(&reflectedPosition, &position, &mirrorPosition, &normal);
    Vec4 reflectedCentre;
    ReflectPoint(&reflectedCentre, &centre, &mirrorPosition, &normal);

    if (normal.y < (double)0.9f) {  // not a mirror on the floor
        Vec4 cameraPosition = Row(((Frame_t*)g_Camera_00789488->frame)->local, 3);
        Vec4 scratch;
        float cameraDistance = Vec3_Dot_0060D8E0(&normal, Vec3Sub_00415CA0(&scratch, &cameraPosition, &mirrorPosition));
        // The screen test is left out when the camera is right in front of the mirror.
        bool cameraAtMirror = false;
        if (cameraDistance < 1.0f) {
            Vec4 scaled;
            Vec4 cameraOnPlane;
            Vec3Sub_00415CA0(&cameraOnPlane, &cameraPosition, Vec4Scale_004952D0(&scaled, cameraDistance, &normal));
            float distanceSquared = Vec3DistanceSquared_00415C60(&cameraOnPlane, &mirrorPosition);
            float radiusSquared = mirror->boundRadius * mirror->boundRadius;
            cameraAtMirror = radiusSquared > distanceSquared;
        }
        if (!cameraAtMirror && !CEntity_IsSphereOnScreen_004E4800(self, &reflectedCentre)) {
            return;
        }
    }

    Frame_t* frame = ClumpOf(self)->rootFrame;
    Hierarchy_t* hierarchy = ClumpOf(self)->hierarchy;
    Frame_t*& mirroredFrame = AT(Frame_t*, self, 0x14C);
    if (mirroredFrame == nullptr) {
        mirroredFrame = Frame_t_CloneHierarchy_005C0B20(frame);
        Frame_t_SetAsRoot_005C08F0(ClumpOf(self)->rootFrame);
    }
    Frame_t* mirrored = mirroredFrame;
    Matrix_Assign_0057E6F0(&mirrored->local, &frame->local);
    Row(mirrored->local, 3) = reflectedPosition;
    mirrored->local.m[3][3] = 1.0f;

    // Reflect the tips of the forward and right axes, and make a new matrix from them.
    Vec4 tip;
    Vec4 reflectedTip;
    Vec4 forward;
    VectorAdd_004308D0(&tip, &position, mirrored->local.m[2]);
    ReflectPoint(&reflectedTip, &tip, &mirrorPosition, &normal);
    Vec3Sub_00415CA0(&forward, &reflectedTip, &reflectedPosition);
    Vec3Normalise_0041A840(&forward);
    Row(mirrored->local, 2) = forward;

    Vec4 right;
    VectorAdd_004308D0(&tip, &position, mirrored->local.m[0]);
    ReflectPoint(&reflectedTip, &tip, &mirrorPosition, &normal);
    Vec3Sub_00415CA0(&right, &reflectedTip, &reflectedPosition);
    Vec3Normalise_0041A840(&right);
    Row(mirrored->local, 0) = right;

    Vec4 cross;
    Vec4 up;
    CrossProduct_0044FB10(&forward, &cross, &right);
    Row(mirrored->local, 1) = *(Vec4*)Vec3Negate_0043E9D0(&up, &cross);
    Frame_t_MarkDirty_005C0820(mirrored);

    Clump_t_SetFrame_005BB7E0(ClumpOf(self), mirrored);
    Frame_t* atomicFrame = nullptr;
    if (isHead) {
        atomicFrame = Clump_t_GetFirstAtomic_005BBFE0(ClumpOf(self))->frame;
        Atomic_t_SetFrame_005B6EE0(Clump_t_GetFirstAtomic_005BBFE0(ClumpOf(self)), mirrored);
    }
    if (hierarchy != nullptr && mirrored->child != nullptr) {
        Page_SetManager_00550570(hierarchy, mirrored->child);
        Hierarchy_t_UpdateMatrices_0041CC06(hierarchy);
    }

    uint32_t typeFlags = ((CTypeData*)self->typeData)->flags;
    bool lit = (typeFlags & kTypeDontLight) == 0;
    if (self == (CEntity*)g_Player_00789490 && (typeFlags & kTypeNoDepthWrite) != 0) {
        // The player's reflection does write depth, whatever its type says.
        UnlockRenderState_0060BDB0(kState_DepthWrite);
        SetRenderState_0060BFC0(kState_DepthWrite, 1);
        Clump_t_RenderLit_005BBD50(ClumpOf(self), 0xFF, lit, 0, 0);
        LockRenderState_0060CA30(kState_DepthWrite, 0);
        ((CTypeData*)self->typeData)->flags |= kTypeNoDepthWrite;
    } else {
        Clump_t_RenderLit_005BBD50(ClumpOf(self), (uint8_t)self->fadeAlpha, lit, 0, 0);
    }

    Clump_t_SetFrame_005BB7E0(ClumpOf(self), frame);
    if (isHead && atomicFrame != nullptr) {
        Atomic_t_SetFrame_005B6EE0(Clump_t_GetFirstAtomic_005BBFE0(ClumpOf(self)), atomicFrame);
    }
    if (hierarchy != nullptr && frame->child != nullptr) {
        Frame_t_SetAsRoot_005C08F0(frame);
        Frame_t_MarkDirty_005C0820(frame);
        Page_SetManager_00550570(hierarchy, frame->child);
        Hierarchy_t_UpdateMatrices_0041CC06(hierarchy);
    }
}

// ---------------------------------------------------------------------------------------------
// The update of all entities
// ---------------------------------------------------------------------------------------------

// Lists are walked with their own cursor, which already points past the current entity, so that an
// entity can be removed during its update.
static inline CEntity* NextEntity(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (node == nullptr) {
        return nullptr;
    }
    list->cursor = node->next;
    return (CEntity*)node->data;
}

static inline CEntity* FirstEntity(PtrList_t* list)
{
    list->cursor = list->head;
    return NextEntity(list);
}

static inline void SetupLights(PtrList_t* list)
{
    for (CEntity* entity = FirstEntity(list); entity != nullptr; entity = NextEntity(list)) {
        if (entity->lightsSetUp == 0) {
            CEntity_SetupLights_004E5350(entity);
        }
    }
}

static inline void DeleteUnlessScriptRuns(CEntity* entity)
{
    if (!IsAnyLifeEventRunning_005DF990(entity)) {
        UpdateOrDeleteEntity_00415AC5(entity);
    }
}

static inline void DeleteRemovedEntities(PtrList_t* list)
{
    for (CEntity* entity = FirstEntity(list); entity != nullptr; entity = NextEntity(list)) {
        if ((entity->flags & kEntityRemovedMask) != 0) {
            DeleteUnlessScriptRuns(entity);
        } else if ((entity->clumpFlags & 7) == kClumpUnloadPending) {
            CEntity_UpdateClumpUnload_004E2C70(entity);
        }
    }
}

// Whether the entity takes no part in movement and collision this frame.
static inline bool IsUpdateSkipped(CEntity* entity)
{
    if ((entity->flags & kEntityInactive) != 0) {
        return true;
    }
    if (!IsClass(entity, kClassAutoPed)) {
        return false;
    }
    if (IsClass(entity, kClassHunter) && g_HuntersFrozen_00757588 != 0) {
        return true;
    }
    return (((CPed*)entity)->pedFlags & kPedFrozen) != 0;
}

// Calls the entity's update and takes over its frame's position. A frozen ped only gets the position.
static inline void UpdateEntity(CEntity* entity)
{
    bool frozen = false;
    if (IsClass(entity, kClassAutoPed)) {
        frozen = (((CPed*)entity)->pedFlags & kPedFrozen) != 0;
        if (!frozen && IsClass(entity, kClassHunter) &&
            (g_HuntersFrozen_00757588 != 0 || (int32_t)CHunter_IsInactive_005212D0((CHunter*)entity) != 0)) {
            return;
        }
    }
    if (!frozen) {
        if (((CTypeData*)entity->typeData)->hasModel) {
            CPointMassPhysics* physics = (CPointMassPhysics*)entity->physics;
            if (IsClass(entity, kClassPed) || (physics != nullptr && AT(int32_t, physics, 0x3C) != 0) ||  // awake
                (entity->flags & kEntityVisibleMask) != 0) {
                Frame_t_MarkDirty_005C0820(ClumpOf(entity)->rootFrame);
            }
        }
        CallThis<void>(VFUNC(entity, 0x24), entity);  // Update
    }
    AT(Vec4, &entity->lastPosition, 0) = Row(ClumpOf(entity)->rootFrame->local, 3);
}

static inline bool ColourDiffers(float a, float b)
{
    float difference = a - b;
    return __builtin_fabsf(difference) > 0.01f;
}

// Gives the lights near the camera their colour for this frame: dimmed with the distance, or their
// own. Lights with a searchlight cone are never dimmed, and a light that is being turned on or off
// keeps what its effect made of it. (0052EB20, reached by a tail jump from UpdateAll.)
static inline void UpdateNearLights()
{
    for (uint32_t i = 0; i < g_NumNearLights_0075915C; i++) {
        float distance = g_NearLightDistances_00759130[i];
        CEntityLight* entity = g_NearLights_00759108[i];
        float fadeStart = g_LightFadeStart_0069E0F4;
        if (fadeStart < distance && !entity->hasSearchlightCone) {
            Light_t* light = (Light_t*)entity->light;
            float fade = (float)(1.0 - ((double)distance - fadeStart) / ((double)g_MaxLightDistance_0069E174 - fadeStart));
            float red = entity->colour[0] * fade;
            float green = entity->colour[1] * fade;
            float blue = entity->colour[2] * fade;
            if (ColourDiffers(red, light->colour[0]) || ColourDiffers(green, light->colour[1]) ||
                ColourDiffers(blue, light->colour[2])) {
                CEntityLight_AddToChangedList_0052D570(entity);
            }
            light = (Light_t*)entity->light;
            g_LightsChanged_00788BE0 = 1;
            light->colour[0] = red;
            light->colour[1] = green;
            light->colour[2] = blue;
            light->colour[3] = 1.0f;
        } else if (!entity->fadingIn && !entity->fadingOut) {
            Light_t* light = (Light_t*)entity->light;
            if (light->colour[0] != entity->colour[0] || light->colour[1] != entity->colour[1] ||
                light->colour[2] != entity->colour[2]) {
                CEntityLight_AddToChangedList_0052D570(entity);
            }
            light = (Light_t*)entity->light;
            g_LightsChanged_00788BE0 = 1;
            light->colour[0] = entity->colour[0];
            light->colour[1] = entity->colour[1];
            light->colour[2] = entity->colour[2];
            light->colour[3] = entity->colour[3];
        }
        CEntityLight_UpdateEffect_0052DDA0(entity);
        // With an effect, only while the effect has the light on.
        if (entity->effectType == 0 || AT(uint8_t, entity, 0x229) != 0) {
            ((Light_t*)entity->light)->flags = entity->affectsMask;
        }
    }
    UpdateHuntersInChangedLights_0052E8D0();
}

// Updates everything in the level for one frame: deletes removed entities, moves the others and
// resolves their collisions, runs their updates and scripts, and lights them.
// @fn 0x004EBEE0 void()
extern "C" void UpdateAll_004EBEE0()
{
    PtrList_t* dynamicEntities = &g_DynamicEntities_00757624;
    PtrList_t* staticEntities = &g_StaticEntities_007575EC;
    PtrList_t* removedEntities = &g_RemovedEntities_007575DC;

    if (g_EntityLightsSetUp_0075754C == 0) {
        SetupLights(dynamicEntities);
        SetupLights(staticEntities);
        g_EntityLightsSetUp_0075754C = 1;
    }

    for (CEntity* entity = FirstEntity(dynamicEntities); entity != nullptr; entity = NextEntity(dynamicEntities)) {
        if (IsClass(entity, kClassAutoPed)) {
            CAutoPed_UpdateTargetAfterDeletes_0051F620((CAutoPed*)entity);
        }
    }
    DeleteRemovedEntities(staticEntities);
    for (CEntity* entity = FirstEntity(removedEntities); entity != nullptr; entity = NextEntity(removedEntities)) {
        DeleteUnlessScriptRuns(entity);
    }
    DeleteRemovedEntities(dynamicEntities);

    for (CEntity* entity = FirstEntity(dynamicEntities); entity != nullptr; entity = NextEntity(dynamicEntities)) {
        if (IsUpdateSkipped(entity)) {
            continue;
        }
        CallThis<void>(VFUNC(entity, 0x20), entity);  // PreUpdate
        entity->blockedCount = 0;
        if (entity->collisionObject != nullptr) {
            AT(int32_t, entity->collisionObject, 0x28) = 0;  // collision not resolved yet
        }
    }

    // Repeat the collision step until every entity has a free place. Crops need not get one.
    g_IncludeClass100001_00704F64 = 1;
    int32_t pass = 0;
    bool allResolved;
    do {
        allResolved = true;
        pass++;
        for (CEntity* entity = FirstEntity(dynamicEntities); entity != nullptr; entity = NextEntity(dynamicEntities)) {
            if (IsUpdateSkipped(entity)) {
                continue;
            }
            if (entity->classFlags == kClassPlayer && CPlayer_IsExecuting_005981B0((CPlayer*)entity) != 0) {
                continue;
            }
            void* collision = entity->collisionObject;
            if (collision == nullptr || AT(int32_t, collision, 0x2C) != 0 || AT(int32_t, collision, 0x28) != 0) {
                continue;  // none, disabled, or done
            }
            if (CallThis<int32_t>(VFUNC(entity, 0x1C), entity, pass) != 0) {  // ProcessCollision
                AT(int32_t, collision, 0x28) = 1;
            } else if (entity->classFlags != kClassCrops) {
                allResolved = false;
            }
        }
    } while (!allResolved);
    g_IncludeClass100001_00704F64 = 0;

    g_EntityRemovalEnabled_00757548 = true;
    EnvironmentalExecution_ClearAllInUse_00536F20();
    FindAllEnvExecutions_00522850();
    for (CEntity* entity = FirstEntity(dynamicEntities); entity != nullptr; entity = NextEntity(dynamicEntities)) {
        UpdateEntity(entity);
    }

    g_EntityRemovalEnabled_00757548 = true;
    ProcessAll_005E0080(1);
    BeginLightFrame_0052D4D0();
    for (CEntity* entity = FirstEntity(staticEntities); entity != nullptr; entity = NextEntity(staticEntities)) {
        CallThis<void>(VFUNC(entity, 0x28), entity);  // PreRender; lights enter the list of near lights here
    }
    UpdateNearLights();
}
