// Setting shaders up: creating the Direct3D effect behind a Shader and looking up its parameters,
// building the shader manager's set of shaders, and the constants of the post-processing pass.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/DepthShadow.h"
#include "mh2/classes/Lit_DualTexture.h"
#include "mh2/classes/Lit_EnvironmentMap.h"
#include "mh2/classes/Lit_SingleTexture.h"
#include "mh2/classes/Lit_SingleTexture_UVAnim.h"
#include "mh2/classes/Lit_TexReconfig.h"
#include "mh2/classes/PostProcess.h"
#include "mh2/classes/PostProcess2.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/ShadowRender.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/UnLit_32IndTexture.h"
#include "mh2/classes/Unlit_NoTexture.h"
#include "mh2/classes/Unlit_SingleTexture.h"
#include "mh2/classes/Unlit_SingleTexture_TexClamp.h"

// Byte offsets in the vtable of ID3DXEffect
enum {
    kEffect_GetParameterByName = 0x24,
    kEffect_GetTechniqueByName = 0x34,
    kEffect_SetFloat = 0x78,
    kEffect_SetVector = 0x88,
    kEffect_SetTexture = 0xD0,
};

// Slots of ShaderManager_t::shaders. Slot 6 stays empty.
enum {
    kShader_UnlitNoTexture = 0,
    kShader_LitSingleTexture = 1,
    kShader_LitTexReconfig = 2,
    kShader_LitDualTexture = 3,
    kShader_UnlitSingleTexture = 4,
    kShader_UnlitSingleTextureTexClamp = 5,
    kShader_Unlit32IndTexture = 7,
    kShader_LitEnvironmentMap = 8,
    kShader_LitSingleTextureUVAnim = 9,
    kShader_DepthShadow = 10,
    kShader_ShadowRender = 11,
    kShader_PostProcess = 12,
    kShader_PostProcess2 = 13,
    kNumShaders = 14,
    kShader_None = 14,
};

extern "C" {
// Endings of the technique names, one per light quality, ended by a null: _NL _VL _PL _PSL _PSNML.
extern const char* g_TechniqueSuffixes_006DA234[];

void* Mem_Alloc_00580ED0(uint32_t size);
void* GetD3DDevice_00404010();
// Shared code: returns the word at 2C, which in a Texture_t is its Direct3D texture.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(void* self);
// Shared code: returns the word at 48, which in the shader manager is the effect pool.
// @abi 0x004C6D20 eax(ecx)
void* cMusicManager_GetSecondScriptedStream_004C6D20(ShaderManager_t* self);

int32_t imp_D3DXCreateEffectEx(void* device, const void* source, uint32_t sourceSize, const void* defines, void* include,
                               const char* skipConstants, uint32_t flags, void* pool, void** effect, void** errors);
int32_t imp_D3DXCreateEffectPool(void** pool);

// @abi 0x00608120 eax(ecx,s0)
int32_t Shader_BeginPass_00608120(void* self, uint32_t pass);
// @abi 0x00607C10 eax(ecx,s0)
int32_t Shader_SetLightAmbient_00607C10(Shader* self, const Vec4* colour);
// @abi 0x00607DA0 eax(ecx,s0,s1,s2)
int32_t Shader_SetFogAttributes_00607DA0(Shader* self, float x, float y, float z);
// @abi 0x00607E60 eax(ecx,s0,s1,s2)
int32_t Shader_SetDiffuseTransform_00607E60(Shader* self, float x, float y, float z);
// @abi 0x00607EB0 eax(ecx,s0)
int32_t Shader_SetAlphaTest_00607EB0(Shader* self, const uint32_t* values);

// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D520 eax(ecx,s0,s1)
Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned);

void* DepthShadow_Construct_005D13A0(DepthShadow* self);
void* Lit_DualTexture_Construct_005D1430(Lit_DualTexture* self);
void* Lit_EnvironmentMap_Construct_005D1560(Lit_EnvironmentMap* self);
void* Lit_SingleTexture_Construct_005D1620(Lit_SingleTexture* self);
void* Lit_SingleTexture_UVAnim_Construct_005D1690(Lit_SingleTexture_UVAnim* self);
void* Lit_TexReconfig_Construct_005D17C0(Lit_TexReconfig* self);
void* PostProcess_Construct_005D1BB0(PostProcess* self);
PostProcess2* PostProcess2_Construct_005D1DA0(PostProcess2* self);
void* ShadowRender_Construct_005D1F10(ShadowRender* self);
void* UnLit_32IndTexture_Construct_005D1F80(UnLit_32IndTexture* self);
void* Unlit_NoTexture_Construct_005D2000(Unlit_NoTexture* self);
void* Unlit_SingleTexture_Construct_005D2090(Unlit_SingleTexture* self);
void* Unlit_SingleTexture_TexClamp_Construct_005D2260(Unlit_SingleTexture_TexClamp* self);
}

// The handle of an effect parameter.
static void* FindParameter(void* effect, const char* name)
{
    return CallStd<void*>(VFUNC(effect, kEffect_GetParameterByName), effect, (void*)nullptr, name);
}

static void* FindTechnique(void* effect, const char* name)
{
    return CallStd<void*>(VFUNC(effect, kEffect_GetTechniqueByName), effect, name);
}

static void SetEffectTexture(void* effect, void* parameter, void* texture)
{
    void* d3dTexture = cAI_GoalDefinition_t_GetType_0045EC60(texture);
    CallStd<int32_t>(VFUNC(effect, kEffect_SetTexture), effect, parameter, d3dTexture);
}

static void SetEffectFloat(void* effect, void* parameter, float value)
{
    CallStd<int32_t>(VFUNC(effect, kEffect_SetFloat), effect, parameter, value);
}

static void SetEffectVector(void* effect, void* parameter, const Vec4& value)
{
    CallStd<int32_t>(VFUNC(effect, kEffect_SetVector), effect, parameter, &value);
}

// Hands the textures, gamma, blend and sample points to the effect, then begins the pass.
// @fn 0x005D1940 eax(ecx,s0)
extern "C" int32_t PostProcess_SetConstants_005D1940(PostProcess* self, uint32_t pass)
{
    SetEffectTexture(self->effect, self->hBackBufferTex, self->backBufferTexture);
    SetEffectTexture(self->effect, self->hFrontBufferTex, self->frontBufferTexture);
    SetEffectTexture(self->effect, self->hGammaTex, self->gammaTexture);
    SetEffectFloat(self->effect, self->hGamma, self->gamma);
    SetEffectFloat(self->effect, self->hBlend, self->blend);

    // Sample points are steps of 1/32, in the group of four that sampleOffset picks.
    float base = (float)(self->sampleOffset * 0.125);
    float last = (float)(base + 0.09375);
    SetEffectVector(self->effect, self->hMotionBlurSample, Vec4{0.0f, last, 0.0f, 0.0f});
    SetEffectVector(self->effect, self->hBrightPairSample, Vec4{0.03125f, last, 0.0f, 0.0f});
    SetEffectVector(self->effect, self->hBaseColorSample, Vec4{base, (float)(base + 0.03125), (float)(base + 0.0625), 0.0f});

    // The bright colours are in the next group.
    base = (float)((self->sampleOffset + 1.0) * 0.125);
    SetEffectVector(self->effect, self->hBrightColorSample, Vec4{base, (float)(base + 0.03125), (float)(base + 0.0625), 0.0f});

    return Shader_BeginPass_00608120(self, pass);
}

// Creates the effect from the loaded file, looks up the parameters and techniques that the shaders
// share, and gives some of them a default. Does nothing if there is an effect already. False when it failed.
// @fn 0x006081D0 al(ecx)
extern "C" bool Shader_Create_006081D0(Shader* self)
{
    if (self->effect != nullptr) {
        return true;
    }

    void* pool = cMusicManager_GetSecondScriptedStream_004C6D20(ShaderManager_t_GetInstance_0060D7D0());
    void* device = GetD3DDevice_00404010();
    int32_t result = imp_D3DXCreateEffectEx(device, self->source, self->sourceSize, nullptr, nullptr, nullptr, 0, pool,
                                            &self->effect, nullptr);
    if (result != 0 || self->effect == nullptr) {
        return false;
    }

    self->hWorld = FindParameter(self->effect, "g_mWorld");
    self->hWorldInverseTranspose = FindParameter(self->effect, "g_mWorldInverseTranspose");
    self->hWorldViewProjection = FindParameter(self->effect, "g_mWorldViewProjection");
    self->hInverseView = FindParameter(self->effect, "g_mInverseView");
    self->hView = FindParameter(self->effect, "g_mView");
    self->hBoneMatrices = FindParameter(self->effect, "g_amBoneMtx");
    self->hDiffuseSampler = FindParameter(self->effect, "g_oDiffuseSampler");
    self->hDiffuseTexture = FindParameter(self->effect, "g_oDiffuseTex");
    self->hSecondSampler = FindParameter(self->effect, "g_oSecondSampler");
    self->hSecondTexture = FindParameter(self->effect, "g_oSecondTex");
    self->hLightAmbient = FindParameter(self->effect, "g_vLightAmbient");
    self->hLightPosX = FindParameter(self->effect, "g_avLightPosX");
    self->hLightPosY = FindParameter(self->effect, "g_avLightPosY");
    self->hLightPosZ = FindParameter(self->effect, "g_avLightPosZ");
    self->hLightColR = FindParameter(self->effect, "g_avLightColR");
    self->hLightColG = FindParameter(self->effect, "g_avLightColG");
    self->hLightColB = FindParameter(self->effect, "g_avLightColB");
    self->hLightOneOverRange = FindParameter(self->effect, "g_avLight4OneOverRange");
    self->hLightSpecular = FindParameter(self->effect, "g_avLight4SpecularIntensity");
    self->hFogAttributes = FindParameter(self->effect, "g_vFogAttributes");
    self->hFogColour = FindParameter(self->effect, "g_vFogColor");
    self->hDiffuseTransform = FindParameter(self->effect, "g_vDiffuseTransform");
    self->hAlphaTest = FindParameter(self->effect, "g_vAlphaTest");
    self->hTexCoordOffset = FindParameter(self->effect, "g_vTexCoordOffset");

    for (void*& technique : self->hTechniques) {
        technique = nullptr;
    }
    for (int32_t i = 0; g_TechniqueSuffixes_006DA234[i] != nullptr; i++) {
        char name[32];
        sprintf(name, "Render%s", g_TechniqueSuffixes_006DA234[i]);
        self->hTechniques[i * 2] = FindTechnique(self->effect, name);
        sprintf(name, "RenderSkinned%s", g_TechniqueSuffixes_006DA234[i]);
        self->hTechniques[i * 2 + 1] = FindTechnique(self->effect, name);
    }

    const uint32_t alphaTest[4] = {0, 0, 0, 0};
    const Vec4 ambient = {0.0f, 0.0f, 0.0f, 1.0f};
    Shader_SetAlphaTest_00607EB0(self, alphaTest);
    Shader_SetFogAttributes_00607DA0(self, 0.0f, 1.0f, 0.0f);
    Shader_SetLightAmbient_00607C10(self, &ambient);
    Shader_SetDiffuseTransform_00607E60(self, 0.0f, 1.0f, 0.0f);
    return true;
}

// Allocates and constructs one kind of shader; null when out of memory.
template <class T, class R> static Shader* NewShader(R* (*construct)(T*))
{
    T* memory = (T*)Mem_Alloc_00580ED0(sizeof(T));
    return memory != nullptr ? (Shader*)construct(memory) : nullptr;
}

// Creates the effect pool and one shader of each kind, and makes the first one current.
// @fn 0x0060D5C0 void(ecx)
extern "C" void ShaderManager_t_Construct_0060D5C0(ShaderManager_t* self)
{
    self->currentIndex = kShader_None;
    self->overrideId = kShader_None;
    self->current = nullptr;
    self->override = nullptr;
    imp_D3DXCreateEffectPool(&self->effectPool);

    for (int32_t i = 0; i < kNumShaders; i++) {
        self->shaders[i] = nullptr;
    }
    self->shaders[kShader_UnlitNoTexture] = NewShader(Unlit_NoTexture_Construct_005D2000);
    self->shaders[kShader_UnlitSingleTexture] = NewShader(Unlit_SingleTexture_Construct_005D2090);
    self->shaders[kShader_UnlitSingleTextureTexClamp] = NewShader(Unlit_SingleTexture_TexClamp_Construct_005D2260);
    self->shaders[kShader_LitSingleTexture] = NewShader(Lit_SingleTexture_Construct_005D1620);
    self->shaders[kShader_LitTexReconfig] = NewShader(Lit_TexReconfig_Construct_005D17C0);
    self->shaders[kShader_Unlit32IndTexture] = NewShader(UnLit_32IndTexture_Construct_005D1F80);
    self->shaders[kShader_LitEnvironmentMap] = NewShader(Lit_EnvironmentMap_Construct_005D1560);
    self->shaders[kShader_LitSingleTextureUVAnim] = NewShader(Lit_SingleTexture_UVAnim_Construct_005D1690);
    self->shaders[kShader_DepthShadow] = NewShader(DepthShadow_Construct_005D13A0);
    self->shaders[kShader_ShadowRender] = NewShader(ShadowRender_Construct_005D1F10);
    self->shaders[kShader_LitDualTexture] = NewShader(Lit_DualTexture_Construct_005D1430);
    self->shaders[kShader_PostProcess] = NewShader(PostProcess_Construct_005D1BB0);
    self->shaders[kShader_PostProcess2] = NewShader(PostProcess2_Construct_005D1DA0);
    ShaderManager_t_SetShader_0060D520(self, kShader_UnlitNoTexture, 0);
}
