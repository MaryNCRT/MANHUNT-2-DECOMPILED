// Start-up and exit code of the renderer's globals: the shadow vertex buffer, the shadow fade
// distances, the shadow manager, the render queues, the light lists, the visible portals and the
// bone matrices. The compiler made these from the constructors and destructors of the globals.
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/ShadowFader_t.h"
#include "mh2/classes/ShadowVolume_t.h"
#include "mh2/classes/VisiblePortal_t.h"

// MSVC std::vector of pointers.
struct PointerVector {
    void* unk_0;
    void** begin;
    void** end;
    void** capacityEnd;
};
MH2_SIZE(PointerVector, 0x10);

static const int32_t kNumShadowVertices = 2400;
static const int32_t kNumWorldMatrices = 52;
static const int32_t kNumVisiblePortals = 16;
static const int32_t kNumShadows = 10;
static const uint32_t kNumTransparentEntities = 512;

extern "C" {
extern Vec4 g_ShadowVertices_0077EBD8[2400];  // shadow volume vertices seen from the light
extern Matrix g_WorldMatrices_0079D6B8[52];
extern VisiblePortal_t g_VisiblePortals_0078C740[16];
extern EntityShadowManager g_EntityShadowManager_00788218;

extern float g_ShadowFadeEndA_006D31E0;    // camera distance where the faint shadow without a light is gone
extern float g_ShadowFadeEndB_006D31E8;    // the same for shadows cast by a light
extern float g_ShadowFadeEndASq_0078820C;  // their squares
extern float g_ShadowFadeEndBSq_00788210;

extern PointerVector g_TransparentEntities_007895D4;
extern PointerVector g_RenderQueueA_007894C8;
extern PointerVector g_RenderQueueB_007895BC;
extern PointerVector g_RenderQueueC_007894E4;
extern PointerVector g_DynamicLights_0078C72C;
extern PointerVector g_StaticLights_0078C71C;

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005C5460 void(ecx,s0,s1)
void VectorConstructFill_005C5460(PointerVector* self, uint32_t count, void* const* value);
// @abi 0x005CD080 eax(ecx)
void* VisiblePortal_t_Construct_005CD080(void* self);  // VisiblePortal_t constructor
// @abi 0x005BE530 void(ecx)
void EntityShadowManager_DestroyTextures_005BE530(EntityShadowManager* self);
// @abi 0x005BC9A0 void(ecx)
void ShadowVolume_t_Destroy_005BC9A0(ShadowVolume_t* self);
// @abi 0x004E1150 void()
void NullStub_004E1150();

void Sub_00636DC0();
void Sub_006373F0();
void StaticDtorTransparentEntityList_00636E60();
void StaticDtorVisiblePortals_00636F90();
}

// Gives a global vector's memory back and leaves it empty.
static inline void DestroyVector(PointerVector* vector)
{
    if (vector->begin != nullptr) {
        Mem_Free_00580EF0(vector->begin);
    }
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacityEnd = nullptr;
}

// ---- Start-up -----------------------------------------------------------------------------------

// Zeroes the shadow vertex buffer.
// @fn 0x00634E30 void()
extern "C" void StaticInitShadowVertices_00634E30()
{
    for (int32_t i = 0; i < kNumShadowVertices; i++) {
        Vec4* vertex = &g_ShadowVertices_0077EBD8[i];
        vertex->w = 0.0f;
        vertex->z = 0.0f;
        vertex->y = 0.0f;
        vertex->x = 0.0f;
    }
    atexit(Sub_00636DC0);
}

// @fn 0x00634E60 void()
extern "C" void InitSquaredConst_78820C_00634E60()
{
    g_ShadowFadeEndASq_0078820C = g_ShadowFadeEndA_006D31E0 * g_ShadowFadeEndA_006D31E0;
}

// @fn 0x00634E70 void()
extern "C" void InitSquaredConst_788210_00634E70()
{
    g_ShadowFadeEndBSq_00788210 = g_ShadowFadeEndB_006D31E8 * g_ShadowFadeEndB_006D31E8;
}

// Starts the list of see-through entities with 512 null pointers.
// @fn 0x00634FB0 void()
extern "C" void StaticInitTransparentEntityList_00634FB0()
{
    void* noEntity = nullptr;
    VectorConstructFill_005C5460(&g_TransparentEntities_007895D4, kNumTransparentEntities, &noEntity);
    atexit(StaticDtorTransparentEntityList_00636E60);
}

// @fn 0x00635080 void()
extern "C" void StaticInitVisiblePortals_00635080()
{
    for (int32_t i = 0; i < kNumVisiblePortals; i++) {
        VisiblePortal_t_Construct_005CD080(&g_VisiblePortals_0078C740[i]);
    }
    atexit(StaticDtorVisiblePortals_00636F90);
}

// Zeroes the bone matrices, except for the 1 in the last corner of each.
// @fn 0x00635600 void()
extern "C" void StaticInitWorldMatrices_00635600()
{
    for (int32_t i = 0; i < kNumWorldMatrices; i++) {
        Matrix* matrix = &g_WorldMatrices_0079D6B8[i];
        for (int32_t row = 0; row < 3; row++) {
            matrix->m[row][3] = 0.0f;
            matrix->m[row][2] = 0.0f;
            matrix->m[row][1] = 0.0f;
            matrix->m[row][0] = 0.0f;
        }
        matrix->m[3][0] = 0.0f;
        matrix->m[3][1] = 0.0f;
        matrix->m[3][2] = 0.0f;
        matrix->m[3][3] = 1.0f;
    }
    atexit(Sub_006373F0);
}

// ---- Exit ---------------------------------------------------------------------------------------

// Destroys the shadow manager: its textures, then the faders and the volumes, last one first.
// @fn 0x00636DF0 void()
extern "C" void StaticDtorEntityShadowManager_00636DF0()
{
    EntityShadowManager* manager = &g_EntityShadowManager_00788218;
    EntityShadowManager_DestroyTextures_005BE530(manager);
    for (int32_t i = kNumShadows - 1; i >= 0; i--) {
        NullStub_004E1150();  // empty destructor of manager->faders[i]
    }
    for (int32_t i = kNumShadows - 1; i >= 0; i--) {
        ShadowVolume_t_Destroy_005BC9A0(&manager->volumes[i]);
    }
}

// @fn 0x00636E60 void()
extern "C" void StaticDtorTransparentEntityList_00636E60()
{
    DestroyVector(&g_TransparentEntities_007895D4);
}

// @fn 0x00636EA0 void()
extern "C" void StaticDtorRenderQueueB_00636EA0()
{
    DestroyVector(&g_RenderQueueB_007895BC);
}

// @fn 0x00636EE0 void()
extern "C" void StaticDtorRenderQueueC_00636EE0()
{
    DestroyVector(&g_RenderQueueC_007894E4);
}

// @fn 0x00636F20 void()
extern "C" void StaticDtorRenderQueueA_00636F20()
{
    DestroyVector(&g_RenderQueueA_007894C8);
}

// @fn 0x00636F90 void()
extern "C" void StaticDtorVisiblePortals_00636F90()
{
    for (int32_t i = kNumVisiblePortals - 1; i >= 0; i--) {
        NullStub_004E1150();  // empty destructor of the portal's view frustum, at +48
    }
}

// @fn 0x00636FD0 void()
extern "C" void StaticDtorDynamicLightList_00636FD0()
{
    DestroyVector(&g_DynamicLights_0078C72C);
}

// @fn 0x00637010 void()
extern "C" void StaticDtorStaticLightList_00637010()
{
    DestroyVector(&g_StaticLights_0078C71C);
}
