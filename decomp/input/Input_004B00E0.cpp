// Input queries: the key event list, pad and mouse button tests, the auto-repeating menu
// buttons, the menu commands (left, right, up, down, back), control settings and key tables.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CPeripherals.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/PadSample_t.h"
#include "mh2/classes/PadState_t.h"
#include "mh2/classes/PlayerConfig_t.h"
#include "mh2/classes/SaveProfile_t.h"

static const int32_t kNumKeyEvents = 10;
static const int32_t kNumActions = 54;
static const int32_t kNoKey = 0xFF;

// DirectInput scan codes
enum {
    kKeyEscape = 0x01,
    kKeyBackspace = 0x0E,
    kKeyLeftShift = 0x2A,
    kKeyRightShift = 0x36,
    kKeyAnyShift = 0x95,  // in the event list it answers for both shift keys
    kKeyUp = 0xC8,
    kKeyLeft = 0xCB,
    kKeyRight = 0xCD,
    kKeyDown = 0xD0,
};

// Bits of g_MouseButtons
enum {
    kMouseLeft = 0x1,
    kMouseRight = 0x10,
    kMouseWheelUp = 0x800,
    kMouseWheelDown = 0x1000,
};

// Index into the auto-repeat tables
enum { kRepeatLeft, kRepeatRight, kRepeatUp, kRepeatDown, kRepeatAccept, kRepeatBack, kNumRepeatButtons };

// One of the 31 groups of samples in a PadState_t, from offset 0x390.
struct PadSampleBlock {
    uint8_t unk_0[0x1C];
    PadSample_t samples[20];
};
MH2_SIZE(PadSampleBlock, 0x15C);
static const int32_t kNumPadSampleBlocks = 31;

extern "C" {
// @abi 0x0059A530 void(ecx,s0)
void CPlayer_SetInputMode_0059A530(CPlayer* self, int32_t mode);
// @abi 0x00598050 void(ecx,s0)
void Sub_00598050(CPlayer* self, word_t a1);
// @abi 0x005706B0 void(ecx,s0)
void PlayerConfig_t_SelectBindings_005706B0(PlayerConfig_t* self, int32_t layout);
// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0056E0B0 eax(ecx)
int32_t CLoadSave_Update_0056E0B0(CLoadSave* self);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x0056E330 eax(ecx)
void* PadSample_t_Ctor_0056E330(PadSample_t* self);

extern uint8_t vt_CPeripherals_00667418[];

extern int32_t g_InputEnabled_006B17C4;  // set to 1 when the frontend is left
extern Vec2 g_MouseDelta_0076BE64;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];

extern CPlayer* g_Player_00789490;
extern int32_t g_InputModes_0075B568[2];  // player input mode for each control type
extern int32_t g_ControlType_0075B570;
extern word_t g_InvertLook_0075B574;  // second control setting handed to the player

extern int32_t g_RepeatDelay_0075B590[kNumRepeatButtons];  // 0 or less: no repeat
extern int32_t g_RepeatTimer_0075B5A8[kNumRepeatButtons];
extern int32_t g_RepeatFired_0075B5C0[kNumRepeatButtons];
extern int32_t g_RepeatHeld_0075B5D8[kNumRepeatButtons];

extern uint8_t* g_GameApp_0079E700;  // +0xC: the platform timer
extern int32_t g_IdleTimeout_0075B754;

extern SaveProfile_t* g_SaveProfile_007604B0;
extern PlayerConfig_t g_PlayerConfig_0076E608;
extern uint8_t g_RestoreKeysPending_006A4364;
extern int32_t g_ProfileKeys_007604FC[kNumActions];
extern int32_t g_ActionKeys_0076E1C8[][kNumActions];  // scan code bound to each action, per layout
extern int32_t g_DefaultKeys0_006D03A8[kNumActions];
extern int32_t g_DefaultKeys1_006D0480[kNumActions];

extern int32_t g_0075C9CC;  // blocks menu input while set
extern int32_t g_MenuFrames_00789450;
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_MenuState_006A3DAC;
extern int32_t g_LeftClicked_0075C8F0;   // the mouse is on the left arrow (?)
extern int32_t g_RightClicked_0075C8F4;  // the mouse is on the right arrow (?)
extern int32_t g_Prompt3Clicked_0075C8FC;
extern uint32_t g_LeftRepeat_0075CA14;
extern uint32_t g_RightRepeat_0075CA18;
extern uint32_t g_UpRepeat_0075CA1C;
extern uint32_t g_DownRepeat_0075CA20;

extern int32_t g_SaveRequest_0076B304;
extern CLoadSave g_LoadSave_007605F0;

int32_t IsMenuInputBlocked_005479D0();
void KeyRepeatFilter_00547960(int32_t* pressed, uint32_t* counter);
void ResetKeyBindings_00547F30();
}

// The event of a key, or null when the key is not in the list or input is off.
static const KeyEvent_t* FindKeyEvent(int32_t scanCode)
{
    if (g_InputEnabled_006B17C4 == 0)
        return nullptr;
    for (const KeyEvent_t& event : g_KeyEvents_0076BEA0) {
        if ((scanCode == kKeyLeftShift || scanCode == kKeyRightShift) && event.scanCode == kKeyAnyShift)
            return &event;
        if (event.scanCode == scanCode)
            return &event;
        if (event.scanCode == kNoKey)
            break;
    }
    return nullptr;
}

// True only in the frame the key went down.
static bool WasKeyPressed(int32_t scanCode)
{
    const KeyEvent_t* event = FindKeyEvent(scanCode);
    return event != nullptr && event->pressed != 0;
}

// The mouse bits asked for, or 0 while input is off.
static uint32_t GetMouseBits(uint32_t mask)
{
    if (g_InputEnabled_006B17C4 == 0)
        return 0;
    return g_MouseButtons_0076BE6C & mask;
}

// The pad bits that are down now and were not in the held mask, or 0 while input is off.
static uint32_t GetNewPadBits(uint32_t mask)
{
    if (g_InputEnabled_006B17C4 == 0 || (g_InputState_0076BE7C.heldButtons & mask) != 0)
        return 0;
    return g_InputState_0076BE7C.buttons & mask;
}

// Auto repeat of one menu button: fires when it goes down, then each time its timer reaches the delay.
static int32_t UpdateMenuRepeat(int32_t button, bool down)
{
    if (!down) {
        g_RepeatHeld_0075B5D8[button] = 0;
        g_RepeatFired_0075B5C0[button] = 0;
        return 0;
    }

    int32_t delay = g_RepeatDelay_0075B590[button];
    g_RepeatHeld_0075B5D8[button] = 1;
    bool repeatDue = delay > 0 && g_RepeatTimer_0075B5A8[button] >= delay;
    if (!repeatDue && g_RepeatFired_0075B5C0[button] != 0)
        return 0;
    g_RepeatFired_0075B5C0[button] = 1;
    g_RepeatTimer_0075B5A8[button] = 0;
    return 1;
}

// @fn 0x004B00E0 eax()
extern "C" int32_t IsPadButton8JustPressed_004B00E0()
{
    return g_InputEnabled_006B17C4 != 0 && (g_InputState_0076BE7C.previousButtons & 8) == 0 &&
           (g_InputState_0076BE7C.buttons & 8) != 0;
}

// Returns the "pressed" value of a key's event: 1 only in the first frame.
// @fn 0x004B0110 eax(s0)
extern "C" int32_t GetKeyState_004B0110(int32_t scanCode)
{
    const KeyEvent_t* event = FindKeyEvent(scanCode);
    return event != nullptr ? event->pressed : 0;
}

// @fn 0x004B0180 void()
extern "C" void ClearKeyStates_004B0180()
{
    for (KeyEvent_t& event : g_KeyEvents_0076BEA0) {
        event.scanCode = kNoKey;
        event.pressed = 0;
        event.released = 0;
    }
}

// True while the key is in the event list, that is, held.
// @fn 0x004F7840 eax(s0)
extern "C" int32_t IsKeyDown_004F7840(int32_t scanCode)
{
    return FindKeyEvent(scanCode) != nullptr;
}

// Returns the pad bit itself, not 0/1.
// @fn 0x005151C0 eax()
extern "C" uint32_t Pad_GetButton40000000_005151C0()
{
    if (g_InputEnabled_006B17C4 == 0)
        return 0;
    return g_InputState_0076BE7C.buttons & 0x40000000;
}

// Returns the pad bit itself, not 0/1.
// @fn 0x005151E0 eax()
extern "C" uint32_t Pad_GetButton80000000_005151E0()
{
    if (g_InputEnabled_006B17C4 == 0)
        return 0;
    return g_InputState_0076BE7C.buttons & 0x80000000;
}

// Returns the bits of the mask that are newly down (all of them must have been up).
// @fn 0x0053D5E0 eax(s0)
extern "C" uint32_t Pad_WasPressed_0053D5E0(uint32_t mask)
{
    return GetNewPadBits(mask);
}

// @fn 0x0053D600 eax()
extern "C" uint32_t Pad_WasPressed80_0053D600()
{
    return GetNewPadBits(0x80);
}

// @fn 0x0053D620 eax()
extern "C" uint32_t Mouse_GetFlag10_0053D620()
{
    return GetMouseBits(kMouseRight);
}

// @fn 0x0053D640 eax()
extern "C" uint32_t Mouse_GetFlag800_0053D640()
{
    return GetMouseBits(kMouseWheelUp);
}

// @fn 0x0053D660 eax()
extern "C" uint32_t Mouse_GetFlag1000_0053D660()
{
    return GetMouseBits(kMouseWheelDown);
}

// @fn 0x0053E120 void()
extern "C" void ApplyControlSettingsToPlayer_0053E120()
{
    CPlayer* player = g_Player_00789490;
    if (player == nullptr)
        return;
    CPlayer_SetInputMode_0059A530(player, g_InputModes_0075B568[g_ControlType_0075B570]);
    Sub_00598050(player, g_InvertLook_0075B574);
}

// @fn 0x0053EDB0 eax()
extern "C" int32_t MenuRepeat_Left_0053EDB0()
{
    bool down = FindKeyEvent(kKeyLeft) != nullptr || GetNewPadBits(0x8000) != 0 ||
                GetMouseBits(kMouseLeft) != 0;
    return UpdateMenuRepeat(kRepeatLeft, down);
}

// @fn 0x0053EE50 eax()
extern "C" int32_t MenuRepeat_Right_0053EE50()
{
    bool down = FindKeyEvent(kKeyRight) != nullptr || GetNewPadBits(0x2000) != 0 ||
                GetMouseBits(kMouseRight) != 0;
    return UpdateMenuRepeat(kRepeatRight, down);
}

// @fn 0x0053EEE0 eax()
extern "C" int32_t MenuRepeat_Up_0053EEE0()
{
    bool down = FindKeyEvent(kKeyUp) != nullptr || GetNewPadBits(0x1000) != 0 ||
                GetMouseBits(kMouseWheelUp) != 0;
    return UpdateMenuRepeat(kRepeatUp, down);
}

// @fn 0x0053EF80 eax()
extern "C" int32_t MenuRepeat_Down_0053EF80()
{
    bool down = FindKeyEvent(kKeyDown) != nullptr || GetNewPadBits(0x4000) != 0 ||
                GetMouseBits(kMouseWheelDown) != 0;
    return UpdateMenuRepeat(kRepeatDown, down);
}

// Sets the idle timeout to one minute from now.
// @fn 0x0053F020 void()
extern "C" void ResetIdleTimeout_0053F020()
{
    if (g_GameApp_0079E700 == nullptr)
        return;
    void* timer = AT(void*, g_GameApp_0079E700, 0xC);
    g_IdleTimeout_0075B754 = CallThis<int32_t>(VFUNC(timer, 0x4), timer) + 60000;
}

// @fn 0x0053F1A0 eax()
extern "C" int32_t MenuRepeat_Back_0053F1A0()
{
    bool down = FindKeyEvent(kKeyBackspace) != nullptr || GetNewPadBits(2) != 0;
    return UpdateMenuRepeat(kRepeatBack, down);
}

// Selects the pad layout of the profile, then either resets the key tables to their defaults or,
// once, puts back the keys saved in the profile.
// @fn 0x0053F2E0 void(s0:b)
extern "C" void ApplyControlScheme_0053F2E0(bool keepKeyBindings)
{
    int32_t layout = g_SaveProfile_007604B0->controllerSetup != 0 ? 1 : 0;
    PlayerConfig_t_SelectBindings_005706B0(&g_PlayerConfig_0076E608, layout);
    if (!keepKeyBindings) {
        ResetKeyBindings_00547F30();
        return;
    }

    if (g_RestoreKeysPending_006A4364 != 0) {
        for (int32_t i = 0; i < kNumActions; i++)
            g_ActionKeys_0076E1C8[0][i] = g_ProfileKeys_007604FC[i];
        g_RestoreKeysPending_006A4364 = 0;
    }
}

// @fn 0x00547030 eax()
extern "C" uint32_t Pad_WasPressed40_00547030()
{
    return GetNewPadBits(0x40);
}

// @fn 0x00547050 eax()
extern "C" uint32_t Mouse_GetFlag400_00547050()
{
    return GetMouseBits(0x400);
}

// Mouse movement of this frame, zero while input is off. Returns the caller's result buffer.
// @fn 0x00547070 eax(s0)
extern "C" Vec2* Mouse_GetDelta_00547070(Vec2* result)
{
    if (g_InputEnabled_006B17C4 == 0) {
        result->x = 0.0f;
        result->y = 0.0f;
        return result;
    }
    result->x = g_MouseDelta_0076BE64.x;
    result->y = g_MouseDelta_0076BE64.y;
    return result;
}

// @fn 0x005470C0 eax()
extern "C" uint32_t Mouse_GetFlag2_005470C0()
{
    return GetMouseBits(0x2);
}

// @fn 0x005470E0 eax()
extern "C" uint32_t Mouse_GetFlag8_005470E0()
{
    return GetMouseBits(0x8);
}

// @fn 0x00547100 eax()
extern "C" uint32_t Mouse_GetFlag20_00547100()
{
    return GetMouseBits(0x20);
}

// @fn 0x00547900 eax()
extern "C" int32_t Pad_Pressed40_00547900()
{
    return GetNewPadBits(0x40) != 0;
}

// @fn 0x00547930 eax()
extern "C" int32_t Pad_Pressed80_00547930()
{
    return GetNewPadBits(0x80) != 0;
}

// Thins out a menu command that is on in every frame: lets one through, then drops eight.
// @fn 0x00547960 void(s0,s1)
extern "C" void KeyRepeatFilter_00547960(int32_t* pressed, uint32_t* counter)
{
    if (*pressed == 0) {
        *counter = 0;
        return;
    }

    uint32_t frames = *counter;
    if (frames == 0) {
        *counter = 1;
        *pressed = 1;
    } else if (frames > 7) {
        *counter = 0;
        *pressed = 0;
    } else {
        *counter = frames + 1;
        *pressed = 0;
    }
}

// Unlike the other pad tests this one ignores whether input is on.
// @fn 0x005479B0 eax()
extern "C" int32_t Pad_Pressed200_005479B0()
{
    return (g_InputState_0076BE7C.previousButtons & 0x200) == 0 && (g_InputState_0076BE7C.buttons & 0x200) != 0;
}

// True in the first 30 frames of a menu and while either blocking flag is set.
// @fn 0x005479D0 eax()
extern "C" int32_t IsMenuInputBlocked_005479D0()
{
    return g_0075C9CC != 0 || g_MenuFrames_00789450 < 30 || g_Unknown_0075B0F4 != 0;
}

// Copies the default keys of both layouts.
// @fn 0x00547F30 void()
extern "C" void ResetKeyBindings_00547F30()
{
    for (int32_t i = 0; i < kNumActions; i++) {
        g_ActionKeys_0076E1C8[0][i] = g_DefaultKeys0_006D03A8[i];
        g_ActionKeys_0076E1C8[1][i] = g_DefaultKeys1_006D0480[i];
    }
}

// The left arrow key, or a left click on the menu's left arrow (?).
// @fn 0x00548B80 eax()
extern "C" int32_t Menu_Left_00548B80()
{
    int32_t pressed = 0;
    if (ReturnZero_004E08D0() != 0 || IsMenuInputBlocked_005479D0() != 0)
        return 0;

    if (g_LeftClicked_0075C8F0 != 0 && GetMouseBits(kMouseLeft) != 0)
        pressed = 1;
    g_LeftClicked_0075C8F0 = 0;
    if (WasKeyPressed(kKeyLeft))
        pressed = 1;

    KeyRepeatFilter_00547960(&pressed, &g_LeftRepeat_0075CA14);
    return pressed;
}

// The right arrow key, or a left click on the menu's right arrow (?).
// @fn 0x00548C30 eax()
extern "C" int32_t Menu_Right_00548C30()
{
    int32_t pressed = 0;
    if (ReturnZero_004E08D0() != 0 || IsMenuInputBlocked_005479D0() != 0)
        return 0;

    if (g_RightClicked_0075C8F4 != 0 && GetMouseBits(kMouseLeft) != 0)
        pressed = 1;
    g_RightClicked_0075C8F4 = 0;
    if (WasKeyPressed(kKeyRight))
        pressed = 1;

    KeyRepeatFilter_00547960(&pressed, &g_RightRepeat_0075CA18);
    return pressed;
}

// @fn 0x00548CE0 eax()
extern "C" int32_t Menu_Up_00548CE0()
{
    if (ReturnZero_004E08D0() != 0 || IsMenuInputBlocked_005479D0() != 0)
        return 0;

    int32_t pressed = WasKeyPressed(kKeyUp) ? 1 : 0;
    KeyRepeatFilter_00547960(&pressed, &g_UpRepeat_0075CA1C);
    return pressed;
}

// @fn 0x00548D60 eax()
extern "C" int32_t Menu_Down_00548D60()
{
    if (ReturnZero_004E08D0() != 0 || IsMenuInputBlocked_005479D0() != 0)
        return 0;

    int32_t pressed = WasKeyPressed(kKeyDown) ? 1 : 0;
    KeyRepeatFilter_00547960(&pressed, &g_DownRepeat_0075CA20);
    return pressed;
}

// @fn 0x00548F00 eax()
extern "C" int32_t Menu_PadButton8_00548F00()
{
    return IsMenuInputBlocked_005479D0() == 0 && g_InputEnabled_006B17C4 != 0 &&
           (g_InputState_0076BE7C.previousButtons & 8) == 0 && (g_InputState_0076BE7C.buttons & 8) != 0;
}

// Escape (not in menu state 8), or a left or right click in menu state 15. A click on the third
// prompt only plays the sound here; it does not change the result.
// @fn 0x00548F30 eax()
extern "C" int32_t Menu_Back_00548F30()
{
    int32_t pressed = 0;
    if (IsMenuInputBlocked_005479D0() != 0)
        return 0;

    if (g_MenuState_006A3DAC != 8 && WasKeyPressed(kKeyEscape))
        pressed = 1;
    if (g_MenuState_006A3DAC == 15 && GetMouseBits(kMouseLeft | kMouseRight) != 0)
        pressed = 1;

    if (g_Prompt3Clicked_0075C8FC != 0)
        cDMAudio_PlayFrontEndSound_004C5540(3, -1.0f);
    return pressed;
}

// @fn 0x0056E1D0 eax(ecx,s0:b)
extern "C" CPeripherals* CPeripherals_ScalarDeletingDtor_0056E1D0(CPeripherals* self, uint8_t flags)
{
    self->vtable = (void**)vt_CPeripherals_00667418;
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Runs a requested save or load. Returns 1 when there is none or it has nothing left to do.
// @fn 0x0056E210 eax()
extern "C" int32_t CPeripherals_Update_0056E210()
{
    if (g_SaveRequest_0076B304 != 0 && CLoadSave_Update_0056E0B0(&g_LoadSave_007605F0) != 0)
        return 0;
    return 1;
}

// @fn 0x0056E370 eax(ecx)
extern "C" PadState_t* PadState_t_Ctor_0056E370(PadState_t* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x108) = 0.0f;
    AT(float, self, 0x10C) = 0.0f;
    for (float& value : self->samples)
        value = 0.0f;

    PadSampleBlock* blocks = &AT(PadSampleBlock, self, 0x390);
    for (int32_t i = 0; i < kNumPadSampleBlocks; i++) {
        VectorConstructorIterator_004149D0(blocks[i].samples, sizeof(PadSample_t), 20,
                                           (void*)PadSample_t_Ctor_0056E330);
    }

    for (float& value : self->tailSamples)
        value = 0.0f;
    return self;
}
