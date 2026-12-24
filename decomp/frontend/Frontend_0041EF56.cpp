// Frontend: level movies, the flickering beam, the legal screen, the periodic HUD and menu
// timers, the two-prompt screen, the message box and the "check the disc" loop left from the Wii.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSubtitleText.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/neo_FlexText.h"

typedef uint16_t wchar16;

struct SectorFile;
struct TextureDictionary_t;

enum LevelMovie {
    MOVIE_INTRO = 0,
    MOVIE_OUTRO = 1,
    MOVIE_FIRST_LEVEL = 2,
    MOVIE_STINGER = 3,
};

enum {
    kState_TextureAddress = 2,
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_Unknown9 = 9,
    kState_AlphaBlend = 12,
    kState_Fog = 21,
    kState_CullMode = 41,

    kLight_AffectsAll = 3,         // Light_t::flags: 1 objects, 2 map
    kPlayerFlag_Cheat = 8,         // CPlayer::playerFlags (?)
    kNumRepeatButtons = 6,
    kMaxTextPages = 500,
    kPageTurnSteps = 3,
    kNumMessageBoxButtons = 3,
    kLanguage_Spanish = 4,
};

// Which way the text window's page is turning.
enum PageTurn { PAGETURN_NONE = 0, PAGETURN_BACK = 1, PAGETURN_FORWARD = 2 };

// Steps of the disc check, g_DiscCheckState.
enum DiscCheckState { DISCCHECK_IDLE = 0, DISCCHECK_READING = 2, DISCCHECK_OPENED = 5 };

extern "C" {
float RandomFloat_00401040();
uint32_t Clock_t_GetElapsedMs_004B1840();
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void NullStub_004E1150();
word_t ReturnZero_004E08D0();
int32_t AlwaysTrue_004202E6();
int32_t GetFrontendMode_004103A7();

// Files and movies
void NormalizePathSlashes_0053ABA0(char* path);
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
bool SectorFile_Open_004CFEB0(const char* path, SectorFile* file);
bool SectorFile_ReadAsync_004CFEE0(SectorFile* file, void* buffer, uint32_t size, uint32_t position, void* callback);
bool SectorFile_Close_004CFED0(SectorFile* file);
int32_t CSubtitleText_Load_0056B1A0(CSubtitleText* self, const char* name, bool force);
bool Movie_Play_00614160(const char* fileName);

// Renderer
void CVideo_t_ResetTransforms_00606EE0();
void PushBlendState_006094C0();
word_t PopBlendState_006094F0();
void PushSetRenderState_00609600(word_t state, word_t value);
void PopAllRenderStates_006095E0();
word_t SetBlendFunc_00609480(word_t source, word_t dest);
void SetAlphaBlendDefault_006094B0();
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
void CIm_t_Flush3D_00608AD0();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void Begin2D_0060B610(int32_t action);
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t a1);
void ClearCurrentCamera_005B7720();
void Camera_t_EndScene_005B7700();
void Matrix_SetIdentity_0057E390(Matrix* self);
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
TextureDictionary_t* LoadTexDictionary_0053DF00(const char* path);
Texture_t* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name);
bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t unused);
bool CColourRamp_t_SetDefaultRamp_00605DD0(const char* textureName, int32_t slice);
bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime);
void DrawLegalScreenFrame_0053D6A0(float width, float height, int32_t alpha, void* texture);

// Periodic updates
void CDecals_t_Update_005E4C00();
void UpdateCountdownTimer_005417E0();
void TapeCounter_Advance_0053DDB0();
void TextScroll_Update_005485B0();
void CGlass_t_Update_005E2350();
void DebugLines_Update_0053D880();
void Clock_t_EnableFixedStep_004B17C0();
void Clock_t_DisableFixedStep_004B17F0();
int32_t Sub_0053DEE0();

// Text
void GetButtonInfoScale_005639E0(float* scaleX, float* scaleY);
void GetButtonInfoColour_00563A00(uint8_t* colour);
void SaveTextColour_0053F500();
void RestoreTextColour_0053F530();
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
float MeasureText_00543340(const wchar16* text, int32_t start, int32_t end, float scale, int32_t style,
                           bool scaleForLanguage, bool plainWidth);
float GetFontHeight_0053EC60(word_t font, float scale);
int32_t WideStrLen_0053EC90(const wchar16* text);
void PrintText_00544180(const wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t style,
                        bool scaleForLanguage);
void CentredToScreen_0053E0D0(Vec2* point);
int32_t Sub_00547E10();
uint32_t Mouse_GetFlag400_00547050();
void TextStyle_t_GetSelectionOffset_0055BF10(float* left, float* top, float* right, float* bottom);
void String_t_Dtor_005FDB40(String_t* self);

// Message box
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
void* FlexText_Ctor_00558600(neo_FlexText* self);
void FlexText_AddTextPart_005586D0(neo_FlexText* self, const wchar16* text);
void FlexText_AddKeyPart_00558670(neo_FlexText* self, CText* textSource, const char* key);
Vec2* FlexText_Measure_00558D90(neo_FlexText* self, Vec2* size);
void FlexText_Render_00558E80(neo_FlexText* self);
void MessageBox_Update_00549100();

// Disc check
void DrawWrongDisc_0054A720();
void DrawInsertDisc_0054A680();
void cDMAudio_SetFocusMute_007D5660(cDMAudio* self, int32_t mute, int32_t fully);
void cDMAudio_Service_004C5960(cDMAudio* self);
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);

// Movies
extern void* g_Movie_0079E708;                 // the Bink movie being played
extern const char* g_MovieDirectory_0075969C;
extern int32_t g_CurrentLevelMovie_00694A2C;   // a LevelMovie
extern char g_CurrentLevelName_00694A30[];
extern CSubtitleText g_SubtitleText_0075FCB0;
extern int32_t g_AppState_006EC990;

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern int32_t g_Language_007605DC;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
extern float g_ReferenceWidth_006D32AC;
extern float g_ReferenceHeight_006D332C;

// Timers: when each group ran last, in milliseconds
extern uint32_t g_LastTimer50_0075A964;
extern uint32_t g_LastTimer1000_0075A96C;
extern uint32_t g_LastTimer125_0075A970;
extern uint32_t g_LastTimer33_0075A974;
extern uint32_t g_LastTimer32_0075A978;
extern float g_FrameCounter_0075A97C;          // frames since the last full second
extern float g_FramesPerSecond_0075A980;
extern int32_t g_MenuFrames_00789450;          // stops at 30
extern uint32_t g_Blink_0075C75C;              // 0 or 1, changes every 125 ms
extern float g_Unknown_0075B798;
extern float g_Unknown_0075B79C;                       // added to the one above every 50 ms
extern int32_t g_0075C9E8;                     // set every 50 ms
extern int32_t g_Callback1Pending_0075B138;
extern int32_t g_Callback1Level_0075B13C;
extern int32_t g_Callback2Pending_0075B144;
extern int32_t g_Callback2Level_0075B148;
extern float g_Angle_0075B7C0;                 // 0 to 360, one more every 50 ms
extern int32_t g_WantFixedStep_0075B7CC;
extern int32_t g_FixedStepRequested_006ECE80;

// World light
extern float g_LightBoost_0075B7C4;            // added to the world light's colour
extern float g_AppliedLightBoost_0075B7C8;
extern int32_t g_WorldLightChanged_0075B77C;
extern bool g_LightningFlash_00796137;         // (?) switched by the weather update
extern float g_UnderCoverAmount_007960CC;
extern Vec4 g_WorldLightColour_00789550;
extern Light_t* g_WorldLight_00788BE8;
extern int32_t g_LightsChanged_00788BE0;

extern int32_t g_RepeatDelay_0075B590[kNumRepeatButtons];
extern int32_t g_RepeatTimer_0075B5A8[kNumRepeatButtons];

// Pages of the text window, see DrawTextWindow
extern int32_t g_TextWindowLinesAbove_00759C54;
extern int32_t g_TextPageStarts_00759C58[kMaxTextPages];
extern int32_t g_TextWindowStart_0075A428;       // first character shown
extern int32_t g_TextWindowNextLine_0075A42C;
extern int32_t g_TextWindowScroll_0075A430;            // a PageTurn
extern int32_t g_PageTurnStep_0075A434;
extern int32_t g_TextWindowAtEnd_0075A438;      // (?) also set while a page turn starts
extern float g_TextWindowOffsetY_0075A43C;
extern float g_TextWindowLineHeight_0075A440;
extern int32_t g_0075B708;                     // counts the 50 ms steps

extern int32_t g_CheatActive_0075B7DC;         // (?) copied to the player's flag and to the next one
extern uint8_t g_CheatFlag_0076BE50;

// Prompt screen
extern int32_t g_0075C8F8;                     // makes the next input check look at the two prompts
extern int32_t g_Prompt3Clicked_0075C8FC;
extern int32_t g_Prompt4Clicked_0075C900;
extern float g_MenuCursorX_0075C920;
extern float g_MenuCursorY_0075C924;
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;

// Message box
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxVisible_0075C94C;   // set on opening, cleared once drawn after closing
extern const wchar16* g_MessageBoxText_0075C95C;
extern const wchar16* g_MessageBoxTitle_0075C960;  // printed below the text, after a line feed
extern int32_t g_MessageBoxButtonCount_0075C964;
extern const wchar16* g_MessageBoxButtons_0075C968[kNumMessageBoxButtons];
extern int32_t g_MessageBoxSelected_0075C974;
extern bool g_MessageBoxOpaque_0075C97C;
extern const char* g_LineFeedKey_006A6030;
extern uint8_t vt_neo_Item_00663E14[];

// Disc check
extern int32_t g_0075A960;
extern void* g_LoadingTextures_00759524;
extern bool g_MoviePlaying_007064D4;
extern bool g_SkipDiscCheck_007064DC;          // (?)
extern bool g_DrawingDiscMessage_007064DD;     // keeps other overlays and effects from being drawn
extern uint8_t g_DiscCheckPending_0075CD2B;
extern int32_t g_DiscCheckState_0075CD48;      // a DiscCheckState
extern SectorFile* g_DiscCheckFile_0075CD10;
extern void* g_DiscCheckRead_0075CACC;
extern uint32_t g_DiscCheckBuffer_0075CBF0[8];
extern Camera_t* g_FrontendCamera_0075B6F0;
extern uint8_t g_Is2DActive_0079D264;
extern cDMAudio g_DMAudio_00696ED8;
extern uint8_t g_AudioPauseRequested_00696EF0; // cDMAudio::pauseRequested of the object above
extern CTextOverlay g_SystemOverlay_006C6BB8;  // controller, disc and save messages
extern int32_t g_SystemOverlayActive_006CCF50; // the isActive field of g_SystemOverlay
}

// @abi 0x00401040 st0()
// @abi 0x004B1840 eax()
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x004E1150 void()
// @abi 0x004E08D0 eax()
// @abi 0x004202E6 eax()
// @abi 0x004103A7 eax()
// @abi 0x0053ABA0 void(s0)
// @abi 0x0053BCC0 eax(s0,s1)
// @abi 0x004CFEB0 al(s0,s1)
// @abi 0x004CFEE0 al(s0,s1,s2,s3,s4)
// @abi 0x004CFED0 al(s0)
// @abi 0x0056B1A0 eax(ecx,s0,s1:b)
// @abi 0x00614160 al(s0)
// @abi 0x00606EE0 void()
// @abi 0x006094C0 void()
// @abi 0x006094F0 eax()
// @abi 0x00609600 void(s0,s1)
// @abi 0x006095E0 void()
// @abi 0x00609480 eax(s0,s1)
// @abi 0x006094B0 void()
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x00609AF0 void(s0,s1,s2)
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
// @abi 0x00608AD0 void()
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0060B610 void(s0)
// @abi 0x005B80D0 eax(ecx,s0)
// @abi 0x005B7720 void()
// @abi 0x005B7700 void()
// @abi 0x0057E390 void(ecx)
// @abi 0x0041D879 void(s0,s1)
// @abi 0x0053DF00 eax(s0)
// @abi 0x005CA510 eax(ecx,s0)
// @abi 0x005CA550 al(s0,s1)
// @abi 0x00605DD0 al(s0,s1)
// @abi 0x00605C90 al(s0,s1,s2)
// @abi 0x0053D6A0 void(s0,s1,s2,s3)
// @abi 0x005E4C00 void()
// @abi 0x005417E0 void()
// @abi 0x0053DDB0 void()
// @abi 0x005485B0 void()
// @abi 0x005E2350 void()
// @abi 0x0053D880 void()
// @abi 0x004B17C0 void()
// @abi 0x004B17F0 void()
// @abi 0x0053DEE0 eax()
// @abi 0x005639E0 void(s0,s1)
// @abi 0x00563A00 void(s0)
// @abi 0x0053F500 void()
// @abi 0x0053F530 void()
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x00543340 st0(s0,s1,s2,s3,s4,s5:b,s6:b)
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x0053EC90 eax(s0)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x0053E0D0 void(s0)
// @abi 0x00547E10 eax()
// @abi 0x00547050 eax()
// @abi 0x0055BF10 void(s0,s1,s2,s3)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00594D60 eax()
// @abi 0x00558600 eax(ecx)
// @abi 0x005586D0 void(ecx,s0)
// @abi 0x00558670 void(ecx,s0,s1)
// @abi 0x00558D90 eax(ecx,s0)
// @abi 0x00558E80 void(ecx)
// @abi 0x00549100 void()
// @abi 0x0054A720 void()
// @abi 0x0054A680 void()
// @abi 0x007D5660 void(ecx,s0,s1)
// @abi 0x004C5960 void(ecx)
// @abi 0x0058A0E0 void(ecx,s0)

static void CopyString(char* out, const char* text)
{
    do {
        *out++ = *text;
    } while (*text++);
}

static void AppendString(char* out, const char* text)
{
    while (*out) {
        out++;
    }
    CopyString(out, text);
}

// Plays one of the movies around a level, with its subtitles. False if a movie is already
// playing or the file does not exist.
// Bug of the original: for the stinger the subtitle name is never set (uninitialised memory).
// @fn 0x0041EF56 al(s0)
extern "C" bool PlayLevelMovie_0041EF56(int32_t movie)
{
    char name[256];
    char path[256];

    if (g_Movie_0079E708) {
        return false;
    }

    g_CurrentLevelMovie_00694A2C = movie;
    CopyString(path, g_MovieDirectory_0075969C);
    if (movie == MOVIE_INTRO || movie == MOVIE_OUTRO) {
        CopyString(name, g_CurrentLevelName_00694A30);
        AppendString(name, movie == MOVIE_INTRO ? "_i" : "_o");
        AppendString(path, name);
        AppendString(path, ".bik");
    } else if (movie == MOVIE_STINGER) {
        AppendString(path, "stinger_wide.bik");
    } else if (movie == MOVIE_FIRST_LEVEL) {
        CopyString(name, "A01_Escape_Asylum");
        AppendString(name, "_i");
        AppendString(path, name);
        AppendString(path, ".bik");
    }

    // Only to see whether the file is there.
    NormalizePathSlashes_0053ABA0(path);
    BufferedStream* stream = RawFile_Open_0053BCC0(path, 1);
    if (!stream) {
        return false;
    }
    CallThis<void>(VFUNC(stream, 0x18), stream);  // close

    CVideo_t_ResetTransforms_00606EE0();
    CSubtitleText_Load_0056B1A0(&g_SubtitleText_0075FCB0, name, false);
    Movie_Play_00614160(path);
    g_AppState_006EC990 = 12;
    return true;
}

// One triangle of the beam, black except for the given reds.
static void DrawBeamTriangle(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                             int32_t red1, int32_t red2, int32_t red3)
{
    CIm_t_DrawTriangle3D_00608F20(x1, y1, z1, x2, y2, z2, x3, y3, z3,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  red1, 0, 0, 255, red2, 0, 0, 255, red3, 0, 0, 255);
}

// Draws a thin red beam between two points: an upright quad and a flat one along the camera's
// right side, red at the start and black at the end, with a random brightness.
// @fn 0x0053D940 void(s0,s1)
extern "C" void DrawFlickeringBeam_0053D940(const Vec3* from, const Vec3* to)
{
    const float halfWidth = 0.02f;

    Frame_t* frame = (Frame_t*)g_Camera_00789488->frame;
    float rightX = frame->local.m[0][0];
    float rightZ = frame->local.m[0][2];

    int32_t red = 30;  // never kept: one of the three ranges always fits
    float random = RandomFloat_00401040();
    if (random <= 0.3f) {
        red = 20;
    } else if (random > 0.3f && random < 0.7f) {
        red = 23;
    } else if (random >= 0.7f) {
        red = 26;
    }

    float sideX = rightX * halfWidth;
    float sideZ = rightZ * halfWidth;

    PushBlendState_006094C0();
    PushSetRenderState_00609600(kState_AlphaBlend, 1);
    PushSetRenderState_00609600(kState_Fog, 0);
    PushSetRenderState_00609600(kState_CullMode, 1);
    PushSetRenderState_00609600(kState_DepthWrite, 0);
    PushSetRenderState_00609600(kState_DepthTest, 1);
    PushSetRenderState_00609600(kState_TextureAddress, 0);
    PushSetRenderState_00609600(kState_Unknown9, 0);
    SetBlendFunc_00609480(2, 2);
    SetRenderState_0060BFC0(kState_TextureAddress, 1);
    CIm_t_BeginTriangles3D_00609AF0(nullptr, nullptr, 0);

    // Upright
    DrawBeamTriangle(from->x, from->y - halfWidth, from->z,
                     to->x, to->y - halfWidth, to->z,
                     from->x, from->y + halfWidth, from->z, red, 0, red);
    DrawBeamTriangle(to->x, to->y + halfWidth, to->z,
                     from->x, from->y + halfWidth, from->z,
                     to->x, to->y - halfWidth, to->z, 0, red, 0);
    // Sideways
    DrawBeamTriangle(from->x - sideX, from->y, from->z - sideZ,
                     to->x - sideX, to->y, to->z - sideZ,
                     from->x + sideX, from->y, from->z + sideZ, red, 0, red);
    DrawBeamTriangle(to->x + sideX, to->y, to->z + sideZ,
                     from->x + sideX, from->y, from->z + sideZ,
                     to->x - sideX, to->y, to->z - sideZ, 0, red, 0);

    CIm_t_Flush3D_00608AD0();
    PopBlendState_006094F0();
    PopAllRenderStates_006095E0();
}

// Shows the legal text of the current language: fades it in, waits 4 seconds, fades it out.
// The original also keeps ecx and hands it to DrawLegalScreenFrame, which ignores it.
// @fn 0x0053FAA0 void()
extern "C" void ShowLegalScreen_0053FAA0()
{
    const char* language;
    switch (g_Language_007605DC) {
    case 1:  language = "ge"; break;
    case 2:  language = "fr"; break;
    case 3:  language = "it"; break;
    case 4:  language = "sp"; break;
    case 6:  language = "ru"; break;
    default: language = "en"; break;
    }
    char code[4] = {};
    strncpy(code, language, 3);

    char textureName[256];
    char path[256];
    _snprintf(textureName, sizeof(textureName), "legal_%s", code);
    _snprintf(path, sizeof(path), "global/pictures/%s.tex", textureName);
    TextureDictionary_t* dictionary = LoadTexDictionary_0053DF00(path);
    Texture_t* texture = TextureDictionary_t_FindTexture_005CA510(dictionary, textureName);

    CColourRamp_t_SetDefaultRamp_00605DD0("FE_startramps", 7);
    CColourRamp_t_SetRamp_00605C90(nullptr, 0, 0.0f);
    SetAlphaBlendDefault_006094B0();
    Begin2D_0060B610(0);
    SetRenderState_0060BFC0(kState_Unknown9, 0);
    SetRenderState_0060BFC0(kState_TextureAddress, 0);

    // Keep the picture's proportions: leave bars at the sides or above and below.
    float width = 1.0f;
    float height = 1.0f;
    float aspect = (float)((double)g_ScreenWidth_0079BF3C / g_ScreenHeight_0079BF40);
    if (!(aspect < 1.7777778f)) {
        aspect = 1.7777778f;
    }
    float referenceAspect = g_ReferenceWidth_006D32AC / g_ReferenceHeight_006D332C;
    aspect = aspect / referenceAspect;
    if (aspect > 1.0f) {
        width = 1.0f / aspect;
    } else {
        height = aspect;
    }

    int32_t alpha = 0;
    do {
        DrawLegalScreenFrame_0053D6A0(width, height, alpha, texture);
        alpha += 8;
    } while (alpha < 255);

    uint32_t start = Clock_t_GetElapsedMs_004B1840();
    while (Clock_t_GetElapsedMs_004B1840() - start < 4000) {
    }

    alpha = 255;
    do {
        DrawLegalScreenFrame_0053D6A0(width, height, alpha, texture);
        alpha -= 25;
    } while (alpha > 0);

    Begin2D_0060B610(1);
    TextureDictionary_t_Destroy_005CA550(dictionary, 0);
}

// One channel of the world light: the level's colour plus the boost, at most 1.
static float BoostChannel(float value, float boost)
{
    double sum = (double)value + boost;
    return sum < 1.0 ? (float)sum : 1.0f;
}

// Gives the world light the level's colour plus the current boost, when either has changed.
static void UpdateWorldLight()
{
    float savedBoost = 0.0f;
    if (Sub_0053DEE0()) {
        // Only half the boost for this update.
        savedBoost = g_LightBoost_0075B7C4;
        g_LightBoost_0075B7C4 = savedBoost * 0.5f;
    }

    float boost = g_LightBoost_0075B7C4;
    if (g_LightningFlash_00796137 && g_UnderCoverAmount_007960CC < 0.5f) {
        double flash = (double)boost + 0.4f;
        boost = flash > 1.0 ? 1.0f : (float)flash;
    }

    bool changed = g_AppliedLightBoost_0075B7C8 != boost;
    if ((g_WorldLightChanged_0075B77C || changed) && GetFrontendMode_004103A7() == 2) {
        g_WorldLightChanged_0075B77C = 0;
        float red = BoostChannel(g_WorldLightColour_00789550.x, boost);
        float green = BoostChannel(g_WorldLightColour_00789550.y, boost);
        float blue = BoostChannel(g_WorldLightColour_00789550.z, boost);
        float alpha = g_WorldLightColour_00789550.w;
        g_LightsChanged_00788BE0 = 1;
        g_AppliedLightBoost_0075B7C8 = boost;

        bool isBlack = (double)green + red + blue == 0.0;
        Light_t* light = g_WorldLight_00788BE8;
        light->colour[0] = red;
        light->colour[1] = green;
        light->colour[2] = blue;
        light->colour[3] = alpha;
        if (isBlack) {
            light->flags &= ~(uint32_t)kLight_AffectsAll;
        } else {
            light->flags |= kLight_AffectsAll;
        }
    }

    if (Sub_0053DEE0()) {
        g_LightBoost_0075B7C4 = savedBoost;
    }
}

// Moves the text window's page turn one step on; after three steps the new page is current.
static void UpdateTextPageTurn()
{
    float step = (float)(g_TextWindowLineHeight_0075A440 / 3.0);

    if (g_TextWindowScroll_0075A430 == PAGETURN_FORWARD) {
        if (g_TextWindowAtEnd_0075A438 != 0 && g_TextWindowOffsetY_0075A43C == 0.0f) {
            g_TextWindowScroll_0075A430 = PAGETURN_NONE;
            return;
        }
        g_TextWindowOffsetY_0075A43C -= step;
        g_PageTurnStep_0075A434++;
        if (g_PageTurnStep_0075A434 < kPageTurnSteps) {
            return;
        }
        g_TextWindowOffsetY_0075A43C = 0.0f;
        g_TextWindowScroll_0075A430 = PAGETURN_NONE;
        g_PageTurnStep_0075A434 = 0;
        g_TextWindowLinesAbove_00759C54++;
        if (g_TextWindowLinesAbove_00759C54 >= kMaxTextPages) {
            g_TextWindowLinesAbove_00759C54--;
        } else {
            g_TextPageStarts_00759C58[g_TextWindowLinesAbove_00759C54] = g_TextWindowNextLine_0075A42C;
            g_TextWindowStart_0075A428 = g_TextWindowNextLine_0075A42C;
        }
    } else if (g_TextWindowScroll_0075A430 == PAGETURN_BACK) {
        if (g_TextWindowLinesAbove_00759C54 == 0 && g_TextWindowOffsetY_0075A43C == 0.0f) {
            g_TextWindowScroll_0075A430 = PAGETURN_NONE;
            return;
        }
        g_TextWindowOffsetY_0075A43C += step;
        g_PageTurnStep_0075A434++;
        if (g_PageTurnStep_0075A434 < kPageTurnSteps) {
            return;
        }
        g_TextWindowOffsetY_0075A43C = 0.0f;
        g_TextWindowScroll_0075A430 = PAGETURN_NONE;
        g_PageTurnStep_0075A434 = 0;
        g_TextWindowLinesAbove_00759C54--;
        if (g_TextWindowLinesAbove_00759C54 < 0) {
            g_TextWindowLinesAbove_00759C54 = 0;
        }
        g_TextWindowStart_0075A428 = g_TextPageStarts_00759C58[g_TextWindowLinesAbove_00759C54];
    }
}

// Runs everything of the HUD and menus that happens at a fixed rate. time: now, in milliseconds.
// @fn 0x00541850 void(s0)
extern "C" void Frontend_UpdateTimers_00541850(uint32_t time)
{
    NullStub_004E1150();
    g_MenuFrames_00789450++;
    if (g_MenuFrames_00789450 >= 30) {
        g_MenuFrames_00789450 = 30;
    }
    g_FrameCounter_0075A97C += 1.0f;

    uint32_t since1000 = time - g_LastTimer1000_0075A96C;
    uint32_t since50 = time - g_LastTimer50_0075A964;
    uint32_t since125 = time - g_LastTimer125_0075A970;
    uint32_t since32 = time - g_LastTimer32_0075A978;
    uint32_t since33 = time - g_LastTimer33_0075A974;

    if (since1000 >= 1000) {
        g_LastTimer1000_0075A96C = Clock_t_GetElapsedMs_004B1840();
        g_FramesPerSecond_0075A980 = g_FrameCounter_0075A97C;
        g_FrameCounter_0075A97C = 0.0f;
        CDecals_t_Update_005E4C00();
        UpdateCountdownTimer_005417E0();
    }
    if ((double)since32 >= 1000.0f / 31.0f) {
        g_LastTimer32_0075A978 = Clock_t_GetElapsedMs_004B1840();
        TapeCounter_Advance_0053DDB0();
    }
    if ((double)since33 >= 1000.0f / 30.0f) {
        g_LastTimer33_0075A974 = Clock_t_GetElapsedMs_004B1840();
        TextScroll_Update_005485B0();
    }
    CGlass_t_Update_005E2350();
    if (since125 >= 125) {
        g_LastTimer125_0075A970 = Clock_t_GetElapsedMs_004B1840();
        g_Blink_0075C75C ^= 1;
    }

    if (since50 >= 50) {
        g_LastTimer50_0075A964 = Clock_t_GetElapsedMs_004B1840();
        g_Unknown_0075B798 += g_Unknown_0075B79C;
        g_0075C9E8 = 1;
        DebugLines_Update_0053D880();

        if (g_Callback1Pending_0075B138) {
            g_Callback1Level_0075B13C -= 20;
        }
        if (g_Callback2Pending_0075B144) {
            g_Callback2Level_0075B148 += 20;
        }

        g_Angle_0075B7C0 += 1.0f;
        if (g_Angle_0075B7C0 >= 360.0f) {
            g_Angle_0075B7C0 = 0.0f;
        }

        if (g_WantFixedStep_0075B7CC) {
            if (!g_FixedStepRequested_006ECE80) {
                Clock_t_EnableFixedStep_004B17C0();
            }
        } else if (g_FixedStepRequested_006ECE80) {
            Clock_t_DisableFixedStep_004B17F0();
        }

        UpdateWorldLight();

        for (int32_t i = 0; i < kNumRepeatButtons; i++) {
            if (g_RepeatDelay_0075B590[i] > 0) {
                g_RepeatTimer_0075B5A8[i]++;
            }
        }

        UpdateTextPageTurn();
        g_0075B708++;
    }

    if (g_Player_00789490) {
        if (g_CheatActive_0075B7DC) {
            g_Player_00789490->playerFlags |= kPlayerFlag_Cheat;
        } else {
            g_Player_00789490->playerFlags &= ~kPlayerFlag_Cheat;
        }
        g_CheatFlag_0076BE50 = g_CheatActive_0075B7DC != 0;
    }
}

// Is the cursor over the prompt's area at the lower right? The text decides the left edge.
static bool IsCursorOverPrompt(const wchar16* text, float scale, float width, float height, float cursorX, float cursorY)
{
    float x = (float)(0.926f - (double)GetTextWidth_00543F30(text, scale, 1, false));
    return x < cursorX && (double)x + width > cursorX && 0.86f < cursorY && (double)0.86f + height > cursorY;
}

// Draws a screen's title and below it a line with text2, prompt4 and prompt3, shrunk to fit,
// and notes which prompt was clicked.
// Bug of the original: the clickable width of prompt 4 is that of prompt 3. The clickable areas
// also do not follow where the prompts are printed.
// @fn 0x00548070 void(s0,s1,s2,s3)
extern "C" void DrawPromptScreen_00548070(const wchar16* title, const wchar16* text2, const wchar16* prompt3,
                                          const wchar16* prompt4)
{
    float scaleX = 0.8f;
    float scaleY = 0.8f;
    GetButtonInfoScale_005639E0(&scaleX, &scaleY);
    uint8_t colour[4];
    GetButtonInfoColour_00563A00(colour);
    SaveTextColour_0053F500();
    SetTextColour_0053F490(colour[0], colour[1], colour[2], colour[3]);

    float titleY = g_Language_007605DC == kLanguage_Spanish ? 0.905f : 0.86f;
    float titleX = (float)(0.5 - GetTextWidth_00543F30(title, scaleX, 2, false) * 0.5);
    PrintText_00544180(title, titleX, titleY, scaleX, scaleY, 0.0f, 1, true);

    g_0075C8F8 = 1;
    float promptWidth = GetTextWidth_00543F30(prompt3, scaleX, 1, false);
    float promptHeight = GetFontHeight_0053EC60(1, scaleY);
    float cursorX = g_MenuCursorX_0075C920;
    float cursorY = g_MenuCursorY_0075C924;
    bool clicked = g_InputEnabled_006B17C4 && (g_MouseButtons_0076BE6C & 1);

    g_Prompt3Clicked_0075C8FC = 0;
    if (Sub_00547E10() && IsCursorOverPrompt(prompt3, scaleX, promptWidth, promptHeight, cursorX, cursorY)) {
        SetTextColour_0053F490(255, 255, 255, 255);
        if (clicked) {
            g_Prompt3Clicked_0075C8FC = 1;
        }
    }

    SetTextColour_0053F490(200, 200, 200, 200);
    g_Prompt4Clicked_0075C900 = 0;
    if (Sub_00547E10() && IsCursorOverPrompt(prompt4, scaleX, promptWidth, promptHeight, cursorX, cursorY)) {
        SetTextColour_0053F490(255, 255, 255, 255);
        if (clicked) {
            g_Prompt4Clicked_0075C900 = 1;
        }
    }

    float lineScaleX = 0.9f;
    float lineScaleY = 0.9f;
    GetButtonInfoScale_005639E0(&lineScaleX, &lineScaleY);
    float width2 = GetTextWidth_00543F30(text2, lineScaleX, 2, false);
    float width4 = GetTextWidth_00543F30(prompt4, lineScaleX, 2, false);
    double width3 = GetTextWidth_00543F30(prompt3, lineScaleX, 2, false);

    const float gap = 0.05f;
    const float lineY = 0.88f;
    float total = (float)(width3 + ((double)width4 + width2) + 0.1f);
    float x;
    if (total > 1.0f) {
        float fitted = lineScaleX / total;
        lineScaleX = fitted * 0.95f;
        fitted = lineScaleY / total;
        lineScaleY = fitted * 0.95f;
        x = 0.05f;
    } else {
        x = (float)((1.0 - total) * 0.5);
    }

    PrintText_00544180(text2, x, lineY, lineScaleX, lineScaleY, 0.0f, 2, false);
    x = (float)((double)width2 + gap + x);
    PrintText_00544180(prompt4, x, lineY, lineScaleX, lineScaleY, 0.0f, 2, false);
    x = (float)((double)width4 + gap + x);
    PrintText_00544180(prompt3, x, lineY, lineScaleX, lineScaleY, 0.0f, 2, false);
    RestoreTextColour_0053F530();
}

// Covers the whole screen with black.
static void DrawBlackScreen(int32_t alpha)
{
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, alpha, nullptr, false, 0, 0);
}

// Moves the message box's selection, then draws the box: the text and up to three buttons below
// each other, the selected one black on a coloured bar. The mouse selects the button under it.
// @fn 0x00549EE0 void()
extern "C" void MessageBox_UpdateAndDraw_00549EE0()
{
    const float buttonScaleX = 0.9f;
    const float buttonScaleY = 1.05f;

    MessageBox_Update_00549100();
    if (!g_MessageBoxVisible_0075C94C || !g_MessageBoxOpen_0075C948) {
        return;
    }

    if (ExecutionTutorial_t_GetInstance_00594D60()->textStateSaved) {
        DrawBlackScreen(255);
    }

    neo_FlexText text;
    FlexText_Ctor_00558600(&text);
    text.boxWidth = 0.6f;
    text.boxHeight = 0.5f;
    text.horizontalAlign = 2;
    text.x = 0.2f;
    text.y = 0.2f;
    FlexText_AddTextPart_005586D0(&text, g_MessageBoxText_0075C95C);
    if (g_MessageBoxTitle_0075C960) {
        FlexText_AddKeyPart_00558670(&text, nullptr, g_LineFeedKey_006A6030);
        FlexText_AddTextPart_005586D0(&text, g_MessageBoxTitle_0075C960);
    }
    text.font = 1;
    Vec2 textSize;
    FlexText_Measure_00558D90(&text, &textSize);

    // Text and three button lines, centred on the screen
    float boxHeight = (float)(GetFontHeight_0053EC60(1, 0.9f) * 3.0 + ((double)textSize.y + 0.05f));
    float boxTop = (float)((1.0 - boxHeight) * 0.5 - 0.035f);
    text.y = boxTop;

    // The original also works out the widest line here, but never uses it.
    float buttonY[kNumMessageBoxButtons];  // unset for buttons without a text
    float buttonWidth[kNumMessageBoxButtons];
    for (int32_t i = 0; i < kNumMessageBoxButtons; i++) {
        if (g_MessageBoxButtons_0075C968[i]) {
            double boxBottom = (double)boxTop + boxHeight;
            int32_t linesLeft = kNumMessageBoxButtons - i;
            buttonY[i] = (float)(boxBottom - (double)GetFontHeight_0053EC60(1, 0.9f) * linesLeft);
            int32_t length = WideStrLen_0053EC90(g_MessageBoxButtons_0075C968[i]);
            buttonWidth[i] = MeasureText_00543340(g_MessageBoxButtons_0075C968[i], 0, length, buttonScaleX, 1, true, false);
        }
    }

    DrawBlackScreen(g_MessageBoxOpaque_0075C97C ? 255 : 217);
    uint8_t colour[4];
    GetButtonInfoColour_00563A00(colour);
    text.red = colour[0];
    text.green = colour[1];
    text.blue = colour[2];
    text.alpha = colour[3];
    FlexText_Render_00558E80(&text);

    // How far the selection bar reaches beyond the button's text
    float marginLeft, marginTop, marginRight, marginBottom;
    TextStyle_t_GetSelectionOffset_0055BF10(&marginLeft, &marginTop, &marginRight, &marginBottom);
    Vec2 cursor;
    cursor.x = g_InputState_0076BE7C.mouseX;
    cursor.y = g_InputState_0076BE7C.mouseY;
    CentredToScreen_0053E0D0(&cursor);

    for (int32_t i = 0; i < g_MessageBoxButtonCount_0075C964; i++) {
        float textX = (float)(0.5 - buttonWidth[i] * 0.5);
        float lineHeight = GetFontHeight_0053EC60(1, buttonScaleY);
        float barX = textX - marginLeft;

        if (Mouse_GetFlag400_00547050()) {
            double barY = (double)buttonY[i] - marginTop;
            if (barX < cursor.x && (double)barX + buttonWidth[i] + marginLeft + marginRight > cursor.x
                && (float)barY < cursor.y && barY + lineHeight + marginTop + marginBottom > cursor.y) {
                g_MessageBoxSelected_0075C974 = i;
            }
        }

        if (g_MessageBoxSelected_0075C974 == i) {
            float barHeight = (float)((double)lineHeight + marginTop + marginBottom);
            float barWidth = (float)((double)buttonWidth[i] + marginLeft + marginRight);
            CIm_t_DrawSprite_0042041B(barX, buttonY[i] - marginTop, barWidth, barHeight,
                                      colour[0], colour[1], colour[2], colour[3], nullptr, false, 0, 0);
            SetTextColour_0053F490(0, 0, 0, 255);
        } else {
            SetTextColour_0053F490(colour[0], colour[1], colour[2], colour[3]);
        }
        PrintText_00544180(g_MessageBoxButtons_0075C968[i], textX, buttonY[i], buttonScaleX, buttonScaleY, 0.0f, 1, true);
    }

    if (!g_MessageBoxOpen_0075C948) {
        g_MessageBoxVisible_0075C94C = 0;
    }

    // The text item's destructor
    text.vtable = (void**)vt_neo_Item_00663E14;
    String_t_Dtor_005FDB40((String_t*)&text.pictureName);
    String_t_Dtor_005FDB40((String_t*)&text.textKey);
    String_t_Dtor_005FDB40((String_t*)&text.name);
}

// Starts or continues reading a small file from the disc, to see whether the disc can be read.
// True while the check is not finished.
static bool PollDiscCheck()
{
    if (!g_DiscCheckPending_0075CD2B) {
        return false;
    }

    if (g_DiscCheckState_0075CD48 == DISCCHECK_IDLE) {
        g_DiscCheckFile_0075CD10 = (SectorFile*)Mem_Alloc_00580ED0(4);
        if (SectorFile_Open_004CFEB0("Audio/Wii/RSToronto.txt", g_DiscCheckFile_0075CD10)) {
            g_DiscCheckState_0075CD48 = DISCCHECK_OPENED;
        } else {
            Mem_Free_00580EF0(g_DiscCheckFile_0075CD10);
            g_DiscCheckPending_0075CD2B = 1;
        }
    }
    if (g_DiscCheckState_0075CD48 == DISCCHECK_OPENED) {
        g_DiscCheckRead_0075CACC = g_DiscCheckBuffer_0075CBF0;
        for (int32_t i = 0; i < 8; i++) {
            g_DiscCheckBuffer_0075CBF0[i] = 0;
        }
        SectorFile_ReadAsync_004CFEE0(g_DiscCheckFile_0075CD10, g_DiscCheckBuffer_0075CBF0, 32, 0, nullptr);
        g_DiscCheckState_0075CD48 = DISCCHECK_READING;
    }
    if (g_DiscCheckState_0075CD48 != DISCCHECK_READING) {
        return true;
    }

    if (ReturnZero_004E08D0() != 0) {  // the read's status on the Wii
        g_DiscCheckPending_0075CD2B = 1;
        return true;
    }
    g_DiscCheckState_0075CD48 = DISCCHECK_IDLE;
    SectorFile_Close_004CFED0(g_DiscCheckFile_0075CD10);
    Mem_Free_00580EF0(g_DiscCheckFile_0075CD10);
    g_DiscCheckPending_0075CD2B = 0;
    return false;
}

// Left from the Wii: while the disc is missing, wrong or unreadable, shows a message and waits.
// On the PC the drive state is always 1 (fine), so only a pending check or `showAlways` draws
// the (then empty) screen. Returns true if the screen was drawn.
// @fn 0x0054A770 al(s0:b)
extern "C" bool CheckDiscStatus_0054A770(bool showAlways)
{
    if (g_SkipDiscCheck_007064DC) {
        return false;
    }

    bool muteAudio = !g_0075A960 && !g_LoadingTextures_00759524 && !g_MoviePlaying_007064D4;
    if (showAlways) {
        g_DiscCheckPending_0075CD2B = 1;
    }

    // DVD drive states: 4 and 6 ask for the disc, 11 says it is the wrong one
    int32_t driveState = AlwaysTrue_004202E6();
    bool driveError = driveState == 4 || driveState == 6 || driveState == 11;
    bool shown = false;
    do {
        if (driveError) {
            g_DiscCheckPending_0075CD2B = 1;
        } else if (!PollDiscCheck() && !showAlways) {
            break;
        }

        Camera_t* camera = g_FrontendCamera_0075B6F0;
        if (!camera) {
            return false;
        }
        Matrix identity = {};
        identity.m[3][3] = 1.0f;
        Matrix_SetIdentity_0057E390(&identity);
        SetWorldMatrix_0041D879(&identity, 0);

        g_DrawingDiscMessage_007064DD = true;
        if (Camera_t_BeginScene_005B80D0(camera, 1)) {
            bool was2D = g_Is2DActive_0079D264 != 0;
            if (!was2D) {
                Begin2D_0060B610(0);
            }
            if (driveState == 4 || driveState == 6) {
                DrawInsertDisc_0054A680();
            } else if (driveState == 11) {
                DrawWrongDisc_0054A720();
            }
            if (!was2D) {
                Begin2D_0060B610(1);
            }
        }
        ClearCurrentCamera_005B7720();
        Camera_t_EndScene_005B7700();
        g_DrawingDiscMessage_007064DD = false;

        if (muteAudio) {
            if (!shown) {
                g_AudioPauseRequested_00696EF0 = 1;
                cDMAudio_SetFocusMute_007D5660(&g_DMAudio_00696ED8, 1, 1);
            }
            cDMAudio_Service_004C5960(&g_DMAudio_00696ED8);
        }
        shown = true;
    } while (driveError || g_DiscCheckPending_0075CD2B == 1);

    if (!shown) {
        return false;
    }
    if (muteAudio) {
        g_AudioPauseRequested_00696EF0 = 0;
        cDMAudio_SetFocusMute_007D5660(&g_DMAudio_00696ED8, 0, 0);
    }
    g_SystemOverlayActive_006CCF50 = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_SystemOverlay_006C6BB8, 0);
    return true;
}
