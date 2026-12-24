// The heart of the renderer: flushing the immediate-mode batch (CIm_t) and the shapes built on it,
// reading back render states, texture filtering, vertex declarations, drawing the level's meshes,
// changing the display mode, and choosing who throws a shadow.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ImVertex_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/Mesh_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/Texture_t.h"

// What the immediate batch is made of
enum {
    kPrimitive_Lines = 0,
    kPrimitive_Triangles = 1,
    kPrimitive_TriangleStrip = 2,
    kPrimitive_TriangleFan = 3,
    kPrimitive_Quads = 4,  // six vertices each, drawn as triangles
};

// The engine's render state numbers
enum {
    kState_Texture = 1,
    kState_TextureAddress = 2,
    kState_DepthTest = 6,
    kState_ShadeMode = 7,
    kState_DepthWrite = 8,
    kState_Unknown9 = 9,
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_AlphaBlend = 12,
    kState_ColourWrite = 13,
    kState_AlphaTest = 14,
    kState_AlphaFunction0 = 15,
    kState_AlphaFunction1 = 16,
    kState_Alpha17 = 17,
    kState_AlphaReference0 = 18,
    kState_AlphaReference1 = 19,
    kState_Fog = 21,
    kState_FogColour = 22,
    kState_FogMode = 23,
    kState_FogUnknown24 = 24,
    kState_FogParameter0 = 26,
    kState_FogParameter1 = 27,
    kState_FogParameter2 = 28,
    kState_FogParameter3 = 29,
    kState_Lighting = 31,
    kState_DepthBias = 32,  // a float
    kState_DepthFunction = 33,
    kState_Stencil = 34,
    kState_StencilFail = 35,
    kState_StencilDepthFail = 36,
    kState_StencilPass = 37,
    kState_StencilFunction = 38,
    kState_StencilReference = 39,
    kState_StencilWriteMask = 40,
    kState_CullMode = 41,
    kState_Unknown42 = 42,
    kState_Unknown43 = 43,
};

// The engine's sampler state numbers
enum {
    kSampler_MagFilter = 4,
    kSampler_MinFilter = 5,
    kSampler_MipFilter = 6,
    kSampler_MaxAnisotropy = 9,
};

// Slots of the shader manager
enum {
    kShader_NoTexture = 0,
    kShader_Texture = 4,
    kShader_TextureClamped = 5,
    kShader_Special2D = 7,  // (?)
    kShaderOverride_13 = 13,
};

// Byte offsets in the vtable of Shader
enum {
    kShader_BeginPass = 0x2C,
    kShader_EndPass = 0x30,
    kShader_SetTexture = 0x38,
    kShader_Slot15 = 0x3C,  // stores its argument in the shader, at +4 (?)
};

// Direct3D 9 numbers
enum {
    kD3DFormat_X8R8G8B8 = 0x16,
    kD3DPrimitive_LineList = 2,
    kD3DPrimitive_PointList = 1,
    kD3DPrimitive_TriangleList = 4,
    kD3DPrimitive_TriangleStrip = 5,
    kD3DPrimitive_TriangleFan = 6,
    kD3DFilter_Point = 1,
    kD3DFilter_Linear = 2,
    kD3DFilterCaps_MinAnisotropic = 0x400,
    kD3DFilterCaps_MipLinear = 0x20000,
    kD3DFilterCaps_MagAnisotropic = 0x4000000,
    kD3DFVF_XyzDiffuseTex1 = 0x142,
};

// Byte offsets in the vtables of IDirect3DDevice9 and IDirect3DSwapChain9
enum {
    kUnknown_Release = 0x08,
    kDevice_GetCreationParameters = 0x24,
    kDevice_GetSwapChain = 0x38,
    kDevice_DrawIndexedPrimitive = 0x148,
    kDevice_DrawPrimitiveUP = 0x14C,
    kDevice_SetVertexDeclaration = 0x15C,
    kDevice_SetFVF = 0x164,
    kDevice_SetStreamSource = 0x190,
    kDevice_SetIndices = 0x1A0,
    kSwapChain_GetPresentParameters = 0x24,
};

// Mesh_t::formatFlags, laid out like a Direct3D 9 vertex format (D3DFVF)
enum {
    kVertex_WeightsMask = 0xE,
    kVertex_SkinnedMask = 0x400E,
    kVertex_Skinned = 0xE,  // four weights and four bone indices follow the position
    kVertex_Normal = 0x10,
    kVertex_Diffuse = 0x40,
    kVertex_Specular = 0x80,
};

// D3DDECLTYPE
enum {
    kDeclType_Float1 = 0,
    kDeclType_Float2 = 1,
    kDeclType_Float3 = 2,
    kDeclType_Float4 = 3,
    kDeclType_Colour = 4,
    kDeclType_UByte4 = 5,
    kDeclType_Short4N = 10,
    kDeclType_Unused = 17,
};

// D3DDECLUSAGE
enum {
    kDeclUsage_Position = 0,
    kDeclUsage_BlendWeight = 1,
    kDeclUsage_BlendIndices = 2,
    kDeclUsage_Normal = 3,
    kDeclUsage_TexCoord = 5,
    kDeclUsage_Colour = 10,
};

enum {
    kMaxShadowCasters = 10,
    kNumShadowVolumes = 10,
    kMeshPartsOffset = 0x94,  // the parts follow the mesh's header
    kMaxFogVertices = 72,
    kMaxFogIndices = 288,
};

// D3DVERTEXELEMENT9
struct VertexElement {
    uint16_t stream;
    uint16_t offset;
    uint8_t type;
    uint8_t method;
    uint8_t usage;
    uint8_t usageIndex;
};
MH2_SIZE(VertexElement, 8);

// The triangles of a mesh that share a material
struct MeshPart {
    uint8_t unk_0[0x18];
    uint16_t numIndices;
    uint16_t material;
    uint16_t firstIndex;
    uint16_t isBlended;
    uint8_t unk_20[0xC];
};
MH2_SIZE(MeshPart, 0x2C);

// The depth write setting a material replaced, so it can be put back after drawing.
struct SavedZWriteState {
    bool isChanged;
    uint8_t zWrite;
};

// D3DDEVICE_CREATION_PARAMETERS
struct DeviceCreationParameters {
    uint32_t adapterOrdinal;
    uint32_t deviceType;
    void* focusWindow;
    uint32_t behaviourFlags;
};

// D3DPRESENT_PARAMETERS
struct PresentParameters {
    int32_t backBufferWidth;
    int32_t backBufferHeight;
    uint32_t backBufferFormat;
    uint32_t backBufferCount;
    int32_t multiSampleType;
    uint32_t multiSampleQuality;
    uint32_t swapEffect;
    void* deviceWindow;
    int32_t windowed;
    int32_t enableAutoDepthStencil;
    uint32_t autoDepthStencilFormat;
    uint32_t flags;
    int32_t fullScreenRefreshRate;
    uint32_t presentationInterval;
};
MH2_SIZE(PresentParameters, 0x38);

// The Direct3D 9 view of DXUT's device settings
struct DXUTDeviceSettings {
    int32_t version;  // 0: Direct3D 9
    uint32_t adapterOrdinal;
    uint32_t deviceType;
    uint32_t adapterFormat;
    uint32_t behaviourFlags;
    PresentParameters present;
    uint8_t unk_4C[0x14];
};
MH2_SIZE(DXUTDeviceSettings, 0x60);

extern "C" {
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x007A6A10 eax()
const uint8_t* DXUTGetD3D9DeviceCaps_007A6A10();
// @abi 0x0040E220 eax(s0,s1:b,s2:b)
int32_t DXUTCreateDevice_0040E220(DXUTDeviceSettings* settings, bool isPreset, bool clipWindowToSingleAdapter);
// @abi 0x0060BCB0 eax(s0,s1,s2)
int32_t SetSamplerState_0060BCB0(uint32_t sampler, uint32_t state, int32_t value);
// @abi 0x0060CC00 void(s0)
void Set2DMode_0060CC00(int32_t enable);
// @abi 0x006094B0 void()
void SetAlphaBlendDefault_006094B0();
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);

// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004E7E50 void(ecx,s0,s1)
void EntityList_t_CollectInSphereFiltered_004E7E50(EntityList_t* self, const SearchSphere_t* sphere, void* filter);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x005BE150 al(s0)
bool EntityShadowManager_CanCastShadow_005BE150(CEntity* entity);
// @abi 0x005BE200 al(ecx,s0)
bool EntityShadowManager_HasCaster_005BE200(EntityShadowManager* self, void* entity);
// @abi 0x005BF430 void(ecx)
void EntityShadowManager_SortCastersByDistance_005BF430(EntityShadowManager* self);
// @abi 0x005BE6E0 void(ecx,s0)
void EntityShadowManager_AddCaster_005BE6E0(EntityShadowManager* self, void* entity);

// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x005B9730 void(ecx)
void CharDamage_t_BackupPlayer_005B9730(CharDamage_t* self);

// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D520 eax(ecx,s0,s1)
Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned);
// @abi 0x00607220 eax(ecx)
int32_t Mesh_t_GetVertexStride_00607220(Mesh_t* self);
// @abi 0x005C2E30 eax(ecx,s0)
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
// @abi 0x006075A0 eax(s0,s1)
uint32_t SelectShader_006075A0(const void* meshPart, const Material_t* material);
// @abi 0x005C2900 eax(ecx,s0,s1,s2)
Shader* Material_t_SelectShader_005C2900(Material_t* self, SavedZWriteState* saved, int32_t skinned, uint32_t flags);
// @abi 0x005C2640 void(ecx,s0)
void Material_t_RestoreZWriteState_005C2640(Material_t* self, SavedZWriteState* saved);

// @abi 0x00608A80 void(s0,s1,s2)
void CIm_t_SetTexture3D_00608A80(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608C10 void(s0,s1,s2,s3,s4,s5:b,s6:b,s7:b,s8:b)
void CIm_t_AddVertex3D_00608C10(float x, float y, float z, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// The corners come in the order around the picture; without a camera the current one is used.
// @abi 0x006096B0 void(s0,s1,s2,s3,s4,s5,s6)
void CIm_t_ComputeBillboardCorners_006096B0(Camera_t* camera, const Vec4* position, const Vec2* size,
                                            Vec4* corner1, Vec4* corner2, Vec4* corner3, Vec4* corner4);
// @abi 0x006099A0 void(s0)
void CIm_t_BeginTriangles2D_006099A0(void* texture);
// @abi 0x006099B0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9)
void CIm_t_DrawTriangle2DColour_006099B0(float x1, float y1, float x2, float y2, float x3, float y3,
                                         int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x00608990 eax()
word_t CIm_t_Flush2DDefault_00608990();
// The four corners in the order top left, top right, bottom right, bottom left.
// @abi 0x0060A3B0 al(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
uint8_t CIm_t_AddSpriteQuad_0060A3B0(float x, float y, float width, float height,
                                     float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4,
                                     int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                     int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                     int32_t r3, int32_t g3, int32_t b3, int32_t a3,
                                     int32_t r4, int32_t g4, int32_t b4, int32_t a4);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool a5, bool a6);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
// @abi 0x0060AF80 void(s0,s1,s2,s3,s4,s5,s6,s7,s8)
void CIm_t_DrawLine2D_0060AF80(float x1, float y1, float x2, float y2, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               int32_t keepOffscreenTest);

extern Camera_t* g_Camera_00789488;
extern int32_t g_RenderPass_00789498;  // 0: draw everything, else only what belongs to this pass
extern Settings_t g_Settings_007604C8;

// The screen, in pixels
extern float g_ScreenWidth_0075A934;
extern float g_ScreenHeight_0075A938;
// From the 0..1 screen to the part of it that is used
extern float g_ScreenScaleY_0077D780;
extern float g_ScreenScaleX_0077D784;
extern float g_ScreenOffsetY_0077E7F8;
extern float g_ScreenOffsetX_0077E7FC;

// The display mode to change to
extern uint8_t g_ModeChangePending_0079BED4;
extern int32_t g_PendingWidth_0079BED8;
extern int32_t g_PendingHeight_0079BEDC;
extern int32_t g_PendingRefreshRate_0079BEE0;
extern int32_t g_PendingMultisample_0079BEE4;

// Fog patches waiting to be drawn
extern ImVertex_t g_FogVertices_00794A78[kMaxFogVertices];  // colours are 0xAABBGGRR here
extern uint16_t g_FogIndices_00795138[kMaxFogIndices];
extern uint32_t g_NumFogIndices_00795378;
extern int32_t g_NumFogVertices_0079537C;

// The immediate batch (CIm_t is all static)
extern float g_ImRotation_0079D0E8;
extern ImVertex_t* g_ImVertices_0079D0F4;
extern ImVertex_t* g_ImNextVertex_0079D0F8;
extern uint32_t g_ImMaxVertices_0079D0FC;
extern void* g_ImTexture_0079D100;
extern const Matrix* g_ImMatrix_0079D104;
extern uint32_t g_ImPrimitive_0079D10C;

// Current render states
extern uint32_t g_CurrentFogColour_006DA274;
extern int32_t g_SourceBlend_006DA28C;
extern int32_t g_DestBlend_006DA290;
extern int32_t g_AlphaFunctions_006DA294[2];
extern int32_t g_AlphaState17_006DA29C;
extern uint8_t g_AlphaBlendEnabled_006DA2A0;
extern uint8_t g_ColourWriteEnabled_006DA2A1;
extern uint8_t g_DepthWriteEnabled_006DA2A2;
extern uint8_t g_DepthTestEnabled_006DA2A3;
extern int32_t g_ShadeMode_006DA2A4;
extern int32_t g_TextureAddress_006DA2A8;
extern int32_t g_DepthFunction_006DA2AC;
extern int32_t g_CullMode_006DA2B0;
extern int32_t g_StencilFail_006DA2B4;
extern int32_t g_StencilDepthFail_006DA2B8;
extern int32_t g_StencilPass_006DA2BC;
extern int32_t g_StencilFunction_006DA2C0;
extern int32_t g_StencilWriteMask_006DA2C4;
extern int32_t g_State43_006DA2C8;
extern uint8_t g_FogEnabled_0079D661;
extern uint8_t g_AlphaTestEnabled_0079D662;
extern int32_t g_FogMode_0079D664;
extern uint8_t g_AlphaReferences_0079D668[2];
extern uint8_t g_LightingEnabled_0079D66B;
extern float g_DepthBias_0079D66C;
extern uint8_t g_StencilEnabled_0079D670;
extern uint8_t g_State42_0079D671;
extern int32_t g_StencilReference_0079D674;

void CIm_t_Flush3D_00608AD0();
int32_t GetRenderState_0060B790(int32_t state, void* value);
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
}

// ---------------------------------------------------------------------------------------------
// Shadows

// Finds the entities near the point the camera looks at that throw a shadow, at most ten, sets up
// a shadow for each, nearest first, and frees the shadows that are left over.
// @fn 0x005C0550 void(ecx)
extern "C" void EntityShadowManager_CollectCasters_005C0550(EntityShadowManager* self)
{
    self->numVolumes = 0;

    // Around a point 15 units in front of the camera
    Vec4 ahead = AT(Vec4, &((Frame_t*)g_Camera_00789488->frame)->local, 0x20);
    Vec3_Scale_0060D860(&ahead, &ahead, 15.0f);
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&centre, &AT(Vec4, &((Frame_t*)g_Camera_00789488->frame)->local, 0x30), &ahead);
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &centre, 18.0f);

    self->numCasters = 0;
    EntityList_t entities;
    entities.begin = nullptr;
    entities.end = nullptr;
    entities.capacityEnd = nullptr;
    entities.iterOwner = nullptr;
    entities.iterPos = nullptr;
    EntityList_t_CollectInSphereFiltered_004E7E50(&entities, &sphere, nullptr);

    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity != nullptr; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (EntityShadowManager_CanCastShadow_005BE150(entity) && !EntityShadowManager_HasCaster_005BE200(self, entity)) {
            self->casters[self->numCasters] = entity;
            self->numCasters++;
            if (self->numCasters >= kMaxShadowCasters) {
                break;
            }
        }
    }
    EntityShadowManager_SortCastersByDistance_005BF430(self);

    uint8_t numUsed = (uint8_t)self->numCasters;
    AT(uint8_t, self, 0x548) = numUsed;
    AT(uint8_t, self, 0x549) = (uint8_t)(kMaxShadowCasters - numUsed);
    for (int32_t i = 0; i < self->numCasters; i++) {
        EntityShadowManager_AddCaster_005BE6E0(self, self->casters[i]);
    }
    for (int32_t i = self->numVolumes; i < kNumShadowVolumes; i++) {
        self->volumes[i].entity = nullptr;
    }

    // The list's destructor
    if (entities.begin != nullptr) {
        Mem_Free_00580EF0(entities.begin);
    }
}

// ---------------------------------------------------------------------------------------------
// Video, meshes and shaders

// Draws the fog patches collected so far with one texture, and empties their buffers.
// @fn 0x005F1D40 void(s0)
extern "C" void FlushTempBuffer_005F1D40(void* texture)
{
    if (g_NumFogVertices_0079537C != 0) {
        uint32_t numIndices = g_NumFogIndices_00795378;
        Matrix world = {};
        world.m[3][3] = 1.0f;
        Matrix_SetIdentity_0057E390(&world);
        SetWorldMatrix_0041D879(&world, 0);
        g_ImPrimitive_0079D10C = kPrimitive_Triangles;
        CIm_t_SetTexture3D_00608A80(texture, nullptr, 0);

        for (uint32_t i = 0; i < numIndices; i++) {
            const ImVertex_t* vertex = &g_FogVertices_00794A78[g_FogIndices_00795138[i]];
            uint32_t colour = vertex->colour;
            CIm_t_AddVertex3D_00608C10(vertex->position.x, vertex->position.y, vertex->position.z, vertex->u, vertex->v,
                                       (uint8_t)colour, (uint8_t)(colour >> 8), (uint8_t)(colour >> 16), (uint8_t)(colour >> 24));
        }
        CIm_t_Flush3D_00608AD0();
    }
    g_NumFogIndices_00795378 = 0;
    g_NumFogVertices_0079537C = 0;
}

// Changes to the display mode asked for in the settings menu. Returns whether there was one.
// @fn 0x00606F50 al()
extern "C" bool CVideo_t_ApplyPendingMode_00606F50()
{
    if (g_ModeChangePending_0079BED4 == 0) {
        return false;
    }
    CharDamage_t_BackupPlayer_005B9730(CharDamage_t_GetInstance_005B8D00());

    // Start from the settings of the device as it is
    DeviceCreationParameters creation;
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_GetCreationParameters), device, &creation);
    DXUTDeviceSettings settings;
    settings.version = 0;
    settings.adapterOrdinal = creation.adapterOrdinal;
    settings.deviceType = creation.deviceType;
    settings.adapterFormat = kD3DFormat_X8R8G8B8;
    settings.behaviourFlags = creation.behaviourFlags;

    void* swapChain;
    device = GetD3DDevice_00404010();
    // The number of the adapter is used as that of the swap chain
    CallStd<int32_t>(VFUNC(device, kDevice_GetSwapChain), device, settings.adapterOrdinal, &swapChain);
    CallStd<int32_t>(VFUNC(swapChain, kSwapChain_GetPresentParameters), swapChain, &settings.present);
    CallStd<uint32_t>(VFUNC(swapChain, kUnknown_Release), swapChain);

    settings.present.backBufferWidth = g_PendingWidth_0079BED8;
    settings.present.backBufferHeight = g_PendingHeight_0079BEDC;
    settings.present.fullScreenRefreshRate = g_Settings_007604C8.fullscreen ? g_PendingRefreshRate_0079BEE0 : 0;
    settings.present.multiSampleType = g_PendingMultisample_0079BEE4;
    DXUTCreateDevice_0040E220(&settings, false, true);
    g_ModeChangePending_0079BED4 = 0;
    return true;
}

static void SetElement(VertexElement* element, int32_t offset, uint8_t type, uint8_t usage, uint8_t usageIndex)
{
    element->stream = 0;
    element->offset = (uint16_t)offset;
    element->type = type;
    element->method = 0;
    element->usage = usage;
    element->usageIndex = usageIndex;
}

// Writes the Direct3D vertex declaration for a mesh's vertex format. Returns the number of
// elements, the closing one included.
// @fn 0x00607070 eax(s0,s1)
extern "C" int32_t BuildVertexDeclaration_00607070(VertexElement* elements, uint32_t format)
{
    SetElement(&elements[0], 0, kDeclType_Float3, kDeclUsage_Position, 0);
    int32_t offset = 0xC;
    int32_t count = 1;
    if ((format & kVertex_SkinnedMask) == kVertex_Skinned) {
        SetElement(&elements[1], 0xC, kDeclType_Float4, kDeclUsage_BlendWeight, 0);
        SetElement(&elements[2], 0x1C, kDeclType_UByte4, kDeclUsage_BlendIndices, 0);
        offset = 0x20;
        count = 3;
    }
    if ((format & kVertex_Normal) != 0) {
        SetElement(&elements[count], offset, kDeclType_Short4N, kDeclUsage_Normal, 0);
        offset += 8;
        count++;
    }
    if ((format & kVertex_Diffuse) != 0) {
        SetElement(&elements[count], offset, kDeclType_Colour, kDeclUsage_Colour, 0);
        offset += 4;
        count++;
    }
    if ((format & kVertex_Specular) != 0) {
        SetElement(&elements[count], offset, kDeclType_Colour, kDeclUsage_Colour, 1);
        offset += 4;
        count++;
    }

    // Two bits per set of texture coordinates tell how many floats it has. The original does not
    // mask them, so a set is only described when the bits of all later sets are zero; else its
    // type is left as it was and it takes no space.
    uint32_t numTexCoords = (format >> 8) & 0xF;
    for (uint32_t i = 0; i < numTexCoords; i++) {
        VertexElement* element = &elements[count];
        uint8_t type = element->type;
        int32_t size = 0;
        switch (format >> ((16 + 2 * i) & 31)) {
        case 0:
            type = kDeclType_Float2;
            size = 8;
            break;
        case 1:
            type = kDeclType_Float3;
            size = 0xC;
            break;
        case 2:
            type = kDeclType_Float4;
            size = 0x10;
            break;
        case 3:
            type = kDeclType_Float1;
            size = 4;
            break;
        }
        SetElement(element, offset, type, kDeclUsage_TexCoord, (uint8_t)i);
        offset += size;
        count++;
    }

    // D3DDECL_END
    SetElement(&elements[count], 0, kDeclType_Unused, 0, 0);
    elements[count].stream = 0xFF;
    return count + 1;
}

// Draws the parts of a piece of the level that belong to the current render pass.
// @fn 0x00607610 void(ecx,s0,s1)
extern "C" void Mesh_t_RenderWorldSector_00607610(Mesh_t* self, MaterialList_t* materials, word_t /*unused*/)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetFVF), device, (uint32_t)0);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetVertexDeclaration), device, self->vertexDeclaration);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetIndices), device, AT(void*, self, 0x88));  // the index buffer
    device = GetD3DDevice_00404010();
    int32_t stride = Mesh_t_GetVertexStride_00607220(self);
    CallStd<int32_t>(VFUNC(device, kDevice_SetStreamSource), device, (uint32_t)0, AT(void*, self, 0x8C), (uint32_t)0, stride);

    MeshPart* parts = &AT(MeshPart, self, kMeshPartsOffset);
    for (uint32_t i = 0; i < (uint32_t)self->numParts; i++) {
        MeshPart* part = &parts[i];
        if (part->numIndices == 0) {
            continue;
        }
        Material_t* material = MaterialList_t_GetMaterial_005C2E30(materials, part->material);
        int32_t pass = (int32_t)SelectShader_006075A0(part, material);
        if (g_RenderPass_00789498 != 0 && pass != g_RenderPass_00789498) {
            continue;
        }

        // Not set by Material_t_SelectShader while an override shader is active
        SavedZWriteState savedZWrite;
        int32_t skinned = (self->formatFlags & kVertex_WeightsMask) == kVertex_Skinned ? 1 : 0;
        Shader* shader = Material_t_SelectShader_005C2900(material, &savedZWrite, skinned, 0);
        CallThis<void>(VFUNC(shader, kShader_BeginPass), shader, 0);
        device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, kDevice_DrawIndexedPrimitive), device, (int32_t)kD3DPrimitive_TriangleList, 0, 0,
                         self->numVertices, (uint32_t)part->firstIndex, (uint32_t)(part->numIndices / 3));
        CallThis<void>(VFUNC(shader, kShader_EndPass), shader);
        Material_t_RestoreZWriteState_005C2640(material, &savedZWrite);
    }
}

// Gives the first samplers the texture filters chosen in the settings: linear, or anisotropic as
// far as the graphics card can.
// @fn 0x00607F90 void(s0)
extern "C" void ApplyTextureStates_00607F90(uint32_t numSamplers)
{
    int32_t magFilter = kD3DFilter_Linear;
    int32_t minFilter = kD3DFilter_Linear;
    int32_t mipFilter = kD3DFilter_Point;
    GetD3DDevice_00404010();  // not used
    const uint8_t* caps = DXUTGetD3D9DeviceCaps_007A6A10();
    uint32_t maxAnisotropy = AT(const uint32_t, caps, 0x6C);
    int32_t quality = g_Settings_007604C8.textureFilter;

    if (maxAnisotropy != 0 && quality > 1) {
        // One more than linear is anisotropic
        uint32_t filterCaps = AT(const uint32_t, caps, 0x40);
        magFilter = (filterCaps & kD3DFilterCaps_MagAnisotropic) != 0 ? kD3DFilter_Linear + 1 : kD3DFilter_Linear;
        minFilter = (filterCaps & kD3DFilterCaps_MinAnisotropic) != 0 ? kD3DFilter_Linear + 1 : kD3DFilter_Linear;
        mipFilter = (filterCaps & kD3DFilterCaps_MipLinear) != 0 ? kD3DFilter_Linear : kD3DFilter_Point;

        float share = (float)((quality - 1) * 0.25);
        uint32_t anisotropy = (uint32_t)(int64_t)((double)share * maxAnisotropy + 0.5);
        for (uint32_t i = 0; i < numSamplers; i++) {
            SetSamplerState_0060BCB0(i, kSampler_MaxAnisotropy, (int32_t)anisotropy);
        }
    }
    for (uint32_t i = 0; i < numSamplers; i++) {
        SetSamplerState_0060BCB0(i, kSampler_MagFilter, magFilter);
        SetSamplerState_0060BCB0(i, kSampler_MinFilter, minFilter);
        SetSamplerState_0060BCB0(i, kSampler_MipFilter, mipFilter);
    }
}

// ---------------------------------------------------------------------------------------------
// The immediate batch

static int32_t BatchVertexCount()
{
    int32_t bytesUsed = (int32_t)((uint8_t*)g_ImNextVertex_0079D0F8 - (uint8_t*)g_ImVertices_0079D0F4);
    return bytesUsed / (int32_t)sizeof(ImVertex_t);
}

// Hands the batch's vertices to Direct3D.
static void DrawBatch(uint32_t numVertices)
{
    int32_t type = kD3DPrimitive_PointList;
    uint32_t count = 0;
    switch (g_ImPrimitive_0079D10C) {
    case kPrimitive_Lines:
        type = kD3DPrimitive_LineList;
        count = numVertices / 2;
        break;
    case kPrimitive_Triangles:
    case kPrimitive_Quads:
        type = kD3DPrimitive_TriangleList;
        count = numVertices / 3;
        break;
    case kPrimitive_TriangleStrip:
        type = kD3DPrimitive_TriangleStrip;
        count = numVertices - 2;
        break;
    case kPrimitive_TriangleFan:
        type = kD3DPrimitive_TriangleFan;
        count = numVertices - 2;
        break;
    }
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetFVF), device, (uint32_t)kD3DFVF_XyzDiffuseTex1);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_DrawPrimitiveUP), device, type, count, g_ImVertices_0079D0F4, (uint32_t)sizeof(ImVertex_t));
}

// Draws the 2D batch. A non-zero low byte of the first argument picks another shader (?). The second
// argument is handed to whichever shader draws the texture (?).
// @fn 0x00608730 void(s0,s1)
extern "C" void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument)
{
    Set2DMode_0060CC00(1);
    uint32_t numVertices = (uint32_t)BatchVertexCount();
    if (numVertices != 0) {
        ShaderManager_t* shaders = ShaderManager_t_GetInstance_0060D7D0();
        bool isSpecial = (uint8_t)useSpecialShader != 0;
        int32_t pass = 0;
        Shader* shader;
        if (g_ImTexture_0079D100 == nullptr && !isSpecial) {
            shader = ShaderManager_t_SetShader_0060D520(shaders, kShader_NoTexture, 0);
        } else {
            if (isSpecial) {
                shader = ShaderManager_t_SetShader_0060D520(shaders, kShader_Special2D, 0);
            } else {
                shader = ShaderManager_t_SetShader_0060D520(shaders, kShader_Texture, 0);
                // A picture of the whole screen has its own pass in override shader 13
                const Texture_t* texture = (const Texture_t*)g_ImTexture_0079D100;
                if (shaders->overrideId == kShaderOverride_13 &&
                    g_Settings_007604C8.screenWidth == (double)(uint32_t)texture->width &&
                    g_Settings_007604C8.screenHeight == (double)(uint32_t)texture->height) {
                    pass = 1;
                }
            }
            CallThis<void>(VFUNC(shader, kShader_SetTexture), shader, g_ImTexture_0079D100);
            CallThis<void>(VFUNC(shader, kShader_Slot15), shader, shaderArgument);
        }
        CallThis<void>(VFUNC(shader, kShader_BeginPass), shader, pass);
        DrawBatch(numVertices);
        CallThis<void>(VFUNC(shader, kShader_EndPass), shader);
    }
    g_ImRotation_0079D0E8 = 0.0f;
    Set2DMode_0060CC00(0);
}

// Moves a point by the batch's matrix, if it has one.
static void TransformToBatch(Vec4* position)
{
    if (g_ImMatrix_0079D104 != nullptr) {
        Vec3_TransformBy_00580410(position, position, g_ImMatrix_0079D104);
    }
}

static void FlushIfFull()
{
    if ((uint32_t)BatchVertexCount() >= g_ImMaxVertices_0079D0FC) {
        CIm_t_Flush3D_00608AD0();
        g_ImNextVertex_0079D0F8 = g_ImVertices_0079D0F4;
    }
}

// Appends a vertex to the 3D batch like CIm_t_AddVertex3D, with the colour in one word: red in the
// lowest byte, alpha in the highest.
// @fn 0x00608CE0 void(s0,s1,s2,s3)
extern "C" void CIm_t_AddVertex3DPacked_00608CE0(const Vec4* point, float u, float v, uint32_t colour)
{
    ImVertex_t* vertex = g_ImNextVertex_0079D0F8;
    Vec4 position = *point;
    TransformToBatch(&position);
    vertex->position.x = position.x;
    vertex->position.y = position.y;
    vertex->position.z = position.z;
    vertex->u = u;
    vertex->v = v;
    // Direct3D wants red and blue the other way round
    vertex->colour = (colour & 0xFF00FF00) | ((colour & 0xFF) << 16) | ((colour >> 16) & 0xFF);
    g_ImNextVertex_0079D0F8++;
    FlushIfFull();
}

// Transforms vertices already copied to the end of the batch, and takes them into it.
static void FinishVertices(int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        const ImVertex_t* vertex = &g_ImNextVertex_0079D0F8[i];
        Vec4 position = {vertex->position.x, vertex->position.y, vertex->position.z, 0.0f};
        TransformToBatch(&position);
        g_ImNextVertex_0079D0F8[i].position.x = position.x;
        g_ImNextVertex_0079D0F8[i].position.y = position.y;
        g_ImNextVertex_0079D0F8[i].position.z = position.z;
    }
    g_ImNextVertex_0079D0F8 += count;
    FlushIfFull();
}

// Appends a triangle of ready-made vertices to the 3D batch.
// @fn 0x00608DB0 void(s0)
extern "C" void CIm_t_AddVertices3D_00608DB0(const ImVertex_t* vertices)
{
    g_ImNextVertex_0079D0F8[0] = vertices[0];
    g_ImNextVertex_0079D0F8[1] = vertices[1];
    g_ImNextVertex_0079D0F8[2] = vertices[2];
    FinishVertices(3);
}

// Appends a quad of four ready-made vertices to the 3D batch, as two triangles.
// @fn 0x00609020 void(s0)
extern "C" void CIm_t_DrawQuadVertices3D_00609020(const ImVertex_t* vertices)
{
    g_ImNextVertex_0079D0F8[0] = vertices[0];
    g_ImNextVertex_0079D0F8[1] = vertices[1];
    g_ImNextVertex_0079D0F8[2] = vertices[2];
    g_ImNextVertex_0079D0F8[3] = vertices[0];
    g_ImNextVertex_0079D0F8[4] = vertices[2];
    g_ImNextVertex_0079D0F8[5] = vertices[3];
    FinishVertices(6);
}

// Adds a 3D triangle with its own texture coordinates and colour at each corner.
// @fn 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
extern "C" int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                                 float u1, float v1, float u2, float v2, float u3, float v3,
                                                 int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                                 int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                                 int32_t r3, int32_t g3, int32_t b3, int32_t a3)
{
    CIm_t_AddVertex3D_00608C10(x1, y1, z1, u1, v1, (uint8_t)r1, (uint8_t)g1, (uint8_t)b1, (uint8_t)a1);
    CIm_t_AddVertex3D_00608C10(x2, y2, z2, u2, v2, (uint8_t)r2, (uint8_t)g2, (uint8_t)b2, (uint8_t)a2);
    CIm_t_AddVertex3D_00608C10(x3, y3, z3, u3, v3, (uint8_t)r3, (uint8_t)g3, (uint8_t)b3, (uint8_t)a3);
    return 1;
}

// Draws the 3D batch, if there is anything in it.
// @fn 0x00608AD0 void()
extern "C" void CIm_t_Flush3D_00608AD0()
{
    uint32_t numVertices = (uint32_t)BatchVertexCount();
    if (numVertices == 0) {
        return;
    }
    ShaderManager_t* shaders = ShaderManager_t_GetInstance_0060D7D0();
    Shader* shader;
    if (g_ImTexture_0079D100 != nullptr) {
        int32_t textureAddress;
        GetRenderState_0060B790(kState_TextureAddress, &textureAddress);
        shader = ShaderManager_t_SetShader_0060D520(shaders, textureAddress != 0 ? kShader_Texture : kShader_TextureClamped, 0);
        CallThis<void>(VFUNC(shader, kShader_SetTexture), shader, g_ImTexture_0079D100);
    } else {
        shader = ShaderManager_t_SetShader_0060D520(shaders, kShader_NoTexture, 0);
    }
    CallThis<void>(VFUNC(shader, kShader_BeginPass), shader, 0);
    DrawBatch(numVertices);
    CallThis<void>(VFUNC(shader, kShader_EndPass), shader);
}

// Reads back a render state. How much is written depends on the state: a whole word, or only one
// byte for some of the switches. Returns 0 for a number that is no state. Some states are known
// but never written to the result.
// @fn 0x0060B790 eax(s0,s1)
extern "C" int32_t GetRenderState_0060B790(int32_t state, void* value)
{
    int32_t* word = (int32_t*)value;
    uint8_t* byte = (uint8_t*)value;
    switch (state) {
    case kState_Texture:
    case kState_Unknown9:
    case kState_FogUnknown24:
    case kState_FogParameter0:
    case kState_FogParameter1:
    case kState_FogParameter2:
    case kState_FogParameter3:
        return 1;
    case kState_TextureAddress:
        *word = g_TextureAddress_006DA2A8;
        return 1;
    case kState_DepthTest:
        *byte = g_DepthTestEnabled_006DA2A3;
        return 1;
    case kState_ShadeMode:
        *word = g_ShadeMode_006DA2A4;
        return 1;
    case kState_DepthWrite:
        *byte = g_DepthWriteEnabled_006DA2A2;
        return 1;
    case kState_SourceBlend:
        *word = g_SourceBlend_006DA28C;
        return 1;
    case kState_DestBlend:
        *word = g_DestBlend_006DA290;
        return 1;
    case kState_AlphaBlend:
        *byte = g_AlphaBlendEnabled_006DA2A0;
        return 1;
    case kState_ColourWrite:
        *byte = g_ColourWriteEnabled_006DA2A1;
        return 1;
    case kState_AlphaTest:
        *word = g_AlphaTestEnabled_0079D662;
        return 1;
    case kState_AlphaFunction0:
        *word = g_AlphaFunctions_006DA294[0];
        return 1;
    case kState_AlphaFunction1:
        *word = g_AlphaFunctions_006DA294[1];
        return 1;
    case kState_Alpha17:
        *word = g_AlphaState17_006DA29C;
        return 1;
    case kState_AlphaReference0:
        *word = g_AlphaReferences_0079D668[0];
        return 1;
    case kState_AlphaReference1:
        *word = g_AlphaReferences_0079D668[1];
        return 1;
    case kState_Fog:
        *word = g_FogEnabled_0079D661;
        return 1;
    case kState_FogColour:
        *(uint32_t*)value = g_CurrentFogColour_006DA274;
        return 1;
    case kState_FogMode:
        *word = g_FogMode_0079D664;
        return 1;
    case kState_Lighting:
        *byte = g_LightingEnabled_0079D66B;
        return 1;
    case kState_DepthBias:
        *(float*)value = g_DepthBias_0079D66C;
        return 1;
    case kState_DepthFunction:
        *word = g_DepthFunction_006DA2AC;
        return 1;
    case kState_Stencil:
        *byte = g_StencilEnabled_0079D670;
        return 1;
    case kState_StencilFail:
        *word = g_StencilFail_006DA2B4;
        return 1;
    case kState_StencilDepthFail:
        *word = g_StencilDepthFail_006DA2B8;
        return 1;
    case kState_StencilPass:
        *word = g_StencilPass_006DA2BC;
        return 1;
    case kState_StencilFunction:
        *word = g_StencilFunction_006DA2C0;
        return 1;
    case kState_StencilReference:
        *word = g_StencilReference_0079D674;
        return 1;
    case kState_StencilWriteMask:
        *word = g_StencilWriteMask_006DA2C4;
        return 1;
    case kState_CullMode:
        *word = g_CullMode_006DA2B0;
        return 1;
    case kState_Unknown42:
        *byte = g_State42_0079D671;
        return 1;
    case kState_Unknown43:
        *byte = g_State43_006DA2C8 != 0;
        return 1;
    default:
        return 0;
    }
}

// Draws a picture that faces the camera, showing the given part of its texture.
// @fn 0x00609B00 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11)
extern "C" void CIm_t_DrawBillboard_00609B00(const Vec4* position, const Vec2* size, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                             float u1, float v1, float u2, float v2, void* texture, Camera_t* camera)
{
    Vec4 a, b, c, d;
    CIm_t_ComputeBillboardCorners_006096B0(camera, position, size, &a, &b, &c, &d);
    CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);
    CIm_t_DrawTriangle3D_00608F20(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z,
                                  u2, v1, u1, v1, u2, v2,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
    CIm_t_DrawTriangle3D_00608F20(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z,
                                  u1, v1, u1, v2, u2, v2,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
    CIm_t_Flush3D_00608AD0();
}

// Draws a picture that faces the camera, with its whole texture.
// @fn 0x0060A040 void(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void CIm_t_DrawBillboardUV_0060A040(const Vec4* position, const Vec2* size, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                               void* texture, Camera_t* camera)
{
    Vec4 a, b, c, d;
    CIm_t_ComputeBillboardCorners_006096B0(camera, position, size, &a, &b, &c, &d);
    CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);
    CIm_t_DrawTriangle3D_00608F20(a.x, a.y, a.z, b.x, b.y, b.z, d.x, d.y, d.z,
                                  1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
    CIm_t_DrawTriangle3D_00608F20(b.x, b.y, b.z, c.x, c.y, c.z, d.x, d.y, d.z,
                                  0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
    CIm_t_Flush3D_00608AD0();
}

// Draws a 2D triangle of one colour, in coordinates of the whole screen or of the used part of it.
// @fn 0x0060A2B0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11:b)
extern "C" void CIm_t_DrawTriangle2DScaled_0060A2B0(float x1, float y1, float x2, float y2, float x3, float y3,
                                                    int32_t red, int32_t green, int32_t blue, int32_t alpha, void* texture, bool scaled)
{
    if (scaled) {
        double scaleX = g_ScreenScaleX_0077D784;
        double scaleY = g_ScreenScaleY_0077D780;
        double offsetX = g_ScreenOffsetX_0077E7FC;
        double offsetY = g_ScreenOffsetY_0077E7F8;
        x1 = (float)(scaleX * x1 + offsetX);
        y1 = (float)(scaleY * y1 + offsetY);
        x2 = (float)(scaleX * x2 + offsetX);
        y2 = (float)(scaleY * y2 + offsetY);
        x3 = (float)(scaleX * x3 + offsetX);
        y3 = (float)(scaleY * y3 + offsetY);
    }
    CIm_t_BeginTriangles2D_006099A0(texture);
    CIm_t_DrawTriangle2DColour_006099B0(x1, y1, x2, y2, x3, y3, red, green, blue, alpha);
    CIm_t_Flush2DDefault_00608990();
}

// Adds a sprite with its own texture coordinates and colour at each corner. Returns whether it
// was added.
// @fn 0x0060AD50 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
extern "C" int32_t CIm_t_AddSpriteUV_0060AD50(float x, float y, float width, float height,
                                              float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4,
                                              int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                              int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                              int32_t r3, int32_t g3, int32_t b3, int32_t a3,
                                              int32_t r4, int32_t g4, int32_t b4, int32_t a4)
{
    return CIm_t_AddSpriteQuad_0060A3B0(x, y, width, height, u1, v1, u2, v2, u3, v3, u4, v4,
                                        r1, g1, b1, a1, r2, g2, b2, a2, r3, g3, b3, a3, r4, g4, b4, a4);
}

// Draws the outline of a rectangle, its lines a number of pixels thick.
// @fn 0x0060B030 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b)
extern "C" void CIm_t_DrawRectOutline_0060B030(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                               int32_t thickness, bool adjustForAspect)
{
    if (adjustForAspect) {
        AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
    }
    double pixels = (float)thickness;
    float lineWidth = (float)(pixels / g_ScreenWidth_0075A934);
    float lineHeight = (float)(pixels / g_ScreenHeight_0075A938);
    float bothLines = (float)((double)lineWidth + lineWidth);

    // Left, bottom, top, right
    CIm_t_DrawSprite_0042041B(x, y, lineWidth, height, red, green, blue, alpha, nullptr, false, 0, 0);
    CIm_t_DrawSprite_0042041B((float)((double)lineWidth + x), (float)((double)y + height - lineHeight),
                              (float)((double)width - bothLines), lineHeight, red, green, blue, alpha, nullptr, false, 0, 0);
    CIm_t_DrawSprite_0042041B((float)((double)lineWidth + x), y,
                              (float)((double)width - bothLines), lineHeight, red, green, blue, alpha, nullptr, false, 0, 0);
    CIm_t_DrawSprite_0042041B((float)((double)x + width - lineWidth), y, lineWidth, height, red, green, blue, alpha, nullptr, false, 0, 0);
}

// Covers the screen with horizontal lines: two of every four pixels.
// @fn 0x0060B530 void(s0,s1,s2,s3)
extern "C" void CIm_t_DrawScanlines_0060B530(int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    SetAlphaBlendDefault_006094B0();
    for (float y = 0.0f; g_ScreenHeight_0075A938 > y; y = (float)((double)y + 4.0)) {
        CIm_t_DrawLine2D_0060AF80(0.0f, y, g_ScreenWidth_0075A934, y, red, green, blue, alpha, 0);
        float next = (float)((double)y + 1.0);
        CIm_t_DrawLine2D_0060AF80(0.0f, next, g_ScreenWidth_0075A934, next, red, green, blue, alpha, 0);
    }
}
