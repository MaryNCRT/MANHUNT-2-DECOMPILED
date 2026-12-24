// Decals, fog patches and the sprites of light coronas, particle effects, and the light that
// a burning flare carries.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/DecalType_t.h"
#include "mh2/classes/Decal_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Particle_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"

enum {
    kNumDecals = 130,
    kNumDecalTypes = 39,
    kDecalType_4 = 4,
    kDecalType_8 = 8,
    kDecalType_19 = 19,  // 19 and 20 have a depth bias of their own
    kDecalType_20 = 20,
    kDecalType_21 = 21,  // never drawn here

    kDecalBlend_Normal = 0,  // DecalTypeData::blendMode
    kDecalBlend_Additive = 1,
    kDecalBlend_Subtractive = 2,  // the screen minus the decal
    kDecalBlend_Multiply = 3,

    kState_CullMode = 0x29,  // the game's own numbering of the render states
    kState_DepthBias = 0x20,  // takes a float

    kSectorReady = 4,  // StreamedLevelSector::state

    kParticleDead = 2,  // Particle_t::state
    kVerticesPerParticle = 4,

    kFxDead = 3,  // FxSystem_t::killStatus
    kEvent_FlareLight = 0x61,  // (?)
};

// One corner of a triangle, as decals and particles keep it (EffectVertex_t).
struct FxVertex {
    Vec3 position;
    uint8_t red, green, blue, alpha;
    float u, v;
};
MH2_SIZE(FxVertex, 0x18);

// The whole of a Decal_t.
struct DecalData {
    int32_t type;
    int32_t active;
    int32_t life;  // frames
    int32_t triangleCount;
    FxVertex* vertices;
    void* entity;
    int32_t red;
    int32_t green;
    int32_t blue;
    int32_t alpha;
};
MH2_SIZE(DecalData, 0x28);

// The whole of a DecalType_t.
struct DecalTypeData {
    void* texture;
    float minSize;
    float maxSize;
    float colourScale;
    int32_t alpha;
    int32_t activeCount;
    int32_t blendMode;
};
MH2_SIZE(DecalTypeData, 0x1C);

// Where a corona is on the screen, worked out anew for every camera.
struct CoronaView {
    uint8_t unk_0[0x20];
    float unk_20;
    Vec4 position;  // in the space of the screen (z is the depth)
    Vec4 projected;  // x and y divided by the depth
    float intensity;   // 0 to 255
    int32_t brightness;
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
    int32_t unk_4;
    int32_t active;
    Vec4 position;
    float groundY;
    uint32_t flags;
    uint16_t seed;
    uint8_t unk_26[0x2];
    int32_t unk_28;
    int32_t isVisible;  // nothing between it and the camera
    uint8_t unk_30[0x4];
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
MH2_OFFSET(CoronaData, red, 0x34);
MH2_OFFSET(CoronaData, view, 0x60);
MH2_SIZE(CoronaData, 0x64);

struct LightChangeState {
    bool flag;
    float value;
};

struct ShaderManager_t;
struct Shader;

extern "C" {
extern uint8_t vt_CSpecialEffect_0066C944[];
extern uint8_t vt_CParticleEffect_0066CA38[];

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
extern float g_FrameTime_006ECE68;

extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;  // the whole level, when it is not streamed
extern Light_t* g_WorldLight_00788BE8;

// Decals
extern DecalTypeData g_DecalTypes_0078FCA0[kNumDecalTypes];
extern DecalData* g_Decals_00790118;
extern int32_t g_NextDecal_00790104;  // the entry CDecals_t_Add fills
extern float g_DecalDepthBias_006D7C4C;  // of types 19 and 20

// The decal being added, for the triangle callbacks.
extern int32_t g_DecalUseWorldColours_006D7C44;  // lit like the world's vertices, not in the colour given
extern float g_DecalColourScale_006D7C48;  // of the world's vertex colours
extern float g_DecalParameter_0078FC98;  // (?) stretches the texture along one side
extern uint8_t g_DecalAlpha_0078FC9C;
extern uint8_t g_DecalGreen_0078FC9D;
extern uint8_t g_DecalBlue_0078FC9E;
extern uint8_t g_DecalRed_0078FC9F;
extern float g_DecalAngle_007900E4;  // degrees
extern int32_t g_DecalTriangleCount_007900E8;
extern float g_DecalLight_007900EC[4];  // colour of the world light, 0 to 255 (the last as it is)
extern const Vec4* g_DecalDirection_007900FC;
extern float g_DecalSize_00790100;
extern FxVertex* g_DecalVertices_00790108;
extern Vec4 g_DecalPosition_0079011C;

// Coronas
extern void* g_FogTexture_0075BF78;
extern float g_FogSpriteScales_006D7D80[8];
extern float g_ImDepth2D_0079D0EC;  // z given to every 2D vertex
extern float g_FogAmount_00796258;  // (?) makes coronas larger and dimmer

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);

// Vectors and frames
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
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// Collision
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
bool Sphere_ForAllWorldTriangles_0060EBE0(
    World_t* world, StreamedLevelSector* levelSector, ColSphere_t* sphere, void* callback, void* userData);
// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool mainWorld);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);

// Drawing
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
// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Shared code: returns the first word of the shader manager, the current shader.
// @abi 0x00426330 eax(ecx)
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
// @abi 0x00607E60 eax(ecx,s0,s1,s2)
int32_t Shader_SetDiffuseTransform_00607E60(Shader* self, float x, float y, float z);
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3,
    float z3, float u1, float v1, float u2, float v2, float u3, float v3, int32_t r1, int32_t g1, int32_t b1,
    int32_t a1, int32_t r2, int32_t g2, int32_t b2, int32_t a2, int32_t r3, int32_t g3, int32_t b3, int32_t a3);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* camera, Matrix* out);
// @abi 0x00608960 void(s0)
void CIm_t_SetRotation_00608960(float angle);
// @abi 0x00608970 void(s0,s1)
void CIm_t_SetDepthFromDistance_00608970(float distance, const Camera_t* camera);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(
    float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
    int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);

// Decals and fog patches
// @abi 0x005E4380 void(s0)
void CDecals_t_RemoveEntry_005E4380(int32_t index);
// @abi 0x005E43E0 al(s0,s1,s2)
bool CDecals_t_CountTriangleCB_005E43E0(ColSphere_t* sphere, ColTriHit_t* hit, void* userData);
// @abi 0x005E5050 al(s0,s1,s2)
bool CDecals_t_ClipTriangleCB_005E5050(ColSphere_t* sphere, ColTriHit_t* hit, void* userData);
// @abi 0x005E4B00 eax(s0)
void* CDecals_t_GetTypeTexture_005E4B00(int32_t type);
// @abi 0x005E4B20 st0(s0)
float CDecals_t_GetTypeMinSize_005E4B20(int32_t type);
// @abi 0x005E4B40 st0(s0)
float CDecals_t_GetTypeMaxSize_005E4B40(int32_t type);
// Named after a guess: it is how strongly the world's vertex colours count (see 005E5050).
// @abi 0x005E4B60 st0(s0)
float CDecals_t_GetTypeDepth_005E4B60(int32_t type);
// @abi 0x005E4B80 eax(s0)
int32_t CDecals_t_GetTypeAlpha_005E4B80(int32_t type);
// @abi 0x005E6870 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
void CFogPatch_t_AddQuad_005E6870(float x0, float y0, float z0, float x1, float y1, float z1, float x2, float y2,
    float z2, float x3, float y3, float z3, word_t a13);

// Debris
// @abi 0x005ECA60 void(ecx)
void CDebris_t_DestroyLight_005ECA60(CDebris_t* self);
// @abi 0x005ECC10 void(ecx)
void CDebris_t_KillFx_005ECC10(CDebris_t* self);
// @abi 0x0057C980 void(ecx,s0)
void FxSystem_t_SetOffsetPos_0057C980(FxSystem_t* self, const Vec4* position);
// @abi 0x0057D780 void(ecx)
void FxSystem_t_Kill_0057D780(FxSystem_t* self);
// @abi 0x0052D490 void(ecx)
void CEntityLight_TurnOff_0052D490(CEntityLight* self);
// @abi 0x004031D8 eax()
LightChangeState* GetLightChangeState_004031D8();
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
}

// A float as the word a render state takes.
static word_t FloatBits(float value)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &value, sizeof(bits));
    return bits;
}

// Size of an array as operator new[] works it out: too large becomes 0xFFFFFFFF.
static uint32_t ArrayBytes(uint32_t count, uint32_t elementSize)
{
    uint64_t bytes = (uint64_t)count * elementSize;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

static void SetDiffuseTransform(float x, float y, float z)
{
    Shader* shader = AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
    Shader_SetDiffuseTransform_00607E60(shader, x, y, z);
}

// Draws one triangle of a decal. Only normally blended decals use the lit colours of the
// vertices; the others have the decal's own colour. Alpha is always the vertex's.
static void DrawDecalTriangle(const DecalData* decal, const FxVertex* v, int32_t blendMode)
{
    if (blendMode != kDecalBlend_Normal) {
        CIm_t_DrawTriangle3D_00608F20(v[0].position.x, v[0].position.y, v[0].position.z,
            v[1].position.x, v[1].position.y, v[1].position.z,
            v[2].position.x, v[2].position.y, v[2].position.z,
            v[0].u, v[0].v, v[1].u, v[1].v, v[2].u, v[2].v,
            decal->red, decal->green, decal->blue, v[0].alpha,
            decal->red, decal->green, decal->blue, v[1].alpha,
            decal->red, decal->green, decal->blue, v[2].alpha);
    } else {
        CIm_t_DrawTriangle3D_00608F20(v[0].position.x, v[0].position.y, v[0].position.z,
            v[1].position.x, v[1].position.y, v[1].position.z,
            v[2].position.x, v[2].position.y, v[2].position.z,
            v[0].u, v[0].v, v[1].u, v[1].v, v[2].u, v[2].v,
            v[0].red, v[0].green, v[0].blue, v[0].alpha,
            v[1].red, v[1].green, v[1].blue, v[1].alpha,
            v[2].red, v[2].green, v[2].blue, v[2].alpha);
    }
}

// Draws all decals, one type after the other.
// @fn 0x005E4C80 void()
extern "C" void CDecals_t_Render_005E4C80()
{
    PushBlendState_006094C0();
    PushSetRenderState_00609600(0xC, 1);
    PushSetRenderState_00609600(0x15, 0);
    PushSetRenderState_00609600(kState_CullMode, 2);
    PushSetRenderState_00609600(8, 0);
    PushSetRenderState_00609600(6, 1);
    PushSetRenderState_00609600(2, 0);
    PushSetRenderState_00609600(9, 0);
    SetRenderState_0060BFC0(0x1F, 0);
    SetRenderState_0060BFC0(kState_CullMode, 1);

    for (int32_t type = 0; type < kNumDecalTypes; type++) {
        const DecalTypeData* typeData = &g_DecalTypes_0078FCA0[type];
        if (typeData->activeCount == 0) {
            continue;
        }

        switch (typeData->blendMode) {
        case kDecalBlend_Normal:
            PushSetRenderState_00609600(0x2B, 1);
            SetBlendFunc_00609480(5, 6);
            SetDiffuseTransform(0.0f, 1.0f, 0.0f);
            break;
        case kDecalBlend_Additive:
            PushSetRenderState_00609600(0x2B, 1);
            SetBlendFunc_00609480(2, 2);
            SetDiffuseTransform(0.0f, 1.0f, 0.0f);
            break;
        case kDecalBlend_Subtractive:
            PushSetRenderState_00609600(0x2B, 3);
            SetBlendFunc_00609480(5, 2);
            SetDiffuseTransform(0.5f, -0.5f, 0.0f);
            break;
        case kDecalBlend_Multiply:
            PushSetRenderState_00609600(0x2B, 1);
            SetBlendFunc_00609480(1, 3);
            SetDiffuseTransform(1.0f, 1.0f, -1.0f);
            break;
        }

        void* texture = CDecals_t_GetTypeTexture_005E4B00(type);
        float depthBias = g_DecalDepthBias_006D7C4C;
        if (type != kDecalType_19 && type != kDecalType_20) {
            depthBias = 30.0f;
        }
        SetRenderState_0060BFC0(kState_DepthBias, FloatBits(depthBias));
        CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);

        for (int32_t i = 0; i < kNumDecals; i++) {
            const DecalData* decal = &g_Decals_00790118[i];
            if (decal->active == 0 || decal->type != type || decal->type == kDecalType_21) {
                continue;
            }
            for (int32_t triangle = 0; triangle < decal->triangleCount; triangle++) {
                DrawDecalTriangle(decal, &decal->vertices[triangle * 3], typeData->blendMode);
            }
        }
        CIm_t_Flush3D_00608AD0();
    }

    SetDiffuseTransform(0.0f, 1.0f, 0.0f);
    SetRenderState_0060BFC0(kState_DepthBias, FloatBits(0.0f));
    PopBlendState_006094F0();
    PopAllRenderStates_006095E0();
}

// Calls back for every world triangle that touches the sphere, in all loaded sectors.
static void ForAllTrianglesNearDecal(SearchSphere_t* sphere, void* callback, void* userData)
{
    if (g_IsLevelStreamed_00789461) {
        StreamedLevelSectorManager* manager = g_SectorManager_00789464;
        int32_t numSlots = manager->numSlots;
        for (int32_t i = 0; i < numSlots; i++) {
            StreamedLevelSector* sector = &manager->slots[i];
            if (sector->state == kSectorReady) {
                Sphere_ForAllWorldTriangles_0060EBE0(
                    (World_t*)sector->firstWorld, sector, (ColSphere_t*)sphere, callback, userData);
            }
        }
    } else {
        StreamedLevelSector* sector = g_LevelSector_00789468;
        Sphere_ForAllWorldTriangles_0060EBE0(
            GetWorld_005C31C0(false), sector, (ColSphere_t*)sphere, callback, userData);
    }
}

// Puts a decal on the world around a point and returns its index, or -1 if no triangle is near
// or there is no memory. It replaces the oldest entry. Size and angle are random between their
// limits; -1 for a size, a colour, the alpha or the colour scale means the default (of the type).
// @fn 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
extern "C" int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
    float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue, int32_t alpha,
    float colourScale, int32_t type, uint8_t useWorldColours, float parameter, float life)
{
    float size;
    if (maxSize == minSize) {
        size = maxSize;
        if (size == -1.0f) {
            size = CDecals_t_GetTypeMaxSize_005E4B40(type);
        }
    } else {
        if (minSize == -1.0f) {
            minSize = CDecals_t_GetTypeMinSize_005E4B20(type);
        }
        if (maxSize == -1.0f) {
            maxSize = CDecals_t_GetTypeMaxSize_005E4B40(type);
        }
        size = (float)(RandomFloat_00401040() * ((double)maxSize - minSize) + minSize);
    }
    g_DecalSize_00790100 = size;
    g_DecalParameter_0078FC98 = parameter;
    g_DecalPosition_0079011C = *position;

    if (colourScale == -1.0f) {
        colourScale = CDecals_t_GetTypeDepth_005E4B60(type);
    }
    g_DecalColourScale_006D7C48 = colourScale;

    if (red == -1) {
        red = 255;
    }
    if (green == -1) {
        green = 255;
    }
    if (blue == -1) {
        blue = 255;
    }
    if (alpha == -1) {
        alpha = CDecals_t_GetTypeAlpha_005E4B80(type);
    }

    // First count the triangles, to know how much memory the decal needs.
    Vec4 centre = g_DecalPosition_0079011C;
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &centre, (float)(g_DecalSize_00790100 * 0.5));
    g_DecalTriangleCount_007900E8 = 0;
    ForAllTrianglesNearDecal(&sphere, (void*)CDecals_t_CountTriangleCB_005E43E0, nullptr);
    if (g_DecalTriangleCount_007900E8 == 0) {
        return -1;
    }

    if (maxAngle == minAngle) {
        g_DecalAngle_007900E4 = (float)(maxAngle + 90.0);
    } else {
        g_DecalAngle_007900E4 = (float)(RandomFloat_00401040() * ((double)maxAngle - minAngle) + minAngle);
    }

    if (g_Decals_00790118[g_NextDecal_00790104].active != 0) {
        CDecals_t_RemoveEntry_005E4380(g_NextDecal_00790104);
    }
    DecalData* decal = &g_Decals_00790118[g_NextDecal_00790104];
    decal->type = type;
    g_DecalRed_0078FC9F = (uint8_t)red;
    decal->red = (uint8_t)red;
    g_DecalGreen_0078FC9D = (uint8_t)green;
    decal->green = (uint8_t)green;
    g_DecalBlue_0078FC9E = (uint8_t)blue;
    decal->blue = (uint8_t)blue;
    g_DecalAlpha_0078FC9C = (uint8_t)alpha;
    decal->alpha = (uint8_t)alpha;
    decal->triangleCount = g_DecalTriangleCount_007900E8;
    decal->active = 1;
    decal->life = (int32_t)life;
    decal->entity = entity;
    g_DecalDirection_007900FC = direction;

    if (decal->vertices != nullptr) {
        Mem_Free_00580EF0(decal->vertices);
        g_Decals_00790118[g_NextDecal_00790104].vertices = nullptr;
    }
    FxVertex* vertices = (FxVertex*)Mem_Alloc_00580ED0(
        ArrayBytes((uint32_t)g_DecalTriangleCount_007900E8 * 3, sizeof(FxVertex)));
    decal = &g_Decals_00790118[g_NextDecal_00790104];
    decal->vertices = vertices;
    if (decal->vertices == nullptr) {
        decal->active = 0;
        return -1;
    }

    // Then go through them again and cut the decal's triangles out.
    const Light_t* light = g_WorldLight_00788BE8;
    g_DecalLight_007900EC[0] = (float)(light->colour[0] * 255.0);
    g_DecalLight_007900EC[1] = (float)(light->colour[1] * 255.0);
    g_DecalLight_007900EC[2] = (float)(light->colour[2] * 255.0);
    g_DecalLight_007900EC[3] = light->colour[3];
    bool previousUse = g_DecalUseWorldColours_006D7C44 != 0;
    g_DecalUseWorldColours_006D7C44 = useWorldColours;
    g_DecalVertices_00790108 = decal->vertices;

    // Only triangles whose normal is closer than this to the direction are used (a cosine).
    float minFacing = 0.0f;
    switch (type) {
    case kDecalType_4:
    case kDecalType_19:
    case kDecalType_20:
        minFacing = 0.87f;
        break;
    case kDecalType_8:
        minFacing = 0.5f;
        break;
    }
    ForAllTrianglesNearDecal(&sphere, (void*)CDecals_t_ClipTriangleCB_005E5050, &minFacing);
    g_DecalUseWorldColours_006D7C44 = previousUse;

    int32_t index = g_NextDecal_00790104;
    g_NextDecal_00790104 = index + 1;
    if (g_NextDecal_00790104 >= kNumDecals) {
        g_NextDecal_00790104 = 0;
    }
    g_DecalTypes_0078FCA0[type].activeCount++;
    return index;
}

// How much each corner of a fog area counts at a point inside it.
struct CornerWeights {
    float a, b, c, d;
};

// u runs from corner a to b (and c to d), v from a to c.
static CornerWeights WeightsAt(double u, double v)
{
    CornerWeights w;
    w.a = (float)((1.0 - u) * (1.0 - v));
    w.b = (float)(u * (1.0 - v));
    w.c = (float)(v * (1.0 - u));
    w.d = (float)(v * u);
    return w;
}

static float Blend(const CornerWeights& w, float a, float b, float c, float d)
{
    return (float)((double)w.a * a + (double)w.b * b + (double)w.c * c + (double)w.d * d);
}

// Splits a four-cornered fog area into quads about 30 metres wide and adds each of them.
// @fn 0x005E8320 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
extern "C" void CFogPatch_t_AddArea_005E8320(float ax, float ay, float az, float bx, float by, float bz, float cx,
    float cy, float cz, float dx, float dy, float dz, word_t a13)
{
    double deltaX = (double)ax - bx;
    double deltaZ = (double)az - bz;
    float length = (float)(deltaX * deltaX + deltaZ * deltaZ);
    length = (float)sqrt(length);
    int32_t stepsU = (int32_t)(length / 30.0 + 1.0);

    deltaX = (double)ax - cx;
    deltaZ = (double)az - cz;
    length = (float)(deltaX * deltaX + deltaZ * deltaZ);
    length = (float)sqrt(length);
    int32_t stepsV = (int32_t)(length / 30.0 + 1.0);

    for (int32_t i = 0; i < stepsU; i++) {
        float u0 = (float)((double)i / (float)stepsU);
        float u1 = (float)((double)(i + 1) / (float)stepsU);
        for (int32_t j = 0; j < stepsV; j++) {
            float v0 = (float)((double)j / (float)stepsV);
            float v1 = (float)((double)(j + 1) / (float)stepsV);
            CornerWeights w00 = WeightsAt(u0, v0);
            CornerWeights w10 = WeightsAt(u1, v0);
            CornerWeights w01 = WeightsAt(u0, v1);
            CornerWeights w11 = WeightsAt(u1, v1);
            CFogPatch_t_AddQuad_005E6870(
                Blend(w00, ax, bx, cx, dx), Blend(w00, ay, by, cy, dy), Blend(w00, az, bz, cz, dz),
                Blend(w10, ax, bx, cx, dx), Blend(w10, ay, by, cy, dy), Blend(w10, az, bz, cz, dz),
                Blend(w01, ax, bx, cx, dx), Blend(w01, ay, by, cy, dy), Blend(w01, az, bz, cz, dz),
                Blend(w11, ax, bx, cx, dx), Blend(w11, ay, by, cy, dy), Blend(w11, az, bz, cz, dz), a13);
        }
    }
}

// Draws the lit fog around a light: turning sprites on every other point of a grid of one
// metre, 1.15 above the light's ground. They fade towards the edge of the light's radius, far
// from the camera and close in front of it.
// @fn 0x005E8EA0 void(s0,s1,s2,s3:b,s4,s5,s6)
extern "C" void CCoronas_t_RenderFogGrid_005E8EA0(const CoronaData* corona, float rotation, const Camera_t* camera,
    bool dim, float radius, float viewDistance, float intensity)
{
    const Vec4* cameraPosition = (const Vec4*)((const Frame_t*)g_Camera_00789488->frame)->local.m[3];
    double toLightZ = (double)corona->position.z - cameraPosition->z;
    double toLightX = (double)corona->position.x - cameraPosition->x;
    double reach = (double)radius + viewDistance;
    if (toLightX * toLightX + toLightZ * toLightZ > reach * reach) {
        return;
    }

    float strength = dim ? 0.15f : 0.3f;
    strength = strength * intensity;

    int32_t maxX = (int16_t)(int32_t)((double)corona->position.x + radius) + 1;
    int32_t minZ = (int16_t)(int32_t)((double)corona->position.z - radius);
    int32_t maxZ = (int16_t)(int32_t)((double)corona->position.z + radius) + 1;
    int32_t minX = (int16_t)(int32_t)((double)corona->position.x - radius);

    for (int32_t cellX = minX; cellX <= maxX; cellX++) {
        for (int32_t cellZ = minZ; cellZ <= maxZ; cellZ++) {
            int32_t cell = (cellX ^ cellZ) & 0xF;
            if ((cell & 1) == 0) {
                continue;
            }
            int32_t pattern = cell >> 1;

            float x = (float)cellX;
            float z = (float)cellZ;
            double lightX = (double)x - corona->position.x;
            double lightZ = (double)z - corona->position.z;
            float distance = (float)(lightX * lightX + lightZ * lightZ);
            if (!(distance < (double)radius * radius)) {
                continue;
            }
            double viewX = (double)x - cameraPosition->x;
            double viewZ = (double)z - cameraPosition->z;
            float cameraDistance = (float)(viewX * viewX + viewZ * viewZ);
            if (!(cameraDistance < (double)viewDistance * viewDistance)) {
                continue;
            }
            distance = (float)sqrt(distance);
            cameraDistance = (float)sqrt(cameraDistance);

            // Fades out over the second half of the view distance.
            double halfDistance = viewDistance * 0.5;
            float alpha;
            if (cameraDistance < halfDistance) {
                alpha = 1.0f;
            } else {
                alpha = (float)(1.0 - (cameraDistance - halfDistance) / halfDistance);
            }
            double edge = (double)distance / radius;
            alpha = (float)((1.0 - edge * edge) * (strength * (double)0.5882353f) * alpha);

            Vec4 point;
            point.x = x;
            point.y = (float)(corona->groundY + (double)1.15f);
            point.z = z;
            point.w = 0.0f;
            float screenX = 0.0f;
            float screenY = 0.0f;
            Matrix screenMatrix = {};
            screenMatrix.m[3][3] = 1.0f;
            Vec3_TransformBy_00580410(&point, &point, GetScreenMatrix_004E2940(g_Camera_00789488, &screenMatrix));
            float depth = point.z;
            if (!(depth > 1.0f)) {
                continue;
            }
            if (depth < 2.0f) {
                alpha = (float)((1.0 - (2.0 - depth)) * alpha);
            }

            screenX = point.x / depth;
            screenY = point.y / depth;
            float size = (float)((double)1.6f / depth);
            const float* scale = &g_FogSpriteScales_006D7D80[pattern];
            float angle;  // neighbours turn in opposite directions
            if ((pattern & 1) != 0) {
                angle = (float)(rotation / 3.0 * *scale);
            } else {
                angle = (float)(-rotation / 3.0 * *scale);
            }
            CIm_t_SetRotation_00608960(angle);
            CIm_t_SetDepthFromDistance_00608970(point.z, camera);

            float width = size * *scale;
            float height = size * *scale;
            AdjustRectForAspect_0053F5F0(&screenX, &screenY, &width, &height, false, false);
            CIm_t_DrawSprite_0042041B((float)(screenX - width * 0.5), (float)(screenY - height * 0.5), width, height,
                (int32_t)((double)alpha * corona->red), (int32_t)((double)alpha * corona->green),
                (int32_t)((double)alpha * corona->blue), 255, g_FogTexture_0075BF78, false, 0, 0);
            g_ImDepth2D_0079D0EC = 0.0f;
        }
    }
}

// Works out the size, place and intensity of a corona's sprite from its distance, and returns
// whether nothing stands between it and the camera.
// @fn 0x005E93B0 al(s0,s1)
extern "C" bool CCoronas_t_ComputeSpriteSize_005E93B0(Camera_t* camera, CoronaData* corona)
{
    CoronaView* view = corona->view;
    view->projected.x = view->position.x / view->position.z;
    view->projected.y = view->position.y / view->position.z;

    // Nearer than 5 metres the sprite no longer grows.
    float distance = view->distance;
    if (distance < 5.0f) {
        distance = 5.0f;
    }
    view->width = corona->width / distance;
    view->width = (float)((g_FogAmount_00796258 + 1.0) * view->width);
    if (corona->minWidth > view->width) {
        view->width = corona->minWidth;
    }
    view->height = corona->height / distance;
    view->height = (float)((g_FogAmount_00796258 + 1.0) * view->height);
    if (corona->minHeight > view->height) {
        view->height = corona->minHeight;
    }

    view->intensity = (float)((double)corona->maxIntensity * view->distance / corona->farDistance);
    view->intensity = corona->maxIntensity - view->intensity;
    if (g_Paused_0078949C == 0) {
        // Flickers by up to 15 percent.
        int32_t random = (uint8_t)Random_00401000();
        view->intensity = (float)((random * (double)0.0005859375232830644f + (double)0.85f) * view->intensity);
    }
    view->intensity = (float)((1.0 - g_FogAmount_00796258 * 0.5) * view->intensity);
    if (corona->minIntensity > view->intensity) {
        view->intensity = corona->minIntensity;
    }

    view->x = (float)(view->projected.x - view->width * 0.5);
    view->y = (float)(view->projected.y - view->height * 0.5);

    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    Frame_t* frame = (Frame_t*)camera->frame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    AT(Vec4, &line, 0x0) = *(const Vec4*)frame->world.m[3];  // Start
    AT(Vec4, &line, 0x10) = corona->position;  // End
    ColLine_t_UpdateDirection_00414CD0(&line);
    corona->isVisible = ColLine_t_IsSightBlocked_004D62E0(&line, 0x10400600, 1, 1) == 0;
    return corona->isVisible != 0;
}

static void ClearVector(float* v)
{
    for (int32_t i = 0; i < 4; i++) {
        v[i] = 0.0f;
    }
}

static void CopyVector(float* out, const float* v)
{
    for (int32_t i = 0; i < 4; i++) {
        out[i] = v[i];
    }
}

// Makes an effect with the settings of another one, the template. It has no particles yet.
// The type, the creation timer and the vertices are left as they are in memory.
// @fn 0x005EB1A0 eax(ecx,s0)
extern "C" CParticleEffect* CParticleEffect_CParticleEffect_005EB1A0(CParticleEffect* self, const CParticleEffect* other)
{
    self->vtable = (void**)vt_CSpecialEffect_0066C944;
    String_t_String_t_005FDA60(&self->name);
    self->vtable = (void**)vt_CParticleEffect_0066CA38;
    ClearVector(self->direction);
    ClearVector(self->position);
    ClearVector(self->dimensions);
    ClearVector(self->expansion);
    ClearVector(self->rotation);
    ClearVector(self->motion);
    self->elapsed = 0.0f;
    self->particles = nullptr;
    self->nextParticle = 0;

    String_t_AssignString_005FDD40(&self->name, &other->name);
    self->numParticles = other->numParticles;
    self->texture = other->texture;
    self->minCreationDelay = other->minCreationDelay;
    self->maxCreationDelay = other->maxCreationDelay;
    self->duration = other->duration;
    self->minTime = other->minTime;
    self->maxTime = other->maxTime;
    self->width = other->width;
    self->height = other->height;
    self->speed = other->speed;
    CopyVector(self->direction, other->direction);
    CopyVector(self->position, other->position);
    self->parentMatrix = other->parentMatrix;
    CopyVector(self->dimensions, other->dimensions);
    self->radius = other->radius;
    CopyVector(self->expansion, other->expansion);
    CopyVector(self->rotation, other->rotation);
    memcpy(self->startColour, other->startColour, sizeof(self->startColour));
    memcpy(self->endColour, other->endColour, sizeof(self->endColour));
    self->fadeDelay = other->fadeDelay;
    CopyVector(self->motion, other->motion);
    self->resistance = other->resistance;
    self->loop = other->loop;
    self->deadParticles = 0;
    self->stopping = other->stopping;
    memcpy(&AT(uint8_t, self, 0xC0), &AT(uint8_t, other, 0xC0), 0x20);
    self->pauseCycle = other->pauseCycle;
    self->pauseLength = other->pauseLength;
    self->pauseStart = other->pauseStart;
    self->pauseEnd = other->pauseEnd;
    self->aliveState = other->aliveState;
    self->velocityMethod = other->velocityMethod;
    self->positionMethod = other->positionMethod;
    self->timeMethod = other->timeMethod;
    self->creationDelayMethod = other->creationDelayMethod;
    self->srcBlend = other->srcBlend;
    self->destBlend = other->destBlend;
    return self;
}

static void InitQuadVertex(FxVertex* vertex, float u, float v)
{
    vertex->u = u;
    vertex->v = v;
    vertex->red = 255;
    vertex->green = 255;
    vertex->blue = 255;
    vertex->alpha = 255;
}

// Makes the particles (as many as there is memory for) and a white quad for each. Frees the
// particles it had, but not the old vertices.
// @fn 0x005EC080 void(ecx,s0)
extern "C" void CParticleEffect_AllocateParticles_005EC080(CParticleEffect* self, uint32_t count)
{
    if (self->particles != nullptr) {
        for (uint32_t i = 0; i < self->numParticles; i++) {
            Particle_t* particle = ((Particle_t**)self->particles)[i];
            if (particle != nullptr) {
                Mem_Free_00580EF0(particle);
            }
        }
        Mem_Free_00580EF0(self->particles);
    }

    self->particles = Mem_Alloc_00580ED0(ArrayBytes(count, sizeof(Particle_t*)));
    for (uint32_t i = 0; i < count; i++) {
        Particle_t* particle = (Particle_t*)Mem_Alloc_00580ED0(sizeof(Particle_t));
        if (particle != nullptr) {
            ClearVector(particle->velocity);
            ClearVector(particle->position);
        }
        ((Particle_t**)self->particles)[i] = particle;
        if (((Particle_t**)self->particles)[i] == nullptr) {
            count = i;
            break;
        }

        CallThis<void>(VFUNC(self, 0x1C), self, i);  // sets the particle up
        if (self->duration == -1.0f) {
            // Endless effects start with all particles dead and far away.
            particle = ((Particle_t**)self->particles)[i];
            particle->timeLeft = -1.0f;
            particle->state = kParticleDead;
            particle->position[0] = 10000.0f;
            particle->position[1] = 10000.0f;
            particle->position[2] = 10000.0f;
            particle->position[3] = 0.0f;
        }
        self->deadParticles = (int32_t)self->numParticles;
    }

    self->numParticles = count;
    FxVertex* vertices = (FxVertex*)Mem_Alloc_00580ED0(ArrayBytes(count * kVerticesPerParticle, sizeof(FxVertex)));
    self->vertices = vertices;
    for (uint32_t i = 0; i < self->numParticles; i++) {
        FxVertex* quad = &vertices[i * kVerticesPerParticle];
        InitQuadVertex(&quad[0], 0.0f, 0.0f);
        InitQuadVertex(&quad[1], 0.0f, 1.0f);
        InitQuadVertex(&quad[2], 1.0f, 1.0f);
        InitQuadVertex(&quad[3], 1.0f, 0.0f);
    }
}

// Moves the light and the fx of a flare along with it, puts them out when their time is over,
// and tells the rest of the game how brightly the flare lights the camera.
// @fn 0x005ECE90 void(ecx)
extern "C" void CDebris_t_UpdateAttached_005ECE90(CDebris_t* self)
{
    if (self->light == nullptr) {
        return;
    }

    const Vec4* lightOffset = &AT(const Vec4, self, 0x8C);
    float* lightAge = &AT(float, self, 0x7C);
    float* lightIntensity = &AT(float, self, 0x9C);

    Vec4 position = *(const Vec4*)((const Clump_t*)self->clump)->rootFrame->local.m[3];
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, lightOffset, 1.0f);
    Vec4 lightPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&lightPosition, &position, &offset);
    if (position.y < -150.0f) {  // fell out of the world
        CDebris_t_DestroyLight_005ECA60(self);
        CDebris_t_KillFx_005ECC10(self);
        return;
    }

    *(Vec4*)((Clump_t*)((CEntityLight*)self->light)->clump)->rootFrame->local.m[3] = lightPosition;
    Frame_t_MarkDirty_005C0820(((Clump_t*)((CEntityLight*)self->light)->clump)->rootFrame);

    FxSystem_t* fx = (FxSystem_t*)self->fxSystem;
    if (fx != nullptr) {
        if (fx->killStatus == kFxDead) {
            self->fxSystem = nullptr;
        } else {
            FxSystem_t_SetOffsetPos_0057C980(fx, &position);
        }
    }

    if (self->lightTime < *lightAge) {
        CEntityLight* light = (CEntityLight*)self->light;
        if (light->isOn) {
            CEntityLight_TurnOff_0052D490(light);
            if (self->fxSystem != nullptr) {
                FxSystem_t_Kill_0057D780((FxSystem_t*)self->fxSystem);
                self->fxSystem = nullptr;
            }
        }
        if ((double)self->lightFadeTime + self->lightTime < *lightAge) {
            CDebris_t_DestroyLight_005ECA60(self);
            CDebris_t_KillFx_005ECC10(self);
            return;
        }
    }

    const CEntityLight* light = (const CEntityLight*)self->light;
    const float* colour = ((const Light_t*)light->light)->colour;
    float brightness = (float)(((double)colour[1] + colour[0] + colour[2]) / 3.0);
    if (!light->isOn) {
        brightness = 0.0f;
    }

    // It counts up to 15 metres from the camera.
    Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCamera, ((const Frame_t*)g_Camera_00789488->frame)->local.m[3], &position);
    *lightIntensity = (float)((1.0 - Vec3_Length_0060DA40(&toCamera) / 15.0) * brightness * 0.5);
    if (*lightIntensity > 0.0f) {
        GetLightChangeState_004031D8()->flag = true;
        float value = *lightIntensity;
        GetLightChangeState_004031D8()->value = value;
        if (*lightIntensity > 0.4f) {
            TriggerEntityEvent_005DFCC0((CEntity*)g_Player_00789490, kEvent_FlareLight);
        }
    }

    float frameTime = g_FrameTime_006ECE68;
    if (!(frameTime > 0.0f)) {
        frameTime = 0.0001f;
    }
    *lightAge = *lightAge + frameTime;
}
