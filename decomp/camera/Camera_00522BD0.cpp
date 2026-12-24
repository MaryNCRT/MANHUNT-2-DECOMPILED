// Camera helpers: view window, camera zones, cutscene camera keys, the player camera's zoom, roll,
// shake and target blend, and the noise behind the handheld camera shake.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCameraData.h"
#include "mh2/classes/CCameraZone_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CameraShake_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/FloatKey_t.h"
#include "mh2/classes/NoiseOctave_t.h"
#include "mh2/classes/Noise_t.h"
#include "mh2/classes/PlayerCamera_t.h"

// MSVC 2005 std::vector
template <class T> struct StdVector {
    void* container;
    T* first;
    T* last;
    T* end;
};

// What the world's triangle callback gets for each triangle.
struct TriangleInfo {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};

struct TriangleHit {
    void* sector;
    void* world;
    const TriangleInfo* triangle;
    const int16_t* material;  // may be null
};

enum : uint32_t {
    CLASS_HUNTER = 0x1F,     // CEntity::classFlags
    PED_AIMING = 0x200,      // CPed::pedFlags (?)
};
enum : int16_t { MATERIAL_IGNORED_BY_CAMERA = 0x10 };

static const double PI = 3.1415927410125732;  // the float value, kept as a double
static const double MS_PER_SECOND = 1000.0;
static const float MIN_VIEW_SCALE = 0.4f;
static const float MIN_CUTSCENE_FOV = 70.0f;
static const int32_t MAX_COLLISION_TRIANGLES = 1200;
static const int SHAKE_PARAMS_PER_SET = 7;

extern "C" {
// @abi 0x005245D0 al(ecx,s0,s1,s2,s3)
bool CCameraZone_t_IsInRange_005245D0(CCameraZone_t* self, Camera_t* camera, const Vec4* position, float* distance, Vec4* closest);
// @abi 0x005241E0 void(ecx,s0,s1,s2)
void CCameraZone_t_ApplyBlend_005241E0(CCameraZone_t* self, Camera_t* camera, float distance, const Vec4* closest);
// @abi 0x004E8620 void(ecx,s0,s1)
void CEntity_SetPosition_004E8620(CEntity* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x004D59C0 eax(ecx)
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00586D50 al(ecx,s0,s1)
bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value);
// @abi 0x00586E80 al(ecx,s0,s1)
bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value);
// @abi 0x00586DE0 al(ecx,s0,s1)
bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, int32_t* value);
// @abi 0x005247C0 void(ecx)
void Sub_005247C0(CCameraData* self);  // the destructor
// @abi 0x00583870 void(ecx,s0)
void vector_PushBackCamKey_00583870(StdVector<CutsceneCamKey_t>* self, const CutsceneCamKey_t* key);
// @abi 0x00419CE0 void(ecx,s0)
void vector_push_back_00419CE0(StdVector<FloatKey_t>* self, const FloatKey_t* key);
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(StdVector<CEntity*>* self, CEntity* const* entity);
// @abi 0x00606B60 eax(s0)
word_t CColourRamp_t_Restore_00606B60(word_t ramp);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x00595500 eax(ecx)
void* NoiseOctave_t_Ctor_00595500(NoiseOctave_t* self);
// @abi 0x00595630 void(ecx,s0:b)
void CameraShake_t_SetEnabled_00595630(CameraShake_t* self, uint8_t enabled);
// @abi 0x005956C0 void(ecx,s0,s1,s2)
void CameraShake_t_Update_005956C0(CameraShake_t* self, const Vec4* position, Matrix* matrix, float deltaMs);
// @abi 0x00590D80 void(ecx)
void PlayerCamera_t_ResetZoom_00590D80(PlayerCamera_t* self);
// @abi 0x00590DA0 void(ecx,s0,s1,s2,s3)
void PlayerCamera_t_StartZoom_00590DA0(PlayerCamera_t* self, float start, float end, float duration, float now);
// @abi 0x00591610 void(ecx,s0,s1,s2,s3,s4:b,s5:b,s6)
void PlayerCamera_t_StartTargetBlend_00591610(PlayerCamera_t* self, CPlayer* player, float nowMs, CEntity* target,
                                              const Vec4* offset, uint8_t usesOffset, uint8_t blend, float seconds);
// @abi 0x004DEA10 void(ecx,s0,s1,s2,s3)
void ColTriangle_t_Set_004DEA10(ColTriangle_t* self, Vec3* v0, Vec3* v1, Vec3* v2, const Vec4* plane);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x005E87D0 void(s0)
void Sub_005E87D0(word_t value);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x0041ED96 void()
void CPed_SwapAllHeads_0041ED96();
// @abi 0x004E1150 void()
void NullStub_004E1150();

extern float g_ViewAngleX_0077D6A4;  // degrees
extern float g_ViewAngleY_0077D6A8;
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern CPlayer* g_Player_00789490;
extern bool g_HeadsSwapped_00758688;
extern float g_ViewScale_00788C4C;  // one over the zoom

// The player camera, and parts of it that the code reaches directly
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern int32_t g_Shaking_0076F244;
extern int32_t g_ShakeFramesLeft_0076F24C;
extern float g_ShakeFramesTotal_0076F250;
extern float g_ShakeAmplitude_0076F254;
extern float g_ShakeProgress_0076F258;
extern float g_Zoom_0076F27C;
extern float g_ZoomStart_0076F280;
extern ColTriangle_t* g_CollisionTriangles_0076F2C4;
extern int32_t g_CollisionTriangleCount_0076F2D0;
extern int32_t g_CollisionTrianglePeak_0076F2D4;  // most triangles so far
extern float g_Distance_0076F2D8;
extern float g_WantedDistance_0076F2DC;
extern float g_MaxDistance_0076F2E4;
extern float g_DistanceAdjust_0076F320;  // fraction: closer when aiming, further otherwise
extern float g_DefaultDistance_0076F324;
extern Vec4 g_OverrideLookAt_0076F4E4;
extern int32_t g_BlendStartMs_0076F51C;
extern int32_t g_BlendEndMs_0076F520;
extern bool g_BlendingBack_0076F525;  // (?)
extern float g_ColourRampTime_0076F678;  // counted down by 005AF790 in 1/30 s; -1 = no limit

// Tables of the integer noise
extern const int32_t g_NoisePrimeA_006CF094[10];
extern const int32_t g_NoisePrimeB_006CF0BC[10];
extern const int32_t g_NoisePrimeC_006CF0E4[10];
extern const float g_NoiseDivisor_006CF10C[10];
extern uint32_t g_NoiseSeed_006CF134;

void CCameraZone_t_Init_00524380(CCameraZone_t* self, CEntity* entity);
void CCameraData_CreateZone_00524570(CCameraData* self);
void CameraShake_t_SetParams_00595640(CameraShake_t* self, float positionAmplitude, float positionFrequency, float positionRoughness,
                                      float rotationAmplitude, float rotationFrequency, float rotationRoughness, float overallScale);
void Sub_005910F0(PlayerCamera_t* self, uint8_t enable);
}

// Sets the view window (half width and height at distance one) and works out both view angles.
// @fn 0x00522BD0 void(ecx,s0)
extern "C" void SetViewWindow_00522BD0(Camera_t* self, const Vec2* window)
{
    self->viewWindow.x = window->x;
    self->viewWindow.y = window->y;

    float halfAngle = (float)atan(window->x);
    double degrees = halfAngle * 180.0 / PI;
    g_ViewAngleX_0077D6A4 = (float)(degrees + degrees);

    halfAngle = (float)atan(window->y);
    degrees = halfAngle * 180.0 / PI;
    g_ViewAngleY_0077D6A8 = (float)(degrees + degrees);
}

// ---- Camera zones ----

// Default settings, with distances taken from the size of the entity; a zone on a hunter is half as wide.
// @fn 0x00524380 void(ecx,s0)
extern "C" void CCameraZone_t_Init_00524380(CCameraZone_t* self, CEntity* entity)
{
    AT(float, self, 0x4) = 2.0f;
    self->centre = &entity->boundCentre;
    self->entity = entity;
    self->lineOfSight = true;
    self->forceToZone = false;
    self->disabled = false;
    AT(uint8_t, self, 0x8) = 0;

    float halfRadius = (float)(entity->boundRadius * 0.5);
    self->minDistance = halfRadius;
    self->maxDistance = (float)(halfRadius * 4.0);

    if (entity->classFlags == CLASS_HUNTER) {
        self->alpha = 0;
        self->closestPercent = -1.0f;
        self->minDistance = (float)(entity->boundRadius * 0.25);
        self->maxDistance = entity->boundRadius;
    }
}

// Moves the camera entity and sets its zone up again around the new place.
// @fn 0x00524500 void(ecx,s0,s1)
extern "C" void CCameraData_SetPosition_00524500(CCameraData* self, const Vec4* position, int32_t resetPhysics)
{
    CEntity_SetPosition_004E8620(self, position, resetPhysics);
    if (self->zone != nullptr) {
        CCameraZone_t_Init_00524380(self->zone, self);
    }
}

// True if nothing in the world is between the camera and the centre of the zone.
// @fn 0x00524530 al(ecx,s0)
extern "C" bool CCameraZone_t_HasLineOfSight_00524530(CCameraZone_t* self, Camera_t* camera)
{
    ColLine_t line;
    const Vec4* cameraPosition = &AT(Vec4, camera->frame, 0x70);
    ColLine_t_ColLine_t_00415CF0(&line, cameraPosition, (const Vec4*)self->centre);
    ClearQueryResults_004DD7B0();
    return ColLine_t_HitWorldAll_004D59C0(&line) == 0;
}

// @fn 0x00524570 void(ecx)
extern "C" void CCameraData_CreateZone_00524570(CCameraData* self)
{
    CCameraZone_t* zone = (CCameraZone_t*)Mem_Alloc_00580ED0(sizeof(CCameraZone_t));
    self->zone = zone;
    if (zone != nullptr) {
        AT(float, zone, 0x18) = 0.0f;
        AT(float, zone, 0x14) = 0.0f;
        AT(float, zone, 0x10) = 0.0f;
        AT(float, zone, 0xC) = 0.0f;
    }
}

// Frees the zone; the pointer to it is left as it was.
// @fn 0x005245B0 void(ecx)
extern "C" void CCameraData_DestroyZone_005245B0(CCameraData* self)
{
    if (self->zone != nullptr) {
        Mem_Free_00580EF0(self->zone);
    }
}

// Lets the zone act on the camera if it is in range. Always returns false.
// @fn 0x00524760 al(ecx,s0,s1)
extern "C" bool CCameraZone_t_Evaluate_00524760(CCameraZone_t* self, Camera_t* camera, const Vec4* position)
{
    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    float distance;
    if (CCameraZone_t_IsInRange_005245D0(self, camera, position, &distance, &closest)) {
        CCameraZone_t_ApplyBlend_005241E0(self, camera, distance, &closest);
    }
    return false;
}

// Creates the zone and reads its settings from the level's instance data.
// @fn 0x005247E0 void(ecx,s0)
extern "C" void CCameraData_LoadSettings_005247E0(CCameraData* self, CInstanceData_t* settings)
{
    // Bug in the original: without a "Closest %" setting this keeps whatever was on the stack,
    // which is the address of the entity.
    uint32_t closestPercent = (uint32_t)(uintptr_t)self;

    CCameraData_CreateZone_00524570(self);
    CCameraZone_t_Init_00524380(self->zone, self);
    CInstanceData_t_GetBool_00586D50(settings, "Line of sight", &self->zone->lineOfSight);
    CInstanceData_t_GetBool_00586D50(settings, "Force to zone", &self->zone->forceToZone);
    CInstanceData_t_GetFloat_00586E80(settings, "Max distance", &self->zone->maxDistance);
    CInstanceData_t_GetFloat_00586E80(settings, "Min distance", &self->zone->minDistance);
    CInstanceData_t_GetInt_00586DE0(settings, "Closest %", (int32_t*)&closestPercent);
    self->zone->closestPercent = (float)closestPercent;
    self->enabled = 1;
}

// @fn 0x00524890 eax(ecx,s0:b)
extern "C" CCameraData* CCameraData_ScalarDeletingDtor_00524890(CCameraData* self, uint8_t flags)
{
    Sub_005247C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Cutscene camera ----

// @fn 0x00583910 eax(ecx)
extern "C" CutsceneCamera_t* CutsceneCamera_t_CutsceneCamera_t_00583910(CutsceneCamera_t* self)
{
    self->tension = 0.5f;
    AT(uint8_t, self, 0x0) = 0;
    self->startTime = 0.0f;
    self->isPlaying = false;
    for (int i = 3; i >= 0; i--) {
        self->positionOffset[i] = 0.0f;
    }
    self->savedViewWindow[0] = 0.0f;
    self->savedViewWindow[1] = 0.0f;
    AT(uint8_t, self, 0x34) = 1;
    for (int i = 3; i >= 0; i--) {
        self->previousPosition[i] = 0.0f;
    }
    for (int i = 3; i >= 0; i--) {
        self->previousPosition2[i] = 0.0f;
    }
    AT(float, self, 0x64) = 0.0f;
    self->isStopped = false;
    AT(float, self, 0x68) = 0.0f;

    // Five empty vectors
    self->positionKeysBegin = nullptr;
    self->positionKeysEnd = nullptr;
    AT(void*, self, 0x7C) = nullptr;
    self->targetKeysBegin = nullptr;
    self->targetKeysEnd = nullptr;
    AT(void*, self, 0x90) = nullptr;
    self->rollKeysBegin = nullptr;
    self->rollKeysEnd = nullptr;
    AT(void*, self, 0xA4) = nullptr;
    self->fovKeysBegin = nullptr;
    self->fovKeysEnd = nullptr;
    AT(void*, self, 0xB8) = nullptr;
    self->animEntitiesBegin = nullptr;
    self->animEntitiesEnd = nullptr;
    AT(void*, self, 0xCC) = nullptr;

    self->longestAnimIndex = -1;
    self->attachEntity = nullptr;
    return self;
}

// A key with its other two vectors (tangents (?)) at zero.
static CutsceneCamKey_t MakeCamKey(float time, const Vec4* value)
{
    CutsceneCamKey_t key = {};
    key.time = time;
    key.value[0] = value->x;
    key.value[1] = value->y;
    key.value[2] = value->z;
    key.value[3] = value->w;
    return key;
}

// @fn 0x005839C0 void(ecx,s0,s1)
extern "C" void CutsceneCamera_t_AddPositionKey_005839C0(CutsceneCamera_t* self, float time, const Vec4* position)
{
    CutsceneCamKey_t key = MakeCamKey(time, position);
    vector_PushBackCamKey_00583870(&AT(StdVector<CutsceneCamKey_t>, self, 0x70), &key);
}

// @fn 0x00583A20 void(ecx,s0,s1)
extern "C" void CutsceneCamera_t_AddTargetKey_00583A20(CutsceneCamera_t* self, float time, const Vec4* target)
{
    CutsceneCamKey_t key = MakeCamKey(time, target);
    vector_PushBackCamKey_00583870(&AT(StdVector<CutsceneCamKey_t>, self, 0x84), &key);
}

// The last two words of the key stay unset, as in the original.
// @fn 0x00583A80 void(ecx,s0,s1)
extern "C" void CutsceneCamera_t_AddRollKey_00583A80(CutsceneCamera_t* self, float time, float roll)
{
    FloatKey_t key;
    key.time = time;
    key.value = roll;
    vector_push_back_00419CE0(&AT(StdVector<FloatKey_t>, self, 0x98), &key);
}

// Adds a field of view key of at least 70 degrees.
// @fn 0x00583AB0 void(ecx,s0,s1)
extern "C" void CutsceneCamera_t_AddFovKey_00583AB0(CutsceneCamera_t* self, float time, float fov)
{
    if (!(fov > MIN_CUTSCENE_FOV)) {
        fov = MIN_CUTSCENE_FOV;
    }
    FloatKey_t key;
    key.time = time;
    key.value = fov;
    vector_push_back_00419CE0(&AT(StdVector<FloatKey_t>, self, 0xAC), &key);
}

// @fn 0x00583AF0 void(ecx,s0)
extern "C" void CutsceneCamera_t_AddAnimEntity_00583AF0(CutsceneCamera_t* self, CEntity* entity)
{
    VectorPushBack4_004ACA20(&AT(StdVector<CEntity*>, self, 0xC0), &entity);
}

// ---- Player camera ----

// Moves the zoom from its start to its end value; does nothing when no zoom is set.
// @fn 0x00590DE0 void(ecx,s0)
extern "C" void PlayerCamera_t_UpdateZoom_00590DE0(PlayerCamera_t* self, float now)
{
    float startTime = self->zoomStartTime;
    float endTime = self->zoomEndTime;
    if (endTime <= 0.0f) {
        return;
    }

    float duration = endTime - startTime;
    float t = now - startTime;
    if (duration > 1e-6f) {
        t = t / duration;
    }
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }
    // the header's "fade" fields are the zoom
    self->fadeValue = (float)(((double)self->fadeEnd - self->fadeStart) * t + self->fadeStart);
}

// The same for the roll angle.
// @fn 0x00590E80 void(ecx,s0)
extern "C" void PlayerCamera_t_UpdateRoll_00590E80(PlayerCamera_t* self, float now)
{
    float rollStart = self->rollStart;
    float rollEnd = self->rollEnd;
    float startTime = self->rollStartTime;
    float endTime = self->rollEndTime;
    if (endTime <= 0.0f) {
        return;
    }

    float elapsed = now - startTime;
    float duration = endTime - startTime;
    float t = elapsed / duration;
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }
    self->roll = (float)(((double)rollEnd - rollStart) * t + rollStart);
}

// Counts the frames of a running shake down and ends it.
// @fn 0x00590F30 void(ecx)
extern "C" void PlayerCamera_t_UpdateShake_00590F30(PlayerCamera_t* self)
{
    if (self->shaking == 0) {
        return;
    }
    int32_t framesLeft = self->shakeFramesLeft;
    if (framesLeft == self->defaultShakeFrames) {
        self->shakeTime = 0.0f;
    }
    if (framesLeft > 0) {
        self->shakeFramesLeft = framesLeft - 1;
    } else {
        self->shaking = 0;
    }
}

// @fn 0x00590F60 void(ecx,s0,s1)
extern "C" void PlayerCamera_t_StartShake_00590F60(PlayerCamera_t* self, int32_t frames, float amplitude)
{
    if (self->shaking == 0 && AT(uint8_t, self, 0x2E5) == 0) {
        self->shakeTime = 0.0f;
    }
    self->shaking = 1;
    self->shakeFramesLeft = frames;
    self->shakeFramesTotal = (float)frames;
    self->shakeAmplitude = amplitude;
}

// Stores a flag and picks the colour ramp that goes with it.
// @fn 0x005910F0 void(ecx,s0:b)
extern "C" void Sub_005910F0(PlayerCamera_t* self, uint8_t enable)
{
    AT(uint8_t, self, 0x620) = enable;
    CColourRamp_t_Restore_00606B60(enable ? 4 : 3);
}

// Sets amplitude, frequency and roughness of the position or the rotation part of a shake set.
// @fn 0x00591160 void(ecx,s0,s1:b,s2,s3,s4)
extern "C" void PlayerCamera_t_SetShakeParams_00591160(PlayerCamera_t* self, int32_t set, bool rotation, float amplitude,
                                                       float frequency, float roughness)
{
    float* params = &self->shakeParams[set * SHAKE_PARAMS_PER_SET];
    if (rotation) {
        params += 3;
    }
    params[0] = amplitude;
    params[1] = frequency;
    params[2] = roughness;
}

// @fn 0x005911D0 void(ecx,s0,s1)
extern "C" void PlayerCamera_t_SetShakeScale_005911D0(PlayerCamera_t* self, int32_t set, float scale)
{
    self->shakeParams[set * SHAKE_PARAMS_PER_SET + 6] = scale;
}

// Ends looking at a target: blends back over the given time, or stops at once.
// @fn 0x00591740 void(ecx,s0:b,s1)
extern "C" void PlayerCamera_t_StopTargetBlend_00591740(PlayerCamera_t* self, bool blendBack, float duration)
{
    if (blendBack) {
        AT(float, self, 0x338) = duration;
        AT(uint8_t, self, 0x2E4) = 1;  // blending
        AT(uint8_t, self, 0x2E5) = 1;  // back to the player (?)
        AT(uint8_t, self, 0x334) = 1;
        return;
    }
    if (self->targetMatrix != nullptr) {
        Mem_Free_00580EF0(self->targetMatrix);
    }
    self->targetMatrix = nullptr;
    AT(uint8_t, self, 0x2E6) = 0;  // target active
    AT(uint8_t, self, 0x2E4) = 0;
    AT(uint8_t, self, 0x2E5) = 0;
}

// ---- Handheld shake noise ----

// Next pseudo-random value, from about -1 to 1; `table` picks one of ten sets of constants.
// @fn 0x00595430 st0(s0)
extern "C" float CameraShake_t_IntNoise_00595430(uint32_t table)
{
    uint32_t n = g_NoiseSeed_006CF134 + 1;
    n ^= n << 13;
    g_NoiseSeed_006CF134 = n;

    uint32_t i = table % 10;
    uint32_t value = (((uint32_t)g_NoisePrimeA_006CF094[i] * n * n + (uint32_t)g_NoisePrimeB_006CF0BC[i]) * n +
                      (uint32_t)g_NoisePrimeC_006CF0E4[i]) & 0x7FFFFFFF;
    return (float)(1.0 - (double)value / g_NoiseDivisor_006CF10C[i]);
}

// @fn 0x005954B0 st0(s0,s1,s2)
extern "C" float CameraShake_t_CosineInterpolate_005954B0(float from, float to, float t)
{
    float angle = (float)(t * PI);
    float cosine = (float)cos(angle);
    float blend = (float)((1.0 - cosine) * 0.5);
    return (float)((1.0 - blend) * from + (double)blend * to);
}

// Sets both parts of the shake; the roughness values are kept between 0 and 1.
// @fn 0x00595640 void(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void CameraShake_t_SetParams_00595640(CameraShake_t* self, float positionAmplitude, float positionFrequency,
                                                 float positionRoughness, float rotationAmplitude, float rotationFrequency,
                                                 float rotationRoughness, float overallScale)
{
    self->positionAmplitude = positionAmplitude;
    self->positionFrequency = positionFrequency;
    self->positionRoughness = positionRoughness;
    if (self->positionRoughness < 0.0f) {
        self->positionRoughness = 0.0f;
    } else if (self->positionRoughness > 1.0f) {
        self->positionRoughness = 1.0f;
    }

    self->rotationAmplitude = rotationAmplitude;
    self->rotationFrequency = rotationFrequency;
    self->rotationRoughness = rotationRoughness;
    if (self->rotationRoughness < 0.0f) {
        self->rotationRoughness = 0.0f;
    } else if (self->rotationRoughness > 1.0f) {
        self->rotationRoughness = 1.0f;
    }

    self->overallScale = overallScale;
}

// `table` is the set of constants its random values come from.
// @fn 0x00595890 eax(ecx,s0,s1)
extern "C" Noise_t* Noise_t_Ctor_00595890(Noise_t* self, uint32_t octaveCount, uint32_t table)
{
    AT(uint32_t, self, 0x4) = table;
    self->octaveCount = (int32_t)octaveCount;

    // operator new[]: a size that does not fit asks for everything, so that it fails
    uint64_t bytes = (uint64_t)octaveCount * sizeof(NoiseOctave_t);
    NoiseOctave_t* octaves = (NoiseOctave_t*)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes);
    if (octaves != nullptr) {
        VectorConstructorIterator_004149D0(octaves, sizeof(NoiseOctave_t), (int32_t)octaveCount,
                                           (void*)&NoiseOctave_t_Ctor_00595500);
    }
    self->octaves = octaves;
    return self;
}

// @fn 0x005958F0 eax(ecx)
extern "C" CameraShake_t* CameraShake_t_Ctor_005958F0(CameraShake_t* self)
{
    self->overallScale = 1.0f;
    CameraShake_t_SetEnabled_00595630(self, 1);
    self->timer = -1.0f;
    self->amplitudeScale = 1.0f;
    self->speedScale = 1.0f;
    CameraShake_t_SetParams_00595640(self, 2.0f, 0.5f, 0.5f, 10.0f, 1.0f, 0.9f, 1.0f);
    return self;
}

// ---- Functions that work on the one player camera ----

static float ViewScaleForZoom(float zoom)
{
    float scale = 1.0f / zoom;
    return scale < MIN_VIEW_SCALE ? MIN_VIEW_SCALE : scale;
}

// @fn 0x005AEC00 void()
extern "C" void ResetZoom_005AEC00()
{
    PlayerCamera_t_ResetZoom_00590D80(&g_PlayerCamera_0076F240);
    g_ViewScale_00788C4C = ViewScaleForZoom(g_Zoom_0076F27C);
}

// Script command: zooms from one value to another in `duration` seconds.
// @fn 0x005AEC40 void(s0,s1,s2)
extern "C" void StartZoom_005AEC40(float start, float end, float duration)
{
    float now = (float)((double)g_GameTimeMs_006ECE6C / MS_PER_SECOND);
    PlayerCamera_t_StartZoom_00590DA0(&g_PlayerCamera_0076F240, start, end, duration, now);
    g_ViewScale_00788C4C = ViewScaleForZoom(g_ZoomStart_0076F280);
}

// Script command: a point for the camera to look at. The entity is not used.
// @fn 0x005AED60 void(s0,s1)
extern "C" void SetOverrideLookAt_005AED60(CEntity* /*entity*/, const Vec4* point)
{
    if (point != nullptr) {
        g_OverrideLookAt_0076F4E4.x = point->x;
        g_OverrideLookAt_0076F4E4.y = point->y;
        g_OverrideLookAt_0076F4E4.z = point->z;
        g_OverrideLookAt_0076F4E4.w = point->w;
    }
}

// World query callback: adds the triangle to the camera's collision triangles while there is room.
// Always returns true, to go on with the next one.
// @fn 0x005AED90 al(s0,s1)
extern "C" bool CountCollisionTriangles_005AED90(void* /*shape*/, const TriangleHit* hit)
{
    if (hit->material != nullptr && *hit->material == MATERIAL_IGNORED_BY_CAMERA) {
        return true;
    }
    int32_t slot = g_CollisionTriangleCount_0076F2D0;
    if (slot >= MAX_COLLISION_TRIANGLES) {
        return true;
    }
    g_CollisionTriangleCount_0076F2D0 = slot + 1;

    const TriangleInfo* triangle = hit->triangle;
    ColTriangle_t_Set_004DEA10(&g_CollisionTriangles_0076F2C4[slot], triangle->vertices[2], triangle->vertices[1],
                               triangle->vertices[0], &triangle->plane);

    int32_t count = g_CollisionTriangleCount_0076F2D0;
    int32_t peak = g_CollisionTrianglePeak_0076F2D4;
    g_CollisionTrianglePeak_0076F2D4 = count > peak ? count : peak;
    return true;
}

// Shakes the camera for a number of frames.
// @fn 0x00415471 void(s0,s1)
extern "C" void StartCameraShake_00415471(float amplitude, float frames)
{
    if (g_Shaking_0076F244 == 0 && !g_BlendingBack_0076F525) {
        g_ShakeProgress_0076F258 = 0.0f;
    }
    g_Shaking_0076F244 = 1;
    g_ShakeFramesLeft_0076F24C = (int32_t)frames;
    g_ShakeFramesTotal_0076F250 = (float)g_ShakeFramesLeft_0076F24C;
    g_ShakeAmplitude_0076F254 = amplitude;
    AT(uint8_t, g_Player_00789490, 0x1118) = 1;
}

// Works out how far behind the player the camera should be.
// @fn 0x005AEE60 void(ecx)
extern "C" void UpdateDistance_005AEE60(CPed* self)
{
    if (g_WantedDistance_0076F2DC <= 0.0001f) {
        g_WantedDistance_0076F2DC = g_DefaultDistance_0076F324;
    }
    double wanted = g_WantedDistance_0076F2DC;
    g_Distance_0076F2D8 = (float)wanted;

    if ((self->pedFlags & PED_AIMING) == 0) {
        g_Distance_0076F2D8 = (float)((g_DistanceAdjust_0076F320 + 1.0) * wanted);
        if (g_Distance_0076F2D8 >= g_MaxDistance_0076F2E4) {
            g_Distance_0076F2D8 = g_MaxDistance_0076F2E4;
        }
        return;
    }

    g_Distance_0076F2D8 = (float)((1.0 - g_DistanceAdjust_0076F320) * wanted);
    if (CPed_IsHoldingThrowable_004F8A20(self)) {
        double nearest = (double)g_DefaultDistance_0076F324 + 0.65f;
        if (g_Distance_0076F2D8 <= nearest) {
            g_Distance_0076F2D8 = (float)nearest;
        }
    } else if (g_Distance_0076F2D8 <= g_DefaultDistance_0076F324) {
        g_Distance_0076F2D8 = g_DefaultDistance_0076F324;
    }
}

// How far the running target blend is, 0 to 1 (not clamped).
// @fn 0x005AEF20 st0()
extern "C" float GetBlendProgress_005AEF20()
{
    int32_t start = g_BlendStartMs_0076F51C;
    int32_t elapsed = (int32_t)(g_GameTimeMs_006ECE6C - (uint32_t)start);
    int32_t duration = (int32_t)((uint32_t)g_BlendEndMs_0076F520 - (uint32_t)start);
    return (float)((double)elapsed / duration);
}

// Script command: turns the camera to an entity, at once or as a blend of some seconds.
// @fn 0x005AEF50 void(ecx,s0,s1,s2:b,s3:b,s4)
extern "C" void StartTargetBlend_005AEF50(CPlayer* self, CEntity* target, const Vec4* offset, uint8_t usesOffset,
                                          uint8_t blend, float seconds)
{
    PlayerCamera_t_StartTargetBlend_00591610(&g_PlayerCamera_0076F240, self, (float)g_GameTimeMs_006ECE6C, target, offset,
                                             usesOffset, blend, seconds);
}

// Swaps the heads of all peds, unless that is done already or the player is executing someone.
// @fn 0x005AF070 void()
extern "C" void Sub_005AF070()
{
    Sub_005E87D0(1);
    if (!g_HeadsSwapped_00758688 && !CPlayer_IsExecuting_005981B0(g_Player_00789490)) {
        CPed_SwapAllHeads_0041ED96();
    }
    NullStub_004E1150();  // the original passes 0.0033, which the empty function ignores
}

// Adds the handheld shake of this frame to the camera matrix.
// @fn 0x005AF560 void(ecx,s0,s1)
extern "C" void UpdateShake_005AF560(CPlayer* self, const Vec4* position, Matrix* matrix)
{
    uint32_t deltaMs = g_FrameDeltaMs_006ECE5C;
    if (deltaMs == 0) {
        deltaMs = 1;
    }
    CameraShake_t_Update_005956C0(self->cameraShake, position, matrix, (float)deltaMs);
}

// Lets the player look around within a pitch range, starting in its middle.
// @fn 0x005AF5A0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void StartFreeLook_005AF5A0(CPlayer* self, float yawSpeed, float pitchSpeed, float minPitch, float maxPitch,
                                       int32_t keepHeading)
{
    self->lookYaw = 0.0f;
    self->freeLookActive = true;
    self->keepHeading = keepHeading != 0;
    self->lookPitch = (float)(((double)maxPitch - minPitch) * 0.5 + minPitch);
    self->yawSpeed = yawSpeed;
    self->lookPitchSpeed = pitchSpeed;
    self->minPitch = minPitch;
    self->maxPitch = maxPitch;
}

// Turns the camera's colour ramp on for `time` thirtieths of a second, without limit if negative, or off if 0.
// @fn 0x005AF720 void(s0)
extern "C" void Sub_005AF720(int32_t time)
{
    g_ColourRampTime_0076F678 = 0.0f;
    if (time > 0) {
        g_ColourRampTime_0076F678 = (float)time;
        Sub_005910F0(&g_PlayerCamera_0076F240, 1);
    } else if (time < 0) {
        g_ColourRampTime_0076F678 = -1.0f;
        Sub_005910F0(&g_PlayerCamera_0076F240, 1);
    } else {
        Sub_005910F0(&g_PlayerCamera_0076F240, 0);
    }
}
