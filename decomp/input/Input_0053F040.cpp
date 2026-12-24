// The per-frame input update: keyboard events, cheat codes, mouse gestures, the "accept" menu
// button, the test for a bound player action, and the player settings' defaults.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/PlayerConfig_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WeaponClassConfig_t.h"
#include "mh2/classes/cDMAudio.h"

static const int32_t kNumKeyEvents = 10;
static const int32_t kNumActions = 54;
static const int32_t kNoKey = 0xFF;
static const int32_t kKeyEnter = 0x1C;  // DirectInput scan code

static const int32_t kAppStateFrontend = 1;  // (?)

static const uint32_t kPadAccept = 4;
static const uint32_t kMouseLeft = 1;
static const int32_t kRepeatAccept = 4;  // index into the auto-repeat tables
static const int32_t kNumRepeatButtons = 6;

static const int32_t kSoundAccept = 2;
static const int32_t kSoundCheat = 10;

static const int32_t kNumCheats = 4;
static const uint32_t kCheatLength = 12;
static const int32_t kCheatComicSounds = 0x20;  // (?) bit of g_ActiveCheats

// Events of InputState_t_HandleEvent
static const int32_t kEventKeyDown = 0x12;
static const int32_t kEventKeyUp = 0x13;

// Byte offsets in the vtable of IDirectInputDevice8
enum { kDevice_Acquire = 0x1C, kDevice_GetDeviceData = 0x28 };

static const int32_t kDirectInputBufferOverflow = 1;                  // DI_BUFFEROVERFLOW
static const int32_t kDirectInputErrorInputLost = (int32_t)0x8007001E;  // DIERR_INPUTLOST

// DirectInput's DIDEVICEOBJECTDATA
struct DeviceObjectData {
    int32_t offset;  // the scan code, for a keyboard
    uint32_t data;   // bit 7 set while down
    uint32_t timeStamp;
    uint32_t sequence;
    uint32_t appData;
};
MH2_SIZE(DeviceObjectData, 0x14);

// Values in the action table from 0xDE on are mouse buttons, not scan codes.
enum {
    kBindMouseLeft = 0xDE,
    kBindMouseMiddle,  // (?)
    kBindMouseRight,
    kBindMouse4,
    kBindMouse5,
    kBindWheelUp,
    kBindWheelDown,
};

extern "C" {
// @abi 0x00594D60 eax()
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x005623F0 al(ecx,s0)
bool MenuManager_t_IsCurrentPage_005623F0(MenuManager_t* self, const String_t* name);
// @abi 0x005476D0 void()
void ResumeMenuAudio_005476D0();
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004C5960 void(ecx)
void cDMAudio_Service_004C5960(cDMAudio* self);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x004B12B0 al(s0)
bool PlayStingerMovie_004B12B0(void* finished);
// @abi 0x004B13D0 al()
uint8_t CApp_RunIntro_004B13D0();
// @abi 0x005479D0 eax()
int32_t IsMenuInputBlocked_005479D0();
// @abi 0x00547E30 eax()
word_t Sub_00547E30();
// @abi 0x00547E20 eax()
word_t Sub_00547E20();
// @abi 0x0056F8E0 eax(s0,s1,s2)
int32_t CheckKeySequence_0056F8E0(const int32_t* keys, int32_t* progress, uint32_t count);
// @abi 0x0056F290 void(s0,s1)
void ClearInts_0056F290(int32_t* values, uint32_t count);
// @abi 0x0056F1E0 void(s0)
void RemoveKeyEvent_0056F1E0(int32_t index);
// @abi 0x004B0180 void()
void ClearKeyStates_004B0180();
// @abi 0x00434C11 void(s0,s1)
void InputState_t_HandleEvent_00434C11(int32_t event, const void* data);
// @abi 0x0056F9D0 void()
void UpdateMouse_0056F9D0();
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x005941D0 void(ecx)
void MouseGesture_t_ClearSamples_005941D0(MouseGesture_t* self);
// @abi 0x0056FDC0 eax(ecx)
WeaponClassConfig_t* WeaponClassConfig_t_Ctor_0056FDC0(WeaponClassConfig_t* self);
// @abi 0x0057F720 void(ecx,s0,s1,s2,s3)
void Quat_Set_0057F720(void* self, float x, float y, float z, float w);
// @abi 0x0056FEC0 void(ecx)
void PlayerConfig_t_SetActionsEnabled_0056FEC0(PlayerConfig_t* self);

// @abi 0x0048FC10 eax()
int32_t IsLeftMouseButtonDown_0048FC10();
// @abi 0x005470C0 eax()
uint32_t Mouse_GetFlag2_005470C0();
// @abi 0x005470E0 eax()
uint32_t Mouse_GetFlag8_005470E0();
// @abi 0x00547100 eax()
uint32_t Mouse_GetFlag20_00547100();
// @abi 0x0053D620 eax()
uint32_t Mouse_GetFlag10_0053D620();
// @abi 0x0053D640 eax()
uint32_t Mouse_GetFlag800_0053D640();
// @abi 0x0053D660 eax()
uint32_t Mouse_GetFlag1000_0053D660();
// @abi 0x00597E90 eax()
uint32_t IsButton80Down_00597E90();
// @abi 0x00597EB0 eax()
uint32_t IsButton200Down_00597EB0();
// @abi 0x00597ED0 eax()
uint32_t IsButton4Down_00597ED0();
// @abi 0x00597EF0 eax()
uint32_t IsButton40Down_00597EF0();
// @abi 0x00597F10 eax()
uint32_t IsButton100Down_00597F10();
// @abi 0x004F7840 eax(s0)
int32_t IsKeyDown_004F7840(int32_t scanCode);
// @abi 0x004B0110 eax(s0)
int32_t GetKeyState_004B0110(int32_t scanCode);

extern int32_t g_InputEnabled_006B17C4;  // set to 1 when the frontend is left
extern Vec2 g_MouseDelta_0076BE64;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];
extern void* g_Keyboard_0076BE60;  // IDirectInputDevice8

extern int32_t g_RepeatDelay_0075B590[kNumRepeatButtons];  // 0 or less: no repeat
extern int32_t g_RepeatTimer_0075B5A8[kNumRepeatButtons];
extern int32_t g_RepeatFired_0075B5C0[kNumRepeatButtons];
extern int32_t g_RepeatHeld_0075B5D8[kNumRepeatButtons];
extern int32_t g_AcceptArmed_0075B620;  // set once accept has been seen up

extern int32_t g_AppState_006EC990;
extern uint8_t* g_GameApp_0079E700;  // +0xC: the platform timer
extern uint32_t g_IdleTimeout_0075B754;
extern cDMAudio g_DMAudio_00696ED8;

extern int32_t g_MenuState_006A3DAC;
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_0075C8D4;  // a click accepts in menu states 5 and 6 while set
extern int32_t g_0075C8D8;  // what a click returns while a message box is open
extern int32_t g_0075C8F8;  // makes the next check look at the two prompts below
extern int32_t g_Prompt3Clicked_0075C8FC;
extern int32_t g_Prompt4Clicked_0075C900;

extern const int32_t g_CheatKeys_006B1188[kNumCheats][kCheatLength];
extern int32_t g_CheatProgress_0076BD80[kNumCheats][kCheatLength];
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_0076BE44;
extern int32_t g_CheatFlag_0076BE48;
extern uint8_t g_PlainBloodFx_006B26E5;
extern uint8_t g_UseSplatRasters_0077E8C4;  // read when the blood on characters is drawn

extern int32_t g_ControlLayout_007605E0;
extern int32_t g_ActionKeys_0076E1C8[][kNumActions];  // key or button bound to each action, per layout
}

// The event of a key, or null when it is not in the list.
static const KeyEvent_t* FindKeyEvent(int32_t scanCode)
{
    for (const KeyEvent_t& event : g_KeyEvents_0076BEA0) {
        if (event.scanCode == scanCode)
            return &event;
        if (event.scanCode == kNoKey)
            break;
    }
    return nullptr;
}

static bool IsAcceptDown()
{
    if (g_InputEnabled_006B17C4 == 0)
        return false;
    if (FindKeyEvent(kKeyEnter) != nullptr)
        return true;
    return (g_InputState_0076BE7C.heldButtons & kPadAccept) == 0 && (g_InputState_0076BE7C.buttons & kPadAccept) != 0;
}

// True when the frontend's start page has been left alone until the idle timeout.
static bool IsStartPageIdle()
{
    if (g_AppState_006EC990 != kAppStateFrontend)
        return false;
    void* timer = AT(void*, g_GameApp_0079E700, 0xC);
    if (g_IdleTimeout_0075B754 >= CallThis<uint32_t>(VFUNC(timer, 0x4), timer))
        return false;
    if (ExecutionTutorial_t_GetInstance_00594D60()->textStateSaved)
        return false;

    String_t startPage;
    String_t_String_t_005FDE50(&startPage, "start");
    bool onStartPage = MenuManager_t_IsCurrentPage_005623F0(MenuManager_t_GetInstance_00562DF0(), &startPage);
    String_t_Dtor_005FDB40(&startPage);
    return onStartPage;
}

// Auto repeat of the accept button, which only counts after it has been seen up. While it is up,
// a start page left idle plays the intro movies again. Returns 1 when accept fires.
// @fn 0x0053F040 eax()
extern "C" int32_t MenuRepeat_Accept_0053F040()
{
    if (!IsAcceptDown()) {
        if (IsStartPageIdle()) {
            ResumeMenuAudio_005476D0();
            uint32_t end = Clock_t_GetElapsedMs_004B1840() + 1000;
            while (Clock_t_GetElapsedMs_004B1840() < end)
                cDMAudio_Service_004C5960(&g_DMAudio_00696ED8);
            PlayStingerMovie_004B12B0((void*)CApp_RunIntro_004B13D0);
        }
        g_AcceptArmed_0075B620 = 1;
        g_RepeatFired_0075B5C0[kRepeatAccept] = 0;
        g_RepeatHeld_0075B5D8[kRepeatAccept] = 0;
        return 0;
    }

    if (g_AcceptArmed_0075B620 != 1) {
        g_RepeatFired_0075B5C0[kRepeatAccept] = 0;
        g_RepeatHeld_0075B5D8[kRepeatAccept] = 0;
        return 0;
    }

    int32_t delay = g_RepeatDelay_0075B590[kRepeatAccept];
    g_RepeatHeld_0075B5D8[kRepeatAccept] = 1;
    bool repeatDue = delay > 0 && g_RepeatTimer_0075B5A8[kRepeatAccept] >= delay;
    if (!repeatDue && g_RepeatFired_0075B5C0[kRepeatAccept] != 0)
        return 0;
    g_RepeatTimer_0075B5A8[kRepeatAccept] = 0;
    g_RepeatFired_0075B5C0[kRepeatAccept] = 1;
    return 1;
}

// Tests whether the current menu choice is accepted, by the Enter key or a click, and plays the
// accept sound. Returns 1, or for a click in a message box the value stored for it.
// @fn 0x00548DE0 eax()
extern "C" int32_t Menu_Accept_00548DE0()
{
    if (IsMenuInputBlocked_005479D0() != 0)
        return 0;

    int32_t accepted = 0;
    bool inputEnabled = g_InputEnabled_006B17C4 != 0;
    bool clicked = inputEnabled && (g_MouseButtons_0076BE6C & kMouseLeft) != 0;

    if (g_MessageBoxOpen_0075C948 != 0 && clicked)
        accepted = g_0075C8D8;

    if (g_MenuState_006A3DAC == 6 || g_MenuState_006A3DAC == 5) {
        if (g_0075C8D4 != 0 && clicked)
            accepted = 1;
        else
            g_0075C8D4 = 0;
    }

    // Is the mouse on something that can be clicked? (?)
    bool onItem = (int32_t)Sub_00547E30() != -1 || (int32_t)Sub_00547E20() != -1;
    if (g_0075C8F8 != 0) {
        if (g_Prompt3Clicked_0075C8FC != 0 || g_Prompt4Clicked_0075C900 != 0)
            onItem = true;
        g_0075C8F8 = 0;
    }
    if (onItem && clicked)
        accepted = 1;

    if (inputEnabled) {
        const KeyEvent_t* enter = FindKeyEvent(kKeyEnter);
        if (enter != nullptr && enter->pressed != 0)
            accepted = 1;
    }

    if (accepted != 0)
        cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
    return accepted;
}

// Follows the four cheat codes, each 12 keys long. Only the first does something here: in the
// frontend it switches the blood effects and the comic sounds.
// @fn 0x0056F0A0 void()
extern "C" void CheckCheatKeys_0056F0A0()
{
    const int32_t lastCheat = kNumCheats - 1;
    int32_t completed = -1;
    for (int32_t i = 0; i < lastCheat; i++) {
        if (CheckKeySequence_0056F8E0(g_CheatKeys_006B1188[i], g_CheatProgress_0076BD80[i], kCheatLength) != 0) {
            completed = i;
            break;
        }
    }

    if (CheckKeySequence_0056F8E0(g_CheatKeys_006B1188[lastCheat], g_CheatProgress_0076BD80[lastCheat],
                                  kCheatLength) == 0) {
        if (completed == -1)
            return;
        if (completed == 0) {
            ClearInts_0056F290(g_CheatProgress_0076BD80[0], kCheatLength);
            if (g_AppState_006EC990 == kAppStateFrontend) {
                cDMAudio_PlayFrontEndSound_004C5540(kSoundCheat, -1.0f);
                bool wasPlain = g_PlainBloodFx_006B26E5 != 0;
                g_PlainBloodFx_006B26E5 = !wasPlain;
                g_UseSplatRasters_0077E8C4 = g_UseSplatRasters_0077E8C4 == 0;
                g_ActiveCheats_0076BE40 = wasPlain ? kCheatComicSounds : 0;
            }
        }
    }

    if (g_ActiveCheats_0076BE40 == 0 && g_CheatFlag_0076BE48 == 0)
        g_0076BE44 = 0;
}

// Ages the key events of the last frame, then handles what the keyboard buffered since.
// @fn 0x0056FCB0 void()
extern "C" void UpdateKeyboard_0056FCB0()
{
    // Removing an event moves the next one into its place, which is then skipped until the next
    // frame, as in the original.
    for (int32_t i = 0; i < kNumKeyEvents; i++) {
        if (g_KeyEvents_0076BEA0[i].released != 0)
            RemoveKeyEvent_0056F1E0(i);
        else
            g_KeyEvents_0076BEA0[i].pressed = 0;
    }

    if (g_Keyboard_0076BE60 == nullptr)
        return;

    DeviceObjectData items[32];
    uint32_t count = 32;
    int32_t result = CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kDevice_GetDeviceData), g_Keyboard_0076BE60,
                                      (uint32_t)sizeof(DeviceObjectData), items, &count, (uint32_t)0);
    if (result != 0) {
        if (result != kDirectInputBufferOverflow) {
            do {
                result = CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kDevice_Acquire), g_Keyboard_0076BE60);
            } while (result == kDirectInputErrorInputLost);
        }
        ClearKeyStates_004B0180();
        return;
    }

    for (uint32_t i = 0; i < count; i++) {
        int32_t scanCode = items[i].offset;
        bool down = (items[i].data & 0x80) != 0;
        InputState_t_HandleEvent_00434C11(down ? kEventKeyDown : kEventKeyUp, &scanCode);
    }
}

// The mouse movement of this frame, or none while input is off.
static Vec2 GetMouseDelta()
{
    if (g_InputEnabled_006B17C4 == 0)
        return Vec2{0.0f, 0.0f};
    return g_MouseDelta_0076BE64;
}

// Moves the samples one place back, adds this frame's mouse movement in front and works out the
// sums over all of them.
// @fn 0x00594210 void(ecx)
extern "C" void MouseGesture_t_AddSample_00594210(MouseGesture_t* self)
{
    self->sumNegativeX = 0.0f;
    self->sumPositiveX = 0.0f;
    self->sumNegativeY = 0.0f;
    self->sumPositiveY = 0.0f;
    self->totalMovement = 0.0f;

    for (int32_t i = self->sampleCount - 1; i != 0; i--) {
        float x = self->deltaX[i - 1];
        self->deltaX[i] = x;
        self->deltaY[i] = self->deltaY[i - 1];

        if (x < 0.0f)
            self->sumNegativeX = (float)((double)self->sumNegativeX - x);
        else
            self->sumPositiveX = (float)((double)self->sumPositiveX + x);
        if (self->deltaY[i] < 0.0f)
            self->sumNegativeY = (float)((double)self->sumNegativeY - self->deltaY[i]);
        else
            self->sumPositiveY = (float)((double)self->sumPositiveY + self->deltaY[i]);

        float total = (float)(fabs(self->deltaX[i]) + self->totalMovement);
        self->totalMovement = total;
        self->totalMovement = (float)(total + fabs(self->deltaY[i]));
    }

    self->deltaX[0] = GetMouseDelta().x;
    self->deltaY[0] = GetMouseDelta().y;
    float x = self->deltaX[0];
    float y = self->deltaY[0];

    // The newest sample is added to the negative sums with the wrong sign, as in the original.
    if (x < 0.0f)
        self->sumNegativeX = (float)((double)self->sumNegativeX + x);
    else
        self->sumPositiveX = (float)((double)self->sumPositiveX + x);
    if (y < 0.0f)
        self->sumNegativeY = (float)((double)self->sumNegativeY + y);
    else
        self->sumPositiveY = (float)((double)self->sumPositiveY + y);

    float total = (float)(fabs(x) + self->totalMovement);
    self->totalMovement = (float)(total + fabs(y));
}

// Fields of MouseGesture_t that its header does not name yet
#define GESTURE_JUST_MATCHED(self) AT(uint8_t, self, 0x5)  // only in the frame it matched
#define GESTURE_ACTIVE(self) AT(uint8_t, self, 0x6)        // a continuous gesture is being made
#define GESTURE_PAUSE_FRAMES(self) AT(int32_t, self, 0x8)  // frames since gesture 9 was last seen
#define GESTURE_STEADY_FRAMES(self) AT(int32_t, self, 0x1F4)  // frames gesture 8 has lasted

// Gesture 9: the mouse moves up or down, at least three times as much as sideways.
static bool IsMovingVertically(const MouseGesture_t* self)
{
    float slope = 3.0f;
    if (self->deltaX[0] != 0.0f)
        slope = (float)fabs((float)((double)self->deltaY[0] / self->deltaX[0]));
    return slope >= 3.0f && (float)fabs(self->deltaY[0]) > 10.0f;
}

// Adds a mouse sample and tests for the gesture that is waited for (0x00594450, the end of
// UpdateInput). Input counts as enabled meanwhile.
static void UpdateGesture(MouseGesture_t* self)
{
    float threshold = self->threshold;
    bool wasEnabled = g_InputEnabled_006B17C4 != 0;
    GESTURE_ACTIVE(self) = 0;
    GESTURE_JUST_MATCHED(self) = 0;
    g_InputEnabled_006B17C4 = 1;
    if (self->gesture == 0) {
        if (!wasEnabled)
            g_InputEnabled_006B17C4 = 0;
        return;
    }

    MouseGesture_t_AddSample_00594210(self);

    bool matched = false;
    switch (self->gesture) {
    case 1:
        matched = IsLeftMouseButtonDown_0048FC10() != 0;
        break;
    case 2:
        matched = threshold < self->sumNegativeX;
        break;
    case 3:
        matched = threshold < self->sumPositiveX;
        break;
    case 4:
        matched = threshold < self->sumNegativeY;
        break;
    case 5:
        matched = threshold < self->sumPositiveY;
        break;
    case 6:
        matched = threshold < self->sumPositiveY && Mouse_GetFlag2_005470C0() != 0 && Mouse_GetFlag20_00547100() != 0;
        break;
    case 7:  // any movement, enough of it
        if ((float)(threshold * 3.0) < self->totalMovement)
            GESTURE_ACTIVE(self) = 1;
        break;
    case 8: {  // the last two movements went the same way, for more than five frames
        float alignment = (float)((double)self->deltaY[1] * self->deltaY[0] + (double)self->deltaX[1] * self->deltaX[0]);
        if (alignment > 50.0f)
            GESTURE_STEADY_FRAMES(self)++;
        else
            GESTURE_STEADY_FRAMES(self) = 0;
        if (GESTURE_STEADY_FRAMES(self) > 5)
            GESTURE_ACTIVE(self) = 1;
        break;
    }
    case 9:  // up and down; a pause of two frames is allowed
        if (IsMovingVertically(self)) {
            GESTURE_ACTIVE(self) = 1;
            GESTURE_PAUSE_FRAMES(self) = 0;
        } else {
            GESTURE_PAUSE_FRAMES(self)++;
            if (GESTURE_PAUSE_FRAMES(self) < 3)
                GESTURE_ACTIVE(self) = 1;
        }
        break;
    }

    if (!wasEnabled)
        g_InputEnabled_006B17C4 = 0;
    if (matched) {
        self->matched = true;
        GESTURE_JUST_MATCHED(self) = 1;
        MouseGesture_t_ClearSamples_005941D0(self);
    }
}

// Reads the keyboard and the mouse, then follows the mouse gesture.
// @fn 0x0056FDA0 void()
extern "C" void UpdateInput_0056FDA0()
{
    UpdateKeyboard_0056FCB0();
    UpdateMouse_0056F9D0();
    UpdateGesture(MouseGesture_t_GetInstance_00594420());
}

// Sets the defaults; the config file replaces most of them later.
// @fn 0x005706E0 eax(ecx)
extern "C" PlayerConfig_t* PlayerConfig_t_PlayerConfig_t_005706E0(PlayerConfig_t* self)
{
    WeaponClassConfig_t* weaponClasses = &AT(WeaponClassConfig_t, self, 0x8);
    for (int32_t i = 0; i < 5; i++)
        WeaponClassConfig_t_Ctor_0056FDC0(&weaponClasses[i]);

    AT(float, self, 0x3CC) = 50.0f;
    AT(uint8_t, self, 0x3C8) = 0;
    AT(float, self, 0x3D0) = 0.5f;
    AT(float, self, 0x3D4) = 0.2f;
    AT(float, self, 0x3D8) = 60.0f;
    AT(float, self, 0x3DC) = 60.0f;
    AT(float, self, 0x3E0) = 0.3f;
    AT(float, self, 0x3E4) = 0.14f;
    AT(float, self, 0x3E8) = 0.15f;
    AT(float, self, 0x3EC) = 0.07f;
    AT(float, self, 0x464) = 1.3333f;
    // Probably meant as 70 degrees, but cos takes radians.
    AT(float, self, 0x468) = (float)cos(70.0);
    AT(float, self, 0x470) = 25.0f;

    self->zoomHeadEnabled = 1;
    self->zoomHeadFlash = 0;
    self->zoomHeadRumble = 0;
    self->zoomHeadRotNum = 3;
    self->zoomHeadCamDist = 0.5f;
    self->zoomHeadCamAngle = 0.0f;
    self->zoomHeadCamDuration = 1.0f;
    self->zoomHeadCamSelectCos = -1.0f;
    self->zoomHeadShakeX = 0.0f;
    self->zoomHeadShakeY = 0.0f;
    self->zoomHeadShakeZ = 0.0f;
    AT(float, self, 0x4FC) = 0.0f;
    self->zoomHeadAudio2 = 0;
    self->zoomHeadRepeatDuration = 120.0f;
    self->zoomHeadSafezoneDuration = 5.0f;
    self->zoomHeadRandomTrigger = 0.2f;
    self->zoomHeadStartDelay = 15.0f;

    AT(float, self, 0x514) = 0.0f;
    AT(float, self, 0x518) = 0.0f;
    AT(float, self, 0x51C) = -2.0f;
    AT(float, self, 0x520) = 0.0f;
    AT(float, self, 0x524) = 0.0f;
    AT(float, self, 0x528) = 0.0f;
    Quat_Set_0057F720(&AT(Quat, self, 0x52C), -2.0f, 0.0f, 0.0f, 0.0f);

    PlayerConfig_t_SetActionsEnabled_0056FEC0(self);

    for (float& multiplier : self->damageMultipliers)
        multiplier = 1.0f;
    AT(float, self, 0x454) = 1.0f;
    AT(float, self, 0x458) = 1.0f;
    AT(float, self, 0x45C) = 1.0f;
    AT(float, self, 0x460) = 1.0f;
    return self;
}

// Tests the key or mouse button bound to a player action: held down, or (held 0) pressed just now.
// The wheel has no held state, so both tests are the same for it.
// @fn 0x004040A2 eax(s0,s1)
extern "C" int32_t IsActionActive_004040A2(int32_t action, int32_t held)
{
    int32_t key = g_ActionKeys_0076E1C8[g_ControlLayout_007605E0][action];
    if (key == 0)
        return 0;

    if (held != 0) {
        switch (key) {
        case kBindMouseLeft:
            return Mouse_GetFlag2_005470C0() != 0;
        case kBindMouseMiddle:
            return Mouse_GetFlag8_005470E0() != 0;
        case kBindMouseRight:
            return Mouse_GetFlag20_00547100() != 0;
        case kBindMouse4:
            return IsButton80Down_00597E90() != 0;
        case kBindMouse5:
            return IsButton200Down_00597EB0() != 0;
        case kBindWheelUp:
            return Mouse_GetFlag800_0053D640() != 0;
        case kBindWheelDown:
            return Mouse_GetFlag1000_0053D660() != 0;
        default:
            return IsKeyDown_004F7840(key) != 0;
        }
    }

    switch (key) {
    case kBindMouseLeft:
        return IsLeftMouseButtonDown_0048FC10() != 0;
    case kBindMouseMiddle:
        return IsButton4Down_00597ED0() != 0;
    case kBindMouseRight:
        return Mouse_GetFlag10_0053D620() != 0;
    case kBindMouse4:
        return IsButton40Down_00597EF0() != 0;
    case kBindMouse5:
        return IsButton100Down_00597F10() != 0;
    case kBindWheelUp:
        return Mouse_GetFlag800_0053D640() != 0;
    case kBindWheelDown:
        return Mouse_GetFlag1000_0053D660() != 0;
    default:
        return GetKeyState_004B0110(key) != 0;
    }
}
