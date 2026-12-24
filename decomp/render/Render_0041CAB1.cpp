// Visibility tests against the view frustum, light entities, weapon icons, entity fading, and the
// choice of lights and casters for the character shadows.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/ShadowVolume_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/neo_EntityFadeController.h"

struct BoundingSphere {
    Vec4 centre;
    float radius;
};
MH2_SIZE(BoundingSphere, 0x14);

// What the world's triangle callback gets for each triangle.
struct TriangleInfo {
    Vec4 plane;
    int32_t index;
    const Vec4* vertices[3];
};

struct TriangleHit {
    void* sector;
    void* world;
    const TriangleInfo* triangle;
    const int16_t* material;  // may be null
};

enum {
    kMaxShadowTriangles = 900,
    kMaxNearLights = 10,
    kMaxCasters = 10,
    kMaxShadowLights = 100,
    kNumFrustumPlanes = 6,
};

// The triangles near a ped that receive its shadow (Vec4Table_F620).
struct ShadowTriangles {
    Vec4 vertices[kMaxShadowTriangles * 3];
    Vec4 planes[kMaxShadowTriangles];
    int16_t materials[kMaxShadowTriangles];
    void* worlds[kMaxShadowTriangles];
    int32_t numVertices;
    int32_t numTriangles;
};
MH2_SIZE(ShadowTriangles, 0xF620);
MH2_OFFSET(ShadowTriangles, planes, 0xA8C0);
MH2_OFFSET(ShadowTriangles, materials, 0xE100);
MH2_OFFSET(ShadowTriangles, worlds, 0xE808);
MH2_OFFSET(ShadowTriangles, numVertices, 0xF618);

enum : int16_t { kMaterial_NoShadow = 0x10 };
enum : int32_t { kLight_Spot = 1, kLight_Spot2 = 2, kNumLightTypes = 5 };
enum : int32_t { kItem_Fists = 0x10 };
enum : int32_t { kPedState_CarryingBody = 0x12 };  // (?)
enum : int32_t { kCheat_ComicalWeapons = 0x20 };   // (?)
enum : uint32_t {
    kClass_Ped = 0x7,  // only the low byte is looked at
    kClass_Player = 0x20F,
    kClass_Light = 0x401,
    kClass_Weapon = 0x3001,

    kEntityFlag_Removed = 0x2,
    kEntityFlag_MeshCollision = 0x8,
    kEntityFlag_Moving = 0x400,  // (?)
};

extern "C" {
extern ShadowTriangles* g_ShadowTriangles_00758690;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern CEntityLight* g_NearLights_00759108[kMaxNearLights];
extern uint32_t g_NumNearLights_0075915C;
extern int32_t g_ActiveCheats_0076BE40;
extern Vec4 g_FrustumPlanes_0077E718[kNumFrustumPlanes];
extern bool g_ShadowDepthDrawn_007881F0;  // (?)
extern float g_ShadowFadeEndASq_0078820C;
extern FixedPool_t g_FramePool_00788BC4;
extern int32_t g_LightsChanged_00788BE0;
extern Camera_t* g_Camera_00789488;
extern uint8_t vt_CEntityLight_00661174[];

// @abi 0x0057EEE0 void(ecx,s0)
void Matrix_SetTransposed3x3_0057EEE0(Matrix* self, const Matrix* source);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// @abi 0x004B08C0 eax(ecx)
ShadowTriangles* Vec4Table_F620_Construct_004B08C0(ShadowTriangles* self);

// @abi 0x004E8350 void(ecx,s0)
void CEntity_PlaceInWorld_004E8350(CEntity* self, const Matrix* matrix);
// @abi 0x004E8890 void(ecx)
void CEntity_Update_004E8890(CEntity* self);
// @abi 0x004E79A0 void(ecx)
void CEntity_Destructor_004E79A0(CEntity* self);
// @abi 0x005BB600 eax(ecx,s0)
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005BBC40 eax(ecx,s0,s1)
Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data);

// @abi 0x005C0C60 eax(ecx,s0)
Light_t* Light_t_Construct_005C0C60(Light_t* self, word_t type);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x005FC110 eax(ecx,s0,s1,s2,s3,s4,s5)
LightCone_t* LightCone_t_LightCone_t_005FC110(LightCone_t* self, CEntity* entity, Matrix* matrix, const char* name,
                                              float length, float angle, const Matrix* localMatrix);
// @abi 0x005FC3A0 void(ecx)
void LightCone_t_Dtor_005FC3A0(LightCone_t* self);
// @abi 0x0052D060 eax(ecx)
int32_t CEntityLight_GetLightType_0052D060(CEntityLight* self);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);
// @abi 0x0052D570 void(ecx)
void CEntityLight_AddToChangedList_0052D570(CEntityLight* self);
// @abi 0x0052E8D0 void()
void UpdateHuntersInChangedLights_0052E8D0();

// @abi 0x0052D620 eax(ecx,s0)
int32_t PtrList_t_Contains_0052D620(PtrList_t* self, PtrListNode_t* node);
// @abi 0x0052D590 eax(ecx,s0,s1)
PtrListNode_t* PtrList_t_MoveNodeTo_0052D590(PtrList_t* self, PtrListNode_t* node, PtrList_t* dest);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);

// @abi 0x0041BAC0 void(ecx,s0,s1)
void Graph_GetNodesInRadius_0041BAC0(EntityList_t* out, const void* position, float radius);
// @abi 0x00418060 void(s0)
void Graph_ResetNodeLight_00418060(GraphNode_t* node);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004E7E50 void(ecx,s0,s1)
void EntityList_t_CollectInSphereFiltered_004E7E50(EntityList_t* self, const SearchSphere_t* sphere, void* filter);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x004E19C0 eax(ecx)
word_t CEntity_IsEntityLight_004E19C0(CEntity* self);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00596C10 eax(ecx,s0)
void* Bouquet_t_GetItemForEntity_00596C10(Bouquet_t* self, CEntity* entity);
void ShadowVolume_t_RenderAtomicDepthCB_005BC970(uint8_t* atomic);
// @abi 0x005BE120 al(ecx,s0)
bool EntityShadowManager_HasLight_005BE120(EntityShadowManager* self, void* light);
}

static inline Light_t* LightOf(const CEntityLight* entity)
{
    return (Light_t*)entity->light;
}

static inline Frame_t* RootFrame(const void* entity)
{
    return ((Clump_t*)((const CEntity*)entity)->clump)->rootFrame;
}

static inline const Vec4* Row(const Matrix* matrix, int row)
{
    return (const Vec4*)matrix->m[row];
}

static inline void UpdateFrame(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// ---------------------------------------------------------------------------------------------
// View frustum
// ---------------------------------------------------------------------------------------------

// Tests a box, given by half extents, centre and orientation, against the frustum's four side planes,
// starting with plane *firstPlane. Returns 0 and stores the plane if the box is outside one of them, so
// that the next test can begin with it. (The name is wrong: nothing is drawn.)
// @fn 0x0041CAB1 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ViewFrustum_t_DrawPlaneQuad_0041CAB1(ViewFrustum_t* self, const Vec4* halfExtents,
                                                       const Vec4* centre, const Matrix* matrix, int32_t* firstPlane)
{
    // The four planes and their distances are stored twice, so that a run of four can start at any of them.
    Vec4** planes = &AT(Vec4*, self, 0x50);
    const float* distances = &AT(float, self, 0x70);

    Matrix toBox = {};
    toBox.m[3][3] = 1.0f;
    Matrix_SetTransposed3x3_0057EEE0(&toBox, matrix);

    Vec4 corners[2] = {};
    Vec3_Negate_0060D8C0(&corners[0], halfExtents);
    corners[1] = *halfExtents;

    int32_t first = *firstPlane;
    for (int32_t i = first; i < first + 4; i++) {
        const Vec4* plane = planes[i];
        // The corner furthest inside: on each axis the side the plane's normal points away from.
        Vec4 corner = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&corner, plane, &toBox);
        uint32_t sideX = AT(uint32_t, &corner, 0) >> 31;
        uint32_t sideY = AT(uint32_t, &corner, 4) >> 31;
        uint32_t sideZ = AT(uint32_t, &corner, 8) >> 31;
        corner.x = corners[sideX].x;
        corner.y = corners[sideY].y;
        corner.z = corners[sideZ].z;

        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&position, &corner, matrix);
        Vec3_Add_0060D800(&position, &position, centre);
        if (Vec3_Dot_0060D8E0(plane, &position) > distances[i]) {
            *firstPlane = i & 3;
            return 0;
        }
    }
    return 1;
}

// Is any part of the sphere inside the frustum and nearer than *nearest? If so *nearest gets its depth.
// @fn 0x004D40A0 eax(ecx,s0,s1)
extern "C" int32_t ViewFrustum_t_ContainsSphere_004D40A0(ViewFrustum_t* self, const BoundingSphere* sphere,
                                                         float* nearest)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    float radius = sphere->radius;
    Vec3_Sub_0060D830(&offset, &sphere->centre, Row(self->matrix, 3));
    float depth = Vec3_Dot_0060D8E0(&offset, Row(self->matrix, 2));
    if ((double)depth - self->distance > radius) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane2) > radius) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane3) > radius) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane0) > radius) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane1) > radius) {
        return 0;
    }
    if (*nearest > depth) {
        *nearest = depth;
        return 1;
    }
    return 0;
}

// The same for a point.
// @fn 0x004D41B0 eax(ecx,s0,s1)
extern "C" int32_t ViewFrustum_t_ContainsPoint_004D41B0(ViewFrustum_t* self, const Vec3* point, float* nearest)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, point, Row(self->matrix, 3));
    float depth = Vec3_Dot_0060D8E0(&offset, Row(self->matrix, 2));
    if (depth >= 0.0f && (double)depth - self->distance > 0.0) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane2) >= 0.0f) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane3) >= 0.0f) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane0) >= 0.0f) {
        return 0;
    }
    if (Vec3_Dot_0060D8E0(&offset, &self->plane1) >= 0.0f) {
        return 0;
    }
    if (*nearest > depth) {
        *nearest = depth;
        return 1;
    }
    return 0;
}

// Tests a sphere against the camera's planes: 0 outside, 1 inside, 2 cut by a plane.
// @fn 0x005B7730 eax(s0)
extern "C" int32_t TestSphereFrustumPlanes_005B7730(const BoundingSphere* sphere)
{
    int32_t result = 1;
    Vec4 centre = sphere->centre;
    float radius = sphere->radius;
    for (int32_t i = 0; i < kNumFrustumPlanes; i++) {
        const Vec4* plane = &g_FrustumPlanes_0077E718[i];
        float distance = (float)((double)plane->x * centre.x + (double)plane->y * centre.y + (double)plane->z * centre.z);
        distance = (float)((double)distance + plane->w);
        if ((float)((double)distance + radius) < 0.0f) {
            return 0;
        }
        if (distance <= radius) {
            result = 2;
        }
    }
    return result;
}

// @fn 0x005B8000 eax(ecx)
extern "C" Camera_t* Camera_t_Ctor_005B8000(Camera_t* self)
{
    Matrix* view = &self->viewMatrix;
    Matrix* second = &AT(Matrix, self, 0x40);
    *view = Matrix{};
    view->m[3][3] = 1.0f;
    *second = Matrix{};
    second->m[3][3] = 1.0f;
    self->viewWindow.x = 0.0f;
    self->viewWindow.y = 0.0f;
    AT(float, self, 0xE8) = 0.0f;
    AT(float, self, 0xEC) = 0.0f;
    self->nearClip = 0.0f;
    self->farClip = 0.0f;
    self->frame = nullptr;
    AT(float, self, 0xF8) = 0.0f;
    AT(int32_t, self, 0x10C) = 0;
    AT(float, self, 0xFC) = 0.0f;
    AT(float, self, 0x104) = 1.0f;
    AT(float, self, 0x108) = 0.0f;
    Matrix_SetIdentity_0057E390(view);
    Matrix_SetIdentity_0057E390(second);
    return self;
}

// ---------------------------------------------------------------------------------------------
// Light entities
// ---------------------------------------------------------------------------------------------

// Places the light, hangs it on the model's HOTSPOT bone (or its root) and, for a spot light that has
// one, makes the visible cone.
// @fn 0x0052D650 void(ecx,s0)
extern "C" void CEntityLight_Spawn_0052D650(CEntityLight* self, const Matrix* matrix)
{
    CEntity_PlaceInWorld_004E8350(self, matrix);
    Frame_t* hotspot = FindFrame_005BB600((Clump_t*)self->clump, "HOTSPOT");
    if (hotspot != nullptr) {
        UpdateFrame(hotspot);
        *(Vec4*)self->position = *Row(&hotspot->world, 3);
        if (LightOf(self) != nullptr) {
            g_LightsChanged_00788BE0 = 1;
            LightOf(self)->frame = hotspot;
        }
    } else {
        *(Vec4*)self->position = *Row(&RootFrame(self)->local, 3);
        if (LightOf(self) != nullptr) {
            Frame_t* root = RootFrame(self);
            g_LightsChanged_00788BE0 = 1;
            LightOf(self)->frame = root;
        }
    }

    self->visible = true;
    if (self->onByDefault) {
        if (!self->isRealLight) {
            return;
        }
        CEntityLight_TurnOn_0052D410(self);
    }
    if (!self->isRealLight || !self->hasSearchlightCone) {
        return;
    }
    int32_t type = LightOf(self)->type;
    if (type != kLight_Spot && type != kLight_Spot2) {
        return;
    }
    if (self->coneEffect != nullptr) {
        return;
    }

    LightCone_t* cone = (LightCone_t*)Mem_Alloc_00580ED0(sizeof(LightCone_t));
    if (cone != nullptr) {
        Frame_t* frame = hotspot != nullptr ? hotspot : RootFrame(self);
        cone = LightCone_t_LightCone_t_005FC110(cone, self, GetSyncedMatrix_0044FB40(frame), "entity", 1.0f, 45.0f,
                                                nullptr);
    }
    self->coneEffect = cone;
    cone->enabled = self->isOn;  // crashes if there was no memory, as in the original
}

// Replaces the light by a new one of the given type (0 to 4); any other type only removes it and
// leaves the pointer to the freed light behind.
// @fn 0x0052D810 void(ecx,s0)
extern "C" void CEntityLight_SetLightType_0052D810(CEntityLight* self, int32_t type)
{
    if (LightOf(self) != nullptr) {
        World_t* world = LightOf(self)->world;
        if (world != nullptr) {
            World_t_RemoveLight_005CF530(world, LightOf(self));
        }
        Light_t* light = LightOf(self);
        Frame_t* frame = light->frame;
        if (frame != nullptr) {
            g_LightsChanged_00788BE0 = 1;
            light->frame = nullptr;
            Frame_t_Destruct_005C0750(frame);
            FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
        }
        Mem_Free_00580EF0(LightOf(self));
    }

    if ((uint32_t)type >= (uint32_t)kNumLightTypes) {
        return;
    }
    Light_t* light = (Light_t*)Mem_Alloc_00580ED0(sizeof(Light_t));
    if (light != nullptr) {
        light = Light_t_Construct_005C0C60(light, (word_t)type);
    }
    self->light = light;
}

// Follows the entity the light is attached to; on a weapon it takes the weapon's own matrix.
// @fn 0x0052E110 void(ecx)
extern "C" void CEntityLight_Update_0052E110(CEntityLight* self)
{
    if (self->parent != nullptr) {
        Frame_t* parentFrame = RootFrame(self->parent);
        UpdateFrame(parentFrame);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, Row(&parentFrame->world, 3), self->parentOffset);
        CallThis<void>(VFUNC(self, 0x3C), self, &position, (int32_t)1);  // SetPosition

        Matrix* local = &RootFrame(self)->local;
        CEntity* parent = (CEntity*)self->parent;
        CWeapon* weapon = nullptr;
        if ((parent->classFlags & kClass_Weapon) == kClass_Weapon) {
            weapon = (CWeapon*)((CWeaponCollectable*)parent)->primaryShot;
        }
        if (weapon != nullptr) {
            Matrix_t_operatorAssign_004ADEE0(local, weapon->matrix);
        } else {
            parentFrame = RootFrame(parent);
            UpdateFrame(parentFrame);
            Matrix_t_operatorAssign_004ADEE0(local, &parentFrame->world);
        }
    }
    CEntity_Update_004E8890(self);
}

// Attaches the light to another entity, keeping the distance they have now. If that one is in the list
// of moving entities (or in none) the light goes there too.
// @fn 0x0052E210 void(ecx,s0)
extern "C" void CEntityLight_AttachTo_0052E210(CEntityLight* self, CEntity* parent)
{
    if (parent == nullptr) {
        return;
    }
    self->parent = parent;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, Row(&RootFrame(self)->local, 3), Row(&RootFrame(parent)->local, 3));
    *(Vec4*)self->parentOffset = offset;

    PtrListNode_t* parentNode = (PtrListNode_t*)((CEntity*)self->parent)->listNode;
    if (parentNode != nullptr && !PtrList_t_Contains_0052D620(&g_DynamicEntities_00757624, parentNode)) {
        return;
    }
    PtrListNode_t* node = (PtrListNode_t*)self->listNode;
    if (!PtrList_t_Contains_0052D620(&g_StaticEntities_007575EC, node)) {
        return;
    }
    PtrList_t_MoveNodeTo_0052D590(&g_StaticEntities_007575EC, node, &g_DynamicEntities_00757624);
    self->flags &= ~kEntityFlag_MeshCollision;
    if (self->collisionObject != nullptr) {
        ((CColData*)self->collisionObject)->useBoxTest = 0;
    }
    self->flags |= kEntityFlag_Moving;
}

// Is the point in front of the light and inside its cone? The cone is a little wider close to the light.
// @fn 0x0052E530 al(ecx,s0)
extern "C" bool CEntityLight_IsPointInCone_0052E530(CEntityLight* self, const void* point)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, point, self->position);
    float distanceSquared = Vec3_LengthSquared_0060DA30(&offset);

    Light_t* light = LightOf(self);
    float angle = light != nullptr ? light->coneAngle : 0.0f;
    float cosAngle = (float)cos(angle);
    float along = Vec3_Dot_0060D8E0(&offset, Row(&light->frame->local, 2));  // the light is not checked here
    float limit = (float)((double)along * along + 5.0);
    float cosSquared = (float)((double)cosAngle * cosAngle);
    return (double)cosSquared * distanceSquared <= limit && along > 0.0f;
}

// EntityList_t_First, which the compiler inlined for the list of graph nodes.
static inline GraphNode_t* FirstNode(EntityList_t* nodes)
{
    CEntity** begin = nodes->begin;
    if (begin > nodes->end) {
        _invalid_parameter_noinfo_00618954();
    }
    CEntity** end = nodes->end;
    nodes->iterPos = begin;
    nodes->iterOwner = nodes;
    if (nodes->begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    if (nodes->iterOwner == nullptr || nodes->iterOwner != nodes) {
        _invalid_parameter_noinfo_00618954();
    }
    if (nodes->iterPos == end) {
        return nullptr;
    }
    if (nodes->iterOwner == nullptr) {
        _invalid_parameter_noinfo_00618954();
    }
    if (nodes->iterPos >= ((EntityList_t*)nodes->iterOwner)->end) {
        _invalid_parameter_noinfo_00618954();
    }
    return (GraphNode_t*)*nodes->iterPos;
}

static inline void ClearList(LinkedList_t* list)
{
    list->iter = list->head;
    while (list->head != nullptr) {
        LinkedList_t_Remove_004EBA80(list, list->head);
    }
    list->count = 0;
    list->head = nullptr;
    list->tail = nullptr;
    list->iter = nullptr;
}

static inline bool IsSpotLight(CEntityLight* self)
{
    return CEntityLight_GetLightType_0052D060(self) == kLight_Spot || CEntityLight_GetLightType_0052D060(self) == kLight_Spot2;
}

// Collects the path graph nodes the light shines on (not hunters, whatever the name says). The nodes
// it had before go back to their default light.
// @fn 0x0052E6E0 void(ecx)
extern "C" void CEntityLight_BuildAffectedHunters_0052E6E0(CEntityLight* self)
{
    EntityList_t nodes;  // holds GraphNode_t pointers
    nodes.begin = nullptr;
    nodes.end = nullptr;
    nodes.capacityEnd = nullptr;
    nodes.iterOwner = nullptr;
    nodes.iterPos = nullptr;

    if (self->hasSearchlightCone) {
        LightCone_t* cone = (LightCone_t*)self->coneEffect;
        Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&centre, cone->position, cone->direction);
        cone = (LightCone_t*)self->coneEffect;
        Graph_GetNodesInRadius_0041BAC0(&nodes, &centre, AT(float, cone, 0x54));
    } else {
        float radius = (float)(LightOf(self)->radius * 0.800000011920929);
        Graph_GetNodesInRadius_0041BAC0(&nodes, self->position, radius);
    }

    LinkedList_t* affected = (LinkedList_t*)self->affectedHunters;
    for (LinkedListNode_t* item = affected->head; item != nullptr; item = item->next) {
        if (item->data != nullptr) {
            Graph_ResetNodeLight_00418060((GraphNode_t*)item->data);
        }
    }
    ClearList(affected);

    for (GraphNode_t* node = FirstNode(&nodes); node != nullptr;
         node = (GraphNode_t*)EntityList_t_Next_007D8A30(&nodes)) {
        if (IsSpotLight(self) && !self->hasSearchlightCone && !CEntityLight_IsPointInCone_0052E530(self, node)) {
            continue;
        }
        if (PtrList_t_PushFront_00556F10((PtrList_t*)affected, node) == nullptr) {
            break;
        }
    }

    self->affectedValid = 1;
    if (nodes.begin != nullptr) {
        Mem_Free_00580EF0(nodes.begin);
    }
}

// @fn 0x0052E960 void(ecx)
extern "C" void CEntityLight_Dtor_0052E960(CEntityLight* self)
{
    self->vtable = (void**)vt_CEntityLight_00661174;
    if (LightOf(self) != nullptr) {
        LightOf(self)->flags = 0;
        CEntityLight_AddToChangedList_0052D570(self);
        CEntityLight_BuildAffectedHunters_0052E6E0(self);
        UpdateHuntersInChangedLights_0052E8D0();

        for (uint32_t i = 0; i < g_NumNearLights_0075915C; i++) {
            if (g_NearLights_00759108[i] == self) {
                g_NumNearLights_0075915C--;
                g_NearLights_00759108[i] = g_NearLights_00759108[g_NumNearLights_0075915C];
                break;
            }
        }

        World_t* world = LightOf(self)->world;
        if (world != nullptr) {
            World_t_RemoveLight_005CF530(world, LightOf(self));
        }
        g_LightsChanged_00788BE0 = 1;
        LightOf(self)->frame = nullptr;
        Mem_Free_00580EF0(LightOf(self));
    }

    LightCone_t* cone = (LightCone_t*)self->coneEffect;
    if (cone != nullptr) {
        LightCone_t_Dtor_005FC3A0(cone);
        Mem_Free_00580EF0(cone);
    }
    ClearList((LinkedList_t*)self->affectedHunters);
    CEntity_Destructor_004E79A0(self);
}

// ---------------------------------------------------------------------------------------------
// Weapon icons
// ---------------------------------------------------------------------------------------------

// The HUD picture for a collectable type; types without one of their own get the first picture.
// @fn 0x00569130 eax(ecx,s0)
extern "C" Texture_t* TextureManager_t_GetWeaponIcon_00569130(TextureManager_t* self, int32_t itemType)
{
    Texture_t** icons = &AT(Texture_t*, self, 0x3D0);
    switch (itemType) {
    case 0x06: return icons[1];  // torch
    case 0x10: return icons[2];  // fists
    case 0x12: return icons[3];  // knife
    case 0x13: return icons[4];  // glass shard
    case 0x16: return icons[5];  // bottle
    case 0x18: return icons[7];  // meat cleaver
    case 0x1A: return icons[8];  // crowbar
    case 0x1B: return icons[9];  // sickle
    case 0x1C: return icons[10];  // nightstick
    case 0x1E: return icons[12];  // axe
    case 0x1F: return icons[13];  // ice pick
    case 0x20: return icons[14];  // machete
    case 0x21: return icons[15];  // blackjack
    case 0x22: return icons[16];  // pliers
    case 0x23: return icons[18];  // metal baseball bat
    case 0x24: return icons[20];  // wooden baseball bat
    case 0x25: return icons[21];  // fire axe
    case 0x27: return icons[22];  // spiked bat
    case 0x28: return icons[23];  // revolver
    case 0x29: return icons[24];  // glock
    case 0x2C: return icons[25];  // uzi
    case 0x2D: return icons[26];  // uzi with torch
    case 0x2E: return icons[27];  // shotgun
    case 0x2F: return icons[28];  // shotgun with torch
    case 0x30: return icons[29];  // desert eagle
    case 0x31: return icons[30];  // colt
    case 0x32:
    case 0x5F: return icons[31];  // sniper rifle, silenced sniper rifle
    case 0x33: return icons[32];  // tranquiliser rifle
    case 0x34: return icons[33];  // sawn-off shotgun
    case 0x3A: return icons[34];  // brick
    case 0x3C: return icons[35];  // plastic bag
    case 0x5A:
    case 0x6E: return icons[37];  // chainsaw
    case 0x5B: return icons[38];  // nailgun
    case 0x5C: return icons[39];  // wire
    case 0x5D: return icons[40];  // can
    case 0x5E:
    case 0x62: return icons[41];  // spike
    case 0x60: return icons[43];  // pig shard
    case 0x61: return icons[44];  // pig wire
    case 0x63: return icons[17];
    case 0x67: return icons[36];  // head
    case 0x71: return icons[45];  // syringe
    case 0x72: return icons[19];  // shovel
    case 0x73: return icons[46];  // sledgehammer
    case 0x74: return icons[47];  // stun prod
    case 0x75: return icons[48];  // pen
    case 0x76: return icons[49];  // acid bottle
    case 0x79: return icons[50];  // cutthroat razor
    case 0x7A: return icons[51];  // blowtorch
    case 0x7B: return icons[52];  // mace
    case 0x7C: return icons[53];  // hedge trimmer
    case 0x7D: return icons[54];  // metal hook
    case 0x7E: return icons[55];  // circular saw
    case 0x7F: return icons[61];  // flare gun
    case 0x81: return icons[58];  // noose
    case 0x82: return icons[59];  // camera
    case 0x83: return icons[62];  // crossbow
    case 0x86: return icons[63];  // newspaper
    case 0x87: return icons[64];  // milk bottle
    case 0x88: return icons[65];  // dildo
    case 0x89: return icons[66];  // katana
    case 0x8A: return icons[67];  // hacksaw
    case 0x8B: return icons[68];  // golf ball
    case 0x8C: return icons[56];  // cash bundle
    case 0x8D: return icons[60];  // porn
    case 0x8E: return icons[57];  // matchbook
    default: return icons[0];
    }
}

// ---------------------------------------------------------------------------------------------
// Entity fading
// ---------------------------------------------------------------------------------------------

// Moves alpha towards its target. The fade is only marked as over when the entity is fully visible.
// @fn 0x00584080 void(ecx)
extern "C" void EntityFadeController_Update_00584080(neo_EntityFadeController* self)
{
    if (!self->isFading || self->targetAlpha == self->alpha) {
        return;
    }
    if (self->targetAlpha > self->alpha) {
        float step = 0.0f;
        if (self->duration != 0.0f) {
            step = (float)((double)GetFrameDelta_004892F0() / self->duration);
        }
        self->alpha = (float)((double)self->delta * step + self->alpha);
        if (!(self->targetAlpha <= self->alpha)) {
            return;
        }
    } else {
        double step = 0.0;
        if (self->duration != 0.0f) {
            step = (double)GetFrameDelta_004892F0() / self->duration;
        }
        self->alpha = (float)(step * self->delta + self->alpha);
        if (!(self->targetAlpha >= self->alpha)) {
            return;
        }
    }
    self->alpha = self->targetAlpha;
    if (self->alpha == 1.0f) {
        self->isFading = false;
    }
}

// ---------------------------------------------------------------------------------------------
// Character shadows
// ---------------------------------------------------------------------------------------------

// Callback for the triangles near a ped: keeps those that can show its shadow. Returns false when the
// table is full, which ends the search (?).
// @fn 0x00509060 al(s0,s1)
extern "C" bool GatherShadowTriangle_00509060(void* context, const TriangleHit* hit)
{
    (void)context;
    if (hit->material != nullptr && *hit->material == kMaterial_NoShadow) {
        return true;
    }
    if (g_ShadowTriangles_00758690 == nullptr) {
        ShadowTriangles* created = (ShadowTriangles*)Mem_Alloc_00580ED0(sizeof(ShadowTriangles));
        if (created != nullptr) {
            created = Vec4Table_F620_Construct_004B08C0(created);
        }
        g_ShadowTriangles_00758690 = created;
    }

    ShadowTriangles* table = g_ShadowTriangles_00758690;
    int32_t index = table->numTriangles;
    if (index >= kMaxShadowTriangles) {
        return false;
    }
    Vec4* vertices = &table->vertices[table->numVertices];
    const TriangleInfo* triangle = hit->triangle;
    vertices[0] = *triangle->vertices[0];
    vertices[1] = *triangle->vertices[1];
    vertices[2] = *triangle->vertices[2];
    table->planes[index] = triangle->plane;
    table->materials[index] = *hit->material;  // no check for null this time
    table->worlds[index] = hit->world;
    table->numVertices += 3;
    table->numTriangles++;
    return true;
}

// Can the triangle receive the shadow? Not if it lies wholly above the caster, or wholly within the
// range of the light (?).
// @fn 0x005BCC80 al(ecx,s0,s1,s2)
extern "C" bool ShadowVolume_t_IsTriangleInRange_005BCC80(ShadowVolume_t* self, const Vec4* a, const Vec4* b,
                                                         const Vec4* c)
{
    const CEntity* entity = (const CEntity*)self->entity;
    float top = (float)((double)entity->boundCentre.y + ((const CTypeData*)entity->typeData)->boundHalfExtents.y);
    if (a->y > top && b->y > top && c->y > top) {
        return false;
    }
    if (self->light == nullptr) {
        return true;
    }

    Vec4 fromA = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromA, ((const CEntityLight*)self->light)->position, a);
    Vec4 fromB = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromB, ((const CEntityLight*)self->light)->position, b);
    Vec4 fromC = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromC, ((const CEntityLight*)self->light)->position, c);

    const float& rangeSquared = AT(float, self, 0xC);
    return !(Vec3_LengthSquared_0060DA30(&fromA) < rangeSquared
             && Vec3_LengthSquared_0060DA30(&fromB) < rangeSquared
             && Vec3_LengthSquared_0060DA30(&fromC) < rangeSquared);
}

static inline void RenderClumpDepth(void* clump)
{
    Clump_t_ForAllAtomics_005BBC40((Clump_t*)clump, (void*)&ShadowVolume_t_RenderAtomicDepthCB_005BC970, nullptr);
}

// Draws the caster into the shadow's depth texture: the entity itself and, for a ped close enough to
// the camera, the weapon in hand, a carried body, the things worn and the head.
// @fn 0x005BDE70 void(ecx)
extern "C" void ShadowVolume_t_RenderCasterDepth_005BDE70(ShadowVolume_t* self)
{
    Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCamera, Row(&RootFrame(self->entity)->local, 3),
                      Row(&((Frame_t*)g_Camera_00789488->frame)->local, 3));
    float distanceSquared = Vec3_LengthSquared_0060DA30(&toCamera);
    g_ShadowDepthDrawn_007881F0 = true;
    RenderClumpDepth(((CEntity*)self->entity)->clump);

    if (distanceSquared < 64.0f) {
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F((CCharacter*)self->entity);
        if (item != nullptr) {
            CEntity* shown = item;
            if (((CEntity*)self->entity)->classFlags == kClass_Player
                && CCollectable_GetType_00526960(item) != kItem_Fists
                && g_ActiveCheats_0076BE40 == kCheat_ComicalWeapons
                && ((CPlayer*)self->entity)->bouquetReady) {
                Bouquet_t* bouquet = (Bouquet_t*)((CPlayer*)self->entity)->bouquetItems;
                shown = (CEntity*)Bouquet_t_GetItemForEntity_00596C10(bouquet, item);
            }
            RenderClumpDepth(shown->clump);
        }
    }

    CEntity* entity = (CEntity*)self->entity;
    if ((entity->classFlags & kClass_Ped) != kClass_Ped) {
        return;
    }

    if ((entity->classFlags & kClass_Player) == kClass_Player) {
        CEntity* carried = (CEntity*)((CPlayer*)entity)->carriedEntity;
        if (((CPed*)entity)->pedState == kPedState_CarryingBody && carried != nullptr) {
            RenderClumpDepth(carried->clump);
            CEntity* head = (CEntity*)((CPed*)carried)->head;
            if (head != nullptr) {
                RenderClumpDepth(head->clump);
            }
        } else if (carried != nullptr) {
            RenderClumpDepth(carried->clump);
        }
    }

    if (distanceSquared < 36.0f) {
        CCharacter* character = (CCharacter*)self->entity;
        if (character->inventory != nullptr) {
            for (uint32_t slot = 0; slot < ((CInventory*)character->inventory)->numSlots; slot++) {
                if (slot == 5) {
                    continue;
                }
                CCollectable* item = (CCollectable*)((CInventory*)character->inventory)->slots[slot];
                if (item != nullptr && item != CCharacter_GetCurrentInventoryItem_00421A6F(character)) {
                    RenderClumpDepth(item->altClump != nullptr ? item->altClump : item->clump);
                }
            }
        }
    }

    if (distanceSquared < 100.0f && !self->isFromAbove) {
        CEntity* head = (CEntity*)((CPed*)self->entity)->head;
        if (head != nullptr) {
            RenderClumpDepth(head->clump);
        }
    }
}

// Makes a light direction that points down less than 0.8 steeper, so that shadows do not get too long,
// and brings it back to unit length.
// @fn 0x005BE5A0 void(ecx,s0)
extern "C" void EntityShadowManager_ClampLightDirection_005BE5A0(EntityShadowManager* self, Vec3* direction)
{
    (void)self;
    if (!(direction->y < 0.0f) || !(direction->y > -0.800000011920929)) {
        return;
    }
    direction->y = -0.8f;

    // What is left for x and z is 1 - 0.8 * 0.8, shared out in their old proportion.
    const double horizontalSquared = 0.35999995470046997;
    if (direction->z != 0.0f) {
        float ratio = (float)((double)direction->x / direction->z);
        bool negative = direction->z < 0.0f;
        float length = (float)sqrt((float)(horizontalSquared / ((double)ratio * ratio + 1.0)));
        direction->z = negative ? -length : length;
        direction->x = (float)((double)direction->z * ratio);
    } else {
        float ratio = (float)((double)direction->z / direction->x);
        bool negative = direction->x < 0.0f;
        float length = (float)sqrt((float)(horizontalSquared / ((double)ratio * ratio + 1.0)));
        direction->x = negative ? -length : length;
        direction->z = (float)((double)direction->x * ratio);
    }

    if (!Vec3IsZero_0041A300(direction)) {
        Vec3_Scale_0060D860(direction, direction, (float)(1.0 / Vec3_Length_0060DA40(direction)));
    }
}

// Sorts the casters, nearest to the camera first, and when lights cast shadows drops those too far away.
// @fn 0x005BF430 void(ecx)
extern "C" void EntityShadowManager_SortCastersByDistance_005BF430(EntityShadowManager* self)
{
    const Vec4* cameraPosition = Row(&((Frame_t*)g_Camera_00789488->frame)->local, 3);
    float distancesSquared[kMaxCasters];
    for (int32_t i = 0; i < self->numCasters; i++) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, cameraPosition, Row(&RootFrame(self->casters[i])->local, 3));
        distancesSquared[i] = Vec3_LengthSquared_0060DA30(&offset);
    }

    int32_t numSwaps;
    do {
        numSwaps = 0;
        for (int32_t i = 0; i < self->numCasters - 1; i++) {
            if (distancesSquared[i] > distancesSquared[i + 1]) {
                float distance = distancesSquared[i];
                void* caster = self->casters[i];
                self->casters[i] = self->casters[i + 1];
                distancesSquared[i] = distancesSquared[i + 1];
                self->casters[i + 1] = caster;
                distancesSquared[i + 1] = distance;
                numSwaps++;
            }
        }
    } while (numSwaps != 0);

    if (self->lightsEnabled != 0) {
        int32_t numNear = 0;
        while (numNear < self->numCasters && !(distancesSquared[numNear] > g_ShadowFadeEndASq_0078820C)) {
            numNear++;
        }
        self->numCasters = numNear;
    }
}

// Collects the lights within 60 units of the camera that cast character shadows. Done again only when
// the camera has moved more than 10 units or an update is forced; returns whether it was done.
// @fn 0x005C03E0 al(ecx)
extern "C" bool EntityShadowManager_CollectLights_005C03E0(EntityShadowManager* self)
{
    if (self->lightsEnabled == 0) {
        return false;
    }
    const Vec4* cameraPosition = Row(&((Frame_t*)g_Camera_00789488->frame)->local, 3);
    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, cameraPosition, self->lastCameraPosition);
    if (!self->forceLightUpdate && !(Vec3_LengthSquared_0060DA30(&moved) > 100.0f)) {
        return false;
    }
    self->forceLightUpdate = false;
    *(Vec4*)self->lastCameraPosition = *cameraPosition;
    self->numLights = 0;

    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, cameraPosition, 60.0f);
    EntityList_t found;
    found.begin = nullptr;
    found.end = nullptr;
    found.capacityEnd = nullptr;
    found.iterOwner = nullptr;
    found.iterPos = nullptr;
    EntityList_t_CollectInSphereFiltered_004E7E50(&found, &sphere, (void*)&CEntity_IsEntityLight_004E19C0);

    for (CEntity* entity = EntityList_t_First_007D8970(&found); entity != nullptr;
         entity = EntityList_t_Next_007D8A30(&found)) {
        CEntityLight* light = (CEntityLight*)entity;
        if ((entity->classFlags & kClass_Light) == kClass_Light && light->createsCharacterShadows
            && !(entity->flags & kEntityFlag_Removed) && light->light != nullptr
            && !EntityShadowManager_HasLight_005BE120(self, light)) {
            self->lights[self->numLights] = light;
            self->numLights++;
        }
        if (self->numLights == kMaxShadowLights) {
            break;
        }
    }
    if (found.begin != nullptr) {
        Mem_Free_00580EF0(found.begin);
    }
    return true;
}
