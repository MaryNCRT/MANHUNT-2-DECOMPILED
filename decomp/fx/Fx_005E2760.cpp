// Cutting a broken pane of glass into shards, and drawing the moon, the stars and the clouds.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/aGEN_Array.h"

// The whole of a GlassShard_t: one triangle of a broken pane.
struct GlassShardData {
    Matrix* matrix;
    Vec4 vertices[3];
    Vec4 spin;  // axis and speed of the rotation added every frame
    Vec2 texCoords[3];
    int32_t falling;
    float groundY;  // the shard stops here
    uint32_t startTime;
    bool probesGround;  // looks for the ground again and again while it falls
    bool hasBounced;
    bool visible;
    uint8_t unk_6B;
    Vec4 velocity;
    void* texture;
};
MH2_OFFSET(GlassShardData, spin, 0x34);
MH2_OFFSET(GlassShardData, texCoords, 0x44);
MH2_OFFSET(GlassShardData, startTime, 0x64);
MH2_OFFSET(GlassShardData, probesGround, 0x68);
MH2_OFFSET(GlassShardData, velocity, 0x6C);
MH2_OFFSET(GlassShardData, texture, 0x7C);
MH2_SIZE(GlassShardData, 0x80);

enum {
    kNumGlassPanes = 5,
    kTrianglesPerCell = 5,

    kStarsPerPatch = 9,
    kNumStarPatches = 4,  // the same nine stars, repeated in a 2 x 2 square
    kNumStars = kStarsPerPatch * kNumStarPatches,
    kNumClouds = 37,

    kState_DepthTest = 6,  // the game's own numbering of the render states
    kState_DepthWrite = 8,
    kState_AlphaBlend = 12,
    kState_Fog = 21,

    kBlend_One = 2,  // D3DBLEND
    kBlend_SrcAlpha = 5,
    kBlend_InvSrcAlpha = 6,
};

const float kNoGround = -100.0f;  // groundY until the ground is found

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern Camera_t* g_Camera_00789488;
extern LevelSettings_t g_LevelSettings_00789510;
extern float g_ViewScale_00788C4C;  // one over the zoom

// How a cell of a pane is cut into triangles. The cell is 1 x 1, x runs down and y across.
extern Vec2 g_GlassTriangles_006D7858[kTrianglesPerCell][3];
extern Vec2 g_GlassTriangleCentres_0078FB64[kTrianglesPerCell];

// The arguments of CGlass_t_BreakEntity.
extern int32_t g_GlassGreen_0078FB58;
extern int32_t g_GlassAlpha_0078FB5C;
extern int32_t g_GlassRed_0078FB60;
extern int32_t g_GlassBlue_0078FB90;
extern int32_t g_GlassIsMesh_0078FBA0;
extern int32_t g_GlassUseTexture_0078FBA4;

extern int32_t g_CurrentGlassPane_0078FBA8;
extern GlassShardData* g_GlassPanes_0078FBAC[kNumGlassPanes];
extern int32_t g_GlassShardCounts_0078FBC0[kNumGlassPanes];
extern float g_GlassPaneUnknown_0078FBD4[kNumGlassPanes];
extern int32_t g_GlassPaneRed_0078FBE8[kNumGlassPanes];
extern int32_t g_GlassPaneGreen_0078FBFC[kNumGlassPanes];
extern int32_t g_GlassPaneBlue_0078FC10[kNumGlassPanes];
extern int32_t g_GlassPaneAlpha_0078FC24[kNumGlassPanes];
extern Vec4 g_GlassCorners_0078FC48[3];  // the top corner, the one below it and the one across from it

// Stars and clouds lie in planes above the camera.
extern float g_StarX_006D78E4[kStarsPerPatch];
extern float g_CloudZ_006D7908[kNumClouds];  // before the turn by g_CloudRotation
extern float g_StarZ_006D799C[kStarsPerPatch];
extern float g_CloudX_006D79C0[kNumClouds];
extern float g_StarSize_006D7A54[kStarsPerPatch];
extern float g_CloudHeight_006D7A78[kNumClouds];

extern int32_t g_SkyColour_006D8D40[3];  // clouds of this colour are not drawn
extern int32_t g_CloudColour_006D8D4C[3];
extern float g_CloudRotation_0078FC88;
extern float g_CloudScroll_0078FC84;  // turns every cloud sprite
extern float g_CloudCover_0079617C;   // hides the moon and the stars, 0 to 1
extern float g_FogAmount_00796258;    // hides the whole sky, 0 to 1
extern void* g_CrowShadowTexture_0075BF8C;
extern void* g_MoonTexture_0075BF90;
extern void* g_StarTexture_0075BF94;

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x004D0DA0 st0(s0,s1)
float Float_Max_004D0DA0(float a, float b);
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
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);

// @abi 0x005BBC40 eax(ecx,s0,s1)
Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data);
// @abi 0x005BBFE0 eax(ecx)
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(Clump_t* self);
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(aGEN_Array* self);
// @abi 0x005C2E30 eax(ecx,s0)
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
// @abi 0x005E1C90 void(s0,s1,s2,s3)
void CGlass_t_LaunchShard_005E1C90(float width, float height, int32_t index, float groundY);
// @abi 0x005E2110 eax(s0,s1)
Atomic_t* CGlass_t_CopyGeometryVertices_005E2110(Atomic_t* atomic, void* data);

// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* self, Matrix* out);
// @abi 0x0042EC26 eax()
int32_t GetScreenWidth_0042EC26();
// @abi 0x005B7840 eax()
word_t GetScreenHeight_005B7840();
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t source, word_t destination);
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green,
                               int32_t blue, int32_t alpha, void* texture, bool adjustForAspect,
                               word_t flushArg1, word_t flushArg2);
// @abi 0x00609AE0 void(s0)
void CIm_t_BeginQuads2D_00609AE0(void* texture);
// @abi 0x00608960 void(s0)
void CIm_t_SetRotation_00608960(float angle);
// @abi 0x0060ACD0 eax(s0,s1,s2,s3,s4,s5,s6,s7)
int32_t CIm_t_AddSprite_0060ACD0(float x, float y, float width, float height, int32_t red, int32_t green,
                                 int32_t blue, int32_t alpha);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
}

// The position row of a matrix. Vectors are often four floats of which the last is only carried along.
static Vec4* PositionOf(Matrix* matrix)
{
    return (Vec4*)matrix->m[3];
}

// ---------------------------------------------------------------- glass

// A random number between -64 and 63, times scale.
static float RandomSpread(float scale)
{
    int32_t number = (Random_00401000() & 0x7F) - 0x40;
    return (float)((double)number * scale);
}

// Makes v one long, unless it is almost zero, and returns the length it had.
static float Normalise(Vec4* v)
{
    const float EPSILON = 1e-5f;

    float length = Vec3_Length_0060DA40(v);
    bool isZero = (float)fabs(v->x) <= EPSILON && (float)fabs(v->y) <= EPSILON && (float)fabs(v->z) <= EPSILON;
    if (!isZero) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
    return length;
}

// The step from one cell of the pane to the next.
static Vec4 CellStep(const Vec4* direction, float length, int32_t numCells)
{
    Vec4 side = {};
    Vec3_Scale_0060D860(&side, direction, length);
    Vec4 step = {};
    Vec3_Scale_0060D860(&step, &side, (float)(1.0 / (float)numCells));
    return step;
}

// Makes the shards of a mesh, one for every triangle, and throws them in random directions.
static void BuildMeshShards(Clump_t* clump)
{
    Clump_t_ForAllAtomics_005BBC40(clump, (void*)CGlass_t_CopyGeometryVertices_005E2110, nullptr);
    for (int32_t i = 0; i < g_GlassShardCounts_0078FBC0[g_CurrentGlassPane_0078FBA8]; i++) {
        GlassShardData* shard = &g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8][i];
        shard->probesGround = false;
        shard->startTime = 0;
        shard->velocity.x = RandomSpread(0.035f);
        shard->velocity.y = RandomSpread(0.035f);
        shard->velocity.z = RandomSpread(0.035f);
        shard->spin.x = RandomSpread(0.0045f);
        shard->spin.y = RandomSpread(0.0045f);
        shard->spin.z = RandomSpread(0.0045f);

        // The vertices are in the world. Make them relative to their centre, which the matrix holds.
        Vec4 firstTwo = {};
        Vec3_Add_0060D800(&firstTwo, &shard->vertices[0], &shard->vertices[1]);
        Vec4 sum = {};
        Vec3_Add_0060D800(&sum, &firstTwo, &shard->vertices[2]);
        Vec4 centre = {};
        Vec3_Scale_0060D860(&centre, &sum, 0.333333f);
        Matrix_SetIdentity_0057E390(shard->matrix);
        *PositionOf(shard->matrix) = centre;
        for (int32_t j = 0; j < 3; j++) {
            Vec3_Sub_0060D830(&shard->vertices[j], &shard->vertices[j], &centre);
        }
        CGlass_t_LaunchShard_005E1C90(1.0f, 1.0f, i, kNoGround);
    }
}

// Fills the current pane slot with the shards of a broken pane. A mesh gives a shard for each of its
// triangles. A flat pane is cut into rows x columns cells of five triangles each; its shards start
// to fall one after the other, from the middle outwards.
// @fn 0x005E2760 void(s0,s1,s2)
extern "C" void CGlass_t_BuildShards_005E2760(Clump_t* clump, int32_t rows, int32_t columns)
{
    g_GlassShardCounts_0078FBC0[g_CurrentGlassPane_0078FBA8] = 0;
    g_GlassPaneUnknown_0078FBD4[g_CurrentGlassPane_0078FBA8] = 0.0f;
    g_GlassPaneRed_0078FBE8[g_CurrentGlassPane_0078FBA8] = g_GlassRed_0078FB60;
    g_GlassPaneGreen_0078FBFC[g_CurrentGlassPane_0078FBA8] = g_GlassGreen_0078FB58;
    g_GlassPaneBlue_0078FC10[g_CurrentGlassPane_0078FBA8] = g_GlassBlue_0078FB90;
    g_GlassPaneAlpha_0078FC24[g_CurrentGlassPane_0078FBA8] = g_GlassAlpha_0078FB5C;
    if (g_GlassIsMesh_0078FBA0 != 0) {
        BuildMeshShards(clump);
        return;
    }

    Vec4 down = {};
    Vec3_Sub_0060D830(&down, &g_GlassCorners_0078FC48[1], &g_GlassCorners_0078FC48[0]);
    float height = Normalise(&down);
    Vec4 rowOffset = {};  // the two offsets are kept up to date but never used
    Vec4 rowStep = CellStep(&down, height, rows);

    Vec4 across = {};
    Vec3_Sub_0060D830(&across, &g_GlassCorners_0078FC48[2], &g_GlassCorners_0078FC48[0]);
    float width = Normalise(&across);
    Vec4 columnOffset = {};
    Vec4 columnStep = CellStep(&across, width, columns);

    const Vec4 corner = g_GlassCorners_0078FC48[0];
    Vec4 halfAcross = {};
    Vec3_Scale_0060D860(&halfAcross, &across, (float)(width * 0.5));
    Vec4 halfDown = {};
    Vec3_Scale_0060D860(&halfDown, &down, (float)(height * 0.5));
    Vec4 middleOfSide = {};
    Vec3_Add_0060D800(&middleOfSide, &g_GlassCorners_0078FC48[0], &halfDown);
    Vec4 middle = {};
    Vec3_Add_0060D800(&middle, &middleOfSide, &halfAcross);

    Geometry_t* geometry = Clump_t_GetFirstAtomic_005BBFE0(clump)->geometry;
    void* texture = nullptr;
    // IsAllocated is any function that returns the word at 4, here the number of materials.
    if (g_GlassUseTexture_0078FBA4 != 0 && aGEN_Array_IsAllocated_0056A9C0((aGEN_Array*)geometry)) {
        const Material_t* material = MaterialList_t_GetMaterial_005C2E30((MaterialList_t*)geometry, 0);
        texture = material->isResolved ? material->texture : nullptr;
    }

    int32_t index = 0;
    GlassShardData* shard = g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8];
    for (int32_t column = 0; column < columns; column++) {
        if (rows > 0) {
            const double cellWidth = (double)width / (float)columns;
            const double cellHeight = (double)height / (float)rows;
            const float longestSide = Float_Max_004D0DA0(height, width);

            for (int32_t row = 0; row < rows; row++) {
                for (int32_t i = 0; i < kTrianglesPerCell; i++, shard++, index++) {
                    const Vec2* triangle = g_GlassTriangles_006D7858[i];
                    const Vec2* centre = &g_GlassTriangleCentres_0078FB64[i];
                    for (int32_t j = 0; j < 3; j++) {
                        shard->texCoords[j] = triangle[j];
                    }

                    // The matrix holds the centre of the triangle, the vertices are relative to it.
                    Matrix_SetIdentity_0057E390(shard->matrix);
                    Vec4 acrossPart = {};
                    Vec3_Scale_0060D860(&acrossPart, &across, (float)(((double)(float)column + centre->y) * cellWidth));
                    Vec4 downPart = {};
                    Vec3_Scale_0060D860(&downPart, &down, (float)(((double)centre->x + (float)row) * cellHeight));
                    Vec4 onSide = {};
                    Vec3_Add_0060D800(&onSide, &corner, &downPart);
                    Vec4 position = {};
                    Vec3_Add_0060D800(&position, &onSide, &acrossPart);
                    *PositionOf(shard->matrix) = position;

                    for (int32_t j = 0; j < 3; j++) {
                        Vec4 vertexAcross = {};
                        Vec3_Scale_0060D860(&vertexAcross, &across,
                                            (float)(((double)triangle[j].y - centre->y) * cellWidth));
                        Vec4 vertexDown = {};
                        Vec3_Scale_0060D860(&vertexDown, &down,
                                            (float)(((double)triangle[j].x - centre->x) * cellHeight));
                        Vec4 vertex = {};
                        Vec3_Add_0060D800(&vertex, &vertexDown, &vertexAcross);
                        shard->vertices[j] = vertex;
                    }

                    shard->spin.x = RandomSpread(0.0065f);
                    shard->spin.y = RandomSpread(0.0065f);
                    shard->spin.z = RandomSpread(0.0065f);

                    // Shards within 0.7 of the middle fall at once, the others up to a second later.
                    Vec4 fromMiddle = {};
                    Vec3_Sub_0060D830(&fromMiddle, PositionOf(shard->matrix), &middle);
                    float delay =
                        (float)(((double)Vec3_Length_0060DA40(&fromMiddle) - 0.7f) / longestSide * 1000.0);
                    if (delay < 0.0f) {
                        delay = 0.0f;
                    }
                    shard->startTime = (uint32_t)(int64_t)((double)g_GameTimeMs_006ECE6C + delay);
                    shard->probesGround = true;
                    shard->texture = g_GlassUseTexture_0078FBA4 != 0 ? texture : nullptr;
                    shard->velocity.x = (float)(RandomFloat_00401040() * 3.5 - 1.75);
                    shard->velocity.y = (float)(RandomFloat_00401040() * 3.5 - 1.75);
                    shard->velocity.z = (float)(RandomFloat_00401040() * 3.5 - 1.75);
                    CGlass_t_LaunchShard_005E1C90(1.0f, 1.0f, index, kNoGround);
                }
                Vec3_Add_0060D800(&rowOffset, &rowOffset, &rowStep);
            }
        }
        rowOffset = Vec4{};
        Vec3_Add_0060D800(&columnOffset, &columnOffset, &columnStep);
    }
    g_GlassShardCounts_0078FBC0[g_CurrentGlassPane_0078FBA8] = index;
}

// ---------------------------------------------------------------- the sky

static const Vec4* CameraPosition()
{
    return PositionOf(&((Frame_t*)g_Camera_00789488->frame)->local);
}

// Moves a point of the world into the space of the screen. Its z is then the depth.
static void ToScreenSpace(Vec4* position)
{
    Matrix screenMatrix = {};
    screenMatrix.m[3][3] = 1.0f;
    const Matrix* matrix = GetScreenMatrix_004E2940(g_Camera_00789488, &screenMatrix);
    Vec3_TransformBy_00580410(position, position, matrix);
}

static void DrawMoon(int32_t brightness)
{
    Vec4 position = {0.0f, 70.0f, -100.0f, 0.0f};
    Vec3_Add_0060D800(&position, &position, CameraPosition());
    ToScreenSpace(&position);
    if (position.z > 0.0f) {
        float x = position.x / position.z;
        float y = position.y / position.z;
        float size = (float)(24.0 / position.z);
        size = size * g_ViewScale_00788C4C;
        CIm_t_DrawSprite_0042041B(x, y, size, size, brightness, brightness, brightness, brightness,
                                  g_MoonTexture_0075BF90, true, 0, 0);
    }
}

static void DrawStars(int32_t skyBrightness)
{
    // All stars twinkle together.
    int32_t noise = Random_00401000() & 0xFF;
    int32_t brightness = (int32_t)((1.0 - noise * (double)0.001f) * skyBrightness);
    CIm_t_BeginQuads2D_00609AE0(g_StarTexture_0075BF94);
    for (int32_t i = 0; i < kNumStars; i++) {
        Vec4 position = {0.0f, 50.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, &position, CameraPosition());

        const int32_t star = i % kStarsPerPatch;
        const int32_t patch = i / kStarsPerPatch;
        double x = g_StarX_006D78E4[star];
        double z = g_StarZ_006D799C[star];
        if (patch == 1 || patch == 3) {
            x -= 1.0;
        }
        if (patch >= 2) {
            z -= 1.0;
        }
        position.x = (float)(x * 100.0 + position.x);
        position.z = (float)(z * 100.0 + position.z);
        ToScreenSpace(&position);
        if (position.z > 0.0f) {
            float screenX = position.x / position.z;
            float screenY = position.y / position.z;
            float size = g_StarSize_006D7A54[star] / position.z;
            size = size * g_ViewScale_00788C4C;
            float width = size;
            float height = size;
            AdjustRectForAspect_0053F5F0(&screenX, &screenY, &width, &height, false, false);
            CIm_t_AddSprite_0060ACD0(screenX, screenY, width, height, brightness, brightness, brightness, brightness);
        }
    }
    CIm_t_Flush2D_00608730(0, 0);
}

static void DrawClouds(uint8_t alpha, float turnSin, float turnCos)
{
    SetBlendFunc_00609480(kBlend_SrcAlpha, kBlend_InvSrcAlpha);
    CIm_t_BeginQuads2D_00609AE0(g_CrowShadowTexture_0075BF8C);
    for (int32_t i = 0; i < kNumClouds; i++) {
        Vec4 position = *CameraPosition();
        float x = (float)(g_CloudX_006D79C0[i] * 2.0);
        float z = (float)(g_CloudZ_006D7908[i] * 2.0);
        position.x = (float)((double)z * turnCos + (double)x * turnSin + position.x);
        position.z = (float)((double)z * turnSin - (double)x * turnCos + position.z);
        position.y = (float)(g_CloudHeight_006D7A78[i] * 60.0 + 140.0);  // not relative to the camera
        ToScreenSpace(&position);
        if (position.z > 0.0f) {
            float screenX = position.x / position.z;
            float screenY = position.y / position.z;
            float size = (float)(120.0 / position.z);
            float viewScale = g_ViewScale_00788C4C > 4.0f ? 4.0f : g_ViewScale_00788C4C;
            float width = viewScale * size;
            float height = viewScale * size;
            AdjustRectForAspect_0053F5F0(&screenX, &screenY, &width, &height, false, false);
            CIm_t_SetRotation_00608960(g_CloudScroll_0078FC84);
            CIm_t_AddSprite_0060ACD0(screenX, screenY, width, height, g_CloudColour_006D8D4C[0],
                                     g_CloudColour_006D8D4C[1], g_CloudColour_006D8D4C[2], alpha);
        }
    }
    CIm_t_Flush2D_00608730(0, 0);
}

// Draws the moon, the stars and the clouds as sprites around the camera.
// @fn 0x005E3C10 void()
extern "C" void CClouds_t_Render_005E3C10()
{
    float cover = g_FogAmount_00796258 < g_CloudCover_0079617C ? g_CloudCover_0079617C : g_FogAmount_00796258;
    int32_t brightness = (int32_t)((1.0 - cover) * 255.0);
    float turnSin = (float)sin(g_CloudRotation_0078FC88);
    float turnCos = (float)cos(g_CloudRotation_0078FC88);

    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlend_One, kBlend_One);
    PushSetRenderState_00609600(kState_DepthWrite, 0);
    PushSetRenderState_00609600(kState_DepthTest, 0);
    PushSetRenderState_00609600(kState_AlphaBlend, 1);
    PushSetRenderState_00609600(kState_Fog, 0);
    GetScreenWidth_0042EC26();  // the size is not used
    GetScreenHeight_005B7840();

    if (brightness != 0 && g_LevelSettings_00789510.enableStars != 0) {
        DrawMoon(brightness);
        if (g_LevelSettings_00789510.enableStars != 0) {
            DrawStars(brightness);
        }
    }

    bool cloudsDiffer = g_CloudColour_006D8D4C[0] != g_SkyColour_006D8D40[0] ||
                        g_CloudColour_006D8D4C[1] != g_SkyColour_006D8D40[1] ||
                        g_CloudColour_006D8D4C[2] != g_SkyColour_006D8D40[2];
    if (g_LevelSettings_00789510.enableClouds != 0 && cloudsDiffer) {
        uint8_t alpha = (uint8_t)(int32_t)(160.0 - g_FogAmount_00796258 * 160.0);
        if (alpha != 0) {
            DrawClouds(alpha, turnSin, turnCos);
        }
    }

    PopBlendState_006094F0();
    PopAllRenderStates_006095E0();
}
