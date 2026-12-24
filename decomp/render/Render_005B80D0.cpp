// Setting up the camera for a scene, and the character shadows: choosing the lights that throw a
// ped's shadow, and drawing the triangles that receive one.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/ShadowFader_t.h"
#include "mh2/classes/ShadowVolume_t.h"

enum {
    kNumFrustumPlanes = 6,
    kMaxShadowVolumes = 10,
    kNumFaders = 10,
    kLightFadeTime = 500,  // ms
};

enum : int32_t { kState_DepthBias = 32 };  // a float, passed as its bits
enum : int32_t { kShader_ShadowRender = 11, kShader_None = 14 };
enum : int32_t { kBoneHeadAlternative = 0x415 };
enum : uint32_t {
    kClass_Ped = 0x7,
    kClass_Player = 0x20F,
    kEntityFlag_Removed = 0x2,
    kSightMask_Light = 0x10400610,
    kSightMask_Floor = 0x8007210,
};

struct ShadowVertex {
    float u, v;
    uint32_t colour;  // 0xAARRGGBB
    float x, y, z;
};
MH2_SIZE(ShadowVertex, 0x18);

extern "C" {
extern Camera_t* g_CurrentCamera_0077D6A0;
extern Vec4 g_CameraVector_0077D770;  // minus the camera's position
extern float g_ScreenScaleY_0077D780;
extern float g_ScreenScaleX_0077D784;
extern Vec4 g_FrustumPlanes_0077E718[kNumFrustumPlanes];
extern float g_ScreenOffsetY_0077E7F8;
extern float g_ScreenOffsetX_0077E7FC;
extern Matrix g_ViewMatrix_0077E800;
extern uint32_t g_ViewMatrixInit_0077E840;
extern float g_ViewUnitsPerPixel_006D2B00;
extern int32_t g_ScreenWidth_0079BF3C;

extern Camera_t* g_Camera_00789488;
extern float g_ShadowFadeStartASq_006D31DC;   // squared camera distances for the shadow from above
extern float g_ShadowFadeEndASq_0078820C;
extern float g_ShadowFadeStartBSq_006D31E4;   // and for the shadows thrown by lights
extern float g_ShadowFadeEndBSq_00788210;
extern float g_LightShadowWeight_006D31EC;    // how much the light shadows weaken the one from above
extern float g_LightRangeScale_006D31F0;
extern float g_LastDropShadowStrength_00788214;

void Sub_00636D60();

// @abi 0x00606C40 eax()
word_t CVideo_t_IsInScene_00606C40();
// @abi 0x00606C50 void()
void Sub_00606C50();
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0060CBC0 void(s0)
void SetProjectionMatrix_0060CBC0(const Matrix* projection);
// @abi 0x0060CB30 void(s0)
void SetViewMatrix_0060CB30(const Matrix* view);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060D890 void(s0,s1,s2)
void Vec4_Scale_0060D890(Vec4* out, const Vec4* a, float scale);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);

// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3,
                                      float z3, float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1, int32_t r2, int32_t g2,
                                      int32_t b2, int32_t a2, int32_t r3, int32_t g3, int32_t b3, int32_t a3);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D560 eax(ecx,s0)
Shader* ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t* self, int32_t index);

// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005D1110 void(ecx,s0,s1)
void ShadowFader_t_Start_005D1110(ShadowFader_t* self, void* light, word_t duration);
// @abi 0x005D1130 void(ecx)
void ShadowFader_t_FadeIn_005D1130(ShadowFader_t* self);
// @abi 0x005D1150 void(ecx)
void ShadowFader_t_FadeOut_005D1150(ShadowFader_t* self);
// @abi 0x005D1170 void(ecx)
void ShadowFader_t_Reset_005D1170(ShadowFader_t* self);
// @abi 0x005BE410 void(s0)
void ShadowVolume_t_ApplyFade_005BE410(ShadowVolume_t* volume);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
}

static Vec4* Row(Matrix* matrix, int32_t row)
{
    return (Vec4*)matrix->m[row];
}

static word_t FloatBits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static float Clamp01(float value)
{
    float atLeastZero = value < 0.0f ? 0.0f : value;
    return atLeastZero > 1.0f ? 1.0f : atLeastZero;
}

// Makes a camera the current one: builds its view and projection matrices from its frame, hands
// them to the renderer and works out the six planes of the view frustum. Returns the camera.
// @fn 0x005B80D0 eax(ecx,s0)
extern "C" Camera_t* Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t /*unused*/)
{
    if (!(uint8_t)CVideo_t_IsInScene_00606C40()) {
        Sub_00606C50();
    }

    Frame_t* frame = (Frame_t*)self->frame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }

    // The renderer's camera looks the other way along z, with x mirrored to match.
    Matrix world;
    Matrix_t_operatorAssign_004ADEE0(&world, &frame->world);
    Vec4 negated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&negated, Row(&world, 2));
    *Row(&world, 2) = negated;
    negated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&negated, Row(&world, 0));
    *Row(&world, 0) = negated;
    Matrix_Invert_0057F450(&self->viewMatrix, &world, false);

    if (!(g_ViewMatrixInit_0077E840 & 1)) {
        g_ViewMatrixInit_0077E840 |= 1;
        memset(&g_ViewMatrix_0077E800, 0, sizeof(Matrix));
        g_ViewMatrix_0077E800.m[3][3] = 1.0f;
        atexit(Sub_00636D60);
    }
    Matrix_t_operatorAssign_004ADEE0(&g_ViewMatrix_0077E800, &self->viewMatrix);

    float nearClip = self->nearClip;
    float farClip = self->farClip;

    // The camera itself keeps only the rotation; the position goes to a global.
    negated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&negated, Row(&world, 3));
    g_CameraVector_0077D770 = negated;
    *Row(&world, 3) = {0.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Invert_0057F450(&self->viewMatrix, &world, false);

    g_ViewUnitsPerPixel_006D2B00 = (float)((double)self->viewWindow.x / g_ScreenWidth_0079BF3C);

    float inverseDepth = (float)(1.0 / ((double)farClip - nearClip));
    float depthScale = (float)(((double)farClip + nearClip) * inverseDepth);
    Matrix projection;
    memset(&projection, 0, sizeof(projection));
    projection.m[0][0] = (float)(1.0 / self->viewWindow.x);
    projection.m[1][1] = (float)(1.0 / self->viewWindow.y);
    projection.m[2][2] = -depthScale;
    projection.m[2][3] = -1.0f;
    projection.m[3][2] = (float)((double)farClip * -2.0 * nearClip * inverseDepth);
    Matrix_Assign_0057E6F0(&AT(Matrix, self, 0x40), &projection);

    g_ScreenScaleX_0077D784 = self->viewWindow.x + self->viewWindow.x;
    g_ScreenOffsetX_0077E7FC = -self->viewWindow.x;
    g_ScreenScaleY_0077D780 = self->viewWindow.y * -2.0f;
    g_ScreenOffsetY_0077E7F8 = self->viewWindow.y;

    SetProjectionMatrix_0060CBC0(&projection);
    SetViewMatrix_0060CB30(&g_ViewMatrix_0077E800);

    Matrix viewProjection;
    memset(&viewProjection, 0, sizeof(viewProjection));
    viewProjection.m[3][3] = 1.0f;
    Matrix_Multiply_00403418(&viewProjection, &g_ViewMatrix_0077E800, &projection);

    // Each plane is the matrix's last column plus or minus another column.
    float* planes[kNumFrustumPlanes];
    for (int32_t i = 0; i < kNumFrustumPlanes; i++) {
        planes[i] = &g_FrustumPlanes_0077E718[i].x;
    }
    for (int32_t i = 0; i < 4; i++) {
        const float* row = viewProjection.m[i];
        planes[0][i] = row[3] + row[0];
        planes[1][i] = row[3] - row[0];
        planes[2][i] = row[3] - row[1];
        planes[3][i] = row[3] + row[1];
        planes[4][i] = row[2];
        planes[5][i] = row[3] - row[2];
    }
    for (int32_t i = 0; i < kNumFrustumPlanes; i++) {
        Vec4* plane = &g_FrustumPlanes_0077E718[i];
        float scale = (float)(1.0 / Vec3_Length_0060DA40(plane));
        Vec4_Scale_0060D890(plane, plane, scale);
    }

    // The camera's own copy has the distance with the opposite sign.
    Vec4* clipPlanes = &AT(Vec4, self, 0x80);
    for (int32_t i = 0; i < kNumFrustumPlanes; i++) {
        clipPlanes[i].x = g_FrustumPlanes_0077E718[i].x;
        clipPlanes[i].y = g_FrustumPlanes_0077E718[i].y;
        clipPlanes[i].z = g_FrustumPlanes_0077E718[i].z;
        clipPlanes[i].w = -g_FrustumPlanes_0077E718[i].w;
    }

    g_CurrentCamera_0077D6A0 = self;
    return self;
}

static void DrawShadowTriangle(const ShadowVertex* a, const ShadowVertex* b, const ShadowVertex* c, int32_t alphaA,
                               int32_t alphaB, int32_t alphaC)
{
    CIm_t_DrawTriangle3D_00608F20(a->x, a->y, a->z, b->x, b->y, b->z, c->x, c->y, c->z,
                                  a->u, a->v, b->u, b->v, c->u, c->v,
                                  (a->colour >> 16) & 0xFF, (a->colour >> 8) & 0xFF, a->colour & 0xFF, alphaA,
                                  (b->colour >> 16) & 0xFF, (b->colour >> 8) & 0xFF, b->colour & 0xFF, alphaB,
                                  (c->colour >> 16) & 0xFF, (c->colour >> 8) & 0xFF, c->colour & 0xFF, alphaC);
}

// Cuts off the part of a triangle that lies in front of the caster, and fades the vertices that
// stay. `behind` holds each corner's distance behind the caster. Returns the number of vertices.
static int32_t ClipShadowTriangle(ShadowVertex* out, const ShadowVertex* triangle, const float* behind)
{
    int32_t count = 0;
    for (int32_t i = 0; i < 3; i++) {
        int32_t previous = (i + 2) % 3;
        const ShadowVertex* from = &triangle[previous];
        const ShadowVertex* to = &triangle[i];

        if ((behind[previous] > 0.0f) != (behind[i] > 0.0f)) {
            float t = (float)(behind[previous] / ((double)behind[previous] - behind[i]));
            float s = (float)(1.0 - t);
            ShadowVertex* vertex = &out[count++];
            vertex->x = (float)((double)to->x * t + (double)from->x * s);
            vertex->y = (float)((double)to->y * t + (double)from->y * s);
            vertex->z = (float)((double)to->z * t + (double)from->z * s);
            vertex->u = (float)((double)to->u * t + (double)from->u * s);
            vertex->v = (float)((double)to->v * t + (double)from->v * s);
            vertex->colour = to->colour;
        }
        if (behind[i] > 0.0f) {
            ShadowVertex* vertex = &out[count++];
            *vertex = *to;
            float strength = Clamp01((float)(3.0 - behind[i]));
            uint32_t scale = (uint32_t)(int32_t)(float)(strength * 256.0);
            uint32_t alpha = ((vertex->colour >> 24) * scale) >> 8;
            vertex->colour = (vertex->colour & 0xFFFFFF) | (alpha << 24);
        }
    }
    return count;
}

// Draws the triangles that receive the shadow. The shadow of a light only falls behind the caster
// and fades out between two and three metres from it.
// @fn 0x005BD410 void(ecx,s0)
extern "C" void ShadowVolume_t_RenderTriangles_005BD410(ShadowVolume_t* self, void* texture)
{
    if (self->vertices == nullptr || self->triangleCount == 0) {
        return;
    }

    // The plane through the caster that faces away from the light; w is its distance.
    bool hasLight = self->light != nullptr;
    Vec4 plane = {0.0f, 0.0f, 0.0f, 0.0f};
    if (hasLight) {
        CEntity* caster = (CEntity*)self->entity;
        bool found = false;  // the original does not clear it and ignores the answer
        Vec4 position = *CallThis<const Vec4*>(VFUNC(caster, 0x74), caster, &found, (int32_t)1);
        caster = (CEntity*)self->entity;
        if (!(caster->boundCentre.y < position.y)) {
            position.y = caster->boundCentre.y;
        }
        Vec4 fromLight = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromLight, &position, ((CEntityLight*)self->light)->position);
        plane = fromLight;
        Vec3Normalise_0041A840(&plane);
        plane.w = Vec3_Dot_0060D8E0(&plane, &position);
    }

    SetRenderState_0060BFC0(kState_DepthBias, FloatBits(15.0f));
    CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);

    for (int32_t i = 0; i < self->triangleCount; i++) {
        const ShadowVertex* triangle = (const ShadowVertex*)self->vertices + i * 3;

        float behind[3] = {0.0f, 0.0f, 0.0f};
        if (hasLight) {
            for (int32_t corner = 0; corner < 3; corner++) {
                const ShadowVertex* vertex = &triangle[corner];
                behind[corner] = (float)((double)vertex->y * plane.y + (double)vertex->x * plane.x
                                         + (double)vertex->z * plane.z - plane.w);
            }
            if (!(behind[0] > 0.0f && behind[1] > 0.0f && behind[2] > 0.0f)) {
                ShadowVertex polygon[4];
                int32_t count = ClipShadowTriangle(polygon, triangle, behind);
                for (int32_t k = 2; k < count; k++) {
                    DrawShadowTriangle(&polygon[0], &polygon[k - 1], &polygon[k], polygon[0].colour >> 24,
                                       polygon[k - 1].colour >> 24, polygon[k].colour >> 24);
                }
                continue;
            }
        }

        int32_t alpha[3];
        for (int32_t corner = 0; corner < 3; corner++) {
            alpha[corner] = triangle[corner].colour >> 24;
            if (hasLight) {
                float strength = Clamp01((float)(3.0 - behind[corner]));
                alpha[corner] = ((int32_t)(float)(strength * 256.0) * alpha[corner]) >> 8;
            }
        }
        DrawShadowTriangle(&triangle[0], &triangle[1], &triangle[2], alpha[0], alpha[1], alpha[2]);
    }

    ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t_GetInstance_0060D7D0(), kShader_ShadowRender);
    CIm_t_Flush3D_00608AD0();
    ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t_GetInstance_0060D7D0(), kShader_None);
    SetRenderState_0060BFC0(kState_DepthBias, FloatBits(0.0f));
}

static ShadowFader_t* FindFader(EntityShadowManager* self, const void* light)
{
    for (int32_t i = 0; i < kNumFaders; i++) {
        if (self->faders[i].light == light) {
            return &self->faders[i];
        }
    }
    return nullptr;
}

// The manager's "player lights" are the lights that do not reach the player.
static void AddUnlitLight(EntityShadowManager* self, void* light)
{
    self->playerLights[self->numPlayerLights] = light;
    self->numPlayerLights++;
}

static bool WasUnlitLight(const EntityShadowManager* self, const void* light)
{
    for (int32_t i = 0; i < self->numPrevPlayerLights; i++) {
        if (self->prevPlayerLights[i] == light) {
            return true;
        }
    }
    return false;
}

// Fades the player's shadow in or out when a light starts or stops reaching him. Returns whether
// the shadow is still to be drawn; `fader` keeps its value when there is no fader for the light.
static bool UpdatePlayerFader(EntityShadowManager* self, void* light, bool lit, ShadowFader_t** fader)
{
    if (!lit) {
        AddUnlitLight(self, light);
    }
    bool wasLit = !WasUnlitLight(self, light);
    if (lit != wasLit) {
        ShadowFader_t* unused = FindFader(self, nullptr);
        if (unused != nullptr) {
            *fader = unused;
            if (!unused->isRunning) {
                ShadowFader_t_Start_005D1110(unused, light, kLightFadeTime);
            }
            if (lit) {
                ShadowFader_t_FadeIn_005D1130(unused);
            } else {
                ShadowFader_t_FadeOut_005D1150(unused);
            }
        }
        return true;
    }

    ShadowFader_t* current = FindFader(self, light);
    if (current != nullptr) {
        *fader = current;
        if (!current->isFinished && !current->isFadeIn) {
            return true;  // still fading out
        }
    }
    return lit;
}

static uint8_t ToAlpha(double value)
{
    return (uint8_t)(int32_t)value;
}

// Weakens a shadow between two squared distances from the camera.
static uint8_t FadeWithDistance(uint8_t alpha, float distanceSq, float startSq, float endSq, double fullAlpha)
{
    if (!(startSq < distanceSq)) {
        return alpha;
    }
    if (endSq <= distanceSq) {
        return 0;
    }
    float left = (float)((double)endSq - distanceSq);
    float range = (float)((double)endSq - startSq);
    uint8_t faded = ToAlpha(left * fullAlpha / range);
    return alpha > faded ? faded : alpha;
}

// Fills the free shadow volumes for one ped: one for each light that reaches it, and one straight
// from above that is weaker the more light shadows there are. Returns false when nothing more can
// be added, or the player is in a state without a shadow.
// @fn 0x005BE6E0 al(ecx,s0)
extern "C" bool EntityShadowManager_AddCaster_005BE6E0(EntityShadowManager* self, CPed* ped)
{
    uint8_t& numReservedShadows = AT(uint8_t, self, 0x548);  // one for each caster still to come
    uint8_t& numFreeShadows = AT(uint8_t, self, 0x549);      // the rest of the ten
    bool isPlayer = ped->classFlags == kClass_Player;

    if (isPlayer) {
        if (ped->pedState == 5 || IsCrawlingAfterDive_00515260(ped)) {
            return false;
        }
        for (int32_t i = 0; i < self->numPlayerLights; i++) {
            self->prevPlayerLights[i] = self->playerLights[i];
        }
        self->numPrevPlayerLights = self->numPlayerLights;
        self->numPlayerLights = 0;
    }

    ShadowVolume_t* volume = &self->volumes[self->numVolumes];

    // Eight shadows shared between up to four casters, at most two each and three for the player.
    uint8_t sharers = self->numCasters > 4 ? 4 : (uint8_t)self->numCasters;
    uint8_t maxLightShadows = (uint8_t)(8 / sharers);
    int32_t limit = isPlayer ? 3 : 2;
    if (maxLightShadows > limit) {
        maxLightShadows = (uint8_t)limit;
    }

    if (self->numVolumes >= kMaxShadowVolumes) {
        return true;
    }

    Vec4 position = *Row(&((Clump_t*)ped->clump)->rootFrame->local, 3);
    const Vec4* cameraPosition = Row(&((Frame_t*)g_Camera_00789488->frame)->local, 3);
    bool cameraIsBelow = cameraPosition->y < position.y;
    Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCamera, cameraPosition, &position);
    float cameraDistanceSq = Vec3_LengthSquared_0060DA30(&toCamera);

    bool isFalling = false;  // (?) body states 0x13 to 0x15
    if ((ped->classFlags & kClass_Ped) == kClass_Ped) {
        int32_t bodyState = ped->m_pBodyAnim->currentState;
        isFalling = bodyState >= 0x13 && bodyState <= 0x15;
    }

    float totalAlpha = 0.0f;
    int32_t numLightShadows = 0;
    bool hasLightShadow = false;

    for (int32_t i = 0; i < self->numLights; i++) {
        CEntityLight* light = (CEntityLight*)self->lights[i];
        if (light->flags & kEntityFlag_Removed) {
            continue;
        }
        if (numFreeShadows == 0) {
            break;
        }

        Vec4 toLight = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toLight, light->position, &position);
        float lightHeight = (float)(toLight.y - 1.5);
        ShadowFader_t* fader = nullptr;

        const Light_t* source = (const Light_t*)light->light;
        float rangeSq = self->maxLightDistanceSq;
        if (light->isRealLight) {
            float range = source != nullptr ? source->radius : 0.0f;
            range = range * g_LightRangeScale_006D31F0;
            rangeSq = range * range;
        }
        if (!(rangeSq < 400.0f)) {
            rangeSq = 400.0f;
        }
        float lightDistanceSq = Vec3_LengthSquared_0060DA30(&toLight);

        bool canCast = false;
        if (lightHeight >= 0.0f) {
            canCast = !cameraIsBelow
                      && (light->hasSearchlightCone || g_ShadowFadeEndBSq_00788210 > cameraDistanceSq)
                      && rangeSq >= lightDistanceSq;
        } else if (isFalling) {
            hasLightShadow = true;
        }

        if (isPlayer) {
            ShadowFader_t* current = FindFader(self, light);
            if (current != nullptr) {
                fader = current;
                if (current->isFinished) {
                    if (!current->isFadeIn) {
                        canCast = false;
                    }
                    ShadowFader_t_Reset_005D1170(current);
                }
            }
            if (!canCast) {
                AddUnlitLight(self, light);
            }
        }
        if (!canCast) {
            continue;
        }

        // Does the light see the ped's upper body?
        Vec4 target = position;
        target.y = (float)(position.y + (double)1.7f);
        ColLine_t line;
        ColLine_t_ColLine_t_00414A60(&line);
        *(Vec4*)&line.Start = *(const Vec4*)light->position;
        *(Vec4*)&line.End = target;
        ColLine_t_UpdateDirection_00414CD0(&line);
        bool lit = ColLine_t_IsSightBlocked_004D62E0(&line, kSightMask_Light, 1, 1) == 0;
        if (isPlayer) {
            lit = UpdatePlayerFader(self, light, lit, &fader);
        }
        if (!lit) {
            continue;
        }

        Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, kBoneHeadAlternative);
        Vec4 head = *(const Vec4*)&ped->boundCentre;
        if (bone != nullptr) {
            if (bone->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(bone);
            }
            head = *Row(&bone->world, 3);
        }
        Vec4 headToLight = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&headToLight, light->position, &head);
        float headDistanceSq = Vec3_LengthSquared_0060DA30(&headToLight);

        source = (const Light_t*)light->light;
        const float* colour = source != nullptr ? source->colour : nullptr;  // the original reads it unchecked
        float brightness = (float)(((double)colour[1] + colour[0] + colour[2]) / 3.0);

        float& volumeLightDistanceSq = AT(float, volume, 0xC);
        float& volumeBrightness = AT(float, volume, 0x10);
        volume->isDirty =
            !(volume->entity == ped && volume->light == light && volumeBrightness == brightness);
        volumeLightDistanceSq = headDistanceSq;
        volume->light = light;
        volume->entity = ped;
        volumeBrightness = brightness;
        volume->isFromAbove = false;

        if (light->hasSearchlightCone) {
            volume->alpha = ToAlpha((1.0 - lightDistanceSq * 0.000625) * 96.0 * brightness);
        } else {
            volume->alpha = ToAlpha((1.0 - 1.0 / rangeSq * lightDistanceSq) * 96.0 * brightness);
        }
        if (lightHeight < 1.0f) {
            volume->alpha = ToAlpha((double)volume->alpha * lightHeight);
        }
        if (isPlayer && fader != nullptr && fader->isRunning) {
            double strength = fader->isFadeIn ? (double)fader->progress : 1.0 - fader->progress;
            volume->isDirty = true;
            volume->alpha = ToAlpha(volume->alpha * strength);
        }
        ShadowVolume_t_ApplyFade_005BE410(volume);

        float totalBefore = totalAlpha;
        totalAlpha = (float)((double)totalAlpha + volume->alpha);
        volume->alpha = FadeWithDistance(volume->alpha, cameraDistanceSq, g_ShadowFadeStartBSq_006D31E4,
                                         g_ShadowFadeEndBSq_00788210, 96.0);

        // A light that is off leaves no shadow, unless it only flickers.
        bool shines = !light->isRealLight || (light->isOn && (((const Light_t*)light->light)->flags & 3) != 0);
        if (!shines) {
            if (!light->flickering) {
                totalAlpha = totalBefore;
                continue;
            }
            volume->alpha = volume->alpha / 3;
        }

        self->numVolumes++;
        numLightShadows++;
        volume++;
        hasLightShadow = true;
        if (self->numVolumes == kMaxShadowVolumes) {
            return false;
        }
        numFreeShadows--;
        if (numLightShadows >= maxLightShadows) {
            break;
        }
    }

    if (self->numVolumes >= kMaxShadowVolumes) {
        return true;
    }

    // The shadow from above
    float strength = (float)(16.0 - (double)g_LightShadowWeight_006D31EC * totalAlpha);
    if (strength < 0.0f) {
        strength = 0.0f;
    }
    if (isFalling) {
        // Fades out over the first metre above the floor.
        ColLine_t line;
        ColLine_t_ColLine_t_00414A60(&line);
        ColResult_t hit;
        ColResult_t_Constructor_004DEB10(&hit);
        float distance = 16.0f;
        Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&start, &position, &up);
        Vec4 down = {0.0f, 4.0f, 0.0f, 0.0f};
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&end, &position, &down);
        *(Vec4*)&line.Start = start;
        ColLine_t_UpdateDirection_00414CD0(&line);
        *(Vec4*)&line.End = end;
        ColLine_t_UpdateDirection_00414CD0(&line);
        if (ColLine_t_FindClosestHit_004D6410(&line, kSightMask_Floor, &hit, &distance)) {
            float height = (float)((double)position.y - hit.point.y);
            if (height > 0.0f) {
                float factor = (float)(1.0 - height);
                if (factor < 0.0f) {
                    factor = 0.0f;
                }
                // With a light shadow present it starts from the strength before the fall.
                strength = factor * (hasLightShadow ? g_LastDropShadowStrength_00788214 : strength);
            }
        }
    } else {
        g_LastDropShadowStrength_00788214 = strength;
    }

    if (cameraIsBelow || !(strength > 5.0f)) {
        numReservedShadows--;
        numFreeShadows++;
        return true;
    }

    volume->isDirty = !(volume->entity == ped && volume->light == nullptr);
    volume->entity = ped;
    volume->light = nullptr;
    volume->isFromAbove = true;

    // Between 16/n and 16/(n+1) for n light shadows, depending on the strength.
    uint8_t alphaMost = numLightShadows > 0 ? (uint8_t)(16 / numLightShadows) : 16;
    uint8_t alphaLeast = (uint8_t)(16 / (numLightShadows + 1));
    int32_t alpha = alphaLeast - (int32_t)((double)strength * (alphaMost - alphaLeast) * -0.0625);
    volume->alpha = FadeWithDistance((uint8_t)alpha, cameraDistanceSq, g_ShadowFadeStartASq_006D31DC,
                                     g_ShadowFadeEndASq_0078820C, 16.0);
    ShadowVolume_t_ApplyFade_005BE410(volume);

    self->numVolumes++;
    numReservedShadows--;
    return self->numVolumes != kMaxShadowVolumes;
}
