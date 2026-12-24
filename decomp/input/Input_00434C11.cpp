// The input state's event handler, the per-frame mouse update that feeds it, and the parser of
// the ZOOMHEAD_ settings (the close-up camera on a head).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/PlayerConfig_t.h"
#include "mh2/classes/String_t.h"

static const int32_t kNumKeyEvents = 10;
static const int32_t kNoKey = 0xFF;
static const int32_t kKeyNumpad5 = 0x4C;  // DirectInput scan code; stands in for scan code 0

// Events of InputState_t_HandleEvent, with what their data is
enum {
    kEventLeftStick = 0,   // float x, y
    kEventRightStick = 1,  // float x, y
    kEventPadButtons = 2,  // the button bits are in the second word
    kEventMouseLeftDown = 5,
    kEventMouseLeftUp = 6,
    kEventMouseMiddleDown = 7,
    kEventMouseMiddleUp = 8,
    kEventMouseRightDown = 9,
    kEventMouseRightUp = 10,
    kEventMouse4Down = 11,
    kEventMouse4Up = 12,
    kEventMouse5Down = 13,
    kEventMouse5Up = 14,
    kEventMouseMove = 15,  // MouseMoveEvent
    kEventWheelUp = 16,
    kEventWheelDown = 17,
    kEventKeyDown = 18,  // int32_t scan code
    kEventKeyUp = 19,    // int32_t scan code
    kEventClearSticks = 20,
};

// Bits of InputState_t::buttons set from the sticks
enum : uint32_t {
    kPadLeftStickYHigh = 0x10000,
    kPadLeftStickYLow = 0x20000,
    kPadLeftStickXLow = 0x40000,
    kPadLeftStickXHigh = 0x80000,
    kPadRightStickYHigh = 0x100000,
    kPadRightStickYLow = 0x200000,
    kPadRightStickXLow = 0x400000,
    kPadRightStickXHigh = 0x800000,
    kPadLeftStickMoved = 0x40000000,
    kPadRightStickMoved = 0x80000000,
};

// Bits of g_MouseButtons: each button has "pressed this frame" and, one bit up, "held"
enum : uint32_t {
    kMouseLeftPressed = 0x1,
    kMouseLeftHeld = 0x2,
    kMouseMiddlePressed = 0x4,
    kMouseMiddleHeld = 0x8,
    kMouseRightPressed = 0x10,
    kMouseRightHeld = 0x20,
    kMouse4Pressed = 0x40,
    kMouse4Held = 0x80,
    kMouse5Pressed = 0x100,
    kMouse5Held = 0x200,
    kMouseMoved = 0x400,
    kMouseWheelUp = 0x800,
    kMouseWheelDown = 0x1000,
};

// Byte offsets in the vtable of IDirectInputDevice8
enum { kDevice_Acquire = 0x1C, kDevice_GetDeviceState = 0x24 };

static const int32_t kDirectInputErrorInputLost = (int32_t)0x8007001E;  // DIERR_INPUTLOST

struct MouseMoveEvent {
    float unused[2];
    float x;
    float y;
};
MH2_SIZE(MouseMoveEvent, 0x10);

// DirectInput's DIMOUSESTATE2
struct MouseState {
    int32_t x;
    int32_t y;
    int32_t wheel;
    uint8_t buttons[8];  // bit 7 set while down: left, right, middle, ...
};
MH2_SIZE(MouseState, 0x14);

extern "C" {
// @abi 0x0056F0A0 void()
void CheckCheatKeys_0056F0A0();
// @abi 0x0056F390 void(ecx)
void InputState_t_ConsumeButtons_0056F390(InputState_t* self);
// @abi 0x0056F380 void(ecx)
void InputState_t_ClearSticks_0056F380(InputState_t* self);
// @abi 0x0056F230 st0()
float GetMouseXFraction_0056F230();
// @abi 0x0056F260 st0()
float GetMouseYFraction_0056F260();
// @abi 0x00547D50 eax()
word_t SaveProfile_t_GetTargetX_00547D50();
// @abi 0x00547D60 eax()
word_t SaveProfile_t_GetTargetY_00547D60();
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);

extern int32_t g_InputEnabled_006B17C4;  // set to 1 when the frontend is left
extern void* g_Mouse_0076BE58;           // IDirectInputDevice8
extern Vec2 g_MouseDelta_0076BE64;       // this frame's movement, scaled by the look sensitivity
extern uint32_t g_MouseButtons_0076BE6C;
extern Vec2 g_MouseMove_0076BE70;  // the movement in mouse units, until added to the target position
extern InputState_t g_InputState_0076BE7C;
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];
extern MouseState g_PreviousMouseState_0076BF18;
extern int32_t g_ScreenWidth_0075C9B4;
extern int32_t g_ScreenHeight_0075C9B8;
}

// Marks a mouse button as pressed and held, unless it was held already.
static void PressMouseButton(uint32_t pressed, uint32_t held)
{
    if ((g_MouseButtons_0076BE6C & held) == 0)
        g_MouseButtons_0076BE6C |= pressed | held;
}

static void ReleaseMouseButton(uint32_t pressed, uint32_t held)
{
    g_MouseButtons_0076BE6C &= ~(pressed | held);
}

// Applies one input event (sticks, pad buttons, mouse or keyboard) to the global input state.
// @fn 0x00434C11 void(s0,s1)
extern "C" void InputState_t_HandleEvent_00434C11(int32_t event, const void* data)
{
    InputState_t& input = g_InputState_0076BE7C;

    if (g_InputEnabled_006B17C4 != 0)
        CheckCheatKeys_0056F0A0();

    switch (event) {
    case kEventLeftStick: {
        const float* stick = (const float*)data;
        input.moveX = stick[0];
        input.buttons |= kPadLeftStickMoved;
        input.moveY = stick[1];

        if (input.moveX < -0.5f)
            input.buttons |= kPadLeftStickXLow;
        else if (input.moveX > 0.5f)
            input.buttons |= kPadLeftStickXHigh;

        if (input.moveY < -0.5f)
            input.buttons |= kPadLeftStickYLow;
        else if (input.moveY > 0.5f)
            input.buttons |= kPadLeftStickYHigh;
        break;
    }

    case kEventRightStick: {
        const float* stick = (const float*)data;
        input.lookX = stick[0];
        input.buttons |= kPadRightStickMoved;
        input.lookY = stick[1];

        if (input.lookX < -0.5f)
            input.buttons |= kPadRightStickXLow;
        else if (input.lookX > 0.5f)
            input.buttons |= kPadRightStickXHigh;

        if (input.lookY < -0.5f)
            input.buttons |= kPadRightStickYLow;
        else if (input.lookY > 0.5f)
            input.buttons |= kPadRightStickYHigh;
        break;
    }

    case kEventPadButtons:
        InputState_t_ConsumeButtons_0056F390(&input);
        input.buttons = ((const uint32_t*)data)[1];
        break;

    case kEventMouseLeftDown:
        PressMouseButton(kMouseLeftPressed, kMouseLeftHeld);
        break;
    case kEventMouseLeftUp:
        ReleaseMouseButton(kMouseLeftPressed, kMouseLeftHeld);
        break;
    case kEventMouseMiddleDown:
        PressMouseButton(kMouseMiddlePressed, kMouseMiddleHeld);
        break;
    case kEventMouseMiddleUp:
        ReleaseMouseButton(kMouseMiddlePressed, kMouseMiddleHeld);
        break;
    case kEventMouseRightDown:
        PressMouseButton(kMouseRightPressed, kMouseRightHeld);
        break;
    case kEventMouseRightUp:
        ReleaseMouseButton(kMouseRightPressed, kMouseRightHeld);
        break;
    case kEventMouse4Down:
        PressMouseButton(kMouse4Pressed, kMouse4Held);
        break;
    case kEventMouse4Up:
        ReleaseMouseButton(kMouse4Pressed, kMouse4Held);
        break;
    case kEventMouse5Down:
        PressMouseButton(kMouse5Pressed, kMouse5Held);
        break;
    case kEventMouse5Up:
        ReleaseMouseButton(kMouse5Pressed, kMouse5Held);
        break;

    case kEventMouseMove: {
        const MouseMoveEvent* move = (const MouseMoveEvent*)data;
        g_MouseMove_0076BE70.x = move->x;
        g_MouseMove_0076BE70.y = move->y;
        g_MouseDelta_0076BE64.x =
            (float)(((double)GetMouseXFraction_0056F230() * 0.5 + 0.07999999821186066) * move->x);
        g_MouseDelta_0076BE64.y =
            (float)(((double)GetMouseYFraction_0056F260() * 0.5 + 0.07999999821186066) * move->y);
        g_MouseButtons_0076BE6C |= kMouseMoved;
        break;
    }

    case kEventWheelUp:
        g_MouseButtons_0076BE6C |= kMouseWheelUp;
        break;
    case kEventWheelDown:
        g_MouseButtons_0076BE6C |= kMouseWheelDown;
        break;

    case kEventKeyDown: {
        int32_t scanCode = *(const int32_t*)data;
        if (scanCode == 0)
            scanCode = kKeyNumpad5;
        for (KeyEvent_t& key : g_KeyEvents_0076BEA0) {
            if (key.scanCode == scanCode)
                return;
            if (key.scanCode == kNoKey) {
                key.scanCode = scanCode;
                key.pressed = 1;
                return;
            }
        }
        break;
    }

    case kEventKeyUp: {
        int32_t scanCode = *(const int32_t*)data;
        if (scanCode == 0)
            scanCode = kKeyNumpad5;
        for (KeyEvent_t& key : g_KeyEvents_0076BEA0) {
            if (key.scanCode == scanCode) {
                key.released = 1;
                return;
            }
        }
        break;
    }

    case kEventClearSticks:
        InputState_t_ClearSticks_0056F380(&input);
        break;
    }
}

// Reads the mouse: turns last frame's presses into holds, sends events for what changed, and
// moves the target position (-1 to 1 on both axes) by the mouse movement.
// @fn 0x0056F9D0 void()
extern "C" void UpdateMouse_0056F9D0()
{
    uint32_t buttons = g_MouseButtons_0076BE6C;
    if (buttons & kMouseLeftPressed)
        buttons = (buttons & ~kMouseLeftPressed) | kMouseLeftHeld;
    if (buttons & kMouseMiddlePressed)
        buttons = (buttons & ~kMouseMiddlePressed) | kMouseMiddleHeld;
    if (buttons & kMouseRightPressed)
        buttons = (buttons & ~kMouseRightPressed) | kMouseRightHeld;
    if (buttons & kMouse4Pressed)
        buttons = (buttons & ~kMouse4Pressed) | kMouse4Held;
    if (buttons & kMouse5Pressed)
        buttons = (buttons & ~kMouse5Pressed) | kMouse5Held;
    g_MouseButtons_0076BE6C = buttons & ~(kMouseMoved | kMouseWheelUp | kMouseWheelDown);
    g_MouseDelta_0076BE64.x = 0.0f;
    g_MouseDelta_0076BE64.y = 0.0f;

    if (g_Mouse_0076BE58 == nullptr)
        return;

    MouseState state = {};
    int32_t result = CallStd<int32_t>(VFUNC(g_Mouse_0076BE58, kDevice_GetDeviceState), g_Mouse_0076BE58,
                                      (uint32_t)sizeof(MouseState), &state);
    if (result < 0) {
        do {
            result = CallStd<int32_t>(VFUNC(g_Mouse_0076BE58, kDevice_Acquire), g_Mouse_0076BE58);
        } while (result == kDirectInputErrorInputLost);
        return;
    }

    if (state.x != 0 || state.y != 0) {
        MouseMoveEvent move;  // the first two words are left unset, as in the original
        move.x = (float)state.x;
        move.y = (float)state.y;
        InputState_t_HandleEvent_00434C11(kEventMouseMove, &move);
    }

    if (state.wheel > 0)
        InputState_t_HandleEvent_00434C11(kEventWheelUp, nullptr);
    else if (state.wheel < 0)
        InputState_t_HandleEvent_00434C11(kEventWheelDown, nullptr);

    // DirectInput's button order: left, right, middle. Buttons 4 and 5 are never sent.
    const int32_t downEvents[3] = {kEventMouseLeftDown, kEventMouseRightDown, kEventMouseMiddleDown};
    const int32_t upEvents[3] = {kEventMouseLeftUp, kEventMouseRightUp, kEventMouseMiddleUp};
    for (int32_t i = 0; i < 3; i++) {
        bool down = (state.buttons[i] & 0x80) != 0;
        bool wasDown = (g_PreviousMouseState_0076BF18.buttons[i] & 0x80) != 0;
        if (down != wasDown)
            InputState_t_HandleEvent_00434C11(down ? downEvents[i] : upEvents[i], nullptr);
    }
    g_PreviousMouseState_0076BF18 = state;

    InputState_t& input = g_InputState_0076BE7C;
    int32_t targetX = (int32_t)SaveProfile_t_GetTargetX_00547D50();
    float fractionX = (float)((double)targetX / ((double)g_ScreenWidth_0075C9B4 - 1.0));
    input.mouseX = (float)((double)fractionX * 0.0625 * 0.0625 * g_MouseMove_0076BE70.x + input.mouseX);

    int32_t targetY = (int32_t)SaveProfile_t_GetTargetY_00547D60();
    float fractionY = (float)((double)targetY / ((double)g_ScreenHeight_0075C9B8 - 1.0));
    input.mouseY = (float)(input.mouseY - (double)fractionY * 0.0625 * 0.0625 * g_MouseMove_0076BE70.y);

    g_MouseMove_0076BE70.x = 0.0f;
    g_MouseMove_0076BE70.y = 0.0f;

    if (input.mouseX > 1.0f)
        input.mouseX = 1.0f;
    else if (input.mouseX < -1.0f)
        input.mouseX = -1.0f;

    if (input.mouseY > 1.0f)
        input.mouseY = 1.0f;
    else if (input.mouseY < -1.0f)
        input.mouseY = -1.0f;
}

// Reads the value of one ZOOMHEAD_ setting; false when the key is not one of them.
// The key is passed by value, so it is destroyed here.
// @fn 0x00570180 al(ecx,s0,s1:2)
extern "C" bool PlayerConfig_t_ParseZoomHeadSetting_00570180(PlayerConfig_t* self, CIniFileHandler* ini, String_t key)
{
    bool known = true;

    if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_CAM_DIST")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadCamDist);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_CAM_ANGLE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadCamAngle);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_CAM_DURATION")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadCamDuration);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_CAM_SELECT_ANG")) {
        // Given in degrees and kept as a cosine; about -1 or less means any angle.
        float* selectCos = &self->zoomHeadCamSelectCos;
        CIniFileHandler_ReadFloat_0053B260(ini, selectCos);
        if (*selectCos > -0.9800000190734863) {
            float radians = (float)(*selectCos * 3.1415927410125732 / 180.0);
            *selectCos = (float)cos(radians);
        } else {
            *selectCos = -1.0f;
        }
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_ENABLED")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadEnabled);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_SOUND")) {
        CIniFileHandler_ReadCString_0053B6F0(ini, self->zoomHeadSound);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_FLASH")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadFlash);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_DRUGGED")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadDrugged);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_FISHEYE")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadFisheye);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_PAUSED")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadPaused);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_CAM_ROT")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadCamRot);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_LIGHT")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadLight);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_RUMBLE")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadRumble);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_ROT_NUM")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadRotNum);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_CAM_SHAKE")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->zoomHeadShakeX, &self->zoomHeadShakeY, &self->zoomHeadShakeZ);
        // No shake at all is stored as FLT_MAX in x.
        if (self->zoomHeadShakeX == 0.0f && self->zoomHeadShakeY == 0.0f && self->zoomHeadShakeZ == 0.0f)
            self->zoomHeadShakeX = 3.4028234663852886e+38f;
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_REPEAT_DUR")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadRepeatDuration);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_SAFEZONE_DUR")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadSafezoneDuration);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_RAND_TRIG")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadRandomTrigger);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_START_DELAY")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->zoomHeadStartDelay);
    } else if (String_t_Equals_005FDA80(&key, "ZOOMHEAD_AUDIO_2")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->zoomHeadAudio2);
    } else {
        known = false;
    }

    String_t_Dtor_005FDB40(&key);
    return known;
}
