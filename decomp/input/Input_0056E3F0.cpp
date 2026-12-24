// Keyboard, mouse and pad input: DirectInput set-up, key events, button tests, the player's
// action bindings and the mouse gestures used by executions.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CPad.h"
#include "mh2/classes/CPadManager.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/PlayerConfig_t.h"

typedef uint16_t wchar16;

static const int32_t kNumKeyEvents = 10;
static const int32_t kNumActions = 54;
static const int32_t kNumKeyNames = 255;
static const int32_t kNoKey = 0xFF;
static const int32_t kBindingLayoutWords = 2 * kNumActions;  // modes, then masks

// DirectInput scan codes
static const int32_t kKeyEscape = 0x01;
static const int32_t kKeyEnter = 0x1C;
static const int32_t kKeySpace = 0x39;

// DirectInput's DIPROPDWORD
struct DeviceProperty {
    uint32_t size;
    uint32_t headerSize;
    uint32_t object;
    uint32_t how;
    uint32_t data;
};
MH2_SIZE(DeviceProperty, 0x14);

// Byte offsets in the vtables of IDirectInput8 and IDirectInputDevice8
enum {
    kRelease = 0x08,
    kInput_CreateDevice = 0x0C,
    kDevice_SetProperty = 0x18,
    kDevice_Acquire = 0x1C,
    kDevice_Unacquire = 0x20,
    kDevice_SetDataFormat = 0x2C,
    kDevice_SetCooperativeLevel = 0x34,
};

// Flags of SetCooperativeLevel
enum { kExclusive = 1, kNonExclusive = 2, kForeground = 4 };

extern "C" {
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00408620 eax()
void* DXUTGetHWND_00408620();
// @abi 0x00547D30 eax()
int32_t SaveProfile_t_GetLookX_00547D30();
// @abi 0x00547D40 eax()
int32_t SaveProfile_t_GetLookY_00547D40();
// @abi 0x004B0110 eax(s0)
int32_t GetKeyState_004B0110(int32_t scanCode);
// @abi 0x0056B730 eax(ecx,s0,s1)
const wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t a2);
void PrintUntilNull_00543410(const wchar16* text, int32_t measureMode);
void TextScript_SkipToken_0053F310();
void InputState_t_ClearSticks_0056F380(InputState_t* self);
void* imp_GetModuleHandleW(const wchar16* name);
int32_t imp_DirectInput8Create(void* instance, uint32_t version, const void* interfaceId, void** out, void* outer);

extern uint8_t vt_CPad_00667420[];
extern uint8_t vt_CPadManager_00667428[];

extern uint8_t g_PadHistory0_0076B3A8[0x270];  // newest
extern uint8_t g_PadHistory1_0076B618[0x270];
extern uint8_t g_PadHistory2_0076B8B0[0x270];  // oldest

extern int32_t g_CheatFlag_0076BE48;
extern uint8_t g_CheatFlag_0076BE50;
extern CPlayer* g_Player_00789490;

extern int32_t g_InputEnabled_006B17C4;  // set to 1 when the frontend is left
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];
extern int32_t g_ScreenWidth_0075C9B4;
extern int32_t g_ScreenHeight_0075C9B8;

extern void* g_Mouse_0076BE58;        // IDirectInputDevice8
extern void* g_DirectInput_0076BE5C;  // IDirectInput8
extern void* g_Keyboard_0076BE60;     // IDirectInputDevice8
extern uint8_t g_GuidSysKeyboard_0066F7BC[];
extern uint8_t g_GuidSysMouse_0066F7CC[];
extern uint8_t g_IidDirectInput8_0066F81C[];
extern uint8_t g_MouseDataFormat_0066FA1C[];
extern uint8_t g_KeyboardDataFormat_0066FC24[];

extern int32_t g_ControlLayout_007605E0;
extern int32_t g_ActionKeys_0076E1C8[][kNumActions];  // scan code bound to each action, per layout
extern const char* g_KeyNames_006B1958[kNumKeyNames];  // text keys, from scan code 1 (KEYESC)
extern const char* g_ActionNames_006991F0[kNumActions];
extern CText g_GlobalText_0075FC9C;
extern const char* g_ScriptCursor_0075B0E0;

extern MouseGesture_t* g_MouseGesture_0076DF58;
}

// @fn 0x0056E3F0 eax(ecx,s0:b)
extern "C" CPad* CPad_ScalarDeletingDtor_0056E3F0(CPad* self, uint8_t flags)
{
    self->vtable = (void**)vt_CPad_00667420;
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// @fn 0x0056E410 eax(ecx,s0:b)
extern "C" CPadManager* CPadManager_ScalarDeletingDtor_0056E410(CPadManager* self, uint8_t flags)
{
    self->vtable = (void**)vt_CPadManager_00667428;
    AT(void**, self, 0x4) = (void**)vt_CPad_00667420;  // the CPad inside
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Moves the two newest pad records one step back in the history.
// @fn 0x0056E440 void()
extern "C" void ShiftPadHistory_0056E440()
{
    memcpy(g_PadHistory2_0076B8B0, g_PadHistory1_0076B618, sizeof(g_PadHistory1_0076B618));
    memcpy(g_PadHistory1_0076B618, g_PadHistory0_0076B3A8, sizeof(g_PadHistory0_0076B3A8));
}

// Puts player flag 8 back after a level (re)load when either cheat is on.
// @fn 0x0056F1B0 void()
extern "C" void ApplyCheatsToPlayer_0056F1B0()
{
    if (g_CheatFlag_0076BE48 != 0)
        g_Player_00789490->playerFlags |= 8;
    if (g_CheatFlag_0076BE50 != 0)
        g_Player_00789490->playerFlags |= 8;
}

// Removes one key event: later ones move down and the last becomes empty.
// @fn 0x0056F1E0 void(s0)
extern "C" void RemoveKeyEvent_0056F1E0(int32_t index)
{
    const int32_t last = kNumKeyEvents - 1;
    for (int32_t i = index; i < last; i++)
        g_KeyEvents_0076BEA0[i] = g_KeyEvents_0076BEA0[i + 1];

    g_KeyEvents_0076BEA0[last].scanCode = kNoKey;
    g_KeyEvents_0076BEA0[last].pressed = 0;
    g_KeyEvents_0076BEA0[last].released = 0;
}

// The profile's look X value over the screen width.
// @fn 0x0056F230 st0()
extern "C" float GetMouseXFraction_0056F230()
{
    int32_t lookX = SaveProfile_t_GetLookX_00547D30();
    return (float)((double)lookX / ((double)g_ScreenWidth_0075C9B4 - 1.0));
}

// The profile's look Y value over the screen height.
// @fn 0x0056F260 st0()
extern "C" float GetMouseYFraction_0056F260()
{
    int32_t lookY = SaveProfile_t_GetLookY_00547D40();
    return (float)((double)lookY / ((double)g_ScreenHeight_0075C9B8 - 1.0));
}

// @fn 0x0056F290 void(s0,s1)
extern "C" void ClearInts_0056F290(int32_t* values, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++)
        values[i] = 0;
}

// True when any key went down this frame.
// @fn 0x0056F2B0 eax()
extern "C" int32_t IsAnyKeyPressed_0056F2B0()
{
    if (g_InputEnabled_006B17C4 != 0) {
        for (const KeyEvent_t& event : g_KeyEvents_0076BEA0) {
            if (event.pressed != 0)
                return 1;
        }
    }
    return 0;
}

// Left mouse button, or the first of enter, space and escape in the key list. Works in the frontend too.
// @fn 0x0056F2E0 eax()
extern "C" int32_t IsSkipPressed_0056F2E0()
{
    if (g_MouseButtons_0076BE6C & 1)
        return 1;

    for (const KeyEvent_t& event : g_KeyEvents_0076BEA0) {
        if (event.scanCode == kKeyEnter || event.scanCode == kKeySpace || event.scanCode == kKeyEscape)
            return event.pressed;
        if (event.scanCode == kNoKey)
            break;
    }
    return 0;
}

// True while every button of the mask is down.
// @fn 0x0056F330 al(s0)
extern "C" bool IsButtonDown_0056F330(uint32_t mask)
{
    if (g_InputEnabled_006B17C4 == 0)
        return false;
    return (g_InputState_0076BE7C.buttons & mask) == mask;
}

// True when every button of the mask is down and they were not all down before.
// @fn 0x0056F350 al(s0)
extern "C" bool IsButtonPressed_0056F350(uint32_t mask)
{
    if (g_InputEnabled_006B17C4 == 0)
        return false;
    if ((g_InputState_0076BE7C.previousButtons & mask) == mask)
        return false;
    return IsButtonDown_0056F330(mask);
}

// Creates the keyboard device with a 32-event buffer. Returns 0 or the failing HRESULT.
// @fn 0x0056F420 eax()
extern "C" int32_t CreateKeyboard_0056F420()
{
    int32_t result = CallStd<int32_t>(VFUNC(g_DirectInput_0076BE5C, kInput_CreateDevice), g_DirectInput_0076BE5C,
                                      (void*)g_GuidSysKeyboard_0066F7BC, &g_Keyboard_0076BE60, (void*)nullptr);
    if (result < 0)
        return result;

    result = CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kDevice_SetDataFormat), g_Keyboard_0076BE60,
                              (void*)g_KeyboardDataFormat_0066FC24);
    if (result < 0)
        return result;

    void* setCooperativeLevel = VFUNC(g_Keyboard_0076BE60, kDevice_SetCooperativeLevel);
    void* window = DXUTGetHWND_00408620();
    result = CallStd<int32_t>(setCooperativeLevel, g_Keyboard_0076BE60, window, (uint32_t)(kForeground | kNonExclusive));
    if (result < 0)
        return result;

    DeviceProperty bufferSize = {sizeof(DeviceProperty), 0x10, 0, 0, 32};
    void* const propBufferSize = (void*)(uintptr_t)1;  // DIPROP_BUFFERSIZE
    CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kDevice_SetProperty), g_Keyboard_0076BE60, propBufferSize, &bufferSize);
    CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kDevice_Acquire), g_Keyboard_0076BE60);
    return 0;
}

// @fn 0x0056F4D0 void()
extern "C" void ReleaseKeyboard_0056F4D0()
{
    if (g_Keyboard_0076BE60 != nullptr) {
        CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kDevice_Unacquire), g_Keyboard_0076BE60);
        CallStd<int32_t>(VFUNC(g_Keyboard_0076BE60, kRelease), g_Keyboard_0076BE60);
        g_Keyboard_0076BE60 = nullptr;
    }
}

// @fn 0x0056F500 void()
extern "C" void ReleaseMouse_0056F500()
{
    if (g_Mouse_0076BE58 != nullptr) {
        CallStd<int32_t>(VFUNC(g_Mouse_0076BE58, kDevice_Unacquire), g_Mouse_0076BE58);
        if (g_Mouse_0076BE58 != nullptr) {
            CallStd<int32_t>(VFUNC(g_Mouse_0076BE58, kRelease), g_Mouse_0076BE58);
            g_Mouse_0076BE58 = nullptr;
        }
    }
}

// Returns 0 or the failing HRESULT.
// @fn 0x0056F530 eax()
extern "C" int32_t CreateDirectInput_0056F530()
{
    const uint32_t directInputVersion = 0x800;
    int32_t result = imp_DirectInput8Create(imp_GetModuleHandleW(nullptr), directInputVersion,
                                            g_IidDirectInput8_0066F81C, &g_DirectInput_0076BE5C, nullptr);
    return result < 0 ? result : 0;
}

// Follows a cheat code typed one key at a time. `progress` holds a flag for each key already
// hit; a wrong key clears them all. Returns 1 once the whole sequence has been typed.
// @fn 0x0056F8E0 eax(s0,s1,s2)
extern "C" int32_t CheckKeySequence_0056F8E0(const int32_t* keys, int32_t* progress, uint32_t count)
{
    uint32_t next = 0;
    while (next < count && progress[next] != 0)
        next++;
    if (next >= count)
        return 1;

    if (GetKeyState_004B0110(keys[next]) != 0) {
        progress[next] = 1;
        return 0;
    }
    if (IsAnyKeyPressed_0056F2B0() != 0) {
        for (uint32_t i = 0; i < count; i++)
            progress[i] = 0;
    }
    return 0;
}

// Makes the held mask of the global input state equal to the buttons now down.
// @fn 0x0056F950 void()
extern "C" void InputState_t_ResetReleasedMask_0056F950()
{
    g_InputState_0076BE7C.heldButtons = g_InputState_0076BE7C.buttons;
}

// @fn 0x0056F960 eax(ecx)
extern "C" InputState_t* InputState_t_Ctor_0056F960(InputState_t* self)
{
    self->moveX = 0.0f;
    self->moveY = 0.0f;
    self->lookX = 0.0f;
    self->lookY = 0.0f;
    self->mouseX = 0.0f;
    self->mouseY = 0.0f;
    InputState_t_ClearSticks_0056F380(self);
    self->buttons = 0;
    self->previousButtons = 0;
    self->heldButtons = 0;
    return self;
}

// Creates the mouse device. It gives up silently when a step fails.
static void CreateMouse()
{
    if (CallStd<int32_t>(VFUNC(g_DirectInput_0076BE5C, kInput_CreateDevice), g_DirectInput_0076BE5C,
                         (void*)g_GuidSysMouse_0066F7CC, &g_Mouse_0076BE58, (void*)nullptr) < 0)
        return;
    if (CallStd<int32_t>(VFUNC(g_Mouse_0076BE58, kDevice_SetDataFormat), g_Mouse_0076BE58,
                         (void*)g_MouseDataFormat_0066FA1C) < 0)
        return;

    void* setCooperativeLevel = VFUNC(g_Mouse_0076BE58, kDevice_SetCooperativeLevel);
    void* window = DXUTGetHWND_00408620();
    if (CallStd<int32_t>(setCooperativeLevel, g_Mouse_0076BE58, window, (uint32_t)(kForeground | kExclusive)) < 0)
        return;
    CallStd<int32_t>(VFUNC(g_Mouse_0076BE58, kDevice_Acquire), g_Mouse_0076BE58);
}

// The results of the three steps are ignored, as in the original.
// @fn 0x0056F990 void()
extern "C" void InitInput_0056F990()
{
    CreateDirectInput_0056F530();
    CreateKeyboard_0056F420();
    CreateMouse();
}

// @fn 0x0056F9A0 void()
extern "C" void ShutdownInput_0056F9A0()
{
    ReleaseKeyboard_0056F4D0();
    ReleaseMouse_0056F500();
    if (g_DirectInput_0076BE5C != nullptr) {
        CallStd<int32_t>(VFUNC(g_DirectInput_0076BE5C, kRelease), g_DirectInput_0076BE5C);
        g_DirectInput_0076BE5C = nullptr;
    }
}

// Enables every action.
// @fn 0x0056FEC0 void(ecx)
extern "C" void PlayerConfig_t_SetActionsEnabled_0056FEC0(PlayerConfig_t* self)
{
    memset(self->actionEnabled, 1, sizeof(self->actionEnabled));
}

// Prints (or measures) the name of the key bound to an action in the current control layout.
// @fn 0x0041EF6C void(s0,s1)
extern "C" void PlayerConfig_t_DrawKeyName_0041EF6C(int32_t action, int32_t measureMode)
{
    int32_t scanCode = g_ActionKeys_0076E1C8[g_ControlLayout_007605E0][action];
    // An unbound action (0) would read the word before the table, as in the original.
    const char* textKey = g_KeyNames_006B1958[scanCode - 1];
    PrintUntilNull_00543410(CText_GetText_0056B730(&g_GlobalText_0075FC9C, textKey, 0), measureMode);
}

// Tests an action's buttons: held down, or (held false) pressed just now. Mode 1 needs all the
// buttons of the mask, modes 0 and 2 any of them; in other modes the action never fires.
// @fn 0x0056FF20 al(ecx,s0,s1:b)
extern "C" bool PlayerConfig_t_IsActionActive_0056FF20(PlayerConfig_t* self, int32_t action, bool held)
{
    int32_t mode = self->actionMode[action];
    uint32_t mask = self->actionMask[action];

    if (mode == 1)
        return held ? IsButtonDown_0056F330(mask) : IsButtonPressed_0056F350(mask);
    if (mode != 0 && mode != 2)
        return false;

    if (g_InputEnabled_006B17C4 == 0)
        return false;
    const InputState_t& input = g_InputState_0076BE7C;
    uint32_t blocked = held ? input.heldButtons : input.previousButtons;
    return (blocked & mask) == 0 && (input.buttons & mask) != 0;
}

// @fn 0x00570000 void(ecx)
extern "C" void PlayerConfig_t_ClearBindings_00570000(PlayerConfig_t* self)
{
    for (uint32_t& mask : self->actionMask)
        mask = 0;
}

// Index of a key name such as "KEYESC" (scan code minus 1), or 255 when unknown.
// @fn 0x00570040 eax(s0)
extern "C" int32_t PlayerConfig_t_FindKeyByName_00570040(const char* name)
{
    int32_t index = 0;
    while (index < kNumKeyNames && strcmp(name, g_KeyNames_006B1958[index]) != 0)
        index++;
    return index;
}

// Reads an action name from the script and returns its number, or 54 when unknown.
// @fn 0x005700A0 eax()
extern "C" int32_t PlayerConfig_t_ParseActionName_005700A0()
{
    char name[128];
    sscanf(g_ScriptCursor_0075B0E0, "%s", name);
    TextScript_SkipToken_0053F310();

    int32_t action = 0;
    while (action < kNumActions && strcmp(name, g_ActionNames_006991F0[action]) != 0)
        action++;
    return action;
}

// Makes one of the two saved layouts the current bindings.
// @fn 0x005706B0 void(ecx,s0)
extern "C" void PlayerConfig_t_SelectBindings_005706B0(PlayerConfig_t* self, int32_t layout)
{
    const int32_t* saved = self->savedBindings + layout * kBindingLayoutWords;
    memcpy(self->actionMode, saved, sizeof(self->actionMode));
    memcpy(self->actionMask, saved + kNumActions, sizeof(self->actionMask));
}

// @fn 0x00594170 void(ecx,s0,s1)
extern "C" void MouseGesture_t_SetParams_00594170(MouseGesture_t* self, float sampleCount, float threshold)
{
    self->sampleCount = (int32_t)(int64_t)sampleCount;
    self->threshold = threshold;
}

// Sets the gesture to wait for and forgets any earlier match.
// @fn 0x005941B0 void(ecx,s0)
extern "C" void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture)
{
    self->gesture = gesture;
    self->matched = false;
    AT(uint8_t, self, 0x5) = 0;
    AT(uint8_t, self, 0x6) = 0;
    AT(int32_t, self, 0x8) = 0;
    AT(int32_t, self, 0x1F4) = 0;
}

// @fn 0x005941D0 void(ecx)
extern "C" void MouseGesture_t_ClearSamples_005941D0(MouseGesture_t* self)
{
    for (int32_t i = 0; i < 60; i++) {
        self->deltaX[i] = 0.0f;
        self->deltaY[i] = 0.0f;
    }
    self->sumNegativeX = 0.0f;
    self->sumPositiveX = 0.0f;
    self->sumNegativeY = 0.0f;
    self->sumPositiveY = 0.0f;
    self->totalMovement = 0.0f;
}

// Frees the single instance. The pointer is left dangling, as in the original.
// @fn 0x005943D0 void()
extern "C" void MouseGesture_t_Destroy_005943D0()
{
    if (g_MouseGesture_0076DF58 != nullptr)
        Mem_Free_00580EF0(g_MouseGesture_0076DF58);
}

// @fn 0x005943F0 eax(ecx)
extern "C" MouseGesture_t* MouseGesture_t_Ctor_005943F0(MouseGesture_t* self)
{
    self->threshold = 200.0f;
    self->sampleCount = 25;
    MouseGesture_t_SetGesture_005941B0(self, 0);
    MouseGesture_t_ClearSamples_005941D0(self);
    return self;
}

// Returns the single instance, creating it on first use (null when out of memory).
// @fn 0x00594420 eax()
extern "C" MouseGesture_t* MouseGesture_t_GetInstance_00594420()
{
    if (g_MouseGesture_0076DF58 == nullptr) {
        void* memory = Mem_Alloc_00580ED0(sizeof(MouseGesture_t));
        g_MouseGesture_0076DF58 = memory != nullptr ? MouseGesture_t_Ctor_005943F0((MouseGesture_t*)memory) : nullptr;
    }
    return g_MouseGesture_0076DF58;
}

// True for gestures 7 to 9: mouse movements kept up over time, which set byte 6 while they last.
// Gestures 1 to 6 are done once and set `matched`.
// @fn 0x00594660 eax(ecx)
extern "C" int32_t MouseGesture_t_IsContinuousGesture_00594660(MouseGesture_t* self)
{
    return self->gesture == 7 || self->gesture == 9 || self->gesture == 8;
}

// True when button 0x80 is down and was not before.
// @fn 0x00597E60 eax()
extern "C" int32_t IsButton80JustPressed_00597E60()
{
    const uint32_t button = 0x80;
    return g_InputEnabled_006B17C4 != 0 && (g_InputState_0076BE7C.previousButtons & button) == 0 &&
           (g_InputState_0076BE7C.buttons & button) != 0;
}

// The four tests below return the mouse button bit itself (not 0/1), or 0 in the frontend.
static uint32_t TestMouseButton(uint32_t bit)
{
    if (g_InputEnabled_006B17C4 == 0)
        return 0;
    return g_MouseButtons_0076BE6C & bit;
}

// @fn 0x00597E90 eax()
extern "C" uint32_t IsButton80Down_00597E90()
{
    return TestMouseButton(0x80);
}

// @fn 0x00597EB0 eax()
extern "C" uint32_t IsButton200Down_00597EB0()
{
    return TestMouseButton(0x200);
}

// @fn 0x00597ED0 eax()
extern "C" uint32_t IsButton4Down_00597ED0()
{
    return TestMouseButton(0x4);
}

// @fn 0x00597EF0 eax()
extern "C" uint32_t IsButton40Down_00597EF0()
{
    return TestMouseButton(0x40);
}
