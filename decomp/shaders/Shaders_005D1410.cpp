// The shader kinds: small classes on top of Shader, one per effect file, which look up their own
// effect parameters, hand their textures to the effect and choose the technique to draw with.
// Also the parts of Shader itself that select techniques, run passes and release the effect.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/DepthShadow.h"
#include "mh2/classes/Lit_DualTexture.h"
#include "mh2/classes/Lit_EnvironmentMap.h"
#include "mh2/classes/Lit_SingleTexture.h"
#include "mh2/classes/Lit_SingleTexture_UVAnim.h"
#include "mh2/classes/Lit_TexReconfig.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/PostProcess.h"
#include "mh2/classes/PostProcess2.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShadowRender.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/UnLit_32IndTexture.h"
#include "mh2/classes/Unlit_NoTexture.h"
#include "mh2/classes/Unlit_SingleTexture.h"
#include "mh2/classes/Unlit_SingleTexture_TexClamp.h"
#include "mh2/classes/UvAnimator_t.h"

// Byte offsets in the vtable of ID3DXEffect
enum {
    kEffect_Release = 0x08,
    kEffect_GetParameterByName = 0x24,
    kEffect_SetVector = 0x88,
    kEffect_SetTexture = 0xD0,
    kEffect_SetTechnique = 0xE8,
    kEffect_Begin = 0xFC,
    kEffect_BeginPass = 0x100,
    kEffect_EndPass = 0x108,
    kEffect_End = 0x10C,
};

// Byte offsets in the vtable of Shader
enum {
    kShader_SelectTechnique = 0x28,
    kShader_SetTexture = 0x38,
};

// D3DXFX_DONOTSAVESTATE | DONOTSAVESHADERSTATE | DONOTSAVESAMPLERSTATE
static const uint32_t kEffectSaveNothing = 7;

extern "C" {
extern uint8_t vt_Lit_DualTexture_0066BD54[];
extern uint8_t vt_Lit_SingleTexture_0066BE14[];
extern uint8_t vt_Lit_SingleTexture_UVAnim_0066BE7C[];
extern uint8_t vt_PostProcess2_0066C024[];
extern uint8_t vt_ShadowRender_0066C084[];
extern uint8_t vt_UnLit_32IndTexture_0066C0DC[];
extern uint8_t vt_Unlit_SingleTexture_0066C18C[];
extern uint8_t vt_Unlit_SingleTexture_TexClamp_0066C1F4[];

extern int32_t g_LightQuality_007604E0;  // the "lightquality" option
extern Shader* g_CachedTechniqueShader_0079C05C;
extern word_t g_CachedTechnique_0079C060;

void Mem_Free_00580EF0(void* memory);
// Shared code: returns the word at 2C, which in a Texture_t is its Direct3D texture.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(Texture_t* self);
// @abi 0x005C28D0 eax(ecx)
UvAnimator_t* Material_t_GetUvAnimator_005C28D0(Material_t* self);
// @abi 0x005CC080 void(ecx,s0)
void UvAnimator_t_BuildMatrix_005CC080(UvAnimator_t* self, Matrix* matrix);

// @abi 0x00414B51 eax(ecx,s0)
void* Shader_Shader_00414B51(void* self, const char* name);
// @abi 0x00608190 void(ecx)
void Shader_Destruct_00608190(void* self);
// @abi 0x006081D0 al(ecx)
bool Shader_Create_006081D0(void* self);
// @abi 0x00607A00 al(ecx,s0)
bool Shader_SelectDefaultTechnique_00607A00(void* self, int32_t skinned);
// @abi 0x00607F40 eax(ecx,s0,s1)
int32_t Shader_SetTexCoordOffset_00607F40(void* self, float u, float v);
// @abi 0x00607F90 void(s0)
void ApplyTextureStates_00607F90(uint32_t numSamplers);
// @abi 0x006080C0 void(s0)
void ApplyAddressModes_006080C0(uint32_t numSamplers);

void DepthShadow_Destruct_005D13E0(DepthShadow* self);
// @abi 0x005D14B0 eax(ecx)
word_t Lit_DualTexture_ClearTextures_005D14B0(Lit_DualTexture* self);
void Lit_EnvironmentMap_Destruct_005D15E0(Lit_EnvironmentMap* self);
void Lit_TexReconfig_Destruct_005D17F0(Lit_TexReconfig* self);
void PostProcess_Destruct_005D1C10(PostProcess* self);
void PostProcess2_Destruct_005D1E30(PostProcess2* self);
void Unlit_NoTexture_Destruct_005D2060(Unlit_NoTexture* self);
// @abi 0x005D2200 al(ecx)
uint8_t Unlit_SingleTexture_TexClamp_ClearTexture_005D2200(Unlit_SingleTexture_TexClamp* self);

bool Lit_SingleTexture_ClearTexture_004156E1(void* self);
int32_t Shader_BeginPass_00608120(void* self, uint32_t pass);
}

// The handle of an effect parameter.
static void* FindParameter(void* effect, const char* name)
{
    return CallStd<void*>(VFUNC(effect, kEffect_GetParameterByName), effect, (void*)nullptr, name);
}

static void* D3DTextureOf(void* texture)
{
    return cAI_GoalDefinition_t_GetType_0045EC60((Texture_t*)texture);
}

// Gives a texture to the effect. The texture may not be null.
static void SetEffectTexture(void* effect, void* parameter, void* texture)
{
    void* d3dTexture = D3DTextureOf(texture);
    CallStd<int32_t>(VFUNC(effect, kEffect_SetTexture), effect, parameter, d3dTexture);
}

// @fn 0x005D1410 eax(ecx,s0:b)
extern "C" DepthShadow* DepthShadow_ScalarDeletingDtor_005D1410(DepthShadow* self, uint8_t flags)
{
    DepthShadow_Destruct_005D13E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Sets up the two samplers and selects the technique for the light quality option.
// @fn 0x005D1480 al(ecx,s0)
extern "C" uint8_t Lit_DualTexture_Begin_005D1480(Lit_DualTexture* self, int32_t skinned)
{
    ApplyTextureStates_00607F90(2);
    ApplyAddressModes_006080C0(2);
    return CallThis<uint8_t>(VFUNC(self, kShader_SelectTechnique), self, g_LightQuality_007604E0 + 1, skinned);
}

// @fn 0x005D14D0 al(ecx,s0,s1)
extern "C" bool Lit_DualTexture_SetTextures_005D14D0(Lit_DualTexture* self, Texture_t* texture, Texture_t* texture2)
{
    self->texture = texture;
    self->texture2 = texture2;
    SetEffectTexture(self->effect, self->hDiffuseTexture, texture);
    SetEffectTexture(self->effect, self->hSecondTexture, self->texture2);
    return true;
}

// @fn 0x005D1530 void(ecx)
extern "C" void Lit_DualTexture_Destruct_005D1530(Lit_DualTexture* self)
{
    self->vtable = (void**)vt_Lit_DualTexture_0066BD54;
    Lit_DualTexture_ClearTextures_005D14B0(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1540 eax(ecx,s0:b)
extern "C" Lit_DualTexture* Lit_DualTexture_ScalarDeletingDtor_005D1540(Lit_DualTexture* self, uint8_t flags)
{
    Lit_DualTexture_Destruct_005D1530(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Sets a null texture. The original has a bug here: SetTexture below does not check for null and reads
// from address 2C, so this, and the destructor that calls it, would crash if they ever ran.
// @fn 0x005D15A0 al(ecx)
extern "C" bool Lit_EnvironmentMap_ClearTexture_005D15A0(Lit_EnvironmentMap* self)
{
    CallThis<void>(VFUNC(self, kShader_SetTexture), self, (void*)nullptr);
    return true;
}

// @fn 0x005D15B0 al(ecx,s0)
extern "C" bool Lit_EnvironmentMap_SetTexture_005D15B0(Lit_EnvironmentMap* self, Texture_t* texture)
{
    self->texture = texture;
    SetEffectTexture(self->effect, self->hDiffuseTexture, texture);
    return true;
}

// @fn 0x005D1600 eax(ecx,s0:b)
extern "C" Lit_EnvironmentMap* Lit_EnvironmentMap_ScalarDeletingDtor_005D1600(Lit_EnvironmentMap* self, uint8_t flags)
{
    Lit_EnvironmentMap_Destruct_005D15E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x005D1660 void(ecx)
extern "C" void Lit_SingleTexture_Destruct_005D1660(Lit_SingleTexture* self)
{
    self->vtable = (void**)vt_Lit_SingleTexture_0066BE14;
    Lit_SingleTexture_ClearTexture_004156E1(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1670 eax(ecx,s0:b)
extern "C" Lit_SingleTexture* Lit_SingleTexture_ScalarDeletingDtor_005D1670(Lit_SingleTexture* self, uint8_t flags)
{
    Lit_SingleTexture_Destruct_005D1660(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Sets up the one sampler and selects the technique for the light quality option. Other shaders share this code.
// @fn 0x005D16D0 al(ecx,s0)
extern "C" uint8_t Lit_EnvironmentMap_Begin_005D16D0(Lit_EnvironmentMap* self, int32_t skinned)
{
    ApplyTextureStates_00607F90(1);
    ApplyAddressModes_006080C0(1);
    return CallThis<uint8_t>(VFUNC(self, kShader_SelectTechnique), self, g_LightQuality_007604E0 + 1, skinned);
}

// @fn 0x005D1700 void(ecx)
extern "C" void Lit_SingleTexture_UVAnim_Destruct_005D1700(Lit_SingleTexture_UVAnim* self)
{
    self->vtable = (void**)vt_Lit_SingleTexture_UVAnim_0066BE7C;
    Lit_SingleTexture_ClearTexture_004156E1(self);
    Shader_Destruct_00608190(self);
}

// Moves the texture coordinates to where the material's UV animation is now.
// @fn 0x005D1710 void(ecx,s0)
extern "C" void Lit_SingleTexture_UVAnim_SetUvAnimMatrix_005D1710(Lit_SingleTexture_UVAnim* self, Material_t* material)
{
    if (material == nullptr) {
        return;
    }
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    UvAnimator_t_BuildMatrix_005CC080(Material_t_GetUvAnimator_005C28D0(material), &matrix);
    Shader_SetTexCoordOffset_00607F40(self, matrix.m[3][0], matrix.m[3][1]);
}

// @fn 0x005D17A0 eax(ecx,s0:b)
extern "C" Lit_SingleTexture_UVAnim* Lit_SingleTexture_UVAnim_ScalarDeletingDtor_005D17A0(Lit_SingleTexture_UVAnim* self, uint8_t flags)
{
    Lit_SingleTexture_UVAnim_Destruct_005D1700(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x005D1810 eax(ecx,s0:b)
extern "C" Lit_TexReconfig* Lit_TexReconfig_ScalarDeletingDtor_005D1810(Lit_TexReconfig* self, uint8_t flags)
{
    Lit_TexReconfig_Destruct_005D17F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Ends the pass and the effect. Always returns -1.
// @fn 0x00608160 eax(ecx)
extern "C" int32_t Shader_EndPass_00608160(Shader* self)
{
    CallStd<int32_t>(VFUNC(self->effect, kEffect_EndPass), self->effect);
    CallStd<int32_t>(VFUNC(self->effect, kEffect_End), self->effect);
    return -1;
}

// @fn 0x005D1C20 eax(ecx,s0:b)
extern "C" PostProcess* PostProcess_ScalarDeletingDtor_005D1C20(PostProcess* self, uint8_t flags)
{
    PostProcess_Destruct_005D1C10(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates the effect and looks up its own parameters.
// @fn 0x005D1C40 al(ecx)
extern "C" bool PostProcess2_CacheParameters_005D1C40(PostProcess2* self)
{
    Shader_Create_006081D0(self);
    self->hBackBufferTex = FindParameter(self->effect, "oBackBufferTex");
    self->hFrontBufferTex = FindParameter(self->effect, "oFrontBufferTex");
    self->hGammaTex = FindParameter(self->effect, "oGammaTex");
    self->hFrontBlend = FindParameter(self->effect, "vFrontBlend");
    return true;
}

// @fn 0x005D1CB0 al(ecx,s0)
extern "C" bool PostProcess_Begin_005D1CB0(PostProcess* self, int32_t skinned)
{
    Shader_SelectDefaultTechnique_00607A00(self, skinned);
    return true;
}

// Hands the textures and the blend factors to the effect and begins the pass.
// @fn 0x005D1CC0 eax(ecx,s0)
extern "C" int32_t PostProcess2_SetConstants_005D1CC0(PostProcess2* self, uint32_t pass)
{
    SetEffectTexture(self->effect, self->hBackBufferTex, self->backBufferTexture);
    SetEffectTexture(self->effect, self->hFrontBufferTex, self->frontBufferTexture);
    SetEffectTexture(self->effect, self->hGammaTex, self->gammaTexture);
    CallStd<int32_t>(VFUNC(self->effect, kEffect_SetVector), self->effect, self->hFrontBlend, &self->frontBlend[0]);
    return Shader_BeginPass_00608120(self, pass);
}

// @fn 0x005D1DA0 eax(ecx)
extern "C" PostProcess2* PostProcess2_Construct_005D1DA0(PostProcess2* self)
{
    Shader_Shader_00414B51(self, "PostProcess2");
    self->backBufferTexture = nullptr;
    self->frontBufferTexture = nullptr;
    self->gammaTexture = nullptr;
    for (float& blend : self->frontBlend) {
        blend = 0.0f;
    }
    self->vtable = (void**)vt_PostProcess2_0066C024;
    PostProcess2_CacheParameters_005D1C40(self);
    return self;
}

// @fn 0x005D1E40 eax(ecx,s0:b)
extern "C" PostProcess2* PostProcess2_ScalarDeletingDtor_005D1E40(PostProcess2* self, uint8_t flags)
{
    PostProcess2_Destruct_005D1E30(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates the effect and looks up its own parameter.
// @fn 0x005D1E60 al(ecx)
extern "C" bool ShadowRender_CacheParameters_005D1E60(ShadowRender* self)
{
    Shader_Create_006081D0(self);
    self->hTexture = FindParameter(self->effect, "oTexture");
    return true;
}

// @fn 0x005D1ED0 al(ecx,s0)
extern "C" bool ShadowRender_SetTexture_005D1ED0(ShadowRender* self, Texture_t* texture)
{
    self->texture = texture;
    SetEffectTexture(self->effect, self->hTexture, texture);
    return true;
}

// @fn 0x005D1F50 void(ecx)
extern "C" void ShadowRender_Destruct_005D1F50(ShadowRender* self)
{
    self->vtable = (void**)vt_ShadowRender_0066C084;
    Lit_SingleTexture_ClearTexture_004156E1(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1F60 eax(ecx,s0:b)
extern "C" ShadowRender* ShadowRender_ScalarDeletingDtor_005D1F60(ShadowRender* self, uint8_t flags)
{
    ShadowRender_Destruct_005D1F50(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Begins the effect, which is told not to save any state, and one of its passes.
// @fn 0x00608120 eax(ecx,s0)
extern "C" int32_t Shader_BeginPass_00608120(void* self, uint32_t pass)
{
    Shader* shader = (Shader*)self;
    uint32_t numPasses;

    CallStd<int32_t>(VFUNC(shader->effect, kEffect_Begin), shader->effect, &numPasses, kEffectSaveNothing);
    CallStd<int32_t>(VFUNC(shader->effect, kEffect_BeginPass), shader->effect, pass);
    return 1;
}

// @fn 0x005D1FD0 void(ecx)
extern "C" void UnLit_32IndTexture_Destruct_005D1FD0(UnLit_32IndTexture* self)
{
    self->vtable = (void**)vt_UnLit_32IndTexture_0066C0DC;
    Lit_SingleTexture_ClearTexture_004156E1(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1FE0 eax(ecx,s0:b)
extern "C" UnLit_32IndTexture* UnLit_32IndTexture_ScalarDeletingDtor_005D1FE0(UnLit_32IndTexture* self, uint8_t flags)
{
    UnLit_32IndTexture_Destruct_005D1FD0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x005D2070 eax(ecx,s0:b)
extern "C" Unlit_NoTexture* Unlit_NoTexture_ScalarDeletingDtor_005D2070(Unlit_NoTexture* self, uint8_t flags)
{
    Unlit_NoTexture_Destruct_005D2060(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Forgets the texture. Shared by the shaders with one texture at A0, except Lit_EnvironmentMap, which has its own.
// @fn 0x004156E1 al(ecx)
extern "C" bool Lit_SingleTexture_ClearTexture_004156E1(void* self)
{
    ((Lit_SingleTexture*)self)->texture = nullptr;
    return true;
}

// Remembers the texture, and hands it to the effect when there is one to hand over.
// @fn 0x005D2110 al(ecx,s0)
extern "C" bool Lit_TexReconfig_SetTexture_005D2110(Lit_TexReconfig* self, Texture_t* texture)
{
    self->texture = texture;
    if (texture != nullptr && D3DTextureOf(texture) != nullptr) {
        SetEffectTexture(self->effect, self->hDiffuseTexture, self->texture);
    }
    return true;
}

// @fn 0x005D2160 void(ecx)
extern "C" void Unlit_SingleTexture_Destruct_005D2160(Unlit_SingleTexture* self)
{
    self->vtable = (void**)vt_Unlit_SingleTexture_0066C18C;
    Lit_SingleTexture_ClearTexture_004156E1(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D2170 eax(ecx,s0:b)
extern "C" Unlit_SingleTexture* Unlit_SingleTexture_ScalarDeletingDtor_005D2170(Unlit_SingleTexture* self, uint8_t flags)
{
    Unlit_SingleTexture_Destruct_005D2160(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates the effect and looks up its own parameter.
// @fn 0x005D2190 al(ecx)
extern "C" bool Unlit_SingleTexture_TexClamp_CacheParameters_005D2190(Unlit_SingleTexture_TexClamp* self)
{
    Shader_Create_006081D0(self);
    self->hTexture = FindParameter(self->effect, "oTexture");
    return true;
}

// Remembers the texture, and hands it to the effect when there is one to hand over.
// @fn 0x005D2210 al(ecx,s0)
extern "C" bool Unlit_SingleTexture_TexClamp_SetTexture_005D2210(Unlit_SingleTexture_TexClamp* self, Texture_t* texture)
{
    self->texture = texture;
    if (texture != nullptr && D3DTextureOf(texture) != nullptr) {
        SetEffectTexture(self->effect, self->hTexture, self->texture);
    }
    return true;
}

// @fn 0x005D22A0 void(ecx)
extern "C" void Unlit_SingleTexture_TexClamp_Destruct_005D22A0(Unlit_SingleTexture_TexClamp* self)
{
    self->vtable = (void**)vt_Unlit_SingleTexture_TexClamp_0066C1F4;
    Unlit_SingleTexture_TexClamp_ClearTexture_005D2200(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D22B0 eax(ecx,s0:b)
extern "C" Unlit_SingleTexture_TexClamp* Unlit_SingleTexture_TexClamp_ScalarDeletingDtor_005D22B0(Unlit_SingleTexture_TexClamp* self, uint8_t flags)
{
    Unlit_SingleTexture_TexClamp_Destruct_005D22A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Releases the effect; true when nobody else still holds it.
// @fn 0x00607980 al(ecx)
extern "C" bool Shader_Release_00607980(Shader* self)
{
    if (self->effect == nullptr) {
        return true;
    }
    int32_t references = CallStd<int32_t>(VFUNC(self->effect, kEffect_Release), self->effect);
    self->effect = nullptr;
    return references == 0;
}

// Selects a technique in its plain or skinned version, unless this shader already has it
// selected. False when the effect has no such technique.
// @fn 0x006079B0 al(ecx,s0,s1)
extern "C" bool Shader_SelectTechnique_006079B0(Shader* self, int32_t technique, int32_t skinned)
{
    void* handle = self->hTechniques[technique * 2 + skinned];
    if (handle == nullptr) {
        return false;
    }
    if (g_CachedTechniqueShader_0079C05C != self || g_CachedTechnique_0079C060 != (word_t)handle) {
        g_CachedTechnique_0079C060 = (word_t)handle;
        g_CachedTechniqueShader_0079C05C = self;
        CallStd<int32_t>(VFUNC(self->effect, kEffect_SetTechnique), self->effect, handle);
    }
    return true;
}
