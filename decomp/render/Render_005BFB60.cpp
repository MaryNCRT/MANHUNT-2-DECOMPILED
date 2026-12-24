// Three big pieces of the renderer: drawing all entity shadows, the one function that sets render
// states, and the sprite quads of the immediate-mode batch (CIm_t).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ImVertex_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/ShadowVolume_t.h"

// The engine's render state numbers
enum {
    kState_Texture = 1,
    kState_TextureAddress = 2,
    kState_DepthTest = 6,
    kState_ShadeMode = 7,
    kState_DepthWrite = 8,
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
    kState_FogColour = 22,  // the value of the colour and the five fog floats is a pointer
    kState_FogMode = 23,
    kState_FogUnknown24 = 24,
    kState_FogParameter0 = 26,
    kState_FogParameter1 = 27,
    kState_FogParameter2 = 28,
    kState_FogParameter3 = 29,
    kState_Lighting = 31,
    kState_DepthBias = 32,  // a float, passed as it is
    kState_DepthFunction = 33,
    kState_Stencil = 34,
    kState_StencilFail = 35,
    kState_StencilDepthFail = 36,
    kState_StencilPass = 37,
    kState_StencilFunction = 38,
    kState_StencilReference = 39,
    kState_StencilWriteMask = 40,
    kState_CullMode = 41,
    kState_MultisampleAntialias = 42,
    kState_BlendOperation = 43,
};

// Direct3D 9's render state numbers (D3DRS_...)
enum {
    kD3DState_ZEnable = 0x07,
    kD3DState_ZWriteEnable = 0x0E,
    kD3DState_CullMode = 0x16,
    kD3DState_ZFunc = 0x17,
    kD3DState_AlphaBlendEnable = 0x1B,
    kD3DState_StencilEnable = 0x34,
    kD3DState_StencilFail = 0x35,
    kD3DState_StencilZFail = 0x36,
    kD3DState_StencilPass = 0x37,
    kD3DState_StencilFunc = 0x38,
    kD3DState_StencilRef = 0x39,
    kD3DState_StencilWriteMask = 0x3B,
    kD3DState_Lighting = 0x89,
    kD3DState_MultisampleAntialias = 0xA1,
    kD3DState_ColourWriteEnable = 0xA8,
    kD3DState_BlendOp = 0xAB,
    kD3DState_DepthBias = 0xC3,
};

enum {
    kD3DCull_None = 1,
    kD3DColourWrite_All = 0xF,
};

// Byte offsets in vtables
enum {
    kDevice_SetRenderState = 0xE4,
    kPed_GetHeadPosition = 0x74,
};

enum {
    kNumLights = 4,
    kNumVerticesPerQuad = 6,
};

extern "C" {
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);

// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
// @abi 0x005C0900 eax(ecx)
Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005C0A80 void(ecx,s0)
void Frame_t_Translate_005C0A80(Frame_t* self, const Vec4* offset);
// @abi 0x005B8B00 eax()
Camera_t* Camera_t_Create_005B8B00();
// @abi 0x005B7FC0 void(s0)
void Camera_t_Destroy_005B7FC0(Camera_t* camera);
// @abi 0x005B80D0 eax(ecx,s0)
Camera_t* Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t unused);
// @abi 0x005B7720 void()
void ClearCurrentCamera_005B7720();

// @abi 0x005BE5A0 void(ecx,s0)
void EntityShadowManager_ClampLightDirection_005BE5A0(EntityShadowManager* self, Vec4* direction);
// @abi 0x005BF6F0 eax(s0,s1)
Camera_t* EntityShadowManager_BeginShadowTarget_005BF6F0(Camera_t* camera, int32_t unused);
// @abi 0x005BE080 void()
void EntityShadowManager_EndShadowTarget_005BE080();
// @abi 0x005BE240 void(ecx,s0)
void EntityShadowManager_PushCameraClip_005BE240(EntityShadowManager* self, Camera_t* camera);
// @abi 0x005BE2A0 void(ecx,s0)
void EntityShadowManager_PopCameraClip_005BE2A0(EntityShadowManager* self, Camera_t* camera);
// @abi 0x005BE2C0 void(s0)
void ShadowVolume_t_RenderCaster_005BE2C0(ShadowVolume_t* volume);
// @abi 0x005BDBD0 void(ecx)
void ShadowVolume_t_UpdateProjection_005BDBD0(ShadowVolume_t* self);
// @abi 0x005BD410 void(ecx,s0)
void ShadowVolume_t_RenderTriangles_005BD410(ShadowVolume_t* self, void* texture);

// @abi 0x0060CC00 void(s0)
void Set2DMode_0060CC00(int32_t mode);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x0060A1E0 void()
void Set2DRenderStates_0060A1E0();
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);

// @abi 0x0060BD80 al(s0)
bool IsRenderStateLocked_0060BD80(uint32_t state);
// @abi 0x0060BC70 void()
void ApplyShadeMode_0060BC70();
// @abi 0x0060BB10 void()
void ApplyBlendModes_0060BB10();
// @abi 0x0060BB70 void()
void ApplyAlphaTest_0060BB70();
// @abi 0x0060BBE0 eax(s0)
int32_t ConvertFogMode_0060BBE0(int32_t mode);
// @abi 0x0060BC10 void(s0:b,s1,s2,s3,s4,s5,s6)
void ApplyFog_0060BC10(uint8_t enabled, int32_t d3dFogMode, float start, float end, float a5, float a6, uint32_t colour);

// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Returns the word at +0xC; the linker folded all such getters. Here: the shader in use.
// @abi 0x00426330 eax(ecx)
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
// @abi 0x00607C10 eax(ecx,s0)
int32_t Shader_SetLightAmbient_00607C10(Shader* self, const Vec4* colour);
// The next three are methods too, but leave the shader in ecx alone.
// @abi 0x00607C90 al(s0,s1)
uint8_t Shader_SetLightColour_00607C90(const Vec4* colour, word_t light);
// @abi 0x00607C40 al(s0,s1)
uint8_t Shader_SetLightPosition_00607C40(const Vec4* position, word_t light);
// @abi 0x00607C80 al(s0,s1)
uint8_t Shader_ReturnFalse_00607C80(const Vec4* direction, word_t light);
// @abi 0x00607CD0 al(ecx)
bool Shader_CommitLights_00607CD0(Shader* self);

// @abi 0x00608900 void(s0,s1,s2,s3,s4:b,s5:b,s6:b,s7:b)
void CIm_t_AddVertex2D_00608900(float x, float y, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
// @abi 0x00609AE0 void(s0)
void CIm_t_BeginQuads2D_00609AE0(void* texture);

// Shadows
extern Camera_t* g_Camera_00789488;
extern FixedPool_t g_FramePool_00788BC4;
extern bool g_ShadowDepthDrawn_007881F0;  // (?)
extern float g_ShadowViewWindowX_006D31CC;  // the part of the world a shadow texture covers
extern float g_ShadowViewWindowY_006D31D0;
extern float g_ShadowFrameScale_006D31D8;  // length of the right and up axes of a light's frame
extern float g_ViewAngleX_0077D6A4;  // degrees
extern float g_ViewAngleY_0077D6A8;

// Current render states
extern uint8_t g_ForceRenderStates_0079D660;  // SetRenderState applies a state even if it has not changed
extern uint8_t g_FogEnabled_0079D661;
extern uint8_t g_AlphaTestEnabled_0079D662;
extern int32_t g_FogMode_0079D664;
extern uint8_t g_AlphaReferences_0079D668[2];
extern uint8_t g_LightingEnabled_0079D66B;
extern float g_DepthBias_0079D66C;  // the negative of what was asked for
extern uint8_t g_StencilEnabled_0079D670;
extern uint8_t g_State42_0079D671;
extern int32_t g_StencilReference_0079D674;
extern uint32_t g_CurrentFogColour_006DA274;
extern float g_FogParameter0_006DA278;
extern float g_FogParameter1_006DA27C;
extern float g_FogValue_006DA280;  // between the fog parameters, stored but not used here
extern float g_FogParameter2_006DA284;
extern float g_FogParameter3_006DA288;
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

// The immediate batch
extern int32_t g_0079D0E0;  // sprites entirely off the screen are left out
extern uint8_t g_0079D0E4;  // sprites are corrected for the screen's shape
extern uint8_t g_0079D0E5;  // sprite positions are used as they are, not scaled to the screen
extern float g_ImRotation_0079D0E8;  // degrees, for sprites
extern int32_t g_ImSkipOffscreenTest_0079D0F0;   // non-zero: sprites off the screen are added too
extern ImVertex_t* g_ImVertices_0079D0F4;
extern ImVertex_t* g_ImNextVertex_0079D0F8;
extern uint32_t g_ImMaxVertices_0079D0FC;
extern void* g_ImTexture_0079D100;
extern float g_AspectScale_0075A944;

// From the 0..1 screen to the part of it that is used
extern float g_ScreenScaleY_0077D780;
extern float g_ScreenScaleX_0077D784;
extern float g_ScreenOffsetY_0077E7F8;
extern float g_ScreenOffsetX_0077E7FC;

int32_t SetRenderState_0060BFC0(uint32_t state, word_t value);
}

// ---------------------------------------------------------------------------------------------
// Shadows

static inline Vec4* Row(Matrix* matrix, int32_t row) { return (Vec4*)matrix->m[row]; }

static Frame_t* RootFrame(void* entity) { return *(Frame_t**)((CEntity*)entity)->clump; }

static void Normalise(Vec4* v)
{
    float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
    Vec3_Scale_0060D860(v, v, scale);
}

// Is the vector zero or as good as zero? Vec3IsZero, inlined by the compiler.
static bool IsZeroInlined(const Vec4* v)
{
    return fabs(v->x) <= 1e-5f && fabs(v->y) <= 1e-5f && fabs(v->z) <= 1e-5f;
}

static float FieldOfViewDegrees(float viewWindow)
{
    double halfAngle = (float)atan(viewWindow) * 180.0 / 3.1415927410125732;
    return (float)(halfAngle + halfAngle);
}

// Turns a light's frame so that it looks from the light at the caster.
static void AimFrameAlongLight(EntityShadowManager* self, Frame_t* frame, const Vec4* target, const CEntityLight* light)
{
    Vec4* right = Row(&frame->local, 0);
    Vec4* up = Row(&frame->local, 1);
    Vec4* direction = Row(&frame->local, 2);

    Vec4 fromLight = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromLight, target, (const Vec4*)light->position);
    *direction = fromLight;
    if (!IsZeroInlined(direction)) {
        Normalise(direction);
    }

    // A unit vector, unless the light is exactly at the target.
    float lengthSquared = Vec3_LengthSquared_0060DA30(direction);
    if (lengthSquared <= 0.25f || lengthSquared >= 2.25f) {
        direction->x = 0.0f;
        direction->y = 1.0f;
        direction->z = 0.0f;
        up->x = 1.0f;
        up->y = 0.0f;
        up->z = 0.0f;
        right->x = 0.0f;
        right->y = 0.0f;
        right->z = 1.0f;
        return;
    }

    EntityShadowManager_ClampLightDirection_005BE5A0(self, direction);
    // Not straight up or down, or the cross product below would be zero.
    if (fabs(direction->x) <= 0.001f && fabs(direction->z) <= 0.001f) {
        direction->x = 0.001f;
        direction->z = 0.001f;
    }

    Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 cross = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&cross, &worldUp, direction);
    *right = cross;
    if (!Vec3IsZero_0041A300(right)) {
        Normalise(right);
    }
    cross = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&cross, direction, right);
    *up = cross;
    if (!Vec3IsZero_0041A300(up)) {
        Normalise(up);
    }
}

// Draws every shadow. For each one: makes a camera at the light (or right above the caster), draws the
// caster from there into the shadow texture, then draws the ground triangles near the caster
// with that texture.
// @fn 0x005BFB60 void(ecx)
extern "C" void EntityShadowManager_RenderAll_005BFB60(EntityShadowManager* self)
{
    if (self->numVolumes == 0) {
        return;
    }
    g_ShadowDepthDrawn_007881F0 = true;
    const Vec4* cameraPosition = Row(&((Frame_t*)g_Camera_00789488->frame)->local, 3);

    int32_t numVolumes = self->numVolumes;
    for (int32_t i = 0; i < numVolumes; i++) {
        ShadowVolume_t* volume = &self->volumes[i];
        self->lightCameras[i] = Camera_t_Create_005B8B00();
        Frame_t* newFrame = (Frame_t*)FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, sizeof(Frame_t));
        self->lightFrames[i] = newFrame != nullptr ? Frame_t_Construct_005C0900(newFrame) : nullptr;

        Vec2 viewWindow = {g_ShadowViewWindowX_006D31CC, g_ShadowViewWindowY_006D31D0};
        Set2DMode_0060CC00(1);
        Camera_t* lightCamera = (Camera_t*)self->lightCameras[i];
        lightCamera->viewWindow = viewWindow;
        g_ViewAngleX_0077D6A4 = FieldOfViewDegrees(viewWindow.x);
        g_ViewAngleY_0077D6A8 = FieldOfViewDegrees(viewWindow.y);
        lightCamera->frame = self->lightFrames[i];
        lightCamera->nearClip = 0.001f;
        lightCamera->farClip = 20.0f;

        void* entity = volume->entity;
        Frame_t* frame = self->lightFrames[i];
        bool found = false;
        if (volume->isFromAbove) {
            *Row(&frame->local, 0) = {g_ShadowFrameScale_006D31D8, 0.0f, 0.0f, 0.0f};
            *Row(&frame->local, 1) = {0.0f, 0.0f, g_ShadowFrameScale_006D31D8, 0.0f};
            *Row(&frame->local, 2) = {0.0f, -1.0f, 0.0f, 0.0f};

            Vec4 position = *CallThis<const Vec4*>(VFUNC(entity, kPed_GetHeadPosition), entity, &found, (int32_t)1);
            position.y = (float)(position.y + 9.0);
            if (!found) {
                position = *Row(&RootFrame(volume->entity)->local, 3);
                position.y = (float)(position.y + 10.0);
            }
            Frame_t_Translate_005C0A80(self->lightFrames[i], &position);
        } else {
            const CEntityLight* light = (const CEntityLight*)volume->light;
            Vec4 target = *CallThis<const Vec4*>(VFUNC(entity, kPed_GetHeadPosition), entity, &found, (int32_t)1);
            if (!found) {
                target = *Row(&RootFrame(volume->entity)->local, 3);
            }
            AimFrameAlongLight(self, frame, &target, light);
            Vec3_Scale_0060D860(Row(&frame->local, 0), Row(&frame->local, 0), g_ShadowFrameScale_006D31D8);
            Vec3_Scale_0060D860(Row(&frame->local, 1), Row(&frame->local, 1), g_ShadowFrameScale_006D31D8);

            // Ten metres from a point a little above the target, whatever the distance of the light is.
            Vec4 position = {target.x, (float)(target.y + 1.0), target.z, target.w};
            Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&offset, Row(&frame->local, 2), 10.0f);
            Vec3_Sub_0060D830(&position, &position, &offset);
            Frame_t_Translate_005C0A80(self->lightFrames[i], &position);
        }

        if (EntityShadowManager_BeginShadowTarget_005BF6F0((Camera_t*)self->lightCameras[i], 1) != nullptr) {
            if (i == 0) {
                Begin2D_0060B610(0);
            }
            Set2DRenderStates_0060A1E0();
            SetRenderState_0060BFC0(kState_CullMode, kD3DCull_None);
            SetRenderState_0060BFC0(kState_ColourWrite, 1);
            SetRenderState_0060BFC0(kState_AlphaBlend, 1);
            SetRenderState_0060BFC0(kState_DepthTest, 1);
            SetRenderState_0060BFC0(kState_DepthWrite, 1);
            ShadowVolume_t_RenderCaster_005BE2C0(volume);

            Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&toCamera, Row(&RootFrame(volume->entity)->local, 3), cameraPosition);
            Vec3_LengthSquared_0060DA30(&toCamera);  // not used
            EntityShadowManager_EndShadowTarget_005BE080();
        }

        Camera_t* camera = g_Camera_00789488;
        EntityShadowManager_PushCameraClip_005BE240(self, camera);
        if (Camera_t_BeginScene_005B80D0(camera, 1) != nullptr) {
            SetRenderState_0060BFC0(kState_ColourWrite, 1);
            SetRenderState_0060BFC0(kState_AlphaBlend, 1);
            SetRenderState_0060BFC0(kState_DepthTest, 1);
            SetRenderState_0060BFC0(kState_DepthWrite, 1);

            Matrix identity = {};
            identity.m[3][3] = 1.0f;
            Matrix_SetIdentity_0057E390(&identity);
            SetWorldMatrix_0041D879(&identity, 0);
            ShadowVolume_t_UpdateProjection_005BDBD0(volume);

            Set2DRenderStates_0060A1E0();
            SetRenderState_0060BFC0(kState_ColourWrite, 1);
            SetRenderState_0060BFC0(kState_AlphaBlend, 1);
            SetRenderState_0060BFC0(kState_DepthTest, 0);
            SetRenderState_0060BFC0(kState_DepthWrite, 0);
            SetRenderState_0060BFC0(kState_AlphaTest, 1);
            SetRenderState_0060BFC0(kState_CullMode, kD3DCull_None);
            SetRenderState_0060BFC0(kState_CullMode, kD3DCull_None);
            SetRenderState_0060BFC0(kState_DepthTest, 1);
            SetRenderState_0060BFC0(kState_DepthWrite, 0);
            SetRenderState_0060BFC0(kState_TextureAddress, 0);
            ShadowVolume_t_RenderTriangles_005BD410(volume, self->shadowTexture);
            if (i == self->numVolumes - 1) {
                Begin2D_0060B610(1);
            }
            ClearCurrentCamera_005B7720();
        }
        EntityShadowManager_PopCameraClip_005BE2A0(self, camera);

        ((Camera_t*)self->lightCameras[i])->frame = nullptr;
        Frame_t* usedFrame = self->lightFrames[i];
        if (usedFrame != nullptr) {
            Frame_t_Destruct_005C0750(usedFrame);
            FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, usedFrame);
        }
        Camera_t_Destroy_005B7FC0((Camera_t*)self->lightCameras[i]);
    }

    SetRenderState_0060BFC0(kState_ColourWrite, 1);
    SetRenderState_0060BFC0(kState_AlphaBlend, 1);
    SetRenderState_0060BFC0(kState_DepthTest, 1);
    SetRenderState_0060BFC0(kState_DepthWrite, 1);
}

// ---------------------------------------------------------------------------------------------
// Render states

// Stores a new value. False if it is what the state had already, unless all states are being forced.
template <class T> static bool Change(T* current, T value)
{
    if (g_ForceRenderStates_0079D660 == 0 && *current == value) {
        return false;
    }
    *current = value;
    return true;
}

static bool ChangeFlag(uint8_t* current, word_t value) { return Change<uint8_t>(current, value != 0); }

static void SetDeviceState(uint32_t d3dState, uint32_t value)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetRenderState), device, d3dState, value);
}

static void ApplyCurrentFog()
{
    int32_t d3dFogMode = ConvertFogMode_0060BBE0(g_FogMode_0079D664);
    ApplyFog_0060BC10(g_FogEnabled_0079D661, d3dFogMode, g_FogParameter0_006DA278, g_FogParameter1_006DA27C,
                      g_FogParameter2_006DA284, g_FogParameter3_006DA288, g_CurrentFogColour_006DA274);
}

static void ChangeFogValue(float* current, word_t value)
{
    if (Change(current, *(const float*)value)) {
        ApplyCurrentFog();
    }
}

// Makes the lights of the current shader black, with a black, opaque ambient light.
static void ClearShaderLights()
{
    Shader* shader = AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
    for (uint32_t i = 0; i < kNumLights; i++) {
        Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 ambient = {0.0f, 0.0f, 0.0f, 1.0f};
        Shader_SetLightAmbient_00607C10(shader, &ambient);
        Shader_SetLightColour_00607C90(&zero, i);
        Shader_SetLightPosition_00607C40(&zero, i);
        Vec4 direction = {0.0f, -1.0f, 0.0f, 0.0f};
        Shader_ReturnFalse_00607C80(&direction, i);  // directions are not supported
    }
    Shader_CommitLights_00607CD0(shader);
}

// Sets one of the engine's render states; Direct3D only hears of it if the value is new. Returns 0
// for a state that is locked or that this function does not handle. Textures are accepted and
// ignored: the immediate batch looks after them.
// @fn 0x0060BFC0 eax(s0,s1)
extern "C" int32_t SetRenderState_0060BFC0(uint32_t state, word_t value)
{
    if (IsRenderStateLocked_0060BD80(state)) {
        return 0;
    }

    switch (state) {
    case kState_Texture:
        break;
    case kState_TextureAddress:
        Change(&g_TextureAddress_006DA2A8, (int32_t)value);
        break;

    case kState_DepthTest:
        if (ChangeFlag(&g_DepthTestEnabled_006DA2A3, value)) {
            SetDeviceState(kD3DState_ZEnable, g_DepthTestEnabled_006DA2A3 != 0);
        }
        break;
    case kState_DepthWrite:
        if (ChangeFlag(&g_DepthWriteEnabled_006DA2A2, value)) {
            SetDeviceState(kD3DState_ZWriteEnable, g_DepthWriteEnabled_006DA2A2 != 0);
        }
        break;
    case kState_DepthFunction:
        if (Change(&g_DepthFunction_006DA2AC, (int32_t)value)) {
            SetDeviceState(kD3DState_ZFunc, g_DepthFunction_006DA2AC);
        }
        break;
    case kState_DepthBias: {
        uint32_t bits = (uint32_t)value;
        float bias;
        memcpy(&bias, &bits, sizeof(bias));
        g_DepthBias_0079D66C = (float)(bias * -1.0);
        float d3dBias = (float)(g_DepthBias_0079D66C * 1.5625000742147677e-05);
        memcpy(&bits, &d3dBias, sizeof(bits));
        SetDeviceState(kD3DState_DepthBias, bits);
        break;
    }

    case kState_ShadeMode:
        if (Change(&g_ShadeMode_006DA2A4, (int32_t)value)) {
            ApplyShadeMode_0060BC70();
        }
        break;
    case kState_CullMode:
        if (Change(&g_CullMode_006DA2B0, (int32_t)value)) {
            SetDeviceState(kD3DState_CullMode, g_CullMode_006DA2B0);
        }
        break;
    case kState_ColourWrite:
        if (ChangeFlag(&g_ColourWriteEnabled_006DA2A1, value)) {
            SetDeviceState(kD3DState_ColourWriteEnable, g_ColourWriteEnabled_006DA2A1 != 0 ? kD3DColourWrite_All : 0);
        }
        break;
    case kState_MultisampleAntialias:
        if (ChangeFlag(&g_State42_0079D671, value)) {
            SetDeviceState(kD3DState_MultisampleAntialias, g_State42_0079D671 != 0);
        }
        break;

    case kState_SourceBlend:
        if (Change(&g_SourceBlend_006DA28C, (int32_t)value)) {
            ApplyBlendModes_0060BB10();
        }
        break;
    case kState_DestBlend:
        if (Change(&g_DestBlend_006DA290, (int32_t)value)) {
            ApplyBlendModes_0060BB10();
        }
        break;
    case kState_AlphaBlend:
        if (ChangeFlag(&g_AlphaBlendEnabled_006DA2A0, value)) {
            SetDeviceState(kD3DState_AlphaBlendEnable, g_AlphaBlendEnabled_006DA2A0 != 0);
        }
        break;
    case kState_BlendOperation:
        if (Change(&g_State43_006DA2C8, (int32_t)value)) {
            SetDeviceState(kD3DState_BlendOp, g_State43_006DA2C8);
        }
        break;

    case kState_AlphaTest:
        if (ChangeFlag(&g_AlphaTestEnabled_0079D662, value)) {
            ApplyAlphaTest_0060BB70();
        }
        break;
    case kState_AlphaFunction0:
        if (Change(&g_AlphaFunctions_006DA294[0], (int32_t)value)) {
            ApplyAlphaTest_0060BB70();
        }
        break;
    case kState_AlphaFunction1:
        if (Change(&g_AlphaFunctions_006DA294[1], (int32_t)value)) {
            ApplyAlphaTest_0060BB70();
        }
        break;
    case kState_Alpha17:
        if (Change(&g_AlphaState17_006DA29C, (int32_t)value)) {
            ApplyAlphaTest_0060BB70();
        }
        break;
    case kState_AlphaReference0:
        if (Change(&g_AlphaReferences_0079D668[0], (uint8_t)value)) {
            ApplyAlphaTest_0060BB70();
        }
        break;
    case kState_AlphaReference1:
        if (Change(&g_AlphaReferences_0079D668[1], (uint8_t)value)) {
            ApplyAlphaTest_0060BB70();
        }
        break;

    case kState_Fog:
        if (ChangeFlag(&g_FogEnabled_0079D661, value)) {
            ApplyCurrentFog();
        }
        break;
    case kState_FogMode:
        if (Change(&g_FogMode_0079D664, (int32_t)value)) {
            ApplyCurrentFog();
        }
        break;
    case kState_FogColour:  // applied even if it is the same
        g_CurrentFogColour_006DA274 = *(const uint32_t*)value;
        ApplyCurrentFog();
        break;
    case kState_FogUnknown24:
        ChangeFogValue(&g_FogValue_006DA280, value);
        break;
    case kState_FogParameter0:
        ChangeFogValue(&g_FogParameter0_006DA278, value);
        break;
    case kState_FogParameter1:
        ChangeFogValue(&g_FogParameter1_006DA27C, value);
        break;
    case kState_FogParameter2:
        ChangeFogValue(&g_FogParameter2_006DA284, value);
        break;
    case kState_FogParameter3:
        ChangeFogValue(&g_FogParameter3_006DA288, value);
        break;

    case kState_Lighting:
        if (ChangeFlag(&g_LightingEnabled_0079D66B, value)) {
            SetDeviceState(kD3DState_Lighting, g_LightingEnabled_0079D66B != 0);
            if (g_LightingEnabled_0079D66B == 0) {
                ClearShaderLights();
            }
        }
        break;

    case kState_Stencil:
        if (ChangeFlag(&g_StencilEnabled_0079D670, value)) {
            SetDeviceState(kD3DState_StencilEnable, g_StencilEnabled_0079D670 != 0);
        }
        break;
    case kState_StencilFail:
        if (Change(&g_StencilFail_006DA2B4, (int32_t)value)) {
            SetDeviceState(kD3DState_StencilFail, g_StencilFail_006DA2B4);
        }
        break;
    case kState_StencilDepthFail:
        if (Change(&g_StencilDepthFail_006DA2B8, (int32_t)value)) {
            SetDeviceState(kD3DState_StencilZFail, g_StencilDepthFail_006DA2B8);
        }
        break;
    case kState_StencilPass:
        if (Change(&g_StencilPass_006DA2BC, (int32_t)value)) {
            SetDeviceState(kD3DState_StencilPass, g_StencilPass_006DA2BC);
        }
        break;
    case kState_StencilFunction:
        if (Change(&g_StencilFunction_006DA2C0, (int32_t)value)) {
            SetDeviceState(kD3DState_StencilFunc, g_StencilFunction_006DA2C0);
        }
        break;
    case kState_StencilReference:
        if (Change(&g_StencilReference_0079D674, (int32_t)value)) {
            SetDeviceState(kD3DState_StencilRef, g_StencilReference_0079D674);
        }
        break;
    case kState_StencilWriteMask:
        if (Change(&g_StencilWriteMask_006DA2C4, (int32_t)value)) {
            SetDeviceState(kD3DState_StencilWriteMask, g_StencilWriteMask_006DA2C4);
        }
        break;

    default:
        return 0;
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Sprites

static bool AllBelowZero(float a, float b, float c, float d) { return a < 0.0f && b < 0.0f && c < 0.0f && d < 0.0f; }
static bool AllAboveOne(float a, float b, float c, float d) { return a > 1.0f && b > 1.0f && c > 1.0f && d > 1.0f; }

static void ScaleToScreen(Vec2* point)
{
    point->x = (float)((double)g_ScreenScaleX_0077D784 * point->x + g_ScreenOffsetX_0077E7FC);
    point->y = (float)((double)g_ScreenScaleY_0077D780 * point->y + g_ScreenOffsetY_0077E7F8);
}

// The corners of a sprite turned about its centre by the batch's rotation.
static void GetRotatedCorners(float x, float y, float width, float height, float centreX, float centreY, Vec2* corners)
{
    const double kRadiansPerDegree = 0.01745299994945526;
    float left = (float)((double)x - centreX);
    float top = (float)((double)y - centreY);
    float radius = (float)sqrt((float)((double)top * top + (double)left * left));

    if (height == width) {
        // A square's corners all lie on a circle.
        float angle = (float)((g_ImRotation_0079D0E8 - 45.0) * kRadiansPerDegree);
        float cosine = (float)cos(angle);
        float sine = (float)sin(angle);
        double alongX = (double)cosine * radius;
        double alongY = (double)sine * radius;
        corners[0] = {(float)(centreX - alongX), (float)(centreY + alongY)};
        corners[1] = {(float)(centreX - alongY), (float)(centreY - alongX)};
        corners[2] = {(float)(centreX + alongX), (float)(centreY - alongY)};
        corners[3] = {(float)(centreX + alongY), (float)(centreY + alongX)};
        return;
    }

    float angle = (float)(g_ImRotation_0079D0E8 * kRadiansPerDegree);
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    double leftCos = (double)left * cosine;
    double leftSin = (double)left * sine;
    double topCos = (double)top * cosine;
    double topSin = (double)top * sine;
    corners[0] = {(float)(centreX + leftCos - topSin), (float)(leftSin + (centreY + topCos))};
    corners[1] = {(float)(centreX - leftCos - topSin), (float)(centreY + topCos - leftSin)};
    corners[2] = {(float)(centreX - leftCos + topSin), (float)(centreY - topCos - leftSin)};
    corners[3] = {(float)(centreX + leftCos + topSin), (float)(centreY - topCos + leftSin)};
}

// Adds a sprite to the 2D batch as two triangles, turned by the batch's rotation. The corners go
// top left, top right, bottom right, bottom left. Returns 0 if it is off the screen and was left out.
// @fn 0x0060A3B0 al(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
extern "C" uint8_t CIm_t_AddSpriteQuad_0060A3B0(float x, float y, float width, float height,
                                                float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4,
                                                int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                                int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                                int32_t r3, int32_t g3, int32_t b3, int32_t a3,
                                                int32_t r4, int32_t g4, int32_t b4, int32_t a4)
{
    Vec2 corners[4];
    bool leaveOutOffscreen = g_0079D0E0 != 0 && g_ImSkipOffscreenTest_0079D0F0 == 0;

    if (g_ImRotation_0079D0E8 == 0.0f) {
        if (leaveOutOffscreen
            && (x > 1.0f || (double)x + width < 0.0 || y > 1.0f || (double)y + height < 0.0)) {
            return 0;
        }
        float left, right;
        if (g_0079D0E4 != 0) {
            double halfWidth = width * 0.5;
            float centreX = (float)(x + halfWidth);
            halfWidth *= g_AspectScale_0075A944;
            left = (float)(centreX - halfWidth);
            right = (float)(centreX + halfWidth);
        } else {
            left = x;
            right = (float)((double)x + width);
        }
        float bottom = (float)((double)y + height);
        corners[0] = {left, y};
        corners[1] = {right, y};
        corners[2] = {right, bottom};
        corners[3] = {left, bottom};
    } else {
        float centreX = (float)(width * 0.5 + x);
        float centreY = (float)(height * 0.5 + y);
        GetRotatedCorners(x, y, width, height, centreX, centreY, corners);
        if (leaveOutOffscreen
            && (AllBelowZero(corners[0].x, corners[1].x, corners[2].x, corners[3].x)
                || AllAboveOne(corners[0].x, corners[1].x, corners[2].x, corners[3].x)
                || AllBelowZero(corners[0].y, corners[1].y, corners[2].y, corners[3].y)
                || AllAboveOne(corners[0].y, corners[1].y, corners[2].y, corners[3].y))) {
            return 0;
        }
        if (g_0079D0E4 != 0) {
            // As in the original, this also mirrors the sprite: the difference is the wrong way round.
            for (Vec2& corner : corners) {
                corner.x = (float)(((double)centreX - corner.x) * g_AspectScale_0075A944 + centreX);
            }
        }
    }
    if (g_0079D0E5 == 0) {
        for (Vec2& corner : corners) {
            ScaleToScreen(&corner);
        }
    }

    CIm_t_AddVertex2D_00608900(corners[0].x, corners[0].y, u1, v1, (uint8_t)r1, (uint8_t)g1, (uint8_t)b1, (uint8_t)a1);
    CIm_t_AddVertex2D_00608900(corners[1].x, corners[1].y, u2, v2, (uint8_t)r2, (uint8_t)g2, (uint8_t)b2, (uint8_t)a2);
    CIm_t_AddVertex2D_00608900(corners[2].x, corners[2].y, u3, v3, (uint8_t)r3, (uint8_t)g3, (uint8_t)b3, (uint8_t)a3);
    CIm_t_AddVertex2D_00608900(corners[2].x, corners[2].y, u3, v3, (uint8_t)r3, (uint8_t)g3, (uint8_t)b3, (uint8_t)a3);
    CIm_t_AddVertex2D_00608900(corners[3].x, corners[3].y, u4, v4, (uint8_t)r4, (uint8_t)g4, (uint8_t)b4, (uint8_t)a4);
    CIm_t_AddVertex2D_00608900(corners[0].x, corners[0].y, u1, v1, (uint8_t)r1, (uint8_t)g1, (uint8_t)b1, (uint8_t)a1);

    // Draw the batch now if another sprite would not fit.
    int32_t numVertices = (int32_t)(g_ImNextVertex_0079D0F8 - g_ImVertices_0079D0F4);
    if ((uint32_t)(numVertices + kNumVerticesPerQuad) >= g_ImMaxVertices_0079D0FC) {
        CIm_t_Flush2D_00608730(0, 0);
        CIm_t_BeginQuads2D_00609AE0(g_ImTexture_0079D100);
    }
    return 1;
}
