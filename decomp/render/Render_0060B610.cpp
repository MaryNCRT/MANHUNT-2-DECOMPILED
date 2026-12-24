// Switching the renderer in and out of 2D drawing, and sending the cached render states to Direct3D again.
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"

// The engine's render state numbers (GetRenderState / SetRenderState)
enum {
    kState_Texture = 1,
    kState_TextureAddress = 2,    // only stored here; the shaders turn it into sampler states
    kState_DepthTest = 6,
    kState_ShadeMode = 7,
    kState_DepthWrite = 8,
    kState_Unknown9 = 9,          // reading it gives nothing back
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_AlphaBlend = 12,
    kState_ColourWrite = 13,
    kState_AlphaTest = 14,
    kState_AlphaFunction0 = 15,
    kState_AlphaFunction1 = 16,
    kState_AlphaUnknown17 = 17,   // set together with the alpha test
    kState_AlphaReference0 = 18,
    kState_AlphaReference1 = 19,
    kState_Fog = 21,
    kState_FogColour = 22,        // the fog colour and the parameters are passed by address
    kState_FogMode = 23,
    kState_FogParameter0 = 26,
    kState_FogParameter1 = 27,
    kState_FogParameter2 = 28,
    kState_FogParameter3 = 29,
    kState_Lighting = 31,
    kState_DepthBias = 32,        // a float, passed as its bits
    kState_DepthFunction = 33,
    kState_CullMode = 41,
};

enum { kShadeMode_Gouraud = 2 };
enum { kBlend_SourceAlpha = 5, kBlend_InverseSourceAlpha = 6 };
enum { kCull_None = 1 };

// What Begin2D is asked to do
enum { k2D_Begin = 0, k2D_End = 1 };

extern "C" {
// @abi 0x0060A280 void()
void DisableDepth_0060A280();
// @abi 0x00609550 void()
void PopDepthState_00609550();
// @abi 0x0060B790 eax(s0,s1)
int32_t GetRenderState_0060B790(int32_t state, void* value);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t sourceBlend, word_t destBlend);
// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D520 eax(ecx,s0,s1)
Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned);

// The states Begin2D saves. GetRenderState writes only a byte for some of them.
extern uint32_t g_SavedSourceBlend_0079D128;
extern uint32_t g_SavedDestBlend_0079D130;
extern uint32_t g_SavedAlphaBlend_0079D138;
extern uint32_t g_SavedTexture_0079D148;   // never filled in: the texture cannot be read back
extern uint32_t g_SavedFog_0079D14C;
extern uint32_t g_SavedShadeMode_0079D150;
extern uint32_t g_SavedState9_0079D154;    // never filled in either
extern uint32_t g_SavedTextureAddress_0079D158;
extern uint32_t g_SavedCullMode_0079D15C;
extern uint8_t g_Is2DActive_0079D264;

// The current render states
extern uint8_t g_ForceRenderStates_0079D660;  // SetRenderState applies a state even if it has not changed
extern uint8_t g_FogEnabled_0079D661;
extern uint8_t g_AlphaTestEnabled_0079D662;
extern int32_t g_FogMode_0079D664;
extern uint8_t g_AlphaReferences_0079D668[2];
extern uint8_t g_LightingEnabled_0079D66B;
extern float g_DepthBias_0079D66C;            // the negative of what was asked for
extern uint32_t g_CurrentFogColour_006DA274;
extern float g_FogParameter0_006DA278;
extern float g_FogParameter1_006DA27C;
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
extern int32_t g_DepthFunction_006DA2AC;
extern int32_t g_CullMode_006DA2B0;
}

// With 0, saves the render states and sets the ones 2D drawing needs; with 1, restores them.
// @fn 0x0060B610 void(s0)
extern "C" void Begin2D_0060B610(int32_t action)
{
    if (action == k2D_Begin) {
        g_Is2DActive_0079D264 = 1;
        DisableDepth_0060A280();
        GetRenderState_0060B790(kState_Texture, &g_SavedTexture_0079D148);
        GetRenderState_0060B790(kState_Fog, &g_SavedFog_0079D14C);
        GetRenderState_0060B790(kState_AlphaBlend, &g_SavedAlphaBlend_0079D138);
        GetRenderState_0060B790(kState_ShadeMode, &g_SavedShadeMode_0079D150);
        GetRenderState_0060B790(kState_Unknown9, &g_SavedState9_0079D154);
        GetRenderState_0060B790(kState_TextureAddress, &g_SavedTextureAddress_0079D158);
        GetRenderState_0060B790(kState_CullMode, &g_SavedCullMode_0079D15C);
        GetRenderState_0060B790(kState_SourceBlend, &g_SavedSourceBlend_0079D128);
        GetRenderState_0060B790(kState_DestBlend, &g_SavedDestBlend_0079D130);

        SetRenderState_0060BFC0(kState_Texture, 0);
        SetRenderState_0060BFC0(kState_Fog, 0);
        SetRenderState_0060BFC0(kState_AlphaBlend, 1);
        SetRenderState_0060BFC0(kState_ShadeMode, kShadeMode_Gouraud);
        SetRenderState_0060BFC0(kState_Unknown9, 0);
        SetRenderState_0060BFC0(kState_TextureAddress, 0);
        SetRenderState_0060BFC0(kState_CullMode, kCull_None);
        SetBlendFunc_00609480(kBlend_SourceAlpha, kBlend_InverseSourceAlpha);
        ShaderManager_t_SetShader_0060D520(ShaderManager_t_GetInstance_0060D7D0(), 0, 0);
    } else if (action == k2D_End) {
        g_Is2DActive_0079D264 = 0;
        PopDepthState_00609550();
        SetRenderState_0060BFC0(kState_Texture, g_SavedTexture_0079D148);
        SetRenderState_0060BFC0(kState_Fog, g_SavedFog_0079D14C);
        SetRenderState_0060BFC0(kState_AlphaBlend, g_SavedAlphaBlend_0079D138);
        SetRenderState_0060BFC0(kState_ShadeMode, g_SavedShadeMode_0079D150);
        SetRenderState_0060BFC0(kState_Unknown9, g_SavedState9_0079D154);
        SetRenderState_0060BFC0(kState_TextureAddress, g_SavedTextureAddress_0079D158);
        SetRenderState_0060BFC0(kState_CullMode, g_SavedCullMode_0079D15C);
        SetBlendFunc_00609480(g_SavedSourceBlend_0079D128, g_SavedDestBlend_0079D130);
    }
}

// Sends most of the cached render states to Direct3D again, changed or not: after a device reset, for example.
// The shade mode, the texture address mode and the states from 34 on (except the cull mode) are left out.
// @fn 0x0060CEC0 void()
extern "C" void ResendRenderStates_0060CEC0()
{
    g_ForceRenderStates_0079D660 = 1;
    SetRenderState_0060BFC0(kState_DepthTest, g_DepthTestEnabled_006DA2A3);
    SetRenderState_0060BFC0(kState_DepthWrite, g_DepthWriteEnabled_006DA2A2);
    SetRenderState_0060BFC0(kState_SourceBlend, g_SourceBlend_006DA28C);
    SetRenderState_0060BFC0(kState_DestBlend, g_DestBlend_006DA290);
    SetRenderState_0060BFC0(kState_AlphaBlend, g_AlphaBlendEnabled_006DA2A0);
    SetRenderState_0060BFC0(kState_ColourWrite, g_ColourWriteEnabled_006DA2A1);
    SetRenderState_0060BFC0(kState_AlphaTest, g_AlphaTestEnabled_0079D662);
    SetRenderState_0060BFC0(kState_AlphaFunction0, g_AlphaFunctions_006DA294[0]);
    SetRenderState_0060BFC0(kState_AlphaFunction1, g_AlphaFunctions_006DA294[1]);
    SetRenderState_0060BFC0(kState_AlphaUnknown17, g_AlphaState17_006DA29C);
    SetRenderState_0060BFC0(kState_AlphaReference0, g_AlphaReferences_0079D668[0]);
    SetRenderState_0060BFC0(kState_AlphaReference1, g_AlphaReferences_0079D668[1]);
    SetRenderState_0060BFC0(kState_Fog, g_FogEnabled_0079D661);
    SetRenderState_0060BFC0(kState_FogColour, (word_t)&g_CurrentFogColour_006DA274);
    SetRenderState_0060BFC0(kState_FogMode, g_FogMode_0079D664);
    SetRenderState_0060BFC0(kState_FogParameter0, (word_t)&g_FogParameter0_006DA278);
    SetRenderState_0060BFC0(kState_FogParameter1, (word_t)&g_FogParameter1_006DA27C);
    SetRenderState_0060BFC0(kState_FogParameter2, (word_t)&g_FogParameter2_006DA284);
    SetRenderState_0060BFC0(kState_FogParameter3, (word_t)&g_FogParameter3_006DA288);
    SetRenderState_0060BFC0(kState_Lighting, g_LightingEnabled_0079D66B);

    // The original's bug: SetRenderState stores the bias negated, so each resend flips its sign.
    uint32_t depthBiasBits;
    memcpy(&depthBiasBits, &g_DepthBias_0079D66C, sizeof(depthBiasBits));
    SetRenderState_0060BFC0(kState_DepthBias, depthBiasBits);

    SetRenderState_0060BFC0(kState_DepthFunction, g_DepthFunction_006DA2AC);
    SetRenderState_0060BFC0(kState_CullMode, g_CullMode_006DA2B0);
    g_ForceRenderStates_0079D660 = 0;
}
