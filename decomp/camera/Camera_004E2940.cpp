// Cameras: the renderer camera's world-to-screen matrix, playback of the cutscene camera's key
// tracks, and the player camera's defaults, view matrix, zoom, roll and blend speed.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/FloatKey_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PlayerCamera_t.h"

// MSVC 2005 std::vector and its checked iterator
template <class T> struct StdVector {
    void* container;
    T* first;
    T* last;
    T* end;
};

template <class T> struct StdVectorIterator {
    void* container;
    T* position;
};

static const double PI = 3.1415927410125732;  // the float value, kept as a double
static const double MS_PER_SECOND = 1000.0;
static const float NEARLY_ZERO = 1e-5f;
static const float KEY_JUMP_SECONDS = 0.04f;   // keys this close together are a cut
static const float KEY_MIN_SECONDS = 0.01f;    // closer than this: do not interpolate
static const int SHAKE_SETS = 8;
static const int SHAKE_PARAMS_PER_SET = 7;

extern "C" {
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, uint8_t* a1);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(uint8_t* a1, uint8_t* a2, uint8_t* a3);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(uint8_t* a1, uint8_t* a2, uint8_t* a3);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x00587B10 eax(ecx)
int32_t vector_Size16_00587B10(const StdVector<FloatKey_t>* self);
// @abi 0x00581210 eax(ecx)
int32_t vector_SizeCamKey_00581210(const StdVector<CutsceneCamKey_t>* self);
// @abi 0x00581230 eax(ecx,s0)
CutsceneCamKey_t* vector_AtCamKey_00581230(StdVector<CutsceneCamKey_t>* self, uint32_t index);
// @abi 0x0057DE70 al(s0,s1,s2)
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
// @abi 0x005824C0 eax(s0,s1,s2,s3,s4,s5)
Vec4* CubicBezier_005824C0(Vec4* out, const Vec3* p0, const Vec3* p1, const Vec3* p2, const Vec3* p3, float t);
// @abi 0x00522BD0 void(ecx,s0)
void SetViewWindow_00522BD0(Camera_t* self, const Vec2* window);
// @abi 0x00582BC0 eax(s0,s1,s2)
CutsceneCamKey_t* CopyCamKeysRet_00582BC0(CutsceneCamKey_t* first, CutsceneCamKey_t* last, CutsceneCamKey_t* dest);
// Erases 16-byte elements, so it serves the FloatKey_t tracks too.
// @abi 0x00583430 eax(ecx,s0,s1,s2,s3,s4)
StdVectorIterator<FloatKey_t>* vector_EraseVec4Range_00583430(StdVector<FloatKey_t>* self,
    StdVectorIterator<FloatKey_t>* result, StdVector<FloatKey_t>* firstContainer, FloatKey_t* first,
    StdVector<FloatKey_t>* lastContainer, FloatKey_t* last);
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
StdVectorIterator<word_t>* VectorEraseRange_005C2470(StdVector<word_t>* self, StdVectorIterator<word_t>* result,
    void* firstContainer, word_t* first, void* lastContainer, word_t* last);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00590DE0 void(ecx,s0)
void PlayerCamera_t_UpdateZoom_00590DE0(PlayerCamera_t* self, float now);
// @abi 0x00590E80 void(ecx,s0)
void PlayerCamera_t_UpdateRoll_00590E80(PlayerCamera_t* self, float now);
// @abi 0x00590FC0 eax(ecx,s0)
void* PlayerCamera_t_GetCurrentThirdOffset_00590FC0(PlayerCamera_t* self, word_t a1);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00420370 eax(ecx)
int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x007CCDE0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakWalking_007CCDE0(CPedBodyAnim_t* self);
// @abi 0x004903F0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
// @abi 0x0041F0C0 eax(ecx)
int32_t CPedBodyAnim_t_IsQuickWallTransition_0041F0C0(CPedBodyAnim_t* self);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

extern uint32_t g_GameTimeMs_006ECE6C;
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;

// How the cutscene camera's smoothing weight reacts to the turning speed
extern float g_CutsceneSmoothMin_006B32E4;
extern float g_CutsceneSmoothFallRate_006B32E8;  // per second
extern float g_CutsceneSmoothRiseRate_006B32EC;  // per second
extern float g_CutsceneFastTurnSpeed_006B32F0;   // degrees per second

// The player camera, and the blend settings in it that UpdateBlendSpeed reaches directly
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern float g_SmoothBlend_0076F604;
extern float g_BlendScaleNormal_0076F608;
extern float g_BlendScaleBackwards_0076F60C;
extern float g_BlendSneakWalk_0076F610;
extern float g_BlendAnim1DTo3C_0076F614;
extern float g_BlendSneakRun_0076F618;
extern float g_BlendRun_0076F61C;
extern float g_BlendSprint_0076F620;
extern float g_BlendQuickWall_0076F624;
extern float g_BlendState45_0076F628;
extern float g_BlendDefault_0076F62C;
extern float g_BlendTurnScale_0076F630;
extern float g_BlendTurnLimit_0076F634;
extern float g_BlendRecoverFactor_0076F638;
}

// ---- helpers the compiler inlined --------------------------------------------------------------

static inline const Vec3* Row(const Matrix& matrix, int row)
{
    return (const Vec3*)matrix.m[row];
}

static inline void Add(Vec4* out, const Vec4* a, const Vec4* b)
{
    Vec3_Add_0060D800((uint8_t*)out, (uint8_t*)a, (uint8_t*)b);
}

static inline void Sub(Vec4* out, const Vec4* a, const Vec4* b)
{
    Vec3_Sub_0060D830((uint8_t*)out, (uint8_t*)a, (uint8_t*)b);
}

// Makes the vector one long, unless it is about zero.
static inline void NormaliseIfNotZero(Vec4* v)
{
    if ((float)fabs(v->x) <= NEARLY_ZERO && (float)fabs(v->y) <= NEARLY_ZERO && (float)fabs(v->z) <= NEARLY_ZERO) {
        return;
    }
    float scale = (float)(1.0 / Vec3_Length_0060DA40((const Vec3*)v));
    Vec3_Scale_0060D860((Vec3*)v, (const Vec3*)v, scale);
}

template <class T> static inline uint32_t Count(const StdVector<T>* vector)
{
    return vector->first == nullptr ? 0 : (uint32_t)(vector->last - vector->first);
}

// The checked operator[] of MSVC 2005: complains about a bad index, then uses it anyway.
template <class T> static inline T* At(const StdVector<T>* vector, uint32_t index)
{
    if (vector->first == nullptr || index >= (uint32_t)(vector->last - vector->first)) {
        _invalid_parameter_noinfo_00618954();
    }
    return vector->first + index;
}

// begin() and end() of a checked vector.
template <class T> static inline T* End(const StdVector<T>* vector)
{
    T* last = vector->last;
    if (vector->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    return last;
}

template <class T> static inline T* Begin(const StdVector<T>* vector)
{
    T* first = vector->first;
    if (first > vector->last) {
        _invalid_parameter_noinfo_00618954();
    }
    return first;
}

// Takes the vector's memory away and leaves it empty; the caller frees the memory.
template <class T> static inline T* TakeMemory(StdVector<T>* vector)
{
    T* memory = vector->first;
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
    return memory;
}

static inline void EraseAll(StdVector<CutsceneCamKey_t>* keys)
{
    CutsceneCamKey_t* last = End(keys);
    CutsceneCamKey_t* first = Begin(keys);
    if (first != last) {
        keys->last = CopyCamKeysRet_00582BC0(last, keys->last, first);
    }
}

static inline void EraseAll(StdVector<FloatKey_t>* keys)
{
    StdVectorIterator<FloatKey_t> result;
    FloatKey_t* last = End(keys);
    FloatKey_t* first = Begin(keys);
    vector_EraseVec4Range_00583430(keys, &result, keys, first, keys, last);
}

static inline void EraseAll(StdVector<word_t>* entities)
{
    StdVectorIterator<word_t> result;
    word_t* last = End(entities);
    word_t* first = Begin(entities);
    VectorEraseRange_005C2470(entities, &result, entities, first, entities, last);
}

static inline void SetVec4(void* object, uint32_t offset, float x, float y, float z, float w)
{
    AT(float, object, offset) = x;
    AT(float, object, offset + 0x4) = y;
    AT(float, object, offset + 0x8) = z;
    AT(float, object, offset + 0xC) = w;
}

// ---- renderer camera ---------------------------------------------------------------------------

// Fills one of the matrix's two screen columns: 0.5 * depth - 0.5 * (distance along axis) / view size,
// both measured from the camera.
static inline void SetScreenColumn(Matrix* out, int column, const Matrix& camera, const Vec3* axis, float viewSize)
{
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860((Vec3*)&side, axis, (float)(-0.5 / viewSize));
    Vec3_Scale_0060D860((Vec3*)&half, Row(camera, 2), 0.5f);
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Add(&sum, &side, &half);
    out->m[0][column] = sum.x;
    out->m[1][column] = sum.y;
    out->m[2][column] = sum.z;
    out->m[3][column] = (float)(0.5 - (Vec3_Dot_0060D8E0(Row(camera, 3), (const Vec3*)&sum) + 0.5));
}

// Builds the matrix that takes a world position to screen coordinates (0 to 1, times the depth)
// and the depth.
// @fn 0x004E2940 eax(ecx,s0)
extern "C" Matrix* GetScreenMatrix_004E2940(Camera_t* self, Matrix* out)
{
    Frame_t* frame = (Frame_t*)self->frame;
    Matrix camera = {};
    camera.m[3][3] = 1.0f;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Matrix_t_operatorAssign_004ADEE0(&camera, (uint8_t*)&frame->world);

    SetScreenColumn(out, 0, camera, Row(camera, 0), self->viewWindow.x);
    SetScreenColumn(out, 1, camera, Row(camera, 1), self->viewWindow.y);

    out->m[0][2] = camera.m[2][0];
    out->m[1][2] = camera.m[2][1];
    out->m[2][2] = camera.m[2][2];
    out->m[3][2] = -Vec3_Dot_0060D8E0(Row(camera, 3), Row(camera, 2));

    out->m[2][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[0][3] = 0.0f;
    out->m[3][3] = 1.0f;
    return out;
}

// ---- cutscene camera ---------------------------------------------------------------------------

// Measures how far the camera moved and how fast it turned since the last frame, moves the
// smoothing weight up while it turns fast and down while it does not, and remembers this frame.
// @fn 0x00581E80 void(ecx,s0,s1)
extern "C" void CutsceneCamera_t_SmoothCamera_00581E80(CutsceneCamera_t* self, const Vec4* position, const Vec4* target)
{
    Vec4* lastPosition = (Vec4*)self->previousPosition;
    Vec4* lastTarget = (Vec4*)self->previousPosition2;
    float& turnSpeed = AT(float, self, 0x58);  // degrees per second
    float& turnSpeedChange = AT(float, self, 0x60);
    float& smoothing = AT(float, self, 0x64);

    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Sub(&step, lastPosition, position);
    self->stepLength = Vec3_Length_0060DA40((const Vec3*)&step);

    Vec4 lastDirection = {0.0f, 0.0f, 0.0f, 0.0f};
    Sub(&lastDirection, lastTarget, lastPosition);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Sub(&direction, target, position);
    NormaliseIfNotZero(&lastDirection);
    NormaliseIfNotZero(&direction);

    float cosine = Vec3_Dot_0060D8E0((const Vec3*)&direction, (const Vec3*)&lastDirection);
    if (!(cosine > -1.0f)) {
        cosine = -1.0f;
    } else if (!(cosine < 1.0f)) {
        cosine = 1.0f;
    }
    float newTurnSpeed = (float)(ACos_004226E0(cosine) * 180.0 / PI / self->frameTime);

    if (g_CutsceneFastTurnSpeed_006B32F0 < newTurnSpeed) {
        smoothing = (float)((double)self->frameTime * g_CutsceneSmoothRiseRate_006B32EC + smoothing);
        if (!(smoothing < 1.0f)) {
            smoothing = 1.0f;
        }
    } else {
        smoothing = (float)(smoothing - (double)self->frameTime * g_CutsceneSmoothFallRate_006B32E8);
        if (!(g_CutsceneSmoothMin_006B32E4 < smoothing)) {
            smoothing = g_CutsceneSmoothMin_006B32E4;
        }
    }

    turnSpeedChange = turnSpeed - newTurnSpeed;
    *lastPosition = *position;
    *lastTarget = *target;
    turnSpeed = newTurnSpeed;
}

// Value of a float track at the current time, eased with a cosine between two keys. index is where
// the last search stopped; it only moves forwards.
// @fn 0x00582280 void(ecx,s0,s1,s2)
extern "C" void CutsceneCamera_t_SampleFloatKeys_00582280(CutsceneCamera_t* self, const StdVector<FloatKey_t>* keys,
                                                          float* out, int32_t* index)
{
    if (Count(keys) == 0) {
        return;
    }

    int32_t key = *index;
    while (key < vector_Size16_00587B10(keys) - 1) {
        if (self->time < At(keys, key + 1)->time) {
            break;
        }
        key += 1;
    }
    *index = key;

    if ((uint32_t)key == Count(keys) - 1) {
        *out = At(keys, key)->value;
        return;
    }

    float from = At(keys, key)->value;
    float to = At(keys, *index + 1)->value;
    float startTime = At(keys, *index)->time;
    float endTime = At(keys, *index + 1)->time;
    double span = (double)endTime - startTime;
    float t = (float)(((double)self->time - startTime) / span);
    float length = (float)fabs((float)span);
    if (length <= KEY_JUMP_SECONDS) {
        AT(float, self, 0x64) = 0.0f;  // a cut: no smoothing across it
    }
    if (!(length >= KEY_MIN_SECONDS)) {
        *out = from;
        return;
    }
    float cosine = (float)cos((float)(t * PI));
    float blend = (float)(0.5 - cosine * 0.5);
    *out = (float)(((double)to - from) * blend + from);
}

// Value of a vector track at the current time: a Bezier curve between two keys. index is where the
// last search stopped; it only moves forwards.
// @fn 0x00582860 void(ecx,s0,s1,s2)
extern "C" void CutsceneCamera_t_SampleVectorKeys_00582860(CutsceneCamera_t* self, StdVector<CutsceneCamKey_t>* keys,
                                                           Vec4* out, int32_t* index)
{
    if (Count(keys) == 0) {
        return;
    }

    int32_t key = *index;
    while (key < vector_SizeCamKey_00581210(keys) - 1) {
        if (self->time < At(keys, key + 1)->time) {
            break;
        }
        key += 1;
    }
    *index = key;

    if ((uint32_t)key == Count(keys) - 1) {
        *out = *(const Vec4*)At(keys, key)->value;
        return;
    }

    Vec4 from = *(const Vec4*)At(keys, key)->value;
    Vec4 to = *(const Vec4*)At(keys, *index + 1)->value;
    float startTime = At(keys, *index)->time;
    float endTime = At(keys, *index + 1)->time;
    double span = (double)endTime - startTime;
    float t = (float)(((double)self->time - startTime) / span);
    float length = (float)fabs((float)span);
    if (length <= KEY_JUMP_SECONDS) {
        AT(float, self, 0x64) = 0.0f;  // a cut: no smoothing across it
    }
    if (!(length >= KEY_MIN_SECONDS) || Vec4NearlyEqual_0057DE70(&from, &to, NEARLY_ZERO)) {
        *out = from;
        return;
    }

    // each key holds the control points on both sides of it
    Vec4 leaving = AT(Vec4, vector_AtCamKey_00581230(keys, *index), 0x14);
    Vec4 arriving = AT(Vec4, vector_AtCamKey_00581230(keys, *index + 1), 0x24);
    Vec4 result;
    *out = *CubicBezier_005824C0(&result, (const Vec3*)&from, (const Vec3*)&leaving, (const Vec3*)&arriving,
                                 (const Vec3*)&to, t);
}

// Throws all tracks away and restarts the clock. With restoreView the view window from before the
// cutscene comes back now; otherwise a playing camera is only marked as stopped.
// @fn 0x00583B10 void(ecx,s0:b)
extern "C" void CutsceneCamera_t_Reset_00583B10(CutsceneCamera_t* self, bool restoreView)
{
    if (restoreView) {
        if (self->savedViewWindow[0] != 0.0f && self->savedViewWindow[1] != 0.0f) {
            SetViewWindow_00522BD0(g_Camera_00789488, (const Vec2*)self->savedViewWindow);
        }
        self->isStopped = false;
    } else if (self->isPlaying) {
        self->isStopped = true;
    }

    self->positionIndex = 0;
    self->targetIndex = 0;
    self->rollIndex = 0;
    self->fovIndex = 0;
    self->startTime = (float)(g_GameTimeMs_006ECE6C / MS_PER_SECOND);

    StdVector<CutsceneCamKey_t>* positionKeys = &AT(StdVector<CutsceneCamKey_t>, self, 0x70);
    StdVector<CutsceneCamKey_t>* targetKeys = &AT(StdVector<CutsceneCamKey_t>, self, 0x84);
    StdVector<FloatKey_t>* rollKeys = &AT(StdVector<FloatKey_t>, self, 0x98);
    StdVector<FloatKey_t>* fovKeys = &AT(StdVector<FloatKey_t>, self, 0xAC);
    StdVector<word_t>* animEntities = &AT(StdVector<word_t>, self, 0xC0);

    EraseAll(positionKeys);
    void* positionMemory = TakeMemory(positionKeys);
    EraseAll(targetKeys);
    void* targetMemory = TakeMemory(targetKeys);
    EraseAll(rollKeys);
    void* rollMemory = TakeMemory(rollKeys);
    EraseAll(fovKeys);
    void* fovMemory = TakeMemory(fovKeys);
    EraseAll(animEntities);
    for (int i = 0; i < 4; i++) {
        self->positionOffset[i] = 0.0f;
    }
    void* animMemory = TakeMemory(animEntities);

    self->isPlaying = false;
    self->longestAnimIndex = -1;
    AT(uint8_t, self, 0x0) = 0;

    if (animMemory != nullptr) {
        Mem_Free_00580EF0(animMemory);
    }
    if (fovMemory != nullptr) {
        Mem_Free_00580EF0(fovMemory);
    }
    if (rollMemory != nullptr) {
        Mem_Free_00580EF0(rollMemory);
    }
    if (targetMemory != nullptr) {
        Mem_Free_00580EF0(targetMemory);
    }
    if (positionMemory != nullptr) {
        Mem_Free_00580EF0(positionMemory);
    }
}

// ---- player camera -----------------------------------------------------------------------------

// Puts every setting of the camera back to its default, at start-up and for each level. The three
// offsets in use (5E0 to 60F) come from the ones in the object.
// @fn 0x00590830 void(ecx)
extern "C" void PlayerCamera_t_Reset_00590830(PlayerCamera_t* self)
{
    AT(uint8_t, self, 0x0) = 0;
    self->shaking = 0;
    self->shakeFramesLeft = self->defaultShakeFrames;
    self->shakeFramesTotal = (float)self->defaultShakeFrames;
    self->shakeAmplitude = 0.3f;
    self->shakeTime = 0.0f;
    AT(float, self, 0x1C) = 0.1f;
    AT(int32_t, self, 0x20) = 10;
    AT(float, self, 0x24) = 0.3f;
    AT(float, self, 0x28) = 0.25f;
    AT(int32_t, self, 0x2C) = 0;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x34) = 999.999f;
    AT(uint8_t, self, 0x38) = 0;

    // fade (which is the zoom), roll
    self->fadeValue = 1.0f;
    self->fadeStart = 0.0f;
    self->fadeEnd = 0.0f;
    self->zoomStartTime = 0.0f;
    self->zoomEndTime = 0.0f;
    self->roll = 0.0f;
    self->rollStart = 0.0f;
    self->rollEnd = 0.0f;
    self->rollStartTime = 0.0f;
    self->rollEndTime = 0.0f;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x80) = 0.6f;
    AT(int32_t, self, 0x88) = 0;
    AT(int32_t, self, 0x8C) = 0;
    AT(int32_t, self, 0x90) = 0;
    AT(int32_t, self, 0x94) = 0;

    AT(float, self, 0x98) = 1.0f;
    AT(float, self, 0x9C) = 1.0f;
    AT(float, self, 0xA0) = 1.0f;
    AT(float, self, 0xA4) = 1.0f;
    AT(float, self, 0xA8) = 3e-05f;
    AT(float, self, 0xAC) = 1.0f;
    AT(float, self, 0xD0) = -0.3f;
    AT(float, self, 0xD4) = 2.0f;
    AT(float, self, 0xD8) = 0.5f;
    AT(float, self, 0xDC) = 0.0f;
    AT(float, self, 0xE0) = 0.24f;
    AT(float, self, 0xE4) = 0.15f;
    self->collisionMeshCount = 0;

    AT(uint8_t, self, 0x27C) = 1;
    AT(uint8_t, self, 0x27D) = 0;
    AT(int32_t, self, 0x280) = 0;
    AT(float, self, 0x2A4) = 0.0f;
    AT(float, self, 0x2A8) = 0.0f;
    AT(float, self, 0x2AC) = 0.0f;
    AT(float, self, 0x2B0) = 0.0f;
    AT(int32_t, self, 0x2B4) = 0;
    AT(float, self, 0x2B8) = -16.0f;
    AT(uint8_t, self, 0x2BC) = 0;
    AT(uint8_t, self, 0x2BD) = 0;
    AT(uint8_t, self, 0x2BE) = 0;
    AT(uint8_t, self, 0x2BF) = 0;
    AT(uint8_t, self, 0x2C0) = 0;
    AT(float, self, 0x2C4) = 0.05f;
    AT(float, self, 0x2C8) = 0.05f;
    AT(float, self, 0x2CC) = 0.3f;
    AT(uint8_t, self, 0x2D0) = 20;
    AT(uint8_t, self, 0x2D1) = 0;
    AT(uint8_t, self, 0x2D2) = 0;
    AT(uint8_t, self, 0x2D3) = 150;
    AT(float, self, 0x2D4) = 0.35f;
    AT(float, self, 0x2D8) = 0.0f;
    AT(uint8_t, self, 0x2E4) = 0;
    AT(uint8_t, self, 0x2E5) = 0;
    AT(uint8_t, self, 0x2E6) = 0;
    AT(int32_t, self, 0x2E8) = 0;
    self->targetMatrix = nullptr;
    self->lookAtEntity = nullptr;
    self->lookAtUsesOffset = false;
    AT(uint8_t, self, 0x334) = 0;
    AT(uint8_t, self, 0x33C) = 0;

    AT(int32_t, self, 0x340) = 256;
    AT(int32_t, self, 0x344) = 490;
    AT(int32_t, self, 0x348) = 30;
    AT(int32_t, self, 0x34C) = 255;
    AT(int32_t, self, 0x350) = 6;
    AT(float, self, 0x354) = 0.0f;
    AT(float, self, 0x358) = 0.009f;

    // colours, 4 bytes each (?)
    AT(uint8_t, self, 0x35C) = 200;
    AT(uint8_t, self, 0x35D) = 200;
    AT(uint8_t, self, 0x35E) = 255;
    AT(uint8_t, self, 0x35F) = 255;
    AT(float, self, 0x360) = 0.03f;
    AT(float, self, 0x364) = 0.12f;
    AT(float, self, 0x368) = 0.041f;
    AT(uint8_t, self, 0x36C) = 255;
    AT(uint8_t, self, 0x36D) = 255;
    AT(uint8_t, self, 0x36E) = 255;
    AT(uint8_t, self, 0x36F) = 255;
    AT(float, self, 0x370) = 0.0f;
    AT(float, self, 0x374) = 0.003f;
    AT(float, self, 0x378) = 1.0f;
    AT(float, self, 0x37C) = 0.05f;
    AT(float, self, 0x380) = 0.1f;
    AT(float, self, 0x384) = 0.1f;
    AT(float, self, 0x388) = 0.0f;
    AT(float, self, 0x38C) = 0.0f;
    AT(int32_t, self, 0x390) = 256;
    AT(int32_t, self, 0x394) = 10;
    AT(float, self, 0x398) = 0.1f;
    AT(int32_t, self, 0x39C) = 2;
    AT(uint8_t, self, 0x3A0) = 128;
    AT(uint8_t, self, 0x3A1) = 128;
    AT(uint8_t, self, 0x3A2) = 180;
    AT(uint8_t, self, 0x3A3) = 128;
    AT(float, self, 0x3A4) = -10.0f;
    AT(float, self, 0x3A8) = 10.0f;
    AT(float, self, 0x3AC) = 0.0f;
    AT(int32_t, self, 0x3B0) = 4;
    AT(float, self, 0x3B4) = 10.0f;
    AT(uint8_t, self, 0x3B8) = 1;
    AT(uint8_t, self, 0x3B9) = 1;
    AT(uint8_t, self, 0x3BA) = 1;
    AT(uint8_t, self, 0x3BB) = 1;
    AT(uint8_t, self, 0x3BC) = 1;
    AT(uint8_t, self, 0x3BD) = 0;
    AT(float, self, 0x3C0) = 0.055f;

    // the speed the camera follows with; UpdateBlendSpeed picks one of these
    AT(float, self, 0x3C4) = 0.15f;

    AT(float, self, 0x3C8) = 0.1f;  // scale, normally
    AT(float, self, 0x3CC) = 0.2f;  // scale, walking backwards
    AT(float, self, 0x3D0) = 0.35f;  // sneaking
    AT(float, self, 0x3D4) = 0.25f;  // body states 1D to 3C
    AT(float, self, 0x3D8) = 0.3f;  // sneaking fast
    AT(float, self, 0x3DC) = 0.7f;  // running
    AT(float, self, 0x3E0) = 0.85f;  // sprinting
    AT(float, self, 0x3E4) = 1.0f;  // quick wall transition
    AT(float, self, 0x3E8) = 1.0f;  // body state 45
    AT(float, self, 0x3EC) = 0.55f;  // anything else
    AT(float, self, 0x3F0) = 1.5f;  // scale for turning
    AT(float, self, 0x3F4) = 0.25f;  // turning speed limit
    AT(float, self, 0x3F8) = 1.5f;  // growth per frame when the camera is fixed
    AT(float, self, 0x3FC) = 0.0f;

    AT(float, self, 0x410) = 30.0f;
    AT(uint8_t, self, 0x414) = 0;
    AT(int32_t, self, 0x418) = 3;
    AT(float, self, 0x41C) = 1.0f;
    AT(float, self, 0x420) = 6.0f;
    AT(float, self, 0x424) = 0.05f;
    AT(float, self, 0x428) = 0.8f;
    AT(float, self, 0x42C) = -85.0f;
    AT(float, self, 0x430) = 85.0f;
    AT(uint8_t, self, 0x434) = 1;
    AT(float, self, 0x438) = 0.0f;
    AT(uint8_t, self, 0x43C) = 0;
    AT(uint8_t, self, 0x43D) = 0;
    AT(uint8_t, self, 0x43E) = 0;
    AT(float, self, 0x440) = 45.0f;
    AT(float, self, 0x444) = 15.0f;
    AT(float, self, 0x448) = 0.5f;
    self->shakeIndex = 0;

    AT(Vec4, self, 0x5E0) = AT(Vec4, self, 0x580);
    AT(Vec4, self, 0x5F0) = AT(Vec4, self, 0x590);
    AT(Vec4, self, 0x600) = AT(Vec4, self, 0x5A0);

    AT(float, self, 0x61C) = 0.25f;
    AT(uint8_t, self, 0x620) = 0;
}

// @fn 0x00591DD0 eax(ecx)
extern "C" PlayerCamera_t* PlayerCamera_t_Ctor_00591DD0(PlayerCamera_t* self)
{
    static const float DEFAULT_SHAKE[SHAKE_PARAMS_PER_SET] = {0.0f, 1.0f, 0.5f, 0.0f, 1.0f, 0.5f, 1.0f};

    self->defaultShakeFrames = 15;
    AT(int32_t, self, 0x68) = 0;
    AT(int32_t, self, 0x6C) = 0;
    AT(int32_t, self, 0x70) = 0;
    AT(int32_t, self, 0x74) = 0;
    AT(float, self, 0x7C) = 1.65f;  // height of the followed point above the player's position
    AT(void*, self, 0x84) = (uint8_t*)self + 0x621;  // the collision triangles
    SetVec4(self, 0xB0, -0.1f, 2.0f, 0.0f, 0.0f);
    SetVec4(self, 0xC0, -0.1f, 2.0f, 0.0f, 0.0f);
    SetVec4(self, 0xD0, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x284, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x294, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x2A4, 0.0f, 0.0f, 0.0f, 0.0f);
    AT(uint8_t, self, 0x2F8) = 0;
    AT(float, self, 0x2F0) = 0.0f;
    AT(float, self, 0x2F4) = 0.0f;
    SetVec4(self, 0x324, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x400, 0.0f, 0.0f, 0.0f, 0.0f);

    for (int set = 0; set < SHAKE_SETS; set++) {
        for (int i = 0; i < SHAKE_PARAMS_PER_SET; i++) {
            self->shakeParams[set * SHAKE_PARAMS_PER_SET + i] = DEFAULT_SHAKE[i];
        }
    }

    // while aiming: position, look-at and third offset
    SetVec4(self, 0x530, 0.0f, 1.0f, 3.9f, 0.0f);
    SetVec4(self, 0x540, 0.0f, 0.0f, -1.9f, 0.0f);
    SetVec4(self, 0x550, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x560, 1.2f, 0.0f, 2.0f, 0.0f);
    SetVec4(self, 0x570, 1.2f, 0.0f, -1.5f, 0.0f);
    // the normal view
    SetVec4(self, 0x580, 0.0f, 1.0f, 3.9f, 0.0f);
    SetVec4(self, 0x590, 0.0f, 0.0f, -3.9f, 0.0f);
    SetVec4(self, 0x5A0, 0.0f, 0.0f, 0.0f, 0.0f);
    // looking back
    SetVec4(self, 0x5B0, 0.0f, 0.0f, 1.5f, 0.0f);
    SetVec4(self, 0x5C0, 0.0f, 0.0f, -1.5f, 0.0f);
    SetVec4(self, 0x5D0, 0.0f, 0.0f, 0.0f, 0.0f);
    // the offsets in use
    SetVec4(self, 0x5E0, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x5F0, 0.0f, 0.0f, 0.0f, 0.0f);
    SetVec4(self, 0x600, 0.0f, 0.0f, 0.0f, 0.0f);
    AT(float, self, 0x610) = 1.0f;
    AT(float, self, 0x614) = 0.31f;
    AT(float, self, 0x618) = 0.5f;
    PlayerCamera_t_Reset_00590830(self);
    return self;
}

// @fn 0x005AECC0 void(s0)
extern "C" void UpdateZoom_005AECC0(float now)
{
    PlayerCamera_t_UpdateZoom_00590DE0(&g_PlayerCamera_0076F240, now);
}

// @fn 0x005AECE0 void(s0)
extern "C" void UpdateRoll_005AECE0(float now)
{
    PlayerCamera_t_UpdateRoll_00590E80(&g_PlayerCamera_0076F240, now);
}

// Turns the player camera into a matrix: from its position towards a point above the player's
// position, shifted by the third offset along the axes. Writes only the three axis rows.
// @fn 0x005AEDF0 void(s0,s1,s2,s3)
extern "C" void ComputeCameraMatrix_005AEDF0(const Vec4* cameraPosition, const Vec4* playerPosition, Matrix* out,
                                             const Matrix* axes)
{
    PlayerCamera_t* camera = &g_PlayerCamera_0076F240;
    CPlayer* player = g_Player_00789490;

    Vec4 target = *playerPosition;
    target.y = AT(float, camera, 0x7C) + target.y;
    Vec3 offset = *(const Vec3*)PlayerCamera_t_GetCurrentThirdOffset_00590FC0(camera, (word_t)player);
    if (AT(int32_t, player, 0x4D0) != 0) {
        offset.z = -offset.z;
    }

    const float amounts[3] = {offset.x, offset.y, offset.z};
    for (int axis = 0; axis < 3; axis++) {
        Vec4 shift = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860((Vec3*)&shift, Row(*axes, axis), amounts[axis]);
        Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
        Add(&sum, &target, &shift);
        target = sum;
    }

    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    Sub(&forward, &target, cameraPosition);
    NormaliseIfNotZero(&forward);

    const Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910((Vec3*)&right, (const Vec3*)&worldUp, (const Vec3*)&forward);
    NormaliseIfNotZero(&right);

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910((Vec3*)&up, (const Vec3*)&forward, (const Vec3*)&right);
    NormaliseIfNotZero(&up);

    *(Vec4*)out->m[2] = forward;
    *(Vec4*)out->m[0] = right;
    *(Vec4*)out->m[1] = up;
}

// Picks how fast the camera follows the player, from what the player's body is doing, and turns it
// into the part of the way to go this frame. With instant the camera jumps.
// @fn 0x005AF0B0 void(ecx,s0:b)
extern "C" void UpdateBlendSpeed_005AF0B0(CPlayer* self, bool instant)
{
    if (instant || AT(int32_t, self, 0x1134) != 0) {
        g_SmoothBlend_0076F604 = 1.0f;
        return;
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    int32_t state = body->currentState;
    int32_t pedState = (int32_t)self->pedState;
    if (state == 0xF || state == 0x36 || state == 4 || state == 0x48 || (self->pedFlags & 0x200) != 0 ||
        (self->playerFlags & 0x800) == 0 || pedState == 10 || pedState == 13 || pedState == 14 || pedState == 17) {
        // speed up a little every frame until the camera is fixed to its place
        g_SmoothBlend_0076F604 = g_BlendRecoverFactor_0076F638 * g_SmoothBlend_0076F604;
        if (g_SmoothBlend_0076F604 > 1.0f) {
            g_SmoothBlend_0076F604 = 1.0f;
        }
        return;
    }

    if (CPedBodyAnim_t_IsSprinting_004891D0(body)) {
        g_SmoothBlend_0076F604 = g_BlendSprint_0076F620;
    } else if (CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(self->m_pBodyAnim)) {
        g_SmoothBlend_0076F604 = g_BlendAnim1DTo3C_0076F614;
    } else if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim)) {
        g_SmoothBlend_0076F604 = g_BlendRun_0076F61C;
    } else if (CPedBodyAnim_t_IsSneakWalking_007CCDE0(self->m_pBodyAnim)) {
        g_SmoothBlend_0076F604 = g_BlendSneakWalk_0076F610;
    } else if (CPedBodyAnim_t_IsSneakRunning_004903F0(self->m_pBodyAnim)) {
        g_SmoothBlend_0076F604 = g_BlendSneakRun_0076F618;
    } else if (self->m_pBodyAnim->currentState == 0x45) {
        g_SmoothBlend_0076F604 = g_BlendState45_0076F628;
    } else if (CPedBodyAnim_t_IsQuickWallTransition_0041F0C0(self->m_pBodyAnim)) {
        g_SmoothBlend_0076F604 = g_BlendQuickWall_0076F624;
    } else {
        g_SmoothBlend_0076F604 = g_BlendDefault_0076F62C;
        float turnSpeed = (float)fabs(self->turnAnimSpeed);
        if (turnSpeed > 0.001f) {
            g_SmoothBlend_0076F604 = (float)((double)FloatMin_00489140(turnSpeed, g_BlendTurnLimit_0076F634) *
                                            g_BlendTurnScale_0076F630 / g_BlendTurnLimit_0076F634 *
                                            g_BlendDefault_0076F62C);
        }
    }

    float scale = g_BlendScaleNormal_0076F608;
    if (self->moveY < 0.0f || AT(float, self, 0x1200) < 0.0f) {
        scale = g_BlendScaleBackwards_0076F60C;
    } else {
        body = self->m_pBodyAnim;
        if ((body->currentState == 4 && body->animIds[4] != 0) ||
            (body->currentState == 0x48 && body->animIds[0x48] != 0)) {
            scale = g_BlendScaleBackwards_0076F60C;
        }
    }
    g_SmoothBlend_0076F604 = scale * g_SmoothBlend_0076F604;

    // the speed is per frame at 30 frames per second: scale it to this frame's length
    float remaining = (float)(1.0 - g_SmoothBlend_0076F604);
    float frames = (float)(GetFrameDelta_004892F0() * 30.0);
    g_SmoothBlend_0076F604 = (float)(1.0 - (float)pow(remaining, frames));
}
