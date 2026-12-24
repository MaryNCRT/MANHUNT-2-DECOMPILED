// Light entities' fades and flicker, the box test against the view frustum, the triangles that
// receive a character's shadow and how the shadow texture is laid on them, and drawing a mesh.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/Mesh_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/ShadowVolume_t.h"
#include "mh2/classes/Texture_t.h"

// Byte offsets in the vtables of the Direct3D 9 interfaces
enum {
    kUnknown_Release = 0x8,
    kBuffer_Lock = 0x2C,
    kBuffer_Unlock = 0x30,
    kTexture_GetSurfaceLevel = 0x48,
    kDevice_CreateVertexBuffer = 0x68,
    kDevice_CreateIndexBuffer = 0x6C,
    kDevice_SetRenderTarget = 0x94,
    kDevice_GetRenderTarget = 0x98,
    kDevice_SetDepthStencilSurface = 0x9C,
    kDevice_GetDepthStencilSurface = 0xA0,
    kDevice_Clear = 0xAC,
    kDevice_GetViewport = 0xC0,
    kDevice_SetScissorRect = 0x12C,
    kDevice_DrawIndexedPrimitive = 0x148,
    kDevice_CreateVertexDeclaration = 0x158,
    kDevice_SetVertexDeclaration = 0x15C,
    kDevice_SetFVF = 0x164,
    kDevice_SetStreamSource = 0x190,
    kDevice_SetIndices = 0x1A0,
};

enum {
    kClear_TargetAndDepth = 3,
    kFormat_Index16 = 101,
    kPool_Managed = 1,
    kPrimitive_TriangleList = 4,
    kDeclType_Colour = 4,
    kDeclUsage_Colour = 10,
};

// Byte offsets in vtables of the game's own classes
enum {
    kPed_GetHeadPosition = 0x74,
    kShader_Begin = 0x2C,  // (?)
    kShader_End = 0x30,    // (?)
};

enum {
    kMaxNearLights = 10,
    kLightType_Directional = 0,
    kLightType_None = 6,
    kLight_AffectsAll = 3,  // Light_t::flags: 1 objects, 2 map
    kEffect_Flicker = 2,    // CEntityLight::effectType
    kEffect_Strobe = 3,
    kEffectForever = -1,
};

enum { kNumFrustumPlanes = 6 };
enum { kFrustumOutside = 0, kFrustumInside = 1, kFrustumIntersects = 2 };

enum {
    kMaxShadowTriangles = 800,
    kMaxSpareVertices = 50,
    kMaxShadowAlpha = 0x7F,
    kBone_ShadowHeight = 0x415,  // the bone whose height is taken for the floor's (?)
    kClass_Player = 0x20F,
    kBodyState_FirstLying = 0x4C,  // (?)
    kBodyState_LastLying = 0x4E,   // (?)
};

enum {
    kVertex_SkinnedMask = 0xE,  // Mesh_t::formatFlags
    kVertex_Skinned = 0xE,
    kMaxVertexElements = 65,
    kOpaqueAlpha = 0xFA,  // anything below is drawn blended
};

// A corner of a shadow's triangles
struct ShadowVertex {
    float u, v;
    uint32_t colour;  // 0xAARRGGBB
    float x, y, z;
};
MH2_SIZE(ShadowVertex, 0x18);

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

// The piece of a mesh that is drawn with one material; these follow the mesh's header.
struct MeshPart {
    uint8_t unk_0[0x18];
    uint16_t numIndices;
    uint16_t material;
    uint16_t firstIndex;
    uint16_t isBlended;  // some vertex is see-through
    uint8_t unk_20[0xC];
};
MH2_SIZE(MeshPart, 0x2C);

// The depth write setting a material replaced, so it can be put back after drawing.
struct SavedZWriteState {
    bool isChanged;
    uint8_t zWrite;
};

struct ScissorRect {
    int32_t left, top, right, bottom;
};

extern "C" {
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_MaxLightDistance_0069E174;
extern CEntityLight* g_NearLights_00759108[kMaxNearLights];
extern float g_NearLightDistances_00759130[kMaxNearLights];
extern uint32_t g_NumNearLights_0075915C;
extern Vec4 g_LightViewPoint_00759164;  // four units in front of the camera

extern Vec4 g_FrustumPlanes_0077E718[kNumFrustumPlanes];
extern Vec4 g_CameraVector_0077D770;  // here: the camera's position, negated
extern MaterialType_t g_MaterialTypes_0077E918[];  // material id to material type

extern int32_t g_ShadowQuality_007604E8;
extern uint32_t g_ShadowMapSize_007604F0;
extern Vec4 g_ShadowVertices_0077EBD8[kMaxShadowTriangles * 3];  // seen from the light
extern uint8_t g_SavedViewport_007881D8[0x18];                  // D3DVIEWPORT9
extern void* g_SavedRenderTarget_007881F4;                      // IDirect3DSurface9
extern void* g_SavedDepthStencil_007881F8;                      // IDirect3DSurface9
extern Vec4 g_SavedCameraVector_007881FC;
extern Matrix g_ShadowViewMatrix_00788B80;
extern uint32_t g_ShadowViewMatrixGuard_00788BC0;
extern int32_t g_RenderPass_00789498;  // 0: draw everything, else only what belongs to this pass

// @abi 0x00401000 eax()
uint32_t Random_00401000();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x00414A50 eax(ecx)
void* Vec4Zero_00414A50(void* self);

// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);
// @abi 0x0052D490 void(ecx)
void CEntityLight_TurnOff_0052D490(CEntityLight* self);
// @abi 0x0052D570 void(ecx)
void CEntityLight_AddToChangedList_0052D570(CEntityLight* self);

// @abi 0x00415CA0 eax(s0,s1,s2)
const Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* source);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x005804B0 void(s0,s1,s2,s3)
void TransformPoints_005804B0(Vec4* out, const Vec4* in, uint32_t count, const Matrix* matrix);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// Bone nodes are frames.
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);

// @abi 0x00403076 eax()
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
// @abi 0x005BE3E0 eax(ecx,s0)
Frame_t* EntityShadowManager_GetLightFrame_005BE3E0(EntityShadowManager* self, int32_t index);
// @abi 0x005BE3F0 eax(ecx,s0)
Camera_t* EntityShadowManager_GetLightCamera_005BE3F0(EntityShadowManager* self, int32_t index);
// @abi 0x005BC5A0 al(ecx)
bool MaterialType_t_ReceivesShadow_005BC5A0(const MaterialType_t* self);
// @abi 0x005BCC80 al(ecx,s0,s1,s2)
bool ShadowVolume_t_IsTriangleInRange_005BCC80(ShadowVolume_t* self, const Vec4* a, const Vec4* b, const Vec4* c);
// @abi 0x005BC9E0 void(ecx)
void ShadowVolume_t_ResetVertexColours_005BC9E0(ShadowVolume_t* self);
void Sub_00636DE0();

// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// Returns the word at +2C, here a texture's Direct3D object; shared by every such getter.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(void* self);
// @abi 0x0060BE00 void(s0,s1,s2,s3,s4,s5)
void SetViewport_0060BE00(float x, float y, float width, float height, float minZ, float maxZ);
// @abi 0x0060CBC0 void(s0)
void SetProjectionMatrix_0060CBC0(const Matrix* projection);
// @abi 0x0060CB30 void(s0)
void SetViewMatrix_0060CB30(const Matrix* view);
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);

// @abi 0x00607220 eax(ecx)
int32_t Mesh_t_GetVertexStride_00607220(Mesh_t* self);
// @abi 0x00607070 eax(s0,s1)
int32_t BuildVertexDeclaration_00607070(VertexElement* elements, uint32_t format);
// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Returns the word at +C, here ShaderManager_t::shaders[1], the skinned one (?); shared by such getters.
// @abi 0x00426330 eax(ecx)
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
// @abi 0x00607AF0 al(ecx,s0,s1)
bool Shader_SetBoneMatrices_00607AF0(Shader* self, const Matrix* bones, uint32_t count);
// @abi 0x005C2E30 eax(ecx,s0)
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
// @abi 0x006075A0 eax(s0,s1)
uint32_t SelectShader_006075A0(const void* meshPart, const Material_t* material);
// @abi 0x005C2900 eax(ecx,s0,s1,s2)
Shader* Material_t_SelectShader_005C2900(Material_t* self, SavedZWriteState* saved, int32_t skinned, uint32_t flags);
// @abi 0x005C2640 void(ecx,s0)
void Material_t_RestoreZWriteState_005C2640(Material_t* self, SavedZWriteState* saved);
}

// ---------------------------------------------------------------------------------------------
// Light entities

static inline Light_t* LightOf(CEntityLight* self) { return (Light_t*)self->light; }
static inline uint32_t& EffectTimer(CEntityLight* self) { return AT(uint32_t, self, 0x1D8); }
static inline uint32_t& FadeOutElapsed(CEntityLight* self) { return AT(uint32_t, self, 0x1EC); }
static inline bool& EffectToggle(CEntityLight* self) { return AT(bool, self, 0x229); }

// The time of this frame in milliseconds, at least 1.
static inline uint32_t FrameTime()
{
    return g_FrameDeltaMs_006ECE5C > 0 ? g_FrameDeltaMs_006ECE5C : 1;
}

// How long the light stays in one state; lights that light nothing use the "off" time.
static inline uint32_t EffectInterval(CEntityLight* self)
{
    return (uint32_t)((LightOf(self)->flags & kLight_AffectsAll) != 0 ? self->flickerOnTime : self->flickerOffTime);
}

static void ToggleEffect(CEntityLight* self)
{
    EffectToggle(self) = !EffectToggle(self);
    CEntityLight_AddToChangedList_0052D570(self);
    EffectTimer(self) = 0;
}

// Moves the light's fade in or out and its flicker or strobe effect on by one frame.
// @fn 0x0052DDA0 void(ecx)
extern "C" void CEntityLight_UpdateEffect_0052DDA0(CEntityLight* self)
{
    if (self->fadingIn) {
        float* current = LightOf(self)->colour;
        self->fadeInElapsed += FrameTime();
        if (self->fadeInElapsed < self->fadeInTime) {
            float fraction = (float)((double)self->fadeInElapsed / (double)self->fadeInTime);
            for (int32_t i = 0; i < 3; i++) {
                current[i] = (float)((double)self->colour[i] * fraction);
            }
        } else {
            self->fadeInElapsed = 0;
            CEntityLight_SetColour_00403201(self, (const Vec4*)self->colour);
            self->fadingIn = false;
            if (self->fadeContinuously) {
                CEntityLight_TurnOff_0052D490(self);
            }
        }
        CEntityLight_AddToChangedList_0052D570(self);
    }

    if (self->fadingOut) {
        float* current = LightOf(self)->colour;
        float numSteps = (float)((double)self->fadeOutTime / (double)FrameTime());
        if (numSteps != 0.0f) {
            for (int32_t i = 0; i < 3; i++) {
                if (self->colour[i] != 0.0f) {
                    current[i] = (float)(current[i] - (double)self->colour[i] / numSteps);
                }
            }
        }
        for (int32_t i = 0; i < 3; i++) {
            if (current[i] < 0.0f) {
                current[i] = 0.0f;
            }
        }

        if (FadeOutElapsed(self) < self->fadeOutTime) {
            FadeOutElapsed(self) += FrameTime();
        } else {
            FadeOutElapsed(self) = 0;
            self->isOn = false;
            if (self->coneEffect != nullptr) {
                AT(bool, self->coneEffect, 0) = false;
            }
            CEntityLight_SetColour_00403201(self, (const Vec4*)self->colour);
            self->fadingOut = false;
            if (self->fadeContinuously) {
                CEntityLight_TurnOn_0052D410(self);
            }
        }
        CEntityLight_AddToChangedList_0052D570(self);
    }

    if (self->effectType == 0 || self->effectTimeLeft == 0) {
        return;
    }
    EffectTimer(self) += FrameTime();
    if (self->effectType == kEffect_Flicker) {
        uint32_t interval = EffectInterval(self);
        // Past the interval for certain, before it by chance: about once in 35 frames.
        if (EffectTimer(self) > interval || Random_00401000() % interval < interval / 35) {
            ToggleEffect(self);
        }
    } else if (self->effectType == kEffect_Strobe) {
        if (EffectTimer(self) > EffectInterval(self)) {
            ToggleEffect(self);
        }
    }

    if (self->effectDuration != kEffectForever) {
        self->effectTimeLeft = (int32_t)((uint32_t)self->effectTimeLeft - FrameTime());
        if (self->effectTimeLeft <= 0) {
            EffectTimer(self) = 0;
            self->effectTimeLeft = 0;
            if (self->switchOffAfterDuration) {
                CEntityLight_TurnOff_0052D490(self);
            }
        }
    }
}

// Puts the light in the list of the nearest lights of this frame if it is on and near enough.
// Lights with a searchlight cone always get in, if need be in place of the furthest light.
// @fn 0x0052E2F0 void(ecx)
extern "C" void CEntityLight_PreRender_0052E2F0(CEntityLight* self)
{
    Light_t* light = LightOf(self);
    int32_t type = light != nullptr ? light->type : (int32_t)kLightType_None;
    if (type == kLightType_Directional || type == kLightType_None) {
        return;
    }
    light->flags = 0;
    if (self->light == nullptr || !self->isRealLight) {
        return;
    }

    if (self->wasOn != self->isOn) {
        CEntityLight_AddToChangedList_0052D570(self);
    }
    self->wasOn = self->isOn;
    if (!self->isOn) {
        return;
    }

    Vec4 toLight;
    const float* position = ((Clump_t*)self->clump)->rootFrame->local.m[3];
    float distance = Vec3_Length_0060DA40(Vec3Sub_00415CA0(&toLight, &g_LightViewPoint_00759164, position));
    if (!(g_MaxLightDistance_0069E174 > distance) && !self->hasSearchlightCone) {
        return;
    }

    uint32_t count = g_NumNearLights_0075915C;
    if (count < kMaxNearLights) {
        g_NearLights_00759108[count] = self;
        g_NearLightDistances_00759130[count] = distance;
        g_NumNearLights_0075915C = count + 1;
        return;
    }

    int32_t furthest = 0;
    float furthestDistance = g_NearLightDistances_00759130[0];
    for (int32_t i = 1; i < kMaxNearLights; i++) {
        if (furthestDistance < g_NearLightDistances_00759130[i]) {
            furthestDistance = g_NearLightDistances_00759130[i];
            furthest = i;
        }
    }
    if (furthestDistance > distance || self->hasSearchlightCone) {
        g_NearLights_00759108[furthest] = self;
        g_NearLightDistances_00759130[furthest] = distance;
    }
}

// ---------------------------------------------------------------------------------------------
// View frustum

static inline float Abs(float value) { return (float)fabs(value); }

// Tests a box (lowest corner, then highest, four floats each) against the view frustum:
// 0 outside, 1 inside, 2 partly inside.
// @fn 0x005B87B0 eax(s0)
extern "C" int32_t Camera_t_TestBoxFrustum_005B87B0(const float* bounds)
{
    Vec4 lowest = *(const Vec4*)&bounds[0];
    Vec4 highest = *(const Vec4*)&bounds[4];
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, &highest, &lowest);
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&centre, &sum, 0.5f);
    highest = *(const Vec4*)&bounds[4];
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&half, &highest, &centre);
    centre.w = 1.0f;

    float smallest = half.y > half.x ? half.x : half.y;
    smallest = half.z > smallest ? smallest : half.z;

    int32_t result = kFrustumInside;
    for (int32_t i = 0; i < kNumFrustumPlanes; i++) {
        const Vec4* plane = &g_FrustumPlanes_0077E718[i];
        float dot = Vec3_Dot_0060D8E0(plane, &centre);
        float distance = (float)((double)plane->w + dot);
        if (result == kFrustumIntersects && distance > -1e-5f) {
            continue;
        }
        float absDistance = Abs(distance);
        if (smallest >= absDistance) {
            result = kFrustumIntersects;
            continue;
        }
        // How far the box reaches towards the plane
        double reach = (double)Abs(plane->x * half.x) + Abs(plane->y * half.y) + Abs(plane->z * half.z);
        if (reach >= absDistance) {
            result = kFrustumIntersects;
        } else if (distance <= -1e-5f) {
            return kFrustumOutside;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------------------------
// Shadow volumes: the shadow of one entity from one light

static inline Vec4* Row(Matrix* matrix, int32_t row) { return (Vec4*)matrix->m[row]; }

static inline void UpdateFrame(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// One column of the shadow's texture matrix: from an axis of the light's camera to 0..1 across
// the width of its view.
static void SetTextureColumn(Matrix* out, int32_t column, Matrix* world, float viewSize)
{
    Vec4 axis = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 skew = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&axis, Row(world, column), (float)(-0.5 / viewSize));
    Vec3_Scale_0060D860(&skew, Row(world, 2), 0.0f);
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, &axis, &skew);
    out->m[0][column] = sum.x;
    out->m[1][column] = sum.y;
    out->m[2][column] = sum.z;
    out->m[3][column] = (float)(0.5 - (Vec3_Dot_0060D8E0(Row(world, 3), &sum) + 0.0));
}

// Makes the matrix that turns a point in the world into its place in the shadow texture (x and y)
// and its depth from the light (z). The last column is left alone.
// @fn 0x005BCA10 eax(s0,s1)
extern "C" Matrix* ShadowVolume_t_BuildTextureMatrix_005BCA10(Camera_t* camera, Matrix* out)
{
    Frame_t* frame = (Frame_t*)camera->frame;
    Matrix world = {};
    world.m[3][3] = 1.0f;
    UpdateFrame(frame);
    Matrix_t_operatorAssign_004ADEE0(&world, &frame->world);

    SetTextureColumn(out, 0, &world, camera->viewWindow.x);
    SetTextureColumn(out, 1, &world, camera->viewWindow.y);
    out->m[0][2] = world.m[2][0];
    out->m[1][2] = world.m[2][1];
    out->m[2][2] = world.m[2][2];
    out->m[3][2] = -Vec3_Dot_0060D8E0(Row(&world, 3), Row(&world, 2));
    return out;
}

// The triangles of the level that a ped keeps from around it
static inline const Vec4* NearVertices(const CPed* ped) { return AT(const Vec4*, ped, 0x288); }  // three each
static inline const Vec4* NearNormals(const CPed* ped) { return AT(const Vec4*, ped, 0x28C); }
static inline const int16_t* NearMaterials(const CPed* ped) { return AT(const int16_t*, ped, 0x290); }
static inline int32_t NumNearTriangles(const CPed* ped) { return AT(int32_t, ped, 0x298); }
static inline bool NearTrianglesChanged(const CPed* ped) { return AT(bool, ped, 0x29D); }  // (?)

static inline bool ReceivesShadow(const CPed* ped, int32_t triangle)
{
    return MaterialType_t_ReceivesShadow_005BC5A0(&g_MaterialTypes_0077E918[NearMaterials(ped)[triangle]]);
}

static inline bool IsLyingState(int32_t bodyState)
{
    return bodyState >= kBodyState_FirstLying && bodyState <= kBodyState_LastLying;
}

static void AddTriangle(ShadowVolume_t* self, int16_t* triangles, int32_t triangle)
{
    int32_t count = self->triangleCount;
    if (count < kMaxShadowTriangles) {
        triangles[count] = (int16_t)triangle;
        self->triangleCount = count + 1;
    }
}

// Makes the volume's arrays fit its triangles: they grow when too small and shrink when more
// than 50 vertices would be left over.
static void ResizeGeometry(ShadowVolume_t* self)
{
    int32_t numVertices = self->triangleCount * 3;
    if (numVertices <= self->vertexCapacity && self->vertexCapacity - numVertices <= kMaxSpareVertices) {
        return;
    }
    // The positions come from new[], which keeps the count in the word before them.
    if (self->positions != nullptr) {
        Mem_Free_00580EF0((uint8_t*)self->positions - 4);
    }
    self->positions = nullptr;
    Mem_Free_00580EF0(self->vertices);
    self->vertices = nullptr;
    if (numVertices <= 0) {
        return;
    }
    Vec4* positions = nullptr;
    int32_t* memory = (int32_t*)Mem_Alloc_00580ED0((uint32_t)numVertices * sizeof(Vec4) + 4);
    if (memory != nullptr) {
        memory[0] = numVertices;
        positions = (Vec4*)(memory + 1);
        VectorConstructorIterator_004149D0(positions, sizeof(Vec4), numVertices, (void*)&Vec4Zero_00414A50);
    }
    self->positions = positions;
    self->vertices = Mem_Alloc_00580ED0((uint32_t)numVertices * sizeof(ShadowVertex));
    self->vertexCapacity = numVertices;
}

// Copies the chosen triangles of the ped into the volume.
static void StoreTriangles(ShadowVolume_t* self, const CPed* ped, const int16_t* triangles)
{
    if (self->triangleCount == 0) {
        return;
    }
    ResizeGeometry(self);
    Vec4* position = (Vec4*)self->positions;
    ShadowVertex* vertex = (ShadowVertex*)self->vertices;
    ShadowVolume_t_ResetVertexColours_005BC9E0(self);
    for (int32_t i = 0; i < self->triangleCount; i++) {
        for (int32_t corner = 0; corner < 3; corner++) {
            *position = NearVertices(ped)[triangles[i] * 3 + corner];
            vertex->x = position->x;
            vertex->y = position->y;
            vertex->z = position->z;
            position++;
            vertex++;
        }
    }
}

// Collects the triangles near the entity that face the light, take shadows and are in range.
// @fn 0x005BCDD0 void(ecx)
extern "C" void ShadowVolume_t_CollectTriangles_005BCDD0(ShadowVolume_t* self)
{
    int16_t triangles[kMaxShadowTriangles];
    const CPed* ped = (const CPed*)self->entity;
    int32_t index = self->index;
    Frame_t* lightFrame =
        EntityShadowManager_GetLightFrame_005BE3E0(EntityShadowManager_GetInstance_00403076(), index);
    const Vec4* lightDirection = Row(&lightFrame->local, 2);

    self->triangleCount = 0;
    for (int32_t i = 0; i < NumNearTriangles(ped); i++) {
        if (Vec3_Dot_0060D8E0(lightDirection, &NearNormals(ped)[i]) > -0.05000000074505806) {
            continue;
        }
        const Vec4* corners = &NearVertices(ped)[i * 3];
        if (ReceivesShadow(ped, i)
            && ShadowVolume_t_IsTriangleInRange_005BCC80(self, &corners[0], &corners[1], &corners[2])) {
            AddTriangle(self, triangles, i);
        }
    }
    StoreTriangles(self, ped, triangles);
}

// For a shadow from straight above: collects the triangles near the entity that face upwards,
// take shadows and are not wholly above its feet.
// @fn 0x005BD0B0 void(ecx)
extern "C" void ShadowVolume_t_CollectFloorTriangles_005BD0B0(ShadowVolume_t* self)
{
    int16_t triangles[kMaxShadowTriangles];
    CPed* ped = (CPed*)self->entity;
    int32_t index = self->index;
    EntityShadowManager_GetLightFrame_005BE3E0(EntityShadowManager_GetInstance_00403076(), index);  // not used

    Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, kBone_ShadowHeight);
    float height = ((CEntity*)self->entity)->boundCentre.y;
    if (bone != nullptr) {
        UpdateFrame(bone);
        height = bone->world.m[3][1];
    }
    float drop = 0.0f;
    if (!IsLyingState(ped->m_pBodyAnim->currentState)) {
        const CTypeData* typeData = (const CTypeData*)((CEntity*)self->entity)->typeData;
        drop = (float)(typeData->boundHalfExtents.y * 0.5);
    }
    float floorHeight = (float)((double)height - drop);

    self->triangleCount = 0;
    for (int32_t i = 0; i < NumNearTriangles(ped); i++) {
        const Vec4* normal = &NearNormals(ped)[i];
        // The original makes both tests; the first is part of the second.
        if (normal->y < 0.05000000074505806 || normal->y < 0.10000000149011612) {
            continue;
        }
        const Vec4* corners = &NearVertices(ped)[i * 3];
        if (corners[0].y > floorHeight && corners[1].y > floorHeight && corners[2].y > floorHeight) {
            continue;
        }
        if (ReceivesShadow(ped, i)) {
            AddTriangle(self, triangles, i);
        }
    }
    StoreTriangles(self, ped, triangles);
}

// Brings the volume up to date with its entity: collects the triangles again if needed, and once
// the entity has moved works out where they lie in the shadow texture and how dark they are.
// @fn 0x005BDBD0 void(ecx)
extern "C" void ShadowVolume_t_UpdateProjection_005BDBD0(ShadowVolume_t* self)
{
    bool found;  // never looked at
    void* entity = self->entity;
    Vec4 position = *CallThis<const Vec4*>(VFUNC(entity, kPed_GetHeadPosition), entity, &found, (int32_t)1);
    CPed* ped = (CPed*)self->entity;
    if (!(ped->boundCentre.y < position.y)) {
        position.y = ped->boundCentre.y;
    }

    bool isRebuilt = false;
    if (NearTrianglesChanged(ped) || self->isDirty || IsLyingState(ped->m_pBodyAnim->currentState)) {
        self->triangleCount = 0;
        *(Vec4*)self->position = position;
        isRebuilt = true;
        if (self->isFromAbove) {
            ShadowVolume_t_CollectFloorTriangles_005BD0B0(self);
        } else {
            ShadowVolume_t_CollectTriangles_005BCDD0(self);
        }
    }

    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, &position, (const Vec4*)self->lastPosition);
    float movedSquared = Vec3_LengthSquared_0060DA30(&moved);
    if (((CEntity*)self->entity)->classFlags == kClass_Player) {
        movedSquared = (float)(movedSquared * 4.0);
    }
    bool isJittering = ped->jitterEffect != nullptr;
    if (!isRebuilt && !(movedSquared > 0.00039999998989515007) && !isJittering) {
        return;
    }

    *(Vec4*)self->lastPosition = position;
    int32_t index = self->index;
    Matrix textureMatrix = {};
    textureMatrix.m[3][3] = 1.0f;
    Camera_t* lightCamera =
        EntityShadowManager_GetLightCamera_005BE3F0(EntityShadowManager_GetInstance_00403076(), index);
    const Matrix* toTexture = ShadowVolume_t_BuildTextureMatrix_005BCA10(lightCamera, &textureMatrix);
    ShadowVertex* vertex = (ShadowVertex*)self->vertices;
    if (self->triangleCount != 0) {
        TransformPoints_005804B0(g_ShadowVertices_0077EBD8, (const Vec4*)self->positions,
                                 (uint32_t)self->triangleCount * 3, toTexture);
    }

    int32_t numTriangles = self->triangleCount;
    float alpha = (float)self->alpha;
    if (isJittering) {
        alpha = (float)((double)ped->jitterEffect->alpha * alpha);
    }
    int32_t shadowAlpha = (uint8_t)(int32_t)((double)alpha + alpha);
    shadowAlpha *= g_ShadowQuality_007604E8 > 1 ? 8 : 32;
    if (shadowAlpha >= kMaxShadowAlpha) {
        shadowAlpha = kMaxShadowAlpha;
    }
    uint32_t colour = (uint32_t)shadowAlpha << 24;

    const Vec4* projected = g_ShadowVertices_0077EBD8;
    for (; numTriangles != 0; numTriangles--) {
        for (int32_t corner = 0; corner < 3; corner++) {
            vertex->colour = colour;
            vertex->u = projected->x;
            vertex->v = projected->y;
            vertex++;
            projected++;
        }
    }
}

// Starts drawing into the shadow texture as seen by a light's camera: saves what the device draws
// to, switches it to the shadow texture and its depth buffer, sets the matrices and clears both.
// EntityShadowManager_EndShadowTarget undoes it. The second argument is not used.
// @fn 0x005BF6F0 eax(s0,s1)
extern "C" Camera_t* EntityShadowManager_BeginShadowTarget_005BF6F0(Camera_t* camera, int32_t)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_GetViewport), device, (void*)g_SavedViewport_007881D8);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_GetRenderTarget), device, 0, &g_SavedRenderTarget_007881F4);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_GetDepthStencilSurface), device, &g_SavedDepthStencil_007881F8);

    void* texture = cAI_GoalDefinition_t_GetType_0045EC60(EntityShadowManager_GetInstance_00403076()->shadowTexture);
    void* surface;
    CallStd<int32_t>(VFUNC(texture, kTexture_GetSurfaceLevel), texture, 0, &surface);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetRenderTarget), device, 0, surface);
    CallStd<int32_t>(VFUNC(surface, kUnknown_Release), surface);

    void* depth = cAI_GoalDefinition_t_GetType_0045EC60(EntityShadowManager_GetInstance_00403076()->shadowDepth);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetDepthStencilSurface), device, depth);

    uint32_t size = g_ShadowMapSize_007604F0;
    SetViewport_0060BE00(0.0f, 0.0f, (float)size, (float)size, 0.0f, 1.0f);
    // Nothing is drawn on the edge, so that the shadow does not smear beyond the texture (?).
    ScissorRect inside = {1, 1, (int32_t)(size - 2), (int32_t)(size - 2)};
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetScissorRect), device, &inside);

    // The view matrix is the inverse of the camera's world matrix with x and z turned round.
    Frame_t* frame = (Frame_t*)camera->frame;
    UpdateFrame(frame);
    Matrix world;
    Matrix_t_operatorAssign_004ADEE0(&world, &frame->world);
    Vec4 negated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&negated, Row(&world, 0));
    *Row(&world, 0) = negated;
    negated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&negated, Row(&world, 2));
    *Row(&world, 2) = negated;
    Matrix_Invert_0057F450(&camera->viewMatrix, &world, false);

    // A function-local static, constructed as the identity's last row and zeros.
    if ((g_ShadowViewMatrixGuard_00788BC0 & 1) == 0) {
        g_ShadowViewMatrixGuard_00788BC0 |= 1;
        g_ShadowViewMatrix_00788B80 = {};
        g_ShadowViewMatrix_00788B80.m[3][3] = 1.0f;
        atexit(Sub_00636DE0);
    }
    Matrix_t_operatorAssign_004ADEE0(&g_ShadowViewMatrix_00788B80, &camera->viewMatrix);

    g_SavedCameraVector_007881FC = g_CameraVector_0077D770;
    negated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&negated, Row(&world, 3));
    g_CameraVector_0077D770 = negated;
    Matrix_Invert_0057F450(&camera->viewMatrix, &world, false);  // the same again

    // A parallel projection. The near clip distance is left out of the depth.
    Matrix projection = {};
    projection.m[0][0] = (float)(1.0 / camera->viewWindow.x);
    projection.m[1][1] = (float)(1.0 / camera->viewWindow.y);
    projection.m[2][2] = -(float)(1.0 / ((double)camera->farClip - camera->nearClip));
    projection.m[3][3] = 1.0f;
    Matrix_t_operatorAssign_004ADEE0(&AT(Matrix, camera, 0x40), &projection);
    SetProjectionMatrix_0060CBC0(&projection);
    SetViewMatrix_0060CB30(&g_ShadowViewMatrix_00788B80);

    Matrix identity = {};
    identity.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&identity);
    SetWorldMatrix_0041D879(&identity, 0);

    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_Clear), device, 0, (void*)nullptr, (int32_t)kClear_TargetAndDepth,
                     (uint32_t)0xFF, 1.0f, 0);
    return camera;
}

// ---------------------------------------------------------------------------------------------
// Meshes

static inline MeshPart* PartsOf(Mesh_t* mesh) { return &AT(MeshPart, mesh, 0x94); }
// The two words before the declaration; the header calls the index buffer a vertex buffer.
static inline void*& IndexBuffer(Mesh_t* mesh) { return (&mesh->vertexDeclaration)[-2]; }
static inline void*& VertexBuffer(Mesh_t* mesh) { return (&mesh->vertexDeclaration)[-1]; }

// Copies data into a new index or vertex buffer.
static void FillBuffer(void* buffer, const void* source, uint32_t size)
{
    void* data = nullptr;
    if (CallStd<int32_t>(VFUNC(buffer, kBuffer_Lock), buffer, 0, size, &data, 0) == 0) {
        memcpy(data, source, size);
    }
    CallStd<int32_t>(VFUNC(buffer, kBuffer_Unlock), buffer);
}

// Is any vertex the part uses see-through?
static bool HasTransparentVertex(const Mesh_t* mesh, const MeshPart* part, int32_t stride, uint32_t colourOffset)
{
    const uint16_t* indices = (const uint16_t*)mesh->indices + part->firstIndex;
    for (uint32_t i = 0; i < part->numIndices; i++) {
        const uint8_t* vertex = (const uint8_t*)mesh->vertices + indices[i] * stride;
        if (vertex[colourOffset + 3] < kOpaqueAlpha) {
            return true;
        }
    }
    return false;
}

// Gets a mesh that was just loaded ready for drawing: finds its indices and vertices, which follow
// the parts, marks the see-through parts and makes the Direct3D objects.
// @fn 0x00607310 void(ecx)
extern "C" void Mesh_t_CreateBuffers_00607310(Mesh_t* self)
{
    uint32_t indexBytes = (uint32_t)self->numIndices * 2;
    self->indices = PartsOf(self) + self->numParts;
    self->vertices = (uint8_t*)self->indices + indexBytes;
    int32_t stride = Mesh_t_GetVertexStride_00607220(self);
    uint32_t vertexBytes = (uint32_t)self->numVertices * (uint32_t)stride;

    VertexElement elements[kMaxVertexElements];
    memset(elements, 0xFF, sizeof(elements));
    int32_t numElements = BuildVertexDeclaration_00607070(elements, self->formatFlags);
    void* declaration = nullptr;
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_CreateVertexDeclaration), device, &elements[0], &declaration);
    self->vertexDeclaration = declaration;

    bool hasColour = false;
    uint32_t colourOffset = 0;
    for (int32_t i = 0; i != numElements; i++) {
        if (elements[i].type == kDeclType_Colour && elements[i].usage == kDeclUsage_Colour
            && elements[i].usageIndex == 0) {
            hasColour = true;
            colourOffset = elements[i].offset;
        }
    }
    for (uint32_t i = 0; i < (uint32_t)self->numParts; i++) {
        MeshPart* part = &PartsOf(self)[i];
        part->isBlended = 0;
        if (hasColour && HasTransparentVertex(self, part, stride, colourOffset)) {
            part->isBlended = 1;
        }
    }

    void* indexBuffer = nullptr;
    device = GetD3DDevice_00404010();
    int32_t result = CallStd<int32_t>(VFUNC(device, kDevice_CreateIndexBuffer), device, indexBytes, 0,
                                      (int32_t)kFormat_Index16, (int32_t)kPool_Managed, &indexBuffer, (void*)nullptr);
    IndexBuffer(self) = indexBuffer;
    if (result == 0) {
        FillBuffer(indexBuffer, self->indices, indexBytes);
    }

    void* vertexBuffer = nullptr;
    device = GetD3DDevice_00404010();
    result = CallStd<int32_t>(VFUNC(device, kDevice_CreateVertexBuffer), device, vertexBytes, 0, self->formatFlags,
                              (int32_t)kPool_Managed, &vertexBuffer, (void*)nullptr);
    VertexBuffer(self) = vertexBuffer;
    if (result == 0) {
        FillBuffer(vertexBuffer, self->vertices, vertexBytes);
    }
}

// Draws the parts of a mesh that belong to the current pass. A skinned mesh takes all the
// matrices, any other mesh the first one. The last two arguments are not used.
// @fn 0x00607780 void(ecx,s0,s1,s2,s3,s4)
extern "C" void Mesh_t_Render_00607780(Mesh_t* self, MaterialList_t* materials, int32_t numMatrices,
                                       const Matrix* matrices, const Matrix*, int32_t)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetFVF), device, 0);
    if (self->vertexDeclaration == nullptr) {
        return;
    }
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetVertexDeclaration), device, self->vertexDeclaration);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetIndices), device, IndexBuffer(self));
    device = GetD3DDevice_00404010();
    int32_t stride = Mesh_t_GetVertexStride_00607220(self);
    CallStd<int32_t>(VFUNC(device, kDevice_SetStreamSource), device, 0, VertexBuffer(self), 0, stride);

    if ((self->formatFlags & kVertex_SkinnedMask) == kVertex_Skinned) {
        Shader* shader = AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
        Shader_SetBoneMatrices_00607AF0(shader, matrices, (uint32_t)numMatrices);
    } else {
        SetWorldMatrix_0041D879(matrices, 0);
    }

    for (uint32_t i = 0; i < (uint32_t)self->numParts; i++) {
        const MeshPart* part = &PartsOf(self)[i];
        Material_t* material = MaterialList_t_GetMaterial_005C2E30(materials, part->material);
        int32_t pass = (int32_t)SelectShader_006075A0(part, material);
        if (g_RenderPass_00789498 != 0 && pass != g_RenderPass_00789498) {
            continue;
        }
        int32_t skinned = (self->formatFlags & kVertex_SkinnedMask) == kVertex_Skinned;
        SavedZWriteState savedZWrite;
        Shader* shader = Material_t_SelectShader_005C2900(material, &savedZWrite, skinned, self->formatFlags);
        CallThis<void>(VFUNC(shader, kShader_Begin), shader, 0);
        device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, kDevice_DrawIndexedPrimitive), device, (int32_t)kPrimitive_TriangleList, 0, 0,
                         self->numVertices, (uint32_t)part->firstIndex, (uint32_t)part->numIndices / 3);
        CallThis<void>(VFUNC(shader, kShader_End), shader);
        Material_t_RestoreZWriteState_005C2640(material, &savedZWrite);
    }

    Matrix identity = {};
    identity.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&identity);
    SetWorldMatrix_0041D879(&identity, 0);
}
