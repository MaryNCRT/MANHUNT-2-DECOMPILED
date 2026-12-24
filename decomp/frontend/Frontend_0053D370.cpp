// Frontend drawing: layered menu backgrounds with their insets and random overlay, the mouse
// cursor, the message box and the full-screen messages (level failed, resolution, save error).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/EyeLayerInset.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/LayeredBackground.h"
#include "mh2/classes/LayeredBackgroundManager_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/RandomOverlay.h"
#include "mh2/classes/ScreenInfo_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TexAnimator.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/TvGlitch_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/neo_ControllerPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_Picture.h"
#include "mh2/classes/neo_SingleListBox.h"

typedef uint16_t wchar16;

// One of the three layers of a LayeredBackground, from +0x80.
struct BackgroundLayer {
    String_t textureName;
    Vec4 restPosition;  // z is the distance from the camera
    Vec4 position;      // drifts around restPosition
    Vec2 size;
    Vec2 driftRange;
    float driftSpeed;
    float time;  // grows by 0.02 each frame
    void* texture;
};
MH2_SIZE(BackgroundLayer, 0x44);

// One of the five sprites of a RandomOverlay.
struct OverlaySprite {
    void* texture;
    float x;
    float y;
    float size;
    float exposureLeft;  // a visible sprite is replaced when this runs out
    float timeLeft;      // a hidden one when this does
    uint8_t visible;
    uint8_t unk_19[0x3];
};
MH2_SIZE(OverlaySprite, 0x1C);

// One frame of a BackgroundAnim_t.
struct BackgroundFrame {
    String_t textureName;
    float duration;
};
MH2_SIZE(BackgroundFrame, 0xC);

extern "C" {
float RandomFloat_00401040();
int32_t RandomRangeInt_0053D300(int32_t min, int32_t max);
float GetFrameDelta_004892F0();
void* Mem_Alloc_00580ED0(uint32_t size);
void _invalid_parameter_noinfo_00618954();
void NullStub_004E1150();

void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
char* String_t_Find_005FDBB0(String_t* self, const char* what);
void String_t_Dtor_005FDB40(String_t* self);

wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
wchar16* CText_Find_0056B530(CText* self, const char* key, int32_t* outDuration);
int32_t CText_CopyText_0056B6A0(CText* self, const char* key, wchar16* out);
void GetLevelNameText_00547490(int32_t level, wchar16** outNumber, wchar16** outName);
int32_t WideStrLen_0056B080(const wchar16* text);
const wchar16* WideStrStr_0056B0F0(const wchar16* text, const wchar16* wanted);
void WideStrNCpyPad_0056B160(wchar16* out, const wchar16* text, int32_t count);
void WideStrNCat_0056B560(wchar16* out, const wchar16* text, int32_t count);
void WideToChar_0053ED10(char* out, const wchar16* text);

int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
void CTextOverlay_Update_0058A3D0(CTextOverlay* self, int32_t timeStepMs, int32_t playSound);
void CTextOverlay_Render_0058ACB0(CTextOverlay* self);

bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, String_t* string);
void CIniFileHandler_ReadCStringInt_0053B830(CIniFileHandler* self, char* text, int32_t* value);

// Renderer
void* GetD3DDevice_00404010();
Texture_t* CVideo_t_GetCurrentBackBuffer_00606C90();
bool Texture_t_SetRenderTarget_005CA650(Texture_t* self);
void CVideo_t_EndFrame_00607030();
bool CVideo_t_SetPendingMode_00606DD0(int32_t width, int32_t height, int32_t refreshRate, int32_t multisample);
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t a1);
void Camera_t_EndScene_005B7700();
void ClearCurrentCamera_005B7720();
void Matrix_SetIdentity_0057E390(Matrix* self);
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
void SetRenderState_0060BFC0(int32_t state, int32_t value);
void PushSetRenderState_00609600(word_t state, word_t value);
word_t PopRenderState_006095B0();
void ScreenInfo_t_SetTarget_005678B0(ScreenInfo_t* self, void* target);
void Begin2D_0060B610(int32_t action);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void CIm_t_DrawBillboard_00609B00(const Vec4* position, const Vec2* size, int32_t red, int32_t green, int32_t blue,
                                  int32_t alpha, float u0, float v0, float u1, float v1, void* texture, Camera_t* camera);
void DrawFullScreenRect_00549FC0(int32_t red, int32_t green, int32_t blue, int32_t alpha);

// Text drawing and HUD
void CentredToScreen_0053E0D0(Vec2* point);
void SetTextColour_0053F490(int32_t red, int32_t green, int32_t blue, int32_t alpha);
float CentreText8X_0054A020(const char* text, float scale, int32_t font);
float GetFontHeight_0053EC60(word_t font, float scale);
void PrintfText_005492A0(float x, float y, float scaleX, float scaleY, int32_t font, const char* format, ...);
void DrawPromptScreenArgs_005484D0(const wchar16* unused, const wchar16* text2, const wchar16* text3, const wchar16* text4);
void SetCrosshairVisible_0053E040(int32_t visible, bool a2);
int32_t GetFrontendMode_004103A7();
void SetFrontendMode_0053DEC0(word_t mode);
void Hud_DrawAll_00545270(Camera_t* camera, int32_t offscreen);
bool Sub_0053F360();
void Sub_00589710(Camera_t* camera);

// Sound
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
void cDMAudio_StopAllMusic_004C5890();
void cDMAudio_SetFocusMute_007D5660(cDMAudio* self, int32_t mute, int32_t fully);
void cDMAudio_Service_004C5960(cDMAudio* self);

// Menus
void SetMenuState_005476B0(int32_t state);
int32_t Menu_Up_00548CE0();
int32_t Menu_Down_00548D60();
int32_t Menu_Accept_00548DE0();
int32_t Menu_Back_00548F30();
void MessageBox_Open2_00547780(const wchar16* text, const wchar16* title, const wchar16* button1, const wchar16* button2,
                               int32_t selected, int32_t confirmButton, bool a7);
void MessageBox_UpdateAndDraw_00549EE0();
int32_t MessageBox_GetResult_005478B0();
int32_t SetMessageScreen_00549490(int32_t screen);
int32_t GetHighestPlayableLevel_00547590();
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void* MenuManager_t_FindTexture_005626C0(String_t* name);
neo_Page* MenuManager_t_FindPage_005624B0(MenuManager_t* self, const String_t* name);
neo_Page* Page_Ctor_00563A10(neo_Page* self);
neo_Item* Page_FindItem_00564040(neo_Page* self, const String_t* name);
void Page_AlignItem_005644C0(neo_Page* self, neo_Item* item);
void Page_AddItem_005646F0(neo_Page* self, neo_Item* item);
void Page_SelectFirstItem_00563FD0(neo_Page* self);
neo_Item* Item_Ctor_0055C040(neo_Item* self);
void SingleListBox_SelectMode_0055F5F0(neo_SingleListBox* self, int32_t height, int32_t width, int32_t refreshRate);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
LayeredBackgroundManager_t* LayeredBackgroundManager_t_GetInstance_00551390();
LayeredBackground* LayeredBackgroundManager_t_Find_00550E10(LayeredBackgroundManager_t* self, String_t* name);
void LayeredPage_InitTransitions_00553050();
RandomOverlay* RandomOverlay_Ctor_00553930(RandomOverlay* self);
void RandomOverlay_LoadSettings_005536B0(RandomOverlay* self);
void TexAnimator_SetEnabled_00554FD0(TexAnimator* self, uint8_t enabled);
void TexAnimator_SetRangeY_0054FE80(TexAnimator* self, float top, float bottom);

// The message screens
void DrawStatusLine1_00549360();
void DrawStatusLine2_00549400();
bool IsMessageScreenDialog_00549D30();
void DrawLevelComplete_0054AB40();
void DrawNoMemoryCard_0054B3B0();
void UpdateNewGameScreen_0054A5F0();
void DrawSaveNameInput_0054B4C0();
void DrawCheckingCard_0054B5B0();
void DrawSaving_0054B600();
void DrawLoading_0054B660();
void DrawReadingCard_0054B6B0();
void DrawConfirmFormat_0054B700();
void DrawFormatting_0054B750();
void DrawFormatSucceeded_0054B7A0();
void DrawNoGameDirectory_0054B7F0();
void DrawOverwritePrompt_0054B840();
void DrawNoSaves_0054B430();
void DrawCreatingSave_00549EF0();
void DrawNandMessage3_0054B8D0();
void DrawNoSpace_0054B920();
void DrawDeleting_0054B960();
void DrawDeleteSucceeded_0054B9C0();
void DrawSaveSucceeded_0054BA20();
void DrawLoadSucceeded_0054BA80();
void DrawControllerUnplugged1_0054A3B0();
void DrawControllerUnplugged2_0054A400();
void DrawHeadsetMessage_0054A450();
void DrawInsertDisc_0054A680();
void DrawNoDisc_0054A6D0();
void DrawWrongDisc_0054A720();
void DrawDiscError_0054AA90();
void DrawAutosaveNotice_0054BAE0();
void DrawAutosavePrompt_0054BB30();
void DrawNoAutosavePrompt_0054BBC0();
void DrawMessageXdiffi_0054BC50();
void DrawMessageDashboard_0054BCA0();
void UpdateQuitGameScreen_0054A0C0();

extern CText g_GlobalText_0075FC9C;
extern CTextOverlay g_SystemOverlay_006C6BB8;  // controller, disc and save messages
extern cDMAudio g_DMAudio_00696ED8;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern ScreenInfo_t g_ScreenInfo_0075A928;
extern InputState_t g_InputState_0076BE7C;
extern Settings_t g_Settings_007604C8;
extern GameApp* g_GameApp_0079E700;
extern float g_FrameTime_006ECE68;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_AppState_006EC990;
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
extern float g_ReferenceWidth_006D32AC;
extern float g_ReferenceHeight_006D332C;
extern float g_AspectScale_0075A944;
extern void* g_CursorTexture_0075BF0C;
extern int32_t g_HideFrontend_0075B62C;  // nonzero: nothing of the frontend is drawn (?)
extern uint8_t g_Is2DActive_0079D264;
extern uint8_t g_0079D0E4;               // set while a random overlay sprite is drawn
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_MouseButtons_0076BE6C;
extern String_t g_ControllerTextureName_0075EF4C;

// Scrolling text, see TextScroll_Update.
extern int32_t g_ScrollCounter_0075C2E8;
extern int32_t g_ScrollLineCount_0075C2EC;
extern int32_t g_ScrollPage_0075C2F0;
extern int32_t g_ScrollLastPage_0075C2F4;
extern float g_Scroll_0075C2F8;
extern float g_Scroll_0075C2FC;
extern float g_Scroll_0075C300;
extern float g_ScrollLineHeight_0075C304;
extern float g_ScrollY_0075C308;
extern float g_ScrollEndY_0075C30C;
extern float g_ScrollSpeed_0075C310;

extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxAnswered_0075C950;
extern int32_t g_MessageBoxJustOpened_0075C954;  // set by the functions that open the box (?)
extern int32_t g_MessageBoxBackEnabled_0075C958;
extern int32_t g_MessageBoxButtonCount_0075C964;
extern int32_t g_MessageBoxSelected_0075C974;
extern int32_t g_MessageBoxConfirmButton_0075C978;  // choosing this one gives result 1
extern bool g_0075CA04;
extern int32_t g_MessageBoxResult_0075CAC8;         // -1 none yet, 1 confirmed, 0 another button
extern char g_TextBuffer_0075CC50[];
extern int32_t g_MessageBoxShown_0075CD20;
extern int32_t g_HideMouseCursor_0075CD24;
extern wchar16 g_EmptyText_0075CD28[];
extern int32_t g_MessageScreen_0075CD2C;
extern int32_t g_MenuFrames_00789450;

// The resolution to return to when the new one is not confirmed.
extern bool g_ResolutionTimerStarted_0075CD2A;
extern uint32_t g_OldScreenHeight_0075CD38;
extern uint32_t g_OldScreenWidth_0075CD3C;
extern int32_t g_OldRefreshRate_0075CD40;
extern float g_ResolutionChangeTime_0075CD44;  // seconds

extern uint8_t vt_LayeredBackground_00664524[];
extern uint8_t vt_LayeredPage_00664674[];
}

// @abi 0x00401040 st0()
// @abi 0x0053D300 eax(s0,s1)
// @abi 0x004892F0 st0()
// @abi 0x00580ED0 eax(s0)
// @abi 0x00618954 void()
// @abi 0x004E1150 void()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDBB0 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056B530 eax(ecx,s0,s1)
// @abi 0x0056B6A0 eax(ecx,s0,s1)
// @abi 0x00547490 void(s0,s1,s2)
// @abi 0x0056B080 eax(s0)
// @abi 0x0056B0F0 eax(s0,s1)
// @abi 0x0056B160 void(s0,s1,s2)
// @abi 0x0056B560 void(s0,s1,s2)
// @abi 0x0053ED10 void(s0,s1)
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
// @abi 0x0058A3D0 void(ecx,s0,s1)
// @abi 0x0058ACB0 void(ecx)
// @abi 0x0053B190 al(ecx,s0)
// @abi 0x0053BF40 void(ecx,s0)
// @abi 0x0053B8F0 void(ecx,s0)
// @abi 0x0053B830 void(ecx,s0,s1)
// @abi 0x00404010 eax()
// @abi 0x00606C90 eax()
// @abi 0x005CA650 al(ecx)
// @abi 0x00607030 void()
// @abi 0x00606DD0 al(s0,s1,s2,s3)
// @abi 0x005B80D0 eax(ecx,s0)
// @abi 0x005B7700 void()
// @abi 0x005B7720 void()
// @abi 0x0057E390 void(ecx)
// @abi 0x0041D879 void(s0,s1)
// @abi 0x0060BFC0 void(s0,s1)
// @abi 0x00609600 void(s0,s1)
// @abi 0x006095B0 eax()
// @abi 0x005678B0 void(ecx,s0)
// @abi 0x0060B610 void(s0)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x00609B00 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11)
// @abi 0x00549FC0 void(s0,s1,s2,s3)
// @abi 0x0053E0D0 void(s0)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x0054A020 st0(s0,s1,s2)
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x005492A0 void(s0,s1,s2,s3,s4,s5)
// @abi 0x005484D0 void(s0,s1,s2,s3)
// @abi 0x0053E040 void(s0,s1:b)
// @abi 0x004103A7 eax()
// @abi 0x0053DEC0 void(s0)
// @abi 0x00545270 void(s0,s1)
// @abi 0x0053F360 al()
// @abi 0x00589710 void(s0)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x004C5890 void()
// @abi 0x007D5660 void(ecx,s0,s1)
// @abi 0x004C5960 void(ecx)
// @abi 0x005476B0 void(s0)
// @abi 0x00548CE0 eax()
// @abi 0x00548D60 eax()
// @abi 0x00548DE0 eax()
// @abi 0x00548F30 eax()
// @abi 0x00547780 void(s0,s1,s2,s3,s4,s5,s6:b)
// @abi 0x00549EE0 void()
// @abi 0x005478B0 eax()
// @abi 0x00549490 eax(s0)
// @abi 0x00547590 eax()
// @abi 0x00562DF0 eax()
// @abi 0x005626C0 eax(s0)
// @abi 0x005624B0 eax(ecx,s0)
// @abi 0x00563A10 eax(ecx)
// @abi 0x00564040 eax(ecx,s0)
// @abi 0x005644C0 void(ecx,s0)
// @abi 0x005646F0 void(ecx,s0)
// @abi 0x00563FD0 void(ecx)
// @abi 0x0055C040 eax(ecx)
// @abi 0x0055F5F0 void(ecx,s0,s1,s2)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x00551390 eax()
// @abi 0x00550E10 eax(ecx,s0)
// @abi 0x00553050 void()
// @abi 0x00553930 eax(ecx)
// @abi 0x005536B0 void(ecx)
// @abi 0x00554FD0 void(ecx,s0:b)
// @abi 0x0054FE80 void(ecx,s0,s1)
// @abi 0x0054AB40 void()

// The class headers show a string object as its first field, the text pointer.
static inline String_t* AsString(char** text)
{
    return (String_t*)text;
}

static inline float RandomRange(float min, float max)
{
    double random = RandomFloat_00401040();
    return (float)(random * ((double)max - min) + min);
}

// Seconds since the last frame, never zero.
static inline float GetFrameSeconds()
{
    float seconds = g_FrameTime_006ECE68;
    if (!(seconds > 0.0f)) {
        seconds = 0.0001f;
    }
    return seconds;
}

// Finds the picture's texture by its name, unless it has none or is already cached.
static inline void ResolvePictureTexture(neo_Picture* picture)
{
    String_t* name = AsString(&picture->pictureName);
    if (!String_t_Equals_005FDA80(name, "") && !picture->texture) {
        MenuManager_t_GetInstance_00562DF0();
        picture->texture = MenuManager_t_FindTexture_005626C0(name);
    }
}

// Draws a picture on a background layer. The picture's place and size are fractions of the area
// the camera sees at the layer's distance, whose centre is layerPosition.
static inline void DrawPictureOnLayer(neo_Picture* picture, const Vec4* layerPosition, const Vec2* uvTopLeft,
                                      const Vec2* uvBottomRight, const Vec2* viewWindow, const BackgroundLayer* layer, float scale)
{
    float distance = layer->restPosition.z;
    Vec2 size;
    size.x = (float)((double)picture->pictureWidth * viewWindow->x * distance * 2.0);
    size.y = (float)((double)picture->pictureHeight * viewWindow->y * distance * 2.0);
    size.x = scale * size.x;
    size.y = scale * size.y;

    Vec4 position = *layerPosition;
    position.x = (float)((position.x - (double)picture->pictureX * 2.0 * viewWindow->x * distance) + size.x * 0.5);
    position.y = (float)((position.y - (double)picture->pictureY * 2.0 * viewWindow->y * distance) + size.y * 0.5);

    PushSetRenderState_00609600(2, 1);
    CIm_t_DrawBillboard_00609B00(&position, &size, 255, 255, 255, 255, uvTopLeft->x, uvTopLeft->y, uvBottomRight->x,
                                 uvBottomRight->y, picture->texture, g_FrontendCamera_0075B6F0);
    PopRenderState_006095B0();
}

// Shows one of the four frames stacked in the eye picture, changing it every 1 to 5 seconds.
// Only the first layer has the eye.
// @fn 0x0053D370 void(ecx,s0,s1:4,s5,s6,s7)
extern "C" void EyeLayerInset_Draw_0053D370(EyeLayerInset* self, int32_t layerIndex, Vec4 layerPosition, const Vec2* viewWindow,
                                            const BackgroundLayer* layer, float scale)
{
    neo_Picture* picture = (neo_Picture*)self->picture;
    if (!picture || layerIndex != 0) {
        return;
    }

    self->timer = self->timer + GetFrameSeconds();
    if (self->interval < self->timer) {
        self->timer = 0.0f;
        self->interval = (float)(RandomFloat_00401040() * 4.0 + 1.0);
        int32_t frame = RandomRangeInt_0053D300(0, 3);
        self->frame = frame;
        self->v0 = (float)((uint32_t)frame * 0.25);
        self->v1 = (float)((uint32_t)(frame + 1) * 0.25);
    }

    ResolvePictureTexture(picture);
    DrawPictureOnLayer(picture, &layerPosition, (const Vec2*)&self->u0, (const Vec2*)&self->u1, viewWindow, layer, scale);
}

// Draws one frame of the legal screen's fade: the picture centred on a black back buffer.
// @fn 0x0053D6A0 void(s0,s1,s2,s3)
extern "C" void DrawLegalScreenFrame_0053D6A0(float width, float height, int32_t alpha, void* texture)
{
    enum { D3DDEV_GET_BACK_BUFFER = 0x48, D3DDEV_SET_RENDER_TARGET = 0x94, D3DDEV_BEGIN_SCENE = 0xA4, D3DDEV_CLEAR = 0xAC };

    if (g_Settings_007604C8.antialiasing <= 0 && !AT(uint8_t, &g_Settings_007604C8, 0x30)) {
        Texture_t_SetRenderTarget_005CA650(CVideo_t_GetCurrentBackBuffer_00606C90());
    } else {
        void* surface;
        void* device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, D3DDEV_GET_BACK_BUFFER), device, 0, 0, 0, &surface);
        device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, D3DDEV_SET_RENDER_TARGET), device, 0, surface);
        CallStd<int32_t>(VFUNC(surface, 0x08), surface);  // Release
    }

    void* device = GetD3DDevice_00404010();
    // target, depth and stencil; colour 0, depth 1, stencil 0
    CallStd<int32_t>(VFUNC(device, D3DDEV_CLEAR), device, 0, (void*)nullptr, 7, 0, 1.0f, 0);
    device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, D3DDEV_BEGIN_SCENE), device);

    if (Camera_t_BeginScene_005B80D0(g_FrontendCamera_0075B6F0, 1)) {
        float y = (float)(0.5 - height * 0.5);
        float x = (float)(0.5 - width * 0.5);
        CIm_t_DrawSprite_0042041B(x, y, width, height, 255, 255, 255, alpha, texture, false, 0, 0);
        ClearCurrentCamera_005B7720();
    }
    CVideo_t_EndFrame_00607030();
}

// Corrects a rectangle for the screen's shape. With keepReference it is fitted to the reference
// aspect (up to 16:9) and stays centred, vertically only on request; without it, the longer
// screen side is made to count as much as the shorter one.
// @fn 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
extern "C" void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically)
{
    if (!keepReference) {
        float ratio = (float)((double)g_ScreenHeight_0079BF40 / g_ScreenWidth_0079BF3C);
        if (ratio < 1.0f) {
            *width = ratio * *width;
        } else {
            *height = *height / ratio;
        }
        return;
    }

    float aspect = (float)((double)g_ScreenWidth_0079BF3C / g_ScreenHeight_0079BF40);
    if (!(aspect < 1.7777778f)) {
        aspect = 1.7777778f;
    }
    float referenceAspect = g_ReferenceWidth_006D32AC / g_ReferenceHeight_006D332C;
    float ratio = aspect / referenceAspect;

    if (ratio > 1.0f) {
        float oldWidth = *width;
        float newWidth = *width / ratio;
        *width = newWidth;
        *x = (float)((oldWidth * 0.5 + *x) - newWidth * 0.5);
    } else {
        float oldHeight = *height;
        float newHeight = ratio * *height;
        *height = newHeight;
        if (centreVertically) {
            *y = (float)((oldHeight * 0.5 + *y) - newHeight * 0.5);
        }
    }
}

// @fn 0x00543240 void()
extern "C" void DrawMouseCursor_00543240()
{
    Vec2 position = {g_InputState_0076BE7C.mouseX, g_InputState_0076BE7C.mouseY};
    CentredToScreen_0053E0D0(&position);

    if (position.x > 0.99f) {
        position.x = 0.99f;
    } else if (position.x < 0.0f) {
        position.x = 0.0f;
    }
    if (position.y > 0.99f) {
        position.y = 0.99f;
    } else if (position.y < 0.0f) {
        position.y = 0.0f;
    }

    float width = (float)((double)g_AspectScale_0075A944 * 0.05f);
    CIm_t_DrawSprite_0042041B(position.x, position.y, width, 0.05f, 200, 210, 175, 200, g_CursorTexture_0075BF0C, false, 0, 0);
}

// Draws the HUD and menus. With offscreen set, the caller has already begun the scene on its own
// target and ends it itself.
// @fn 0x00545B30 void(s0,s1)
extern "C" void Frontend_RenderFrame_00545B30(Camera_t* camera, int32_t offscreen)
{
    Matrix world = {};
    world.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&world);
    SetWorldMatrix_0041D879(&world, 0);

    if (offscreen) {
        SetFrontendMode_0053DEC0(2);
    } else if (GetFrontendMode_004103A7() != 1) {
        SetFrontendMode_0053DEC0(0);
    }

    ScreenInfo_t_SetTarget_005678B0(&g_ScreenInfo_0075A928, camera);
    if (g_HideFrontend_0075B62C) {
        return;
    }
    if (!offscreen) {
        Camera_t_BeginScene_005B80D0(camera, 1);
    }
    SetRenderState_0060BFC0(1, 0);
    Hud_DrawAll_00545270(camera, offscreen);
    if (!offscreen) {
        ClearCurrentCamera_005B7720();
        if (Sub_0053F360()) {
            Sub_00589710(g_FrontendCamera_0075B6F0);
        }
    }
}

// Moves a scrolling text up one step (probably the credits (?)). When its last line has left the
// screen the next page starts; after the last page the music stops and menu state 7 begins.
// @fn 0x005485B0 void()
extern "C" void TextScroll_Update_005485B0()
{
    int32_t lastPage = g_ScrollLastPage_0075C2F4;
    float endY;
    if (lastPage) {
        endY = -1.3f;
    } else {
        double lineHeight = g_ScrollLineHeight_0075C304;
        endY = -(float)(g_ScrollLineCount_0075C2EC * lineHeight + lineHeight);
    }
    g_ScrollEndY_0075C30C = endY;
    g_ScrollEndY_0075C30C = g_ScrollSpeed_0075C310 + g_ScrollEndY_0075C30C;
    g_ScrollY_0075C308 = g_ScrollY_0075C308 - g_ScrollSpeed_0075C310;
    if (!(g_ScrollEndY_0075C30C > g_ScrollY_0075C308)) {
        return;
    }

    g_ScrollY_0075C308 = 0.0f;
    g_ScrollCounter_0075C2E8 = 0;
    g_ScrollLineCount_0075C2EC = 0;
    if (!lastPage) {
        g_ScrollPage_0075C2F0++;
        return;
    }

    cDMAudio_StopAllMusic_004C5890();
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x10), g_GameApp_0079E700->platform);
    NullStub_004E1150();
    NullStub_004E1150();
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x0C), g_GameApp_0079E700->platform);
    SetMenuState_005476B0(7);

    // Back to the start for the next time.
    g_Scroll_0075C2F8 = 0.05f;
    g_ScrollPage_0075C2F0 = 0;
    g_ScrollLastPage_0075C2F4 = 0;
    g_Scroll_0075C2FC = 1.0f;
    g_ScrollCounter_0075C2E8 = 0;
    g_Scroll_0075C300 = 1.0f;
    g_ScrollLineCount_0075C2EC = 0;
    g_ScrollLineHeight_0075C304 = 0.06f;
    g_ScrollY_0075C308 = 1.0f;
    g_ScrollSpeed_0075C310 = 0.002f;
}

// Moves the message box's selection and notes when a button was chosen.
// @fn 0x00549100 void()
extern "C" void MessageBox_Update_00549100()
{
    if (!g_MessageBoxOpen_0075C948) {
        return;
    }

    int32_t oldSelected = g_MessageBoxSelected_0075C974;
    int32_t selected = oldSelected;
    if (Menu_Up_00548CE0()) {
        selected--;
        if (selected < 0) {
            selected = 0;
        }
        g_MessageBoxSelected_0075C974 = selected;
    } else if (Menu_Down_00548D60()) {
        int32_t last = g_MessageBoxButtonCount_0075C964 - 1;
        selected++;
        if (selected > last) {
            selected = last;
        }
        g_MessageBoxSelected_0075C974 = selected;
    }
    if (selected != oldSelected) {
        cDMAudio_PlayFrontEndSound_004C5540(0, -1.0f);
    }

    if (Menu_Accept_00548DE0() || (g_InputEnabled_006B17C4 && (g_MouseButtons_0076BE6C & 1))) {
        g_MessageBoxAnswered_0075C950 = 1;
    } else {
        g_MessageBoxAnswered_0075C950 = 0;
    }

    // Back chooses the button that does not confirm.
    if (g_MessageBoxBackEnabled_0075C958 && Menu_Back_00548F30() && !g_MessageBoxJustOpened_0075C954) {
        g_MessageBoxSelected_0075C974 = g_MessageBoxConfirmButton_0075C978 ^ 1;
        g_MessageBoxAnswered_0075C950 = 1;
        cDMAudio_PlayFrontEndSound_004C5540(3, -1.0f);
    }
}

// Writes the "level complete" text to out, with **LEVELNAME** replaced by the level's
// number text (the first output of GetLevelNameText, not the name itself).
// Bug of the original: a text without the marker is not handled.
// @fn 0x00549D90 void(ecx,edi)
extern "C" void BuildLevelCompleteText_00549D90(int32_t capacity, wchar16* out)
{
    char key[8] = "LEVEL_C";
    const wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, nullptr);
    if (!CText_Find_0056B530(&g_GlobalText_0075FC9C, key, nullptr)) {
        WideStrNCpyPad_0056B160(out, text, capacity - 1);  // the "key missing" text
        out[capacity - 1] = 0;
        return;
    }

    wchar16* numberText = nullptr;
    GetLevelNameText_00547490(g_LevelNumber_006ECBA0, &numberText, nullptr);
    int32_t numberLength = WideStrLen_0056B080(numberText);

    const wchar16 marker[] = {'*', '*', 'L', 'E', 'V', 'E', 'L', 'N', 'A', 'M', 'E', '*', '*', 0};
    const int32_t markerLength = 13;
    int32_t before = (int32_t)(WideStrStr_0056B0F0(text, marker) - text);
    WideStrNCpyPad_0056B160(out, text, before);
    out[before] = 0;
    int32_t room = capacity - before - 1;
    WideStrNCat_0056B560(out, numberText, room);
    WideStrNCat_0056B560(out, text + before + markerLength, room - numberLength);
}

// "Keep this resolution?": no answer within 8 seconds, or no, restores the old one.
// @fn 0x0054A170 void()
extern "C" void UpdateResolutionConfirm_0054A170()
{
    const wchar16* no = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "NO", nullptr);
    const wchar16* yes = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "YES", nullptr);
    const wchar16* question = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "RESCHG_PC", nullptr);
    MessageBox_Open2_00547780(question, nullptr, yes, no, 2, 1, false);
    if (g_MessageBoxResult_0075CAC8 == 1) {
        g_MessageBoxSelected_0075C974 = g_MessageBoxConfirmButton_0075C978;
    }
    MessageBox_UpdateAndDraw_00549EE0();

    if (!g_ResolutionTimerStarted_0075CD2A) {
        g_ResolutionTimerStarted_0075CD2A = true;
        g_ResolutionChangeTime_0075CD44 = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    }
    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);

    if (g_MessageBoxResult_0075CAC8 == 1) {
        cDMAudio_PlayFrontEndSound_004C5540(2, -1.0f);
        g_MessageBoxOpen_0075C948 = 0;
        SetMessageScreen_00549490(0);
        g_ResolutionTimerStarted_0075CD2A = false;
        return;
    }
    if (g_MessageBoxResult_0075CAC8 != 0 && !(g_ResolutionChangeTime_0075CD44 + 8.0 < now)) {
        return;
    }

    cDMAudio_PlayFrontEndSound_004C5540(3, -1.0f);
    int32_t multisample = g_Settings_007604C8.multisampleType;
    g_Settings_007604C8.screenWidth = (float)g_OldScreenWidth_0075CD3C;
    g_Settings_007604C8.screenHeight = (float)g_OldScreenHeight_0075CD38;
    g_Settings_007604C8.refreshRate = g_OldRefreshRate_0075CD40;

    // Select the old mode in the options list as well.
    String_t itemName;
    String_t_String_t_005FDE50(&itemName, "RESO");
    neo_Item* modeList;
    if (g_AppState_006EC990 == 4) {
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "ingame video");
        neo_Page* page = MenuManager_t_FindPage_005624B0(MenuManager_t_GetInstance_00562DF0(), &pageName);
        modeList = Page_FindItem_00564040(page, &itemName);
        String_t_Dtor_005FDB40(&pageName);
    } else {
        neo_Page* page = (neo_Page*)MenuManager_t_GetInstance_00562DF0()->currentPage;
        modeList = Page_FindItem_00564040(page, &itemName);
    }
    SingleListBox_SelectMode_0055F5F0((neo_SingleListBox*)modeList, (int32_t)g_OldScreenHeight_0075CD38,
                                      (int32_t)g_OldScreenWidth_0075CD3C, g_OldRefreshRate_0075CD40);
    CVideo_t_SetPendingMode_00606DD0((int32_t)g_OldScreenWidth_0075CD3C, (int32_t)g_OldScreenHeight_0075CD38,
                                     g_OldRefreshRate_0075CD40, multisample);
    g_MessageBoxOpen_0075C948 = 0;
    SetMessageScreen_00549490(0);
    g_ResolutionTimerStarted_0075CD2A = false;
    String_t_Dtor_005FDB40(&itemName);
}

// Shows the "storage damaged" message (left from the Wii version) and never returns while there
// is a frontend camera: the player has to switch the console off.
// @fn 0x0054A4A0 void()
extern "C" void ShowFatalNandError_0054A4A0()
{
    bool muted = false;
    while (Camera_t* camera = g_FrontendCamera_0075B6F0) {
        Matrix world = {};
        world.m[3][3] = 1.0f;
        Matrix_SetIdentity_0057E390(&world);
        SetWorldMatrix_0041D879(&world, 0);

        if (Camera_t_BeginScene_005B80D0(camera, 1)) {
            bool was2D = g_Is2DActive_0079D264 != 0;
            if (!was2D) {
                Begin2D_0060B610(0);
            }
            DrawFullScreenRect_00549FC0(0, 0, 0, 255);
            const wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "NAND_08", nullptr);
            CTextOverlay_SetText_0058B2B0(&g_SystemOverlay_006C6BB8, text, 0, -1);
            CTextOverlay_Update_0058A3D0(&g_SystemOverlay_006C6BB8, -1, 1);
            CTextOverlay_Render_0058ACB0(&g_SystemOverlay_006C6BB8);
            if (!was2D) {
                Begin2D_0060B610(1);
            }
        }
        ClearCurrentCamera_005B7720();
        Camera_t_EndScene_005B7700();

        if (!muted) {
            g_DMAudio_00696ED8.pauseRequested = true;
            cDMAudio_SetFocusMute_007D5660(&g_DMAudio_00696ED8, 1, 1);
            muted = true;
        }
        cDMAudio_Service_004C5960(&g_DMAudio_00696ED8);
    }
}

// Darkens the screen and shows the "level failed" title; after 30 frames also the prompts.
// @fn 0x0054B240 void()
extern "C" void DrawLevelFailed_0054B240()
{
    SetCrosshairVisible_0053E040(0, true);
    DrawFullScreenRect_00549FC0(0, 0, 0, 192);

    if (g_MenuFrames_00789450 >= 30) {
        const wchar16* theEnd = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "THEEND", nullptr);
        if (g_MessageBoxOpen_0075C948 == 0) {
            const wchar16* continueText = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "ENCONT", nullptr);
            const wchar16* quitText = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "QUITT", nullptr);
            DrawPromptScreenArgs_005484D0(theEnd, g_EmptyText_0075CD28, quitText, continueText);
            g_HideMouseCursor_0075CD24 = 1;
        } else {
            g_HideMouseCursor_0075CD24 = 0;
        }
    }

    SetTextColour_0053F490(200, 200, 200, 255);
    wchar16 title[80];
    CText_CopyText_0056B6A0(&g_GlobalText_0075FC9C, "LEVEL_F", title);
    WideToChar_0053ED10(g_TextBuffer_0075CC50, title);
    float x = CentreText8X_0054A020(g_TextBuffer_0075CC50, 1.2f, 2);
    float y = (float)((1.0 - GetFontHeight_0053EC60(2, 1.2f)) * 0.5);
    PrintfText_005492A0(x, y, 1.2f, 1.2f, 2, g_TextBuffer_0075CC50);
}

// Draws the current full-screen message, if any, and the mouse cursor over it.
// @fn 0x0054BCF0 void()
extern "C" void MessageScreen_Update_0054BCF0()
{
    DrawStatusLine1_00549360();
    DrawStatusLine2_00549400();
    if (IsMessageScreenDialog_00549D30() && g_MessageBoxOpen_0075C948) {
        if (g_0075CA04) {
            g_MessageBoxShown_0075CD20 = 1;
        }
        MessageBox_UpdateAndDraw_00549EE0();
        g_MessageBoxResult_0075CAC8 = MessageBox_GetResult_005478B0();
    }

    switch (g_MessageScreen_0075CD2C) {
    case 0:
        return;
    case 1:
        DrawLevelFailed_0054B240();
        MessageBox_UpdateAndDraw_00549EE0();
        break;
    case 2:
        DrawLevelComplete_0054AB40();
        MessageBox_UpdateAndDraw_00549EE0();
        break;
    case 3:
        DrawControllerUnplugged1_0054A3B0();
        break;
    case 4:
        DrawControllerUnplugged2_0054A400();
        break;
    case 5:
        DrawNoDisc_0054A6D0();
        break;
    case 6:
        DrawInsertDisc_0054A680();
        break;
    case 7:
        DrawWrongDisc_0054A720();
        break;
    case 8:
        DrawDiscError_0054AA90();
        break;
    case 9:
        DrawNoMemoryCard_0054B3B0();
        break;
    case 11:
        DrawSaveNameInput_0054B4C0();
        break;
    case 12:
        DrawConfirmFormat_0054B700();
        break;
    case 16:
        DrawNandMessage3_0054B8D0();
        break;
    case 18:
        DrawDeleting_0054B960();
        break;
    case 19:
        DrawDeleteSucceeded_0054B9C0();
        break;
    case 23:
        DrawNoSpace_0054B920();
        break;
    case 25:
        DrawCheckingCard_0054B5B0();
        break;
    case 26:
        DrawSaving_0054B600();
        break;
    case 27:
        DrawLoading_0054B660();
        break;
    case 28:
        DrawReadingCard_0054B6B0();
        break;
    case 29:
        DrawFormatting_0054B750();
        break;
    case 31:
        DrawFormatSucceeded_0054B7A0();
        break;
    case 32:
        DrawNoGameDirectory_0054B7F0();
        break;
    case 35:
        DrawOverwritePrompt_0054B840();
        break;
    case 37:
        DrawCreatingSave_00549EF0();
        break;
    case 41:
        DrawSaveSucceeded_0054BA20();
        break;
    case 42:
        DrawLoadSucceeded_0054BA80();
        break;
    case 44:
        DrawNoSaves_0054B430();
        break;
    case 45:
        DrawMessageDashboard_0054BCA0();
        break;
    case 46:
        DrawHeadsetMessage_0054A450();
        break;
    case 47:
        DrawAutosaveNotice_0054BAE0();
        break;
    case 49:
        DrawAutosavePrompt_0054BB30();
        break;
    case 50:
        DrawNoAutosavePrompt_0054BBC0();
        break;
    case 53:
        DrawMessageXdiffi_0054BC50();
        break;
    case 54:
        UpdateNewGameScreen_0054A5F0();
        MessageBox_UpdateAndDraw_00549EE0();
        break;
    case 55:
        UpdateResolutionConfirm_0054A170();
        break;
    case 57:
        UpdateQuitGameScreen_0054A0C0();
        break;
    }

    if (g_HideMouseCursor_0075CD24 == 0) {
        DrawMouseCursor_00543240();
    }
}

// Turns the interference band on and off at random, at a new height each time.
// @fn 0x0054FEE0 void(ecx)
extern "C" void TvGlitch_t_Update_0054FEE0(TvGlitch_t* self)
{
    if (!self->animator) {
        return;
    }
    float& visible = AT(float, self, 0x28);  // 0.0 or 1.0

    if (self->timer < 0.0f) {
        if (visible != 0.0f) {
            self->timer = RandomRange(0.0f, self->maxOffTime);
            visible = 0.0f;
            TexAnimator_SetEnabled_00554FD0(self->animator, 0);
        } else {
            float roll = RandomRange(0.0f, 100.0f);
            visible = roll < self->probability ? 1.0f : 0.0f;
            self->timer = RandomRange(0.0f, visible != 0.0f ? self->maxOnTime : self->maxOffTime);

            float top = RandomRange(self->minY, self->maxY);
            self->currentY = top;
            float bottom = self->height + top;
            TexAnimator_SetRangeY_0054FE80(self->animator, top, bottom);
            TexAnimator_SetEnabled_00554FD0(self->animator, visible != 0.0f ? 1 : 0);
        }
    }
    self->timer = self->timer - GetFrameSeconds();
}

// Draws one picture of the TV inset on a background layer.
// @fn 0x005500D0 void(s0,s1,s2,s3,s4,s5,s6)
extern "C" void DrawLayerInsetPicture_005500D0(neo_Picture* picture, const Vec4* layerPosition, const Vec2* uvTopLeft,
                                               const Vec2* uvBottomRight, const Vec2* viewWindow, const BackgroundLayer* layer,
                                               float scale)
{
    ResolvePictureTexture(picture);
    DrawPictureOnLayer(picture, layerPosition, uvTopLeft, uvBottomRight, viewWindow, layer, scale);
}

// Moves the background sideways, 0.04 a frame, until scroll reaches scrollTarget.
// @fn 0x00550880 void(ecx)
extern "C" void LayeredBackground_UpdateScroll_00550880(LayeredBackground* self)
{
    const double step = 0.04f;

    if (self->scrollTarget == self->scroll) {
        return;
    }
    if (self->scrollTarget < 0.0f) {
        self->scroll = (float)(self->scroll - step);
    }
    if (self->scrollTarget > 0.0f) {
        self->scroll = (float)(self->scroll + step);
    }
    if (self->scrollTarget == 0.0f) {
        float distance = self->scrollTarget - self->scroll;
        if ((float)fabs(distance) < 0.04f) {
            self->scroll = 0.0f;
        }
        if (self->scroll < 0.0f) {
            self->scroll = (float)(self->scroll + step);
        }
        if (self->scroll > 0.0f) {
            self->scroll = (float)(self->scroll - step);
        }
    }
    if (self->scrollTarget != 0.0f && (float)fabs(self->scrollTarget) < (float)fabs(self->scroll)) {
        self->scroll = self->scrollTarget;  // went too far
    }
}

// @fn 0x00550E60 eax(ecx)
extern "C" LayeredBackground* LayeredBackground_Ctor_00550E60(LayeredBackground* self)
{
    Item_Ctor_0055C040(self);
    self->vtable = (void**)vt_LayeredBackground_00664524;
    String_t_String_t_005FDA60(&self->backgroundName);

    BackgroundLayer* layers = &AT(BackgroundLayer, self, 0x80);
    for (int32_t i = 0; i < 3; i++) {
        BackgroundLayer* layer = &layers[i];
        String_t_String_t_005FDE50(&layer->textureName, "");
        layer->restPosition = {0.0f, 0.0f, 0.0f, 0.0f};
        layer->position = {0.0f, 0.0f, 0.0f, 0.0f};
        layer->size = {0.0f, 0.0f};
        layer->driftRange = {0.0f, 0.0f};
        layer->time = 0.0f;
        layer->texture = nullptr;
    }

    self->texturesLoaded = false;
    String_t_String_t_005FDA60(&self->blackWhiteTextureName);
    AT(float, self, 0x168) = 0.0f;
    AT(float, self, 0x16C) = 0.0f;
    self->blackWhiteTexture = nullptr;
    AT(float, self, 0x170) = 0.0f;
    self->showBlackWhite = false;
    self->blackoutTimer = 0.0f;
    self->blackoutTexture = nullptr;
    self->whiteoutTimer = 0.0f;
    self->showBlackout = false;
    self->whiteoutTexture = nullptr;
    self->inset = nullptr;
    AT(float, self, 0x18C) = 0.0f;
    AT(float, self, 0x190) = 0.0f;
    self->scroll = 0.0f;
    self->scrollTarget = 0.0f;
    return self;
}

// Picks the page's background: a page with several shows a later one every 20 levels reached.
// (The original multiplies by the count, so it is always the first or the last.)
// @fn 0x00551670 void(ecx)
extern "C" void LayeredPage_SelectBackground_00551670(LayeredPage* self)
{
    int32_t level = GetHighestPlayableLevel_00547590();
    if (level == -1) {
        level = 0;
    }
    int32_t count = self->backgroundCount;
    int32_t index = level / 20 * count;
    if (count > 0 && index >= count) {
        index = count - 1;
    }
    String_t* name = &self->backgroundNames[index];

    // Make the pictures look their textures up again.
    if (self->title) {
        ((neo_Item*)self->title)->texture = nullptr;
    }
    if (self->linesHeader) {
        ((neo_Item*)self->linesHeader)->texture = nullptr;
    }
    if (self->insetPicture) {
        ((neo_Item*)self->insetPicture)->texture = nullptr;
    }

    self->background = LayeredBackgroundManager_t_Find_00550E10(LayeredBackgroundManager_t_GetInstance_00551390(), name);
    void* inset = self->background->inset;
    if (inset) {
        if (CallThis<bool>(VFUNC(inset, 0x04), inset)) {  // wants the page's picture (?)
            CallThis<void>(VFUNC(inset, 0x00), inset, self->insetPicture);
        }
        CallThis<void>(VFUNC(inset, 0x0C), inset);  // forgets its cached textures
    }
    self->backgroundSelected = true;
}

// @fn 0x00553100 eax(ecx)
extern "C" LayeredPage* LayeredPage_Ctor_00553100(LayeredPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_LayeredPage_00664674;
    for (int32_t i = 0; i < 3; i++) {
        String_t_String_t_005FDA60(&self->backgroundNames[i]);
    }
    self->backgroundCount = 0;
    self->background = nullptr;
    self->insetPicture = nullptr;
    self->effectMode = 0;

    RandomOverlay* overlay = (RandomOverlay*)Mem_Alloc_00580ED0(sizeof(RandomOverlay));
    if (overlay) {
        overlay = RandomOverlay_Ctor_00553930(overlay);
    }
    self->title = nullptr;
    self->linesHeader = nullptr;
    self->transitionDone = false;
    self->overlay = overlay;
    self->transitionTime = 0.0f;
    self->transitionAnim = nullptr;
    AT(float, self, 0x2BC) = 0.0f;
    AT(float, self, 0x2C0) = 0.0f;
    AT(float, self, 0x2C4) = 1.0f;
    AT(float, self, 0x2C8) = 1.0f;
    AT(float, self, 0x2CC) = 0.0f;
    self->backgroundSelected = false;
    self->effectTimer = 0.0f;
    AT(uint8_t, self, 0x2DC) = 1;
    self->effectsTimeLeft = 0.0f;
    for (int32_t i = 0; i < 3; i++) {
        CStrId_t_SetString_005FDD60(&self->backgroundNames[i], "");
    }
    self->pageType = 2;
    self->normalEnabled = true;
    self->alphaGhostEnabled = true;
    self->boldGhostEnabled = true;
    self->warpEnabled = true;
    LayeredPage_InitTransitions_00553050();
    return self;
}

// Gives a sprite one of the configured positions and a random size and time; half of the
// sprites are visible.
// @fn 0x00553730 void(ecx,s0)
extern "C" void RandomOverlay_SpawnSprite_00553730(RandomOverlay* self, OverlaySprite* sprite)
{
    Vec2* begin = (Vec2*)self->positionsBegin;
    if (!begin || (Vec2*)self->positionsEnd - begin == 0) {
        return;
    }
    uint32_t index = (uint32_t)RandomRangeInt_0053D300(0, (int32_t)((Vec2*)self->positionsEnd - begin) - 1);
    begin = (Vec2*)self->positionsBegin;
    if (!begin || index >= (uint32_t)((Vec2*)self->positionsEnd - begin)) {
        _invalid_parameter_noinfo_00618954();  // checked vector access
    }
    const Vec2* position = (Vec2*)self->positionsBegin + index;
    sprite->x = position->x;
    sprite->y = position->y;
    sprite->size = RandomRange(self->sizeMin, self->sizeMax);
    sprite->exposureLeft = self->exposureTime;
    sprite->timeLeft = RandomRange(self->timeMin, self->timeMax);
    sprite->visible = RandomRange(0.0f, 1.0f) > 0.5f ? 1 : 0;
}

// Ages the five sprites, replaces the ones whose time is up and draws the visible ones.
// @fn 0x00553840 void(ecx)
extern "C" void RandomOverlay_Draw_00553840(RandomOverlay* self)
{
    RandomOverlay_LoadSettings_005536B0(self);
    OverlaySprite* sprites = (OverlaySprite*)self->sprites;
    for (int32_t i = 0; i < 5; i++) {
        OverlaySprite* sprite = &sprites[i];
        double timeLeft = sprite->timeLeft;
        sprite->timeLeft = (float)(timeLeft - GetFrameDelta_004892F0());
        double exposureLeft = sprite->exposureLeft;
        sprite->exposureLeft = (float)(exposureLeft - GetFrameDelta_004892F0());

        if ((sprite->visible == 0 && sprite->timeLeft < 0.0f) || (sprite->visible == 1 && sprite->exposureLeft < 0.0f)) {
            RandomOverlay_SpawnSprite_00553730(self, sprite);
        }
        if (sprite->visible && sprite->texture) {
            g_0079D0E4 = 1;
            CIm_t_DrawSprite_0042041B(sprite->x, sprite->y, sprite->size, sprite->size, 255, 255, 255, 255, sprite->texture,
                                      false, 0, 0);
            g_0079D0E4 = 0;
        }
    }
}

// Reads a background animation: its name, its frames (texture and duration) and LOOPED on/off.
// The ten frame slots are not checked for overflow.
// @fn 0x005563F0 void(ecx,s0)
extern "C" void BackgroundAnim_t_Parse_005563F0(BackgroundAnim_t* self, CIniFileHandler* file)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 256);
    while (CIniFileHandler_ReadKey_0053B190(file, &key)) {
        if (String_t_Equals_005FDA80(&key, "BGK_ANIM_NAME")) {
            CIniFileHandler_ReadQuotedString_0053BF40(file, AsString(&self->name));
        } else if (String_t_Equals_005FDA80(&key, "FRAME")) {
            char textureName[260];
            int32_t duration;
            CIniFileHandler_ReadCStringInt_0053B830(file, textureName, &duration);
            BackgroundFrame* frame = (BackgroundFrame*)Mem_Alloc_00580ED0(sizeof(BackgroundFrame));
            if (frame) {
                String_t_String_t_005FDA60(&frame->textureName);
            }
            self->frames[self->frameCount] = frame;
            CStrId_t_SetString_005FDD60(&((BackgroundFrame*)self->frames[self->frameCount])->textureName, textureName);
            ((BackgroundFrame*)self->frames[self->frameCount])->duration = (float)duration;
            self->frameCount++;
        } else if (String_t_Equals_005FDA80(&key, "LOOPED")) {
            String_t value;
            String_t_String_t_005FDA60(&value);
            CIniFileHandler_ReadString_0053B8F0(file, &value);
            self->looped = String_t_Equals_005FDA80(&value, "on");
            String_t_Dtor_005FDB40(&value);
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Reads the page's items. The controller picture is remembered; items named INF...A and INF...B
// go to the lists of current and alternate keys instead of the page.
// @fn 0x00556FA0 void(ecx,s0)
extern "C" void ControllerPage_LoadPage_00556FA0(neo_ControllerPage* self, CIniFileHandler* file)
{
    enum { PAGE_PARSE_ITEM = 0x44 };

    String_t key;
    String_t_String_t_005FDDF0(&key, 256);
    while (CIniFileHandler_ReadKey_0053B190(file, &key)) {
        neo_Item* item = CallThis<neo_Item*>(VFUNC(self, PAGE_PARSE_ITEM), self, &key, file);
        if (!item) {
            continue;
        }
        Page_AlignItem_005644C0(self, item);
        String_t* name = AsString(&item->name);
        if (String_t_Equals_005FDA80(name, g_ControllerTextureName_0075EF4C.text)) {
            self->controllerPicture = item;
            Page_AddItem_005646F0(self, item);
        } else if (!String_t_Find_005FDBB0(name, "INF")) {
            Page_AddItem_005646F0(self, item);
        } else if (String_t_Find_005FDBB0(name, "A")) {
            PtrList_t_PushFront_00556F10((PtrList_t*)&self->currentKeysCount, item);
        } else if (String_t_Find_005FDBB0(name, "B")) {
            PtrList_t_PushFront_00556F10((PtrList_t*)&self->alternateKeysCount, item);
        }
    }
    Page_SelectFirstItem_00563FD0(self);
    String_t_Dtor_005FDB40(&key);
}
