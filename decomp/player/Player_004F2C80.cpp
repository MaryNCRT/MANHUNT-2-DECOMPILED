// CPlayer: the fields of the player's type record, and looking up, down and round with recoil.
#include <stddef.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_PITCH_MOVING = 0x40,       // the pitch is moving to targetPitch
    PLAYER_RECOILING = 0x80,
    PLAYER_FLAG_800 = 0x800,          // (?) the movement stick turns the player
    PLAYER_FLAG_2000 = 0x2000,
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_FLAG_8000000 = 0x8000000,  // (?) the pitch also moves while the player stands still
};

enum : uint32_t {
    PED_AIMING = 0x200,  // CPed::pedFlags
};

enum : int32_t {
    CLASS_WEAPON_COLLECTABLE = 0x3001,
    WEAPON_CLASS_AMMO = 3,

    // CPed::inputs
    INPUT_2 = 2,
    INPUT_23 = 23,
    INPUT_52 = 52,

    NUM_AIM_ZONES = 10,
};

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern float g_FrameTime_006ECE68;  // seconds
extern float g_MinAimPitch_00699188;  // degrees
extern float g_MaxAimPitch_0069918C;
extern float g_StickY_0076BE88;
extern float g_BasePitch_006D029C;
extern float g_StickPitchStep_006D0B74;      // degrees a frame while input 23 is held
extern float g_StickUpPitch_006D0C84;        // pitch at full stick up while input 23 is held
extern float g_StickDownPitch_006D0C88;      // and at full stick down
extern float g_ScopeMouseScaleOut_006D0B6C;  // mouse speed in the scope, zoomed out
extern float g_ScopeMouseScaleIn_006D0B70;   // and zoomed in
extern float g_BackwardsTurnScale_006D0C94;
extern uint8_t g_LockOnToggled_0076E5EA;  // (?) treated like the scope: look input is kept for aiming
extern int32_t g_Unknown_007894A4;  // set while there is no player (?)

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x004EEF20 al(ecx,s0)
bool CPedTypeData_ParseField_004EEF20(CPedTypeData* self, String_t* key);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x005983B0 void(ecx)
void CPlayer_FinishPitchMove_005983B0(CPlayer* self);
// @abi 0x0057DB80 st0(s0)
float SinF_0057DB80(int32_t degrees);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004F8240 void(ecx,s0)
void CPed_Turn_004F8240(CPed* self, float degrees);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x00597FE0 st0()
float CPlayer_GetLookSensitivity_00597FE0();
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
}

// ---- Type data ----

enum FieldKind : int32_t { FIELD_FLOAT, FIELD_FLOAT2, FIELD_VEC3, FIELD_INT };

struct PlayerField {
    const char* key;
    FieldKind kind;
    size_t offset;
};

// In the order in which the original compares the key with them.
static const PlayerField kPlayerFields[] = {
    {"CAM_POSITION", FIELD_VEC3, offsetof(CPlayerTypeData, camPosition)},
    {"KO_RECOVERY_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, koRecoverySpeed)},
    {"MOVE_THRESHOLDS", FIELD_FLOAT2, offsetof(CPlayerTypeData, moveThresholds)},
    {"MOVE_TRANS_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, moveTransSpeed)},
    {"ACCELERATION", FIELD_FLOAT2, offsetof(CPlayerTypeData, acceleration)},
    {"STICK_DEAD_ZONE", FIELD_FLOAT, offsetof(CPlayerTypeData, stickDeadZone)},
    {"CROUCH_FORWARD_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, crouchForwardSpeed)},
    {"CROUCH_BACKWARD_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, crouchBackwardSpeed)},
    {"CROUCH_SIDEWAYS_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, crouchSidewaysSpeed)},
    {"AIM_ZONE_1", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone1)},
    {"AIM_ZONE_2", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone2)},
    {"AIM_ZONE_3", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone3)},
    {"AIM_ZONE_4", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone4)},
    {"AIM_ZONE_5", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone5)},
    {"AIM_ZONE_6", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone6)},
    {"AIM_ZONE_7", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone7)},
    {"AIM_ZONE_8", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone8)},
    {"AIM_ZONE_9", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone9)},
    {"AIM_ZONE_10", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone10)},
    {"AIM_ZONE_1_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone1Monkey)},
    {"AIM_ZONE_2_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone2Monkey)},
    {"AIM_ZONE_3_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone3Monkey)},
    {"AIM_ZONE_4_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone4Monkey)},
    {"AIM_ZONE_5_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone5Monkey)},
    {"AIM_ZONE_6_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone6Monkey)},
    {"AIM_ZONE_7_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone7Monkey)},
    {"AIM_ZONE_8_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone8Monkey)},
    {"AIM_ZONE_9_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone9Monkey)},
    {"AIM_ZONE_10_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, aimZone10Monkey)},
    {"AIM_AXIS_WIDTH", FIELD_FLOAT, offsetof(CPlayerTypeData, aimAxisWidth)},
    {"MOVE_AXIS_WIDTH", FIELD_FLOAT, offsetof(CPlayerTypeData, moveAxisWidth)},
    {"VERTICAL_AIM_LIMIT", FIELD_FLOAT, offsetof(CPlayerTypeData, verticalAimLimit)},
    {"MAX_QUICK_TURN_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, maxQuickTurnSpeed)},
    {"TURN_PAUSE", FIELD_FLOAT, offsetof(CPlayerTypeData, turnPause)},
    {"TURN_ACCELERATION", FIELD_FLOAT, offsetof(CPlayerTypeData, turnAcceleration)},
    {"EXTRA_TURN_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, extraTurnSpeed)},
    {"TURN_PAUSE_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, turnPauseMonkey)},
    {"TURN_ACCELERATION_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, turnAccelerationMonkey)},
    {"EXTRA_TURN_SPEED_MONKEY", FIELD_FLOAT, offsetof(CPlayerTypeData, extraTurnSpeedMonkey)},
    {"MONKEY_STAND_TURN_SCALE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeyStandTurnScale)},
    {"MONKEY_WALK_TURN_SCALE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeyWalkTurnScale)},
    {"MONKEY_RUN_TURN_SCALE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeyRunTurnScale)},
    {"MONKEY_SPRINT_TURN_SCALE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeySprintTurnScale)},
    {"LADDER_USE_TIME", FIELD_FLOAT, offsetof(CPlayerTypeData, ladderUseTime)},
    {"CAM_RECENTRE_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, camRecentreSpeed)},
    {"CAM_STAIR_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, camStairSpeed)},
    {"ZOOM_AIM_SCALE", FIELD_FLOAT, offsetof(CPlayerTypeData, zoomAimScale)},
    {"ZOOM_AIM_SCALE_MOVING", FIELD_FLOAT, offsetof(CPlayerTypeData, zoomAimScaleMoving)},
    {"ZOOM_LEVELS", FIELD_FLOAT2, offsetof(CPlayerTypeData, zoomLevels)},
    {"ZOOM_SPEED", FIELD_FLOAT, offsetof(CPlayerTypeData, zoomSpeed)},
    {"ZOOM_MOVE_SCALES", FIELD_FLOAT2, offsetof(CPlayerTypeData, zoomMoveScales)},
    {"ZOOM_MAX_ZONES", FIELD_FLOAT2, offsetof(CPlayerTypeData, zoomMaxZones)},
    {"CROSSHAIR_SIZES", FIELD_VEC3, offsetof(CPlayerTypeData, crosshairSizes)},
    {"THROW_CHARGE_TIME", FIELD_FLOAT, offsetof(CPlayerTypeData, throwChargeTime)},
    {"MIN_RELEASE_TIME", FIELD_FLOAT, offsetof(CPlayerTypeData, minReleaseTime)},
    {"MIN_THROW_VELOCITY", FIELD_VEC3, offsetof(CPlayerTypeData, minThrowVelocity)},
    {"MAX_THROW_VELOCITY", FIELD_VEC3, offsetof(CPlayerTypeData, maxThrowVelocity)},
    {"SKID_TIMER", FIELD_FLOAT, offsetof(CPlayerTypeData, skidTimer)},
    {"CROUCH_RECOIL", FIELD_FLOAT, offsetof(CPlayerTypeData, crouchRecoil)},
    {"MONKEY_TURN_ANGLE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeyTurnAngle)},
    {"MONKEY_MOVE_ANGLE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeyMoveAngle)},
    {"MONKEY_WALK_ANGLE", FIELD_FLOAT, offsetof(CPlayerTypeData, monkeyWalkAngle)},
    {"RUN_THRESHOLD", FIELD_FLOAT, offsetof(CPlayerTypeData, runThreshold)},
    {"INVERT_STICK", FIELD_INT, offsetof(CPlayerTypeData, invertStick)},
    {"AIM_LOCKON_ANGLES", FIELD_FLOAT2, offsetof(CPlayerTypeData, aimLockonAngles)},
    {"AIM_LOCKON_DIST", FIELD_FLOAT, offsetof(CPlayerTypeData, aimLockonDist)},
    {"STAMINA_TOTAL_SPRINT_TIME", FIELD_FLOAT, offsetof(CPlayerTypeData, staminaTotalSprintTime)},
    {"STAMINA_NO_SPRINT_TIME", FIELD_FLOAT, offsetof(CPlayerTypeData, staminaNoSprintTime)},
    {"STAMINA_RECOVERY_RUNNING", FIELD_FLOAT, offsetof(CPlayerTypeData, staminaRecoveryRunning)},
    {"STAMINA_RECOVERY_MOVING", FIELD_FLOAT, offsetof(CPlayerTypeData, staminaRecoveryMoving)},
    {"STAMINA_RECOVERY_STILL", FIELD_FLOAT, offsetof(CPlayerTypeData, staminaRecoveryStill)},
    {"STAMINA_RECOVERY_PAUSE", FIELD_FLOAT, offsetof(CPlayerTypeData, staminaRecoveryPause)},
    {"WIGGLE_TIME_DECAY", FIELD_FLOAT, offsetof(CPlayerTypeData, wiggleTimeDecay)},
    {"EXECUTE_STAGE_TIMES", FIELD_FLOAT2, offsetof(CPlayerTypeData, executeStageTimes)},
    {"QTM_LENGTH", FIELD_FLOAT, offsetof(CPlayerTypeData, qtmLength)},
    {"QTM_PROBABILITY_BASE", FIELD_FLOAT, offsetof(CPlayerTypeData, qtmProbabilityBase)},
    {"QTM_PROBABILITY_STAMINA_MODIFIER", FIELD_FLOAT, offsetof(CPlayerTypeData, qtmProbabilityStaminaModifier)},
    {"QTM_PROBABILITY_DEAD_BODY_MODIFIER", FIELD_FLOAT, offsetof(CPlayerTypeData, qtmProbabilityDeadBodyModifier)},
    {"QTM_PROBABILITY_SOUND_MODIFIER", FIELD_FLOAT, offsetof(CPlayerTypeData, qtmProbabilitySoundModifier)},
    {"WALL_ATTACK_DAMAGE_MULTIPLIER", FIELD_FLOAT, offsetof(CPlayerTypeData, wallAttackDamageMultiplier)},
    {"GETUP_BUTTON_NUMPRESS", FIELD_INT, offsetof(CPlayerTypeData, getupButtonNumpress)},
};

// Reads one field of the player type from the .ini file; false when no class knows the key.
// @fn 0x004F2C80 al(ecx,s0)
extern "C" bool CPlayerTypeData_ParseField_004F2C80(CPlayerTypeData* self, String_t* key)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;

    for (const PlayerField& field : kPlayerFields) {
        if (!String_t_Equals_005FDA80(key, field.key)) {
            continue;
        }
        float* values = &AT(float, self, field.offset);
        switch (field.kind) {
            case FIELD_FLOAT:
                CIniFileHandler_ReadFloat_0053B260(ini, values);
                break;
            case FIELD_FLOAT2:
                CIniFileHandler_ReadFloat2_0053B4C0(ini, &values[0], &values[1]);
                break;
            case FIELD_VEC3:
                CIniFileHandler_ReadVec3_0053B490(ini, &values[0], &values[1], &values[2]);
                break;
            case FIELD_INT:
                CIniFileHandler_ReadInt_0053B6D0(ini, &AT(int32_t, self, field.offset));
                break;
        }
        return true;
    }
    return CPedTypeData_ParseField_004EEF20((CPedTypeData*)self, key);
}

// ---- Looking and turning ----

// Fields the class header does not have yet, or has under a misleading name.
static inline Vec2& SmoothTurn(CPlayer* self) { return AT(Vec2, self, 0x4B8); }  // look input; x is turnAnimSpeed
static inline int32_t& UsingMouse(CPlayer* self) { return AT(int32_t, self, 0x1134); }
static inline float& FullTurnTime(CPlayer* self) { return AT(float, self, 0x11E8); }  // seconds the stick has been fully sideways
static inline float& ExtraTurn(CPlayer* self) { return AT(float, self, 0x11F8); }  // added to the turn after a while of that
static inline float& ScopeZoom(CPlayer* self) { return AT(float, self, 0x125C); }  // 0 zoomed out to 1 zoomed in
static inline float& RecoilTotalTime(CPlayer* self) { return AT(float, self, 0x1260); }
static inline float& RecoilTimeLeft(CPlayer* self) { return AT(float, self, 0x1264); }

static inline float Abs(float x)
{
    return __builtin_fabsf(x);
}

static inline float Length(const Vec2& v)
{
    float squared = (float)((double)v.x * v.x + (double)v.y * v.y);
    return (float)sqrt(squared);
}

static inline float FrameTimeNotZero()
{
    float time = g_FrameTime_006ECE68;
    return time > 0.0f ? time : 0.0001f;
}

static inline void ClampPitch(CPlayer* self, float min, float max)
{
    if (min > self->pitch) {
        self->pitch = min;
    } else if (max < self->pitch) {
        self->pitch = max;
    }
}

// The monkey fields of the type data apply (unless the player aims, for some of them).
static inline bool UsesMonkeyTurning(CPlayer* self, uint32_t playerFlags)
{
    return (playerFlags & PLAYER_FLAG_800) != 0 && self->inputs[INPUT_52] == 0;
}

// The type data of the gun in the player's hand, null when he holds anything else.
static CAmmoWeaponTypeData* GetHeldGunType(CPlayer* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (!item || item->classFlags != CLASS_WEAPON_COLLECTABLE) {
        return nullptr;
    }
    CWeaponCollectable* collectable = (CWeaponCollectable*)item;
    if (CWeapon_GetClass_00603490((CWeapon*)collectable->primaryShot) != WEAPON_CLASS_AMMO) {
        return nullptr;
    }
    return (CAmmoWeaponTypeData*)((CWeapon*)collectable->primaryShot)->typeData;
}

// While input 23 is held the pitch follows the stick: a step a frame, as far as the stick is pushed.
static void MovePitchByStick(CPlayer* self)
{
    float stick = g_StickY_0076BE88;
    float base = g_BasePitch_006D029C;
    if (stick > 0.0f) {
        float pitch = (float)((double)self->pitch + g_StickPitchStep_006D0B74);
        self->pitch = pitch;
        float range = (float)((double)g_StickUpPitch_006D0C84 - base);
        float offset = (float)((double)range * stick);
        float limit = (float)((double)offset + base);
        if (limit < pitch) {
            self->pitch = limit;
        }
    } else if (stick < 0.0f) {
        float pitch = (float)((double)self->pitch - g_StickPitchStep_006D0B74);
        self->pitch = pitch;
        float range = (float)((double)g_StickDownPitch_006D0C88 - base);
        float offset = (float)(-(double)stick * range);
        float limit = (float)((double)offset + base);
        if (limit > pitch) {
            self->pitch = limit;
        }
    }
}

// Moves the pitch towards targetPitch, slower the nearer it is.
static void MovePitchToTarget(CPlayer* self)
{
    float distance = Abs((float)((double)self->targetPitch - self->pitch));
    float part = (float)(distance / 180.0);
    if (0.01f > part) {
        part = 0.01f;
    }

    if (self->targetPitch > self->pitch) {
        double seconds = GetFrameDelta_004892F0();
        float pitch = (float)((double)self->pitchSpeed * part * seconds + self->pitch);
        self->pitch = pitch;
        if (self->targetPitch < pitch) {
            CPlayer_FinishPitchMove_005983B0(self);
        }
    } else if (self->targetPitch < self->pitch) {
        double oldPitch = self->pitch;
        double seconds = GetFrameDelta_004892F0();
        float pitch = (float)(oldPitch - (double)self->pitchSpeed * part * seconds);
        self->pitch = pitch;
        if (self->targetPitch > pitch) {
            CPlayer_FinishPitchMove_005983B0(self);
        }
    }
}

// Sine of the angle that goes from 0 to 90 whole degrees while the argument goes from 1 to 0.
static float EaseSine(double remaining)
{
    float degrees = (float)((1.0 - remaining) * 90.0);
    float whole = (float)floor(degrees);
    return SinF_0057DB80((int32_t)whole);
}

// Plays this frame's part of the recoil: up and out in the first half, then back again. A gun that
// does not return accurately gets a random kick for the way back.
static void UpdateRecoil(CPlayer* self, const CAmmoWeaponTypeData* gun, float minPitch, float maxPitch)
{
    float before = EaseSine((double)RecoilTimeLeft(self) / RecoilTotalTime(self));
    float timeLeft = (float)((double)RecoilTimeLeft(self) - FrameTimeNotZero());
    RecoilTimeLeft(self) = timeLeft;
    if (timeLeft < 0.0f) {
        RecoilTimeLeft(self) = 0.0f;
    }
    float after = EaseSine((double)RecoilTimeLeft(self) / RecoilTotalTime(self));

    float pitchPart;
    float turnPart;
    if ((self->playerFlags & PLAYER_RECOILING) == 0) {
        pitchPart = (float)((double)after - before);
        float turnBefore = EaseSine(before);
        turnPart = (float)((double)EaseSine(after) - turnBefore);
    } else if (after < 0.5f) {
        pitchPart = (float)((double)after - before);
        float turnBefore = EaseSine((double)before + before);
        turnPart = (float)((double)EaseSine((double)after + after) - turnBefore);
    } else {
        if (before < 0.5f) {
            // The top was reached during this frame.
            if (gun && gun->recoilReturnAccuracy != 1.0f) {
                self->recoilKick.x =
                    (float)((double)RandomFloatInRange_0057DC70(gun->recoilReturnAccuracy, 1.0f) * self->recoilKick.x);
                self->recoilKick.y =
                    (float)((double)RandomFloatInRange_0057DC70(gun->recoilReturnAccuracy, 1.0f) * self->recoilKick.y);
            }
            pitchPart = (float)((0.5 - before) - (after - 0.5));
        } else {
            pitchPart = (float)-((double)after - before);
        }
        float turnBefore = EaseSine((before - 0.5) + (before - 0.5));
        turnPart = (float)-((double)EaseSine((after - 0.5) + (after - 0.5)) - turnBefore);
    }

    if (RecoilTimeLeft(self) <= 0.0f) {
        self->playerFlags &= ~PLAYER_RECOILING;
    }
    self->pitch = (float)((double)self->recoilKick.x * pitchPart + self->pitch);
    CPed_Turn_004F8240(self, (float)((double)self->recoilKick.y * turnPart));
    ClampPitch(self, minPitch, maxPitch);
}

// A position in the table of turn speeds: whole zones and the part of the next one.
struct ZonePosition {
    int32_t zone;
    float part;
};

static inline ZonePosition SplitZone(float position)
{
    int32_t zone = (int32_t)position;
    return {zone, (float)((double)position - (float)zone)};
}

// Turn speed at a position between two of the ten zones; below the first it rises from 0.
// Like the original, reads past the table for positions of 11 and more.
static float ZoneSpeed(const float* zones, const ZonePosition& position)
{
    int32_t previous = position.zone - 1;
    if (previous == -1) {
        return (float)((double)zones[0] * position.part);
    }
    if (previous == NUM_AIM_ZONES - 1) {
        return zones[NUM_AIM_ZONES - 1];
    }
    return (float)(((double)zones[previous + 1] - zones[previous]) * position.part + zones[previous]);
}

// Slows the look down while aiming or looking freely, by the player's own setting too.
static float ScaleAimSpeed(CPlayer* self, const CPlayerTypeData* type, float speed)
{
    speed = (float)((double)CPlayer_GetLookSensitivity_00597FE0() * speed);
    float scale = CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) != 0 ? type->zoomAimScaleMoving : type->zoomAimScale;
    return (float)((double)scale * speed);
}

// Makes the player turn faster once the stick has been held fully sideways for a while.
static float AddExtraTurn(CPlayer* self, const CPlayerTypeData* type, uint32_t flags, float direction, float turn)
{
    float pause;
    float acceleration;
    float limit;
    if (UsesMonkeyTurning(self, flags)) {
        pause = type->turnPauseMonkey;
        acceleration = type->turnAccelerationMonkey;
        limit = type->extraTurnSpeedMonkey;
    } else {
        pause = type->turnPause;
        acceleration = type->turnAcceleration;
        limit = type->extraTurnSpeed;
    }

    if (pause > FullTurnTime(self)) {
        FullTurnTime(self) = (float)((double)GetFrameDelta_004892F0() + FullTurnTime(self));
        ExtraTurn(self) = 0.0f;
        return turn;
    }
    if (limit > Abs(ExtraTurn(self))) {
        if (direction > 0.0f) {
            float extra = (float)((double)acceleration + ExtraTurn(self));
            ExtraTurn(self) = extra;
            if (extra > limit) {
                ExtraTurn(self) = limit;
            }
        } else {
            float extra = (float)((double)ExtraTurn(self) - acceleration);
            ExtraTurn(self) = extra;
            if (-limit > extra) {
                ExtraTurn(self) = -limit;
            }
        }
    }
    return (float)((double)turn - ExtraTurn(self));
}

// Scales the turn by how fast the player moves and by how far he already faces away from the camera.
static float ScaleMonkeyTurn(CPlayer* self, const CPlayerTypeData* type, float turn)
{
    if (self->moveY == 0.0f) {
        return (float)((double)type->monkeyStandTurnScale * turn);
    }

    float scale;
    if (CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) != 0) {
        scale = type->monkeySprintTurnScale;
    } else if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0) {
        scale = type->monkeyRunTurnScale;
    } else {
        scale = type->monkeyWalkTurnScale;
    }
    turn = (float)((double)scale * turn);

    if (g_Unknown_007894A4 == 0) {
        Vec4 forward = *(const Vec4*)((Clump_t*)self->clump)->rootFrame->local.m[2];
        Frame_t* cameraFrame = AT(Frame_t*, self->camera, 0x100);
        float facing = Vec3_Dot_0060D8E0((const Vec3*)&forward, (const Vec3*)cameraFrame->local.m[2]);
        if (facing < 0.0f) {
            turn = (float)((facing + 1.0) * turn);
        }
    }
    if (self->moveY < 0.0f) {
        turn = (float)((double)g_BackwardsTurnScale_006D0C94 * turn);
    }
    return turn;
}

// Turns the stick's look input into degrees a second. inputLength is the length
// that the caller measured at the start of the update.
static void GetStickLook(CPlayer* self, bool scope, float inputLength, float* turnOut, float* lookOut)
{
    const CPlayerTypeData* type = (const CPlayerTypeData*)self->typeData;
    const Vec2& stick = SmoothTurn(self);
    uint32_t flags = self->playerFlags;

    const float* zones = &type->aimZone1;
    if (UsesMonkeyTurning(self, flags) && (self->pedFlags & PED_AIMING) == 0) {
        zones = &type->aimZone1Monkey;
    }

    float position;
    if (scope) {
        position = (float)((((double)type->zoomMaxZones[1] - type->zoomMaxZones[0]) * ScopeZoom(self) + type->zoomMaxZones[0]) *
                           inputLength);
    } else if ((flags & PLAYER_FLAG_2000) != 0 || g_LockOnToggled_0076E5EA != 0) {
        position = (float)(inputLength * 10.0);
    } else {
        position = (float)(Abs(stick.x) * 10.0);
    }
    ZonePosition zone = SplitZone(position);
    float speed = ZoneSpeed(zones, zone);

    if (scope) {
        float scaled = (float)((((double)type->zoomMoveScales[1] - type->zoomMoveScales[0]) * ScopeZoom(self) +
                                type->zoomMoveScales[0]) * speed);
        speed = (float)((double)scaled + scaled);
    } else if ((self->pedFlags & PED_AIMING) != 0 || (flags & PLAYER_FREE_LOOK) != 0) {
        speed = ScaleAimSpeed(self, type, speed);
    }

    Vec2 direction = stick;
    float length = Length(direction);
    direction.x = (float)((double)direction.x / length);
    direction.y = (float)((double)direction.y / length);

    float turn = (float)(-(double)direction.x * speed);

    // Looking up and down has its own highest speed.
    if (!scope && (float)((double)Abs(direction.y) * type->verticalAimLimit) < (double)(float)zone.zone + zone.part) {
        speed = ZoneSpeed(zones, SplitZone(type->verticalAimLimit));
        if ((self->pedFlags & PED_AIMING) != 0 || (self->playerFlags & PLAYER_FREE_LOOK) != 0) {
            speed = ScaleAimSpeed(self, type, speed);
        }
    }
    *lookOut = (float)((double)direction.y * speed);

    flags = self->playerFlags;
    if ((flags & PLAYER_LOCKED_ON) == 0 && !scope && Abs(stick.x) > 0.99f) {
        turn = AddExtraTurn(self, type, flags, direction.x, turn);
    } else {
        FullTurnTime(self) = 0.0f;
        ExtraTurn(self) = 0.0f;
    }

    if (UsesMonkeyTurning(self, flags) && (self->pedFlags & PED_AIMING) == 0 && (flags & PLAYER_FREE_LOOK) == 0) {
        turn = ScaleMonkeyTurn(self, type, turn);
    }
    *turnOut = turn;
}

// Moves the player's pitch for this frame (by input 23, a scripted move, recoil and the look input)
// and turns him by the sideways part of the last two.
// @fn 0x0059A620 void(ecx)
extern "C" void CPlayer_UpdatePitch_0059A620(CPlayer* self)
{
    float minPitch = g_MinAimPitch_00699188;
    float maxPitch = g_MaxAimPitch_0069918C;
    float inputLength = Length(SmoothTurn(self));
    const CAmmoWeaponTypeData* gun = GetHeldGunType(self);

    // Looking up or down by hand, or a lock, ends the scripted move.
    if (Abs(SmoothTurn(self).y) > 0.8f || (self->playerFlags & (PLAYER_FLAG_2000 | PLAYER_LOCKED_ON)) != 0) {
        self->playerFlags &= ~PLAYER_PITCH_MOVING;
    }

    if (self->inputs[INPUT_23] != 0) {
        MovePitchByStick(self);
    } else if ((self->playerFlags & PLAYER_PITCH_MOVING) != 0 &&
               (CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) != 0 || (self->playerFlags & PLAYER_FLAG_8000000) != 0)) {
        MovePitchToTarget(self);
    }

    if (RecoilTimeLeft(self) > 0.0f) {
        UpdateRecoil(self, gun, minPitch, maxPitch);
    }

    bool scope = IsScopeOverlayActive_00598150() != 0;
    if (!(inputLength > 0.0f)) {
        FullTurnTime(self) = 0.0f;
        AT(float, self, 0x11F0) = 0.1f;
        ExtraTurn(self) = 0.0f;
        return;
    }

    float turn;
    float look;
    if (UsingMouse(self) != 0) {
        turn = -SmoothTurn(self).x;
        look = SmoothTurn(self).y;
        if (scope) {
            float out = g_ScopeMouseScaleOut_006D0B6C;
            float scale = (float)(((double)g_ScopeMouseScaleIn_006D0B70 - out) * ScopeZoom(self) + out);
            turn = (float)((double)scale * turn);
            look = (float)((double)scale * look);
        }
    } else {
        GetStickLook(self, scope, inputLength, &turn, &look);
    }
    if (UsingMouse(self) == 0) {
        float seconds = FrameTimeNotZero();
        turn = (float)((double)seconds * turn);
        look = (float)((double)seconds * look);
    }

    bool keepPitch = ReturnFalse_005D13C0() != 0 && self->inputs[INPUT_2] != 0;
    if (!keepPitch) {
        self->pitch = (float)((double)self->pitch + look);
    }
    CPed_Turn_004F8240(self, turn);
    if (!keepPitch) {
        ClampPitch(self, minPitch, maxPitch);
    }
}
