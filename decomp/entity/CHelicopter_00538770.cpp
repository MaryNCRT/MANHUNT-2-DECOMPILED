// How the helicopter turns, tilts and flies.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/neo_CHelicopter.h"

extern "C" {
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_GameTimeMs_006ECE6C;

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Vec3_Negate_0060D8C0(void* out, const void* v);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
float GetHeading_0057DCC0(float x, float z);
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
float CHelicopter_GetMaxSpeed_00537970(neo_CHelicopter* self);
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0057DCC0 st0(s0,s1)
// @abi 0x0057E440 void(ecx,s0,s1)
// @abi 0x005C0820 void(ecx)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x00537970 st0(ecx)

// Script events sent when the helicopter reaches the place it was flying to.
enum {
    kEventReachedPosition = 0x5D,
    kEventReachedNamedPoint = 0x64,
};

// The row of a frame's matrix that holds the given axis or the position.
enum { kRowRight, kRowUp, kRowAt, kRowPosition };

static inline Frame_t* RootFrame(neo_CHelicopter* self)
{
    return ((Clump_t*)self->clump)->rootFrame;
}

static inline Vec4* MatrixRow(Frame_t* frame, int row)
{
    return (Vec4*)frame->local.m[row];
}

// The helicopter's smoothed acceleration, which it leans with. UpdateMovement keeps it up to date.
static inline Vec4* SmoothedAcceleration(neo_CHelicopter* self)
{
    return &AT(Vec4, self, 0x2EC);
}

// Seconds since the last frame, never zero or less.
static inline float FrameTimeAboveZero()
{
    float seconds = g_FrameTime_006ECE68;
    return seconds > 0.0f ? seconds : 0.0001f;
}

// Makes the vector unit length unless every axis is within 0.00001 of zero (an inlined copy of
// Vec3Normalise).
static inline void NormaliseUnlessZero(Vec4* v)
{
    const float epsilon = 1e-05f;
    if (!((float)fabs(v->x) <= epsilon && (float)fabs(v->y) <= epsilon && (float)fabs(v->z) <= epsilon)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// Tells the scripts that the helicopter has arrived: one event for a named point (FlyToPoint),
// another for a plain position.
static inline void TriggerArrivalEvent(neo_CHelicopter* self)
{
    bool hasPointName = AT(uint16_t, self, 0x15B8) != 0;  // length of the pointName string
    TriggerEntityEvent_005DFCC0(self, hasPointName ? kEventReachedNamedPoint : kEventReachedPosition);
}

// Turns the helicopter smoothly towards a point and leans it with its acceleration and speed, with
// a slow sway. While it is set spinning it only turns about its upright axis.
// @fn 0x00538770 void(ecx,s0)
extern "C" void CHelicopter_UpdateOrientation_00538770(neo_CHelicopter* self, const Vec4* lookAt)
{
    const float spinSpeed = AT(float, self, 0x15A4);  // turns per second
    float& spinAngle = AT(float, self, 0x15A8);       // degrees
    const Vec4 position = *MatrixRow(RootFrame(self), kRowPosition);

    if (spinSpeed != 0.0f) {
        Frame_t* frame = RootFrame(self);
        const Vec4 savedPosition = *MatrixRow(frame, kRowPosition);
        const Vec4 upright = {0.0f, 1.0f, 0.0f, 0.0f};
        Matrix_SetRotateAxisAngle_0057E440(&frame->local, &upright, spinAngle);
        *MatrixRow(frame, kRowPosition) = savedPosition;
        Frame_t_MarkDirty_005C0820(frame);
        spinAngle = (float)((double)FrameTimeAboveZero() * 360.0 * AT(float, self, 0x15A4) + spinAngle);
        return;
    }

    // Too close to the point, there is no useful direction to it: keep the heading.
    Vec4 fromPoint = {};
    Vec3_Sub_0060D830(&fromPoint, &position, lookAt);
    fromPoint.y = 0.0f;
    const float distance = Vec3_Length_0060DA40(&fromPoint);
    float turn = 0.0f;
    if (distance > 5.0f) {
        const float targetHeading = GetHeading_0057DCC0(fromPoint.x, fromPoint.z);
        self->targetHeading = targetHeading;
        turn = (float)((double)targetHeading - self->heading);
        while (turn < -3.1415927410125732) {
            turn = (float)(turn + 6.2831854820251465);
        }
        while (turn > 3.1415927410125732) {
            turn = (float)(turn - 6.2831854820251465);
        }
        if (turn < -0.4f) {
            turn = -0.4f;
        } else if (turn > 0.4f) {
            turn = 0.4f;
        }
    }

    const float yawRate = (float)(self->yawRate * 0.949999988079071 + turn * 0.05000000074505806);
    self->yawRate = yawRate;
    const float heading = (float)(yawRate * 0.10000000149011612 + self->heading);
    self->heading = heading;

    Vec4 at;
    at.w = 0.0f;
    at.x = -(float)cos(heading);
    at.y = 0.0f;
    at.z = -(float)sin(heading);

    // One sway takes 4096 ms: 2 pi / 4096 per millisecond.
    const float swayAngle = (float)((g_GameTimeMs_006ECE6C & 0xFFF) * 0.0015339808305725455);
    const float sway = (float)sin(swayAngle);
    const float roll = (float)(sway * 0.10000000149011612 + yawRate);

    // The up axis leans with the acceleration and speed, and sideways into the turn.
    Vec4 fromAcceleration = {};
    Vec3_Scale_0060D860(&fromAcceleration, SmoothedAcceleration(self), 1.0f);
    Vec4 fromVelocity = {};
    Vec3_Scale_0060D860(&fromVelocity, self->smoothedVelocity, 0.5f);
    Vec4 sum = {};
    Vec3_Add_0060D800(&sum, &fromVelocity, &fromAcceleration);
    Vec4 lean = {};
    Vec3_Scale_0060D860(&lean, &sum, 0.05f);
    lean.x = (float)(lean.x - (double)roll * at.z);
    lean.z = (float)((double)roll * at.x + lean.z);

    Vec4 up = {lean.x, 1.0f, lean.z, 0.0f};
    NormaliseUnlessZero(&up);

    Vec4 right = {};
    Vec3_Cross_0060D910(&right, &up, &at);
    NormaliseUnlessZero(&right);

    Vec4 levelAt = {};
    Vec3_Cross_0060D910(&levelAt, &up, &right);
    at = levelAt;
    NormaliseUnlessZero(&at);

    // The original does not mark the frame as changed here.
    *MatrixRow(RootFrame(self), kRowAt) = at;
    *MatrixRow(RootFrame(self), kRowUp) = up;
    Vec4 matrixRight = {};
    Vec3_Negate_0060D8C0(&matrixRight, &right);
    *MatrixRow(RootFrame(self), kRowRight) = matrixRight;
}

// Flies the helicopter towards its target position: speeds it up, limits its speed, smooths its
// velocity and acceleration, moves it, and tells the scripts when it has arrived.
// @fn 0x00539170 void(ecx)
extern "C" void CHelicopter_UpdateMovement_00539170(neo_CHelicopter* self)
{
    Vec4* const velocity = (Vec4*)self->velocity;
    Vec4* const smoothedVelocity = (Vec4*)self->smoothedVelocity;
    Vec4* const acceleration = (Vec4*)self->acceleration;
    const Vec4 zero = {};

    const Vec4 target = *(const Vec4*)self->targetPosition;
    Vec4 direction = {};
    Vec3_Sub_0060D830(&direction, &target, self->currentPosition);
    const float seconds = FrameTimeAboveZero();
    const float distance = Vec3_Length_0060DA40(&direction);
    const float arrivalDistance = self->slowAtTarget ? 1.5f : 2.0f;
    bool snapped = false;

    if (distance > 0.0f) {
        if (self->isMoving && self->snapToTarget) {
            // Put it straight at the target (virtual SetPosition).
            CallThis<void>(VFUNC(self, 0x3C), self, &target, (int32_t)0);
            self->snapToTarget = false;
            self->isMoving = false;
            *smoothedVelocity = zero;
            *velocity = zero;
            TriggerArrivalEvent(self);
            snapped = true;
        } else {
            if (distance > arrivalDistance) {
                NormaliseUnlessZero(&direction);
                const float thrust = (float)(self->thrust * 13000.0);
                Vec4 force = {};
                Vec3_Scale_0060D860(&force, &direction, thrust);

                const float mass = (float)(self->mass * 1000.0);
                Vec4 newAcceleration = {};
                Vec3_Scale_0060D860(&newAcceleration, &force, (float)(1.0 / mass));
                *acceleration = newAcceleration;

                Vec4 gained = {};
                Vec3_Scale_0060D860(&gained, acceleration, seconds);
                Vec3_Add_0060D800(velocity, velocity, &gained);
            } else if (self->isMoving) {
                TriggerArrivalEvent(self);
                self->isMoving = false;
            }

            float maxSpeed = CHelicopter_GetMaxSpeed_00537970(self);
            if (self->slowAtTarget && !(distance > maxSpeed)) {
                maxSpeed = distance;
            }
            const float speed = Vec3_Length_0060DA40(velocity);
            if (maxSpeed < speed) {
                Vec3_Scale_0060D860(velocity, velocity, (float)((double)maxSpeed / speed));
            }
        }
    } else if (self->isMoving) {
        self->isMoving = false;
        *velocity = zero;
        TriggerArrivalEvent(self);
    }

    // Smooth the velocity: a tenth of the new one each frame, whatever the frame rate.
    const Vec4 previousVelocity = *smoothedVelocity;
    Vec4 newPart = {};
    Vec3_Scale_0060D860(&newPart, velocity, 0.1f);
    Vec4 oldPart = {};
    Vec3_Scale_0060D860(&oldPart, smoothedVelocity, 0.9f);
    Vec4 blended = {};
    Vec3_Add_0060D800(&blended, &oldPart, &newPart);
    *smoothedVelocity = blended;

    // The same for the acceleration that the helicopter leans with.
    if (seconds > 0.0f) {
        Vec4 change = {};
        Vec3_Sub_0060D830(&change, smoothedVelocity, &previousVelocity);
        Vec4 measured = {};
        Vec3_Scale_0060D860(&measured, &change, (float)(1.0 / seconds));
        newPart = zero;
        Vec3_Scale_0060D860(&newPart, &measured, 0.1f);
        oldPart = zero;
        Vec3_Scale_0060D860(&oldPart, SmoothedAcceleration(self), 0.9f);
        blended = zero;
        Vec3_Add_0060D800(&blended, &oldPart, &newPart);
        *SmoothedAcceleration(self) = blended;
    }

    if (!snapped) {
        Vec4 step = {};
        Vec3_Scale_0060D860(&step, smoothedVelocity, seconds);
        Vec4 newPosition = {};
        Vec3_Add_0060D800(&newPosition, self->currentPosition, &step);
        CallThis<void>(VFUNC(self, 0x3C), self, &newPosition, (int32_t)0);
    }
}
