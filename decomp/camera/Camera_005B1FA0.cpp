// Camera state changes: snapping behind the player, starting camera paths, and starting, ending and
// steering scripted cutscenes.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CameraPath_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FollowCamera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"

enum : int32_t { GAMESTATE_PLAYING = 1 };  // (?)

static const uint32_t PLAYERFLAG_IN_CUTSCENE = 0x100;
static const int SNAP_ITERATIONS = 30;
static const int32_t CUTSCENE_SHAKE_SET = 6;
static const float MAX_FLOAT = 3.4028234663852886e+38f;

extern "C" {
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x005F56B0 void()
void CWeather_t_RequestCoverCheck_005F56B0();
// @abi 0x005B73E0 void(ecx)
void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self);
// @abi 0x00434FA1 void(ecx,s0,s1,s2,s3,s4)
void ComputePositions_00434FA1(CPlayer* self, Vec4* cameraPosition, const Vec4* centre, word_t unused,
                               const Matrix* matrix, Vec4* outPosition);
// @abi 0x005B1F00 void(s0,s1,s2,s3)
void HideNearbyObjects_005B1F00(const Vec4* cameraPosition, word_t unused, const Vec4* centre, word_t unused2);
// @abi 0x005B1960 void(ecx,s0,s1,s2,s3)
void ComputeCamera_005B1960(CPlayer* self, Vec4* cameraPosition, const Vec4* centre, Matrix* cameraMatrix,
                            const Matrix* matrix);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x005AF720 void(s0)
void Sub_005AF720(int32_t time);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x005C9F50 eax(s0)
CameraPath_t* CameraPath_t_FindByName_005C9F50(const char* name);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// @abi 0x00589770 void()
void HideSecondOverlay_00589770();
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x0041B0F0 void(ecx)
void cAI_Manager_t_BeginCutscene_0041B0F0(cAI_Manager_t* self);
// @abi 0x0042F720 void(ecx)
void cAI_Manager_t_EndCutscene_0042F720(cAI_Manager_t* self);
// @abi 0x005AF060 eax(s0)
word_t SetAllFlags_005AF060(word_t value);
// @abi 0x00595630 void(ecx,s0:b)
void CameraShake_t_SetEnabled_00595630(CameraShake_t* self, uint8_t enabled);
// @abi 0x00591160 void(ecx,s0,s1:b,s2,s3,s4)
void PlayerCamera_t_SetShakeParams_00591160(PlayerCamera_t* self, int32_t set, bool rotation, float amplitude,
                                            float frequency, float roughness);
// @abi 0x00599140 void(ecx)
void CPlayer_TryEndCrouch_00599140(CPlayer* self);
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x005A5BE0 void(ecx)
void CPlayer_ResetActions_005A5BE0(CPlayer* self);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x005983B0 void(ecx)
void CPlayer_FinishPitchMove_005983B0(CPlayer* self);
// @abi 0x0051D500 void(ecx)
void CAutoPed_ClearMoveRequest_0051D500(CAutoPed* self);
// @abi 0x0051D4B0 void(ecx)
void CAutoPed_StopNavigation_0051D4B0(CAutoPed* self);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x004C6820 void(ecx)
void cMusicManager_StopTaggedStreams_004C6820(cMusicManager* self);
// @abi 0x004C56F0 eax()
word_t cDMAudio_IsScriptedStreamPrepared_004C56F0();
// @abi 0x004C56D0 void()
void cDMAudio_StopScriptedStream_004C56D0();
// @abi 0x007D50B0 void()
void SubtitleManager_t_ClearCurrent_007D50B0();
// @abi 0x005D0450 eax()
int32_t IsCutsceneSkippable_005D0450();
// @abi 0x005D0430 void()
void ResetCutsceneState_005D0430();
// @abi 0x005D02A0 void()
void SetCutsceneCamera_005D02A0();

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x004F7430 eax(ecx)
void* Sub_004F7430(void* self);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);

extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern int32_t g_GameState_006D3834;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_InputEnabled_006B17C4;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern Vec3 g_WorldUp_006D4E9C;
extern float g_ViewScale_00788C4C;  // one over the zoom
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern CTextOverlay g_TextOverlayA_006B3FB8;
extern cAI_Manager_t g_AiManager_006E5F78;
extern cMusicManager g_MusicManager_006FC1B8;
extern uint8_t g_0077D6AC;

// Player camera (parts of the object at 0076F240)
extern uint8_t g_PlayerCamera_0076F240[];
extern float g_CameraFrameCount_0076F2B8;
extern float g_Distance_0076F2D8;
extern float g_WantedDistance_0076F2DC;
extern float g_TargetDistanceLimit_0076F2EC;
extern float g_CameraFrameLimit_0076F650;
extern uint8_t g_0076F67C;  // set when the camera has to restart from a new place (?)
extern float g_ScriptShakePosition_0076F750[3];  // amplitude, frequency, roughness (shake set 7)
extern float g_ScriptShakeRotation_0076F75C[3];

extern uint8_t g_CameraPathActive_00789794;
extern uint8_t g_CameraPathActive2_00789795;
extern CameraPath_t* g_PositionPath_00789798;
extern CameraPath_t* g_LookAtPath_0078979C;

extern int32_t g_CurrentPair_007897EC;
extern int32_t g_CurrentPreset_007897F0;
extern float g_PairEndTime_007897F4;
extern int32_t g_CurrentPairIndex_007897F8;
extern FollowCamera_t g_FollowCamera_00789808;

// Cutscene state
extern Matrix* g_TurnTarget_0078D56C;
extern Camera_t* g_CutsceneCamera_0078D57C;
extern int32_t g_CutsceneRunning_0078D584;
extern Matrix* g_TurnMatrix_0078D588;
extern int32_t g_IsCameraMoving_0078D58C;
extern int32_t g_IsCameraTurning_0078D598;
extern void* g_0078D5A0;
extern Matrix* g_0078D5A4;
extern Matrix* g_0078D5A8;
extern int32_t g_IsCameraZooming_0078D5B0;
extern float g_ZoomCurrent_0078D5B8;
extern float g_0078D5C4;
extern int32_t g_0078D5C8;
extern int32_t g_0078D5CC;
extern int32_t g_0078D5D0;
extern int32_t g_0078D5D4;
extern int32_t g_0078D5D8;
extern int32_t g_0078D5DC;
extern int32_t g_CutsceneSkipped_0078D5EC;
extern uint8_t g_ScriptedStreamPrepared_0078D5F0;
extern uint8_t g_SavedShakeEnabled_0078D5F1;
extern uint8_t g_KeepHudInCutscene_0078D5F2;
extern Vec4 g_CutsceneStartLookAt_0078D620;
extern Vec4 g_CutsceneStartPosition_0078D630;
}

static inline Vec3* Row(Matrix* matrix, int row)
{
    return (Vec3*)matrix->m[row];
}

static inline Frame_t* CameraFrame(Camera_t* camera)
{
    return (Frame_t*)camera->frame;
}

static inline Frame_t* PlayerFrame()
{
    return ((Clump_t*)g_Player_00789490->clump)->rootFrame;
}

static inline PlayerCamera_t* GetPlayerCamera()
{
    return (PlayerCamera_t*)g_PlayerCamera_0076F240;
}

// strcpy, which the original has inlined: no check of the length.
static inline void CopyString(char* out, const char* text)
{
    char c;
    do {
        c = *text++;
        *out++ = c;
    } while (c != '\0');
}

static void NormaliseIfNotZero(Vec3* v)
{
    if (!Vec3IsZero_0041A300(v)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

static Matrix* NewIdentityMatrix()
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix != nullptr) {
        *matrix = {{{0.0f, 0.0f, 0.0f, 0.0f},
                    {0.0f, 0.0f, 0.0f, 0.0f},
                    {0.0f, 0.0f, 0.0f, 0.0f},
                    {0.0f, 0.0f, 0.0f, 1.0f}}};
    }
    Matrix_SetIdentity_0057E390(matrix);
    return matrix;
}

// Puts the camera straight behind the player: starts 2 m behind `centre` and runs the follow camera
// 30 times so that it settles within this frame. ComputeCamera writes the camera's axes to `cameraMatrix`;
// the caller passes that matrix's last row as `position`.
// @fn 0x005B1FA0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void SnapBehindPlayer_005B1FA0(CPlayer* self, PlayerCamera_t* camera, Matrix* cameraMatrix,
                                          Vec4* position, Matrix* matrix, const Vec4* centre)
{
    if (self->tranqHits != 0) {
        CPed_ClearTranqEffect_004F8F50(self);
    }
    if (AT(uint8_t, camera, 0x43D) != 0) {
        CWeather_t_RequestCoverCheck_005F56B0();
    }
    ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);

    AT(float, camera, 0xA4) = 1.0f;
    AT(float, camera, 0x9C) = 1.0f;  // wanted distance
    AT(float, camera, 0x98) = 1.0f;  // distance
    AT(uint8_t, camera, 0x43C) = 1;
    AT(int32_t, camera, 0x418) = 3;
    g_InputEnabled_006B17C4 = 0;

    for (int i = SNAP_ITERATIONS; i != 0; i--) {
        Vec4 behind = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860((Vec3*)&behind, Row(matrix, 2), 2.0f);
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&start, centre, &behind);
        *position = start;

        Vec4 centreCopy = *centre;
        Vec4 computed = {0.0f, 0.0f, 0.0f, 0.0f};
        ComputePositions_00434FA1(self, position, &centreCopy, (word_t)cameraMatrix, matrix, &computed);
        *position = computed;

        HideNearbyObjects_005B1F00(position, (word_t)cameraMatrix, centre, (word_t)matrix);

        double step = (double)AT(float, camera, 0x34) - AT(float, camera, 0xA4);
        if (AT(float, camera, 0x424) < step) {
            AT(float, camera, 0xA4) = (float)(step + AT(float, camera, 0xA4));
        }
        AT(float, camera, 0x34) = AT(float, camera, 0xA4);

        ComputeCamera_005B1960(self, position, centre, cameraMatrix, matrix);
    }

    if (AT(uint8_t, camera, 0x43D) != 0) {
        AT(uint8_t, camera, 0x414) = 0;
        Sub_005AF720((uint32_t)Random_00401000() % 12 + 17);
    }
    if (AT(uint8_t, camera, 0x43E) != 0 && g_0077D6AC == 0) {
        AT(uint8_t, camera, 0x414) = 1;
        Sub_005AF720((Random_00401000() & 3) + 9);
    }
    AT(uint8_t, camera, 0x43D) = 0;
    AT(float, camera, 0x2D8) = 0.0f;
    AT(uint8_t, camera, 0x43E) = 0;
    AT(Vec4, camera, 0x400) = *position;
}

// Starts a camera path. It either moves the camera or moves the point the camera looks at. With a duration
// of 0 the path keeps the settings of its last start. Returns 0 if there is no such path.
// @fn 0x005C9FB0 eax(s0,s1,s2:b,s3:b,s4:b,s5)
extern "C" int32_t CameraPath_t_Start_005C9FB0(const char* name, float duration, uint8_t linear, uint8_t movesCamera,
                                               uint8_t positionOnly, void* onFinished)
{
    CameraPath_t* path = CameraPath_t_FindByName_005C9F50(name);
    if (path == nullptr) {
        return 0;
    }
    g_0076F67C = 1;
    if (duration != 0.0f) {
        CopyString(path->name, name);
        path->duration = duration;
        AT(int32_t, path, 0x2C) = linear;
        AT(int32_t, path, 0x30) = movesCamera;
        AT(int32_t, path, 0x34) = positionOnly;
    }

    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    path->onFinished = onFinished;
    path->startTime = now;
    path->endTime = (float)((double)now + path->duration);

    if (AT(int32_t, path, 0x30) != 0) {
        g_CameraPathActive_00789794 = 1;
        g_PositionPath_00789798 = path;
    } else {
        g_CameraPathActive2_00789795 = 1;
        g_LookAtPath_0078979C = path;
    }
    return 1;
}

// Point on the path at `fraction` (0..1) of its time, with ease in and out unless the path is linear.
// At exactly 1 it also reads the key after the last one, with weight 0.
// @fn 0x005CA080 eax(ecx,s0,s1)
extern "C" Vec4* CameraPath_t_Evaluate_005CA080(CameraPath_t* self, float fraction, Vec4* out)
{
    float t = (float)fabs(fraction);
    if (AT(int32_t, self, 0x2C) == 0) {
        if (t <= 0.5f) {
            t = (float)(((double)t + t) * t);
        } else {
            t = (float)(-2.0 * t * t - 1.0 + t * 4.0);
        }
    }
    t = (float)((double)(self->numKeys - 1) * t);
    int32_t index = (int32_t)(int64_t)t;  // _ftol2: the low half of a 64-bit conversion
    const Vec4* key = (const Vec4*)self->keys + index;
    float nextWeight = (float)((double)t - index);

    Vec4 next = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 current = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860((Vec3*)&current, (const Vec3*)key, (float)(1.0 - nextWeight));
    Vec3_Scale_0060D860((Vec3*)&next, (const Vec3*)(key + 1), nextWeight);
    Vec3_Add_0060D800(out, &current, &next);
    return out;
}

// Resets the follow camera's state and puts the camera 3 m behind and 2 m above the player.
// Both callers pass the game camera, not the FollowCamera_t.
// @fn 0x005CAA40 void(ecx)
extern "C" void FollowCamera_t_ResetBehindPlayer_005CAA40(Camera_t* camera)
{
    g_PairEndTime_007897F4 = 0.0f;
    g_CurrentPreset_007897F0 = 0;
    g_WantedDistance_0076F2DC = 1.0f;
    g_CurrentPairIndex_007897F8 = 0;
    g_Distance_0076F2D8 = 1.0f;
    g_CurrentPair_007897EC = 0;
    g_TargetDistanceLimit_0076F2EC = 1.0f;
    AT(uint8_t, &g_FollowCamera_00789808, 0x11) = 0;
    AT(uint8_t, &g_FollowCamera_00789808, 0x1A08) = 0;

    Frame_t* playerFrame = PlayerFrame();
    AT(Vec4, CameraFrame(camera)->local.m[3], 0) = AT(Vec4, playerFrame->local.m[3], 0);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860((Vec3*)&offset, Row(&playerFrame->local, 2), 3.0f);
    Vec3* position = Row(&CameraFrame(camera)->local, 3);
    Vec3_Sub_0060D830(position, position, &offset);

    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860((Vec3*)&offset, Row(&PlayerFrame()->local, 1), 2.0f);
    position = Row(&CameraFrame(camera)->local, 3);
    Vec3_Add_0060D800(position, position, &offset);
}

// Switches the game into a scripted cutscene. Returns 0 if one is already running.
// @fn 0x005D02B0 eax()
extern "C" int32_t StartCutscene_005D02B0()
{
    if (g_GameState_006D3834 == GAMESTATE_PLAYING && g_CutsceneRunning_0078D584 != 0) {
        return 0;
    }
    if (g_Unknown_0076E5B3) {
        g_Unknown_0076E5B3 = false;
    }
    HideSecondOverlay_00589770();
    if (g_TextOverlayA_006B3FB8.isActive != 0) {
        g_TextOverlayA_006B3FB8.isActive = 0;
        CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayA_006B3FB8, 0);
    }
    cAI_Manager_t_BeginCutscene_0041B0F0(&g_AiManager_006E5F78);
    SetAllFlags_005AF060(1);

    CameraShake_t* shake = g_Player_00789490->cameraShake;
    g_SavedShakeEnabled_0078D5F1 = shake->enabled;
    CameraShake_t_SetEnabled_00595630(shake, 0);

    CPlayer* player = g_Player_00789490;
    g_CutsceneRunning_0078D584 = 1;
    if (player != nullptr && g_GameState_006D3834 == GAMESTATE_PLAYING) {
        player->playerFlags |= PLAYERFLAG_IN_CUTSCENE;
        int32_t state = player->m_pBodyAnim->currentState;
        bool keepsPose = (state >= 0x31 && state <= 0x37) || (state >= 0x4C && state <= 0x4E);
        if (!keepsPose) {
            CPlayer_TryEndCrouch_00599140(player);
        }
        CPlayer_StopFreeLook_00598EB0(player);
    }

    float viewScale = g_ViewScale_00788C4C;
    g_0078D5C4 = viewScale;
    g_ZoomCurrent_0078D5B8 = viewScale;
    Frame_t* frame = CameraFrame(g_Camera_00789488);
    g_CutsceneStartPosition_0078D630 = AT(Vec4, frame->local.m[3], 0);
    Vec3_Add_0060D800(&g_CutsceneStartLookAt_0078D620, frame->local.m[2], &g_CutsceneStartPosition_0078D630);

    g_InputEnabled_006B17C4 = 0;
    CPlayer_ResetActions_005A5BE0(g_Player_00789490);
    if (g_KeepHudInCutscene_0078D5F2 == 0) {
        HudManager_t_GetInstance_0041CD6C()->visible = false;
    }
    if (g_GameState_006D3834 == GAMESTATE_PLAYING) {
        cMusicManager_StopTaggedStreams_004C6820(&g_MusicManager_006FC1B8);
    }
    g_ScriptedStreamPrepared_0078D5F0 = (uint8_t)cDMAudio_IsScriptedStreamPrepared_004C56F0();
    return 1;
}

// Ends the scripted cutscene and gives the player, HUD and camera shake back. Returns 0 if none is running.
// @fn 0x004362AB eax()
extern "C" int32_t EndCutscene_004362AB()
{
    if (g_CutsceneRunning_0078D584 == 0) {
        return 0;
    }
    g_CutsceneRunning_0078D584 = 0;
    g_Player_00789490->playerFlags &= ~PLAYERFLAG_IN_CUTSCENE;
    CAutoPed_ClearMoveRequest_0051D500(g_Player_00789490);
    CAutoPed_StopNavigation_0051D4B0(g_Player_00789490);
    CPlayer_ResetActions_005A5BE0(g_Player_00789490);
    CPlayer_SetTargetPitch_0059D690(g_Player_00789490, MAX_FLOAT);  // back to the default pitch
    CPlayer_FinishPitchMove_005983B0(g_Player_00789490);
    HudManager_t_GetInstance_0041CD6C()->visible = true;
    cAI_Manager_t_EndCutscene_0042F720(&g_AiManager_006E5F78);
    if (IsCutsceneSkippable_005D0450()) {
        ResetCutsceneState_005D0430();
    }
    if (g_CutsceneSkipped_0078D5EC != 0) {
        if (g_ScriptedStreamPrepared_0078D5F0 == 0) {
            cDMAudio_StopScriptedStream_004C56D0();
        }
        SubtitleManager_t_ClearCurrent_007D50B0();
    }

    CameraShake_t_SetEnabled_00595630(g_Player_00789490->cameraShake, g_SavedShakeEnabled_0078D5F1);
    const float* shake = g_ScriptShakePosition_0076F750;
    PlayerCamera_t_SetShakeParams_00591160(GetPlayerCamera(), CUTSCENE_SHAKE_SET, false, shake[0], shake[1], shake[2]);
    shake = g_ScriptShakeRotation_0076F75C;
    PlayerCamera_t_SetShakeParams_00591160(GetPlayerCamera(), CUTSCENE_SHAKE_SET, true, shake[0], shake[1], shake[2]);
    return 1;
}

// Clears the cutscene state and allocates its matrices. Runs at every level load; the old matrices are
// not freed here.
// @fn 0x005D06E0 void()
extern "C" void InitCutscenes_005D06E0()
{
    g_IsCameraMoving_0078D58C = 0;
    g_IsCameraTurning_0078D598 = 0;
    g_IsCameraZooming_0078D5B0 = 0;
    g_0078D5C8 = 0;
    g_0078D5CC = 0;
    g_0078D5D0 = 0;
    g_0078D5D4 = 0;

    void* memory = Mem_Alloc_00580ED0(0x2C);
    g_0078D5A0 = memory != nullptr ? Sub_004F7430(memory) : nullptr;

    g_0078D5A4 = NewIdentityMatrix();
    Matrix_SetIdentity_0057E390(g_0078D5A4);
    g_0078D5A8 = NewIdentityMatrix();
    Matrix_SetIdentity_0057E390(g_0078D5A8);
    g_TurnMatrix_0078D588 = NewIdentityMatrix();
    Matrix_SetIdentity_0057E390(g_TurnMatrix_0078D588);
    g_TurnTarget_0078D56C = NewIdentityMatrix();
    Matrix_SetIdentity_0057E390(g_TurnTarget_0078D56C);

    SetCutsceneCamera_005D02A0();
    g_0078D5D8 = 0;
    g_0078D5DC = 0;
    ResetCutsceneState_005D0430();
}

// Points the cutscene camera along `direction`, which is normalised in place. The camera's own forward row
// keeps the length the caller passed. Returns 0 if there is no cutscene camera.
// @fn 0x005D0EB0 eax(s0)
extern "C" int32_t SetCameraDirection_005D0EB0(Vec4* direction)
{
    g_CameraFrameCount_0076F2B8 = g_CameraFrameLimit_0076F650;
    if (g_CutsceneCamera_0078D57C == nullptr) {
        return 0;
    }
    Matrix* matrix = &CameraFrame(g_CutsceneCamera_0078D57C)->local;
    Vec3* forward = (Vec3*)direction;
    Vec3* right = Row(matrix, 0);
    Vec3* up = Row(matrix, 1);

    AT(Vec4, matrix->m[2], 0) = *direction;
    NormaliseIfNotZero(forward);
    Vec3_Cross_0060D910(right, &g_WorldUp_006D4E9C, forward);
    NormaliseIfNotZero(right);
    Vec3_Cross_0060D910(up, forward, right);
    NormaliseIfNotZero(up);

    Frame_t_MarkDirty_005C0820(CameraFrame(g_CutsceneCamera_0078D57C));
    return 1;
}
