// The last step of a frame: the finished picture goes from the game's own back buffer texture
// to the screen's back buffer, through the colour ramp shader when effects are wanted.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/PostProcess2.h"

enum { kNumRampTextures = 3 };

// The game's own numbering, see SetRenderState (0060BFC0).
enum {
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_AlphaBlend = 12,
    kState_Fog = 21,
    kState_CullMode = 41,
    kState_BlendOp = 43,
};

// Values of the states above, as in Direct3D.
enum {
    kBlend_Zero = 1,
    kBlend_One = 2,
    kBlend_SourceAlpha = 5,
    kBlend_InverseSourceAlpha = 6,
    kBlendOp_Add = 1,
    kCull_None = 1,
};

enum {
    kShader_UnlitSingleTexture = 4,
    kShader_PostProcess2 = 13,
    kShader_None = 14,
};

// IDirect3DDevice9, IDirect3DTexture9 and IUnknown vtable offsets
enum {
    kDevice_GetBackBuffer = 0x48,
    kDevice_StretchRect = 0x88,
    kDevice_SetRenderTarget = 0x94,
    kTexture_GetSurfaceLevel = 0x48,
    kUnknown_Release = 0x08,
};

extern "C" {
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x00606C90 eax()
Texture_t* CVideo_t_GetCurrentBackBuffer_00606C90();
// @abi 0x00606CA0 eax()
Texture_t* CVideo_t_GetPreviousBackBuffer_00606CA0();
// Shared code: reads the D3D texture at 2C of a texture.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(Texture_t* self);
// @abi 0x005CA650 al(ecx)
bool Texture_t_SetRenderTarget_005CA650(Texture_t* self);

// @abi 0x0060CEA0 void()
void Begin2DMode_0060CEA0();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);

// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D560 eax(ecx,s0)
Shader* ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t* self, int32_t index);
// @abi 0x005D1D70 al(ecx,s0,s1,s2)
uint8_t PostProcess2_SetTextures_005D1D70(
    PostProcess2* self, Texture_t* backBuffer, Texture_t* frontBuffer, Texture_t* gamma);

extern int32_t g_MultisampleSetting_007604E4;  // 0 is off
extern bool g_StereoMode_007604F8;
extern bool g_DrawingDiscMessage_007064DD;  // set while CheckDiscStatus draws its message
extern uint32_t g_ColourRampTextureIndex_0079B034;
extern Texture_t g_ColourRampTextures_0079B038[kNumRampTextures];
extern uint32_t g_ColourRampLayerColour_0079BF54;
}

// The surface of the screen's back buffer; the caller releases it.
static void* GetScreenSurface()
{
    void* surface;
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_GetBackBuffer), device, (uint32_t)0, (uint32_t)0, (uint32_t)0, &surface);
    return surface;
}

static void ReleaseSurface(void* surface)
{
    CallStd<uint32_t>(VFUNC(surface, kUnknown_Release), surface);
}

// Makes the screen's back buffer the render target.
static void DrawToScreen()
{
    void* surface = GetScreenSurface();
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetRenderTarget), device, (uint32_t)0, surface);
    ReleaseSurface(surface);
}

// With multisampling the scene was drawn straight to the screen's back buffer: copies it to the texture.
static void CopyScreenToBackBufferTexture()
{
    void* screenSurface = GetScreenSurface();
    void* texture = cAI_GoalDefinition_t_GetType_0045EC60(CVideo_t_GetCurrentBackBuffer_00606C90());
    void* textureSurface;
    CallStd<int32_t>(VFUNC(texture, kTexture_GetSurfaceLevel), texture, (uint32_t)0, &textureSurface);

    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_StretchRect), device, screenSurface, (void*)nullptr, textureSurface,
                     (void*)nullptr, (uint32_t)0);
    ReleaseSurface(screenSurface);
    ReleaseSurface(textureSurface);
}

static void DrawFullScreen(Texture_t* texture, int32_t alpha)
{
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 255, 255, 255, alpha, texture, false, 0, 0);
}

// Puts the finished frame on the screen's back buffer. With effects, the previous frame is first
// blended over it (as strongly as the colour ramp's layer colour is bright) and the colour ramp is
// applied on the way; without them it is a plain copy. Does nothing in stereo mode.
// @fn 0x00605EF0 void(s0:b)
extern "C" void RenderPostEffects_00605EF0(bool drawEffects)
{
    if (g_StereoMode_007604F8) {
        return;
    }
    if (g_MultisampleSetting_007604E4 > 0) {
        CopyScreenToBackBufferTexture();
    }

    if (drawEffects && !g_DrawingDiscMessage_007064DD) {
        Begin2DMode_0060CEA0();
        PushSetRenderState_00609600(kState_DepthWrite, 0);
        PushSetRenderState_00609600(kState_DepthTest, 0);
        PushSetRenderState_00609600(kState_AlphaBlend, 0);
        PushSetRenderState_00609600(kState_Fog, 0);
        PushSetRenderState_00609600(kState_CullMode, kCull_None);
        PushSetRenderState_00609600(kState_SourceBlend, kBlend_SourceAlpha);
        PushSetRenderState_00609600(kState_DestBlend, kBlend_InverseSourceAlpha);
        PushSetRenderState_00609600(kState_BlendOp, kBlendOp_Add);
        PushSetRenderState_00609600(kState_AlphaBlend, 1);

        // The previous frame over this one.
        uint32_t colour = g_ColourRampLayerColour_0079BF54;
        int32_t average = (int32_t)((colour & 0xFF) + ((colour >> 16) & 0xFF) + ((colour >> 8) & 0xFF)) / 3;
        ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t_GetInstance_0060D7D0(), kShader_UnlitSingleTexture);
        Texture_t_SetRenderTarget_005CA650(CVideo_t_GetCurrentBackBuffer_00606C90());
        DrawFullScreen(CVideo_t_GetPreviousBackBuffer_00606CA0(), average);

        // The result to the screen, through the colour ramp.
        PostProcess2* shader = (PostProcess2*)ShaderManager_t_SetOverrideShader_0060D560(
            ShaderManager_t_GetInstance_0060D7D0(), kShader_PostProcess2);
        Texture_t* ramp = &g_ColourRampTextures_0079B038[g_ColourRampTextureIndex_0079B034];
        Texture_t* previous = CVideo_t_GetPreviousBackBuffer_00606CA0();
        Texture_t* current = CVideo_t_GetCurrentBackBuffer_00606C90();
        PostProcess2_SetTextures_005D1D70(shader, current, previous, ramp);
        DrawToScreen();
        DrawFullScreen(CVideo_t_GetCurrentBackBuffer_00606C90(), 255);
        ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t_GetInstance_0060D7D0(), kShader_None);
    } else {
        Begin2DMode_0060CEA0();
        PushSetRenderState_00609600(kState_DepthWrite, 0);
        PushSetRenderState_00609600(kState_DepthTest, 0);
        PushSetRenderState_00609600(kState_AlphaBlend, 0);
        PushSetRenderState_00609600(kState_SourceBlend, kBlend_One);
        PushSetRenderState_00609600(kState_DestBlend, kBlend_Zero);
        PushSetRenderState_00609600(kState_Fog, 0);
        PushSetRenderState_00609600(kState_CullMode, kCull_None);
        if (g_MultisampleSetting_007604E4 <= 0) {
            DrawToScreen();  // with multisampling it is the render target already
        }
        DrawFullScreen(CVideo_t_GetCurrentBackBuffer_00606C90(), 255);
    }

    PopAllRenderStates_006095E0();
    End2DMode_0060CEB0();
}
