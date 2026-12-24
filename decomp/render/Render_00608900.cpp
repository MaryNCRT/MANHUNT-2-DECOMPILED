// The renderer's lower layer: the immediate-mode batch (CIm_t) that collects 2D and 3D vertices,
// the cached render and sampler states over Direct3D 9, the transform matrices, and the static
// constructors of a few renderer globals.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/TextureManager_t.h"

// One vertex of the immediate batch. The 2D and 3D paths share the layout.
struct ImVertex {
    float x, y, z;
    uint32_t colour;  // 0xAARRGGBB
    float u, v;
};
MH2_SIZE(ImVertex, 0x18);

struct ColourRGBA {
    uint8_t red, green, blue, alpha;
};
MH2_SIZE(ColourRGBA, 4);

// D3DVIEWPORT9
struct Viewport {
    uint32_t x, y, width, height;
    float minZ, maxZ;
};
MH2_SIZE(Viewport, 0x18);

// What the immediate batch is made of
enum {
    kPrimitive_Lines = 0,
    kPrimitive_Triangles = 1,
    kPrimitive_Quads = 4,  // six vertices each
};

enum {
    kMaxBatchVertices = 2048,
    kMaxBatchTriangleVertices = 2046,  // the largest whole number of quads that fits
    kNumWorldMatrices = 52,
    kNumSkinMatrices = 64,
    kNumFrustumPlanes = 14,
    kSamplerStatesPerSampler = 13,
};

// The engine's render state numbers (the ones used here)
enum {
    kState_Texture = 1,
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_AlphaBlend = 12,
    kState_FogColour = 22,
    kState_Lighting = 31,
    kState_CullMode = 41,
};

// The engine's sampler state numbers
enum {
    kSampler_AddressU = 0,
    kSampler_AddressV = 1,
    kSampler_AddressW = 2,
    kSampler_MagFilter = 4,
    kSampler_MinFilter = 5,
};

// Direct3D 9 numbers
enum {
    kD3DRS_ShadeMode = 9,
    kD3DRS_SrcBlend = 19,
    kD3DRS_DestBlend = 20,
    kD3DTS_View = 2,
    kD3DTS_Projection = 3,
    kD3DCull_Clockwise = 2,
    kD3DCull_CounterClockwise = 3,
    kD3DCompare_GreaterEqual = 7,
    kD3DCompare_Always = 8,
};

// Byte offsets in the vtable of IDirect3DDevice9
enum {
    kDevice_SetTransform = 0xB0,
    kDevice_SetViewport = 0xBC,
    kDevice_SetRenderState = 0xE4,
    kDevice_SetSamplerState = 0x114,
};

extern "C" {
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool a5, bool a6);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t a1, word_t a2);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
// The four corners in the order top left, top right, bottom right, bottom left.
// @abi 0x0060A3B0 al(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
uint8_t CIm_t_AddSpriteQuad_0060A3B0(float x, float y, float width, float height,
                                     float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4,
                                     int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                     int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                     int32_t r3, int32_t g3, int32_t b3, int32_t a3,
                                     int32_t r4, int32_t g4, int32_t b4, int32_t a4);
// @abi 0x0060AD50 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
int32_t CIm_t_AddSpriteUV_0060AD50(float x, float y, float width, float height,
                                   float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4,
                                   int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                   int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                   int32_t r3, int32_t g3, int32_t b3, int32_t a3,
                                   int32_t r4, int32_t g4, int32_t b4, int32_t a4);
// @abi 0x0060B790 void(s0,s1)
void GetRenderState_0060B790(int32_t state, void* value);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
word_t PopRenderState_006095B0();
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Returns the first field; the linker folded every such getter into this one.
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
int32_t Shader_SetWorldMatrix_00607A30(Shader* self, const Matrix* matrix);
int32_t Shader_SetWorldViewProjection_00607AC0(Shader* self, const Matrix* matrix);
int32_t Shader_SetViewMatrices_00607B60(Shader* self, const Matrix* view, const Matrix* inverseView);
int32_t Shader_SetBoneMatrix_00607BB0(Shader* self, const Matrix* matrix, uint32_t bone);
int32_t Shader_SetFogAttributes_00607DA0(Shader* self, float x, float y, float z);
int32_t Shader_SetFogColour_00607DE0(Shader* self, uint32_t colour);
int32_t Shader_SetAlphaTest_00607EB0(Shader* self, const uint32_t* values);
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
const Matrix* GetViewProjectionMatrix_0060BDF0();
const Matrix* GetWorldMatrix_0060BED0(uint32_t index);
void MatrixCopy_0060BF50(const Matrix* source, Matrix* dest);
Matrix* imp_D3DXMatrixInverse(Matrix* out, float* determinant, const Matrix* in);
Matrix* imp_D3DXMatrixMultiply(Matrix* out, const Matrix* a, const Matrix* b);
Matrix* imp_D3DXMatrixTranspose(Matrix* out, const Matrix* in);
void CVideo_t_Init_00606EC0();
// @abi 0x00606C80 void()
void Sub_00606C80();
// @abi 0x00606270 void()
void CColourRamp_t_Update_00606270();
// Takes nothing: its only "read" of eax is `or eax, -1`. The @abi line for it in
// small/platform/GameApp_Constructor_004DF400.cpp, eax(eax), is wrong.
void InitRenderStateCache_0060D020();
void Sub_00636CF0();
void Sub_00636D00();
void StaticDtorFrustumPlanes_00636D50();

// The immediate batch (CIm_t is all static)
extern float g_ImDepth2D_0079D0EC;             // z given to every 2D vertex
extern int32_t g_ImSkipOffscreenTest_0079D0F0;   // non-zero: sprites off the screen are added too
extern ImVertex* g_ImVertices_0079D0F4;
extern ImVertex* g_ImNextVertex_0079D0F8;
extern uint32_t g_ImMaxVertices_0079D0FC;
extern void* g_ImTexture_0079D100;
extern const Matrix* g_ImMatrix_0079D104;
extern word_t g_ImUnknown_0079D108;            // only ever written
extern int32_t g_ImPrimitive_0079D10C;

// Saved render states
extern ColourRGBA g_FogColour_0079D110;
extern ColourRGBA g_SavedFogColour_0079D114;
extern int32_t g_DepthStateDepth_0079D124;
extern word_t g_SavedDepthTest_0079D140;
extern word_t g_SavedDepthWrite_0079D144;
extern int32_t g_RenderStateStackSize_0079D160;
extern uint8_t g_AdditiveFog_0079D265;

// Current render states
extern int32_t g_SamplerStates_0079D270[];     // 16 samplers of 13 states
extern uint32_t g_RenderStateLocks_0079D5B0[]; // one bit per state
extern uint8_t g_AlphaTestEnabled_0079D662;
extern uint8_t g_AlphaReferences_0079D668[2];
extern int32_t g_SourceBlend_006DA28C;
extern int32_t g_DestBlend_006DA290;
extern int32_t g_AlphaFunctions_006DA294[2];
extern int32_t g_ShadeMode_006DA2A4;

// Transforms
extern uint8_t g_ViewMatrixLocked_0079D672;
extern Matrix g_ViewMatrix_0079D678;
extern Matrix g_WorldMatrices_0079D6B8[];      // kNumWorldMatrices
extern Matrix g_ProjectionMatrix_0079E3F8;
extern Matrix g_InverseViewMatrix_0079E438;
extern Matrix g_InverseViewTransposed_0079E478;
extern Matrix g_ViewProjectionMatrix_0079E4F8;

extern TextureManager_t g_TextureManager_0075BDB8;
extern Matrix g_SkinMatrices_0077B680[kNumSkinMatrices];
extern Matrix g_Matrices_0077C680[kNumSkinMatrices];
extern Vec4 g_FrustumPlanes_0077E718[kNumFrustumPlanes];
extern float g_ScreenScaleX_0077D784;
extern float g_DefaultViewWidth_006D25F4;

void CIm_t_AddVertex2D_00608900(float x, float y, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
int32_t CIm_t_DrawTriangle2D_006089A0(float x1, float y1, float x2, float y2, float x3, float y3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
void CIm_t_SetTexture3D_00608A80(void* texture, const Matrix* matrix, word_t a3);
void CIm_t_SetTexture2D_00609910(void* texture);
void CIm_t_BeginQuads2D_00609AE0(void* texture);
int32_t CIm_t_AddSprite_0060ACD0(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha);
}

static uint32_t PackColour(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    return ((uint32_t)alpha << 24) | ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
}

// How many vertices the batch may hold: triangles and quads stop at a whole number of them.
static uint32_t MaxVerticesFor(int32_t primitive)
{
    if (primitive == kPrimitive_Triangles || primitive == kPrimitive_Quads) {
        return kMaxBatchTriangleVertices;
    }
    return kMaxBatchVertices;
}

// The shader that is drawing now.
static Shader* CurrentShader()
{
    return AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
}

static void SetDeviceRenderState(void* device, uint32_t state, uint32_t value)
{
    CallStd<int32_t>(VFUNC(device, kDevice_SetRenderState), device, state, value);
}

static void SetDeviceTransform(uint32_t transform, const Matrix* matrix)
{
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetTransform), device, transform, matrix);
}

// Appends a vertex to the 2D batch, at the current 2D depth. The caller watches the space.
// @fn 0x00608900 void(s0,s1,s2,s3,s4:b,s5:b,s6:b,s7:b)
extern "C" void CIm_t_AddVertex2D_00608900(float x, float y, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    ImVertex* vertex = g_ImNextVertex_0079D0F8;
    vertex->x = x;
    vertex->y = y;
    vertex->z = g_ImDepth2D_0079D0EC;
    vertex->u = u;
    vertex->v = v;
    vertex->colour = PackColour(red, green, blue, alpha);
    g_ImNextVertex_0079D0F8++;
}

// Adds a 2D triangle with its own texture coordinates and colour at each corner.
// @fn 0x006089A0 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23)
extern "C" int32_t CIm_t_DrawTriangle2D_006089A0(float x1, float y1, float x2, float y2, float x3, float y3,
                                                 float u1, float v1, float u2, float v2, float u3, float v3,
                                                 int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                                 int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                                 int32_t r3, int32_t g3, int32_t b3, int32_t a3)
{
    CIm_t_AddVertex2D_00608900(x1, y1, u1, v1, (uint8_t)r1, (uint8_t)g1, (uint8_t)b1, (uint8_t)a1);
    CIm_t_AddVertex2D_00608900(x2, y2, u2, v2, (uint8_t)r2, (uint8_t)g2, (uint8_t)b2, (uint8_t)a2);
    CIm_t_AddVertex2D_00608900(x3, y3, u3, v3, (uint8_t)r3, (uint8_t)g3, (uint8_t)b3, (uint8_t)a3);
    return 1;
}

// Starts an empty 3D batch with a texture and an optional matrix applied to its vertices.
// @fn 0x00608A80 void(s0,s1,s2)
extern "C" void CIm_t_SetTexture3D_00608A80(void* texture, const Matrix* matrix, word_t a3)
{
    g_ImTexture_0079D100 = texture;
    g_ImNextVertex_0079D0F8 = g_ImVertices_0079D0F4;
    g_ImMatrix_0079D104 = matrix;
    g_ImUnknown_0079D108 = a3;
    g_ImMaxVertices_0079D0FC = MaxVerticesFor(g_ImPrimitive_0079D10C);
}

// Appends a vertex to the 3D batch, transformed by the batch's matrix if it has one, and draws
// the batch once it is full.
// @fn 0x00608C10 void(s0,s1,s2,s3,s4,s5:b,s6:b,s7:b,s8:b)
extern "C" void CIm_t_AddVertex3D_00608C10(float x, float y, float z, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    ImVertex* vertex = g_ImNextVertex_0079D0F8;
    Vec4 position = {x, y, z, 0.0f};
    if (g_ImMatrix_0079D104 != nullptr) {
        Vec3_TransformBy_00580410(&position, &position, g_ImMatrix_0079D104);
    }
    vertex->x = position.x;
    vertex->y = position.y;
    vertex->z = position.z;
    vertex->u = u;
    vertex->v = v;
    vertex->colour = PackColour(red, green, blue, alpha);

    g_ImNextVertex_0079D0F8++;
    int32_t bytesUsed = (int32_t)((uint8_t*)g_ImNextVertex_0079D0F8 - (uint8_t*)g_ImVertices_0079D0F4);
    if ((uint32_t)(bytesUsed / (int32_t)sizeof(ImVertex)) >= g_ImMaxVertices_0079D0FC) {
        CIm_t_Flush3D_00608AD0();
        g_ImNextVertex_0079D0F8 = g_ImVertices_0079D0F4;
    }
}

// Turns the test that drops sprites outside the screen off (true) or back on.
// @fn 0x004203D6 void(s0:b)
extern "C" void CIm_t_SetSkipOffscreenTest_004203D6(bool skip)
{
    g_ImSkipOffscreenTest_0079D0F0 = skip;
}

// Restores every render state still on the stack.
// @fn 0x006095E0 void()
extern "C" void PopAllRenderStates_006095E0()
{
    for (int32_t remaining = g_RenderStateStackSize_0079D160; remaining > 0; remaining--) {
        PopRenderState_006095B0();
    }
}

// Switches the fog to black, for things drawn additively, or back to the colour it had.
// @fn 0x00609640 void(s0:b)
extern "C" void SetAdditiveFogColour_00609640(bool additive)
{
    if (g_AdditiveFog_0079D265 == (uint8_t)additive) {
        return;
    }
    g_AdditiveFog_0079D265 = additive;
    if (additive) {
        GetRenderState_0060B790(kState_FogColour, &g_SavedFogColour_0079D114);
        g_FogColour_0079D110.red = 0;
        g_FogColour_0079D110.green = 0;
        g_FogColour_0079D110.blue = 0;
        g_FogColour_0079D110.alpha = 0xFF;
    } else {
        g_FogColour_0079D110 = g_SavedFogColour_0079D114;
    }
    SetRenderState_0060BFC0(kState_FogColour, (word_t)&g_FogColour_0079D110);
}

// Starts an empty 2D batch with a texture (null for plain colour).
// @fn 0x00609910 void(s0)
extern "C" void CIm_t_SetTexture2D_00609910(void* texture)
{
    void* current = texture;
    g_ImTexture_0079D100 = texture;
    GetRenderState_0060B790(kState_Texture, &current);
    if (current != texture) {
        SetRenderState_0060BFC0(kState_Texture, (word_t)texture);
    }
    g_ImMaxVertices_0079D0FC = MaxVerticesFor(g_ImPrimitive_0079D10C);
    g_ImNextVertex_0079D0F8 = g_ImVertices_0079D0F4;
}

// @fn 0x006099A0 void(s0)
extern "C" void CIm_t_BeginTriangles2D_006099A0(void* texture)
{
    g_ImPrimitive_0079D10C = kPrimitive_Triangles;
    CIm_t_SetTexture2D_00609910(texture);
}

// Adds a 2D triangle of one colour, with texture coordinates (0,0) (1,0) (1,1).
// @fn 0x006099B0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9)
extern "C" void CIm_t_DrawTriangle2DColour_006099B0(float x1, float y1, float x2, float y2, float x3, float y3,
                                                    int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    CIm_t_DrawTriangle2D_006089A0(x1, y1, x2, y2, x3, y3,
                                  0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
}

// Adds a 3D triangle of one colour, with texture coordinates (0,0) (1,0) (1,1).
// @fn 0x00609A30 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
extern "C" void CIm_t_DrawTriangle3DColour_00609A30(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                                    int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    CIm_t_DrawTriangle3D_00608F20(x1, y1, z1, x2, y2, z2, x3, y3, z3,
                                  0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
}

// @fn 0x00609AE0 void(s0)
extern "C" void CIm_t_BeginQuads2D_00609AE0(void* texture)
{
    g_ImPrimitive_0079D10C = kPrimitive_Quads;
    CIm_t_SetTexture2D_00609910(texture);
}

// @fn 0x00609AF0 void(s0,s1,s2)
extern "C" void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3)
{
    g_ImPrimitive_0079D10C = kPrimitive_Triangles;
    CIm_t_SetTexture3D_00608A80(texture, matrix, a3);
}

// Swaps clockwise and counter-clockwise culling, for mirrored drawing. No culling stays as it is.
// @fn 0x0060A240 void()
extern "C" void ToggleCullMode_0060A240()
{
    int32_t cullMode = 0;
    GetRenderState_0060B790(kState_CullMode, &cullMode);
    if (cullMode == kD3DCull_Clockwise) {
        SetRenderState_0060BFC0(kState_CullMode, kD3DCull_CounterClockwise);
    } else if (cullMode == kD3DCull_CounterClockwise) {
        SetRenderState_0060BFC0(kState_CullMode, kD3DCull_Clockwise);
    }
}

// Restores the saved depth test and depth write states.
// @fn 0x00609550 void()
extern "C" void PopDepthState_00609550()
{
    word_t depthTest = g_SavedDepthTest_0079D140;
    g_DepthStateDepth_0079D124--;
    SetRenderState_0060BFC0(kState_DepthTest, depthTest);
    SetRenderState_0060BFC0(kState_DepthWrite, g_SavedDepthWrite_0079D144);
}

// Adds a sprite of one colour that shows the whole texture.
// @fn 0x0060ACD0 eax(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" int32_t CIm_t_AddSprite_0060ACD0(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    return CIm_t_AddSpriteQuad_0060A3B0(x, y, width, height,
                                        0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
                                        red, green, blue, alpha,
                                        red, green, blue, alpha,
                                        red, green, blue, alpha,
                                        red, green, blue, alpha);
}

// Draws one sprite at once, if asked to with its rectangle corrected for the screen's shape.
// @fn 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
extern "C" void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                          void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2)
{
    if (adjustForAspect) {
        AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
    }
    CIm_t_BeginQuads2D_00609AE0(texture);
    CIm_t_AddSprite_0060ACD0(x, y, width, height, red, green, blue, alpha);
    CIm_t_Flush2D_00608730(flushArg1, flushArg2);
}

// Draws one sprite at once, showing the part of the texture from (left, top) to (right, bottom).
// @fn 0x0060AEC0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14)
extern "C" void CIm_t_DrawSpriteUV_0060AEC0(float x, float y, float width, float height, float left, float top, float right, float bottom,
                                            int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                            void* texture, word_t flushArg1, word_t flushArg2)
{
    CIm_t_BeginQuads2D_00609AE0(texture);
    CIm_t_AddSpriteUV_0060AD50(x, y, width, height,
                               left, top, right, top, right, bottom, left, bottom,
                               red, green, blue, alpha,
                               red, green, blue, alpha,
                               red, green, blue, alpha,
                               red, green, blue, alpha);
    CIm_t_Flush2D_00608730(flushArg1, flushArg2);
}

// Draws one 2D line at once. Unless told to keep it, the test for sprites outside the
// screen is off meanwhile and always on again afterwards.
// @fn 0x0060AF80 void(s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" void CIm_t_DrawLine2D_0060AF80(float x1, float y1, float x2, float y2, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                          int32_t keepOffscreenTest)
{
    if (keepOffscreenTest == 0) {
        g_ImSkipOffscreenTest_0079D0F0 = 1;
    }
    g_ImPrimitive_0079D10C = kPrimitive_Lines;
    CIm_t_SetTexture2D_00609910(nullptr);
    CIm_t_AddVertex2D_00608900(x1, y1, 0.0f, 0.0f, (uint8_t)red, (uint8_t)green, (uint8_t)blue, (uint8_t)alpha);
    CIm_t_AddVertex2D_00608900(x2, y2, 0.0f, 0.0f, (uint8_t)red, (uint8_t)green, (uint8_t)blue, (uint8_t)alpha);
    CIm_t_Flush2D_00608730(0, 0);
    if (keepOffscreenTest == 0) {
        g_ImSkipOffscreenTest_0079D0F0 = 0;
    }
}

// Translates an engine blend mode to D3DBLEND, which has the same numbers. For "zero" and "one"
// it also gives the constant factor as a colour mask. Unknown modes leave both outputs alone.
// @fn 0x0060BA80 void(ecx,eax,edx)
extern "C" void ConvertBlendMode_0060BA80(int32_t mode, uint32_t* d3dBlend, uint32_t* constantFactor)
{
    switch (mode) {
    case 1:
        *d3dBlend = 1;
        *constantFactor = 0;
        break;
    case 2:
        *d3dBlend = 2;
        *constantFactor = 0xFFFFFFFF;
        break;
    case 3: *d3dBlend = 3; break;
    case 4: *d3dBlend = 4; break;
    case 5: *d3dBlend = 5; break;
    case 6: *d3dBlend = 6; break;
    case 7: *d3dBlend = 7; break;
    case 8: *d3dBlend = 8; break;
    case 9: *d3dBlend = 9; break;
    case 10: *d3dBlend = 10; break;
    }
}

// Gives the current blend modes to Direct3D.
// @fn 0x0060BB10 void()
extern "C" void ApplyBlendModes_0060BB10()
{
    // Not initialised, as in the original: an unknown mode sends whatever was there.
    uint32_t sourceBlend;
    uint32_t destBlend;
    uint32_t unusedFactor;
    // The source's constant factor lands in destBlend, which the second call then sets.
    ConvertBlendMode_0060BA80(g_SourceBlend_006DA28C, &sourceBlend, &destBlend);
    ConvertBlendMode_0060BA80(g_DestBlend_006DA290, &destBlend, &unusedFactor);
    void* device = GetD3DDevice_00404010();
    SetDeviceRenderState(device, kD3DRS_SrcBlend, sourceBlend);
    SetDeviceRenderState(device, kD3DRS_DestBlend, destBlend);
}

// Gives the alpha test's reference values to the current shader; 0 lets everything pass.
// @fn 0x0060BB70 void()
extern "C" void ApplyAlphaTest_0060BB70()
{
    GetD3DDevice_00404010();
    uint32_t references[4] = {0, 0, 0, 0};
    if (g_AlphaTestEnabled_0079D662 != 0) {
        for (int32_t i = 0; i < 2; i++) {
            switch (g_AlphaFunctions_006DA294[i]) {
            case kD3DCompare_GreaterEqual:
                references[i] = g_AlphaReferences_0079D668[i];
                break;
            case kD3DCompare_Always:
                references[i] = 0;
                break;
            }
        }
    }
    Shader_SetAlphaTest_00607EB0(CurrentShader(), references);
}

// Translates an engine fog mode to D3DFOGMODE (3 linear, 1 exp, 2 exp2, 0 none).
// @fn 0x0060BBE0 eax(s0)
extern "C" int32_t ConvertFogMode_0060BBE0(int32_t mode)
{
    switch (mode) {
    case 0: return 3;
    case 1: return 1;
    case 2: return 2;
    default: return 0;
    }
}

// Gives the fog to the current shader. Only linear fog exists there: the mode and the last two
// numbers are ignored.
// @fn 0x0060BC10 void(s0:b,s1,s2,s3,s4,s5,s6)
extern "C" void ApplyFog_0060BC10(bool enabled, int32_t d3dFogMode, float start, float end, float a5, float a6, uint32_t colour)
{
    GetD3DDevice_00404010();
    Shader* shader = CurrentShader();
    Shader_SetFogAttributes_00607DA0(shader, start, end, enabled ? 1.0f : 0.0f);
    Shader_SetFogColour_00607DE0(shader, colour);
}

// Gives the current shade mode to Direct3D: 1 is flat, 0 and 2 are Gouraud.
// @fn 0x0060BC70 void()
extern "C" void ApplyShadeMode_0060BC70()
{
    uint32_t d3dShadeMode;
    switch (g_ShadeMode_006DA2A4) {
    case 0:
    case 2:
        d3dShadeMode = 2;
        break;
    case 1:
        d3dShadeMode = 1;
        break;
    default:
        return;
    }
    SetDeviceRenderState(GetD3DDevice_00404010(), kD3DRS_ShadeMode, d3dShadeMode);
}

// Sets a sampler state unless it already has that value. Returns 0 when Direct3D refuses.
// @fn 0x0060BCB0 eax(s0,s1,s2)
extern "C" int32_t SetSamplerState_0060BCB0(uint32_t sampler, uint32_t state, int32_t value)
{
    // The D3DSAMPLERSTATETYPE of each engine state
    static const uint32_t kD3DSamplerStates[kSamplerStatesPerSampler] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};

    int32_t* cached = &g_SamplerStates_0079D270[sampler * kSamplerStatesPerSampler + state];
    if (*cached != value) {
        void* device = GetD3DDevice_00404010();
        if (CallStd<int32_t>(VFUNC(device, kDevice_SetSamplerState), device, sampler, kD3DSamplerStates[state], value) < 0) {
            return 0;
        }
        *cached = value;
    }
    return 1;
}

// @fn 0x0060BD80 al(s0)
extern "C" bool IsRenderStateLocked_0060BD80(uint32_t state)
{
    return (g_RenderStateLocks_0079D5B0[state / 32] & (1u << (state % 32))) != 0;
}

// Lets a render state be changed again.
// @fn 0x0060BDB0 void(s0)
extern "C" void UnlockRenderState_0060BDB0(uint32_t state)
{
    g_RenderStateLocks_0079D5B0[state / 32] &= ~(1u << (state % 32));
}

// Sets the area of the render target that is drawn to, in pixels, and its depth range.
// @fn 0x0060BE00 void(s0,s1,s2,s3,s4,s5)
extern "C" void SetViewport_0060BE00(float x, float y, float width, float height, float minZ, float maxZ)
{
    Viewport viewport;
    viewport.x = (uint32_t)(int64_t)x;
    viewport.y = (uint32_t)(int64_t)y;
    viewport.width = (uint32_t)(int64_t)width;
    viewport.height = (uint32_t)(int64_t)height;
    viewport.minZ = minZ;
    viewport.maxZ = maxZ;
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_SetViewport), device, &viewport);
}

// Sets a render state and keeps it at that value until it is unlocked.
// @fn 0x0060CA30 void(s0,s1)
extern "C" void LockRenderState_0060CA30(uint32_t state, word_t value)
{
    SetRenderState_0060BFC0((int32_t)state, value);
    g_RenderStateLocks_0079D5B0[state / 32] |= 1u << (state % 32);
}

// Stores a world matrix and gives it to the current shader: number 0 is the object's own, with
// the world-view-projection matrix made from it; the others are bones.
// An index past the table is not stored, but the original still sends the memory there as a bone.
// @fn 0x0041D879 void(s0,s1)
extern "C" void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index)
{
    if (index < kNumWorldMatrices) {
        Matrix_Assign_0057E6F0(&g_WorldMatrices_0079D6B8[index], matrix);
    }
    Shader* shader = CurrentShader();
    if (index > 0) {
        Shader_SetBoneMatrix_00607BB0(shader, &g_WorldMatrices_0079D6B8[index], index);
        return;
    }
    Shader_SetWorldMatrix_00607A30(shader, &g_WorldMatrices_0079D6B8[0]);
    Matrix world;
    Matrix worldViewProjection;
    MatrixCopy_0060BF50(GetWorldMatrix_0060BED0(0), &world);
    imp_D3DXMatrixMultiply(&worldViewProjection, &world, GetViewProjectionMatrix_0060BDF0());
    Shader_SetWorldViewProjection_00607AC0(shader, &worldViewProjection);
}

// Sets the view matrix and everything derived from it, unless it is locked.
// @fn 0x0060CB30 void(s0)
extern "C" void SetViewMatrix_0060CB30(const Matrix* view)
{
    if (g_ViewMatrixLocked_0079D672 != 0) {
        return;
    }
    MatrixCopy_0060BF50(view, &g_ViewMatrix_0079D678);
    imp_D3DXMatrixInverse(&g_InverseViewMatrix_0079E438, nullptr, &g_ViewMatrix_0079D678);
    imp_D3DXMatrixTranspose(&g_InverseViewTransposed_0079E478, &g_InverseViewMatrix_0079E438);
    imp_D3DXMatrixMultiply(&g_ViewProjectionMatrix_0079E4F8, &g_ViewMatrix_0079D678, &g_ProjectionMatrix_0079E3F8);
    Shader_SetViewMatrices_00607B60(CurrentShader(), &g_ViewMatrix_0079D678, &g_InverseViewMatrix_0079E438);
    SetDeviceTransform(kD3DTS_View, &g_ViewMatrix_0079D678);
}

// Sets the projection matrix and updates the view-projection matrix.
// @fn 0x0060CBC0 void(s0)
extern "C" void SetProjectionMatrix_0060CBC0(const Matrix* projection)
{
    MatrixCopy_0060BF50(projection, &g_ProjectionMatrix_0079E3F8);
    SetDeviceTransform(kD3DTS_Projection, &g_ProjectionMatrix_0079E3F8);
    imp_D3DXMatrixMultiply(&g_ViewProjectionMatrix_0079E4F8, &g_ViewMatrix_0079D678, &g_ProjectionMatrix_0079E3F8);
}

// Starts the renderer: frame timing, no locked states, colour ramps and the state cache.
// The original passes a mode, a screen size (512x320 if the first argument is set, else 480x272),
// 512 and the second argument on to CVideo_t_Init, which ignores all of it on PC.
// @fn 0x0060D420 eax(s0:b,s1)
extern "C" int32_t InitVideo_0060D420(bool largeScreen, word_t a2)
{
    CVideo_t_Init_00606EC0();
    memset(g_RenderStateLocks_0079D5B0, 0, 0xB0);
    Sub_00606C80();
    CColourRamp_t_Update_00606270();
    InitRenderStateCache_0060D020();
    return 1;
}

// Render states for full-screen 2D drawing such as movies: no lighting or culling, normal alpha
// blending, and filtered, repeating textures on the first four samplers.
// @fn 0x00613E00 void()
extern "C" void SetDefault2DRenderStates_00613E00()
{
    SetRenderState_0060BFC0(kState_Lighting, 0);
    SetRenderState_0060BFC0(kState_AlphaBlend, 1);
    SetRenderState_0060BFC0(kState_SourceBlend, 5);  // source alpha
    SetRenderState_0060BFC0(kState_DestBlend, 6);    // inverse source alpha
    SetRenderState_0060BFC0(kState_CullMode, 1);     // none
    for (uint32_t sampler = 0; sampler < 4; sampler++) {
        SetSamplerState_0060BCB0(sampler, kSampler_MagFilter, 2);  // linear
        SetSamplerState_0060BCB0(sampler, kSampler_MinFilter, 3);  // anisotropic
        SetSamplerState_0060BCB0(sampler, kSampler_AddressU, 1);   // wrap
        SetSamplerState_0060BCB0(sampler, kSampler_AddressV, 1);
        SetSamplerState_0060BCB0(sampler, kSampler_AddressW, 1);
    }
}

// Constructs the texture manager: no dictionaries loaded.
// @fn 0x00634250 void()
extern "C" void StaticInitTextureManager_00634250()
{
    g_TextureManager_0075BDB8.dictionary0 = nullptr;
    g_TextureManager_0075BDB8.dictionary2 = nullptr;
    g_TextureManager_0075BDB8.dictionary1 = nullptr;
}

// The Matrix constructor's values: all zero but the last element.
static void ConstructMatrices(Matrix* matrices, int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        for (int32_t row = 0; row < 4; row++) {
            for (int32_t column = 0; column < 4; column++) {
                matrices[i].m[row][column] = 0.0f;
            }
        }
        matrices[i].m[3][3] = 1.0f;
    }
}

// Constructs the matrices that skinning builds (Atomic_t_UpdateSkin).
// @fn 0x00634C10 void()
extern "C" void StaticInitSkinMatrices_00634C10()
{
    ConstructMatrices(g_SkinMatrices_0077B680, kNumSkinMatrices);
    atexit(Sub_00636CF0);
}

// Constructs a second array of 64 matrices, which nothing else seems to use.
// @fn 0x00634C70 void()
extern "C" void StaticInitMatrices_00634C70()
{
    ConstructMatrices(g_Matrices_0077C680, kNumSkinMatrices);
    atexit(Sub_00636D00);
}

// First value of the horizontal screen scale; the camera sets it again for every scene.
// @fn 0x00634D10 void()
extern "C" void InitCameraConstDoubled_00634D10()
{
    g_ScreenScaleX_0077D784 = g_DefaultViewWidth_006D25F4 + g_DefaultViewWidth_006D25F4;
}

// @fn 0x00634DC0 void()
extern "C" void StaticInitFrustumPlanes_00634DC0()
{
    for (int32_t i = 0; i < kNumFrustumPlanes; i++) {
        g_FrustumPlanes_0077E718[i] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    }
    atexit(StaticDtorFrustumPlanes_00636D50);
}
