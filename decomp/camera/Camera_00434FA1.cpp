// The player camera's work per frame: where it stands and looks, how far collisions push it in, blends
// to a scripted target, free look, camera paths, and the choice of an execution camera preset.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CameraPath_t.h"
#include "mh2/classes/CameraPreset_t.h"
#include "mh2/classes/CameraVecPair_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/World_t.h"

enum : int32_t {
    PED_STATE_DIVE = 5,            // CPed::pedState
    BODY_STATE_CRAWL = 0xF,        // CPedBodyAnim_t::currentState
    BODY_STATE_FIRST_TURNED = 0x31,  // from here to 0x37 the free look camera is on the other side
    BODY_STATE_36 = 0x36,
    BODY_STATE_LAST_TURNED = 0x37,
    BONE_HEAD = 0x3E9,             // (?)
    PROBE_CLIMB_OVER_HIGH = 6,     // CObstacleProbe_t+D0
    MAX_PRESET_SLOTS = 39,
    NO_PAIR = -1,
    PRESET_MODE_ALWAYS = -1,       // g_PresetTestMode: every position counts as free
};
static const uint32_t PED_AIMING = 0x200;                    // CPed::pedFlags (?)
static const uint32_t CAMERA_IGNORED_CLASSES = 0xFBD0FFFE;  // entity types whose meshes the camera passes through
static const double MS_PER_SECOND = 1000.0;

// One group of a camera preset: a run of pairs that play one after the other, all of which have to be free.
struct PresetSlot {
    int32_t numFree;
    int32_t numPairs;
    int32_t pairs[MAX_PRESET_SLOTS];  // index into the preset's pairs, -1 = blocked
};
MH2_SIZE(PresetSlot, 0xA4);

extern "C" {
// @abi 0x005AF950 void(ecx,s0,s1,s2)
void GetCameraParams_005AF950(CPlayer* self, Vec4* centre, const Matrix* matrix, int32_t useRequestedState);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x0057E4D0 void(ecx,s0,s1)
void Matrix_MultiplyTransposed_0057E4D0(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x00489170 st0(ecx)
float Vec2Length_00489170(const Vec2* self);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x00590FA0 eax(ecx,s0)
void* PlayerCamera_t_GetCurrentPositionOffset_00590FA0(PlayerCamera_t* self, word_t player);
// @abi 0x00590FB0 eax(ecx,s0)
void* PlayerCamera_t_GetCurrentLookAtOffset_00590FB0(PlayerCamera_t* self, word_t player);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004903F0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x004F9410 eax(ecx)
void* CPed_GetObstacleProbe_004F9410(CPed* self);
// @abi 0x005182D0 al(ecx)
uint8_t Sub_005182D0(CObstacleProbe_t* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);

// @abi 0x005AEF20 st0()
float GetBlendProgress_005AEF20();
// @abi 0x0042197D void(s0)
void GetLookAtEntityPosition_0042197D(Vec4* out);
// @abi 0x005B0DB0 void(s0,s1,s2)
void BuildLookAtMatrix_005B0DB0(const Vec4* target, Matrix* matrix, const Vec4* position);
// @abi 0x005B0FC0 void(ecx,s0,s1,s2)
void BlendMatrices_005B0FC0(CPlayer* self, Matrix* from, Matrix* to, float t);
// @abi 0x005AEE60 void(ecx)
void UpdateDistance_005AEE60(CPed* self);
// @abi 0x005B09B0 void(ecx)
void UpdateTargetDistance_005B09B0(CPlayer* self);
// @abi 0x005AEDF0 void(s0,s1,s2,s3)
void ComputeCameraMatrix_005AEDF0(const Vec4* cameraPosition, const Vec4* playerPosition, Matrix* out, const Matrix* axes);
// @abi 0x005AEFA0 void(s0,s1)
void StopTargetBlend_005AEFA0(word_t blend, float seconds);
// @abi 0x005CA080 eax(ecx,s0,s1)
Vec4* CameraPath_t_Evaluate_005CA080(CameraPath_t* self, float fraction, Vec4* out);
// @abi 0x005CA910 eax(s0)
CameraPreset_t* FollowCamera_t_FindPreset_005CA910(const char* name);

// @abi 0x005AED00 void()
void Sub_005AED00();  // forgets the collected collision meshes
// @abi 0x005B15B0 void()
void FreeCollisionMeshes_005B15B0();
// @abi 0x005B03E0 void(s0,s1,s2,s3)
void CollectTrianglesNearLine_005B03E0(const Vec4* start, const Vec4* line, float length, void* userData);
// @abi 0x005B0BD0 al(s0,s1,s2,s3,s4)
bool SweepSphere_005B0BD0(float* fraction, int32_t triangleCount, const Vec4* centre, float length, const Vec4* direction);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004DDC20 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t ColSphere_t_SweepTriangles_004DDC20(ColSphere_t* self, word_t unused, int32_t triangleCount, ColTriangle_t* triangles,
                                            const Vec4* sweep, ColTriangle_t** hits, int32_t* hitCount);
// @abi 0x004DE170 eax(ecx,s0,s1)
int32_t ColSphere_t_CollectTriangles_004DE170(ColSphere_t* self, uint32_t skipClasses, word_t unused);
// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool mainWorld);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
bool Sphere_ForAllWorldTriangles_0060EBE0(World_t* world, StreamedLevelSector* levelSector, ColSphere_t* sphere, void* callback,
                                          void* userData);
bool CountCollisionTriangles_005AED90(void* shape, const void* hit);  // only its address is used here

// Defined below
void ComputePositions_00434FA1(CPlayer* self, Vec4* cameraPosition, Vec4* centre, word_t unused, const Matrix* matrix,
                               Vec4* outPosition);
float ResolveCollision_005B1620(CPlayer* self, const Vec4* centre, const Vec4* wantedPosition);
void ComputeCamera_005B1960(CPlayer* self, Vec4* cameraPosition, const Vec4* centre, Matrix* cameraMatrix,
                            const Matrix* matrix);
bool FollowCamera_t_TryPosition_005CAB50(const CameraVecPair_t* pair, float* fraction);

extern CPlayer* g_Player_00789490;
extern StreamedLevelSector* g_LevelSector_00789468;  // the only sector when not streaming
extern uint32_t g_GameTimeMs_006ECE6C;
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;

// Orbiting the player with the mouse, a debug view (?)
extern bool g_OrbitView_0077B3EC;
extern float g_OrbitPitch_0077B3E4;
extern float g_OrbitYaw_0077B3E8;
extern float g_OrbitDistance_006D12A4;
extern float g_OrbitPitchSpeed_006D12A8;
extern float g_OrbitYawSpeed_006D12AC;
extern float g_StickX_0076BE84;  // (?)
extern float g_StickY_0076BE88;  // (?)

// The player camera, and parts of it that the code reaches directly
extern Vec4 g_LastCentre_0076F230;
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern int32_t g_Shaking_0076F244;
extern int32_t g_ShakeFramesLeft_0076F24C;
extern float g_FollowHeight_0076F2BC;
extern float g_CollisionRadius_0076F2C0;  // of the camera at its full distance
extern ColTriangle_t* g_CollisionTriangles_0076F2C4;
extern ColTriangle_t** g_SweepListA_0076F2C8;
extern int32_t g_CollisionTriangleCount_0076F2D0;
extern float g_Distance_0076F2D8;
extern float g_WantedDistance_0076F2DC;
extern float g_TargetDistanceLimit_0076F2EC;
extern void* g_TriangleUserData_0076F4F4;
extern bool g_ExtraPlayerUpdate_0076F4FD;  // these two pick the position offset while CPed+4D0 is set (?)
extern bool g_MayAskPlayerUpdate_0076F4FE;
extern bool g_IsLimitShrinking_0076F4FF;
extern bool g_IsLimitGrowing_0076F500;
extern float g_DistanceGrowRate_0076F514;  // part of the way out per frame
extern int32_t g_BlendStartMs_0076F51C;
extern int32_t g_BlendEndMs_0076F520;
extern bool g_IsBlending_0076F524;
extern bool g_BlendingBack_0076F525;
extern bool g_IsTargetActive_0076F526;
extern Matrix* g_TargetMatrix_0076F52C;  // the rotation a blend starts from
extern bool g_RestartBlendBack_0076F574;
extern float g_BlendBackMs_0076F578;  // (?)
extern bool g_ScriptTargetSet_0076F57C;  // (?)
extern Vec4 g_FixedPosition_0076F640;    // free look: where the camera stays while the count runs
extern float g_FixedPositionFrames_0076F65C;
extern float g_LeanPullIn_0076F688;
extern float g_LastDistance_006D1254;  // fraction used in the last frame

extern bool g_CameraPathActive_00789794;
extern bool g_CameraPathActive2_00789795;
extern CameraPath_t* g_PositionPath_00789798;
extern CameraPath_t* g_LookAtPath_0078979C;
extern Vec4 g_PathLookAt_007897A0;

// The follow camera (parts of the object at 00789808, and the words in front of it)
extern bool g_0077D6AC;  // the preset was selected without the last argument
extern CameraVecPair_t* g_CurrentPair_007897EC;
extern CameraPreset_t* g_CurrentPreset_007897F0;
extern float g_PairEndTime_007897F4;
extern int32_t g_CurrentPairIndex_007897F8;
extern int8_t g_PresetTestMode_007897FC;  // -1: all free; n > 0: only slots n-1 and n-4 are (debugging) (?)
extern bool g_PresetFailed_00789819;
extern float g_PresetEndTime_0078981C;
extern float g_PresetTime_00789820;
extern PresetSlot g_PresetSlots_00789824[MAX_PRESET_SLOTS];
extern int32_t g_FreeSlots_0078B120[MAX_PRESET_SLOTS];  // slots whose pairs are all free
extern int32_t g_NumFreePairs_0078B1BC;
extern int32_t g_NumSlots_0078B1C0;
extern int32_t g_ChosenSlot_0078B1C4;
extern int32_t g_NumFreeSlots_0078B1C8;
extern CameraPreset_t g_AlternativePreset_006D4364;  // named "ALTERNATIVE", built from the free pairs
extern CameraVecPair_t g_AlternativePairs_006D4390[];
}

static const Matrix UNIT_W = {{{0.0f, 0.0f, 0.0f, 0.0f},
                               {0.0f, 0.0f, 0.0f, 0.0f},
                               {0.0f, 0.0f, 0.0f, 0.0f},
                               {0.0f, 0.0f, 0.0f, 1.0f}}};

static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Frame_t* CameraFrame(void* camera)
{
    return (Frame_t*)((Camera_t*)camera)->frame;
}

static inline Frame_t* EntityFrame(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static inline bool IsZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return (float)fabs(v.x) <= epsilon && (float)fabs(v.y) <= epsilon && (float)fabs(v.z) <= epsilon;
}

static void Normalise(Vec4* v)
{
    float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
    Vec3_Scale_0060D860(v, v, scale);
}

static inline float InverseOrZero(float length)
{
    return length == 0.0f ? 0.0f : (float)(1.0 / length);
}

// Gives the wanted camera position: the player's offset, turned by the player's pitch and `matrix`,
// from `centre`, which GetCameraParams may move first.
// @fn 0x00434FA1 void(ecx,s0,s1,s2,s3,s4)
extern "C" void ComputePositions_00434FA1(CPlayer* self, Vec4* /*cameraPosition*/, Vec4* centre, word_t /*unused*/,
                                          const Matrix* matrix, Vec4* outPosition)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    GetCameraParams_005AF950(self, centre, matrix, 0);

    if (g_OrbitView_0077B3EC) {
        float mouseX = g_StickX_0076BE84;
        float mouseY = g_StickY_0076BE88;
        g_OrbitYaw_0077B3E8 = (float)((double)g_OrbitYawSpeed_006D12AC * mouseX + g_OrbitYaw_0077B3E8);
        g_OrbitPitch_0077B3E4 = (float)((double)g_OrbitPitchSpeed_006D12A8 * mouseY + g_OrbitPitch_0077B3E4);

        Matrix pitch = UNIT_W;
        Matrix rotation = UNIT_W;
        offset.x = g_OrbitDistance_006D12A4;
        Matrix_SetRotateAxisAngle_0057E440(&pitch, &g_AxisZ_006B3238, g_OrbitPitch_0077B3E4);
        Matrix_SetRotateAxisAngle_0057E440(&rotation, &g_AxisY_006B3228, g_OrbitYaw_0077B3E8);
        Matrix_MultiplyTransposed_0057E4D0(&rotation, &pitch, &rotation);

        Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_TransformBy_00580410(&result, &offset, &rotation);
        offset = result;
        result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&result, &offset, centre);
        *outPosition = result;
        return;
    }

    if (!g_PresetFailed_00789819 && AT(int32_t, self, 0x4D0) != 0) {
        g_Shaking_0076F244 = 0;
        g_ShakeFramesLeft_0076F24C = 0;
        if (g_ExtraPlayerUpdate_0076F4FD && g_MayAskPlayerUpdate_0076F4FE) {
            offset = *(const Vec4*)PlayerCamera_t_GetCurrentPositionOffset_00590FA0(&g_PlayerCamera_0076F240, (word_t)self);
        } else {
            g_ExtraPlayerUpdate_0076F4FD = true;
            offset = *(const Vec4*)PlayerCamera_t_GetCurrentLookAtOffset_00590FB0(&g_PlayerCamera_0076F240, (word_t)self);
        }
    } else if ((int32_t)self->pedState == PED_STATE_DIVE || IsCrawlingAfterDive_00515260(self)) {
        // bob up and down with the way crawled
        const Vec4* position = Row(&EntityFrame(self)->local, 3);
        float angle = (float)(((double)position->z + position->x) * 4.0);
        float height = (float)sin(angle);
        height = (float)(height * (double)0.05f);
        offset.x = 0.0f;
        offset.y = (float)fabs(height);
        offset.z = -0.001f;
    } else {
        offset = *(const Vec4*)PlayerCamera_t_GetCurrentLookAtOffset_00590FB0(&g_PlayerCamera_0076F240, (word_t)self);
        if (AT(int32_t, self, 0x524) == 0) {
            float leanSq = (float)((double)self->leanX * self->leanX + (double)self->leanY * self->leanY);
            if (leanSq > 0.0f) {
                float lean = Vec2Length_00489170((const Vec2*)&self->leanX);
                float scale = (float)(1.0 - (double)FloatMin_00489140(1.0f, lean) * g_LeanPullIn_0076F688);
                Vec3ScaleAssign_00414C60(&offset, scale);
            }
        }
    }

    Matrix pitch = UNIT_W;
    Matrix_SetRotateAxisAngle_0057E440(&pitch, &g_AxisX_006B3218, self->pitch);
    Vec4 pitched = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&pitched, &offset, &pitch);
    Vec3_RotateBy_00580390(outPosition, &pitched, matrix);
    Vec3_Add_0060D800(outPosition, outPosition, centre);
}

// The blend's progress, at most 1.
static float ClampedBlendProgress()
{
    float progress = GetBlendProgress_005AEF20();
    return progress >= 1.0f ? 1.0f : progress;
}

// While the camera is turned to an entity by a script: turns its matrix there at once, or part of the
// way while blending to the entity or back to the player. The camera keeps its position.
// @fn 0x005B12F0 void(ecx)
extern "C" void UpdateBlend_005B12F0(CPlayer* self)
{
    Matrix* cameraMatrix = &CameraFrame(self->camera)->local;
    Vec4* position = Row(cameraMatrix, 3);
    Vec4 savedPosition = *position;
    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
    Matrix wanted = UNIT_W;

    if (!g_IsBlending_0076F524) {
        GetLookAtEntityPosition_0042197D(&target);
        BuildLookAtMatrix_005B0DB0(&target, cameraMatrix, position);
        return;
    }

    if (!g_BlendingBack_0076F525) {
        float progress = ClampedBlendProgress();
        GetLookAtEntityPosition_0042197D(&target);
        BuildLookAtMatrix_005B0DB0(&target, &wanted, position);
        BlendMatrices_005B0FC0(self, g_TargetMatrix_0076F52C, &wanted, progress);
        *position = savedPosition;
        return;
    }

    // Back to the player: his view, already in the camera, is the one to blend to
    Matrix* playerView = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (playerView != nullptr) {
        *playerView = UNIT_W;
    }
    Matrix_SetIdentity_0057E390(playerView);
    Matrix_t_operatorAssign_004ADEE0(playerView, cameraMatrix);

    if (g_RestartBlendBack_0076F574) {
        g_RestartBlendBack_0076F574 = false;
        GetLookAtEntityPosition_0042197D(&target);
        BuildLookAtMatrix_005B0DB0(&target, &wanted, position);
        BlendMatrices_005B0FC0(self, g_TargetMatrix_0076F52C, &wanted, 1.0f);
        Matrix_t_operatorAssign_004ADEE0(g_TargetMatrix_0076F52C, cameraMatrix);
        int32_t now = (int32_t)g_GameTimeMs_006ECE6C;
        g_BlendStartMs_0076F51C = now;
        g_BlendEndMs_0076F520 = (int32_t)(int64_t)((double)now + g_BlendBackMs_0076F578);
    }

    float progress = ClampedBlendProgress();
    Matrix_t_operatorAssign_004ADEE0(&wanted, playerView);
    if (playerView != nullptr) {
        Mem_Free_00580EF0(playerView);
    }
    BlendMatrices_005B0FC0(self, g_TargetMatrix_0076F52C, &wanted, progress);
    *position = savedPosition;

    if (progress >= 1.0f) {
        g_IsBlending_0076F524 = false;
        g_IsTargetActive_0076F526 = false;
        if (g_TargetMatrix_0076F52C != nullptr) {
            Mem_Free_00580EF0(g_TargetMatrix_0076F52C);
        }
        g_TargetMatrix_0076F52C = nullptr;
        g_BlendingBack_0076F525 = false;
    }
}

// Finds how much of the way from `centre` to the wanted position is free, and sets the wanted distance:
// at once when it gets shorter, step by step when it gets longer. The collision radius also moves step
// by step to a size for what the player is doing. Returns the free fraction, without the smoothing.
// @fn 0x005B1620 st0(ecx,s0,s1)
extern "C" float ResolveCollision_005B1620(CPlayer* self, const Vec4* centre, const Vec4* wantedPosition)
{
    Vec4 movement = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&movement, &g_LastCentre_0076F230, centre);
    float moved = Vec3_Length_0060DA40(&movement);
    bool isFast = (moved > 0.1f && CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0) ||
                  CPedBodyAnim_t_IsSneakRunning_004903F0(self->m_pBodyAnim) != 0 ||
                  CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) != 0;
    int32_t state = self->m_pBodyAnim->currentState;
    bool isLow = state == BODY_STATE_CRAWL || state == BODY_STATE_36;

    double radius = g_CollisionRadius_0076F2C0;
    double change;
    if (isFast) {
        change = (radius - 0.3f) * 0.3f;
    } else if (isLow) {
        change = (radius - 0.2f) * 0.1f;
    } else {
        change = (radius - 1.0) * 0.5;
    }
    g_CollisionRadius_0076F2C0 = (float)(radius - change);
    g_LastCentre_0076F230 = *centre;

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, wantedPosition, centre);
    Vec4 line = direction;
    float distance = Vec3_Length_0060DA40(&direction);
    Vec3_Scale_0060D860(&direction, &direction, InverseOrZero(distance));

    Sub_005AED00();
    g_CollisionTriangleCount_0076F2D0 = 0;
    CollectTrianglesNearLine_005B03E0(centre, &line, distance, &direction);

    // Does the camera hit anything on the way to the distance of the last frame?
    int32_t hitCount = 0;
    SearchSphere_t sphere;  // same layout as ColSphere_t
    SearchSphere_t_Constructor_0043EA00(&sphere, centre, g_CollisionRadius_0076F2C0);
    Vec4 sweep = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&sweep, &direction, g_WantedDistance_0076F2DC * distance);
    int32_t unused;
    bool isBlocked = ColSphere_t_SweepTriangles_004DDC20((ColSphere_t*)&sphere, (word_t)&unused, g_CollisionTriangleCount_0076F2D0,
                                                         g_CollisionTriangles_0076F2C4, &sweep, g_SweepListA_0076F2C8,
                                                         &hitCount) != 0;

    float fraction = g_Distance_0076F2D8;
    if (AT(uint8_t, self->physics, 0x94) != 0 && Sub_005182D0((CObstacleProbe_t*)CPed_GetObstacleProbe_004F9410(self)) != 0 &&
        AT(int32_t, CPed_GetObstacleProbe_004F9410(self), 0xD0) == PROBE_CLIMB_OVER_HIGH) {
        fraction = g_LastDistance_006D1254;
    } else if (isBlocked) {
        if (IsScopeOverlayActive_00598150() != 0) {
            fraction = 0.05f;
        } else {
            SweepSphere_005B0BD0(&fraction, hitCount, centre, distance, &direction);
        }
    }

    double smoothed = fraction;
    double last = g_LastDistance_006D1254;
    if (!(last >= fraction)) {
        smoothed = last - (last - fraction) * g_DistanceGrowRate_0076F514;
    }
    g_WantedDistance_0076F2DC = (float)smoothed;

    if (!g_IsLimitShrinking_0076F4FF) {
        g_IsLimitGrowing_0076F500 = true;
        if (g_TargetDistanceLimit_0076F2EC > g_WantedDistance_0076F2DC) {
            g_TargetDistanceLimit_0076F2EC = g_WantedDistance_0076F2DC;
        }
    }
    FreeCollisionMeshes_005B15B0();
    g_LastDistance_006D1254 = g_WantedDistance_0076F2DC;
    return fraction;
}

// Works out the camera's position and matrix for this frame around the point `centre`.
// @fn 0x005B1960 void(ecx,s0,s1,s2,s3)
extern "C" void ComputeCamera_005B1960(CPlayer* self, Vec4* cameraPosition, const Vec4* centre, Matrix* cameraMatrix,
                                       const Matrix* matrix)
{
    Vec4 wantedPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 pivot = *centre;
    ComputePositions_00434FA1(self, cameraPosition, &pivot, (word_t)cameraMatrix, matrix, &wantedPosition);
    UpdateDistance_005AEE60(self);
    UpdateTargetDistance_005B09B0(self);
    ResolveCollision_005B1620(self, &pivot, &wantedPosition);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &wantedPosition, &pivot);
    if ((self->pedFlags & PED_AIMING) != 0 && CPed_IsHoldingThrowable_004F8A20(self) != 0) {
        // aiming a throw: 0.9 m to the side
        Vec4 flat = {offset.x, 0.0f, offset.z, offset.w};
        if (!IsZero(flat)) {
            Normalise(&flat);
        }
        offset.x = (float)((double)flat.z * 0.9f + offset.x);
        offset.z = (float)(offset.z - (double)flat.x * 0.9f);
    }

    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, &offset, g_WantedDistance_0076F2DC);
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, &pivot, &scaled);
    *cameraPosition = sum;

    if (IsScopeOverlayActive_00598150() == 0) {
        // Very close: slide sideways and back to the player's real position
        float closeDistance = CPlayer_IsFreeAiming_00599290(self) ? 0.24f : 0.4f;
        Vec4 shift = {0.0f, 0.0f, 0.0f, 0.0f};
        if (closeDistance > g_WantedDistance_0076F2DC) {
            float amount = (float)(1.0 - (double)g_WantedDistance_0076F2DC / closeDistance);
            Vec4 toCentre = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&toCentre, centre, &pivot);
            shift = {toCentre.x, 0.0f, toCentre.z, toCentre.w};
            Vec3_Scale_0060D860(&shift, &shift, amount);
        }
        Vec3_Add_0060D800(cameraPosition, cameraPosition, &shift);
        Vec3_Add_0060D800(&pivot, &pivot, &shift);
    }

    pivot.y = pivot.y - g_FollowHeight_0076F2BC;
    ComputeCameraMatrix_005AEDF0(cameraPosition, &pivot, cameraMatrix, matrix);
}

// Updates the camera's frame while it follows the player. In free look it sits at the player's head and
// turns with the look angles, or stays at a fixed position while that one's frame count runs.
// @fn 0x005B1C70 void(ecx,s0,s1)
extern "C" void UpdateFollow_005B1C70(CPlayer* self, const Vec4* centre, const Matrix* matrix)
{
    Matrix* cameraMatrix = &CameraFrame(self->camera)->local;
    Vec4* position = Row(cameraMatrix, 3);

    if (!self->freeLookActive) {
        Matrix_SetIdentity_0057E390(cameraMatrix);
        ComputeCamera_005B1960(self, position, centre, cameraMatrix, matrix);
        return;
    }

    g_Shaking_0076F244 = 0;
    g_ShakeFramesLeft_0076F24C = 0;
    if (g_FixedPositionFrames_0076F65C != 0.0f) {
        if (g_FixedPositionFrames_0076F65C > 0.0f) {
            g_FixedPositionFrames_0076F65C = (float)(g_FixedPositionFrames_0076F65C - 1.0);
        }
        *position = g_FixedPosition_0076F640;
        return;
    }

    Frame_t* head = (Frame_t*)CPed_GetBoneNode_004F7E00(self, BONE_HEAD);
    if (head->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(head);
    }
    float height = head->world.m[3][1] - EntityFrame(self)->local.m[3][1];
    Vec4 offset = {0.0f, (float)((double)height + 0.1f), 0.0f, 0.0f};

    const CPedBodyAnim_t* body = self->m_pBodyAnim;
    float heading = self->heading;
    if (body->currentState >= BODY_STATE_FIRST_TURNED && body->currentState <= BODY_STATE_LAST_TURNED) {
        heading = (float)(heading + 180.0);
        offset.z = 0.35f;
    }
    if (body->currentState == BODY_STATE_36) {
        int32_t anim = body->animIds[BODY_STATE_36];
        if ((anim >= 0x7BB && anim < 0x7BE) || (anim >= 0x7C1 && anim < 0x7C4)) {
            heading = (float)(heading - 150.0);
            offset.z = (float)((double)offset.z + 0.1f);
        }
        if ((anim >= 0x7BE && anim < 0x7C1) || (anim >= 0x7C4 && anim < 0x7C7)) {
            heading = (float)(heading + 150.0);
            offset.z = (float)((double)offset.z + 0.1f);
        }
    }

    float yaw = (float)((double)self->lookPitch + heading + self->turnDelta);  // the two look angles are named the wrong way round (?)
    Matrix_SetRotateAxisAngle_0057E440(cameraMatrix, &g_AxisY_006B3228, yaw);
    Vec4 rotated = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&rotated, &offset, cameraMatrix);
    Matrix_Rotate_0057F6A0(cameraMatrix, &g_AxisX_006B3218, self->lookYaw);

    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, Row(&EntityFrame(g_Player_00789490)->local, 3), &rotated);
    *position = sum;
}

static inline float PathFraction(const CameraPath_t* path, float now)
{
    return (float)(((double)now - path->startTime) / path->duration);
}

// Moves the camera along its running paths: one for the position and one for the point it looks at. At
// the end of a path its callback gets the path's name. Returns false when no path runs.
// @fn 0x005CA1D0 al(s0)
extern "C" bool CameraPath_t_Update_005CA1D0(Camera_t* camera)
{
    if (!g_CameraPathActive2_00789795 && !g_CameraPathActive_00789794) {
        return false;
    }

    Matrix* cameraMatrix = &CameraFrame(camera)->local;
    Vec4* position = Row(cameraMatrix, 3);
    float now = (float)((double)g_GameTimeMs_006ECE6C / MS_PER_SECOND);

    if (g_CameraPathActive_00789794) {
        float fraction = PathFraction(g_PositionPath_00789798, now);
        if (fraction >= 1.0f) {
            fraction = 1.0f;
            g_CameraPathActive_00789794 = false;
            if (g_ScriptTargetSet_0076F57C) {
                StopTargetBlend_005AEFA0(0, 0.0f);
            }
            CallC<void>(g_PositionPath_00789798->onFinished, &g_PositionPath_00789798->name[0]);
        }
        CameraPath_t_Evaluate_005CA080(g_PositionPath_00789798, fraction, position);
        if (AT(int32_t, g_PositionPath_00789798, 0x34) != 0) {  // position only
            return true;
        }
    }

    if (g_CameraPathActive2_00789795) {
        float fraction = PathFraction(g_LookAtPath_0078979C, now);
        if (fraction >= 1.0f) {
            fraction = 1.0f;
            g_CameraPathActive2_00789795 = false;
            CallC<void>(g_LookAtPath_0078979C->onFinished, &g_LookAtPath_0078979C->name[0]);
        }
        CameraPath_t_Evaluate_005CA080(g_LookAtPath_0078979C, fraction, &g_PathLookAt_007897A0);

        Vec4 view = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&view, &g_PathLookAt_007897A0, position);
        if (!IsZero(view)) {
            Normalise(&view);
        }
        Vec4* right = Row(cameraMatrix, 0);
        Vec4* up = Row(cameraMatrix, 1);
        Vec4* forward = Row(cameraMatrix, 2);
        *forward = view;

        const Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
        Vec4 cross = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&cross, &worldUp, forward);
        *right = cross;
        if (Vec3IsZero_0041A300(right) == 0) {
            Normalise(right);
        }

        cross = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&cross, forward, right);
        *up = cross;
        if (Vec3IsZero_0041A300(up) == 0) {
            Normalise(up);
        }
    }
    return true;
}

// Is the way from a preset's look-at point to its camera position free? Both are offsets in the player's
// space. `fraction` gets the free part of the way.
// @fn 0x005CAB50 al(s0,s1)
extern "C" bool FollowCamera_t_TryPosition_005CAB50(const CameraVecPair_t* pair, float* fraction)
{
    Matrix* playerMatrix = &EntityFrame(g_Player_00789490)->local;
    const Vec4* playerPosition = Row(playerMatrix, 3);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 lookAt = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&offset, (const Vec4*)pair->offset, playerMatrix);
    Vec3_RotateBy_00580390(&lookAt, (const Vec4*)pair->lookAt, playerMatrix);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, playerPosition, &lookAt);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};  // not used
    Vec3_Add_0060D800(&end, playerPosition, &offset);

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &offset, &lookAt);
    Vec4 line = direction;
    float distance = Vec3_Length_0060DA40(&direction);
    Vec3_Scale_0060D860(&direction, &direction, InverseOrZero(distance));
    *fraction = 1.0f;

    // Collect the triangles around the line
    int32_t hitCount = 0;
    g_CollisionTriangleCount_0076F2D0 = 0;
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&half, &line, 0.5f);
    Vec4 middle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&middle, &start, &half);
    SearchSphere_t around;  // same layout as ColSphere_t
    SearchSphere_t_Constructor_0043EA00(&around, &middle, (float)(distance * 0.5 + 0.5 + (double)0.01f));
    StreamedLevelSector* sector = g_LevelSector_00789468;
    Sphere_ForAllWorldTriangles_0060EBE0(GetWorld_005C31C0(false), sector, (ColSphere_t*)&around,
                                         (void*)&CountCollisionTriangles_005AED90, &direction);
    Sub_005AED00();
    g_TriangleUserData_0076F4F4 = &direction;
    ColSphere_t_CollectTriangles_004DE170((ColSphere_t*)&around, CAMERA_IGNORED_CLASSES, 0);

    // Move a sphere along it
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &start, 0.5f);
    Vec4 sweep = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&sweep, &direction, *fraction * distance);
    int32_t unused;
    if (ColSphere_t_SweepTriangles_004DDC20((ColSphere_t*)&sphere, (word_t)&unused, g_CollisionTriangleCount_0076F2D0,
                                            g_CollisionTriangles_0076F2C4, &sweep, g_SweepListA_0076F2C8, &hitCount) != 0) {
        SweepSphere_005B0BD0(fraction, hitCount, &start, distance, &direction);
        if (hitCount != 0) {
            FreeCollisionMeshes_005B15B0();
            return false;
        }
    }
    FreeCollisionMeshes_005B15B0();
    return true;
}

static bool PresetSelectionFailed()
{
    g_CurrentPreset_007897F0 = nullptr;
    g_PresetFailed_00789819 = true;
    return false;
}

// Replaces the chosen slot's blocked pairs by free ones from the same place in other slots (the last
// one found). False if a pair has no free replacement.
static bool ReplaceBlockedPairs()
{
    for (int32_t i = 0; i < g_PresetSlots_00789824[g_ChosenSlot_0078B1C4].numPairs; i++) {
        if (g_PresetSlots_00789824[g_ChosenSlot_0078B1C4].pairs[i] != NO_PAIR) {
            continue;
        }
        bool found = false;
        for (int32_t slot = 0; slot < g_NumSlots_0078B1C0; slot++) {
            int32_t pair = g_PresetSlots_00789824[slot].pairs[i];
            if (slot != g_ChosenSlot_0078B1C4 && pair != NO_PAIR) {
                g_PresetSlots_00789824[g_ChosenSlot_0078B1C4].pairs[i] = pair;
                found = true;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

// Starts a camera preset at the time `startTime`. The preset's pairs form groups (slots), each a
// complete run of camera places. Tests which are free of collisions, takes the first group that is all
// free, or else the one with the most free pairs, mended with pairs of the others, and plays it as the
// preset "ALTERNATIVE". Returns false if the preset is unknown or no group can be used.
// @fn 0x005CAE70 al(ecx,s0,s1,s2:b)
extern "C" bool FollowCamera_t_SelectPreset_005CAE70(void* /*camera*/, const char* name, float startTime, bool a3)
{
    g_0077D6AC = !a3;
    CameraPreset_t* preset = FollowCamera_t_FindPreset_005CA910(name);
    g_CurrentPreset_007897F0 = preset;
    if (preset == nullptr) {
        return false;
    }

    g_CurrentPairIndex_007897F8 = 0;
    g_PresetTime_00789820 = startTime;
    g_NumSlots_0078B1C0 = 0;
    g_NumFreePairs_0078B1BC = 0;
    g_ChosenSlot_0078B1C4 = -1;
    g_NumFreeSlots_0078B1C8 = 0;
    for (int32_t i = 0; i < MAX_PRESET_SLOTS; i++) {
        g_PresetSlots_00789824[i].numFree = 0;
        g_PresetSlots_00789824[i].numPairs = 0;
    }
    g_PresetEndTime_0078981C = g_PresetTime_00789820;

    // Test every pair
    bool isFirstSlot = true;
    for (int32_t i = 0; i < g_CurrentPreset_007897F0->numPairs; i++) {
        const CameraVecPair_t* pair = &g_CurrentPreset_007897F0->pairs[i];
        PresetSlot* slot = &g_PresetSlots_00789824[g_NumSlots_0078B1C0];
        if (isFirstSlot) {
            g_PresetEndTime_0078981C = pair->duration + g_PresetEndTime_0078981C;
        }

        float fraction;
        FollowCamera_t_TryPosition_005CAB50(pair, &fraction);
        int32_t mode = g_PresetTestMode_007897FC;
        if (mode == PRESET_MODE_ALWAYS) {
            fraction = 1.0f;
        } else if (mode > 0) {
            if (mode - 1 == g_NumSlots_0078B1C0) {
                fraction = pair->thr;
            } else if (mode - 4 == g_NumSlots_0078B1C0) {
                fraction = 1.0f;
            } else {
                fraction = -0.1f;
            }
        }

        if (pair->thr <= fraction) {
            slot->pairs[slot->numPairs] = i;
            slot->numFree++;
            g_NumFreePairs_0078B1BC++;
        } else {
            slot->pairs[slot->numPairs] = NO_PAIR;
        }
        slot->numPairs++;

        if (AT(uint8_t, pair, 0x28) != 0) {  // last pair of its slot
            if (slot->numFree == slot->numPairs) {
                g_FreeSlots_0078B120[g_NumFreeSlots_0078B1C8] = g_NumSlots_0078B1C0;
                g_NumFreeSlots_0078B1C8++;
            }
            isFirstSlot = false;
            g_NumSlots_0078B1C0++;
        }
    }

    if (g_NumFreePairs_0078B1BC <= 0) {
        return PresetSelectionFailed();
    }

    // Choose a slot
    if (g_NumFreeSlots_0078B1C8 > 0) {
        g_ChosenSlot_0078B1C4 = g_FreeSlots_0078B120[0];
    } else {
        int32_t most = 0;
        for (int32_t i = 0; i < g_NumSlots_0078B1C0; i++) {
            if (g_PresetSlots_00789824[i].numFree > most) {
                most = g_PresetSlots_00789824[i].numFree;
                g_ChosenSlot_0078B1C4 = i;
            }
        }
        // (bug) if the only free pairs come after the last complete slot, this reads slot -1
        if (!ReplaceBlockedPairs()) {
            return PresetSelectionFailed();
        }
    }

    // Copy its pairs
    const PresetSlot* chosen = &g_PresetSlots_00789824[g_ChosenSlot_0078B1C4];
    for (int32_t i = 0; i < chosen->numPairs; i++) {
        const CameraVecPair_t* from = &g_CurrentPreset_007897F0->pairs[chosen->pairs[i]];
        CameraVecPair_t* to = &g_AlternativePairs_006D4390[i];
        to->duration = from->duration;
        AT(Vec4, to->offset, 0) = AT(Vec4, from->offset, 0);
        AT(Vec4, to->lookAt, 0) = AT(Vec4, from->lookAt, 0);
        to->thr = from->thr;
        AT(uint8_t, to, 0x28) = AT(uint8_t, from, 0x28);
        to->roll = from->roll;
    }

    int32_t numPairs = chosen->numPairs;
    g_AlternativePreset_006D4364.numPairs = numPairs;
    g_AlternativePreset_006D4364.pairs = g_AlternativePairs_006D4390;
    g_CurrentPreset_007897F0 = &g_AlternativePreset_006D4364;
    g_PairEndTime_007897F4 = g_AlternativePairs_006D4390[0].duration + g_PresetTime_00789820;
    g_CurrentPair_007897EC = g_AlternativePairs_006D4390;
    g_CurrentPairIndex_007897F8 = 0;
    g_PresetEndTime_0078981C = g_PresetTime_00789820;
    for (int32_t i = 0; i < numPairs; i++) {
        g_PresetEndTime_0078981C = g_AlternativePairs_006D4390[i].duration + g_PresetEndTime_0078981C;
    }
    g_PresetFailed_00789819 = false;
    return true;
}
