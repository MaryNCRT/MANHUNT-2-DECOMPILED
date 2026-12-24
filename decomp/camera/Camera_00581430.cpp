// Cameras: the cutscene camera's spline tangents and per-frame update, the player camera's blended
// offsets, and the choice of offset and distance for the player's animation state.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CameraShake_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/FloatKey_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/PlayerCamera_t.h"

// MSVC 2005 std::vector
template <class T> struct StdVector {
    void* container;
    T* first;
    T* last;
    T* end;
};
typedef StdVector<CutsceneCamKey_t> CamKeyVector;

// The vector whose begin pointer is this field; the class header starts at that pointer.
template <class T> static inline StdVector<T>* VectorOf(T** first)
{
    return (StdVector<T>*)((void**)first - 1);
}

static const double PI = 3.1415927410125732;  // the float value, kept as a double
static const float KEY_MIN_SECONDS = 0.01f;   // keys closer than this are a cut
static const float DEFAULT_FOV = 45.0f;
static const float MIN_HALF_FOV = 2.0f;
static const float MAX_HALF_FOV = 80.0f;

static const float SHOULDER_BLEND_SPEED = 0.13f;
static const float WEAPON_BLEND_SPEED = 0.2f;
static const float DEFAULT_WEAPON_BLEND_SPEED = 0.013f;
static const float STANDING_HEIGHT = 1.3f;
static const float NEARLY_EQUAL = 0.0001f;

enum : int32_t { GAMESTATE_PLAYING = 1 };  // (?)

// Bones of an attached entity that carry the camera; the first kind is mirrored.
enum : int32_t { BONE_CAMERA_MIRRORED = 0xD74, BONE_CAMERA = 0xD75 };
enum : int32_t { BONE_FOOT_A = 0x3FB, BONE_FOOT_B = 0x431 };

enum : int32_t {  // CPedBodyAnim_t::currentState
    BODY_STATE_MOVE = 0x06,
    BODY_STATE_0F = 0x0F,
    BODY_STATE_CLIMB_MOVE = 0x18,
    BODY_STATE_1B = 0x1B,
    BODY_STATE_1C = 0x1C,
    BODY_STATE_20 = 0x20,
    BODY_STATE_36 = 0x36,
    BODY_STATE_WALL_FIRE = 0x37,
    BODY_STATE_CRAWL = 0x45,
};

enum : int32_t {  // CPed::pedState
    PED_STATE_CRAWL = 5,
    PED_STATE_CROUCH = 6,
    PED_STATE_7 = 7,
    PED_STATE_DIVE = 8,  // (?)
    PED_STATE_E = 14,
    PED_STATE_11 = 17,
};

enum : int32_t {  // CCollectable type
    WEAPON_GLOCK = 0x29,
    WEAPON_SHOTGUN = 0x2E,
    WEAPON_SHOTGUN_TORCH = 0x2F,
    WEAPON_COLT = 0x31,
    WEAPON_SNIPER_RIFLE = 0x32,
    WEAPON_82 = 0x82,
    WEAPON_CROSSBOW = 0x83,
};

enum : int32_t { INPUT_MIRROR_SHOULDER = 2, INPUT_REVERSE_VIEW = 23 };  // (?)
enum : uint32_t { PED_FLAG_AIMING = 0x1000 };                             // (?)

// Sets of shake parameters of the player camera
enum : int32_t { SHAKE_CRAWL_MOVING = 4, SHAKE_EXECUTION = 5, SHAKE_CUTSCENE = 6 };

extern "C" {
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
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
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0043DB80 eax(ecx,s0)
Vec4* Vec3DivideScalar_0043DB80(Vec4* self, float divisor);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* source);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0041A2E0 eax(s0)
int32_t FloorToInt_0041A2E0(float x);
// @abi 0x0057DB80 st0(s0)
float SinF_0057DB80(int32_t degrees);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);  // Matrix constructor
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0057F5A0 void(ecx,s0)
void Matrix_PreMultiply_0057F5A0(Matrix* self, const Matrix* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0042BB60 eax(ecx,s0)
int32_t Hierarchy_t_FindBoneIndexById_0042BB60(Hierarchy_t* self, int32_t boneId);
// @abi 0x00522BD0 void(ecx,s0)
void SetViewWindow_00522BD0(Camera_t* self, const Vec2* window);

// @abi 0x00581210 eax(ecx)
int32_t vector_SizeCamKey_00581210(const CamKeyVector* self);
// @abi 0x005821B0 st0(ecx)
float CutsceneCamera_t_GetTime_005821B0(CutsceneCamera_t* self);
// @abi 0x00582280 void(ecx,s0,s1,s2)
void CutsceneCamera_t_SampleFloatKeys_00582280(CutsceneCamera_t* self, const StdVector<FloatKey_t>* keys, float* out,
                                               int32_t* index);
// @abi 0x00582860 void(ecx,s0,s1,s2)
void CutsceneCamera_t_SampleVectorKeys_00582860(CutsceneCamera_t* self, CamKeyVector* keys, Vec4* out,
                                                int32_t* index);
// @abi 0x00581E80 void(ecx,s0,s1)
void CutsceneCamera_t_SmoothCamera_00581E80(CutsceneCamera_t* self, const Vec4* position, const Vec4* target);
// @abi 0x00595630 void(ecx,s0:b)
void CameraShake_t_SetEnabled_00595630(CameraShake_t* self, uint8_t enabled);
// @abi 0x005911F0 void(ecx,s0)
void PlayerCamera_t_SetShakeIndex_005911F0(PlayerCamera_t* self, word_t index);
// @abi 0x00591150 st0(ecx)
float Sub_00591150(PlayerCamera_t* self);  // the default distance, PlayerCamera_t+61C

// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x005168C0 st0(s0)
float GetCrawlHeight_005168C0(CPed* ped);
// @abi 0x00515B80 st0()
float GetPlayerBodyBoneHeight_00515B80();
// @abi 0x005170C0 st0()
float GetPlayerCameraHeight618_005170C0();
// @abi 0x004F9410 eax(ecx)
CObstacleProbe_t* CPed_GetObstacleProbe_004F9410(CPed* self);
// @abi 0x005182D0 al(ecx)
uint8_t Sub_005182D0(CObstacleProbe_t* self);  // returns climbingOn
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);

extern float g_FrameTime_006ECE68;     // seconds
extern int32_t g_GameState_006D3834;   // 1 while playing (?)
extern float g_AspectScale_0075A944;
extern CPlayer* g_Player_00789490;
extern PlayerCamera_t g_PlayerCamera_0076F240;

// Half the tension of the first cutscene camera ever used (a static local)
extern float g_TangentScale_0076D89C;
extern uint32_t g_TangentScaleReady_0076D8A0;  // bit 0

extern Vec4 g_AimSway_0076DE70;  // (?) added to the free aim look-at offset

// Members of the player camera, addressed directly
extern float g_WantedDistance_0076F2DC;
extern float g_PreviousWantedDistance_0076F2E0;
extern Vec4 g_DefaultOffset_0076F2F0;
extern Vec4 g_AimOffset_0076F300;
extern Vec4 g_AimOffset82_0076F310;
extern float g_DistanceAdjust_0076F320;  // fraction the offsets move each frame
extern float g_DefaultDistance_0076F324;

extern uint8_t g_SnapCameraParams_0076F222;  // take the offset over at once, one time
extern float g_RightDistance_0076F224;
extern float g_LeftDistance_0076F228;
extern Vec4 g_RightOffset_006D1274;
extern Vec4 g_LeftOffset_006D1284;
extern float g_RightBlendSpeed_006D0D4C;
extern float g_LeftBlendSpeed_006D124C;
extern float g_OtherDistance_006D0CCC;
extern float g_LookBlendSpeed_006D1250;
extern float g_LookScaleRight_006D1294;  // how far the stick moves the offset, per direction
extern float g_LookScaleUp_006D1298;
extern float g_LookScaleLeft_006D129C;
extern float g_LookScaleDown_006D12A0;
extern float g_StickX_0076BE84;  // (?)
extern float g_StickY_0076BE88;  // (?)
extern Vec4 g_ZeroVector_0076CAC0;
extern float g_CrouchCameraHeight_0076F850;
}

static inline Vec4& Row(Matrix* matrix, int row)
{
    return *(Vec4*)matrix->m[row];
}

// The offsets are stored as four floats although the class declares three.
static inline Vec4& AsVec4(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline uint32_t KeyCount(const CamKeyVector* keys)
{
    return keys->first == nullptr ? 0 : (uint32_t)(keys->last - keys->first);
}

// The vector's checked operator[]
static inline CutsceneCamKey_t& KeyAt(CamKeyVector* keys, uint32_t index)
{
    if (keys->first == nullptr || (uint32_t)(keys->last - keys->first) <= index) {
        _invalid_parameter_noinfo_00618954();
    }
    return keys->first[index];
}

static inline Vec4& KeyValue(CutsceneCamKey_t& key)
{
    return *(Vec4*)key.value;
}

// Bezier control point after the key
static inline Vec4& KeyControlLeaving(CutsceneCamKey_t& key)
{
    return AT(Vec4, &key, 0x14);
}

// Bezier control point before the key
static inline Vec4& KeyControlArriving(CutsceneCamKey_t& key)
{
    return AT(Vec4, &key, 0x24);
}

// Works out the Bezier control points of a position or target track from its keys.
// @fn 0x00581430 void(ecx,s0)
extern "C" void CutsceneCamera_t_CalcTangents_00581430(CutsceneCamera_t* self, CamKeyVector* keys)
{
    if (KeyCount(keys) < 2) {
        return;
    }
    if ((g_TangentScaleReady_0076D8A0 & 1) == 0) {
        g_TangentScaleReady_0076D8A0 |= 1;
        g_TangentScale_0076D89C = (float)(self->tension * 0.5);
    }

    // The first key has only a neighbour after it.
    Vec4 value = KeyValue(KeyAt(keys, 0));
    Vec4 neighbour = KeyValue(KeyAt(keys, 1));
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, &neighbour, &value);
    Vec4 slope = delta;
    Vec3_Scale_0060D860(&slope, &slope, g_TangentScale_0076D89C);
    Vec4 control = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&control, &value, &slope);
    KeyControlLeaving(KeyAt(keys, 0)) = control;
    KeyControlArriving(KeyAt(keys, 0)) = value;

    // The last key has only a neighbour before it.
    value = KeyValue(KeyAt(keys, KeyCount(keys) - 1));
    neighbour = KeyValue(KeyAt(keys, KeyCount(keys) - 2));
    delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, &neighbour, &value);
    slope = delta;
    Vec3_Scale_0060D860(&slope, &slope, g_TangentScale_0076D89C);
    KeyControlLeaving(KeyAt(keys, KeyCount(keys) - 1)) = value;
    control = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&control, &value, &slope);
    KeyControlArriving(KeyAt(keys, KeyCount(keys) - 1)) = control;

    for (uint32_t i = 1; i < (uint32_t)vector_SizeCamKey_00581210(keys) - 1; i++) {
        const Vec4* here = &KeyValue(KeyAt(keys, i));
        Vec4 toNext = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toNext, &KeyValue(KeyAt(keys, i + 1)), here);
        here = &KeyValue(KeyAt(keys, i));
        Vec4 toPrevious = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toPrevious, &KeyValue(KeyAt(keys, i - 1)), here);

        slope = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&slope, &toNext, &toPrevious);
        Vec3_Scale_0060D860(&slope, &slope, g_TangentScale_0076D89C);
        Vec4 leaving = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&leaving, &KeyValue(KeyAt(keys, i)), &slope);
        KeyControlLeaving(KeyAt(keys, i)) = leaving;

        delta = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&delta, &toPrevious, &toNext);
        slope = delta;
        Vec3_Scale_0060D860(&slope, &slope, g_TangentScale_0076D89C);
        Vec4 arriving = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&arriving, &KeyValue(KeyAt(keys, i)), &slope);
        KeyControlArriving(KeyAt(keys, i)) = arriving;
    }

    // At a cut (two keys at almost the same time) flatten the curve on both sides of it.
    for (uint32_t i = 0; i < (uint32_t)vector_SizeCamKey_00581210(keys) - 1; i++) {
        const float* nextTime = &KeyAt(keys, i + 1).time;
        float gap = (float)((double)*nextTime - KeyAt(keys, i).time);
        gap = (float)fabs(gap);
        if (gap < KEY_MIN_SECONDS) {
            const Vec4* from = &KeyValue(KeyAt(keys, i));
            KeyControlArriving(KeyAt(keys, i)) = *from;
            from = &KeyValue(KeyAt(keys, i + 1));
            KeyControlLeaving(KeyAt(keys, i + 1)) = *from;
        }
    }
}

// Sets the camera's view window for a full field of view in degrees.
static inline void ApplyFieldOfView(Camera_t* camera, float fov)
{
    fov = (float)(fov * 0.5);
    if (fov < MIN_HALF_FOV) {
        fov = MIN_HALF_FOV;
    } else if (fov > MAX_HALF_FOV) {
        fov = MAX_HALF_FOV;
    }
    float radians = (float)(fov * PI / 180.0);
    Vec2 window;
    window.x = (float)tan(radians);
    window.y = (float)((double)window.x * g_AspectScale_0075A944);
    SetViewWindow_00522BD0(camera, &window);
}

// Moves the renderer camera along the cutscene: by the camera bone of an attached entity, or by the
// key tracks. Returns whether the camera is under the cutscene's control.
// @fn 0x00582D40 al(ecx,s0)
extern "C" bool CutsceneCamera_t_Update_00582D40(CutsceneCamera_t* self, Camera_t* camera)
{
    float now = CutsceneCamera_t_GetTime_005821B0(self);
    self->frameTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    if (self->isStopped) {
        return true;
    }
    if (!self->isPlaying) {
        if (g_GameState_006D3834 == GAMESTATE_PLAYING) {
            self->startTime = now;
            return false;
        }
        now = 0.0f;
    }

    CEntity* entity = (CEntity*)self->attachEntity;
    if (entity != nullptr) {
        bool mirrored = true;
        int32_t bone = Hierarchy_t_FindBoneIndexById_0042BB60(((Clump_t*)entity->clump)->hierarchy,
                                                              BONE_CAMERA_MIRRORED);
        if (bone == -1) {
            mirrored = false;
            entity = (CEntity*)self->attachEntity;
            bone = Hierarchy_t_FindBoneIndexById_0042BB60(((Clump_t*)entity->clump)->hierarchy, BONE_CAMERA);
            if (bone == -1) {
                return false;
            }
        }
        entity = (CEntity*)self->attachEntity;
        CallThis<void>(VFUNC(entity, 0x50), entity, 0);

        entity = (CEntity*)self->attachEntity;
        Frame_t* boneFrame = ((Clump_t*)entity->clump)->hierarchy->bones[bone].attachedFrame;
        self->cameraMatrix = &((Frame_t*)camera->frame)->local;
        if (boneFrame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(boneFrame);
        }
        Matrix_Assign_0057E6F0(self->cameraMatrix, &boneFrame->world);
        if (mirrored) {
            Matrix flip;
            Sub_00476DE0(&flip);
            Matrix_SetIdentity_0057E390(&flip);
            flip.m[0][0] = -1.0f;
            flip.m[2][2] = -1.0f;
            Matrix_PreMultiply_0057F5A0(self->cameraMatrix, &flip);
        }
        Vec4 xAxis = {1.0f, 0.0f, 0.0f, 0.0f};
        Matrix_Rotate_0057F6A0(self->cameraMatrix, &xAxis, -90.0f);

        float fov = DEFAULT_FOV;
        CutsceneCamera_t_SampleFloatKeys_00582280(self, VectorOf(&self->fovKeysBegin), &fov, &self->fovIndex);
        ApplyFieldOfView(camera, fov);
        return true;
    }

    self->time = now;
    float fov = DEFAULT_FOV;
    float roll = 0.0f;
    Vec4 position = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 target = {0.0f, 0.5f, 1.0f, 0.0f};
    CutsceneCamera_t_SampleVectorKeys_00582860(self, VectorOf(&self->positionKeysBegin), &position, &self->positionIndex);
    CutsceneCamera_t_SampleVectorKeys_00582860(self, VectorOf(&self->targetKeysBegin), &target, &self->targetIndex);
    CutsceneCamera_t_SampleFloatKeys_00582280(self, VectorOf(&self->fovKeysBegin), &fov, &self->fovIndex);
    CutsceneCamera_t_SampleFloatKeys_00582280(self, VectorOf(&self->rollKeysBegin), &roll, &self->rollIndex);
    CutsceneCamera_t_SmoothCamera_00581E80(self, &position, &target);

    // Build the look-at matrix.
    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&forward, &target, &position);
    if (Vec3IsZero_0041A300(&forward)) {
        return true;
    }
    Vec3Normalise_0041A840(&forward);
    self->cameraMatrix = &((Frame_t*)camera->frame)->local;
    Row(self->cameraMatrix, 2) = forward;

    Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &worldUp, &Row(self->cameraMatrix, 2));
    if (!Vec3IsZero_0041A300(&right)) {
        Vec3Normalise_0041A840(&right);
    }
    Row(self->cameraMatrix, 0) = right;

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, &Row(self->cameraMatrix, 2), &Row(self->cameraMatrix, 0));
    if (!Vec3IsZero_0041A300(&up)) {
        Vec3Normalise_0041A840(&up);
    }
    Row(self->cameraMatrix, 1) = up;

    Vec4 origin = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&origin, &position, self->positionOffset);
    Row(self->cameraMatrix, 3) = origin;

    CameraShake_t* shake = g_Player_00789490->cameraShake;
    if (AT(uint8_t, self, 0x34) != 0) {  // the cutscene wants a shaking camera
        CameraShake_t_SetEnabled_00595630(shake, 1);
        PlayerCamera_t_SetShakeIndex_005911F0(&g_PlayerCamera_0076F240, SHAKE_CUTSCENE);
    } else {
        CameraShake_t_SetEnabled_00595630(shake, 0);
    }

    Vec4 zAxis = {0.0f, 0.0f, 1.0f, 0.0f};
    Matrix_Rotate_0057F6A0(self->cameraMatrix, &zAxis, roll);
    ApplyFieldOfView(camera, fov);
    return true;
}

// Moves an offset towards its target by a fraction of the way.
static inline void BlendOffset(Vec4* current, const Vec4* target, const float* fraction)
{
    Vec4 oldPart = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&oldPart, current, (float)(1.0 - *fraction));
    Vec4 newPart = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&newPart, target, *fraction);
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, &newPart, &oldPart);
    *current = sum;
}

// Blends the player camera's three current offsets towards those for free aiming, the reversed view
// or normal play, and picks the shake that suits what the player does.
// @fn 0x005917A0 void(ecx,s0)
extern "C" void PlayerCamera_t_UpdateOffsets_005917A0(PlayerCamera_t* self, CPlayer* player)
{
    if (player == nullptr) {
        return;
    }
    const float* blend = &AT(float, self, 0xE0);
    Vec4* currentThird = &AT(Vec4, self, 0x5E0);
    Vec4* currentLookAt = &AT(Vec4, self, 0x5F0);
    Vec4* currentPosition = &AT(Vec4, self, 0x600);
    Vec4 wanted;

    if (CPlayer_IsFreeAiming_00599290(player)) {
        wanted = AsVec4(self->aimPositionOffset);
    } else if (player->inputs[INPUT_REVERSE_VIEW] != 0) {
        wanted = AsVec4(self->reversePositionOffset);
    } else {
        wanted = AsVec4(self->thirdOffset);
    }
    BlendOffset(currentThird, &wanted, blend);

    if (CPlayer_IsFreeAiming_00599290(player)) {
        wanted = AsVec4(self->aimLookAtOffset);
        Vec4 sway = g_AimSway_0076DE70;
        Vec3_Add_0060D800(&wanted, &wanted, &sway);
    } else if (player->inputs[INPUT_REVERSE_VIEW] != 0) {
        wanted = AT(Vec4, self, 0x5C0);
    } else {
        wanted = AsVec4(self->lookAtOffset);
    }
    BlendOffset(currentLookAt, &wanted, blend);

    if (CPlayer_IsFreeAiming_00599290(player)) {
        const CPedBodyAnim_t* bodyAnim = player->m_pBodyAnim;
        wanted = AsVec4(self->aimThirdOffset);
        int32_t anim = bodyAnim->animIds[bodyAnim->currentState];
        if (anim == 0x7C7 || anim == 0x7C9 || anim == 0x7CB || anim == 0x7D3 || anim == 0x7CD) {
            wanted.x = (float)((double)wanted.x - g_AimSway_0076DE70.x);
        }
    } else if (player->inputs[INPUT_REVERSE_VIEW] != 0) {
        wanted = AT(Vec4, self, 0x5D0);
    } else if (CPedBodyAnim_t_IsFallenOrDying_00427261(player->m_pBodyAnim) ||
               (player->target != nullptr &&
                CPedBodyAnim_t_IsFallenOrDying_00427261(player->target->m_pBodyAnim))) {
        // Look lower when the player or his target lies on the ground.
        wanted = AsVec4(self->positionOffset);
        wanted.y = (float)(wanted.y - 1.25);
    } else {
        wanted = AsVec4(self->positionOffset);
    }
    BlendOffset(currentPosition, &wanted, blend);

    if (CPlayer_IsFreeAiming_00599290(player)) {
        // How much of the way from the normal to the aiming offset is left
        Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&difference, &wanted, &self->positionOffset);
        float whole = Vec3_Length_0060DA40(&difference);
        difference = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&difference, &wanted, currentPosition);
        float left = Vec3_Length_0060DA40(&difference);
        if (whole < 0.01f) {
            AT(float, self, 0x64) = 1.0f;  // the original overwrites it at once
        }
        AT(float, self, 0x64) = (float)((double)left / whole);
    }

    if (CPlayer_IsExecuting_005981B0(g_Player_00789490)) {
        PlayerCamera_t_SetShakeIndex_005911F0(self, SHAKE_EXECUTION);
        return;
    }
    int32_t moveMode = g_Player_00789490->moveMode;
    int32_t pedState = g_Player_00789490->pedState;
    bool moving = CPedBodyAnim_t_IsMoving_00420320(g_Player_00789490->m_pBodyAnim) != 0;
    switch (moveMode) {
    case 0:
        if (pedState == PED_STATE_CRAWL && moving) {
            PlayerCamera_t_SetShakeIndex_005911F0(self, SHAKE_CRAWL_MOVING);
        } else {
            PlayerCamera_t_SetShakeIndex_005911F0(self, 0);
        }
        break;
    case 1:
        PlayerCamera_t_SetShakeIndex_005911F0(self, 1);
        break;
    case 2:
        PlayerCamera_t_SetShakeIndex_005911F0(self, 2);
        break;
    case 3:
        PlayerCamera_t_SetShakeIndex_005911F0(self, 3);
        break;
    }
}

// What GetCameraParams chooses
struct CameraParams {
    float blendSpeed;  // how far the offset moves in one frame
    float distance;
    Vec4 offset;       // from the player's position, in his own axes
};

static inline void UseRightShoulder(CameraParams* params)
{
    params->offset = g_RightOffset_006D1274;
    params->blendSpeed = g_RightBlendSpeed_006D0D4C;
    params->distance = g_RightDistance_0076F224;
}

static inline void UseLeftShoulder(CameraParams* params)
{
    params->offset = g_LeftOffset_006D1284;
    params->blendSpeed = g_LeftBlendSpeed_006D124C;
    params->distance = g_LeftDistance_0076F228;
}

static inline void UseHighView(CameraParams* params)
{
    params->offset = {-0.3f, 2.0f, 0.0f, 0.0f};
    params->blendSpeed = SHOULDER_BLEND_SPEED;
    params->distance = g_OtherDistance_006D0CCC;
}

// The offset for the weapon in hand
static inline void UseWeaponView(CPlayer* self, CameraParams* params)
{
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) == nullptr) {
        return;
    }
    switch (CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self))) {
    case WEAPON_GLOCK:
    case WEAPON_SHOTGUN:
    case WEAPON_SHOTGUN_TORCH:
    case WEAPON_COLT:
        Vec4_t_Set_00414BF0(&params->offset, &g_AimOffset_0076F300);
        params->blendSpeed = WEAPON_BLEND_SPEED;
        break;
    case WEAPON_SNIPER_RIFLE:
    case WEAPON_CROSSBOW:
        g_DistanceAdjust_0076F320 = 1.0f;
        Vec4_t_Set_00414BF0(&params->offset, &g_AimOffset_0076F300);
        params->offset.x = (float)((double)params->offset.x + 0.1f);
        params->blendSpeed = WEAPON_BLEND_SPEED;
        break;
    case WEAPON_82:
        Vec4_t_Set_00414BF0(&params->offset, &g_AimOffset82_0076F310);
        params->blendSpeed = WEAPON_BLEND_SPEED;
        break;
    default:
        params->offset = g_AimOffset_0076F300;
        params->blendSpeed = DEFAULT_WEAPON_BLEND_SPEED;
        break;
    }
    params->distance = Sub_00591150(&g_PlayerCamera_0076F240);
}

// Works out the point the player camera turns about: adds an offset to `position` that depends on the
// player's animation, weapon and posture, turned by `matrix`. Also moves the default distance along.
// With `useRequestedState` the coming animation state counts and the offset applies without blending.
// @fn 0x005AF950 void(ecx,s0,s1,s2)
extern "C" void GetCameraParams_005AF950(CPlayer* self, Vec4* position, const Matrix* matrix,
                                         int32_t useRequestedState)
{
    // The blended offset and its speed, kept in the player
    Vec4* blended = &AT(Vec4, self, 0x1064);
    float* blendStep = &AT(float, self, 0x1074);

    CameraParams params;
    params.offset = g_DefaultOffset_0076F2F0;
    params.distance = Sub_00591150(&g_PlayerCamera_0076F240);
    params.blendSpeed = SHOULDER_BLEND_SPEED;
    g_DistanceAdjust_0076F320 = 0.24f;

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t bodyState;
    if (useRequestedState != 0) {
        bodyState = bodyAnim->requestedState;
        g_PreviousWantedDistance_0076F2E0 = g_WantedDistance_0076F2DC;
    } else {
        bodyState = bodyAnim->currentState;
    }

    switch (bodyState) {
    case BODY_STATE_MOVE:
        if (self->pedFlags & PED_FLAG_AIMING) {
            UseWeaponView(self, &params);
        }
        break;
    case BODY_STATE_0F:
        switch (self->m_pBodyAnim->animIds[BODY_STATE_0F]) {
        case 0x45B:
        case 0x45D:
            UseRightShoulder(&params);
            break;
        case 0x45C:
        case 0x45E:
            UseLeftShoulder(&params);
            break;
        default:
            UseHighView(&params);
            break;
        }
        break;
    case BODY_STATE_CLIMB_MOVE:
        params.offset = {-0.3f, 0.0f, 0.0f, 0.0f};
        *blended = {-0.3f, 0.0f, 0.0f, 0.0f};
        break;
    case BODY_STATE_1B:
    case BODY_STATE_1C:
    case BODY_STATE_20:
        UseWeaponView(self, &params);
        break;
    case BODY_STATE_36:
        bodyAnim = self->m_pBodyAnim;
        if (CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim)->speed >= 0.0f) {
            switch (bodyAnim->animIds[BODY_STATE_36]) {
            case 0x7BB:
            case 0x7BC:
            case 0x7BD:
            case 0x7C1:
            case 0x7C2:
            case 0x7C3:
                UseRightShoulder(&params);
                break;
            case 0x7BE:
            case 0x7BF:
            case 0x7C0:
            case 0x7C4:
            case 0x7C5:
            case 0x7C6:
                UseLeftShoulder(&params);
                break;
            default:
                UseHighView(&params);
                break;
            }
        }
        break;
    }

    // The height follows the posture.
    switch (self->pedState) {
    case PED_STATE_CRAWL:
        params.offset = g_ZeroVector_0076CAC0;
        params.offset.y = GetPlayerBodyBoneHeight_00515B80();
        break;
    case PED_STATE_CROUCH:
        params.offset.y = GetCrawlHeight_005168C0(self);
        break;
    case PED_STATE_7:
        params.offset = g_ZeroVector_0076CAC0;
        params.offset.y = GetPlayerCameraHeight618_005170C0();
        break;
    case PED_STATE_DIVE:
        if (self->m_pBodyAnim->currentState == BODY_STATE_CRAWL) {
            params.offset = g_ZeroVector_0076CAC0;
            params.offset.y = GetPlayerBodyBoneHeight_00515B80();
        } else if ((uint8_t)CPed_IsCrouching_004F8D70(self) != 0) {
            if (AT(uint8_t, self, 0x225) != 0) {
                params.offset.y = GetCrawlHeight_005168C0(self);
            } else {
                params.offset.y = g_CrouchCameraHeight_0076F850;
            }
        }
        break;
    case PED_STATE_E:
    case PED_STATE_11:
        bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->currentState != BODY_STATE_WALL_FIRE) {
            params.offset.y = STANDING_HEIGHT;
        } else if (bodyAnim->animIds[BODY_STATE_WALL_FIRE] >= 0x7CF) {
            // Rise smoothly from standing to aiming height over the length of the animation.
            float progress = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim)->currentTime;
            const CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim);
            progress = (float)((double)progress / ((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime);
            progress = (float)(progress * 180.0);
            progress = (float)((1.0 - SinF_0057DB80(FloorToInt_0041A2E0(progress) + 90)) * 0.5);
            params.offset.y =
                (float)(((double)g_AimOffset_0076F300.y - STANDING_HEIGHT) * progress + STANDING_HEIGHT);
        }
        break;
    }

    // In the reversed view the stick shifts the offset.
    if (self->inputs[INPUT_REVERSE_VIEW] != 0) {
        float stickX = g_StickX_0076BE84;
        float stickY = g_StickY_0076BE88;
        float length = (float)((double)stickX * stickX + (double)stickY * stickY);
        if (length > 0.0f) {
            length = (float)sqrt(length);
            stickX = (float)((double)stickX / length);
            stickY = (float)((double)stickY / length);
            if (stickX > 0.0f) {
                params.offset.x = (float)(params.offset.x - (double)stickX * g_LookScaleRight_006D1294);
            } else if (stickX < 0.0f) {
                params.offset.x = (float)((double)stickX * g_LookScaleLeft_006D129C + params.offset.x);
            }
            if (stickY > 0.0f) {
                params.offset.y = (float)((double)stickY * g_LookScaleUp_006D1298 + params.offset.y);
            } else if (stickY < 0.0f) {
                params.offset.y = (float)(params.offset.y - (double)stickY * g_LookScaleDown_006D12A0);
            }
            params.blendSpeed = g_LookBlendSpeed_006D1250;
        }
    }

    Vec4 worldOffset = {0.0f, 0.0f, 0.0f, 0.0f};
    if (g_SnapCameraParams_0076F222 != 0) {
        blended->x = params.offset.x;
        blended->y = params.offset.y;
        g_DefaultDistance_0076F324 = params.distance;
        Vec3_RotateBy_00580390(&worldOffset, blended, matrix);
        g_SnapCameraParams_0076F222 = 0;
    } else if (useRequestedState != 0) {
        params.offset.x = (float)((g_PreviousWantedDistance_0076F2E0 * 0.5 + 0.5) * params.offset.x);
        float side = params.offset.x < 0.0f ? -1.0f : 1.0f;
        params.offset.x = (float)((double)side * 0.1f + params.offset.x);
        Vec3_RotateBy_00580390(&worldOffset, &params.offset, matrix);
    } else {
        *blendStep = params.blendSpeed;
        Vec4 previous = *blended;
        Vec4 move = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&move, &params.offset, &previous);
        float length = Vec3_Length_0060DA40(&move);
        if (length > NEARLY_EQUAL) {
            if (*blendStep > length) {
                *blended = params.offset;
            } else {
                Vec3DivideScalar_0043DB80(&move, length);
                Vec4 step;
                Vec3_Add_0060D800(blended, blended, VectorScale_00430900(&step, &move, *blendStep));
            }
        }

        // The default distance goes a fifth of the way each frame.
        float change = (float)((double)params.distance - g_DefaultDistance_0076F324);
        if ((float)fabs(change) > NEARLY_EQUAL) {
            g_DefaultDistance_0076F324 = (float)((double)0.2f * change + g_DefaultDistance_0076F324);
            if (change < 0.0f && g_DefaultDistance_0076F324 < params.distance) {
                g_DefaultDistance_0076F324 = params.distance;
            } else if (change > 0.0f && g_DefaultDistance_0076F324 > params.distance) {
                g_DefaultDistance_0076F324 = params.distance;
            }
        }

        Vec4 local = *blended;
        if (self->inputs[INPUT_MIRROR_SHOULDER] != 0) {
            local.x = -local.x;
        }
        Vec3_RotateBy_00580390(&worldOffset, &local, matrix);
    }

    // While the ped climbs, the height counts from the lower foot.
    if (AT(uint8_t, self->physics, 0x94) != 0 && Sub_005182D0(CPed_GetObstacleProbe_004F9410(self)) != 0) {
        Frame_t* footB = CPed_GetBoneNode_004F7E00(self, BONE_FOOT_B);
        if (footB->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(footB);
        }
        Frame_t* footA = CPed_GetBoneNode_004F7E00(self, BONE_FOOT_A);
        if (footA->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(footA);
        }
        float heightA = footA->world.m[3][1];
        float heightB = footB->world.m[3][1];
        float lowest = heightB > heightA ? heightA : heightB;
        worldOffset.y = (float)((double)lowest - position->y + worldOffset.y);
    }
    Vec3_Add_0060D800(position, position, &worldOffset);
}
