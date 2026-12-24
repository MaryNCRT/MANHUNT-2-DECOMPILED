// CPlayer: turning the sticks and the mouse into movement, looking and turning for this frame.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/MenuManager_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_FLAG_800 = 0x800,          // (?) the movement stick turns the player
    PLAYER_SIDEWAYS_MOVE = 0x1000,    // (?) without it the stick only gives a speed
    PLAYER_FLAG_2000 = 0x2000,
    PLAYER_MOVE_HELD_BACK = 0x4000,   // (?) no movement until the stick leaves the direction it was held in
    PLAYER_FREE_LOOK_ENDED = 0x8000,  // (?) the look stick is ignored
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_FLAG_4000000 = 0x4000000,
};

enum : uint32_t {
    PED_AIMING = 0x200,            // CPed::pedFlags
    AUTOPED_FLAG_2 = 0x2,          // CAutoPed::autoPedFlags
};

enum : int32_t {
    GAME_STATE_PLAYING = 1,

    PED_STATE_NONE = 0,
    PED_STATE_4 = 4,
    PED_STATE_CROUCH = 6,
    PED_STATE_DIVE = 8,  // (?)
    PED_STATE_CLIMBING = 0x14,

    BODY_STATE_CRAWL = 0x45,

    // CPed::inputs
    INPUT_UP = 17,
    INPUT_DOWN = 18,
    INPUT_LEFT = 19,
    INPUT_RIGHT = 20,
    INPUT_27 = 27,
    INPUT_52 = 52,

    ACTION_32 = 32,  // argument of IsActionActive
};

static const double kPi = 3.1415927f;
static const double kTwoPi = 6.2831855f;

extern "C" {
extern int32_t g_GameState_006D3834;
extern uint8_t g_0076F860;  // the colour ramp is on
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_TextWindowShown_0075B128;
extern int32_t g_Unknown_0075B130;
extern int32_t g_Unknown_007894A4;  // (?) set while there is no player; turning is then relative to the camera only
extern int32_t g_Unknown_007894A8;          // (?) allows input although 7894A4 is set
extern int32_t g_SystemOverlayActive_006CCF50;
extern uint8_t g_0076DEE4;            // the crosshair turns the player near the screen edges
extern float g_CrosshairX_0075B11C;   // 0 to 1
extern float g_CrosshairY_0075B120;
extern InputState_t g_InputState_0076BE7C;
extern uint8_t g_0076E378;            // asks once for the sideways stick and input 27 to be dropped
extern float g_ReverseAngle_006D0C40;      // part of a half turn; a stick further round walks backwards
extern float g_MouseAimScale_006D0C44;
extern float g_MouseFreeLookScale_006D0C48;
extern uint8_t g_LockOnToggled_0076E5EA;            // (?) treated like the scope: look input is kept for aiming
extern float g_LeanAngle_0076F680;    // degrees the camera turns at full lean
}

// @abi 0x005981B0 eax(ecx)
extern "C" int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005A93B0 al(ecx,s0:b)
extern "C" bool CPlayer_TryStartExecution_005A93B0(CPlayer* self, bool allowed);
// @abi 0x00562DF0 eax()
extern "C" MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00421A6F eax(ecx)
extern "C" CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00599290 al(ecx)
extern "C" bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x004F89A0 eax(ecx)
extern "C" int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x005151C0 eax()
extern "C" uint32_t Pad_GetButton40000000_005151C0();
// @abi 0x00428520 eax(ecx)
extern "C" int32_t CPed_IsTimer1354Set_00428520(CPlayer* self);
// @abi 0x00489170 st0(ecx)
extern "C" float Vec2Length_00489170(const Vec2* self);
// @abi 0x00515260 al(s0)
extern "C" bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x004F8DA0 al(ecx)
extern "C" uint8_t Sub_004F8DA0(CPed* self);
// @abi 0x004F84F0 void(ecx,s0)
extern "C" void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004891A0 eax(ecx,s0)
extern "C" Vec2* Vec2DivideBy_004891A0(Vec2* self, float divisor);
// @abi 0x00598150 eax()
extern "C" int32_t IsScopeOverlayActive_00598150();
// @abi 0x004040A2 eax(s0,s1)
extern "C" int32_t IsActionActive_004040A2(int32_t action, int32_t held);
// @abi 0x004F8A20 eax(ecx)
extern "C" int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004892F0 st0()
extern "C" float GetFrameDelta_004892F0();
// @abi 0x00547070 eax(s0)
extern "C" Vec2* Mouse_GetDelta_00547070(Vec2* result);
// @abi 0x00598B80 void(ecx)
extern "C" void CPlayer_ApplyInvertLook_00598B80(CPlayer* self);
// @abi 0x004E08D0 eax()
extern "C" word_t ReturnZero_004E08D0();
// @abi 0x005AF600 void(ecx,s0,s1)
extern "C" void UpdateFreeLook_005AF600(CPlayer* self, float pitchInput, float yawInput);
// @abi 0x00597FE0 st0()
extern "C" float CPlayer_GetLookSensitivity_00597FE0();
// @abi 0x004278F6 eax(ecx)
extern "C" int32_t CPlayer_IsTargetLockActive_004278F6(CPlayer* self);
// @abi 0x00597E40 eax(ecx)
extern "C" int32_t CPlayer_IsInLockMode2_00597E40(CPlayer* self);
// @abi 0x00402B00 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x004890D0 st0(s0,s1)
extern "C" float Atan2Safe_004890D0(float y, float x);
// @abi 0x00420320 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004226E0 st0(s0)
extern "C" float ACos_004226E0(float x);
// @abi 0x00489120 st0(s0)
extern "C" float Sign_00489120(float x);
// @abi 0x00420370 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
// @abi 0x0048BE70 void(ecx)
extern "C" void Vec2Normalise_0048BE70(Vec2* self);
// @abi 0x00402E80 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsState15Or54_00402E80(CPedBodyAnim_t* self);
// @abi 0x005A4670 void(ecx,s0)
extern "C" void CPlayer_ProcessButtons_005A4670(CPlayer* self, CCollectable* item);
// @abi 0x00526AA0 eax(ecx)
extern "C" int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00430B41 eax(ecx)
extern "C" int32_t CPed_IsCrouching_00430B41(CPed* self);

// Fields the class header does not have yet.
static inline Vec2& Move(CPlayer* self) { return AT(Vec2, self, 0x490); }           // moveX, moveY: x sideways, y forwards
static inline Vec2& MoveStick(CPlayer* self) { return AT(Vec2, self, 0x498); }
static inline Vec2& Look(CPlayer* self) { return AT(Vec2, self, 0x4A0); }           // right stick or mouse
static inline Vec2& PreviousMove(CPlayer* self) { return AT(Vec2, self, 0x4A8); }
static inline Vec2& Turn(CPlayer* self) { return AT(Vec2, self, 0x4B0); }           // what the player turns or aims by
static inline Vec2& SmoothTurn(CPlayer* self) { return AT(Vec2, self, 0x4B8); }     // follows Turn; x is turnAnimSpeed
static inline Vec2& PreviousLook(CPlayer* self) { return AT(Vec2, self, 0x4C0); }
static inline int32_t& UsingMouse(CPlayer* self) { return AT(int32_t, self, 0x1134); }
static inline float& WalkAnimTime(CPlayer* self) { return AT(float, self, 0x11EC); }   // stops counting at 0.5 s
static inline float& MoveAngle(CPlayer* self) { return AT(float, self, 0x11FC); }      // of the stick; radians, then degrees
static inline float& ForwardSpeed(CPlayer* self) { return AT(float, self, 0x1200); }   // negative backwards
static inline float& LookStickTime(CPlayer* self) { return AT(float, self, 0x1224); }
static inline float& LookBlockTime(CPlayer* self) { return AT(float, self, 0x1228); }  // the look stick is dead until it is 0

static inline float LengthSquared(const Vec2& v)
{
    return (float)((double)v.x * v.x + (double)v.y * v.y);
}

static inline float Abs(float x)
{
    return __builtin_fabsf(x);
}

// Sideways input from a crosshair that is near the left or right edge of the screen, -2 to 2.
static float GetScreenEdgeTurn()
{
    float x = (float)((g_CrosshairX_0075B11C - 0.5) * 2.0);
    if (!(Abs(x) > 0.7f)) {
        return 0.0f;
    }
    if (x > 1.0f) {
        x = 1.0f;
    }
    if (x < -1.0f) {
        x = -1.0f;
    }
    float pastEdge = x < 0.0f ? (float)(x + (double)0.7f) : (float)(x - (double)0.7f);
    float part = (float)(pastEdge / (double)0.3f);
    return (float)(part * 2.0);
}

// Fills moveX and moveY from the movement stick.
static void ReadMoveStick(CPlayer* self, bool aiming, float edgeTurn, bool locked)
{
    Vec2& move = Move(self);
    Vec2& stick = MoveStick(self);

    if ((Pad_GetButton40000000_005151C0() == 0 && !aiming) || locked || (uint8_t)CPed_IsTimer1354Set_00428520(self) != 0) {
        stick.x = 0.0f;
        if (self->inputs[INPUT_27] == 0) {
            stick.y = 0.0f;
        }
        move.x = stick.x;
        move.y = stick.y;
        return;
    }

    Vec2 input = {g_InputState_0076BE7C.moveX, g_InputState_0076BE7C.moveY};
    stick.x = input.x;
    if (aiming) {
        stick.x = edgeTurn;
    }
    if (g_0076E378 != 0) {
        if (!CPlayer_IsFreeAiming_00599290(self)) {
            stick.x = 0.0f;
        }
        g_0076E378 = 0;
        self->inputs[INPUT_27] = 0;
    }
    if (self->inputs[INPUT_27] == 1) {
        // The last forward value stays while the button is held; pushing the other way stops first.
        if (Abs(input.y) > 0.3f) {
            if ((input.y < 0.0f && stick.y > 0.0f) || (input.y > 0.0f && stick.y < 0.0f)) {
                stick.y = 0.0f;
            } else {
                stick.y = input.y;
            }
        }
    } else {
        stick.y = input.y;
    }
    if ((self->playerFlags & (PLAYER_FLAG_4000000 | PLAYER_FREE_LOOK)) == 0) {
        move.x = stick.x;
        move.y = stick.y;
    }
    if ((self->playerFlags & PLAYER_SIDEWAYS_MOVE) == 0) {
        float speed = Vec2Length_00489170(&move);
        move.x = 0.0f;
        move.y = speed;
    }
    if (self->pedState == PED_STATE_CLIMBING || self->pedState == PED_STATE_4 || IsCrawlingAfterDive_00515260(self)) {
        move.x = 0.0f;
    }
    if (Sub_004F8DA0(self) == 0 && self->pedState == PED_STATE_CROUCH) {
        CPed_SetPedState_004F84F0(self, PED_STATE_NONE);
    }
    UsingMouse(self) = 0;
}

// Fills Look from the right stick or, when that is not in use, from the mouse.
static void ReadLookInput(CPlayer* self, bool locked)
{
    Vec2& look = Look(self);

    if (Pad_GetButton40000000_005151C0() != 0 && !locked &&
        ((self->playerFlags & (PLAYER_FLAG_4000000 | PLAYER_FREE_LOOK)) != 0 || IsScopeOverlayActive_00598150() != 0 ||
         (IsActionActive_004040A2(ACTION_32, 1) != 0 && CPed_IsHoldingThrowable_004F8A20(self) != 0))) {
        if ((self->playerFlags & PLAYER_FREE_LOOK_ENDED) != 0 || LookBlockTime(self) > 0.0f) {
            look.x = 0.0f;
            look.y = 0.0f;
        } else {
            // The original reads the movement stick here too.
            look.x = g_InputState_0076BE7C.moveX;
            look.y = g_InputState_0076BE7C.moveY;
        }
        if (LookStickTime(self) < 1000.0f) {
            LookStickTime(self) = (float)((double)GetFrameDelta_004892F0() + LookStickTime(self));
        }
        UsingMouse(self) = 0;
        return;
    }

    Vec2 buffer;
    if (LengthSquared(*Mouse_GetDelta_00547070(&buffer)) > 0.0f) {
        Vec2 again;
        const Vec2* delta = Mouse_GetDelta_00547070(&again);
        Vec2 half = {(float)(delta->x * 0.5), (float)(delta->y * 0.5)};
        look.x = half.x;
        look.y = half.y;
        if ((self->pedFlags & PED_AIMING) != 0) {
            float scale = g_MouseAimScale_006D0C44;
            look.x = scale * look.x;
            look.y = look.y * scale;
        }
        UsingMouse(self) = 1;
    } else {
        self->playerFlags &= ~PLAYER_FREE_LOOK_ENDED;
        look.x = 0.0f;
        look.y = 0.0f;
        LookStickTime(self) = 0.0f;
    }
}

// Passes the look input to the free look camera and leaves the rest of it in Turn.
static void ApplyLookInput(CPlayer* self)
{
    Vec2& turn = Turn(self);
    Vec2& previous = PreviousLook(self);

    if (!(LengthSquared(Look(self)) > 0.0f)) {
        UpdateFreeLook_005AF600(self, 0.0f, 0.0f);
        previous.x = 0.0f;
        previous.y = 0.0f;
        return;
    }

    uint32_t flags = self->playerFlags;
    Vec2 look = Look(self);
    if ((flags & PLAYER_FREE_LOOK) != 0) {
        if (self->keepHeading) {
            if (UsingMouse(self) != 0) {
                float scale = g_MouseFreeLookScale_006D0C48;
                look.x = scale * look.x;
                look.y = scale * look.y;
            }
            UpdateFreeLook_005AF600(self, -look.x, look.y);
            look.x = 0.0f;
        } else {
            look.y = CPlayer_GetLookSensitivity_00597FE0() * look.y;
            if (UsingMouse(self) != 0) {
                look.y = g_MouseFreeLookScale_006D0C48 * look.y;
            }
            UpdateFreeLook_005AF600(self, 0.0f, look.y);
            if (g_LockOnToggled_0076E5EA == 0) {
                Move(self).x = (float)(look.x * (double)0.72f);
                look.x = 0.0f;
            }
        }
        look.y = 0.0f;
    } else if ((flags & PLAYER_FLAG_2000) == 0 && g_LockOnToggled_0076E5EA == 0 && IsScopeOverlayActive_00598150() == 0) {
        look.y = 0.0f;
    }

    // When the stick springs back a long way at once, use the last value for one more frame.
    if ((self->playerFlags & PLAYER_FREE_LOOK) == 0 && LengthSquared(previous) > LengthSquared(look)) {
        Vec2 change = {look.x - previous.x, look.y - previous.y};
        if (Vec2Length_00489170(&change) > 0.5f) {
            turn.x = previous.x;
            turn.y = previous.y;
            previous.x = look.x;
            previous.y = look.y;
            return;
        }
    }
    turn.x = look.x;
    turn.y = look.y;
    previous.x = look.x;
    previous.y = look.y;
}

// True when the stick points far enough back (or did) to walk backwards instead of turning round.
static bool WantsToWalkBackwards(CPlayer* self)
{
    if (ForwardSpeed(self) < 0.0f && self->moveY < 0.0f) {
        return true;
    }
    if (!(g_ReverseAngle_006D0C40 * kPi < Abs(MoveAngle(self)))) {
        return false;
    }
    return ForwardSpeed(self) < 0.75f || (CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) == 0 &&
                                          CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) == 0);
}

// How far to turn, -1 to 1, when walking backwards or without the camera: only the stick's own angle counts.
static float GetTurnFromStick(CPlayer* self, const CPlayerTypeData* type, float stickLength)
{
    float sideways = Abs(self->moveX) / stickLength;
    if (sideways > 1.0f) {
        sideways = 1.0f;
    }
    float angle = (float)(90.0 - ACos_004226E0(sideways) * 180.0 / kPi);
    MoveAngle(self) = angle;
    if (type->monkeyTurnAngle > angle) {
        double sign = Sign_00489120(self->moveX);
        return (float)((double)angle / type->monkeyTurnAngle * sign);
    }
    float turn = self->moveX;
    if (!(Abs(self->moveY) < 0.001f)) {
        turn = Sign_00489120(self->moveX);
    }
    self->m_pBodyAnim->m_idleTimer = 0.0f;
    return turn;
}

// How far to turn, -1 to 1, to face the way the stick points as seen from the camera.
static float GetTurnFromCamera(CPlayer* self, const CPlayerTypeData* type)
{
    // The third axis of each frame's matrix, at +60, is the way it faces.
    uint8_t* playerFrame = AT(uint8_t*, self->clump, 0x0);
    float heading = Atan2Safe_004890D0(AT(float, playerFrame, 0x60), AT(float, playerFrame, 0x68));
    uint8_t* cameraFrame = AT(uint8_t*, self->camera, 0x100);
    double cameraAngle = Atan2Safe_004890D0(AT(float, cameraFrame, 0x60), AT(float, cameraFrame, 0x68));
    float cameraHeading = (float)(cameraAngle - (double)self->leanX * g_LeanAngle_0076F680 * kPi / 180.0);

    if (cameraHeading + kPi < heading) {
        heading = (float)(heading - kTwoPi);
    } else if (cameraHeading - kPi > heading) {
        heading = (float)(heading + kTwoPi);
    }
    float difference = (float)((double)cameraHeading - heading);

    float& moveAngle = MoveAngle(self);
    if (g_Unknown_007894A4 != 0) {
        if (moveAngle + kPi < difference) {
            difference = (float)(difference - kTwoPi);
        } else if (moveAngle - kPi > difference) {
            difference = (float)(difference + kTwoPi);
        }
        moveAngle = moveAngle - difference;
    } else {
        moveAngle = moveAngle - difference;
        if (moveAngle > (double)3.926991f) {  // 225 degrees
            moveAngle = (float)(moveAngle - kTwoPi);
        } else if (moveAngle < (double)-3.926991f) {
            moveAngle = (float)(kTwoPi + moveAngle);
        }
    }

    float degrees = (float)(moveAngle * 180.0 / kPi);
    moveAngle = degrees;
    if (type->monkeyTurnAngle > Abs(degrees)) {
        return degrees / type->monkeyTurnAngle;
    }
    return Sign_00489120(degrees);
}

// Splits the movement stick into a speed forwards or backwards (moveY) and a turn (Turn).
static void TurnMoveIntoSteering(CPlayer* self, const CPlayerTypeData* type)
{
    Vec2& turn = Turn(self);
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;

    float stickLength = Vec2Length_00489170(&Move(self));
    float turnAmount = 0.0f;
    MoveAngle(self) = Atan2Safe_004890D0(self->moveX, self->moveY);
    float forward = stickLength;
    if (g_Unknown_007894A4 == 0) {
        if (CPedBodyAnim_t_IsMoving_00420320(bodyAnim) == 0 && Abs(self->moveY) < 0.01f) {
            forward = 0.0f;
        } else if (WantsToWalkBackwards(self)) {
            forward = -stickLength * stickLength;
        }
    }

    if (!(LengthSquared(Move(self)) > (double)0.0001f)) {
        MoveAngle(self) = 0.0f;
    } else if ((!(forward > 0.0f) && g_Unknown_007894A4 == 0) ||
               (Pad_GetButton40000000_005151C0() == 0 && self->inputs[INPUT_27] != 0)) {
        turnAmount = GetTurnFromStick(self, type, stickLength);
    } else {
        turnAmount = GetTurnFromCamera(self, type);
    }

    // Beyond this angle the player keeps the speed he had until he has turned.
    float keepSpeedAngle = type->monkeyMoveAngle;
    if (CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(self->m_pBodyAnim) == 0) {
        WalkAnimTime(self) = 0.0f;
    } else if (WalkAnimTime(self) < 0.5f) {
        WalkAnimTime(self) = (float)((double)GetFrameDelta_004892F0() + WalkAnimTime(self));
    } else if (self->moveY > 0.0f) {
        keepSpeedAngle = type->monkeyWalkAngle;
    }
    if (keepSpeedAngle <= MoveAngle(self) && g_Unknown_007894A4 == 0) {
        forward = ForwardSpeed(self);
    } else {
        float newSpeed = forward;
        if (ForwardSpeed(self) != 0.0f) {
            float oldSign = Sign_00489120(ForwardSpeed(self));
            if (oldSign != Sign_00489120(forward)) {
                // Stand still for a frame between forwards and backwards.
                forward = 0.0f;
                newSpeed = -ForwardSpeed(self);
            }
        }
        ForwardSpeed(self) = newSpeed;
    }
    self->moveX = 0.0f;
    self->moveY = forward;

    if ((self->playerFlags & PLAYER_FLAG_2000) == 0 && IsScopeOverlayActive_00598150() == 0 && g_LockOnToggled_0076E5EA == 0) {
        turn.x = turnAmount;
        turn.y = 0.0f;
    } else {
        turn.x = Look(self).x;
        turn.y = Look(self).y;
        if (Abs(turnAmount) > (double)0.0001f) {
            turn.x = turnAmount;
        }
        if (CPed_IsHoldingThrowable_004F8A20(self) == 0) {
            turn.x = (float)(g_CrosshairX_0075B11C - 0.5);
            turn.y = (float)(g_CrosshairY_0075B120 - 0.5);
        }
    }
    if (LengthSquared(turn) > 1.0f) {
        Vec2Normalise_0048BE70(&turn);
    }
}

// Lets SmoothTurn follow Turn, at most half a unit per frame when it grows.
static void UpdateSmoothTurn(CPlayer* self)
{
    const Vec2& turn = Turn(self);
    Vec2& smooth = SmoothTurn(self);

    if (UsingMouse(self) == 0) {
        if (IsScopeOverlayActive_00598150() != 0) {
            smooth.x = CPlayer_GetLookSensitivity_00597FE0() * turn.x;
            smooth.y = CPlayer_GetLookSensitivity_00597FE0() * turn.y;
            return;
        }
        if (CPedBodyAnim_t_IsState15Or54_00402E80(self->m_pBodyAnim) != 0) {
            smooth.x = 0.0f;
            smooth.y = 0.0f;
            return;
        }
        if (LengthSquared(turn) > LengthSquared(smooth)) {
            Vec2 change = {turn.x - smooth.x, turn.y - smooth.y};
            if (!(Vec2Length_00489170(&change) < 0.5f)) {
                Vec2Normalise_0048BE70(&change);
                Vec2 step = {(float)(change.x * 0.5), (float)(change.y * 0.5)};
                smooth.x = step.x + smooth.x;
                smooth.y = step.y + smooth.y;
                return;
            }
        }
    }
    smooth.x = turn.x;
    smooth.y = turn.y;
}

// After the scope went up or down: no movement while the stick is still held the way it was then.
static void HoldMoveUntilStickChanges(CPlayer* self)
{
    uint32_t flags = self->playerFlags;
    if ((flags & PLAYER_MOVE_HELD_BACK) == 0) {
        return;
    }
    Vec2 direction = Move(self);
    if (self->inputs[INPUT_LEFT] != 0) {
        direction.x = -1.0f;
    } else if (self->inputs[INPUT_RIGHT] != 0) {
        direction.x = 1.0f;
    }
    if (self->inputs[INPUT_UP] != 0) {
        direction.y = 1.0f;
    } else if (self->inputs[INPUT_DOWN] != 0) {
        direction.y = -1.0f;
    }
    if (LengthSquared(direction) > 0.0f) {
        Vec2Normalise_0048BE70(&direction);
        float along = (float)((double)self->scopeStartStick.y * direction.y + (double)self->scopeStartStick.x * direction.x);
        if (!(along < 0.2f)) {
            self->moveX = 0.0f;
            self->moveY = 0.0f;
            self->inputs[INPUT_LEFT] = 0;
            self->inputs[INPUT_RIGHT] = 0;
            return;
        }
    }
    self->playerFlags = flags & ~PLAYER_MOVE_HELD_BACK;
}

// Reads this frame's input: movement, looking and turning, then the buttons.
// @fn 0x005ABCA0 void(ecx)
extern "C" void CPlayer_ProcessInput_005ABCA0(CPlayer* self)
{
    Vec2& move = Move(self);

    self->playerFlags &= ~(PLAYER_MOVE_HELD_BACK | PLAYER_FREE_LOOK_ENDED);
    PreviousMove(self).x = move.x;
    PreviousMove(self).y = move.y;
    move.x = 0.0f;
    move.y = 0.0f;

    if (g_GameState_006D3834 != GAME_STATE_PLAYING) {
        return;
    }
    if (CPlayer_IsExecuting_005981B0(self) == 0 && g_0076F860 == 0 && AT(uint8_t, self, 0x1040) != 0) {
        AT(int32_t, self, 0x3D4) = 0;
        AT(uint8_t, self, 0x1040) = 0;
    }
    if (CPlayer_IsExecuting_005981B0(self) != 0) {
        CPlayer_TryStartExecution_005A93B0(self, false);
    }
    if (g_Unknown_0075B0F4 != 0 || g_TextWindowShown_0075B128 != 0 || g_Unknown_0075B130 != 0) {
        return;
    }
    if (MenuManager_t_GetInstance_00562DF0()->active) {
        return;
    }
    if (g_Unknown_007894A4 != 0 && g_Unknown_007894A8 == 0) {
        return;
    }
    if (g_SystemOverlayActive_006CCF50 != 0 || (self->autoPedFlags & AUTOPED_FLAG_2) != 0) {
        return;
    }

    const CPlayerTypeData* type = (const CPlayerTypeData*)self->typeData;
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);

    bool locked = false;
    if ((self->m_pBodyAnim->currentState == BODY_STATE_CRAWL && self->pedState != PED_STATE_DIVE) || self->controlLocked) {
        self->playerFlags |= PLAYER_MOVE_HELD_BACK | PLAYER_FREE_LOOK_ENDED;
        move.x = 0.0f;
        locked = true;
    }

    bool aiming = CPlayer_IsFreeAiming_00599290(self) && CPed_HasFirearm_004F89A0(self) != 0;
    float edgeTurn = 0.0f;
    if (aiming && g_0076DEE4 != 0) {
        edgeTurn = GetScreenEdgeTurn();
    }

    ReadMoveStick(self, aiming, edgeTurn, locked);
    float length = Vec2Length_00489170(&move);
    if (length > 1.0f) {
        Vec2DivideBy_004891A0(&move, length);
    }
    if (self->pedState == PED_STATE_NONE && (self->pedFlags & PED_AIMING) == 0) {
        // The further forwards or backwards the stick is, the less its sideways part counts.
        if (move.x < 0.0f) {
            move.x = (float)((double)move.y * move.y * 0.25 + move.x);
            if (move.x > 0.0f) {
                move.x = 0.0f;
            }
        } else if (move.x > 0.0f) {
            move.x = (float)(move.x - (double)move.y * move.y * 0.25);
            if (move.x < 0.0f) {
                move.x = 0.0f;
            }
        }
    }

    ReadLookInput(self, locked);
    CPlayer_ApplyInvertLook_00598B80(self);
    if (LookBlockTime(self) > 0.0f) {
        double timeLeft = LookBlockTime(self);
        LookBlockTime(self) = (float)(timeLeft - GetFrameDelta_004892F0());
    }

    Vec2& turn = Turn(self);
    turn.x = 0.0f;
    turn.y = 0.0f;
    bool torsoDisabled = locked && self->m_pTorsoAnim->disabled != 0;
    if (ReturnZero_004E08D0() == 0 && !torsoDisabled) {
        ApplyLookInput(self);
    }

    uint32_t flags = self->playerFlags;
    if ((flags & PLAYER_FLAG_800) != 0 && self->inputs[INPUT_52] == 0 && UsingMouse(self) == 0 && g_LockOnToggled_0076E5EA == 0) {
        if (CPlayer_IsTargetLockActive_004278F6(self) == 0 && CPlayer_IsInLockMode2_00597E40(self) == 0 &&
            CPedBodyAnim_t_IsInWallState_00402B00(self->m_pBodyAnim) == 0) {
            TurnMoveIntoSteering(self, type);
        } else if ((flags & PLAYER_FLAG_2000) != 0 ||
                   (CPedBodyAnim_t_IsInWallState_00402B00(self->m_pBodyAnim) != 0 &&
                    (IsScopeOverlayActive_00598150() != 0 || g_LockOnToggled_0076E5EA != 0))) {
            turn.x = (float)(g_CrosshairX_0075B11C - 0.5);
            turn.y = (float)(g_CrosshairY_0075B120 - 0.5);
        } else {
            turn.x = 0.0f;
            turn.y = 0.0f;
        }
    }
    UpdateSmoothTurn(self);

    CPlayer_ProcessButtons_005A4670(self, item);
    HoldMoveUntilStickChanges(self);

    // Looking through a scope, or aiming a scoped weapon: only a crouching player can move.
    if (UsingMouse(self) != 0) {
        return;
    }
    if (IsScopeOverlayActive_00598150() == 0) {
        if ((self->pedFlags & PED_AIMING) == 0 || CCharacter_GetCurrentInventoryItem_00421A6F(self) == nullptr) {
            return;
        }
        if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == 0) {
            return;
        }
    }
    if (CPed_IsCrouching_00430B41(self) == 0) {
        move.x = 0.0f;
        move.y = 0.0f;
    }
}
