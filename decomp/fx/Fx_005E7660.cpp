// Drawing of the fog patches on the ground and of the coronas around lights, and the settings of
// a particle effect as they are read from its file.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ImVertex_t.h"
#include "mh2/classes/String_t.h"

enum {
    kState_DepthTest = 6,  // the game's own numbering of the render states
    kState_DepthWrite = 8,
    kState_Unknown9 = 9,
    kState_AlphaBlend = 12,
    kState_Fog = 21,
    kState_CullMode = 41,

    kBlend_One = 2,
    kBlend_SourceAlpha = 5,
    kBlend_InvSourceAlpha = 6,

    k2D_Begin = 0,
    k2D_End = 1,

    kMaxFogVertices = 72,
    kMaxFogIndices = 288,
    kFogPatchVertices = 9,
    kFogPatchIndices = 36,
    kNumSpriteOffsets = 17,

    kCoronaLensFlare = 0x40,  // CoronaData::flags
    kCoronaLightFog = 0x80,
    kCoronaTrail = 0x100,  // a row of sprites in place of a single one

    kEntityShown = 0x11,  // CEntity::flags, either bit (?)

    kNumTrailSprites = 13,
    kNumFlares = 15,
};

// The whole of a CFogPatch_t: a quad with a smaller one inside it.
struct FogPatchData {
    Vec4 points[kFogPatchVertices];  // the corners, the inner corners, the centre
    Vec2 texCoords[kFogPatchVertices - 1];  // of points 1 to 8; point 0 has 0, 0
    int32_t spritesU;  // sprites along the side from point 0 to point 1
    int32_t spritesV;  // from point 0 to point 2
    int32_t alpha;
};
MH2_OFFSET(FogPatchData, texCoords, 0x90);
MH2_OFFSET(FogPatchData, spritesU, 0xD0);
MH2_SIZE(FogPatchData, 0xDC);

// Where a corona is on the screen, worked out anew for every camera.
struct CoronaView {
    float u[4];  // of the corners of a trail's dark sprites
    float v[4];
    float trailAlpha;
    Vec4 position;  // in the world, then moved into the space of the screen (z is the depth)
    Vec4 projected;  // x and y divided by the depth
    float intensity;   // 0 to 255
    int32_t brightness;  // 0 to 255, of the light
    float x;  // the sprite's rectangle
    float y;
    float width;
    float height;
    float distance;  // from the camera
    Vec4 cameraPosition;
};
MH2_OFFSET(CoronaView, position, 0x24);
MH2_OFFSET(CoronaView, intensity, 0x44);
MH2_OFFSET(CoronaView, distance, 0x5C);
MH2_SIZE(CoronaView, 0x70);

// The whole of a Corona_t.
struct CoronaData {
    const CEntityLight* light;
    const Matrix* trailMatrix;  // takes the points of the trail to the world
    int32_t active;
    Vec4 position;
    float groundY;
    uint32_t flags;
    uint16_t seed;
    uint8_t unk_26[0x2];
    int32_t unk_28;
    int32_t isVisible;
    int32_t additiveTrail;  // the trail's sprites only add light, there is no dark one below them
    int32_t red;
    int32_t green;
    int32_t blue;
    float farDistance;
    float minIntensity;
    float maxIntensity;
    float minWidth;
    float width;
    float minHeight;
    float height;
    void* texture;
    CoronaView* view;
};
MH2_OFFSET(CoronaData, position, 0xC);
MH2_OFFSET(CoronaData, additiveTrail, 0x30);
MH2_OFFSET(CoronaData, texture, 0x5C);
MH2_OFFSET(CoronaData, view, 0x60);
MH2_SIZE(CoronaData, 0x64);

extern "C" {
extern Camera_t* g_Camera_00789488;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern float g_ImDepth2D_0079D0EC;  // z given to every 2D vertex

// Fog patches
extern int32_t g_NumFogPatches_00790140;
extern FogPatchData g_FogPatches_00790148[];
extern int32_t g_FogRed_007961B4;
extern int32_t g_FogGreen_007960A4;
extern int32_t g_FogBlue_00796208;
extern void* g_CrowShadowTexture_0075BF8C;
extern void* g_FogPatchTexture_0075BF9C;
extern float g_FogSpriteOffsetsZ_006D7C58[kNumSpriteOffsets + 1];
extern float g_FogSpriteOffsetsX_006D7CA0[kNumSpriteOffsets + 1];
extern int32_t g_FogPatchIndices_006D7CE8[kFogPatchIndices];

// Fog patches waiting to be drawn
extern ImVertex_t g_FogVertices_00794A78[kMaxFogVertices];  // colours are 0xAABBGGRR here
extern uint16_t g_FogIndices_00795138[kMaxFogIndices];
extern int32_t g_NumFogIndices_00795378;
extern int32_t g_NumFogVertices_0079537C;

// Coronas
extern void* g_CoronaTrailTexture_0075B8B4;
extern float g_CoronaAnimation_00791CF8;  // grows by 1.5 every frame that is not paused
extern uint8_t g_LensFlareDrawn_00794280;  // (?) set when a lens flare is drawn

// The sprites of a lens flare: colours, places on the line from the light (0) through the centre
// of the screen (1), and sizes.
extern float g_FlareReds_006D7DA0[kNumFlares];
extern float g_FlareGreens_006D7DDC[kNumFlares];
extern float g_FlareBlues_006D7E18[kNumFlares];
extern float g_FlareFadeStart_006D7E54;
extern float g_FlarePlaces_006D7E58[kNumFlares];
extern float g_FlareSizes_006D7E94[kNumFlares];

// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();

// Vectors and matrices
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// The constructor of a matrix: all 0 but the last element, which is 1.
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* camera, Matrix* out);

// Render states
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x0060BFC0 eax(s0,s1)
word_t SetRenderState_0060BFC0(word_t state, word_t value);
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t sourceBlend, word_t destBlend);
// Sets the blend function to 5, 2.
// @abi 0x00609620 void()
void Sub_00609620();
// Sets the blend function to 7, 2.
// @abi 0x00609630 void()
void Sub_00609630();

// 2D drawing
// @abi 0x0060CEA0 void()
void Begin2DMode_0060CEA0();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x00609AE0 void(s0)
void CIm_t_BeginQuads2D_00609AE0(void* texture);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
// @abi 0x00608960 void(s0)
void CIm_t_SetRotation_00608960(float angle);
// @abi 0x00608970 void(s0,s1)
void CIm_t_SetDepthFromDistance_00608970(float distance, const Camera_t* camera);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(
    float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
// @abi 0x0060ACD0 eax(s0,s1,s2,s3,s4,s5,s6,s7)
int32_t CIm_t_AddSprite_0060ACD0(
    float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x0060AD50 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
int32_t CIm_t_AddSpriteUV_0060AD50(float x, float y, float width, float height, float u1, float v1, float u2, float v2,
    float u3, float v3, float u4, float v4, int32_t r1, int32_t g1, int32_t b1, int32_t a1, int32_t r2, int32_t g2,
    int32_t b2, int32_t a2, int32_t r3, int32_t g3, int32_t b3, int32_t a3, int32_t r4, int32_t g4, int32_t b4,
    int32_t a4);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
    int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);

// Fog and coronas
// @abi 0x005F1D40 void(s0)
void FlushTempBuffer_005F1D40(void* texture);
// @abi 0x005E92E0 void(s0,s1)
void CCoronas_t_UpdateCameraDistance_005E92E0(Camera_t* camera, CoronaData* corona);
// @abi 0x005E93B0 al(s0,s1)
bool CCoronas_t_ComputeSpriteSize_005E93B0(Camera_t* camera, CoronaData* corona);
// @abi 0x005E8C20 st0()
float CCoronas_t_GetIntensity_005E8C20();
// @abi 0x005E8C30 void(s0,s1,s2,s3)
void CCoronas_t_RenderSprite_005E8C30(
    const Camera_t* camera, const CoronaView* view, const uint8_t* colour, void* texture);
// @abi 0x005E8EA0 void(s0,s1,s2,s3:b,s4,s5,s6)
void CCoronas_t_RenderFogGrid_005E8EA0(const CoronaData* corona, float rotation, const Camera_t* camera, bool dim,
    float radius, float viewDistance, float intensity);

// Settings files
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B530 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadByte4_0053B530(CIniFileHandler* self, uint8_t* a, uint8_t* b, uint8_t* c, uint8_t* d);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);

// Particle effects
// @abi 0x005EACA0 eax(s0)
int32_t CParticleEffect_ParseBlendMode_005EACA0(String_t* name);
// @abi 0x005EA420 void(s0,s1)
void CParticleEffect_GeneratePositionFixed_005EA420(CParticleEffect* self, Vec4* out);
// @abi 0x005EB000 void(s0,s1)
void CParticleEffect_GeneratePositionSphere_005EB000(CParticleEffect* self, Vec4* out);
// @abi 0x005EB060 void(s0,s1)
void CParticleEffect_GeneratePositionBox_005EB060(CParticleEffect* self, Vec4* out);
// @abi 0x005EBBA0 void(s0,s1)
void CParticleEffect_GeneratePositionCone_005EBBA0(CParticleEffect* self, Vec4* out);
// @abi 0x005EAEA0 void(s0,s1)
void CParticleEffect_GenerateVelocityFixed_005EAEA0(CParticleEffect* self, Vec4* out);
// @abi 0x005EAF60 eax(s0,s1)
word_t CParticleEffect_GenerateVelocitySphere_005EAF60(CParticleEffect* self, Vec4* out);
// @abi 0x005EAF80 void(s0,s1)
void CParticleEffect_GenerateVelocityBox_005EAF80(CParticleEffect* self, Vec4* out);
// @abi 0x005EBB20 void(s0,s1)
void CParticleEffect_GenerateVelocityCone_005EBB20(CParticleEffect* self, Vec4* out);
// @abi 0x005EA460 st0(s0)
float CParticleEffect_GenerateTimeFixed_005EA460(CParticleEffect* self);
// @abi 0x005EB160 st0(s0)
float CParticleEffect_GenerateTimeRandom_005EB160(CParticleEffect* self);
// @abi 0x005EA470 st0(s0)
float CParticleEffect_GenerateDelayFixed_005EA470(CParticleEffect* self);
// @abi 0x005EB180 st0(s0)
float CParticleEffect_GenerateDelayRandom_005EB180(CParticleEffect* self);
}

// ---- fog patches ----

// Puts a patch into the buffers of FlushTempBuffer. Its corners are clear, its middle has the
// given alpha, and the texture drifts along u.
static void AddFogPatchMesh(const FogPatchData* patch, float drift, int32_t alpha)
{
    int32_t firstVertex = g_NumFogVertices_0079537C;
    ImVertex_t* vertices = &g_FogVertices_00794A78[firstVertex];
    uint32_t colour = (uint32_t)(uint8_t)g_FogRed_007961B4 | (uint32_t)(uint8_t)g_FogGreen_007960A4 << 8
        | (uint32_t)(uint8_t)g_FogBlue_00796208 << 16;

    for (int32_t i = 0; i < kFogPatchVertices; i++) {
        ImVertex_t* vertex = &vertices[i];
        vertex->position.x = patch->points[i].x;
        vertex->position.y = (float)(patch->points[i].y + 0.5);
        vertex->position.z = patch->points[i].z;
        vertex->colour = i < 4 ? colour : colour | (uint32_t)(uint8_t)alpha << 24;
        if (i == 0) {
            vertex->u = drift;
            vertex->v = 0.0f;
        } else {
            vertex->u = patch->texCoords[i - 1].x + drift;
            vertex->v = patch->texCoords[i - 1].y + 0.0f;
        }
    }

    uint16_t* indices = &g_FogIndices_00795138[g_NumFogIndices_00795378];
    for (int32_t i = 0; i < kFogPatchIndices; i++) {
        indices[i] = (uint16_t)(g_FogPatchIndices_006D7CE8[i] + firstVertex);
    }
    g_NumFogIndices_00795378 += kFogPatchIndices;
    g_NumFogVertices_0079537C = firstVertex + kFogPatchVertices;
}

// Draws the turning puffs of fog that stand in a grid on a patch.
static void DrawFogPatchSprites(const FogPatchData* patch)
{
    Begin2DMode_0060CEA0();
    CIm_t_BeginQuads2D_00609AE0(g_CrowShadowTexture_0075BF8C);
    // One turn every 32.768 seconds
    float turn = (float)((Clock_t_GetElapsedMs_004B1840() & 0x7FFF) * 360.0 * 3.0517578125e-05);

    for (int32_t i = 0; i < patch->spritesU; i++) {
        for (int32_t j = 0; j < patch->spritesV; j++) {
            // The middle of the grid's cell, blended from the four corners
            float u = (float)(i + 0.5);
            u = u / patch->spritesU;
            float v = (float)(j + 0.5);
            v = v / patch->spritesV;
            float weight0 = (float)((1.0 - u) * (1.0 - v));
            float weight1 = (float)(u * (1.0 - v));
            float weight2 = (float)((1.0 - u) * v);
            float weight3 = (float)((double)u * v);

            Vec4 part3 = {};
            Vec3_Scale_0060D860(&part3, &patch->points[3], weight3);
            Vec4 part2 = {};
            Vec3_Scale_0060D860(&part2, &patch->points[2], weight2);
            Vec4 part1 = {};
            Vec3_Scale_0060D860(&part1, &patch->points[1], weight1);
            Vec4 part0 = {};
            Vec3_Scale_0060D860(&part0, &patch->points[0], weight0);
            Vec4 sum01 = {};
            Vec3_Add_0060D800(&sum01, &part0, &part1);
            Vec4 sum012 = {};
            Vec3_Add_0060D800(&sum012, &sum01, &part2);
            Vec4 middle = {};
            Vec3_Add_0060D800(&middle, &sum012, &part3);

            // Out of line a little, and above the ground
            int32_t offset = (patch->spritesV * i + j) % kNumSpriteOffsets;
            Vec4 point;
            point.x = g_FogSpriteOffsetsX_006D7CA0[offset] + middle.x;
            point.y = (float)(middle.y + 2.5);
            point.z = g_FogSpriteOffsetsZ_006D7C58[offset] + middle.z;
            point.w = middle.w;

            Matrix buffer = {};
            buffer.m[3][3] = 1.0f;
            Vec3_TransformBy_00580410(&point, &point, GetScreenMatrix_004E2940(g_Camera_00789488, &buffer));
            float depth = point.z;
            if (!(depth < 35.0f) || !(depth > 2.0f)) {
                continue;
            }

            // Fades out from 25 to 35 metres away, and from 5 to 2
            float alpha = (float)patch->alpha;
            if (depth > 25.0) {
                alpha = (float)((1.0 - (depth - 25.0) / 10.0) * alpha);
            }
            if (depth < 5.0f) {
                alpha = (float)((depth - 2.0) / 3.0 * alpha);
            }
            if (!(depth > 0.0f)) {
                continue;
            }

            float x = point.x / depth;
            float y = point.y / depth;
            float width = (float)(3.0 / depth);
            float height = width;
            AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
            CIm_t_SetDepthFromDistance_00608970((float)(point.z - 1.5), g_Camera_00789488);
            CIm_t_SetRotation_00608960((float)((float)i * (double)40.2f + turn + (float)j * 100.5));
            CIm_t_AddSprite_0060ACD0(x, y, width, height, g_FogRed_007961B4, g_FogGreen_007960A4, g_FogBlue_00796208,
                (int32_t)(int64_t)alpha);
        }
    }

    CIm_t_Flush2D_00608730(0, 0);
    g_ImDepth2D_0079D0EC = 0.0f;
    End2DMode_0060CEB0();
}

// Draws the fog patches within 50 metres of the camera: a flat, drifting layer of fog on the
// ground and the puffs above it. They fade out over the last 10 metres.
// @fn 0x005E7660 void()
extern "C" void CFogPatch_t_Render_005E7660()
{
    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlend_SourceAlpha, kBlend_InvSourceAlpha);
    PushSetRenderState_00609600(kState_DepthWrite, 0);
    PushSetRenderState_00609600(kState_DepthTest, 1);
    PushSetRenderState_00609600(kState_AlphaBlend, 1);
    PushSetRenderState_00609600(kState_Fog, 0);
    PushSetRenderState_00609600(kState_CullMode, 1);

    float drift = (float)((Clock_t_GetElapsedMs_004B1840() & 0x7FFF) * 3.0517578125e-05);
    g_NumFogVertices_0079537C = 0;
    g_NumFogIndices_00795378 = 0;

    if (g_NumFogPatches_00790140 > 0) {
        for (int32_t i = 0; i < g_NumFogPatches_00790140; i++) {
            const FogPatchData* patch = &g_FogPatches_00790148[i];
            if (g_NumFogVertices_0079537C >= kMaxFogVertices - kFogPatchVertices
                || g_NumFogIndices_00795378 >= kMaxFogIndices - kFogPatchIndices) {
                FlushTempBuffer_005F1D40(g_FogPatchTexture_0075BF9C);
            }

            Vec4 toCamera = {};
            Vec3_Sub_0060D830(&toCamera, ((const Frame_t*)g_Camera_00789488->frame)->local.m[3], &patch->points[8]);
            float distance = Vec3_Length_0060DA40(&toCamera);
            if (!(distance < 50.0)) {
                continue;
            }
            int32_t alpha = patch->alpha;
            if (distance > 40.0f) {
                alpha = (int32_t)(int64_t)((1.0 - (distance - 40.0) / 10.0) * alpha);
            }
            AddFogPatchMesh(patch, drift, alpha);
            DrawFogPatchSprites(patch);
        }
        if (g_NumFogIndices_00795378 != 0) {
            FlushTempBuffer_005F1D40(g_FogPatchTexture_0075BF9C);
        }
    }

    PopBlendState_006094F0();
    PopAllRenderStates_006095E0();
}

// ---- coronas ----

// Draws a row of growing sprites that starts at the origin of the corona's matrix and runs along
// its x axis. Unless they only add light, each has a dark sprite below it.
static void DrawCoronaTrail(Camera_t* camera, const CoronaData* corona, void* texture)
{
    SetRenderState_0060BFC0(kState_DepthTest, 1);
    Vec4 start = {};
    Vec4 point = {};
    float size = 0.0f;
    float step = 0.077f;
    for (int32_t i = kNumTrailSprites; i != 0; i--) {
        size = step + size;
        step = (float)(step - (double)0.002f);
        float width = (float)((double)corona->view->width * size * (double)0.274f);
        float height = (float)((double)size * corona->view->height * (double)0.274f);

        Matrix buffer;
        Sub_00476DE0(&buffer);
        Vec3_TransformBy_00580410(&point, &start, corona->trailMatrix);
        Vec3_TransformBy_00580410(&point, &point, GetScreenMatrix_004E2940(camera, &buffer));
        float depth = point.z;
        float advance = (float)(size * (double)0.274f * (double)0.1f * depth);
        start.x = advance + start.x;
        if (depth == 0.0f) {
            continue;
        }

        point.x = point.x / depth;
        point.y = point.y / depth;
        CIm_t_SetDepthFromDistance_00608970(depth, camera);
        float left = (float)(point.x - width * 0.5);
        float top = (float)(point.y - height * 0.5);

        if (corona->additiveTrail == 0) {
            Sub_00609620();
            SetRenderState_0060BFC0(kState_Unknown9, 1);
            CIm_t_BeginQuads2D_00609AE0(g_CoronaTrailTexture_0075B8B4);
            const CoronaView* view = corona->view;
            int32_t dark = (int32_t)(int64_t)view->trailAlpha;
            CIm_t_AddSpriteUV_0060AD50(left, top, width, height, view->u[0], view->v[0], view->u[1], view->v[1],
                view->u[2], view->v[2], view->u[3], view->v[3], 0, 0, 0, dark, 0, 0, 0, dark, 0, 0, 0, dark, 0, 0, 0,
                dark);
            CIm_t_Flush2D_00608730(0, 0);
        }

        int32_t red;
        int32_t green;
        int32_t blue;
        int32_t alpha;
        if (corona->additiveTrail == 0) {
            Sub_00609630();
            red = corona->red;
            green = corona->green;
            blue = corona->blue;
            alpha = 0;
        } else {
            SetBlendFunc_00609480(kBlend_One, kBlend_One);
            const CoronaView* view = corona->view;
            red = (int32_t)(int64_t)(corona->red / 255.0 * view->intensity);
            green = (int32_t)(int64_t)(corona->green / 255.0 * view->intensity);
            blue = (int32_t)(int64_t)(corona->blue / 255.0 * view->intensity);
            alpha = 255;
        }
        SetRenderState_0060BFC0(kState_Unknown9, 0);
        CIm_t_DrawSprite_0042041B(left, top, width, height, red, green, blue, alpha, texture, false, 0, 0);
        g_ImDepth2D_0079D0EC = 0.0f;
    }
    SetRenderState_0060BFC0(kState_DepthTest, 0);
}

// Draws the sprites of a lens flare in a line from the light through the centre of the screen.
// The more they cover each other, the weaker they are.
static void DrawLensFlare(const CoronaData* corona, void* texture)
{
    const CoronaView* view = corona->view;
    float toCentreX = (float)(0.5 - view->projected.x);
    float toCentreY = (float)(0.5 - view->projected.y);

    float overlap = 0.0f;
    for (int32_t i = 0; i < kNumFlares - 1; i++) {
        // Half of the mean of width and height, of two neighbours together
        float halfHeight = (float)((double)view->height * g_FlareSizes_006D7E94[i] * 0.5);
        float halfWidth = (float)((double)g_FlareSizes_006D7E94[i] * view->width * 0.5);
        float radius = (float)(((double)halfHeight + halfWidth) * 0.5);
        float nextHalfHeight = (float)((double)view->height * g_FlareSizes_006D7E94[i + 1] * 0.5);
        float nextHalfWidth = (float)((double)g_FlareSizes_006D7E94[i + 1] * view->width * 0.5);
        float nextRadius = (float)(((double)nextHalfHeight + nextHalfWidth) * 0.5);
        float reach = nextRadius + radius;

        float x = (float)((double)toCentreX * g_FlarePlaces_006D7E58[i] + view->projected.x);
        float nextX = (float)((double)g_FlarePlaces_006D7E58[i + 1] * toCentreX + view->projected.x);
        float differenceX = x - nextX;
        float y = (float)((double)toCentreY * g_FlarePlaces_006D7E58[i] + view->projected.y);
        float nextY = (float)((double)g_FlarePlaces_006D7E58[i + 1] * toCentreY + view->projected.y);
        float differenceY = y - nextY;
        float squareY = differenceY * differenceY;
        float squareX = differenceX * differenceX;
        float distance = (float)sqrt(squareY + squareX);
        if (reach > distance) {
            float amount = (float)(1.0 - (double)distance / reach);
            amount = amount * amount;
            overlap = amount + overlap;
        }
    }

    float separation = (float)(overlap * (double)0.06666667f);
    separation = (float)(1.0 - separation);
    separation = separation * separation;
    float strength = (float)(1.0 - separation);
    float fade = 1.0f;
    if (g_FlareFadeStart_006D7E54 < strength) {
        fade = (float)(1.0
            - ((double)strength - g_FlareFadeStart_006D7E54) / (1.0 - g_FlareFadeStart_006D7E54));
    }
    strength = (float)((double)CCoronas_t_GetIntensity_005E8C20() * fade);
    if (strength < 0.0f) {
        strength = 0.0f;
    } else if (strength > 1.0f) {
        strength = 1.0f;
    }

    SetRenderState_0060BFC0(kState_DepthTest, 0);
    g_LensFlareDrawn_00794280 = 1;
    SetBlendFunc_00609480(kBlend_One, kBlend_One);
    if (strength > 0.0f) {
        for (int32_t i = 0; i < kNumFlares; i++) {
            float place = g_FlarePlaces_006D7E58[i];
            view = corona->view;
            int32_t blue = (int32_t)(int64_t)((double)g_FlareBlues_006D7E18[i] * strength * corona->blue);
            int32_t green = (int32_t)(int64_t)((double)g_FlareGreens_006D7DDC[i] * strength * corona->green);
            int32_t red = (int32_t)(int64_t)((double)strength * g_FlareReds_006D7DA0[i] * corona->red);
            float height = g_FlareSizes_006D7E94[i] * view->height;
            float width = view->width * g_FlareSizes_006D7E94[i];
            float top = (float)((double)place * toCentreY + view->projected.y
                - view->height * 0.5 * g_FlareSizes_006D7E94[i]);
            float left = (float)((double)place * toCentreX + view->projected.x
                - 0.5 * view->width * g_FlareSizes_006D7E94[i]);
            CIm_t_DrawSprite_0042041B(left, top, width, height, red, green, blue, 255, texture, false, 0, 0);
        }
    }
    SetRenderState_0060BFC0(kState_DepthTest, 1);
}

// Draws the sprite or the trail of a corona and its lens flare, if the camera can see it.
static void DrawCoronaSprites(Camera_t* camera, CoronaData* corona)
{
    Matrix buffer = {};
    buffer.m[3][3] = 1.0f;
    Vec4* position = &corona->view->position;
    Vec3_TransformBy_00580410(position, position, GetScreenMatrix_004E2940(camera, &buffer));
    if (!(camera->nearClip < corona->view->position.z) || !(camera->farClip > corona->view->position.z)) {
        return;
    }
    if (!CCoronas_t_ComputeSpriteSize_005E93B0(camera, corona)) {
        return;
    }

    void* texture = corona->texture;
    if ((corona->flags & kCoronaTrail) == 0) {
        uint8_t colour[4];  // the last one is not set
        colour[0] = (uint8_t)corona->red;
        colour[1] = (uint8_t)corona->green;
        colour[2] = (uint8_t)corona->blue;
        CCoronas_t_RenderSprite_005E8C30(camera, corona->view, colour, texture);
    }

    Begin2D_0060B610(k2D_Begin);
    if (corona->trailMatrix != nullptr && (corona->flags & kCoronaTrail) != 0) {
        DrawCoronaTrail(camera, corona, texture);
    }
    if ((corona->flags & kCoronaLensFlare) != 0 && corona->view->position.z < 40.0f) {
        DrawLensFlare(corona, texture);
    }
    Begin2D_0060B610(k2D_End);
}

// Draws a corona as the camera sees it: its sprite, its lens flare and the lit fog around it.
// @fn 0x005E99B0 void(s0,s1)
extern "C" void CCoronas_t_RenderCorona_005E99B0(Camera_t* camera, CoronaData* corona)
{
    bool hasLightFog = (corona->flags & kCoronaLightFog) != 0;

    CCoronas_t_UpdateCameraDistance_005E92E0(camera, corona);
    CoronaView* view = corona->view;
    if (corona->farDistance < view->distance) {
        return;
    }

    // Moved 0.55 towards the camera, out of the lamp it sits in (?)
    if (view->distance > 0.55f) {
        float amount = (float)(view->distance - (double)0.55f);
        amount = (float)(1.0 - (double)amount / view->distance);
        view->position.x =
            (float)(view->position.x - ((double)view->position.x - view->cameraPosition.x) * amount);
        view->position.y =
            (float)(view->position.y - ((double)view->position.y - view->cameraPosition.y) * amount);
        view->position.z =
            (float)(view->position.z - ((double)view->position.z - view->cameraPosition.z) * amount);
    }

    const CEntityLight* light = corona->light;
    bool isShown = true;
    if (light != nullptr) {
        view->brightness = (uint8_t)light->fadeAlpha;
        if (view->brightness == 0) {
            return;
        }
        isShown = (light->flags & kEntityShown) != 0;
    } else {
        view->brightness = 255;
    }

    if (isShown) {
        DrawCoronaSprites(camera, corona);
    }
    if (hasLightFog) {
        Begin2D_0060B610(k2D_Begin);
        SetBlendFunc_00609480(kBlend_One, kBlend_One);
        SetRenderState_0060BFC0(kState_DepthTest, 1);
        CCoronas_t_RenderFogGrid_005E8EA0(corona, g_CoronaAnimation_00791CF8, camera, false, 3.0f, 20.0f, 1.0f);
        Begin2D_0060B610(k2D_End);
    }
}

// ---- particle effects ----

static int32_t ReadBlendMode(CIniFileHandler* ini)
{
    String_t name;
    String_t_String_t_005FDDF0(&name, 200);
    CIniFileHandler_ReadString_0053B8F0(ini, &name);
    int32_t mode = CParticleEffect_ParseBlendMode_005EACA0(&name);
    String_t_Dtor_005FDB40(&name);
    return mode;
}

// Reads the value of one key of an effect's settings. Unknown keys are ignored.
// @fn 0x005EC2D0 void(ecx,s0)
extern "C" void CParticleEffect_ReadParameter_005EC2D0(CParticleEffect* self, String_t* key)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;

    if (String_t_Equals_005FDA80(key, "NUM_PARTICLES")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, (int32_t*)&self->numParticles);
    } else if (String_t_Equals_005FDA80(key, "EFFECT_DURATION")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->duration);
    } else if (String_t_Equals_005FDA80(key, "MIN_CREATION_DELAY")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->minCreationDelay);
    } else if (String_t_Equals_005FDA80(key, "MAX_CREATION_DELAY")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->maxCreationDelay);
    } else if (String_t_Equals_005FDA80(key, "MIN_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->minTime);
    } else if (String_t_Equals_005FDA80(key, "MAX_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->maxTime);
    } else if (String_t_Equals_005FDA80(key, "WIDTH")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->width);
    } else if (String_t_Equals_005FDA80(key, "HEIGHT")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->height);
    } else if (String_t_Equals_005FDA80(key, "SPEED")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->speed);
    } else if (String_t_Equals_005FDA80(key, "DIRECTION")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->direction[0], &self->direction[1], &self->direction[2]);
    } else if (String_t_Equals_005FDA80(key, "POSITION")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->position[0], &self->position[1], &self->position[2]);
    } else if (String_t_Equals_005FDA80(key, "DIMENSIONS")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->dimensions[0], &self->dimensions[1], &self->dimensions[2]);
    } else if (String_t_Equals_005FDA80(key, "RADIUS")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->radius);
    } else if (String_t_Equals_005FDA80(key, "EXPANSION")) {
        // As in the original, the third number replaces the first one
        CIniFileHandler_ReadVec3_0053B490(ini, &self->expansion[0], &self->expansion[1], &self->expansion[0]);
    } else if (String_t_Equals_005FDA80(key, "ROTATION")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->rotation[0], &self->rotation[1], &self->rotation[2]);
    } else if (String_t_Equals_005FDA80(key, "RGBA_START")) {
        CIniFileHandler_ReadByte4_0053B530(
            ini, &self->startColour[0], &self->startColour[1], &self->startColour[2], &self->startColour[3]);
    } else if (String_t_Equals_005FDA80(key, "RGBA_END")) {
        CIniFileHandler_ReadByte4_0053B530(
            ini, &self->endColour[0], &self->endColour[1], &self->endColour[2], &self->endColour[3]);
    } else if (String_t_Equals_005FDA80(key, "RGBA_FADE_DELAY")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->fadeDelay);
    } else if (String_t_Equals_005FDA80(key, "MOTION")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->motion[0], &self->motion[1], &self->motion[2]);
    } else if (String_t_Equals_005FDA80(key, "FLOW")) {
        self->loop = 1;
    } else if (String_t_Equals_005FDA80(key, "RESISTANCE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->resistance);
    } else if (String_t_Equals_005FDA80(key, "PAUSECYCLE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->pauseCycle);
    } else if (String_t_Equals_005FDA80(key, "PAUSELENGTH")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->pauseLength);
    } else if (String_t_Equals_005FDA80(key, "SRCBLEND")) {
        self->srcBlend = ReadBlendMode(ini);
    } else if (String_t_Equals_005FDA80(key, "DESTBLEND")) {
        self->destBlend = ReadBlendMode(ini);
    } else if (String_t_Equals_005FDA80(key, "LOCAL_FORCE_POSITION")) {
        // Known, but has no effect
    } else if (String_t_Equals_005FDA80(key, "METHOD_POSITION")) {
        String_t method;
        String_t_String_t_005FDDF0(&method, 32);
        CIniFileHandler_ReadString_0053B8F0(ini, &method);
        if (String_t_Equals_005FDA80(&method, "USE_VALUE")) {
            self->positionMethod = (void*)CParticleEffect_GeneratePositionFixed_005EA420;
        } else if (String_t_Equals_005FDA80(&method, "RANDOM_SPHERE")) {
            self->positionMethod = (void*)CParticleEffect_GeneratePositionSphere_005EB000;
        } else if (String_t_Equals_005FDA80(&method, "RANDOM_BOX")) {
            self->positionMethod = (void*)CParticleEffect_GeneratePositionBox_005EB060;
        } else if (String_t_Equals_005FDA80(&method, "RANDOM_CONE")) {
            self->positionMethod = (void*)CParticleEffect_GeneratePositionCone_005EBBA0;
        }
        String_t_Dtor_005FDB40(&method);
    } else if (String_t_Equals_005FDA80(key, "METHOD_VELOCITY")) {
        String_t method;
        String_t_String_t_005FDDF0(&method, 32);
        CIniFileHandler_ReadString_0053B8F0(ini, &method);
        if (String_t_Equals_005FDA80(&method, "USE_VALUE")) {
            self->velocityMethod = (void*)CParticleEffect_GenerateVelocityFixed_005EAEA0;
        } else if (String_t_Equals_005FDA80(&method, "RANDOM_SPHERE")) {
            self->velocityMethod = (void*)CParticleEffect_GenerateVelocitySphere_005EAF60;
        } else if (String_t_Equals_005FDA80(&method, "RANDOM_BOX")) {
            self->velocityMethod = (void*)CParticleEffect_GenerateVelocityBox_005EAF80;
        } else if (String_t_Equals_005FDA80(&method, "RANDOM_CONE")) {
            self->velocityMethod = (void*)CParticleEffect_GenerateVelocityCone_005EBB20;
        }
        String_t_Dtor_005FDB40(&method);
    } else if (String_t_Equals_005FDA80(key, "METHOD_TIME")) {
        String_t method;
        String_t_String_t_005FDDF0(&method, 32);
        CIniFileHandler_ReadString_0053B8F0(ini, &method);
        if (String_t_Equals_005FDA80(&method, "USE_VALUE")) {
            self->timeMethod = (void*)CParticleEffect_GenerateTimeFixed_005EA460;
        }
        if (String_t_Equals_005FDA80(&method, "RANDOM")) {
            self->timeMethod = (void*)CParticleEffect_GenerateTimeRandom_005EB160;
        }
        String_t_Dtor_005FDB40(&method);
    } else if (String_t_Equals_005FDA80(key, "METHOD_CREATION_DELAY")) {
        String_t method;
        String_t_String_t_005FDDF0(&method, 32);
        CIniFileHandler_ReadString_0053B8F0(ini, &method);
        if (String_t_Equals_005FDA80(&method, "USE_VALUE")) {
            self->creationDelayMethod = (void*)CParticleEffect_GenerateDelayFixed_005EA470;
        }
        if (String_t_Equals_005FDA80(&method, "RANDOM")) {
            self->creationDelayMethod = (void*)CParticleEffect_GenerateDelayRandom_005EB180;
        }
        String_t_Dtor_005FDB40(&method);
    }
}
