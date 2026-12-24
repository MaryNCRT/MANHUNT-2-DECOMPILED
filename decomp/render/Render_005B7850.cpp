// Renderer odds and ends: the renderer's camera objects, the shadows characters throw (the
// EntityShadowManager and what it is made of), the back buffers and video modes (CVideo_t),
// and small parts of the mesh, shader and immediate-batch code.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/Mesh_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/ShadowFader_t.h"
#include "mh2/classes/ShadowVolume_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/neo_EntityFadeController.h"

// The engine's render state numbers (the ones used here)
enum {
    kState_TextureAddress = 2,
    kState_FogColour = 22,
    kState_FogType = 23,  // 0 linear (?)
    kState_FogStart = 26,
    kState_FogEnd = 27,
    kState_NearClip = 28,
    kState_FarClip = 29,
    kState_Multisample = 42,
};

// The engine's sampler state numbers
enum {
    kSampler_AddressU = 0,
    kSampler_AddressV = 1,
};

// Texture_t::flags, given to Texture_t_CreateRaster
enum {
    kRaster_ShadowDepth = 0x40,
    kRaster_BackBuffer = 0x10001,
    kRaster_ShadowTarget = 0x10020,
};

// Byte offsets in the vtables of the Direct3D 9 interfaces
enum {
    kUnknown_Release = 0x8,
    kDevice_Present = 0x44,
    kDevice_SetRenderTarget = 0x94,
    kDevice_SetDepthStencilSurface = 0x9C,
    kDevice_EndScene = 0xA8,
    kDevice_SetViewport = 0xBC,
};

// CEntity::classFlags
enum {
    kClassPed = 0x7,
    kClassHunter = 0x1F,
    kClassPlayer = 0x20F,
};

// CEntity::flags
enum {
    kEntityVisibleMask = 0x11,
    kEntityNoShadow = 0x800,  // (?)
};

// Mesh_t::formatFlags, laid out like a Direct3D 9 vertex format (D3DFVF)
enum {
    kVertex_PositionMask = 0x400E,
    kVertex_Position = 0x2,
    kVertex_PositionTransformed = 0x4,
    kVertex_PositionWeights1 = 0x6,
    kVertex_PositionWeights2 = 0x8,
    kVertex_PositionWeights3 = 0xA,
    kVertex_PositionWeights4 = 0xC,
    kVertex_PositionWeights5 = 0xE,
    kVertex_Normal = 0x10,
    kVertex_PointSize = 0x20,
    kVertex_Diffuse = 0x40,
    kVertex_Specular = 0x80,
};

// What SelectShader returns; the renderer draws each kind of surface in its own pass.
enum {
    kPass_Opaque = 1,
    kPass_Blended = 3,
};

enum {
    kNumShadowVolumes = 10,
    kNumShadowFaders = 10,
    kNumLightFrames = 10,
    kNumBackBuffers = 2,
    kNumMultisampleModes = 4,
    kCameraSize = 0x110,
    kFrameSize = 0xC0,
    kTextureSize = 0x6C,
    kAppStatePlaying = 4,
    kImVertexBufferSize = 0xC000,  // 2048 vertices
};

// A corner of a shadow's triangles
struct ShadowVertex {
    float u, v;  // (?)
    uint32_t colour;  // 0xAARRGGBB
    float x, y, z;
};
MH2_SIZE(ShadowVertex, 0x18);

// Only the back buffer size is used here.
struct DXUTDeviceSettings {
    uint8_t unk_0[0x14];
    uint32_t backBufferWidth;
    uint32_t backBufferHeight;
    uint8_t unk_1C[0x44];
};
MH2_SIZE(DXUTDeviceSettings, 0x60);

extern "C" {
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x0060B790 void(s0,s1)
void GetRenderState_0060B790(int32_t state, void* value);
// @abi 0x0060BCB0 eax(s0,s1,s2)
int32_t SetSamplerState_0060BCB0(uint32_t sampler, uint32_t state, int32_t value);
// @abi 0x0060CEC0 void()
void ResendRenderStates_0060CEC0();
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
void Matrix_SetIdentity_0057E390(void* self);

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
Heap_t* GetHeap_00580E30();
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);

// @abi 0x005C0900 eax(ecx)
Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005B8000 eax(ecx)
Camera_t* Camera_t_Ctor_005B8000(Camera_t* self);
// @abi 0x005B76D0 void(ecx,s0,s1,s2)
void Camera_t_SetViewWindow_005B76D0(Camera_t* self, word_t unused, float width, float aspect);

// @abi 0x005CA850 eax(ecx)
void* Texture_t_Construct_005CA850(Texture_t* self);
// @abi 0x005CA880 void(ecx)
void Texture_t_Destruct_005CA880(Texture_t* self);
// @abi 0x005CA810 al(ecx)
bool Texture_t_DestroyRaster_005CA810(Texture_t* self);
// @abi 0x005CA6C0 al(ecx,s0,s1,s2,s3)
bool Texture_t_CreateRaster_005CA6C0(Texture_t* self, int32_t width, int32_t height, int32_t depth, uint32_t flags);
// @abi 0x005CA650 al(ecx)
bool Texture_t_SetRenderTarget_005CA650(Texture_t* self);
// @abi 0x005CA5E0 eax(ecx)
uint32_t Texture_t_GetRenderPass_005CA5E0(Texture_t* self);
// Copies a name to +8; the linker folded Texture_t's version into this one.
// @abi 0x0042AD60 void(ecx,s0)
void cAI_Goal_t_SetName_0042AD60(Texture_t* self, const char* name);

// @abi 0x004F8D50 eax(ecx)
int32_t CPed_IsCarryingDeadBody_004F8D50(CPed* self);
float EntityFadeController_GetAlpha_005841A0(neo_EntityFadeController* self);
void* ShadowVolume_t_Construct_005BCC50(ShadowVolume_t* self);
// @abi 0x005BDE70 void(ecx)
void ShadowVolume_t_RenderCasterDepth_005BDE70(ShadowVolume_t* self);
void* ShadowFader_t_Construct_005D10E0(ShadowFader_t* self);
// @abi 0x005C03E0 void(ecx)
void EntityShadowManager_CollectLights_005C03E0(EntityShadowManager* self);
// @abi 0x005C0550 void(ecx)
void EntityShadowManager_CollectCasters_005C0550(EntityShadowManager* self);
// @abi 0x005BFB60 void(ecx)
void EntityShadowManager_RenderAll_005BFB60(EntityShadowManager* self);
void StaticDtorEntityShadowManager_00636DF0();

ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Returns the first field; the linker folded every such getter into this one.
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
float Shader_GetAmbientAlpha_00607C00(Shader* self);

// @abi 0x007A6F00 eax(s0)
DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);
// @abi 0x0040A510 al(s0)
bool IsMultiSampleTypeSupported_0040A510(uint32_t multiSampleType);
// @abi 0x00605EF0 void(s0:b)
void RenderPostEffects_00605EF0(bool drawEffects);
// @abi 0x00606270 void()
void CColourRamp_t_Update_00606270();
// @abi 0x00606CC0 eax()
word_t CVideo_t_FlipBackBuffers_00606CC0();

extern FixedPool_t g_FramePool_00788BC4;
extern Settings_t g_Settings_007604C8;
extern int32_t g_GameTimeMs_006ECE6C;
extern int32_t g_AppState_006EC990;
extern void* g_Player_00789490;
extern uint8_t g_Unknown_006D02CD;  // non-zero: the player's body is drawn; 0 during free look (?)
extern word_t g_Unknown_0075B55C;

// Camera constants
extern float g_DefaultViewWidth_006D25F4;
extern float g_DefaultAspect_006D2574;
extern float g_ShadowClipPush_006D31D4;  // share of the depth range the clip planes move by

// The shadow manager, and what it saves while it draws into its texture
extern EntityShadowManager g_EntityShadowManager_00788218;
extern uint32_t g_EntityShadowManagerGuard_00788B7C;
extern uint8_t g_SavedViewport_007881D8[0x18];  // D3DVIEWPORT9
extern uint8_t g_IsRenderingShadows_007881F1;
extern void* g_SavedRenderTarget_007881F4;  // IDirect3DSurface9
extern void* g_SavedDepthStencil_007881F8;  // IDirect3DSurface9
extern Vec4 g_SavedCameraVector_007881FC;
extern Vec4 g_CameraVector_0077D770;  // a direction (?) of the camera being drawn

// Video (CVideo_t is all static)
extern int32_t g_SceneState_006DA1AC;  // -1 outside a scene
extern int32_t g_CurrentBackBuffer_0079BED0;
extern uint8_t g_ModeChangePending_0079BED4;
extern int32_t g_PendingWidth_0079BED8;
extern int32_t g_PendingHeight_0079BEDC;
extern int32_t g_PendingRefreshRate_0079BEE0;
extern int32_t g_PendingMultisample_0079BEE4;
extern uint32_t g_MultisampleModes_0079BEE8[kNumMultisampleModes];
extern uint32_t g_NumMultisampleModes_0079BEF8;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
extern Texture_t g_BackBufferSurfaces_0079BF78[kNumBackBuffers];
extern const int32_t g_AddressModes_006DA24C[3];  // Direct3D's number for each of the engine's

// The immediate batch (CIm_t is all static)
extern int32_t g_0079D0E0;
extern uint8_t g_0079D0E4;
extern uint8_t g_0079D0E5;
extern float g_ImRotation_0079D0E8;
extern float g_ImDepth2D_0079D0EC;
extern int32_t g_ImSkipOffscreenTest_0079D0F0;
extern void* g_ImVertices_0079D0F4;
extern uint32_t g_ImMaxVertices_0079D0FC;
extern uint8_t g_SavedStates_0079D118[0x14C];
extern int32_t g_0079D120;
extern int32_t g_DepthStateDepth_0079D124;
extern int32_t g_SavedShadeMode_0079D150;
extern int32_t g_RenderStateStackSize_0079D160;

void Camera_t_Destroy_005B7FC0(Camera_t* camera);
bool EntityShadowManager_DestroyTextures_005BE530(EntityShadowManager* self);
bool EntityShadowManager_CreateTextures_005BF5C0(EntityShadowManager* self);
EntityShadowManager* EntityShadowManager_Construct_005BE480(EntityShadowManager* self);
void ShadowFader_t_Update_005D1180(ShadowFader_t* self);
void CVideo_t_RunPostEffects_00606C60();
}

static void ReleaseInterface(void* object)
{
    CallStd<int32_t>(VFUNC(object, kUnknown_Release), object);
}

// ---------------------------------------------------------------------------------------------
// Cameras

// Sets the linear fog: where it starts and ends, the camera's clip planes, and its colour.
// @fn 0x005B7850 void(ecx,s0,s1,s2)
extern "C" void SetFogState_005B7850(Camera_t* camera, float fogStart, float fogEnd, const uint8_t* colour)
{
    SetRenderState_0060BFC0(kState_FogType, 0);
    // These states take a pointer to their value.
    SetRenderState_0060BFC0(kState_FogStart, (word_t)&fogStart);
    SetRenderState_0060BFC0(kState_FogEnd, (word_t)&fogEnd);
    SetRenderState_0060BFC0(kState_NearClip, (word_t)&AT(float, camera, 0xF0));
    SetRenderState_0060BFC0(kState_FarClip, (word_t)&AT(float, camera, 0xF4));
    SetRenderState_0060BFC0(kState_FogColour, (word_t)colour);
}

// Frees a camera and its frame.
// @fn 0x005B7FC0 void(s0)
extern "C" void Camera_t_Destroy_005B7FC0(Camera_t* camera)
{
    if (camera == nullptr) {
        return;
    }
    Frame_t* frame = (Frame_t*)camera->frame;
    if (frame != nullptr) {
        Frame_t_Destruct_005C0750(frame);
        FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
    }
    Mem_Free_00580EF0(camera);
}

// Creates a camera without a frame.
// @fn 0x005B8B00 eax()
extern "C" Camera_t* Camera_t_Create_005B8B00()
{
    void* memory = Mem_Alloc_00580ED0(kCameraSize);
    if (memory == nullptr) {
        return nullptr;
    }
    return Camera_t_Ctor_005B8000((Camera_t*)memory);
}

// Creates a camera with a frame of its own and the default view window.
// @fn 0x005B8B20 eax()
extern "C" Camera_t* Camera_t_CreateWithFrame_005B8B20()
{
    Camera_t* camera = (Camera_t*)Mem_Alloc_00580ED0(kCameraSize);
    if (camera != nullptr) {
        camera = Camera_t_Ctor_005B8000(camera);
    }
    if (camera == nullptr) {
        Camera_t_Destroy_005B7FC0(nullptr);
        return nullptr;
    }

    Frame_t* frame = (Frame_t*)FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, kFrameSize);
    if (frame != nullptr) {
        frame = Frame_t_Construct_005C0900(frame);
    }
    camera->frame = frame;
    Camera_t_SetViewWindow_005B76D0(camera, 0, g_DefaultViewWidth_006D25F4, g_DefaultAspect_006D2574);
    return camera;
}

// ---------------------------------------------------------------------------------------------
// Shadow volumes: the shadow of one entity from one light

// Frees the array of positions. It came from new[], which keeps the count in the word before it.
static void FreePositions(ShadowVolume_t* volume)
{
    if (volume->positions != nullptr) {
        Mem_Free_00580EF0((uint8_t*)volume->positions - 4);
    }
    volume->positions = nullptr;
}

// Frees everything a volume has allocated and marks it empty.
static void FreeGeometry(ShadowVolume_t* volume)
{
    FreePositions(volume);
    Mem_Free_00580EF0(volume->vertices);
    volume->vertices = nullptr;
    volume->vertexCapacity = 0;
    volume->triangleCount = 0;
}

// The destructor.
// @fn 0x005BC9A0 void(ecx)
extern "C" void ShadowVolume_t_Destroy_005BC9A0(ShadowVolume_t* self)
{
    Mem_Free_00580EF0(self->vertices);
    self->vertices = nullptr;
    FreePositions(self);
}

// Makes every vertex half see-through black.
// @fn 0x005BC9E0 void(ecx)
extern "C" void ShadowVolume_t_ResetVertexColours_005BC9E0(ShadowVolume_t* self)
{
    for (int32_t i = 0; i < self->triangleCount * 3; i++) {
        ((ShadowVertex*)self->vertices)[i].colour = 0x80000000;
    }
}

// Draws the entity as seen from the light, unless it is the player while his body is not drawn
// (free look).
// @fn 0x005BE2C0 void(s0)
extern "C" void ShadowVolume_t_RenderCaster_005BE2C0(ShadowVolume_t* volume)
{
    if (volume->entity != g_Player_00789490 || g_Unknown_006D02CD != 0) {
        ShadowVolume_t_RenderCasterDepth_005BDE70(volume);
    }
}

// Makes the shadow as faint as the entity, when the entity is fading.
// @fn 0x005BE410 void(s0)
extern "C" void ShadowVolume_t_ApplyFade_005BE410(ShadowVolume_t* volume)
{
    neo_EntityFadeController* fade = (neo_EntityFadeController*)((CEntity*)volume->entity)->fadeController;
    if (fade == nullptr) {
        return;
    }
    if (EntityFadeController_GetAlpha_005841A0(fade) < 1.0f) {
        double alpha = EntityFadeController_GetAlpha_005841A0(fade);
        int32_t shadowAlpha = volume->alpha;
        volume->isDirty = true;
        volume->alpha = (uint8_t)(int32_t)(shadowAlpha * alpha);
    }
}

// ---------------------------------------------------------------------------------------------
// EntityShadowManager

// Goes back to the screen after drawing into the shadow texture.
// @fn 0x005BE080 void()
extern "C" void EntityShadowManager_EndShadowTarget_005BE080()
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetViewport), device, (void*)g_SavedViewport_007881D8);
    CallStd<int32_t>(VFUNC(device, kDevice_SetRenderTarget), device, 0, g_SavedRenderTarget_007881F4);
    CallStd<int32_t>(VFUNC(device, kDevice_SetDepthStencilSurface), device, g_SavedDepthStencil_007881F8);

    ReleaseInterface(g_SavedRenderTarget_007881F4);
    g_SavedRenderTarget_007881F4 = nullptr;
    ReleaseInterface(g_SavedDepthStencil_007881F8);
    g_SavedDepthStencil_007881F8 = nullptr;

    g_CameraVector_0077D770.x = g_SavedCameraVector_007881FC.x;
    g_CameraVector_0077D770.y = g_SavedCameraVector_007881FC.y;
    g_CameraVector_0077D770.z = g_SavedCameraVector_007881FC.z;
    g_CameraVector_0077D770.w = g_SavedCameraVector_007881FC.w;
}

// Is the light already in the list?
// @fn 0x005BE120 al(ecx,s0)
extern "C" bool EntityShadowManager_HasLight_005BE120(EntityShadowManager* self, void* light)
{
    for (int32_t i = 0; i < self->numLights; i++) {
        if (self->lights[i] == light) {
            return true;
        }
    }
    return false;
}

// May this entity throw a shadow? Only visible hunters and the player do. A hunter's word at
// 0x1048 is set while he is alive or carries a body and cleared once he is dead and not visible, so
// one who dies in view keeps his shadow until he goes out of view.
// @fn 0x005BE150 al(s0)
extern "C" bool EntityShadowManager_CanCastShadow_005BE150(CEntity* entity)
{
    if ((entity->classFlags & kClassPed) != kClassPed) {
        return false;
    }

    if ((entity->flags & kEntityVisibleMask) == 0) {
        if (entity->classFlags == kClassHunter && ((CAutoPed*)entity)->actState == 0x1B) {  // dead
            AT(int32_t, entity, 0x1048) = 0;
        }
        return false;
    }
    if ((entity->flags & kEntityNoShadow) != 0) {
        return false;
    }

    if (entity->classFlags == kClassHunter) {
        CAutoPed* hunter = (CAutoPed*)entity;
        if ((hunter->pedFlags & 0x400000) != 0) {
            return false;
        }
        if (CPed_IsCarryingDeadBody_004F8D50(hunter) != 0) {
            AT(int32_t, hunter, 0x1048) = 1;
            return false;
        }
        if (hunter->actState != 0x1B) {
            AT(int32_t, hunter, 0x1048) = 1;
            return true;
        }
        return AT(int32_t, hunter, 0x1048) > 0;
    }
    return entity->classFlags == kClassPlayer;
}

// Is the entity already in the list of shadow casters?
// @fn 0x005BE200 al(ecx,s0)
extern "C" bool EntityShadowManager_HasCaster_005BE200(EntityShadowManager* self, void* entity)
{
    for (int32_t i = 0; i < self->numCasters; i++) {
        if (self->casters[i] == entity) {
            return true;
        }
    }
    return false;
}

// Saves the camera's clip planes and moves both away by a share of the distance between them.
// @fn 0x005BE240 void(ecx,s0)
extern "C" void EntityShadowManager_PushCameraClip_005BE240(EntityShadowManager* self, Camera_t* camera)
{
    self->savedNear = AT(float, camera, 0xF0);
    self->savedFar = AT(float, camera, 0xF4);
    float push = (float)(((double)self->savedFar - self->savedNear) * g_ShadowClipPush_006D31D4);
    AT(float, camera, 0xF0) = (float)((double)push + self->savedNear);
    AT(float, camera, 0xF4) = (float)((double)push + self->savedFar);
}

// Frees the geometry of all shadows.
// @fn 0x005BE2E0 void(ecx)
extern "C" void EntityShadowManager_Shutdown_005BE2E0(EntityShadowManager* self)
{
    for (int32_t i = 0; i < kNumShadowVolumes; i++) {
        ShadowVolume_t* volume = &self->volumes[i];
        volume->index = i;
        FreeGeometry(volume);
    }
}

// Forgets the lights, casters and shadows of the last level.
// Returns nothing: LoadLevel only does "xor al, al" on what is left in eax before pushing a bool.
// @fn 0x005BE330 void(ecx)
extern "C" void EntityShadowManager_InitLevel_005BE330(EntityShadowManager* self)
{
    self->numLights = 0;
    self->numVolumes = 0;
    self->numCasters = 0;
    for (int32_t i = 0; i < kNumLightFrames; i++) {
        self->lightFrames[i] = nullptr;
        self->lightCameras[i] = nullptr;
    }
    for (int32_t i = 0; i < kNumShadowVolumes; i++) {
        ShadowVolume_t* volume = &self->volumes[i];
        volume->index = i;
        FreeGeometry(volume);
        volume->entity = nullptr;
        volume->isDirty = true;
    }
}

// The constructor.
// @fn 0x005BE480 eax(ecx)
extern "C" EntityShadowManager* EntityShadowManager_Construct_005BE480(EntityShadowManager* self)
{
    for (int32_t i = 3; i >= 0; i--) {
        self->lastCameraPosition[i] = 0.0f;
    }
    for (int32_t i = 0; i < kNumShadowVolumes; i++) {
        ShadowVolume_t_Construct_005BCC50(&self->volumes[i]);
    }
    for (int32_t i = 0; i < kNumShadowFaders; i++) {
        ShadowFader_t_Construct_005D10E0(&self->faders[i]);
    }
    self->isEnabled = true;
    self->forceLightUpdate = true;
    self->lastCameraPosition[0] = -99999.0f;
    self->lastCameraPosition[1] = -99999.0f;
    self->lastCameraPosition[2] = 99999.0f;
    self->lastCameraPosition[3] = 0.0f;
    self->numCasters = 0;
    self->numPlayerLights = 0;
    self->numPrevPlayerLights = 0;
    self->shadowTexture = nullptr;
    self->shadowDepth = nullptr;
    return self;
}

static void DeleteTexture(void** slot)
{
    if (*slot == nullptr) {
        return;
    }
    Texture_t_DestroyRaster_005CA810((Texture_t*)*slot);
    Texture_t* texture = (Texture_t*)*slot;
    if (texture != nullptr) {
        Texture_t_Destruct_005CA880(texture);
        Mem_Free_00580EF0(texture);
    }
    *slot = nullptr;
}

// Frees the texture the shadows are drawn into and its depth buffer.
// @fn 0x005BE530 al(ecx)
extern "C" bool EntityShadowManager_DestroyTextures_005BE530(EntityShadowManager* self)
{
    DeleteTexture(&self->shadowTexture);
    DeleteTexture(&self->shadowDepth);
    return true;
}

static void* NewTexture()
{
    void* memory = Mem_Alloc_00580ED0(kTextureSize);
    if (memory == nullptr) {
        return nullptr;
    }
    return Texture_t_Construct_005CA850((Texture_t*)memory);
}

// Creates both textures, in the size chosen in the settings.
// @fn 0x005BF5C0 al(ecx)
extern "C" bool EntityShadowManager_CreateTextures_005BF5C0(EntityShadowManager* self)
{
    EntityShadowManager_DestroyTextures_005BE530(self);
    if (self->shadowTexture == nullptr) {
        self->shadowTexture = NewTexture();
    }
    int32_t size = g_Settings_007604C8.shadowMapSize;
    cAI_Goal_t_SetName_0042AD60((Texture_t*)self->shadowTexture, "mpShadowTexture");
    Texture_t_CreateRaster_005CA6C0((Texture_t*)self->shadowTexture, size, size, 1, kRaster_ShadowTarget);

    if (self->shadowDepth == nullptr) {
        self->shadowDepth = NewTexture();
    }
    cAI_Goal_t_SetName_0042AD60((Texture_t*)self->shadowDepth, "mpShadowDepth");
    Texture_t_CreateRaster_005CA6C0((Texture_t*)self->shadowDepth, size, size, 1, kRaster_ShadowDepth);
    return true;
}

// Sets the defaults and creates the textures, once at start-up.
// @fn 0x005BF660 void(ecx)
extern "C" void EntityShadowManager_Init_005BF660(EntityShadowManager* self)
{
    AT(float, self, 0x53C) = 10.0f;
    AT(int32_t, self, 0x538) = 1;
    self->maxLightDistanceSq = 100.0f;
    self->lightsEnabled = 1;
    AT(uint8_t, self, 0x548) = 0;
    AT(uint8_t, self, 0x549) = 0;
    EntityShadowManager_CreateTextures_005BF5C0(self);
    self->shadowColour = 0x00FFFFFF;
}

// The one shadow manager, constructed on first use.
// @fn 0x00403076 eax()
extern "C" EntityShadowManager* EntityShadowManager_GetInstance_00403076()
{
    if ((g_EntityShadowManagerGuard_00788B7C & 1) == 0) {
        g_EntityShadowManagerGuard_00788B7C |= 1;
        EntityShadowManager_Construct_005BE480(&g_EntityShadowManager_00788218);
        atexit(StaticDtorEntityShadowManager_00636DF0);
    }
    return &g_EntityShadowManager_00788218;
}

// Draws all character shadows, if the settings have them on, and advances the fades.
// @fn 0x005C0710 void(ecx)
extern "C" void EntityShadowManager_Render_005C0710(EntityShadowManager* self)
{
    if (!self->isEnabled || g_Settings_007604C8.shadows == 0) {
        return;
    }
    EntityShadowManager_CollectLights_005C03E0(self);
    EntityShadowManager_CollectCasters_005C0550(self);
    g_IsRenderingShadows_007881F1 = 1;
    EntityShadowManager_RenderAll_005BFB60(self);
    g_IsRenderingShadows_007881F1 = 0;
    for (int32_t i = 0; i < kNumShadowFaders; i++) {
        ShadowFader_t_Update_005D1180(&self->faders[i]);
    }
}

// ---------------------------------------------------------------------------------------------
// Shadow faders: a light's shadows coming or going over time

static void StartFade(ShadowFader_t* fader, bool fadeIn)
{
    if (fader->isActive) {
        fader->startTime = g_GameTimeMs_006ECE6C;
        fader->isRunning = true;
        fader->isFinished = false;
        fader->isFadeIn = fadeIn;
    }
}

// @fn 0x005D1130 void(ecx)
extern "C" void ShadowFader_t_FadeIn_005D1130(ShadowFader_t* self)
{
    StartFade(self, true);
}

// @fn 0x005D1150 void(ecx)
extern "C" void ShadowFader_t_FadeOut_005D1150(ShadowFader_t* self)
{
    StartFade(self, false);
}

// Works out how far the fade is and stops it at the end.
// @fn 0x005D1180 void(ecx)
extern "C" void ShadowFader_t_Update_005D1180(ShadowFader_t* self)
{
    if (!self->isActive || !self->isRunning) {
        return;
    }
    int32_t elapsed = g_GameTimeMs_006ECE6C - self->startTime;
    self->progress = (float)((double)elapsed / self->duration);
    if (self->progress >= 1.0f) {
        self->progress = 1.0f;
        self->isFinished = true;
        self->isRunning = false;
    }
}

// Stores a word given by the main loop: its pause argument each frame, 0 when a level is shut
// down, 1 from 005AF070. (?)
// @fn 0x005E87D0 void(s0)
extern "C" void Sub_005E87D0(word_t value)
{
    g_Unknown_0075B55C = value;
}

// ---------------------------------------------------------------------------------------------
// CVideo_t

// Draws the post effects if a scene is open, except while the game is playing: the level's own
// drawing does it then.
// @fn 0x00606C60 void()
extern "C" void CVideo_t_RunPostEffects_00606C60()
{
    if (g_SceneState_006DA1AC != -1 && g_AppState_006EC990 != kAppStatePlaying) {
        RenderPostEffects_00605EF0(true);
    }
}

// @fn 0x00606C80 void()
extern "C" void Sub_00606C80()
{
    if (g_SceneState_006DA1AC != -1) {
        CVideo_t_RunPostEffects_00606C60();
    }
}

// Creates the two textures the frame is drawn into, in the size of the device's back buffer.
// @fn 0x00606CF0 al()
extern "C" bool CVideo_t_CreateBackBuffers_00606CF0()
{
    DXUTDeviceSettings result;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&result);
    g_ScreenWidth_0079BF3C = (int32_t)settings.backBufferWidth;
    g_ScreenHeight_0079BF40 = (int32_t)settings.backBufferHeight;

    for (int32_t i = 0; i < kNumBackBuffers; i++) {
        Texture_t* texture = &g_BackBufferSurfaces_0079BF78[i];
        Texture_t_DestroyRaster_005CA810(texture);
        cAI_Goal_t_SetName_0042AD60(texture, "BackBuffer X");
        Texture_t_CreateRaster_005CA6C0(texture, g_ScreenWidth_0079BF3C, g_ScreenHeight_0079BF40, 32, kRaster_BackBuffer);
        g_CurrentBackBuffer_0079BED0 = 0;
    }
    Texture_t_SetRenderTarget_005CA650(&g_BackBufferSurfaces_0079BF78[0]);
    SetRenderState_0060BFC0(kState_Multisample, g_Settings_007604C8.antialiasing > 0);
    return true;
}

// @fn 0x00606DA0 al()
extern "C" bool CVideo_t_ReleaseBackBuffers_00606DA0()
{
    for (int32_t i = 0; i < kNumBackBuffers; i++) {
        Texture_t_DestroyRaster_005CA810(&g_BackBufferSurfaces_0079BF78[i]);
        g_CurrentBackBuffer_0079BED0 = 0;
    }
    return true;
}

// Asks for another video mode; the change is made later. Nothing happens if it is the mode asked
// for last.
// @fn 0x00606DD0 al(s0,s1,s2,s3)
extern "C" bool CVideo_t_SetPendingMode_00606DD0(int32_t width, int32_t height, int32_t refreshRate, int32_t multisample)
{
    if (g_PendingWidth_0079BED8 != width || g_PendingHeight_0079BEDC != height ||
        g_PendingRefreshRate_0079BEE0 != refreshRate || g_PendingMultisample_0079BEE4 != multisample) {
        g_PendingWidth_0079BED8 = width;
        g_PendingHeight_0079BEDC = height;
        g_PendingRefreshRate_0079BEE0 = refreshRate;
        g_PendingMultisample_0079BEE4 = multisample;
        g_ModeChangePending_0079BED4 = 1;
    }
    return true;
}

// Lists the antialiasing modes (samples per pixel) the graphics card can do.
// @fn 0x00606E40 void()
extern "C" void CVideo_t_ProbeMultisampleModes_00606E40()
{
    const uint32_t candidates[kNumMultisampleModes] = {2, 4, 8, 16};
    g_NumMultisampleModes_0079BEF8 = 0;
    for (uint32_t i = 0; i < kNumMultisampleModes; i++) {
        if (IsMultiSampleTypeSupported_0040A510(candidates[i])) {
            g_MultisampleModes_0079BEE8[g_NumMultisampleModes_0079BEF8] = candidates[i];
            g_NumMultisampleModes_0079BEF8++;
        }
    }
}

// The samples per pixel of a mode in that list, 0 past its end.
// @fn 0x00606EA0 eax(s0)
extern "C" uint32_t CVideo_t_GetMultisampleMode_00606EA0(uint32_t index)
{
    if (index < g_NumMultisampleModes_0079BEF8) {
        return g_MultisampleModes_0079BEE8[index];
    }
    return 0;
}

// Sets the world matrix to identity and sends all render states to the device again.
// @fn 0x00606EE0 void()
extern "C" void CVideo_t_ResetTransforms_00606EE0()
{
    Matrix identity = {};
    identity.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&identity);
    SetWorldMatrix_0041D879(&identity, 0);
    ResendRenderStates_0060CEC0();
}

// Finishes a frame drawn outside the main loop and shows it.
// @fn 0x00607030 void()
extern "C" void CVideo_t_EndFrame_00607030()
{
    CColourRamp_t_Update_00606270();
    RenderPostEffects_00605EF0(false);
    CVideo_t_FlipBackBuffers_00606CC0();

    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_EndScene), device);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_Present), device, (void*)nullptr, (void*)nullptr, (void*)nullptr, (void*)nullptr);
}

// ---------------------------------------------------------------------------------------------
// Meshes and shaders

// The size of one vertex, from the mesh's vertex format.
// @fn 0x00607220 eax(ecx)
extern "C" int32_t Mesh_t_GetVertexStride_00607220(Mesh_t* self)
{
    uint32_t format = self->formatFlags;
    int32_t stride = 0;
    if ((format & kVertex_Specular) != 0) {
        stride += 4;
    }
    if ((format & kVertex_Diffuse) != 0) {
        stride += 4;
    }
    if ((format & kVertex_PointSize) != 0) {
        stride += 4;
    }
    if ((format & kVertex_Normal) != 0) {
        stride += 8;  // packed: three floats would be 12
    }

    switch (format & kVertex_PositionMask) {
    case kVertex_Position:
        stride += 0xC;
        break;
    case kVertex_PositionTransformed:
    case kVertex_PositionWeights1:
        stride += 0x10;
        break;
    case kVertex_PositionWeights2:
        stride += 0x14;
        break;
    case kVertex_PositionWeights3:
        stride += 0x18;
        break;
    case kVertex_PositionWeights4:
        stride += 0x1C;
        break;
    case kVertex_PositionWeights5:
        stride += 0x20;
        break;
    }

    // Two bits per set of texture coordinates tell how many floats it has. The original does not
    // mask them, so a set is only counted when the bits of all later sets are zero.
    uint32_t numTexCoords = (format >> 8) & 0xF;
    for (uint32_t i = 0; i < numTexCoords; i++) {
        switch (format >> ((16 + 2 * i) & 31)) {
        case 0:
            stride += 8;
            break;
        case 1:
            stride += 0xC;
            break;
        case 2:
            stride += 0x10;
            break;
        case 3:
            stride += 4;
            break;
        }
    }
    return stride;
}

static void ReleaseAndClear(void** slot)
{
    if (*slot != nullptr) {
        ReleaseInterface(*slot);
        *slot = nullptr;
    }
}

// Releases the mesh's Direct3D objects.
// @fn 0x00607540 void(ecx)
extern "C" void Mesh_t_ReleaseBuffers_00607540(Mesh_t* self)
{
    ReleaseAndClear(&self->vertexBuffer);
    ReleaseAndClear(&self->vertexBuffer_8C);
    ReleaseAndClear(&self->vertexDeclaration);
}

// Which pass a part of a mesh is drawn in: blended if the part asks for it, or its material or
// the ambient light is see-through; else what its texture needs.
// @fn 0x006075A0 eax(s0,s1)
extern "C" uint32_t SelectShader_006075A0(const void* meshPart, const Material_t* material)
{
    Shader* shader = AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
    if (AT(int16_t, meshPart, 0x1E) != 0) {
        return kPass_Blended;
    }
    uint8_t materialAlpha = AT(uint8_t, material, 0x8);
    if (materialAlpha < 0xFA) {
        return kPass_Blended;
    }
    if (Shader_GetAmbientAlpha_00607C00(shader) < 0.9803921580314636) {  // 250 / 255
        return kPass_Blended;
    }
    if (!material->isResolved || material->texture == nullptr) {
        return kPass_Opaque;
    }
    return Texture_t_GetRenderPass_005CA5E0((Texture_t*)material->texture);
}

// Gives the first samplers the current way of repeating or clamping textures, in both directions.
// @fn 0x006080C0 void(s0)
extern "C" void ApplyAddressModes_006080C0(uint32_t numSamplers)
{
    GetD3DDevice_00404010();  // not used
    int32_t mode;
    GetRenderState_0060B790(kState_TextureAddress, &mode);
    int32_t deviceMode = 1;  // D3DTADDRESS_WRAP
    if (mode <= 2) {
        deviceMode = g_AddressModes_006DA24C[mode];
    }
    for (uint32_t i = 0; i < numSamplers; i++) {
        SetSamplerState_0060BCB0(i, kSampler_AddressU, deviceMode);
        SetSamplerState_0060BCB0(i, kSampler_AddressV, deviceMode);
    }
}

// ---------------------------------------------------------------------------------------------
// The immediate batch

// @fn 0x00608680 void()
extern "C" void CIm_t_Init_00608680()
{
    memset(g_SavedStates_0079D118, 0, sizeof(g_SavedStates_0079D118));
    g_ImRotation_0079D0E8 = 0.0f;
    g_0079D0E0 = 1;
    g_0079D0E4 = 0;
    g_ImVertices_0079D0F4 = Heap_t_Alloc_00580C30(GetHeap_00580E30(), kImVertexBufferSize);
    g_ImSkipOffscreenTest_0079D0F0 = 0;
    g_ImDepth2D_0079D0EC = 0.0f;
    g_0079D0E5 = 0;
    g_0079D120 = 0;
    g_DepthStateDepth_0079D124 = 0;
    g_RenderStateStackSize_0079D160 = 0;
    g_ImMaxVertices_0079D0FC = 2048;
    g_SavedShadeMode_0079D150 = 2;
}

// @fn 0x00608700 void()
extern "C" void CIm_t_Shutdown_00608700()
{
    if (g_ImVertices_0079D0F4 != nullptr) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), g_ImVertices_0079D0F4);
        g_ImVertices_0079D0F4 = nullptr;
    }
}
