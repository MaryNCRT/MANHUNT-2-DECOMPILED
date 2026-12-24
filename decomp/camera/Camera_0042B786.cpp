// The camera's work of one frame: the player camera's main routine, which chooses between a preset, a camera
// path, a snap behind the player and the normal view, and the playback of the presets used for executions.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CameraPreset_t.h"
#include "mh2/classes/CameraVecPair_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FollowCamera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"

enum : int32_t {
    APP_STATE_IN_GAME = 4,          // (?)
    PED_STATE_CRAWL = 5,            // CPed::pedState
    PED_STATE_CLIMBING = 20,
    ANIM_CLIMB_STEP = 0x48C,        // (?) the camera follows the step's height during it
    BODY_STATE_EXECUTE = 0xD,       // (?) CPedBodyAnim_t::currentState
    EXECUTE_ANIM_FIRST_SET_BACK = 0x366,  // from here to 0x369 a preset is centred 1 m further behind the player
    EXECUTE_ANIM_LAST_SET_BACK = 0x369,
    INPUT_LOOK_BEHIND = 2,
    SHAKE_ROTATE = 1,               // PlayerCamera_t::shaking
    SHAKE_MOVE = 3,
    SETTLE_ITERATIONS = 30,
    PRESET_MODE_ALWAYS = -1,
};
static const uint32_t PLAYERFLAG_IN_CUTSCENE = 0x100;
static const uint32_t PLAYERFLAG_FOLLOW_CAMERA = 0x1000;  // (?)
static const double MS_PER_SECOND = 1000.0;
static const float MIN_VIEW_SCALE = 0.4f;
static const float MIN_FRAME_TIME = 0.0001f;
static const float ZERO_LENGTH = 1e-5f;

extern "C" {
// @abi 0x005917A0 void(ecx,s0)
void PlayerCamera_t_UpdateOffsets_005917A0(PlayerCamera_t* self, CPlayer* player);
// @abi 0x00590F60 void(ecx,s0,s1)
void PlayerCamera_t_StartShake_00590F60(PlayerCamera_t* self, int32_t frames, float amplitude);
// @abi 0x00590F30 void(ecx)
void PlayerCamera_t_UpdateShake_00590F30(PlayerCamera_t* self);
// @abi 0x00590DC0 void(ecx)
void PlayerCamera_t_ResetColour_00590DC0(PlayerCamera_t* self);
// @abi 0x005911D0 void(ecx,s0,s1)
void PlayerCamera_t_SetShakeScale_005911D0(PlayerCamera_t* self, int32_t set, float scale);
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CCharacter* self);
// @abi 0x005141C0 void(s0)
void ShakeCameraForPlayer_005141C0(PlayerCamera_t* camera);
// @abi 0x005AEFE0 void()
void Sub_005AEFE0();
// @abi 0x005AEFC0 void()
void Sub_005AEFC0();
// @abi 0x005AF070 void()
void Sub_005AF070();
// @abi 0x005AF060 void(s0)
void SetAllFlags_005AF060(word_t value);
// @abi 0x005AF720 void(s0)
void Sub_005AF720(int32_t time);
// @abi 0x005E8810 void(s0)
void Sub_005E8810(word_t value);
// @abi 0x005E87D0 void(s0)
void Sub_005E87D0(word_t value);
// @abi 0x00502FE0 void()
void CPed_RestoreAllHeads_00502FE0();
// @abi 0x00514210 st0()
float GetClimbStep_00514210();
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005A93B0 al(ecx,s0:b)
bool CPlayer_TryStartExecution_005A93B0(CPlayer* self, bool allowed);
// @abi 0x00429716 void(ecx,s0:b,s1)
void CPlayer_FreezeExecutionAnims_00429716(CPlayer* self, bool freeze, float time);
// @abi 0x004179DD eax(ecx)
void* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);

// @abi 0x005AF0B0 void(ecx,s0:b)
void UpdateBlendSpeed_005AF0B0(CPlayer* self, bool instant);
// @abi 0x005B10A0 void(ecx,s0)
void SmoothMatrix_005B10A0(CPlayer* self, Matrix* matrix);
// @abi 0x005AF360 void(ecx)
void UpdateLean_005AF360(CPlayer* self);
// @abi 0x005B1960 void(ecx,s0,s1,s2,s3)
void ComputeCamera_005B1960(CPlayer* self, Vec4* cameraPosition, const Vec4* centre, Matrix* cameraMatrix,
                            const Matrix* matrix);
// @abi 0x00434FA1 void(ecx,s0,s1,s2,s3,s4)
void ComputePositions_00434FA1(CPlayer* self, Vec4* cameraPosition, Vec4* centre, word_t unused, const Matrix* matrix,
                               Vec4* outPosition);
// @abi 0x005B1F00 void(s0,s1,s2,s3)
void HideNearbyObjects_005B1F00(const Vec4* cameraPosition, word_t unused, const Vec4* centre, word_t unused2);
// @abi 0x005B1C70 void(ecx,s0,s1)
void UpdateFollow_005B1C70(CPlayer* self, const Vec4* centre, const Matrix* matrix);
// @abi 0x005B1FA0 void(ecx,s0,s1,s2,s3,s4)
void SnapBehindPlayer_005B1FA0(CPlayer* self, PlayerCamera_t* camera, Matrix* cameraMatrix, Vec4* position,
                               Matrix* matrix, const Vec4* centre);
// @abi 0x005AF560 void(ecx,s0,s1)
void UpdateShake_005AF560(CPlayer* self, const Vec4* position, Matrix* matrix);
// @abi 0x005B12F0 void(ecx)
void UpdateBlend_005B12F0(CPlayer* self);
// @abi 0x005B0FC0 void(ecx,s0,s1,s2)
void BlendMatrices_005B0FC0(CPlayer* self, Matrix* from, Matrix* to, float t);
// @abi 0x005AECC0 void(s0)
void UpdateZoom_005AECC0(float now);
// @abi 0x005AECE0 void(s0)
void UpdateRoll_005AECE0(float now);
// @abi 0x005AEC00 void()
void ResetZoom_005AEC00();
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x0053E0C0 eax()
word_t IsScopeOverlayShown_0053E0C0();
// @abi 0x0053E0B0 void()
void HideScopeOverlay_0053E0B0();

// Advances the cutscene camera; true while it moves `camera`.
// @abi 0x005B7710 al(s0)
bool Sub_005B7710(Camera_t* camera);
// @abi 0x005CA1D0 al(s0)
bool CameraPath_t_Update_005CA1D0(Camera_t* camera);
// @abi 0x005CAE70 al(ecx,s0,s1,s2:b)
bool FollowCamera_t_SelectPreset_005CAE70(void* camera, const char* name, float startTime, bool a3);
// @abi 0x005CB610 al(ecx)
bool FollowCamera_t_Update_005CB610(Camera_t* camera);
// @abi 0x005CAB50 al(s0,s1)
bool FollowCamera_t_TryPosition_005CAB50(const CameraVecPair_t* pair, float* fraction);
// @abi 0x005B7270 void(ecx)
void PrintCameraKey_005B7270(CameraVecPair_t* key);
// @abi 0x005B73E0 void(ecx)
void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const void* source);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0043DB80 eax(ecx,s0)
void* Vec3DivideScalar_0043DB80(void* self, float divisor);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x00430900 eax(s0,s1,s2)
void* VectorScale_00430900(void* out, const void* a, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* source);

extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern int32_t g_AppState_006EC990;
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;  // seconds
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_Unknown_007894A4;  // set while there is no player (?)
extern int32_t g_Unknown_007894A8;          // (?) allows input although 7894A4 is set
extern void* g_MarkerTarget_00758708;
extern uint8_t g_HeadsSwapped_00758688;
extern float g_ViewScale_00788C4C;  // one over the zoom
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;

// The player camera, and parts of it that the code reaches directly
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern uint8_t g_SnapCameraParams_0076F222;  // take the camera offset over at once, one time
extern int32_t g_0076F22C;
extern int32_t g_Shaking_0076F244;
extern int32_t g_ShakeFramesLeft_0076F24C;
extern float g_ShakeFramesTotal_0076F250;
extern float g_ShakeAmplitude_0076F254;
extern float g_ShakeProgress_0076F258;  // 0 to 1
extern float g_ShakeSpeed_0076F25C;     // added to the progress every frame
extern float g_SavedMaxDistance_0076F274;
extern uint8_t g_0076F278;
extern float g_Zoom_0076F27C;
extern float g_Roll_0076F290;
extern float g_CameraFrameCount_0076F2B8;
extern float g_WantedDistance_0076F2DC;
extern float g_MaxDistance_0076F2E4;  // set by the camera zones
extern uint8_t g_Unknown_0076F4BC;            // set while the normal player camera runs
extern float g_FixedCameraFrames_0076F518;  // frames since a cutscene or path camera took over
extern bool g_IsTargetActive_0076F526;
extern uint8_t g_0076F5FC;
extern Vec4 g_FixedPosition_0076F640;       // where the camera stood in the last frame
extern float g_CameraFrameLimit_0076F650;   // the normal camera starts after this many frames
extern uint8_t g_0076F654;
extern int32_t g_InputDelayFrames_0076F658;  // frames until the player gets control back
extern float g_FixedPositionFrames_0076F65C;
extern float g_MaxDistanceStep_0076F664;     // a larger drop of the limit is slowed down
extern float g_MaxDistanceStepScale_0076F668;
extern uint8_t g_0076F67C;                   // the camera jumped more than 1 m, or restarted
extern bool g_WasPathCamera_0076F67D;        // these two make the next normal frame snap behind the player
extern bool g_WasPresetCamera_0076F67E;
extern float g_LeanAngle_0076F680;           // degrees the camera turns at full lean
extern float g_LeanPitch_0076F684;
extern float g_ShakeScale_0076F6A4;          // scale of shake set 0
extern uint8_t g_0076F860;                   // the colour ramp is on
extern float g_FullLeanDistance_006D1270;    // 4; closer cameras turn less

// The follow camera (parts of the object at 00789808, and the words in front of it)
extern bool g_0077D6AC;  // the preset was selected without the last argument
extern char g_WantedPresetName_007897B8[];
extern CameraVecPair_t* g_CurrentPair_007897EC;
extern CameraPreset_t* g_CurrentPreset_007897F0;
extern float g_PairEndTime_007897F4;
extern int32_t g_CurrentPairIndex_007897F8;
extern int8_t g_PresetTestMode_007897FC;
extern bool g_PresetWanted_007897FD;
extern float g_WantedPresetTime_00789800;
extern FollowCamera_t g_FollowCamera_00789808;
extern bool g_PrintCameraKeys_00789818;
extern bool g_PresetFailed_00789819;  // no preset had a free view: the normal camera shows the execution
extern float g_PresetEndTime_0078981C;
extern float g_PresetTime_00789820;
extern bool g_ClearSplatsPerPair_0078B1CC;
extern bool g_HoldLastView_0078B210;  // the preset is over: the camera stays where it was
}

static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Frame_t* CameraFrame(void* camera)
{
    return (Frame_t*)((Camera_t*)camera)->frame;
}

static inline Matrix* EntityMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

// The first byte of the player camera: it looks along the player's own pitch and heading (?)
static inline bool IsEyeView()
{
    return AT(uint8_t, &g_PlayerCamera_0076F240, 0) != 0;
}

// Fraction by which the camera moves towards its new place this frame; also updates the shake's progress.
static float StepShake()
{
    float amount = g_ShakeAmplitude_0076F254;
    float framesLeft = (float)g_ShakeFramesLeft_0076F24C;
    if (g_ShakeFramesTotal_0076F250 > framesLeft) {
        float progress = (float)(1.0 - (double)framesLeft / g_ShakeFramesTotal_0076F250);
        if (!(progress < amount)) {
            amount = progress;
        }
        g_ShakeProgress_0076F258 = progress;
    }
    return amount;
}

// Puts the camera `amount` of the way from its last position, `delta` being the whole way.
static void FinishShake(Vec4* position, const Vec4* delta, float amount, float speed)
{
    Vec4 part = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&part, delta, amount);
    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&moved, &g_FixedPosition_0076F640, &part);
    *position = moved;

    g_ShakeProgress_0076F258 = (float)((double)speed + g_ShakeProgress_0076F258);
    if (1.0f < g_ShakeProgress_0076F258) {
        g_ShakeProgress_0076F258 = 1.0f;
    }
}

// Turns the camera's focus matrix with the player's leaning; less so if the camera is near.
static void ApplyLean(CPlayer* self, Matrix* focus, const Vec4* centre, const Vec4* cameraPosition)
{
    UpdateLean_005AF360(self);
    float pitch = g_LeanPitch_0076F684;
    float yaw = g_LeanAngle_0076F680;
    Vec4 toCentre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCentre, Row(focus, 3), cameraPosition);
    float distance = Vec3_Length_0060DA40(&toCentre);
    float fraction = (float)((double)distance / g_FullLeanDistance_006D1270);
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    pitch = (float)((double)fraction * pitch);
    yaw = (float)((double)fraction * yaw);
    Matrix_Rotate_0057F6A0(focus, &g_AxisX_006B3218, (float)((double)self->leanY * pitch));
    Matrix_Rotate_0057F6A0(focus, &g_AxisY_006B3228, (float)((double)self->leanX * yaw));
    *Row(focus, 3) = *centre;
}

// While the normal camera has not started yet: resets the picture and lets the camera settle 2 m behind
// the player by running it 30 times.
static void SettleBehindPlayer(CPlayer* self, Matrix* focus, Matrix* cameraMatrix)
{
    Vec4* position = Row(cameraMatrix, 3);

    PlayerCamera_t_ResetColour_00590DC0(&g_PlayerCamera_0076F240);
    g_ViewScale_00788C4C = 1.0f;
    g_0076F22C = 0;
    g_Shaking_0076F244 = 0;
    g_InputEnabled_006B17C4 = 0;
    g_InputDelayFrames_0076F658 = 3;

    for (int i = SETTLE_ITERATIONS; i != 0; i--) {
        Vec4 behind = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&behind, Row(focus, 2), 2.0f);
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&start, Row(focus, 3), &behind);
        *position = start;
        ComputeCamera_005B1960(self, position, Row(focus, 3), cameraMatrix, focus);
    }

    g_0076F654 = 0;
    Sub_005AF720((Random_00401000() & 3) + 14);
    g_0076F67C = 1;
}

// An execution preset is playing or wanted: keeps the camera the preset has set, or falls back to the
// normal view if no preset was free.
static void RunPresetCamera(CPlayer* self, Matrix* focus, Matrix* cameraMatrix, bool presetRuns, bool softSwitch)
{
    Vec4* position = Row(cameraMatrix, 3);

    g_InputEnabled_006B17C4 = 0;
    if (self->tranqHits != 0) {
        CPed_ClearTranqEffect_004F8F50(self);
    }
    if (g_Unknown_0076F4BC != 0) {
        g_MarkerTarget_00758708 = nullptr;
        if (!softSwitch) {
            ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
            g_0076F654 = 1;
            Sub_005AF720(6);
            SetAllFlags_005AF060(0);
        }
        g_Unknown_0076F4BC = 0;
        if (g_0076F5FC != 0 && !softSwitch) {
            Sub_005AF070();
        }
        Matrix_t_operatorAssign_004ADEE0(&g_FollowCamera_00789808.matrix, &CameraFrame(self->camera)->local);
    } else if (g_0076F860 == 0 && g_PresetWanted_007897FD) {
        FollowCamera_t_SelectPreset_005CAE70(g_Camera_00789488, g_WantedPresetName_007897B8,
                                             g_WantedPresetTime_00789800, !softSwitch);
    }

    if (g_PresetFailed_00789819) {
        ComputeCamera_005B1960(self, position, Row(focus, 3), cameraMatrix, focus);
    }
    if (presetRuns || g_PresetFailed_00789819) {
        Matrix_t_operatorAssign_004ADEE0(&g_FollowCamera_00789808.matrix, &CameraFrame(self->camera)->local);
    }
    UpdateShake_005AF560(self, position, cameraMatrix);
    Sub_005AEFC0();
    g_WasPresetCamera_0076F67E = true;
    g_FixedPosition_0076F640 = *position;
    Frame_t_MarkDirty_005C0820(CameraFrame(self->camera));
}

// A cutscene or a camera path has placed the camera: adds shake, zoom and roll.
static void RunPathCamera(CPlayer* self, Matrix* oldMatrix, Matrix* cameraMatrix)
{
    Vec4* position = Row(cameraMatrix, 3);

    if (self->tranqHits != 0) {
        CPed_ClearTranqEffect_004F8F50(self);
    }
    if (g_Unknown_0076F4BC != 0) {
        ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
        g_0076F654 = 0;
        Sub_005AF720((int32_t)((uint32_t)Random_00401000() % 12 + 12));
        g_Unknown_0076F4BC = 0;
        if (IsScopeOverlayShown_0053E0C0()) {
            HideScopeOverlay_0053E0B0();
            g_ViewScale_00788C4C = 1.0f;
        }
        if (g_CameraFrameLimit_0076F650 > g_CameraFrameCount_0076F2B8) {
            g_CameraFrameCount_0076F2B8 = g_CameraFrameLimit_0076F650;
        }
    }
    g_InputEnabled_006B17C4 = 0;
    if (g_0076F5FC != 0) {
        Sub_005AF070();
    }
    UpdateShake_005AF560(self, position, cameraMatrix);
    g_FixedCameraFrames_0076F518 = (float)(g_FixedCameraFrames_0076F518 + 1.0);
    Sub_005AEFC0();
    if (g_IsTargetActive_0076F526) {
        UpdateBlend_005B12F0(self);
    }
    g_WasPathCamera_0076F67D = true;
    UpdateZoom_005AECC0((float)(g_GameTimeMs_006ECE6C / MS_PER_SECOND));
    UpdateRoll_005AECE0((float)(g_GameTimeMs_006ECE6C / MS_PER_SECOND));
    Matrix_Rotate_0057F6A0(cameraMatrix, &g_AxisZ_006B3238, g_Roll_0076F290);

    float viewScale = (float)(1.0 / g_Zoom_0076F27C);
    if (viewScale < MIN_VIEW_SCALE) {
        viewScale = MIN_VIEW_SCALE;
    }
    g_ViewScale_00788C4C = viewScale;

    g_FixedPosition_0076F640 = *position;
    if (AT(uint8_t, self, 0x1118) == 0) {  // set by StartCameraShake
        return;
    }
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, position, &g_FixedPosition_0076F640);  // always 0: it was copied just above
    float speed = g_ShakeSpeed_0076F25C;
    float amount = StepShake();
    BlendMatrices_005B0FC0(self, oldMatrix, cameraMatrix, g_ShakeProgress_0076F258);
    FinishShake(position, &delta, amount, speed);
    Frame_t_MarkDirty_005C0820(CameraFrame(self->camera));
}

// The normal camera behind the player.
static void RunNormalCamera(CPlayer* self, Matrix* focus, Matrix* oldMatrix, Matrix* cameraMatrix)
{
    Vec4* position = Row(cameraMatrix, 3);
    const Vec4* centre = Row(focus, 3);

    if (g_InputDelayFrames_0076F658 > 0) {
        g_InputDelayFrames_0076F658--;
        if (g_InputDelayFrames_0076F658 <= 0) {
            g_InputEnabled_006B17C4 = 1;
        }
    }
    if (g_Unknown_0076F4BC == 0) {
        Sub_005E8810(0);
        Sub_005E87D0(0);
        if (g_HeadsSwapped_00758688 == 1) {
            CPed_RestoreAllHeads_00502FE0();
        }
        SetAllFlags_005AF060(0);
        g_Unknown_0076F4BC = 1;
    }
    g_FixedCameraFrames_0076F518 = 0.0f;
    g_WasPathCamera_0076F67D = false;
    g_WasPresetCamera_0076F67E = false;
    if (!IsScopeOverlayActive_00598150()) {
        ResetZoom_005AEC00();
    }

    Vec4 centreCopy = *centre;
    Vec4 computed = {0.0f, 0.0f, 0.0f, 0.0f};
    ComputePositions_00434FA1(self, position, &centreCopy, (word_t)cameraMatrix, focus, &computed);
    if (!IsEyeView() && !IsCrawlingAfterDive_00515260(self)) {
        *position = computed;
    }
    HideNearbyObjects_005B1F00(position, (word_t)cameraMatrix, centre, (word_t)focus);

    // Let the distance limit drop only gradually.
    double limit = g_MaxDistance_0076F2E4;
    double step = g_SavedMaxDistance_0076F274 - limit;
    if (g_MaxDistanceStep_0076F664 < step) {
        g_MaxDistance_0076F2E4 = (float)(step * g_MaxDistanceStepScale_0076F668 + limit);
        limit = g_MaxDistance_0076F2E4;
    }
    g_SavedMaxDistance_0076F274 = (float)limit;

    if (!self->freeLookActive) {
        g_FixedPositionFrames_0076F65C = 1.0f;
    }
    if (self->pedState != PED_STATE_CRAWL && !IsCrawlingAfterDive_00515260(self) &&
        (g_Unknown_007894A4 == 0 || g_Unknown_007894A8 == 0) && (self->playerFlags & PLAYERFLAG_FOLLOW_CAMERA) != 0) {
        UpdateFollow_005B1C70(self, centre, focus);
    }
    if (g_0076F278 != 0) {
        g_MaxDistance_0076F2E4 = 1.0f;
    }

    // Shake set 0 runs at full scale while the player looks through a scope.
    float shakeScale = g_ShakeScale_0076F6A4;
    if (IsScopeOverlayActive_00598150()) {
        PlayerCamera_t_SetShakeScale_005911D0(&g_PlayerCamera_0076F240, 0, 1.0f);
    }
    UpdateShake_005AF560(self, position, cameraMatrix);
    if (IsScopeOverlayActive_00598150()) {
        PlayerCamera_t_SetShakeScale_005911D0(&g_PlayerCamera_0076F240, 0, shakeScale);
    }

    if (g_IsTargetActive_0076F526) {
        UpdateBlend_005B12F0(self);
        if (IsEyeView()) {
            Matrix_Rotate_0057F6A0(cameraMatrix, &g_AxisX_006B3218, self->pitch);
            Matrix_Rotate_0057F6A0(cameraMatrix, &g_AxisY_006B3228, self->heading);
        }
    }

    if (g_Shaking_0076F244 != 0) {
        Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&delta, position, &g_FixedPosition_0076F640);
        float speed = g_ShakeSpeed_0076F25C;
        float amount = StepShake();
        if (g_Shaking_0076F244 == SHAKE_ROTATE) {
            BlendMatrices_005B0FC0(self, oldMatrix, cameraMatrix, g_ShakeProgress_0076F258);
        } else if (g_Shaking_0076F244 == SHAKE_MOVE) {
            // FinishShake overwrites this position again.
            Vec4 way, part, sum;
            float progress = g_ShakeProgress_0076F258;
            const void* whole = Vec3Sub_00415CA0(&way, position, Row(oldMatrix, 3));
            const void* scaled = VectorScale_00430900(&part, whole, progress);
            Vec4_t_Set_00414BF0(position, VectorAdd_004308D0(&sum, Row(oldMatrix, 3), scaled));
        }
        FinishShake(position, &delta, amount, speed);
    }

    Frame_t_MarkDirty_005C0820(CameraFrame(self->camera));
    Sub_005AEFC0();
    g_MaxDistance_0076F2E4 = 1.0f;
    g_FixedPosition_0076F640 = *position;
}

// Places the camera for this frame. Runs once per rendered frame on the player.
// @fn 0x0042B786 void(ecx)
extern "C" void Process_0042B786(CPlayer* self)
{
    PlayerCamera_t_UpdateOffsets_005917A0(&g_PlayerCamera_0076F240, self);
    if (Sub_004F6300(self)) {
        ShakeCameraForPlayer_005141C0(&g_PlayerCamera_0076F240);
    } else if (self->pedState == PED_STATE_CLIMBING) {
        PlayerCamera_t_StartShake_00590F60(&g_PlayerCamera_0076F240, 50, 0.2f);
    } else {
        PlayerCamera_t_UpdateShake_00590F30(&g_PlayerCamera_0076F240);
    }
    Sub_005AEFE0();

    // The player's matrix, turned to where he will face: the camera hangs on it.
    Matrix focus = {{{0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 1.0f}}};
    Matrix_t_operatorAssign_004ADEE0(&focus, EntityMatrix(self));
    Matrix_Rotate_0057F6A0(&focus, &g_AxisY_006B3228, self->turnDelta);
    Vec4 centre = *Row(&focus, 3);
    const CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->animIds[bodyAnim->currentState] == ANIM_CLIMB_STEP) {
        centre.y = (float)((double)GetClimbStep_00514210() + centre.y);
    }

    bool instant = true;
    if (!(g_CameraFrameLimit_0076F650 > g_CameraFrameCount_0076F2B8) &&
        (self->playerFlags & PLAYERFLAG_IN_CUTSCENE) == 0 && !g_WasPathCamera_0076F67D &&
        !g_WasPresetCamera_0076F67E && g_Unknown_0076F4BC != 0) {
        instant = false;
        AT(uint8_t, self, 0x1118) = 0;
    }
    UpdateBlendSpeed_005AF0B0(self, g_SnapCameraParams_0076F222 != 0 || instant);
    SmoothMatrix_005B10A0(self, &focus);
    *Row(&focus, 3) = centre;
    Matrix_t_operatorAssign_004ADEE0(self->cameraMatrix, &focus);

    Matrix* cameraMatrix = &CameraFrame(self->camera)->local;
    Matrix oldMatrix;
    Matrix_t_operatorAssign_004ADEE0(&oldMatrix, cameraMatrix);
    Vec4* position = Row(cameraMatrix, 3);

    if (self->inputs[INPUT_LOOK_BEHIND] == 0) {
        ApplyLean(self, &focus, &centre, position);
    }

    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, &g_FixedPosition_0076F640, position);
    float movedDistance = Vec3_Length_0060DA40(&moved);
    g_0076F67C = 1.0f < movedDistance;

    float frameCount = g_CameraFrameCount_0076F2B8;
    g_CameraFrameCount_0076F2B8 = (float)(frameCount + 1.0);
    if (g_CameraFrameLimit_0076F650 > frameCount) {
        SettleBehindPlayer(self, &focus, cameraMatrix);
    }

    if (g_AppState_006EC990 == APP_STATE_IN_GAME) {
        bool presetRuns = FollowCamera_t_Update_005CB610((Camera_t*)self->camera);
        bool cutsceneRuns = Sub_005B7710((Camera_t*)self->camera);
        bool softSwitch = g_0077D6AC;
        bool executing = CPlayer_IsExecuting_005981B0(self) != 0;
        bool started = CPlayer_TryStartExecution_005A93B0(self, false);
        if ((presetRuns || executing || started || g_PresetWanted_007897FD) && 0.0f < self->health) {
            RunPresetCamera(self, &focus, cameraMatrix, presetRuns, softSwitch);
            return;
        }
        if (cutsceneRuns || ((CameraPath_t_Update_005CA1D0((Camera_t*)self->camera) ||
                              (self->playerFlags & PLAYERFLAG_IN_CUTSCENE) != 0) &&
                             0.0f < self->health && !IsEyeView())) {
            RunPathCamera(self, &oldMatrix, cameraMatrix);
            return;
        }
    }

    g_PresetWanted_007897FD = false;
    if (g_WasPathCamera_0076F67D || g_WasPresetCamera_0076F67E) {
        SnapBehindPlayer_005B1FA0(self, &g_PlayerCamera_0076F240, cameraMatrix, position, &focus, Row(&focus, 3));
        Sub_005AEFC0();
    } else if (g_CameraFrameLimit_0076F650 <= g_CameraFrameCount_0076F2B8) {
        RunNormalCamera(self, &focus, &oldMatrix, cameraMatrix);
    } else {
        Sub_005AEFC0();
        g_FixedPosition_0076F640 = *position;
    }
}

// Seconds the player's animation advanced this frame, or 0 if he is not executing anyone.
static float ExecutionTimeStep(CPlayer* player)
{
    if (!CPlayer_IsExecuting_005981B0(player)) {
        return 0.0f;
    }
    return ((CAnimBlendAssociation*)CPedBodyAnim_t_GetCurrentAnim_004179DD(player->m_pBodyAnim))->timeStep;
}

static void HoldLastView(Camera_t* camera)
{
    g_HoldLastView_0078B210 = true;
    Matrix_t_operatorAssign_004ADEE0(&CameraFrame(camera)->local, &g_FollowCamera_00789808.matrix);
}

// Adds a frame to the preset's time, at the speed of the execution's animation if there is one.
static void AdvancePresetTime(CPlayer* player)
{
    float step = ExecutionTimeStep(player);
    if (step <= 0.0f) {
        step = GetFrameDelta_004892F0();
    }
    g_PresetTime_00789820 = (float)((double)g_PresetTime_00789820 + step);
}

static void NormaliseIfNotZero(Vec4* v)
{
    bool isZero = fabs(v->x) <= ZERO_LENGTH && fabs(v->y) <= ZERO_LENGTH && fabs(v->z) <= ZERO_LENGTH;
    if (!isZero) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

// Plays the current camera preset: goes to its next pair when the time has come and places the camera around
// the player. Returns whether a preset is in charge; also true while one failed and its time is not over.
// @fn 0x005CB610 al(ecx)
extern "C" bool FollowCamera_t_Update_005CB610(Camera_t* camera)
{
    if (g_HoldLastView_0078B210) {
        CPlayer* player = g_Player_00789490;
        float step = ExecutionTimeStep(player);
        if (step <= 0.0f) {
            step = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : MIN_FRAME_TIME;
        }
        g_PresetTime_00789820 = (float)((double)g_PresetTime_00789820 + step);
        CPlayer_FreezeExecutionAnims_00429716(player, true, g_PresetTime_00789820);
        Matrix_t_operatorAssign_004ADEE0(&CameraFrame(camera)->local, &g_FollowCamera_00789808.matrix);
        return false;
    }

    if (g_CurrentPreset_007897F0 == nullptr) {
        CPlayer_FreezeExecutionAnims_00429716(g_Player_00789490, false, 0.0f);
        if (!g_PresetFailed_00789819) {
            return false;
        }
        CPlayer* player = g_Player_00789490;
        AdvancePresetTime(player);
        CPlayer_FreezeExecutionAnims_00429716(player, true, g_PresetTime_00789820);
        if (!(g_PresetEndTime_0078981C < g_PresetTime_00789820)) {
            return true;
        }
        if (0.0f < g_PresetEndTime_0078981C) {
            HoldLastView(camera);
        }
        g_PresetEndTime_0078981C = 0.0f;
        g_PresetFailed_00789819 = false;
        g_PresetWanted_007897FD = false;
        return false;
    }

    float timeBefore = g_PresetTime_00789820;
    if (g_0076F860 == 0) {
        AdvancePresetTime(g_Player_00789490);
    }
    CPlayer_FreezeExecutionAnims_00429716(g_Player_00789490, true, g_PresetTime_00789820);

    if (g_PairEndTime_007897F4 < timeBefore) {
        g_CurrentPairIndex_007897F8++;
        if (g_CurrentPairIndex_007897F8 >= g_CurrentPreset_007897F0->numPairs) {
            HoldLastView(camera);
            g_CurrentPreset_007897F0 = nullptr;
            g_PairEndTime_007897F4 = 0.0f;
            g_CurrentPairIndex_007897F8 = 0;
            g_CurrentPair_007897EC = nullptr;
            return false;
        }
        if (g_ClearSplatsPerPair_0078B1CC) {
            ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
        }
        g_CurrentPair_007897EC = &g_CurrentPreset_007897F0->pairs[g_CurrentPairIndex_007897F8];
        g_PairEndTime_007897F4 = (float)((double)g_CurrentPair_007897EC->duration + g_PairEndTime_007897F4);
    }
    if (g_PrintCameraKeys_00789818) {
        PrintCameraKey_005B7270(g_CurrentPair_007897EC);
    }

    // Both ends of the pair are relative to the player.
    Matrix* playerMatrix = EntityMatrix(g_Player_00789490);
    Matrix* cameraMatrix = &CameraFrame(camera)->local;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 lookAtOffset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&offset, (const Vec4*)g_CurrentPair_007897EC->offset, playerMatrix);
    Vec3_RotateBy_00580390(&lookAtOffset, (const Vec4*)g_CurrentPair_007897EC->lookAt, playerMatrix);
    Vec4 lookAt = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&lookAt, Row(playerMatrix, 3), &lookAtOffset);

    const CPedBodyAnim_t* bodyAnim = g_Player_00789490->m_pBodyAnim;
    if (bodyAnim->currentState == BODY_STATE_EXECUTE) {
        int32_t anim = bodyAnim->animIds[BODY_STATE_EXECUTE];
        if (anim >= EXECUTE_ANIM_FIRST_SET_BACK && anim <= EXECUTE_ANIM_LAST_SET_BACK) {
            Vec3_Sub_0060D830(&lookAt, &lookAt, Row(playerMatrix, 2));
        }
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};  // from the looked-at point to the camera
    Vec3_Sub_0060D830(&direction, &offset, &lookAtOffset);
    float length = Vec3_Length_0060DA40(&direction);
    Vec3DivideScalar_0043DB80(&direction, length);

    // How far out the camera can go before something is in the way
    FollowCamera_t_TryPosition_005CAB50(g_CurrentPair_007897EC, &g_WantedDistance_0076F2DC);
    if (g_PresetTestMode_007897FC == PRESET_MODE_ALWAYS || g_PresetTestMode_007897FC > 3) {
        g_WantedDistance_0076F2DC = 1.0f;
    } else if (g_PresetTestMode_007897FC > 0) {
        g_WantedDistance_0076F2DC = g_CurrentPair_007897EC->thr;
    }
    float distance = (float)((double)g_WantedDistance_0076F2DC * length);
    Vec4 way = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&way, &direction, distance);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, &lookAt, &way);
    *Row(cameraMatrix, 3) = position;

    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&forward, &direction);
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &g_AxisY_006B3228, &forward);
    NormaliseIfNotZero(&right);
    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, &forward, &right);
    NormaliseIfNotZero(&up);
    *Row(cameraMatrix, 2) = forward;
    *Row(cameraMatrix, 0) = right;
    *Row(cameraMatrix, 1) = up;
    Matrix_Rotate_0057F6A0(cameraMatrix, &g_AxisZ_006B3238, g_CurrentPair_007897EC->roll);
    Matrix_t_operatorAssign_004ADEE0(&g_FollowCamera_00789808.matrix, cameraMatrix);
    return true;
}
