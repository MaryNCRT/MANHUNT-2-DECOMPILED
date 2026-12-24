// The render library's BSP world: loading and drawing it, its light lists, which entities can be
// seen through its portals, and the triangle queries of its sectors.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ChunkHeader_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/VisiblePortal_t.h"
#include "mh2/classes/WorldAreaNode_t.h"
#include "mh2/classes/WorldSector_t.h"
#include "mh2/classes/World_t.h"

// ---- Types ------------------------------------------------------------------------------------

// MSVC 2005 std::vector and its checked iterator.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};
template <class T> struct StdVectorIterator {
    void* container;
    T* position;
};

// Node of a sector's collision tree. Nodes are addressed in units of 0x10 bytes.
struct SectorTreeNode {
    uint16_t left;
    uint16_t right;
    float leftMax;   // the left side ends here on the axis
    float rightMin;  // the right side starts here
    int32_t axis;    // 0 to 2, negative for a leaf
};
MH2_SIZE(SectorTreeNode, 0x10);

// A leaf is twice as long: a box, with other data in the fourth word of both corners.
struct SectorTreeLeaf {
    Vec3 boxMin;
    int32_t axis;  // negative
    Vec3 boxMax;
    uint16_t firstTriangle;
    uint16_t numTriangles;
};
MH2_SIZE(SectorTreeLeaf, 0x20);

// Describes a resource file to its loader.
struct ResourceLoader {
    uint32_t magic;
    int32_t version;
    void* data;
};

enum { kNodeTypeArea = 0x29A };  // a world whose root node has this type is split into areas
enum { kMaxAreas = 32 };
enum { kMaxPortals = 16 };
enum { kTreeStackSize = 32 };
enum { kWorldMagic = 0x57524C44 };  // 'WRLD'
enum { kClassPed = 7 };             // bits of CEntity::classFlags
enum { kEntityStaysInSector = 0x800 };
enum { kBoneHead = 1000 };
enum { kLightAffectsMap = 2 };  // bit of Light_t::flags

enum {
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_Lighting = 31,
    kState_CullMode = 41,
};

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern GameApp* g_GameApp_0079E700;
extern const char* g_LevelsPath_007595E4;
extern const char* g_LevelName_007895E4;
extern LevelSettings_t g_LevelSettings_00789510;
extern TextureDictionary_t* g_SharedTexDictionary_0078B2B0;
extern uint32_t g_VisibleAreaMasks_0078B220[kMaxAreas];  // per area, one bit for every area seen from it
extern int32_t g_CameraArea_0078B2A8;                    // area the camera is in, 0 if none
extern uint16_t g_NumVisiblePortals_0078B2AC;
extern VisiblePortal_t g_VisiblePortals_0078C740[kMaxPortals];
extern StdVector<Light_t*> g_StaticLights_0078C71C;
extern StdVector<Light_t*> g_DynamicLights_0078C72C;
extern int32_t g_LightsChanged_00788BE0;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;

// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
StdVectorIterator<Light_t*>* VectorEraseRange_005C2470(StdVector<Light_t*>* self, StdVectorIterator<Light_t*>* result,
    void* firstContainer, Light_t** first, void* lastContainer, Light_t** last);

// Tests a box given by half extents, centre and orientation against the frustum's four planes, starting
// with plane *firstPlane. Returns 0 and stores the plane if the box is outside one of them.
// @abi 0x0041CAB1 eax(ecx,s0,s1,s2,s3)
int32_t ViewFrustum_t_DrawPlaneQuad_0041CAB1(ViewFrustum_t* self, const Vec3* halfExtents, const Vec3* centre,
    const Matrix* matrix, int32_t* firstPlane);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004E7940 eax(ecx,s0)
void* CEntity_LeaveSector_004E7940(CEntity* self, int32_t removeFromGrid);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x005CA4C0 void(s0)
void TextureDictionary_t_SetCurrent_005CA4C0(TextureDictionary_t* dictionary);
// @abi 0x0053CB60 eax(s0,s1,s2)
void* LoadFileWithHeader_0053CB60(const char* fileName, ChunkHeader_t* header, void* allocator);
// @abi 0x00401140 void(s0,s1)
void ChunkHeader_t_ResolveChunk_00401140(ChunkHeader_t* header, void* data);
// Returns the root object of a resolved chunk.
// @abi 0x00401200 eax(s0,s1)
void* Sub_00401200(ChunkHeader_t* header, void* data);

// @abi 0x0060BFC0 eax(s0,s1)
word_t SetRenderState_0060BFC0(word_t state, word_t value);
// @abi 0x005C7220 void(ecx)
void LevelSettings_t_ApplyFogAndClip_005C7220(LevelSettings_t* self);
// @abi 0x0060BDE0 eax()
void* GetViewMatrix_0060BDE0();
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
// Hands the shader the lights that shine strongest on a point; only those with a flag in lightMask.
// @abi 0x005C2280 void(s0,s1,s2,s3:b)
void Light_t_SetupLights_005C2280(StdVector<Light_t*>* lights, const Vec4* point, uint32_t lightMask, uint8_t alpha);

// @abi 0x005CD170 void(ecx)
void World_t_Instance_005CD170(World_t* self);
// @abi 0x005CD060 eax()
void* World_t_GetDynamicLightList_005CD060();
// @abi 0x005CF960 al(ecx,s0,s1)
bool World_t_ForAllVisibleSectors_005CF960(World_t* self, void* callback, void* data);
void World_t_RenderSectorCB_005CC320();

// @abi 0x005CC6E0 al(s0,s1)
bool LineIntersectsBox_005CC6E0(const void* line, const void* box);
// @abi 0x005CCDF0 al(s0,s1)
bool SphereIntersectsBox_005CCDF0(const void* sphere, const void* box);
}

// The first area of a world that is split into areas, otherwise null.
static WorldAreaNode_t* FirstArea(const World_t* world)
{
    WorldAreaNode_t* root = (WorldAreaNode_t*)world->rootNode;
    return root->type == kNodeTypeArea ? root : nullptr;
}

// Bit of an area in the visibility masks.
static uint32_t AreaBit(uint32_t areaId)
{
    return 1u << (areaId & 31);
}

// ---- Visibility -------------------------------------------------------------------------------

// Is the entity's box, or for a ped also the same box around its head, inside the portal's view?
static bool IsEntityInPortal(VisiblePortal_t* portal, CEntity* entity)
{
    ViewFrustum_t* frustum = &AT(ViewFrustum_t, portal, 0x48);
    int32_t plane = 0;
    Frame_t* clumpFrame = ((Clump_t*)entity->clump)->rootFrame;
    if (ViewFrustum_t_DrawPlaneQuad_0041CAB1(frustum, &((CTypeData*)entity->typeData)->boundHalfExtents,
            &entity->boundCentre, &clumpFrame->local, &plane)) {
        return true;
    }
    if ((entity->classFlags & kClassPed) != kClassPed) {
        return false;
    }
    Frame_t* head = (Frame_t*)CPed_GetBoneNode_004F7E00((CPed*)entity, kBoneHead);
    if (!head) {
        return false;
    }
    clumpFrame = ((Clump_t*)entity->clump)->rootFrame;
    if (head->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(head);
    }
    return ViewFrustum_t_DrawPlaneQuad_0041CAB1(frustum, &((CTypeData*)entity->typeData)->boundHalfExtents,
               (const Vec3*)head->world.m[3], &clumpFrame->local, &plane) != 0;
}

// Can an entity that is in the areas of areaMask be seen from the camera's area? True if the world has no
// areas, if the entity is in the camera's area, or if a visible area has no portal to test against.
// @fn 0x005CEC40 al(ecx,s0,s1)
extern "C" bool World_t_IsEntityVisible_005CEC40(World_t* self, uint32_t areaMask, CEntity* entity)
{
    if (!FirstArea(self) || g_CameraArea_0078B2A8 == 0) {
        return true;
    }
    int32_t cameraArea = g_CameraArea_0078B2A8;
    uint32_t visibleAreas = g_VisibleAreaMasks_0078B220[cameraArea] & areaMask;
    if (visibleAreas == 0) {
        return false;
    }
    if (areaMask & AreaBit(cameraArea)) {
        return true;
    }

    for (WorldAreaNode_t* area = FirstArea(self); area; area = area->next) {
        if (area->areaId != cameraArea) {
            continue;
        }
        for (int32_t toArea = 0; toArea < kMaxAreas; toArea++) {
            if (!(visibleAreas & AreaBit(toArea))) {
                continue;
            }
            bool foundPortal = false;
            for (int32_t i = 0; i < g_NumVisiblePortals_0078B2AC; i++) {
                VisiblePortal_t* portal = &g_VisiblePortals_0078C740[i];
                if (portal->fromArea == cameraArea && portal->toArea == toArea) {
                    foundPortal = true;
                    if (IsEntityInPortal(portal, entity)) {
                        return true;
                    }
                }
            }
            if (!foundPortal) {
                return true;
            }
        }
    }
    return false;
}

// ---- Loading ----------------------------------------------------------------------------------

// Loads scene number `scene` of the current level. Returns null if the file is missing.
// @fn 0x00422886 eax(s0)
extern "C" World_t* World_t_LoadWorldFile_00422886(int32_t scene)
{
    void* platform = g_GameApp_0079E700->platform;
    CallThis<void>(VFUNC(platform, 0x10), platform);  // resets the clock, as done around long loads

    if (g_SharedTexDictionary_0078B2B0) {
        TextureDictionary_t_SetCurrent_005CA4C0(g_SharedTexDictionary_0078B2B0);
    }

    char fileName[256];
    sprintf(fileName, "%s%s", g_LevelsPath_007595E4, "global/AllTextures/");  // overwritten at once
    sprintf(fileName, "levels/%s/scene%d_pc.bsp", g_LevelName_007895E4, scene);

    ChunkHeader_t header;
    void* data = LoadFileWithHeader_0053CB60(fileName, &header, nullptr);
    if (!data) {
        return nullptr;
    }
    // The original also fills in a small loader object and passes it in ecx; neither function reads it.
    ResourceLoader loader = {kWorldMagic, 1, data};
    ChunkHeader_t_ResolveChunk_00401140(&header, data);
    World_t* world = (World_t*)Sub_00401200(&header, data);
    loader.data = world;
    World_t_Instance_005CD170(world);
    return world;
}

// ---- Lights -----------------------------------------------------------------------------------

// Takes a light out of a list by moving the last one into its place. The checks are those of the
// checked iterators and of vector::operator[].
static void RemoveFromLightList(StdVector<Light_t*>* lights, Light_t* light)
{
    uint32_t index = 0;
    for (;; index++) {
        if (!lights->first || index >= (uint32_t)(lights->last - lights->first)) {
            return;
        }
        if (lights->first[index] == light) {
            break;
        }
    }

    Light_t** position = lights->last;
    if (lights->first > lights->last) {
        _invalid_parameter_noinfo_00618954();
    }
    if (position - 1 > lights->last || position - 1 < lights->first) {
        _invalid_parameter_noinfo_00618954();
    }
    position--;
    if (position >= lights->last) {
        _invalid_parameter_noinfo_00618954();
    }
    if (!lights->first || index >= (uint32_t)(lights->last - lights->first)) {
        _invalid_parameter_noinfo_00618954();
    }
    lights->first[index] = *position;
    if (lights->first && lights->last - lights->first != 0) {
        lights->last--;
    }
}

// Removes a light from the world, whichever list it is in.
// @fn 0x005CF530 void(ecx,s0)
extern "C" void World_t_RemoveLight_005CF530(World_t* /*self*/, Light_t* light)
{
    g_LightsChanged_00788BE0 = 1;
    light->world = nullptr;
    RemoveFromLightList(&g_StaticLights_0078C71C, light);
    RemoveFromLightList(&g_DynamicLights_0078C72C, light);
}

// Takes every entity of a list that has a world out of its sector, except those that stay.
// The walk uses the list's own cursor, so removing entities is safe.
static void LeaveSectors(PtrList_t* list)
{
    list->cursor = list->head;
    while (list->cursor) {
        CEntity* entity = (CEntity*)list->cursor->data;
        list->cursor = list->cursor->next;
        if (!entity) {
            break;
        }
        if (!(entity->flags & kEntityStaysInSector) && ((Clump_t*)entity->clump)->world) {
            CEntity_LeaveSector_004E7940(entity, 1);
        }
    }
}

// lights.erase(lights.begin(), lights.end())
static void ClearLightList(StdVector<Light_t*>* lights)
{
    Light_t** last = lights->last;
    if (lights->first > lights->last) {
        _invalid_parameter_noinfo_00618954();
    }
    Light_t** first = lights->first;
    if (first > lights->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<Light_t*> next;
    VectorEraseRange_005C2470(lights, &next, lights, first, lights, last);
}

// Takes the entities out of the world's sectors and empties both light lists.
// @fn 0x005CF6E0 void()
extern "C" void World_t_ClearLightLists_005CF6E0()
{
    LeaveSectors(&g_DynamicEntities_00757624);
    LeaveSectors(&g_StaticEntities_007575EC);
    ClearLightList(&g_DynamicLights_0078C72C);
    ClearLightList(&g_StaticLights_0078C71C);
}

// ---- Drawing ----------------------------------------------------------------------------------

// Draws the visible sectors. The dynamic lights are chosen by how strongly they shine on one point, which is
// the translation row of the view matrix. That is not the camera's position (the inverse has it); kept as is.
// @fn 0x005CF9B0 void(ecx,s0)
extern "C" void World_t_Render_005CF9B0(World_t* self, int32_t /*unused*/)
{
    SetRenderState_0060BFC0(kState_SourceBlend, 5);
    SetRenderState_0060BFC0(kState_DestBlend, 6);
    SetRenderState_0060BFC0(kState_CullMode, 2);
    LevelSettings_t_ApplyFogAndClip_005C7220(&g_LevelSettings_00789510);

    const Matrix* view = (const Matrix*)GetViewMatrix_0060BDE0();
    Vec4 lightingPoint = {view->m[3][0], view->m[3][1], view->m[3][2], 0.0f};
    Light_t_SetupLights_005C2280((StdVector<Light_t*>*)World_t_GetDynamicLightList_005CD060(), &lightingPoint, kLightAffectsMap, 0xFF);
    SetRenderState_0060BFC0(kState_Lighting, 1);

    Matrix identity = {};
    identity.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&identity);
    SetWorldMatrix_0041D879(&identity, 0);
    World_t_ForAllVisibleSectors_005CF960(self, (void*)&World_t_RenderSectorCB_005CC320, self);
}

// ---- Sector triangles -------------------------------------------------------------------------

// Average of one 8-bit channel of three colours, as 0 to 1.
static float AverageChannel(uint32_t a, uint32_t b, uint32_t c, int32_t shift)
{
    int32_t sum = (int32_t)(((c >> shift) & 0xFF) + ((b >> shift) & 0xFF) + ((a >> shift) & 0xFF));
    return (float)((sum / 3.0) * 0.00390625);
}

// The average prelit colour of a triangle's corners; the lowest byte comes first. Returns `colour`.
// @fn 0x005CFAE0 eax(ecx,s0,s1)
extern "C" Vec4* WorldSector_t_GetTriangleColour_005CFAE0(WorldSector_t* self, Vec4* colour, int32_t triangle)
{
    const uint16_t* corners = self->triangles + triangle * 4;
    uint32_t a = self->prelitColours[corners[0]];
    uint32_t b = self->prelitColours[corners[1]];
    uint32_t c = self->prelitColours[corners[2]];
    colour->x = AverageChannel(a, b, c, 0);
    colour->y = AverageChannel(a, b, c, 8);
    colour->z = AverageChannel(a, b, c, 16);
    colour->w = 1.0f;
    return colour;
}

static SectorTreeNode* TreeNode(const WorldSector_t* sector, uint32_t index)
{
    return (SectorTreeNode*)sector->collisionTree + index;
}

// Hands a leaf's triangles, as a range of 8-byte entries, to callback(first, end, data).
static bool CallForLeaf(const WorldSector_t* sector, const SectorTreeNode* node, void* callback, void* data)
{
    const SectorTreeLeaf* leaf = (const SectorTreeLeaf*)node;
    uint16_t* first = sector->triangles + leaf->firstTriangle * 4;
    return CallC<bool>(callback, first, first + leaf->numTriangles * 4, data);
}

// Calls callback(first, end, data) for the triangles of every leaf whose box the line (two Vec4 points)
// touches. Returns false if a callback stopped the walk.
// @fn 0x005CFB90 al(ecx,s0,s1,s2)
extern "C" bool WorldSector_t_ForAllTrianglesOnLine_005CFB90(WorldSector_t* self, const float* line, void* callback, void* data)
{
    SectorTreeNode* node = (SectorTreeNode*)self->collisionTree;
    if (!node) {
        return true;
    }
    SectorTreeNode* stack[kTreeStackSize];
    SectorTreeNode** top = stack;
    for (;;) {
        if (node->axis < 0) {
            if (LineIntersectsBox_005CC6E0(line, node) && !CallForLeaf(self, node, callback, data)) {
                return false;
            }
        } else {
            float start = line[node->axis];
            float end = line[node->axis + 4];
            bool touchesLeft = node->leftMax >= start || node->leftMax >= end;
            bool touchesRight = node->rightMin <= start || node->rightMin <= end;
            if (touchesLeft) {
                if (touchesRight) {
                    *top++ = TreeNode(self, node->right);
                }
                node = TreeNode(self, node->left);
                continue;
            }
            if (touchesRight) {
                node = TreeNode(self, node->right);
                continue;
            }
        }
        if (top == stack) {
            return true;
        }
        node = *--top;
    }
}

// The same for the leaves whose box a sphere touches.
// @fn 0x005CFCD0 al(ecx,s0,s1,s2)
extern "C" bool WorldSector_t_ForAllTrianglesInSphere_005CFCD0(WorldSector_t* self, const SearchSphere_t* sphere, void* callback, void* data)
{
    SectorTreeNode* node = (SectorTreeNode*)self->collisionTree;
    if (!node) {
        return true;
    }
    float radius = sphere->radius;
    SectorTreeNode* stack[kTreeStackSize];
    SectorTreeNode** top = stack;
    for (;;) {
        if (node->axis < 0) {
            if (SphereIntersectsBox_005CCDF0(sphere, node) && !CallForLeaf(self, node, callback, data)) {
                return false;
            }
        } else {
            double centre = (&sphere->centre.x)[node->axis];
            bool touchesLeft = node->leftMax >= centre - radius;
            bool touchesRight = node->rightMin <= centre + radius;
            if (touchesLeft) {
                if (touchesRight) {
                    *top++ = TreeNode(self, node->right);
                }
                node = TreeNode(self, node->left);
                continue;
            }
            if (touchesRight) {
                node = TreeNode(self, node->right);
                continue;
            }
        }
        if (top == stack) {
            return true;
        }
        node = *--top;
    }
}
