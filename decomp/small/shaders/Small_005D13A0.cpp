// Small straight-line functions of the shaders code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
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
#include "mh2/classes/UnLit_32IndTexture.h"
#include "mh2/classes/Unlit_NoTexture.h"
#include "mh2/classes/Unlit_SingleTexture.h"
#include "mh2/classes/Unlit_SingleTexture_TexClamp.h"

extern "C" {
void Shader_Shader_00414B51(void*, word_t);
void Shader_ResetTechniqueCache_00607A20();
void Shader_Destruct_00608190(void*);
uint8_t Lit_EnvironmentMap_ClearTexture_005D15A0(void*);
void Unlit_SingleTexture_Construct_005D2090(void*);
uint8_t Lit_SingleTexture_ClearTexture_004156E1(void*);
void Unlit_SingleTexture_Destruct_005D2160(void*);
void PostProcess_CacheParameters_005D1830(void*);
void ApplyTextureStates_00607F90(word_t);
void ApplyAddressModes_006080C0(word_t);
uint8_t Shader_SelectDefaultTechnique_00607A00(void*, word_t);
uint8_t ShadowRender_CacheParameters_005D1E60(void*);
void SetRenderState_0060BFC0(word_t, word_t);
void SetSamplerState_0060BCB0(word_t, word_t, word_t);
uint8_t Unlit_SingleTexture_TexClamp_CacheParameters_005D2190(void*);
void ShaderManager_t_Construct_0060D5C0(void*);
extern uint8_t g_0066BCE8[];
extern uint8_t vt_DepthShadow_0066BCFC[];
extern uint8_t g_0066BD40[];
extern uint8_t vt_Lit_DualTexture_0066BD54[];
extern uint8_t g_0066BD98[];
extern uint8_t vt_Lit_EnvironmentMap_0066BDB4[];
extern uint8_t g_0066BDF8[];
extern uint8_t vt_Lit_SingleTexture_0066BE14[];
extern uint8_t g_0066BE58[];
extern uint8_t vt_Lit_SingleTexture_UVAnim_0066BE7C[];
extern uint8_t vt_Lit_TexReconfig_0066BEC4[];
extern uint8_t g_0066BF04[];
extern uint8_t vt_PostProcess_0066BFC4[];
extern uint8_t g_0066C004[];
extern uint8_t vt_PostProcess2_0066C024[];
extern uint8_t g_0066C064[];
extern uint8_t vt_ShadowRender_0066C084[];
extern uint8_t g_0066C0C4[];
extern uint8_t vt_UnLit_32IndTexture_0066C0DC[];
extern uint8_t g_0066C11C[];
extern uint8_t vt_Unlit_NoTexture_0066C134[];
extern uint8_t g_0066C174[];
extern uint8_t g_0066C1CC[];
extern uint8_t vt_Unlit_SingleTexture_TexClamp_0066C1F4[];
extern uint8_t g_LightOneOverRange_006DA258[];
extern uint8_t g_LightPosX_0079C064[];
extern uint8_t g_LightPosY_0079C074[];
extern uint8_t g_LightPosZ_0079C084[];
extern uint8_t g_LightColR_0079C094[];
extern uint8_t g_LightColG_0079C0A4[];
extern uint8_t g_LightColB_0079C0B4[];
extern uint8_t g_LightSpecular_0079C0C4[];
}
// @abi 0x00414B51 eax(ecx,s0)
// @abi 0x00607A20 eax()
// @abi 0x00608190 void(ecx)
// @abi 0x005D15A0 al(ecx)
// @abi 0x005D2090 eax(ecx)
// @abi 0x004156E1 al(ecx)
// @abi 0x005D2160 void(ecx)
// @abi 0x005D1830 eax(ecx)
// @abi 0x00607F90 void(s0)
// @abi 0x006080C0 void(s0)
// @abi 0x00607A00 al(ecx,s0)
// @abi 0x005D1E60 al(ecx)
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x0060BCB0 eax(s0,s1,s2)
// @abi 0x005D2190 al(ecx)
// @abi 0x0060D5C0 eax(ecx)

// @fn 0x005D13A0 eax(ecx)
extern "C" void* DepthShadow_Construct_005D13A0(DepthShadow* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066BCE8);
    self->vtable = (void**)vt_DepthShadow_0066BCFC;
    return self;
}

// @fn 0x005D13C0 al()
extern "C" uint8_t ReturnFalse_005D13C0()
{
    return 0;
}

// @fn 0x005D13D0 eax()
extern "C" void* DepthShadow_GetName_005D13D0()
{
    return g_0066BCE8;
}

// @fn 0x005D13E0 void(ecx)
extern "C" void DepthShadow_Destruct_005D13E0(DepthShadow* self)
{
    self->vtable = (void**)vt_DepthShadow_0066BCFC;
    Shader_ResetTechniqueCache_00607A20();
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1400 void(s0)
extern "C" void Sub_005D1400(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 1;
}

// @fn 0x005D1430 eax(ecx)
extern "C" void* Lit_DualTexture_Construct_005D1430(Lit_DualTexture* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066BD40);
    self->texture = nullptr;
    self->texture2 = nullptr;
    self->vtable = (void**)vt_Lit_DualTexture_0066BD54;
    return self;
}

// @fn 0x005D1460 eax()
extern "C" void* Lit_DualTexture_GetName_005D1460()
{
    return g_0066BD40;
}

// @fn 0x005D1470 void(s0)
extern "C" void Sub_005D1470(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 0x140007;
}

// @fn 0x005D14B0 eax(ecx)
extern "C" word_t Lit_DualTexture_ClearTextures_005D14B0(Lit_DualTexture* self)
{
    self->texture = nullptr;
    self->texture2 = nullptr;
    return 1;
}

// @fn 0x005D1560 eax(ecx)
extern "C" void* Lit_EnvironmentMap_Construct_005D1560(Lit_EnvironmentMap* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066BD98);
    self->vtable = (void**)vt_Lit_EnvironmentMap_0066BDB4;
    self->texture = nullptr;
    return self;
}

// @fn 0x005D1590 eax()
extern "C" void* Lit_EnvironmentMap_GetName_005D1590()
{
    return g_0066BD98;
}

// @fn 0x005D15E0 void(ecx)
extern "C" void Lit_EnvironmentMap_Destruct_005D15E0(Lit_EnvironmentMap* self)
{
    self->vtable = (void**)vt_Lit_EnvironmentMap_0066BDB4;
    Lit_EnvironmentMap_ClearTexture_005D15A0(self);
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1620 eax(ecx)
extern "C" void* Lit_SingleTexture_Construct_005D1620(Lit_SingleTexture* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066BDF8);
    self->vtable = (void**)vt_Lit_SingleTexture_0066BE14;
    self->texture = nullptr;
    return self;
}

// @fn 0x005D1650 eax()
extern "C" void* Lit_SingleTexture_GetName_005D1650()
{
    return g_0066BDF8;
}

// @fn 0x005D1690 eax(ecx)
extern "C" void* Lit_SingleTexture_UVAnim_Construct_005D1690(Lit_SingleTexture_UVAnim* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066BE58);
    self->vtable = (void**)vt_Lit_SingleTexture_UVAnim_0066BE7C;
    self->texture = nullptr;
    return self;
}

// @fn 0x005D16C0 eax()
extern "C" void* Lit_SingleTexture_UVAnim_GetName_005D16C0()
{
    return g_0066BE58;
}

// @fn 0x005D17C0 eax(ecx)
extern "C" void* Lit_TexReconfig_Construct_005D17C0(Lit_TexReconfig* self)
{
    Unlit_SingleTexture_Construct_005D2090(self);
    self->vtable = (void**)vt_Lit_TexReconfig_0066BEC4;
    self->texture = nullptr;
    return self;
}

// @fn 0x005D17E0 eax()
extern "C" void* Lit_TexReconfig_GetName_005D17E0()
{
    return g_0066C174;
}

// @fn 0x005D17F0 void(ecx)
extern "C" void Lit_TexReconfig_Destruct_005D17F0(Lit_TexReconfig* self)
{
    self->vtable = (void**)vt_Lit_TexReconfig_0066BEC4;
    Lit_SingleTexture_ClearTexture_004156E1(self);
    Unlit_SingleTexture_Destruct_005D2160(self);
}

// @fn 0x005D1920 void(s0)
extern "C" void Sub_005D1920(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 0x7005;
}

// @fn 0x005D1930 al()
extern "C" uint8_t ReturnTrue_005D1930()
{
    return 1;
}

// @fn 0x005D1B90 al(ecx,s0,s1)
extern "C" uint8_t PostProcess_SetTextures_005D1B90(PostProcess* self, word_t a1, word_t a2)
{
    self->backBufferTexture = (void*)(a1);
    self->frontBufferTexture = (void*)(a2);
    return 1;
}

// @fn 0x005D1BB0 eax(ecx)
extern "C" void* PostProcess_Construct_005D1BB0(PostProcess* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066BF04);
    self->sampleOffset = 0.0f;
    self->gamma = 0.0f;
    self->blend = 0.0f;
    self->vtable = (void**)vt_PostProcess_0066BFC4;
    self->backBufferTexture = nullptr;
    self->frontBufferTexture = nullptr;
    self->gammaTexture = nullptr;
    PostProcess_CacheParameters_005D1830(self);
    return self;
}

// @fn 0x005D1C00 eax()
extern "C" void* PostProcess_GetName_005D1C00()
{
    return g_0066BF04;
}

// @fn 0x005D1C10 void(ecx)
extern "C" void PostProcess_Destruct_005D1C10(PostProcess* self)
{
    self->vtable = (void**)vt_PostProcess_0066BFC4;
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1D60 al(ecx,s0)
extern "C" uint8_t PostProcess_SetTexture_005D1D60(PostProcess* self, word_t a1)
{
    self->backBufferTexture = (void*)(a1);
    return 1;
}

// @fn 0x005D1D70 al(ecx,s0,s1,s2)
extern "C" uint8_t PostProcess2_SetTextures_005D1D70(PostProcess2* self, word_t a1, word_t a2, word_t a3)
{
    self->backBufferTexture = (void*)(a1);
    self->gammaTexture = (void*)(a3);
    self->frontBufferTexture = (void*)(a2);
    return 1;
}

// @fn 0x005D1E20 eax()
extern "C" void* PostProcess2_GetName_005D1E20()
{
    return g_0066C004;
}

// @fn 0x005D1E30 void(ecx)
extern "C" void PostProcess2_Destruct_005D1E30(PostProcess2* self)
{
    self->vtable = (void**)vt_PostProcess2_0066C024;
    Shader_Destruct_00608190(self);
}

// @fn 0x005D1E90 void(s0)
extern "C" void Sub_005D1E90(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 0x7007;
}

// @fn 0x005D1EA0 al(ecx,s0)
extern "C" uint8_t ShadowRender_Begin_005D1EA0(ShadowRender* self, word_t a1)
{
    ApplyTextureStates_00607F90(1);
    ApplyAddressModes_006080C0(1);
    return Shader_SelectDefaultTechnique_00607A00(self, a1);
}

// @fn 0x005D1F10 eax(ecx)
extern "C" void* ShadowRender_Construct_005D1F10(ShadowRender* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066C064);
    self->vtable = (void**)vt_ShadowRender_0066C084;
    self->texture = nullptr;
    ShadowRender_CacheParameters_005D1E60(self);
    return self;
}

// @fn 0x005D1F40 eax()
extern "C" void* ShadowRender_GetName_005D1F40()
{
    return g_0066C064;
}

// @fn 0x005D1F80 eax(ecx)
extern "C" void* UnLit_32IndTexture_Construct_005D1F80(UnLit_32IndTexture* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066C0C4);
    self->texture = nullptr;
    AT(word_t, self, 0x4) = 0;
    self->vtable = (void**)vt_UnLit_32IndTexture_0066C0DC;
    return self;
}

// @fn 0x005D1FB0 eax()
extern "C" void* UnLit_32IndTexture_GetName_005D1FB0()
{
    return g_0066C0C4;
}

// @fn 0x005D2000 eax(ecx)
extern "C" void* Unlit_NoTexture_Construct_005D2000(Unlit_NoTexture* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066C11C);
    self->vtable = (void**)vt_Unlit_NoTexture_0066C134;
    return self;
}

// @fn 0x005D2020 eax()
extern "C" void* Unlit_NoTexture_GetName_005D2020()
{
    return g_0066C11C;
}

// @fn 0x005D2030 void(s0)
extern "C" void Sub_005D2030(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 5;
}

// @fn 0x005D2040 al(ecx,s0)
extern "C" uint8_t Unlit_NoTexture_Begin_005D2040(Unlit_NoTexture* self, word_t a1)
{
    SetRenderState_0060BFC0(31, 0);
    return Shader_SelectDefaultTechnique_00607A00(self, a1);
}

// @fn 0x005D2060 void(ecx)
extern "C" void Unlit_NoTexture_Destruct_005D2060(Unlit_NoTexture* self)
{
    self->vtable = (void**)vt_Unlit_NoTexture_0066C134;
    Shader_Destruct_00608190(self);
}

// @fn 0x005D20C0 al(ecx,s0)
extern "C" uint8_t Unlit_SingleTexture_Begin_005D20C0(Unlit_SingleTexture* self, word_t a1)
{
    SetRenderState_0060BFC0(31, 0);
    ApplyTextureStates_00607F90(1);
    ApplyAddressModes_006080C0(1);
    return Shader_SelectDefaultTechnique_00607A00(self, a1);
}

// @fn 0x005D21C0 al(ecx,s0)
extern "C" uint8_t Unlit_SingleTexture_TexClamp_Begin_005D21C0(Unlit_SingleTexture_TexClamp* self, word_t a1)
{
    SetRenderState_0060BFC0(31, 0);
    ApplyTextureStates_00607F90(1);
    ApplyAddressModes_006080C0(1);
    SetSamplerState_0060BCB0(0, 3, 0);
    return Shader_SelectDefaultTechnique_00607A00(self, a1);
}

// @fn 0x005D2200 al(ecx)
extern "C" uint8_t Unlit_SingleTexture_TexClamp_ClearTexture_005D2200(Unlit_SingleTexture_TexClamp* self)
{
    self->texture = nullptr;
    return 1;
}

// @fn 0x005D2260 eax(ecx)
extern "C" void* Unlit_SingleTexture_TexClamp_Construct_005D2260(Unlit_SingleTexture_TexClamp* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066C1CC);
    self->vtable = (void**)vt_Unlit_SingleTexture_TexClamp_0066C1F4;
    self->texture = nullptr;
    Unlit_SingleTexture_TexClamp_CacheParameters_005D2190(self);
    return self;
}

// @fn 0x005D2290 eax()
extern "C" void* Unlit_SingleTexture_TexClamp_GetName_005D2290()
{
    return g_0066C1CC;
}

// @fn 0x00607C00 st0(ecx)
extern "C" float Shader_GetAmbientAlpha_00607C00(Shader* self)
{
    return self->ambientAlpha;
}

// @fn 0x00607C40 al(s0,s1)
extern "C" uint8_t Shader_SetLightPosition_00607C40(uint8_t* a1, word_t a2)
{
    AT(float, (g_LightPosX_0079C064 + (a2 * 4)), 0x0) = AT(float, a1, 0x0);
    AT(float, (g_LightPosY_0079C074 + (a2 * 4)), 0x0) = AT(float, a1, 0x4);
    AT(float, (g_LightPosZ_0079C084 + (a2 * 4)), 0x0) = AT(float, a1, 0x8);
    AT(float, (g_LightOneOverRange_006DA258 + (a2 * 4)), 0x0) = AT(float, a1, 0xC);
    return 1;
}

// @fn 0x00607C80 al(s0,s1)
extern "C" uint8_t Shader_ReturnFalse_00607C80(word_t a1, word_t a2)
{
    return 0;
}

// @fn 0x00607C90 al(s0,s1)
extern "C" uint8_t Shader_SetLightColour_00607C90(uint8_t* a1, word_t a2)
{
    AT(float, (g_LightColR_0079C094 + (a2 * 4)), 0x0) = AT(float, a1, 0x0);
    AT(float, (g_LightColG_0079C0A4 + (a2 * 4)), 0x0) = AT(float, a1, 0x4);
    AT(float, (g_LightColB_0079C0B4 + (a2 * 4)), 0x0) = AT(float, a1, 0x8);
    AT(float, (g_LightSpecular_0079C0C4 + (a2 * 4)), 0x0) = AT(float, a1, 0xC);
    return 1;
}

// @fn 0x0060D7C0 eax(ecx)
extern "C" void* ShaderManager_t_ShaderManager_t_0060D7C0(ShaderManager_t* self)
{
    ShaderManager_t_Construct_0060D5C0(self);
    return self;
}
