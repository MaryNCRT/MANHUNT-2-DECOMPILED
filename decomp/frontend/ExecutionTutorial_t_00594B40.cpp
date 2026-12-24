// Execution tutorial: its black backdrop, the director's voice and the blood of a finished execution.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/tSampleInfo.h"

// What the tutorial knows about one gesture, from its blood sound on (records are 0x70 apart).
struct TutorialGestureBlood {
    char soundName[0x20];
    float delay;            // seconds after the success at which the blood appears
    uint8_t rest[0x4C];     // reaches into the next gesture's record
};
static_assert(sizeof(TutorialGestureBlood) == 0x70, "tutorial gesture record");

extern "C" {
void CIm_t_SetSkipOffscreenTest_004203D6(bool skip);
void CIm_t_BeginTriangles2D_006099A0(void* texture);
int32_t CIm_t_DrawTriangle2D_006089A0(float x1, float y1, float x2, float y2, float x3, float y3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
// @abi 0x00608990 void()
void CIm_t_Flush2DDefault_00608990();

bool IsStreamEventPlaying_004CE020();
void PlayStreamEvent_004CE040(int32_t bank, int32_t sample, float volume);
float RandomFloatInRange_0057DC70(float min, float max);
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
void ExecutionTutorial_t_PlaySound_00594C20(ExecutionTutorial_t* self, const char* name);
// @abi 0x005B78B0 al(ecx,s0,s1,s2)
bool ScreenSplatPool_t_AddSplat_005B78B0(ScreenSplatPool_t* self, const Vec4* position, float radius, int32_t a3);

// Empty destructors of the three splat positions below.
void Sub_00636BA0();
void Sub_00636BB0();
void Sub_00636BC0();

extern cSampleManager g_SampleManager_006FC2E0;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern TutorialGestureBlood g_TutorialGestureBlood_006CEC40[];
extern int32_t g_TutorialBackgroundAlpha_006CF05C;
extern float g_TutorialSplatRadius_006CF068;

// Function statics of PlayBloodSuccess and their "constructed" bits.
extern Vec4 g_TutorialSplatMinusCorner_0076DF60;
extern Vec4 g_TutorialSplatPlusCorner_0076DF70;
extern Vec4 g_TutorialSplatCentre_0076DF80;
extern uint32_t g_TutorialSplatInit_0076DF90;
}

// Darkens the whole screen with two black triangles.
// @fn 0x00594B40 void()
extern "C" void ExecutionTutorial_t_DrawBackground_00594B40()
{
    CIm_t_SetSkipOffscreenTest_004203D6(true);
    CIm_t_BeginTriangles2D_006099A0(nullptr);

    int32_t alpha = g_TutorialBackgroundAlpha_006CF05C;
    CIm_t_DrawTriangle2D_006089A0(-1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  0, 0, 0, alpha, 0, 0, 0, alpha, 0, 0, 0, alpha);
    alpha = g_TutorialBackgroundAlpha_006CF05C;
    CIm_t_DrawTriangle2D_006089A0(1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  0, 0, 0, alpha, 0, 0, 0, alpha, 0, 0, 0, alpha);

    CIm_t_Flush2DDefault_00608990();
    CIm_t_SetSkipOffscreenTest_004203D6(false);
}

// Streams a voice line of the execution bank unless a stream is already playing.
// Half of the calls stay silent, but never more than two in a row.
// @fn 0x00594C90 void(ecx,s0)
extern "C" void ExecutionTutorial_t_PlayVoice_00594C90(ExecutionTutorial_t* self, const char* name)
{
    if (IsStreamEventPlaying_004CE020()) {
        return;
    }

    uint8_t& silentCalls = AT(uint8_t, self, 0x22);
    if (silentCalls != 2 && !(RandomFloatInRange_0057DC70(0.0f, 100.0f) > 50.0f)) {
        silentCalls++;
        return;
    }

    tSampleInfo info;
    if (cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, 1, name, &info, 1)) {
        float volume = (float)(g_SampleManager_006FC2E0.effectsMasterVolume / 127.0);
        PlayStreamEvent_004CE040(1, info.index, volume);
        silentCalls = 0;
    }
}

// Plays the blood sound of the finished gesture and splashes blood on the screen in three places.
// @fn 0x00594ED0 void(ecx)
extern "C" void ExecutionTutorial_t_PlayBloodSuccess_00594ED0(ExecutionTutorial_t* self)
{
    ExecutionTutorial_t_PlaySound_00594C20(self, g_TutorialGestureBlood_006CEC40[self->gesture].soundName);

    if (!(g_TutorialSplatInit_0076DF90 & 1)) {
        g_TutorialSplatInit_0076DF90 |= 1;
        g_TutorialSplatCentre_0076DF80 = {0.0f, 0.0f, 1.0f, 0.0f};
        atexit(Sub_00636BC0);
    }
    if (!(g_TutorialSplatInit_0076DF90 & 2)) {
        g_TutorialSplatInit_0076DF90 |= 2;
        g_TutorialSplatPlusCorner_0076DF70 = {1.0f, 1.0f, 1.0f, 0.0f};
        atexit(Sub_00636BB0);
    }
    if (!(g_TutorialSplatInit_0076DF90 & 4)) {
        g_TutorialSplatInit_0076DF90 |= 4;
        g_TutorialSplatMinusCorner_0076DF60 = {-1.0f, -1.0f, 1.0f, 0.0f};
        atexit(Sub_00636BA0);
    }

    ScreenSplatPool_t_AddSplat_005B78B0(&g_ScreenSplatPool_0077D788, &g_TutorialSplatCentre_0076DF80,
                                        g_TutorialSplatRadius_006CF068, 0);
    ScreenSplatPool_t_AddSplat_005B78B0(&g_ScreenSplatPool_0077D788, &g_TutorialSplatPlusCorner_0076DF70,
                                        g_TutorialSplatRadius_006CF068, 0);
    ScreenSplatPool_t_AddSplat_005B78B0(&g_ScreenSplatPool_0077D788, &g_TutorialSplatMinusCorner_0076DF60,
                                        g_TutorialSplatRadius_006CF068, 0);
}
