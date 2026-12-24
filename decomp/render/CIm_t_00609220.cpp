// The renderer's immediate-mode shapes (particle quads, billboards, circles), the switch to 2D
// transforms, and the default values of the cached render states.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ImVertex_t.h"

enum { kPrimitive_TriangleFan = 3 };
enum { kNumVerticesPerQuad = 6 };
enum { kNumSamplers = 16, kNumStatesPerSampler = 13 };

// Values of the render states: the D3D9 numbers, except for the shade mode, which is the engine's
enum { kBlend_SourceAlpha = 5, kBlend_InverseSourceAlpha = 6 };
enum { kCompare_LessEqual = 4, kCompare_Always = 8 };
enum { kShadeMode_Gouraud = 2 };
enum { kCull_Clockwise = 2 };
enum { kStencilOp_Keep = 1 };

extern "C" {
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);

// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
// @abi 0x00608900 void(s0,s1,s2,s3,s4:b,s5:b,s6:b,s7:b)
void CIm_t_AddVertex2D_00608900(float x, float y, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
// @abi 0x00609910 void(s0)
void CIm_t_SetTexture2D_00609910(void* texture);
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);

// @abi 0x0060BDE0 eax()
const Matrix* GetViewMatrix_0060BDE0();
// @abi 0x0060BED0 eax(s0)
const Matrix* GetWorldMatrix_0060BED0(word_t index);
// @abi 0x0060BF50 void(s0,s1)
void MatrixCopy_0060BF50(const Matrix* source, Matrix* dest);
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
// @abi 0x0060CB30 void(s0)
void SetViewMatrix_0060CB30(const Matrix* view);
// @abi 0x0060CBC0 void(s0)
void SetProjectionMatrix_0060CBC0(const Matrix* projection);
// @abi 0x0060CEC0 void()
void ResendRenderStates_0060CEC0();
Matrix* imp_D3DXMatrixOrthoLH(Matrix* out, float width, float height, float nearZ, float farZ);

extern int32_t g_AppState_006EC990;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern Camera_t* g_Camera_00789488;
extern bool g_StereoMode_007604F8;

// From the 0..1 screen to the part of it that is used
extern float g_ScreenScaleY_0077D780;
extern float g_ScreenScaleX_0077D784;
extern float g_ScreenOffsetY_0077E7F8;
extern float g_ScreenOffsetX_0077E7FC;

// The immediate batch (CIm_t is all static)
extern float g_ImDepth2D_0079D0EC;  // z given to every 2D vertex
extern ImVertex_t* g_ImNextVertex_0079D0F8;
extern const Matrix* g_ImMatrix_0079D104;
extern int32_t g_ImPrimitive_0079D10C;

// Current render states
extern int32_t g_SamplerStates_0079D270[kNumSamplers * kNumStatesPerSampler];
extern uint32_t g_CurrentFogColour_006DA274;
extern float g_FogParameter0_006DA278;
extern float g_FogParameter1_006DA27C;
extern float g_FogValue_006DA280;  // between the fog parameters, purpose unknown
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
extern uint8_t g_FogEnabled_0079D661;
extern uint8_t g_AlphaTestEnabled_0079D662;
extern uint8_t g_RenderStateFlag_0079D663;  // purpose unknown
extern int32_t g_FogMode_0079D664;
extern uint8_t g_AlphaReferences_0079D668[2];
extern uint8_t g_RenderStateFlag_0079D66A;  // purpose unknown
extern uint8_t g_LightingEnabled_0079D66B;
extern float g_DepthBias_0079D66C;
extern uint8_t g_StencilEnabled_0079D670;
extern uint8_t g_State42_0079D671;
extern int32_t g_StencilReference_0079D674;

// Transforms
extern Matrix g_ViewMatrix_0079D678;
extern Matrix g_Matrix_0079E3B8;  // follows the world matrices, purpose unknown
extern Matrix g_ProjectionMatrix_0079E3F8;
extern Matrix g_InverseViewMatrix_0079E438;
extern Matrix g_InverseViewTransposed_0079E478;
extern Matrix g_ViewProjectionMatrix_0079E4F8;

// The transforms that 2D mode replaces
extern Matrix g_SavedWorldMatrix_006DA2D0;
extern Matrix g_SavedProjectionMatrix_006DA310;
extern Matrix g_SavedViewMatrix_0079E4B8;
}

// The axes of the camera, cut to half the size of a billboard.
static void GetBillboardAxes(const Camera_t* camera, float width, float height, Vec4* halfRight, Vec4* halfUp)
{
    if (camera == nullptr) {
        camera = g_Camera_00789488;
    }
    const Matrix* cameraMatrix = &((const Frame_t*)camera->frame)->local;
    *halfUp = AT(const Vec4, cameraMatrix, 0x10);
    *halfRight = AT(const Vec4, cameraMatrix, 0x00);
    Vec3_Scale_0060D860(halfUp, halfUp, (float)(height * 0.5));
    Vec3_Scale_0060D860(halfRight, halfRight, (float)(width * 0.5));
}

static void SetMatrixToIdentity(Matrix* matrix)
{
    *matrix = {{
        {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
}

// Adds a quad, given by its four corners in order, to the 3D batch as two triangles, and moves it
// by the batch's matrix if there is one. The caller watches the space.
// @fn 0x00609220 void(s0)
extern "C" void CIm_t_AddQuad3D_00609220(const ImVertex_t* corners)
{
    g_ImNextVertex_0079D0F8[0] = corners[0];
    g_ImNextVertex_0079D0F8[1] = corners[1];
    g_ImNextVertex_0079D0F8[2] = corners[2];
    g_ImNextVertex_0079D0F8[3] = corners[0];
    g_ImNextVertex_0079D0F8[4] = corners[2];
    g_ImNextVertex_0079D0F8[5] = corners[3];

    for (int32_t i = 0; i < kNumVerticesPerQuad; i++) {
        const Vec3& position = g_ImNextVertex_0079D0F8[i].position;
        Vec4 point = {position.x, position.y, position.z, 0.0f};
        if (g_ImMatrix_0079D104 != nullptr) {
            Vec3_TransformBy_00580410(&point, &point, g_ImMatrix_0079D104);
        }
        g_ImNextVertex_0079D0F8[i].position = {point.x, point.y, point.z};
    }
    g_ImNextVertex_0079D0F8 += kNumVerticesPerQuad;
}

// Works out the corners of a rectangle that faces the camera, in the order around it: -right +up,
// +right +up, +right -up, -right -up. Without a camera the current one is used.
// @fn 0x006096B0 void(s0,s1,s2,s3,s4,s5,s6)
extern "C" void CIm_t_ComputeBillboardCorners_006096B0(Camera_t* camera, const Vec4* position, const Vec2* size,
                                                       Vec4* corner1, Vec4* corner2, Vec4* corner3, Vec4* corner4)
{
    Vec4 right, up;
    GetBillboardAxes(camera, size->x, size->y, &right, &up);

    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&side, position, &right);
    Vec4 corner = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&corner, &side, &up);
    *corner1 = corner;

    side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&side, position, &right);
    corner = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&corner, &side, &up);
    *corner2 = corner;

    side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&side, position, &right);
    corner = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&corner, &side, &up);
    *corner3 = corner;

    side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&side, position, &right);
    corner = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&corner, &side, &up);
    *corner4 = corner;
}

// Draws a square picture that faces the camera, with its whole texture. Despite the name, nothing
// is rotated. Without a camera the current one is used.
// @fn 0x00609CD0 void(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void CIm_t_DrawRotatedBillboard_00609CD0(const Vec4* position, float size, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                                    void* texture, Camera_t* camera)
{
    Vec4 right, up;
    GetBillboardAxes(camera, size, size, &right, &up);

    // The corners in the order around the picture
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&side, position, &right);
    Vec4 a = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&a, &side, &up);

    side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&side, position, &right);
    Vec4 b = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&b, &side, &up);

    side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&side, position, &right);
    Vec4 c = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&c, &side, &up);

    side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&side, position, &right);
    Vec4 d = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&d, &side, &up);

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

// Draws a filled circle (an ellipse if the radii differ) as a triangle fan. The position and the
// radii are parts of the screen; the colour is the same everywhere.
// Bugs of the original, for textured circles: the texture coordinates of the rim are worked out
// from the angle of one segment instead of the vertex's own, so they are the same all around, and
// they are divided by the radii as they were before scaling to the used part of the screen.
// @fn 0x0060B1D0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10:b)
extern "C" void CIm_t_DrawCircle2D_0060B1D0(float x, float y, float radiusX, float radiusY, float numSegments,
                                            int32_t red, int32_t green, int32_t blue, int32_t alpha, void* texture, bool adjustForAspect)
{
    const double kDegreesToRadians = 0.017453f;

    if (adjustForAspect) {
        AdjustRectForAspect_0053F5F0(&x, &y, &radiusX, &radiusY, false, false);
    }
    g_ImPrimitive_0079D10C = kPrimitive_TriangleFan;
    CIm_t_SetTexture2D_00609910(texture);

    float inverseWidth = (float)(1.0 / (radiusX * 2.0));
    float inverseHeight = (float)(1.0 / (radiusY * 2.0));
    x = (float)((double)g_ScreenScaleX_0077D784 * x + g_ScreenOffsetX_0077E7FC);
    y = (float)((double)g_ScreenScaleY_0077D780 * y + g_ScreenOffsetY_0077E7F8);
    radiusX = g_ScreenScaleX_0077D784 * radiusX;
    radiusY = g_ScreenScaleY_0077D780 * radiusY;

    int32_t numRimVertices = (int32_t)numSegments + 1;  // the first one again at the end
    float angle = 0.0f;                                 // in degrees
    float angleStep = (float)(360.0 / numSegments);

    // The centre
    float u = (float)((double)inverseWidth * radiusX + 0.0);
    float v = (float)((double)inverseHeight * radiusY + 0.0);
    CIm_t_AddVertex2D_00608900(x, y, u, v, (uint8_t)red, (uint8_t)green, (uint8_t)blue, (uint8_t)alpha);

    for (int32_t i = 0; i < numRimVertices; i++) {
        float textureAngle = (float)(angleStep * kDegreesToRadians);
        float rimAngle = (float)(angle * kDegreesToRadians);
        u = 0.0f;
        v = 0.0f;
        if (texture != nullptr) {
            float textureSin = (float)sin(textureAngle);
            float textureY = (float)((double)textureSin * radiusY + y);
            v = (float)(((double)radiusY + ((double)textureY - y)) * inverseHeight + 0.0);
            float textureCos = (float)cos(textureAngle);
            float textureX = (float)((double)textureCos * radiusX + x);
            u = (float)(((double)radiusX + ((double)textureX - x)) * inverseWidth + 0.0);
        }
        float rimSin = (float)sin(rimAngle);
        float rimY = (float)((double)rimSin * radiusY + y);
        float rimCos = (float)cos(rimAngle);
        float rimX = (float)((double)rimCos * radiusX + x);
        CIm_t_AddVertex2D_00608900(rimX, rimY, u, v, (uint8_t)red, (uint8_t)green, (uint8_t)blue, (uint8_t)alpha);
        angle = angle + angleStep;
    }
    CIm_t_Flush2D_00608730(0, 0);
}

// The front end's states draw with its own camera.
static Camera_t* CameraOfAppState()
{
    switch (g_AppState_006EC990) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 8:
    case 12:
        return g_FrontendCamera_0075B6F0;
    default:
        return g_Camera_00789488;
    }
}

// With 1, saves the transforms and sets the ones for drawing in screen units; with 0, restores
// them. When 2D is drawn at a depth in stereo, the picture is scaled by the distance that belongs to that depth,
// all four coordinates alike, so that it stays where it is on the screen.
// @fn 0x0060CC00 void(s0)
extern "C" void Set2DMode_0060CC00(int32_t enable)
{
    if (enable == 1) {
        const Camera_t* camera = CameraOfAppState();
        if (camera == nullptr) {
            return;
        }
        Matrix_Assign_0057E6F0(&g_SavedWorldMatrix_006DA2D0, GetWorldMatrix_0060BED0(0));
        g_SavedViewMatrix_0079E4B8 = *GetViewMatrix_0060BDE0();
        MatrixCopy_0060BF50(&g_ProjectionMatrix_0079E3F8, &g_SavedProjectionMatrix_006DA310);

        Matrix ortho;
        imp_D3DXMatrixOrthoLH(&ortho, g_ScreenScaleX_0077D784, (float)(g_ScreenScaleY_0077D780 * -1.0), 0.0f, 1.0f);
        if (g_StereoMode_007604F8 && g_ImDepth2D_0079D0EC != 0.0f) {
            // Turns a depth buffer value back into a distance
            double depth = g_ImDepth2D_0079D0EC;
            double farClip = camera->farClip;
            double nearClip = camera->nearClip;
            float inverseRange = (float)(1.0 / (farClip - nearClip));
            float numerator = (float)(farClip * -2.0 * nearClip * inverseRange);
            float offset = (float)((farClip + nearClip) * inverseRange);
            float distance = (float)(numerator / (offset - depth));
            distance = -distance;
            ortho.m[0][0] *= distance;
            ortho.m[1][1] *= distance;
            ortho.m[2][2] *= distance;
            ortho.m[3][3] *= distance;
        }

        Matrix matrix = {};
        matrix.m[3][3] = 1.0f;
        MatrixCopy_0060BF50(&ortho, &matrix);
        SetProjectionMatrix_0060CBC0(&matrix);
        Matrix_SetIdentity_0057E390(&matrix);
        SetViewMatrix_0060CB30(&matrix);
        SetWorldMatrix_0041D879(&matrix, 0);
    } else if (enable == 0) {
        Matrix view = {};
        view.m[3][3] = 1.0f;
        MatrixCopy_0060BF50(&g_SavedViewMatrix_0079E4B8, &view);
        SetProjectionMatrix_0060CBC0(&g_SavedProjectionMatrix_006DA310);
        SetViewMatrix_0060CB30(&view);
        SetWorldMatrix_0041D879(&g_SavedWorldMatrix_006DA2D0, 0);
    }
}

// Gives every cached render state its default, forgets the sampler states, resets the transforms
// (not the world matrices), and sends the states to Direct3D.
// @fn 0x0060D020 void()
extern "C" void InitRenderStateCache_0060D020()
{
    for (int32_t i = 0; i < kNumSamplers * kNumStatesPerSampler; i++) {
        g_SamplerStates_0079D270[i] = -1;
    }

    g_FogEnabled_0079D661 = 0;
    g_CurrentFogColour_006DA274 = 0;
    g_FogMode_0079D664 = 0;
    g_FogParameter0_006DA278 = 1.0f;
    g_FogParameter1_006DA27C = 1000.0f;
    g_FogValue_006DA280 = 1.0f;
    g_FogParameter2_006DA284 = 1.0f;
    g_FogParameter3_006DA288 = 1000.0f;

    g_SourceBlend_006DA28C = kBlend_SourceAlpha;
    g_DestBlend_006DA290 = kBlend_InverseSourceAlpha;
    g_AlphaBlendEnabled_006DA2A0 = 0;
    g_AlphaTestEnabled_0079D662 = 0;
    g_AlphaFunctions_006DA294[0] = kCompare_Always;
    g_AlphaFunctions_006DA294[1] = kCompare_Always;
    g_AlphaState17_006DA29C = 1;
    g_AlphaReferences_0079D668[0] = 0;
    g_AlphaReferences_0079D668[1] = 0;

    g_ColourWriteEnabled_006DA2A1 = 1;
    g_RenderStateFlag_0079D663 = 0;
    g_RenderStateFlag_0079D66A = 0;
    g_ShadeMode_006DA2A4 = kShadeMode_Gouraud;
    g_TextureAddress_006DA2A8 = 1;
    g_DepthWriteEnabled_006DA2A2 = 1;
    g_DepthTestEnabled_006DA2A3 = 1;
    g_DepthFunction_006DA2AC = kCompare_LessEqual;
    g_DepthBias_0079D66C = 0.0f;

    SetMatrixToIdentity(&g_ViewMatrix_0079D678);
    SetMatrixToIdentity(&g_InverseViewTransposed_0079E478);
    SetMatrixToIdentity(&g_InverseViewMatrix_0079E438);
    SetMatrixToIdentity(&g_ProjectionMatrix_0079E3F8);
    SetMatrixToIdentity(&g_ViewProjectionMatrix_0079E4F8);
    Matrix_SetIdentity_0057E390(&g_SavedWorldMatrix_006DA2D0);
    Matrix_SetIdentity_0057E390(&g_SavedProjectionMatrix_006DA310);
    SetMatrixToIdentity(&g_SavedViewMatrix_0079E4B8);
    SetMatrixToIdentity(&g_Matrix_0079E3B8);

    g_StencilEnabled_0079D670 = 0;
    g_StencilFail_006DA2B4 = kStencilOp_Keep;
    g_StencilDepthFail_006DA2B8 = kStencilOp_Keep;
    g_StencilPass_006DA2BC = kStencilOp_Keep;
    g_StencilFunction_006DA2C0 = kCompare_Always;
    g_StencilReference_0079D674 = 0;
    g_StencilWriteMask_006DA2C4 = -1;
    g_LightingEnabled_0079D66B = 0;
    g_State42_0079D671 = 0;
    g_State43_006DA2C8 = 1;
    g_CullMode_006DA2B0 = kCull_Clockwise;

    ResendRenderStates_0060CEC0();
}
